#ifndef THERON_V1_BOOT_SCENE_INITIALIZING_JP_H
#define THERON_V1_BOOT_SCENE_INITIALIZING_JP_H
#include "theron_v1_boot_scene_runtime.h"
#include "theron_v1_scene_startup_wait.h"

/* First JP gate within the synchronous $4190 startup call, at $4200.
 * Caller owns the precise nested call position and live $267C/processor D.
 * On success the live RNG advances with the stage. Timer and phase do not
 * change. The runtime must be zero initialized. */
bool theron_v1_boot_scene_initializing_jp(const Theron_V1_BootProfile *profile,
    const Theron_V1_World *world,TheronV1BootSceneRuntime *runtime,
    const TheronV1SceneStartupWait *startup,TheronV1SceneClock *clock,
    const uint8_t override_267c[7],bool decimal_mode,
    TheronV1SceneRecordPayload *receipt);
#endif
