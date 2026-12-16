#ifndef THERON_V1_STARTUP_DISPLAY_H
#define THERON_V1_STARTUP_DISPLAY_H

#include "theron_v1_cold_display.h"
#include "theron_v1_display_geometry.h"
#include "theron_v1_scene_assets.h"

typedef enum {
    THERON_STARTUP_DISPLAY_IDLE,
    THERON_STARTUP_DISPLAY_WAIT_BACKGROUND,
    THERON_STARTUP_DISPLAY_WAIT_SPRITES,
    THERON_STARTUP_DISPLAY_WAIT_BAT_CALL,
    THERON_STARTUP_DISPLAY_WAIT_BAT_COPY,
    THERON_STARTUP_DISPLAY_WAIT_BAT_FINISH,
    THERON_STARTUP_DISPLAY_READY
} Theron_V1_StartupDisplayPhase;

typedef struct {
    Theron_V1_StartupDisplayPhase phase;
    Theron_V1_ColdDisplay cold;
    char track02_md5[33];
} Theron_V1_StartupDisplay;

/* Zero-initialize state. Call at the game RAM stub's $E069 call after
 * its $E07B wait. Existing BIOS shadows and device state belong to the
 * caller. Assets must come from theron_v1_scene_assets_read. No clock,
 * IRQ or DMA cycles run here. */
bool theron_v1_startup_display_begin(Theron_V1_StartupDisplay *state,
    const TheronV1SceneAssets *assets, Theron_V1_DisplayGeometryShadows *geometry,
    Theron_V1_ColdDisplayShadows *cold_shadows, Theron_V1_VdcDevice *vdc,
    uint8_t *vce_control);

/* Call at each actual $E07B VBlank completion. The caller schedules
 * SAT DMA and accounts for other IRQ and device writers. */
bool theron_v1_startup_display_vblank(Theron_V1_StartupDisplay *state,
    Theron_V1_ColdDisplayShadows *cold_shadows, Theron_V1_VdcDevice *vdc);

/* Call at the $41A7 far-call to the BAT routine after $4190.
 * Assets must still match the source bound at begin. */
bool theron_v1_startup_display_bat_call(Theron_V1_StartupDisplay *state,
    const TheronV1SceneAssets *assets, Theron_V1_VdcDevice *vdc);

/* Resume each $4526 wait only after the caller observes $28B7 change.
 * The caller runs DMA cycles between the two waits. A premature call
 * or an unchanged counter leaves state unchanged. */
bool theron_v1_startup_display_bat_wait(Theron_V1_StartupDisplay *state,
    const TheronV1SceneAssets *assets, Theron_V1_VdcDevice *vdc,
    uint8_t counter_before, uint8_t counter_after);

#endif
