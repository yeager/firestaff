#ifndef THERON_V1_STARTUP_BAT_RETURN_H
#define THERON_V1_STARTUP_BAT_RETURN_H

#include "theron_v1_startup_bat_call.h"
#include "theron_v1_system_irq1_dispatch.h"

typedef enum {
    THERON_BAT_RETURN_INVALID=-1,
    THERON_BAT_RETURN_STEP,
    THERON_BAT_RETURN_CALLER
} TheronV1StartupBatReturn;

/* At the actual callee RTS, project its return and the $45DD/$45E3
 * trampoline's restore. One instruction per call. The live bus must map
 * through the supplied MPR array. The caller owns instruction timing and
 * interrupt delivery between calls. The callee's registers and stack must
 * already reflect the executed source. Stops at $41AC after the final RTS. */
TheronV1StartupBatReturn theron_v1_startup_bat_return_step(
    const TheronV1StartupBatCallSource *,const TheronV1StartupBatCall *,
    const Theron_V1_StartupDisplay *,const Theron_V1_VdcDevice *,
    TheronV1SystemIrq1Cpu *,uint8_t mpr[8],const TheronV1HostCpuIrqBus *);
#endif
