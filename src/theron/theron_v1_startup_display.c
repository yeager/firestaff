#include "theron_v1_startup_display.h"
#include "theron_v1_track02.h"
#include <string.h>

static int source_region(const TheronV1SceneAssets *assets)
{
    if (!assets || !assets->ready ||
        !memchr(assets->track02_md5, 0, sizeof assets->track02_md5)) return -1;
    if (!strcmp(assets->track02_md5, THERON_TRACK02_MD5_JP_BIN) ||
        !strcmp(assets->track02_md5, THERON_TRACK02_MD5_JP_ISO)) return 0;
    if (!strcmp(assets->track02_md5, THERON_TRACK02_MD5_US_BIN) ||
        !strcmp(assets->track02_md5, THERON_TRACK02_MD5_US_ISO)) return 1;
    return -1;
}

static bool same_source(const Theron_V1_StartupDisplay *state,
                        const TheronV1SceneAssets *assets)
{
    return state && source_region(assets) >= 0 &&
           !strcmp(state->track02_md5, assets->track02_md5);
}

bool theron_v1_startup_display_begin(Theron_V1_StartupDisplay *state,
    const TheronV1SceneAssets *assets, Theron_V1_DisplayGeometryShadows *geometry,
    Theron_V1_ColdDisplayShadows *cold_shadows, Theron_V1_VdcDevice *vdc,
    uint8_t *vce_control)
{
    int region = source_region(assets);
    Theron_V1_ColdDisplay cold = {0};
    if (!state || state->phase != THERON_STARTUP_DISPLAY_IDLE ||
        region < 0 || !geometry || !cold_shadows || !vdc || !vce_control ||
        vdc->dma.running || !(cold_shadows->cr_low & 8u) ||
        (cold_shadows->bios_flags & 2u)) return false;
    /* The game stub projects E069/E29D, then writes the two high bytes
     * and jumps to $4000. All inputs are validated before the first write. */
    if (!theron_v1_display_geometry_mode(geometry, vdc, 5u) ||
        !theron_v1_display_geometry_apply(geometry, vdc, vce_control, 1u, 40u, 25u) ||
        !theron_v1_display_geometry_game_finish(vdc) ||
        !theron_v1_cold_display_begin(&cold, cold_shadows, vdc, region != 0))
        return false;
    state->cold = cold;
    memcpy(state->track02_md5, assets->track02_md5, sizeof state->track02_md5);
    state->phase = THERON_STARTUP_DISPLAY_WAIT_BACKGROUND;
    return true;
}

bool theron_v1_startup_display_vblank(Theron_V1_StartupDisplay *state,
    Theron_V1_ColdDisplayShadows *cold_shadows, Theron_V1_VdcDevice *vdc)
{
    if (!state ||
        (state->phase != THERON_STARTUP_DISPLAY_WAIT_BACKGROUND &&
         state->phase != THERON_STARTUP_DISPLAY_WAIT_SPRITES)) return false;
    if (!theron_v1_cold_display_vblank(&state->cold, cold_shadows, vdc))
        return false;
    state->phase = state->phase == THERON_STARTUP_DISPLAY_WAIT_BACKGROUND
        ? THERON_STARTUP_DISPLAY_WAIT_SPRITES : THERON_STARTUP_DISPLAY_WAIT_BAT_CALL;
    return true;
}

bool theron_v1_startup_display_bat_call(Theron_V1_StartupDisplay *state,
    const TheronV1SceneAssets *assets, Theron_V1_VdcDevice *vdc)
{
    if (!state || state->phase != THERON_STARTUP_DISPLAY_WAIT_BAT_CALL ||
        !same_source(state, assets) ||
        !theron_v1_scene_bat_init_main(vdc, &assets->bat_init)) return false;
    state->phase = THERON_STARTUP_DISPLAY_WAIT_BAT_COPY;
    return true;
}

bool theron_v1_startup_display_bat_wait(Theron_V1_StartupDisplay *state,
    const TheronV1SceneAssets *assets, Theron_V1_VdcDevice *vdc,
    uint8_t counter_before, uint8_t counter_after)
{
    if (!same_source(state, assets) || counter_before == counter_after) return false;
    if (state->phase == THERON_STARTUP_DISPLAY_WAIT_BAT_COPY) {
        if (!theron_v1_scene_bat_init_start_copy(vdc)) return false;
        state->phase = THERON_STARTUP_DISPLAY_WAIT_BAT_FINISH;
        return true;
    }
    if (state->phase == THERON_STARTUP_DISPLAY_WAIT_BAT_FINISH) {
        if (!theron_v1_scene_bat_init_finish(vdc, &assets->bat_init)) return false;
        state->phase = THERON_STARTUP_DISPLAY_READY;
        return true;
    }
    return false;
}
