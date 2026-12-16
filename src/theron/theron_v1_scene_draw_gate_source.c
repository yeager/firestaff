#include "theron_v1_scene_draw_gate_source.h"

bool theron_v1_scene_cold_allocate_source(uint8_t *mode,
    TheronV1SceneColdAllocator allocator, void *context)
{
    if (!mode || !allocator) return false;
    ++*mode;
    bool result = allocator(context);
    *mode = 0;
    return result;
}

bool theron_v1_scene_draw_gate_source(TheronV1SceneDrawGate *state,
    bool decimal_mode, TheronV1SceneDrawGateCall *call)
{
    if (!state || !call || decimal_mode) return false;
    TheronV1SceneDrawGateCall result;
    if (!state->mode) {
        result = (TheronV1SceneDrawGateCall){
            THERON_SCENE_DRAW_GATE_CALL_C002, state->index_00ba, 0, 0, false
        };
    } else {
        /* $CD3F: STA $BB; LDA $DA; SEC; SBC #$01; STA $BA.
         * $BB=$A0 fails CMP #$A2, so the branch reaches STZ busy. */
        state->selector_00bb = 0xa0u;
        state->index_00ba = (uint8_t)(state->count_00da - 1u);
        state->busy = 0;
        result = (TheronV1SceneDrawGateCall){
            THERON_SCENE_DRAW_GATE_CALL_50AF, state->x_0040, state->y_0041,
            state->direction_003f, true
        };
    }
    *call = result;
    return true;
}
