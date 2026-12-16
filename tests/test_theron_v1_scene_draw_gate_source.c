#include "theron_v1_scene_draw_gate_source.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>

typedef struct { uint8_t mode, seen; bool result; } ColdCall;
static bool allocate(void *context)
{
    ColdCall *state = context;
    state->seen = state->mode;
    return state->result;
}

int main(void)
{
    for (unsigned initial = 0; initial < 256; ++initial) {
        for (unsigned result = 0; result < 2; ++result) {
            ColdCall call = {(uint8_t)initial, 0x55, result != 0};
            assert(!theron_v1_scene_cold_allocate_source(&call.mode, NULL, &call));
            assert(call.mode == initial && call.seen == 0x55);
            assert(theron_v1_scene_cold_allocate_source(&call.mode, allocate, &call)
                == call.result);
            assert(call.mode == 0 && call.seen == (uint8_t)(initial + 1u));
        }
    }
    for (unsigned mode = 0; mode < 256; ++mode) {
        for (unsigned count = 0; count < 256; ++count) {
            TheronV1SceneDrawGate state = {
                (uint8_t)mode, (uint8_t)count, 0x31, 0x72, 0x83, 0x40, 0x41, 3
            }, before = state;
            TheronV1SceneDrawGateCall call = {0}, old = call;
            assert(!theron_v1_scene_draw_gate_source(&state, true, &call));
            assert(!memcmp(&state, &before, sizeof state));
            assert(!memcmp(&call, &old, sizeof call));
            assert(theron_v1_scene_draw_gate_source(&state, false, &call));
            if (!mode) {
                assert(!memcmp(&state, &before, sizeof state));
                assert(call.route == THERON_SCENE_DRAW_GATE_CALL_C002);
                assert(call.x == 0x72 && !call.y_valid && call.a == 0);
            } else {
                assert(state.selector_00bb == 0xa0 && state.busy == 0);
                assert(state.index_00ba == (uint8_t)(count - 1u));
                assert(state.mode == before.mode && state.count_00da == before.count_00da);
                assert(call.route == THERON_SCENE_DRAW_GATE_CALL_50AF);
                assert(call.x == 0x40 && call.y == 0x41 && call.a == 3 && call.y_valid);
            }
        }
    }
    puts("PASS: source draw gate routes and byte arithmetic");
    return 0;
}
