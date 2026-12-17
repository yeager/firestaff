#ifndef THERON_V1_STARTUP_FINISH_H
#define THERON_V1_STARTUP_FINISH_H
#include "theron_v1_system_irq1_dispatch.h"
typedef struct { uint32_t tag; bool jp; } TheronV1StartupFinishSource;
typedef struct { uint16_t next_pc; bool active; } TheronV1StartupFinish;
typedef enum { THERON_START_FINISH_INVALID=-1, THERON_START_FINISH_STEP,
    THERON_START_FINISH_WRAPPER } TheronV1StartupFinishResult;
bool theron_v1_startup_finish_source_read(const uint8_t *,size_t,const char *,
    TheronV1StartupFinishSource *);
/* After second wait returns to $D649, increment live $2926 and RTS
 * through the live far-call frame. Caller owns IRQ/timing and subsequent
 * wrapper restoration. Zero initialize per invocation. */
TheronV1StartupFinishResult theron_v1_startup_finish_step(
    const TheronV1StartupFinishSource *,TheronV1StartupFinish *,
    TheronV1SystemIrq1Cpu *,const uint8_t mpr[8],const TheronV1HostCpuIrqBus *);
#endif
