// SPDX-License-Identifier: BSD-2-Clause-Patent
#include "Sm8750AirLinkTxPool.h"

IOReturn skywalkPreparePacket(IOSkywalkPacket *packet, IOEventSource *queue, uint32_t direction, uint32_t options)
{
  assert(!queue && direction == 1 && options == 0);
  assert(packet && !packet->prepared && !packet->buffers);
  ++packet->prepares;
  if (packet->prepareResult != kIOReturnSuccess) return packet->prepareResult;
  packet->prepared = true;
  packet->buffers = packet->available;
  return kIOReturnSuccess;
}

uint32_t skywalkPacketBuffers(const IOSkywalkPacket *packet)
{
  assert(packet->prepared);
  return packet->buffers;
}

int main()
{
  Sm8750AirLinkTxPool pool;
  IOSkywalkPacketBufferPool &base = pool;
  IOSkywalkPacket *out = nullptr;
  assert(base.allocatePacket(&out, 0) == kIOReturnSuccess);
  // The first tap copies straight to the packet, then reuses it until the interface stops.
  assert(out && pool.allocated && !pool.releases);
  out->address()[0] = 1;
  out->address()[sizeof(out->data) - 1] = 2;
  assert(out->prepares == 1);
  base.deallocatePacket(out);
  assert(pool.completes == 1 && pool.releases == 1);

  assert(base.allocatePacket(nullptr, 0) == kIOReturnBadArgument);
  pool.exhausted = true;
  assert(base.allocatePacket(&out, 1) == kIOReturnNoMemory);
  assert(!out && pool.lastFlags == 1 && pool.packet.prepares == 1 && pool.releases == 1);
  pool.exhausted = false;

  out = &pool.packet;
  pool.packet.prepareResult = kIOReturnError;
  assert(base.allocatePacket(&out, 0) == kIOReturnError);
  assert(!out && !pool.allocated && pool.completes == 1 && pool.releases == 2);

  out = &pool.packet;
  pool.packet.prepareResult = kIOReturnSuccess;
  pool.packet.available = 0;
  assert(base.allocatePacket(&out, 0) == kIOReturnInternalError);
  assert(!out && !pool.allocated && pool.completes == 2 && pool.releases == 3);

  // Explicit-count callers prepare their packets against a real queue themselves.
  assert(base.allocatePacket(1, &out, 1) == kIOReturnSuccess);
  assert(out && !out->prepared && out->prepares == 3);
  base.deallocatePacket(out);
  assert(pool.completes == 2 && pool.releases == 4);
}
