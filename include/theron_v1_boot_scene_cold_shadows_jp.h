#ifndef THERON_V1_BOOT_SCENE_COLD_SHADOWS_JP_H
#define THERON_V1_BOOT_SCENE_COLD_SHADOWS_JP_H

#include "theron_v1_boot_scene_c807_jp.h"

typedef struct { uint32_t tag; } TheronV1SceneColdShadowsSource;
typedef struct {
    uint8_t previous_stage; /* $2E39 */
    uint8_t direction[4];  /* $2957 */
    uint8_t rows[16];      /* $2CFB */
} TheronV1SceneColdShadows;

bool theron_v1_scene_cold_shadows_read_jp(const uint8_t *, size_t,
    const char *, TheronV1SceneColdShadowsSource *);

/* Apply only $4195..$419A's $2E39 initialization. Other shadows
 * retain their caller-supplied values. */
bool theron_v1_scene_cold_shadows_start_jp(
    const TheronV1SceneColdShadowsSource *, TheronV1SceneColdShadows *);

/* $D4B0..$D4B4 clear just $2957,X and $2CFB,X. X is the
 * allocated stage. No other rows or directions are initialized. */
bool theron_v1_scene_cold_shadows_stage_jp(
    const TheronV1SceneColdShadowsSource *, TheronV1SceneColdShadows *, uint8_t stage);

/* Bounded first $C807 draw after the cold allocation of stage 0.
 * The caller owns the source gate, neighbor flags, VDC and timing.
 * Call stage_jp at $D4B0 before the draw. The draw commits $2E39 and
 * updates flags. It does not publish a frame.
 * On failure VDC may contain writes, as for the underlying draw. */
bool theron_v1_boot_scene_cold_draw_jp(
    const TheronV1SceneColdShadowsSource *, const Theron_V1_BootProfile *,
    const Theron_V1_World *, const TheronV1BootSceneRuntime *,
    Theron_V1_VdcDevice *, TheronV1SceneColdShadows *, uint8_t flags[6],
    uint8_t mode, uint8_t selected_bb);
#endif
