#include "theron_v1_scene_direction_step.h"
#include <assert.h>
#include <string.h>

int main(void)
{
    for (unsigned stage = 0; stage < 4; ++stage)
        for (unsigned dir = 0; dir < 4; ++dir)
            for (unsigned ba = 0; ba < 256; ++ba) {
                TheronV1SceneDirectionState state, expected;
                bool draw = false;
                memset(&state, 0x55, sizeof state);
                state.direction[stage] = (uint8_t)dir;
                expected = state;
                expected.flags[stage] |= 2;
                expected.scratch_8a = (uint8_t)(4 * dir);
                expected.rows[stage + 4 * dir] = (uint8_t)(0x60 + ba);
                expected.rows[stage + 4 * dir + 4] = 0;
                expected.direction[stage] = (uint8_t)((dir + 1) & 3);
                assert(theron_v1_scene_direction_step(&state, stage, ba,
                    THERON_SCENE_DIRECTION_INCREMENT, false, &draw) && draw);
                assert(!memcmp(&state, &expected, sizeof state));
                memset(&state, 0x55, sizeof state);
                state.direction[stage] = (uint8_t)dir;
                expected = state;
                unsigned next = (dir + 3) & 3;
                expected.direction[stage] = (uint8_t)next;
                expected.scratch_8a = (uint8_t)(4 * next);
                expected.rows[stage + 4 * next] = 0;
                assert(theron_v1_scene_direction_step(&state, stage, ba,
                    THERON_SCENE_DIRECTION_DECREMENT, false, &draw) && draw);
                assert(!memcmp(&state, &expected, sizeof state));
                state.rows[stage] = 0;
                expected = state;
                assert(theron_v1_scene_direction_step(&state, stage, ba,
                    THERON_SCENE_DIRECTION_DECREMENT, false, &draw) && !draw);
                assert(!memcmp(&state, &expected, sizeof state));
                draw = true;
                assert(!theron_v1_scene_direction_step(&state, stage, ba,
                    THERON_SCENE_DIRECTION_INCREMENT, true, &draw));
                assert(draw && !memcmp(&state, &expected, sizeof state));
            }
    for (unsigned stage = 0; stage < 4; ++stage)
        for (unsigned selector = 0; selector < 256; ++selector) {
            TheronV1SceneDirectionState state, expected;
            memset(&state, 0x55, sizeof state);
            expected = state;
            if (selector != 3) {
                expected.rows[stage] = 0;
                expected.direction[stage] = 0;
            }
            bool draw = false;
            assert(theron_v1_scene_direction_reset(&state, stage, selector, &draw));
            assert(draw == (selector != 3) && !memcmp(&state, &expected, sizeof state));
        }
    return 0;
}
