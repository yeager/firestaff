#ifndef THERON_V1_SCENE_MOTION_COMMIT_H
#define THERON_V1_SCENE_MOTION_COMMIT_H
#include "theron_v1_scene_pose_owner.h"
#include "theron_v1_scene_command_target.h"
#include "theron_v1_world.h"
typedef struct {
    TheronV1ScenePoseOwnerSource pose;
    TheronV1SceneCommandTargetSource target;
    char md5[33];
    uint32_t tag;
} TheronV1SceneMotionCommitSource;
bool theron_v1_scene_motion_commit_read(const uint8_t *,size_t,const char *,
    TheronV1SceneMotionCommitSource *);
/* Caller owns the source path to $C2AF and $C48E, the live post-call
 * bytes, $3F facing and the selected original movement command. The source
 * target projection must agree with the staged coordinates. This
 * publishes only an adjacent ordinary open square with no destination
 * objects or monsters. It queues existing source departure/arrival events
 * and advances the world tick. False leaves the world unchanged.
 * This is a bounded world handoff, not a collision or input executor. */
bool theron_v1_scene_motion_commit_floor(const TheronV1SceneMotionCommitSource *,
    Theron_V1_World *,const TheronV1SceneRecordPoseAfterCalls *,
    const TheronV1SceneRecordPoseState *party_live,uint8_t handle_high,
    uint8_t facing,uint8_t command);
#endif
