#include "theron_v1_scene_live_stages.h"
#include <string.h>

bool theron_v1_scene_stage_visibility(const TheronV1SceneStageSlot slots[4],
    uint8_t active_count, uint8_t visibility[4])
{
    uint8_t next[4] = {0};
    if (!slots || !visibility || active_count > 4u) return false;
    for (unsigned i = 0; i < active_count; ++i)
        next[i] = (uint8_t)((slots[i].bound_2977 | slots[i].bound_297b) != 0);
    memcpy(visibility, next, sizeof next);
    return true;
}

bool theron_v1_scene_stage_mark_ce55(TheronV1SceneStageSlot slots[4],
    uint8_t stage)
{
    if (!slots || stage >= 4u) return false;
    slots[stage].flags |= 0x5bu;
    return true;
}

bool theron_v1_scene_stage_dispatch_start(
    const TheronV1SceneStageSlot slots[4], uint8_t active_count,
    uint8_t stage, uint8_t db, TheronV1SceneDispatch *dispatch)
{
    TheronV1SceneDispatch next;
    if (!slots || !dispatch || stage >= active_count || active_count > 4u)
        return false;
    const TheronV1SceneStageSlot *slot = &slots[stage];
    if (!theron_v1_scene_dispatch_begin(&next, stage, active_count,
            slot->flags, slot->bound_2977, slot->bound_297b))
        return false;
    if (next.action == THERON_SCENE_DISPATCH_5B97 &&
        !theron_v1_scene_dispatch_after_5b97(&next, (uint8_t)(stage + 1u == db)))
        return false;
    *dispatch = next;
    return true;
}
