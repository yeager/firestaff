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

/* Live source bytes at the $5764 far return. $BB is the live compare
 * threshold, which need not equal the table sample passed to the far call.
 * $29 is the source
 * table index, independent of the party facing at $3F. */
typedef struct {
    uint8_t index_29, width_2d, height_2e, threshold_bb;
} TheronV1SceneGroundLive;

bool theron_v1_scene_ground_projection_read(const uint8_t *track,size_t size,
    const char *md5,TheronV1SceneGroundProjectionSource *out);

/* Project $5678/$567A through $5764/$5766 and $570D/$570F.
 * Uses the supplied live $29/$2D/$2E, the setup's $42/$43 target,
 * and the live $00+$0C bank view. The caller supplies $BB after the far call. The dimensions must match the
 * authenticated world. $29 is independent of the party facing.
 * The caller must establish that the far return preserves these inputs
 * and the setup's target, and returns X=$1E. On success scan_setup
 * enters $568D/$568F, with $BA=1 and $4D=value_4d. The caller owns all
 * other scratch effects and may pass scan_setup to ground_scan_begin.
 * Binary arithmetic only. Failure leaves out unchanged. */
bool theron_v1_scene_ground_project(const TheronV1SceneGroundProjectionSource *source,
    const TheronV1SceneTileSetup *setup,const Theron_V1_World *world,
    const TheronV1SceneGroundLive *live,uint8_t base,TheronV1SceneGroundBankView view,void *context,bool binary_mode,
    TheronV1SceneGroundProjection *out);

#endif
