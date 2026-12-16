#include "theron_v1_startup_bat_wait.h"
#include "theron_v1_track02.h"

#include <string.h>

static bool matches(const Theron_V1_StartupDisplay *display,
                    const TheronV1SceneVblankWaitSource *source)
{
    if (!display || !source || !source->ready ||
        !memchr(display->track02_md5, 0, sizeof display->track02_md5))
        return false;
    const char *md5 = display->track02_md5;
    bool jp = !strcmp(md5, THERON_TRACK02_MD5_JP_BIN) ||
              !strcmp(md5, THERON_TRACK02_MD5_JP_ISO);
    bool us = !strcmp(md5, THERON_TRACK02_MD5_US_BIN) ||
              !strcmp(md5, THERON_TRACK02_MD5_US_ISO);
    return (jp || us) && source->jp == jp &&
        (display->phase == THERON_STARTUP_DISPLAY_WAIT_BAT_COPY ||
         display->phase == THERON_STARTUP_DISPLAY_WAIT_BAT_FINISH);
}

TheronV1SceneVblankWaitResult theron_v1_startup_bat_wait_enter(
    TheronV1StartupBatWait *wait, const Theron_V1_StartupDisplay *display,
    const TheronV1SceneVblankWaitSource *source, bool *irq_enabled)
{
    if (!wait || !matches(display, source)) return THERON_VBLANK_WAIT_INVALID;
    TheronV1SceneVblankWaitResult result =
        theron_v1_scene_vblank_wait_enter(source, &wait->wait, irq_enabled);
    if (result == THERON_VBLANK_WAIT_SAMPLE) wait->display_phase = display->phase;
    return result;
}

TheronV1SceneVblankWaitResult theron_v1_startup_bat_wait_poll(
    TheronV1StartupBatWait *wait, Theron_V1_StartupDisplay *display,
    const TheronV1SceneVblankWaitSource *source, const TheronV1SceneClock *clock,
    bool *irq_enabled, const TheronV1SceneAssets *assets, Theron_V1_VdcDevice *vdc)
{
    if (!wait || !matches(display, source) || wait->display_phase != display->phase ||
        !assets || !assets->ready || !vdc ||
        !memchr(assets->track02_md5, 0, sizeof assets->track02_md5) ||
        strcmp(display->track02_md5, assets->track02_md5))
        return THERON_VBLANK_WAIT_INVALID;
    TheronV1SceneVblankWait next = wait->wait;
    if (!irq_enabled) return THERON_VBLANK_WAIT_INVALID;
    bool enabled = *irq_enabled;
    TheronV1SceneVblankWaitResult result =
        theron_v1_scene_vblank_wait_poll(source, &next, clock, &enabled);
    if (result == THERON_VBLANK_WAIT_DONE &&
        !theron_v1_startup_display_bat_wait(display, assets, vdc, next.first, next.last))
        return THERON_VBLANK_WAIT_INVALID;
    if (result == THERON_VBLANK_WAIT_PENDING || result == THERON_VBLANK_WAIT_DONE) {
        wait->wait = next;
        *irq_enabled = enabled;
    }
    return result;
}
