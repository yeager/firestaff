#include "theron_v1_scene_direction_step.h"

bool theron_v1_scene_direction_step(TheronV1SceneDirectionState *state,
    uint8_t stage, uint8_t ba, TheronV1SceneDirectionStep step,
    bool decimal_mode, bool *draw)
{
    if (!state || !draw || stage >= 4u || state->direction[stage] >= 4u ||
        decimal_mode || (step != THERON_SCENE_DIRECTION_INCREMENT &&
                         step != THERON_SCENE_DIRECTION_DECREMENT))
        return false;
    uint8_t direction = state->direction[stage];
    if (step == THERON_SCENE_DIRECTION_DECREMENT && !state->rows[stage]) {
        *draw = false;
        return true;
    }
    if (step == THERON_SCENE_DIRECTION_INCREMENT) {
        /* $5BA3 sets bit 1. $5B8D indexes stage + 4*old direction. */
        state->flags[stage] |= 2u;
        state->scratch_8a = (uint8_t)(direction * 4u);
        unsigned index = stage + state->scratch_8a;
        state->rows[index] = (uint8_t)(0x60u + ba);
        state->rows[index + 4u] = 0;
        state->direction[stage] = (uint8_t)((direction + 1u) & 3u);
    } else {
        /* $4941 decrements first, then $5B8D indexes the new direction. */
        direction = (uint8_t)((direction - 1u) & 3u);
        state->direction[stage] = direction;
        state->scratch_8a = (uint8_t)(direction * 4u);
        state->rows[stage + state->scratch_8a] = 0;
    }
    *draw = true;
    return true;
}

bool theron_v1_scene_direction_reset(TheronV1SceneDirectionState *state,
    uint8_t stage, uint8_t selector_result, bool *draw)
{
    if (!state || !draw || stage >= 4u) return false;
    *draw = selector_result != 3u;
    if (*draw) {
        state->rows[stage] = 0;
        state->direction[stage] = 0;
    }
    return true;
}
