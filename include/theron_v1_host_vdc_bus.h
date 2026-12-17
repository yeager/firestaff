#ifndef THERON_V1_HOST_VDC_BUS_H
#define THERON_V1_HOST_VDC_BUS_H
#include "theron_v1_host_cpu_irq.h"
#include "theron_v1_bitmap_blocks.h"

/* Wrap a caller-owned mapped CPU bus. Only logical $0000..$0003 with
 * MPR0=$FF are intercepted. Other addresses and unsupported reads are
 * delegated to the underlying bus. All pointers must remain live.
 * The underlying clock callbacks own timing and IRQ sampling and must
 * observe the same video clock. Peeks never acknowledge status. */
typedef struct {
    uint8_t *mpr;
    TheronV1VdcDisplayClock *video;
    const TheronV1HostCpuIrqBus *memory;
} TheronV1HostVdcBus;

bool theron_v1_host_vdc_bus_bind(TheronV1HostVdcBus *adapter,
    uint8_t mpr[8],TheronV1VdcDisplayClock *video,
    const TheronV1HostCpuIrqBus *memory,TheronV1HostCpuIrqBus *out);
/* Bind the scene renderer to the same live CPU/VDC mapping. The adapter
 * and its resources must outlive the resulting bus. */
bool theron_v1_host_vdc_bitmap_bind(TheronV1HostVdcBus *,
    TheronV1BitmapBlockBus *out);
void theron_v1_host_vdc_map_mpr(void *adapter,unsigned mpr,uint8_t bank);
#endif
