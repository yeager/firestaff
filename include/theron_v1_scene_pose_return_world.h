#ifndef THERON_V1_SCENE_POSE_RETURN_WORLD_H
#define THERON_V1_SCENE_POSE_RETURN_WORLD_H

#include "theron_v1_scene_pose_continue.h"
#include "theron_v1_scene_pose_lookup_world.h"

typedef struct {
    TheronV1ScenePoseContinueSource continuation;
    TheronV1ScenePoseLookupWorldSource world;
    uint32_t tag;
} TheronV1ScenePoseReturnWorldSource;

bool theron_v1_scene_pose_return_world_read(const uint8_t *,size_t,const char *,
    TheronV1ScenePoseReturnWorldSource *);

typedef struct {
    /* Live after the far draw return, including $A6 in pose. */
    TheronV1SceneRecordPoseState pose;
    uint16_t counter_b8_b9;
    uint8_t ad, b3, base_0000;
    bool decimal_mode;
} TheronV1ScenePoseReturnLive;

typedef enum {
    THERON_POSE_RETURN_INVALID=-1,
    THERON_POSE_RETURN_EXIT_C446,
    THERON_POSE_RETURN_OTHER_C332,
    THERON_POSE_RETURN_DECODE_C27A
} TheronV1ScenePoseReturnRoute;

typedef struct {
    uint16_t counter_b8_b9;
    /* False when $C328 exits before the next $C23B iteration. */
    bool scanned;
    /* Valid only when scanned. */
    TheronV1ScenePoseWorldStep step;
} TheronV1ScenePoseReturnResult;

/* Enter after the caller has executed the far draw and its return.
 * Project $C328, then one $C23B iteration when the source loops.
 * The world is the caller's live active dungeon/level and the pose
 * supplies live $B4/$B5. $A6 is pose.repeat_00a6. No writes or calls
 * are executed. $00=$68 and binary arithmetic are required for a scan.
 * The bank view is live, stable and read-only. INVALID leaves out
 * unchanged. On EXIT, scanned distinguishes the two $C446 paths. */
TheronV1ScenePoseReturnRoute theron_v1_scene_pose_return_world(
    const TheronV1ScenePoseReturnWorldSource *,const Theron_V1_World *,
    const char *world_md5,const TheronV1ScenePoseReturnLive *,
    TheronV1SceneGroundBankView,void *,TheronV1ScenePoseReturnResult *out);

#endif
