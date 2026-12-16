#ifndef THERON_V1_SCENE_POSE_LOOP_H
#define THERON_V1_SCENE_POSE_LOOP_H

#include "theron_v1_scene_pose_owner.h"

typedef struct {
    TheronV1ScenePoseOwnerSource owner;
    uint32_t tag;
} TheronV1ScenePoseLoopSource;

bool theron_v1_scene_pose_loop_read(const uint8_t *,size_t,const char *,
    TheronV1ScenePoseLoopSource *);

typedef enum {
    THERON_POSE_LOOP_INVALID=-1,
    THERON_POSE_LOOP_OTHER_C332,
    THERON_POSE_LOOP_EXIT_C446,
    THERON_POSE_LOOP_LOOKUP_502F,
    THERON_POSE_LOOP_DECODE_C27A
} TheronV1ScenePoseLoopRoute;

/* $C23B..$C254. tile is the raw live $50F1 return at B4/B5.
 * Only LOOKUP requests $502F. Other tile paths remain caller-owned. */
TheronV1ScenePoseLoopRoute theron_v1_scene_pose_loop_tile(
    const TheronV1ScenePoseLoopSource *,uint8_t tile);

typedef struct {
    uint16_t handle_36, pointer_3a, counter_after_lookup;
    uint8_t bank_ae, mpr3, descriptor_type;
    /* Valid only for DECODE_C27A. */
    TheronV1SceneRecordPoseState pose;
} TheronV1ScenePoseLoopResult;

/* Enter only after LOOKUP and the caller's successful $502F coordinate
 * lookup. handle is its live $36/$37 result. counter is the live $B8/$B9
 * before $502F. The $453A/$4578 frame restores the temporary $B9. The caller owns
 * other scratch writes and the mapping. The view must remain stable for
 * this call. $00=$68 is supported. No live memory is mutated. */
TheronV1ScenePoseLoopRoute theron_v1_scene_pose_loop_after_lookup(
    const TheronV1ScenePoseLoopSource *,uint8_t tile,uint8_t ad,uint8_t b3,
    uint8_t base_0000,uint16_t handle,uint16_t counter,
    const TheronV1SceneRecordPoseState *before,TheronV1SceneGroundBankView view,
    void *context,TheronV1ScenePoseLoopResult *out);
#endif
