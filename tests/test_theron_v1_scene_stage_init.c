#include "theron_v1_scene_stage_init.h"
#include <assert.h>
#include <string.h>

int main(void)
{
    TheronV1SceneStageSlot slots[5], before[5];
    memset(slots, 0x55, sizeof slots);
    memcpy(before, slots, sizeof slots);
    assert(!theron_v1_scene_stage_init_direction(NULL, 5, 0, 0, 1));
    assert(!theron_v1_scene_stage_init_direction(slots, 5, 6, 0, 1));
    assert(!theron_v1_scene_stage_init_direction(slots, 5, 0, 5, 1));
    assert(!theron_v1_scene_stage_init_direction(slots, 5, 128, 0, 1));
    assert(!memcmp(slots, before, sizeof slots));
    /* Cold JP: DA=0, $3F=1, X=0. */
    assert(theron_v1_scene_stage_init_direction(slots, 5, 0, 0, 1));
    assert(slots[0].direction == 1 && slots[0].flags == 4 &&
           slots[0].initial_direction == 1 &&
           slots[0].bound_2977 == 0x55);
    for (unsigned base = 0; base < 256; ++base)
        for (unsigned mask = 0; mask < 16; ++mask) {
            memset(slots, 0, sizeof slots);
            for (unsigned d = 0; d < 4; ++d) {
                slots[d].direction = d;
                if (mask & (1u << d)) {
                    if (d & 1u) slots[d].bound_297b = 1;
                    else slots[d].bound_2977 = 1;
                }
            }
            unsigned step = 0;
            while (step < 4 && (mask & (1u << ((base + step) & 3u))))
                ++step;
            assert(theron_v1_scene_stage_init_direction(slots, 5, 4, 4, base));
            assert(slots[4].direction == ((base + step) & 3u));
            assert(slots[4].initial_direction == base && slots[4].flags == 4);
        }
    /* A matching direction with both tested bytes zero is ignored. */
    memset(slots, 0, sizeof slots);
    slots[0].direction = 1;
    slots[1].direction = 1;
    slots[1].bound_297b = 1;
    assert(theron_v1_scene_stage_init_direction(slots, 5, 2, 2, 1));
    assert(slots[2].direction == 2);
    return 0;
}
