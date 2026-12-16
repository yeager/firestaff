#include "theron_v1_scene_pose_return_world.h"
#include "theron_v1_scene_world_source_internal.h"

#include <string.h>

#define RETURN_WORLD_TAG UINT32_C(0x50525731)

bool theron_v1_scene_pose_return_world_read(const uint8_t *track,size_t size,
    const char *md5,TheronV1ScenePoseReturnWorldSource *out)
{
    TheronV1ScenePoseReturnWorldSource result={0};
    if (!out || !theron_v1_scene_pose_continue_read(track,size,md5,
                                                    &result.continuation) ||
        !theron_v1_scene_pose_lookup_world_read(track,size,md5,&result.world) ||
        result.continuation.jp!=result.world.lookup.loop.owner.jp)
        return false;
    result.tag=RETURN_WORLD_TAG;
    *out=result;
    return true;
}

TheronV1ScenePoseReturnRoute theron_v1_scene_pose_return_world(
    const TheronV1ScenePoseReturnWorldSource *source,const Theron_V1_World *world,
    const char *md5,const TheronV1ScenePoseReturnLive *live,
    TheronV1SceneGroundBankView view,void *ctx,TheronV1ScenePoseReturnResult *out)
{
    TheronV1ScenePoseReturnResult result={0};
    if (!source || source->tag!=RETURN_WORLD_TAG || !world || !md5 || !live ||
        !out || !memchr(source->world.track02_md5,0,
                        sizeof source->world.track02_md5) ||
        strcmp(source->world.track02_md5,md5) ||
        !theron_scene_world_source_matches(world,md5))
        return THERON_POSE_RETURN_INVALID;
    result.counter_b8_b9=live->counter_b8_b9;
    TheronV1ScenePoseContinueRoute next=theron_v1_scene_pose_continue_resume(
        &source->continuation,live->pose.repeat_00a6,&result.counter_b8_b9);
    if (next==THERON_POSE_CONTINUE_INVALID) return THERON_POSE_RETURN_INVALID;
    if (next==THERON_POSE_CONTINUE_EXIT) {
        *out=result;
        return THERON_POSE_RETURN_EXIT_C446;
    }
    if (live->base_0000!=0x68u || live->decimal_mode)
        return THERON_POSE_RETURN_INVALID;
    result.scanned=true;
    TheronV1ScenePoseLoopRoute route=theron_v1_scene_pose_world_step(
        &source->world,world,md5,world->current_dungeon,world->current_level,
        live->pose.x_00b4,live->pose.y_00b5,live->ad,live->b3,live->base_0000,
        result.counter_b8_b9,&live->pose,view,ctx,&result.step);
    TheronV1ScenePoseReturnRoute output;
    switch (route) {
    case THERON_POSE_LOOP_OTHER_C332: output=THERON_POSE_RETURN_OTHER_C332; break;
    case THERON_POSE_LOOP_EXIT_C446: output=THERON_POSE_RETURN_EXIT_C446; break;
    case THERON_POSE_LOOP_DECODE_C27A: output=THERON_POSE_RETURN_DECODE_C27A; break;
    default: return THERON_POSE_RETURN_INVALID;
    }
    *out=result;
    return output;
}
