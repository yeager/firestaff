#ifndef THERON_V1_HOST_PAD_PORT_H
#define THERON_V1_HOST_PAD_PORT_H
#include "theron_v1_host_cpu_irq.h"

/* A single standard gamepad on the CD machine. The caller owns the live
 * mapping, underlying bus and held host sample. Other I/O is delegated.
 * Only logical $1000 with MPR0=$FF is intercepted. */
typedef struct {
    const uint8_t *mpr;
    const TheronV1HostCpuIrqBus *memory;
    uint8_t held,select,index;
} TheronV1HostPadPort;
bool theron_v1_host_pad_port_bind(TheronV1HostPadPort *,const uint8_t mpr[8],
    const TheronV1HostCpuIrqBus *,uint8_t held,TheronV1HostCpuIrqBus *out);
#endif
