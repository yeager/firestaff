#ifndef THERON_V1_HOST_VCE_BUS_H
#define THERON_V1_HOST_VCE_BUS_H
#include "theron_v1_host_cpu_irq.h"
#include "theron_v1_vce_palette_ports.h"

/* Borrow live MPRs, palette and the same control byte passed to the host
 * line clock. All resources and the underlying bus must outlive out.
 * Only physical $FF:$0400-$0407 is considered. */
typedef struct {
    uint8_t *mpr, *control;
    TheronV1VcePalettePorts *palette;
    const TheronV1HostCpuIrqBus *memory;
} TheronV1HostVceBus;

bool theron_v1_host_vce_bus_bind(TheronV1HostVceBus *,uint8_t mpr[8],
    TheronV1VcePalettePorts *,uint8_t *control,
    const TheronV1HostCpuIrqBus *memory,TheronV1HostCpuIrqBus *out);
#endif
