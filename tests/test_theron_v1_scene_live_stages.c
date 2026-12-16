#include "theron_v1_scene_live_stages.h"
#include <assert.h>
#include <string.h>

int main(void)
{
    TheronV1SceneStageSlot slots[4] = {{0}};
    uint8_t visible[4];
    TheronV1SceneDispatch d;
    for (unsigned count = 0; count <= 4; ++count) {
        for (unsigned mask = 0; mask < 256; ++mask) {
            for (unsigned i = 0; i < 4; ++i) {
                slots[i].bound_2977 = (mask & (1u << i)) ? 0x80 : 0;
                slots[i].bound_297b = (mask & (16u << i)) ? 0x01 : 0;
            }
            assert(theron_v1_scene_stage_visibility(slots, count, visible));
            for (unsigned i = 0; i < 4; ++i)
                assert(visible[i] == (i < count && ((mask & (17u << i)) != 0)));
        }
    }
    memset(visible, 0x55, sizeof visible);
    assert(!theron_v1_scene_stage_visibility(slots, 5, visible));
    for (unsigned i = 0; i < 4; ++i) assert(visible[i] == 0x55);
    assert(!theron_v1_scene_stage_mark_ce55(slots, 4));
    for (unsigned stage = 0; stage < 4; ++stage) {
        for (unsigned flags = 0; flags < 256; ++flags) {
            slots[stage].flags = flags;
            assert(theron_v1_scene_stage_mark_ce55(slots, stage));
            assert(slots[stage].flags == (flags | 0x5b));
            slots[stage].flags = flags;
            for (unsigned db = 0; db < 256; ++db) {
                assert(theron_v1_scene_stage_dispatch_start(slots, 4, stage, db, &d));
                assert(d.flags == flags);
                if (!flags) assert(d.action == THERON_SCENE_DISPATCH_RETURN);
                else {
                    assert(d.selector == (stage + 1 == db));
                    if (!(flags & 0x10)) assert(d.action == THERON_SCENE_DISPATCH_DA5B);
                    else assert(d.action == ((slots[stage].bound_2977 |
                        slots[stage].bound_297b) ? THERON_SCENE_DISPATCH_CASE1 :
                        THERON_SCENE_DISPATCH_DA44));
                }
            }
        }
    }
    memset(&d, 0x55, sizeof d);
    TheronV1SceneDispatch before = d;
    assert(!theron_v1_scene_stage_dispatch_start(slots, 0, 0, 0, &d));
    assert(!theron_v1_scene_stage_dispatch_start(slots, 5, 0, 0, &d));
    assert(!memcmp(&d, &before, sizeof d));
    slots[0].flags = 4;
    slots[0].bound_2977 = 0xaf;
    slots[0].bound_297b = 0;
    assert(theron_v1_scene_stage_mark_ce55(slots, 0));
    assert(theron_v1_scene_stage_dispatch_start(slots, 1, 0, 0, &d));
    assert(d.flags == 0x5f && d.selector == 0 && d.action == THERON_SCENE_DISPATCH_CASE1);
    assert(theron_v1_scene_stage_visibility(slots, 1, visible));
    assert(!memcmp(visible, (uint8_t[]){1,0,0,0}, 4));
    return 0;
}
