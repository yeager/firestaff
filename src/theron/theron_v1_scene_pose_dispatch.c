#include "theron_v1_scene_pose_dispatch.h"

#define DISPATCH_TAG UINT32_C(0x50445331)

bool theron_v1_scene_pose_dispatch_read(const uint8_t *track,size_t size,
    const char *md5,TheronV1ScenePoseDispatchSource *out)
{
    TheronV1ScenePoseDispatchSource result={0};
    if (!out || !theron_v1_scene_pose_postcopy_read(track,size,md5,&result.postcopy) ||
        !theron_v1_scene_pose_continue_read(track,size,md5,&result.continuation) ||
        result.postcopy.record.jp!=result.continuation.jp)
        return false;
    result.tag=DISPATCH_TAG;
    *out=result;
    return true;
}

bool theron_v1_scene_pose_dispatch_resume(
    const TheronV1ScenePoseDispatchSource *source,
    const TheronV1ScenePoseDirectionLive *live,TheronV1SceneGroundBankView view,
    void *ctx,TheronV1ScenePoseDispatchResult *out)
{
    TheronV1SceneGroundBank bank;
    TheronV1ScenePoseDirections directions;
    uint16_t target;
    if (!source || source->tag!=DISPATCH_TAG || !live || !view || !out ||
        live->pointer_3a<0x6000u || live->pointer_3a>0x7ffcu ||
        !view(ctx,live->mpr3,&bank) || bank.bank!=live->mpr3 ||
        !bank.bytes || bank.size>8192u ||
        (size_t)(live->pointer_3a-0x6000u)+4u>bank.size)
        return false;
    /* $53A9/$53B0 both read ($3A),3. The view is live at $C2C4. */
    uint8_t byte3=bank.bytes[live->pointer_3a-0x6000u+3u];
    directions=live->directions;
    if (!theron_v1_scene_pose_continue_direction(&source->continuation,byte3,
            live->active_count_da,live->base_0000,live->decimal_mode,
            &directions,&target))
        return false;
    out->directions=directions;
    out->draw_target=target;
    return true;
}

TheronV1ScenePoseDispatchRoute theron_v1_scene_pose_dispatch(
    const TheronV1ScenePoseDispatchSource *source,
    const TheronV1ScenePosePostcopyLive *copy,
    const TheronV1ScenePoseDirectionLive *live,TheronV1SceneGroundBankView view,
    void *ctx,TheronV1ScenePoseDispatchResult *out)
{
    TheronV1ScenePoseDispatchResult result={0};
    if (!source || source->tag!=DISPATCH_TAG || !copy || !out)
        return THERON_POSE_DISPATCH_INVALID;
    TheronV1ScenePosePostcopyRoute route=theron_v1_scene_pose_postcopy(
        &source->postcopy,copy,&result.postcopy);
    if (route==THERON_POSE_POSTCOPY_INVALID) return THERON_POSE_DISPATCH_INVALID;
    if (route==THERON_POSE_POSTCOPY_SKIP_C2DC) {
        *out=result;
        return THERON_POSE_DISPATCH_SKIP_C2DC;
    }
    if (route==THERON_POSE_POSTCOPY_CALL_C70C) {
        *out=result;
        return THERON_POSE_DISPATCH_CALL_C70C;
    }
    if (!live || live->base_0000!=copy->base_0000 ||
        live->decimal_mode!=copy->decimal_mode)
        return THERON_POSE_DISPATCH_INVALID;
    TheronV1ScenePoseDirectionLive mapped=*live;
    mapped.mpr3=result.postcopy.mpr3;
    if (!theron_v1_scene_pose_dispatch_resume(source,&mapped,view,ctx,&result))
        return THERON_POSE_DISPATCH_INVALID;
    *out=result;
    return THERON_POSE_DISPATCH_DRAW;
}
