#ifndef THERON_V1_SCENE_VISIBILITY_FOLLOW_H
#define THERON_V1_SCENE_VISIBILITY_FOLLOW_H

#include "theron_v1_scene_ground_scan.h"
#include "theron_v1_scene_visibility_sample.h"

typedef struct {
    uint32_t tag;
    TheronV1SceneGroundScanSource ground;
    TheronV1SceneVisibilitySampleSource sample;
} TheronV1SceneVisibilityFollowSource;

typedef struct {
    uint16_t restored_handle, pointer_3a, next_handle;
    uint8_t bank_3c, mpr3, type;
} TheronV1SceneVisibilityFollow;

/* Authenticate the regional $C8C0, $5179/$517E and $5142/$5147 paths. */
bool theron_v1_scene_visibility_follow_read(const uint8_t *track,size_t size,
    const char *md5,TheronV1SceneVisibilityFollowSource *out);

/* Enter only after $C861 selected $C8C0. Restore $A6/$A7 to $36/$37,
 * resolve the record through $5142/$5147 and read its next word at $5179.
 * The caller owns the live base and bank views. The result stops before
 * the next $C861 type test. Failure leaves out unchanged. */
bool theron_v1_scene_visibility_follow(
    const TheronV1SceneVisibilityFollowSource *source,uint16_t saved_a6,
    uint8_t base_0000,TheronV1SceneGroundBankView view,void *context,
    TheronV1SceneVisibilityFollow *out);
typedef enum {
    THERON_VIS_STEP_INVALID = -1,
    THERON_VIS_STEP_FINISH = 0,
    THERON_VIS_STEP_DESCRIPTOR,
    THERON_VIS_STEP_REENTER
} TheronV1SceneVisibilityStepRoute;

typedef struct {
    TheronV1SceneVisibilitySample sample;
    TheronV1SceneVisibilityFollow follow;
} TheronV1SceneVisibilityStep;

/* Run one $C861 decision and its $C8C0 continuation when selected.
 * REENTER supplies follow.next_handle for the next $C861 decision.
 * FINISH and DESCRIPTOR leave follow zeroed. Failure leaves out unchanged. */
TheronV1SceneVisibilityStepRoute theron_v1_scene_visibility_step(
    const TheronV1SceneVisibilityFollowSource *source,uint16_t handle,
    uint8_t base_0000,TheronV1SceneGroundBankView view,void *context,
    TheronV1SceneVisibilityStep *out);
#endif
