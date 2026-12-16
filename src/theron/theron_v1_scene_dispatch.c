#include "theron_v1_scene_dispatch.h"

bool theron_v1_scene_dispatch_begin(TheronV1SceneDispatch *dispatch,
    uint8_t stage, uint8_t stage_count, uint8_t flags,
    uint8_t bound_low, uint8_t bound_high)
{
    if (!dispatch || !stage_count || stage_count > 8u || stage >= stage_count)
        return false;
    *dispatch = (TheronV1SceneDispatch){
        stage, flags, 0, bound_low, bound_high,
        flags ? THERON_SCENE_DISPATCH_5B97 : THERON_SCENE_DISPATCH_RETURN
    };
    return true;
}

bool theron_v1_scene_dispatch_after_5b97(TheronV1SceneDispatch *dispatch,
    uint8_t selector)
{
    if (!dispatch || dispatch->action != THERON_SCENE_DISPATCH_5B97)
        return false;
    dispatch->selector = selector;
    if (!(dispatch->flags & 0x10u))
        dispatch->action = THERON_SCENE_DISPATCH_DA5B;
    else if (!(dispatch->bound_low | dispatch->bound_high))
        dispatch->action = THERON_SCENE_DISPATCH_DA44;
    else
        dispatch->action = THERON_SCENE_DISPATCH_CASE1;
    return true;
}

bool theron_v1_scene_dispatch_after_case1(TheronV1SceneDispatch *dispatch,
    uint8_t post_selector, uint8_t post_flags)
{
    if (!dispatch || dispatch->action != THERON_SCENE_DISPATCH_CASE1)
        return false;
    dispatch->selector = post_selector;
    dispatch->flags = post_flags;
    if (post_selector) {
        dispatch->action = THERON_SCENE_DISPATCH_CASE2;
    } else {
        dispatch->flags |= 0xa3u;
        dispatch->action = THERON_SCENE_DISPATCH_DA5B;
    }
    return true;
}

bool theron_v1_scene_dispatch_after_case2(TheronV1SceneDispatch *dispatch,
    uint8_t post_flags)
{
    if (!dispatch || dispatch->action != THERON_SCENE_DISPATCH_CASE2)
        return false;
    dispatch->flags = post_flags | 0x02u;
    dispatch->action = THERON_SCENE_DISPATCH_DA5B;
    return true;
}
