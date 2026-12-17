#ifndef THERON_V1_STARTUP_WAIT_H
#define THERON_V1_STARTUP_WAIT_H
#include "theron_v1_system_irq1_dispatch.h"
#include "theron_v1_scene_vblank_wait.h"
typedef struct { uint32_t tag; TheronV1SceneVblankWaitSource wait; } TheronV1StartupWaitSource;
typedef struct { uint16_t next_pc,return_pc; bool active; TheronV1SceneVblankWait wait; } TheronV1StartupWait;
typedef enum { THERON_START_WAIT_INVALID=-1, THERON_START_WAIT_STEP,
    THERON_START_WAIT_VDC_IRQ, THERON_START_WAIT_OTHER_IRQ,
    THERON_START_WAIT_RETURN } TheronV1StartupWaitResult;
bool theron_v1_startup_wait_source_read(const uint8_t *,size_t,const char *,
    TheronV1StartupWaitSource *);
/* Enter at the live $4526/$452C JSR target, zero initialize per call.
 * The caller owns hardware timing/IRQ arbitration for PHP, CLI, LDA, PLP,
 * RTS and CPU IRQ entry/return. CMP/BEQ use the existing timed wait
 * interface; IRQ results leave the CPU at its interrupted next PC.
 * The live bus timer must match the clock at the LDA boundary. RETURN
 * resumes $D637 or $D649, with status and return address pulled from the live stack. */
TheronV1StartupWaitResult theron_v1_startup_wait_step(
    const TheronV1StartupWaitSource *,TheronV1StartupWait *,TheronV1SystemIrq1Cpu *,
    const uint8_t mpr[8],const TheronV1HostCpuIrqBus *,const TheronV1SceneClock *,
    TheronV1VdcDisplayClock *,TheronV1SceneHostIrq *,
    const TheronV1SceneWaitHardware *,uint16_t *vector);
#endif
