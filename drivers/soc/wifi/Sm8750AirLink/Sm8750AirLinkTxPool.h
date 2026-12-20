// SPDX-License-Identifier: BSD-2-Clause-Patent
#pragma once

#include "AppleAwdlProtocol26C62.h"

class IOEventSource;
extern "C" IOReturn skywalkPreparePacket(IOSkywalkPacket *, IOEventSource *, uint32_t, uint32_t)
    __asm__("__ZN15IOSkywalkPacket16prepareWithQueueEP20IOSkywalkPacketQueuejj");
extern "C" uint32_t skywalkPacketBuffers(const IOSkywalkPacket *)
    __asm__("__ZNK15IOSkywalkPacket20getPacketBufferCountEv");

class Sm8750AirLinkTxPool : public IOSkywalkPacketBufferPool {
  OSDeclareDefaultStructors(Sm8750AirLinkTxPool)

public:
  using IOSkywalkPacketBufferPool::allocatePacket;

  // IO80211VirtualInterface::allocBpfResources uses slot 41 and reads the result without a queue.
  IOReturn allocatePacket(IOSkywalkPacket **out, unsigned int flags) override
  {
    if (!out) return kIOReturnBadArgument;
    *out = nullptr;
    IOSkywalkPacket *packet = nullptr;
    IOReturn rc = IOSkywalkPacketBufferPool::allocatePacket(&packet, flags);
    if (rc != kIOReturnSuccess) return rc;

    // 26C62 AppleBCMWLANPCIeSkywalkPacketPool::allocatePacket prepares with (nullptr, 1, 0).
    rc = skywalkPreparePacket(packet, nullptr, 1u, 0u);
    if (rc == kIOReturnSuccess && skywalkPacketBuffers(packet) == 1u) {
      *out = packet;
      return kIOReturnSuccess;
    }
    // Skywalk completes prepared packets on deallocation, including an empty buflet chain.
    deallocatePacket(packet);
    return rc == kIOReturnSuccess ? kIOReturnInternalError : rc;
  }
};
