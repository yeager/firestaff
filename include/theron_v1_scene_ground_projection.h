#ifndef THERON_V1_SCENE_GROUND_PROJECTION_H
#define THERON_V1_SCENE_GROUND_PROJECTION_H

#include "theron_v1_scene_ground_scan.h"

typedef struct {
    char track02_md5[33];
    bool jp;
    uint32_t tag;
} TheronV1SceneGroundProjectionSource;

typedef struct {
    TheronV1SceneTileSetup scan_setup;
    uint16_t b6_word, b8_word, dividend;
    uint8_t sample, remainder_0b, value_4d, mpr3;
} TheronV1SceneGroundProjection;

bool theron_v1_scene_ground_projection_read(const uint8_t *track,size_t size,
    const char *md5,TheronV1SceneGroundProjectionSource *out);

/* Project $5678/$567A through $5764/$5766 and $570D/$570F.
 * Uses the authenticated world's facing and dimensions, the setup's
 * $42/$43 target, and the live $00+$0C bank view. On success scan_setup
 * enters $568D/$568F, with $BA=1 and $4D=value_4d. The caller owns all
 * other scratch effects and may pass scan_setup to ground_scan_begin.
 * Binary arithmetic only. Failure leaves out unchanged. */
bool theron_v1_scene_ground_project(const TheronV1SceneGroundProjectionSource *source,
    const TheronV1SceneTileSetup *setup,const Theron_V1_World *world,
    uint8_t base,TheronV1SceneGroundBankView view,void *context,bool binary_mode,
    TheronV1SceneGroundProjection *out);

#endif
