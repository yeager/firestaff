#ifndef THERON_V1_HOST_MAPPED_BUS_H
#define THERON_V1_HOST_MAPPED_BUS_H

#include "theron_v1_bitmap_mapped_bus.h"
#include "theron_v1_host_cpu_irq.h"

/* Physical memory and clock operations are owned by the caller. A peek
 * must not acknowledge devices or change memory. */
typedef struct {
    void *context;
    TheronV1BitmapPhysicalRead read, peek;
    TheronV1BitmapPhysicalWrite write;
    void (*advance)(void *context,unsigned cycles);
    TheronV1CpuIrqSample (*last_cycle)(void *context,uint8_t p);
} TheronV1HostPhysicalBus;

typedef struct {
    uint8_t *mpr;
    const TheronV1HostPhysicalBus *physical;
} TheronV1HostMappedBus;

/* Bind CPU logical accesses to the current MPRs. The same MPR array may
 * be used by the VDC and bitmap adapters. All resources must outlive out.
 * No memory, clock, interrupt state or bank contents are initialized here. */
bool theron_v1_host_mapped_bus_bind(TheronV1HostMappedBus *,uint8_t mpr[8],
    const TheronV1HostPhysicalBus *,TheronV1HostCpuIrqBus *);

#endif
