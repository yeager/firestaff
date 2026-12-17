#ifndef THERON_V1_COLD_MAPPED_BUS_H
#define THERON_V1_COLD_MAPPED_BUS_H
#include "theron_v1_cold_cd_ram.h"
#include "theron_v1_host_mapped_bus.h"

/* Compose cold CD RAM with the caller's remaining physical devices.
 * Access to an uninitialized cold bank latches a fault. The caller must
 * stop execution on fault and explicitly clear it before resuming. */
typedef struct {
    TheronV1ColdCdRam *ram;
    const TheronV1HostPhysicalBus *other;
    bool fault;
} TheronV1ColdMappedBus;
bool theron_v1_cold_mapped_bus_bind(TheronV1ColdMappedBus *,
    TheronV1ColdCdRam *,const TheronV1HostPhysicalBus *,TheronV1HostPhysicalBus *);
#endif
