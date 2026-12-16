#ifndef THERON_V1_STARTUP_BAT_WAIT_H
#define THERON_V1_STARTUP_BAT_WAIT_H

#include "theron_v1_startup_display.h"
#include "theron_v1_scene_vblank_wait.h"

/* Owns one of the two source waits in the startup BAT routine. */
typedef struct {
    TheronV1SceneVblankWait wait;
    Theron_V1_StartupDisplayPhase display_phase;
} TheronV1StartupBatWait;

/* Enter at the source wait boundary. IRQs may run before sample. */
TheronV1SceneVblankWaitResult theron_v1_startup_bat_wait_enter(
    TheronV1StartupBatWait *wait, const Theron_V1_StartupDisplay *display,
    const TheronV1SceneVblankWaitSource *source, bool *irq_enabled);

/* Complete the source wait and advance the BAT routine only after an
 * observed timer change. The caller schedules IRQs and DMA cycles. */
TheronV1SceneVblankWaitResult theron_v1_startup_bat_wait_poll(
    TheronV1StartupBatWait *wait, Theron_V1_StartupDisplay *display,
    const TheronV1SceneVblankWaitSource *source, const TheronV1SceneClock *clock,
    bool *irq_enabled, const TheronV1SceneAssets *assets, Theron_V1_VdcDevice *vdc);

#endif
