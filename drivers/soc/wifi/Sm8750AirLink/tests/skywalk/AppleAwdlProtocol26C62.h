// SPDX-License-Identifier: BSD-2-Clause-Patent
// Host stand-in for the generated IOKit base. A fresh handle has no buffer until prepare.
#pragma once

#include <assert.h>
#include <stdint.h>

#define OSDeclareDefaultStructors(name)
using IOReturn = int;
enum { kIOReturnSuccess, kIOReturnNoMemory, kIOReturnBadArgument, kIOReturnInternalError, kIOReturnError };

struct IOSkywalkPacket {
  unsigned buffers = 0;
  bool prepared = false;
  unsigned prepares = 0;
  IOReturn prepareResult = kIOReturnSuccess;
  unsigned available = 1;
  uint8_t data[2048]{};

  uint8_t *address()
  {
    assert(prepared && buffers == 1);
    return data;
  }
};

class IOSkywalkPacketBufferPool {
public:
  IOSkywalkPacket packet;
  bool exhausted = false;
  bool allocated = false;
  unsigned lastFlags = 0;
  unsigned releases = 0;
  unsigned completes = 0;

  virtual IOReturn allocatePacket(IOSkywalkPacket **out, unsigned flags)
  {
    return allocatePacket(1, out, flags);
  }

  virtual IOReturn allocatePacket(unsigned count, IOSkywalkPacket **out, unsigned flags)
  {
    assert(count == 1 && out && !allocated);
    lastFlags = flags;
    if (exhausted) return kIOReturnNoMemory;
    allocated = true;
    *out = &packet;
    return kIOReturnSuccess;
  }

  virtual void deallocatePacket(IOSkywalkPacket *p)
  {
    assert(allocated && p == &packet);
    if (p->prepared) ++completes;
    p->prepared = false;
    p->buffers = 0;
    allocated = false;
    ++releases;
  }
};
