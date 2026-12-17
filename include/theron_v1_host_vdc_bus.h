#ifndef THERON_V1_HOST_VDC_BUS_H
#define THERON_V1_HOST_VDC_BUS_H
#include "theron_v1_host_cpu_irq.h"

/* Wrap a caller-owned mapped CPU bus. Only logical $0000..$0003 with
 * MPR0=$FF are intercepted. Other addresses and unsupported reads are
 * delegated to the underlying bus. All pointers must remain live.
 * The underlying clock callbacks own timing and IRQ sampling and must
 * observe the same video clock. Peeks never acknowledge status. */
typedef struct {
    const uint8_t *mpr;
    TheronV1VdcDisplayClock *video;
    const TheronV1HostCpuIrqBus *memory;
} TheronV1HostVdcBus;

bool theron_v1_host_vdc_bus_bind(TheronV1HostVdcBus *adapter,
    const uint8_t mpr[8],TheronV1VdcDisplayClock *video,
    const TheronV1HostCpuIrqBus *memory,TheronV1HostCpuIrqBus *out);
#endif
