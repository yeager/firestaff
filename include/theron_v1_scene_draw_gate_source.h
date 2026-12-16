#ifndef THERON_V1_SCENE_DRAW_GATE_SOURCE_H
#define THERON_V1_SCENE_DRAW_GATE_SOURCE_H

#include <stdbool.h>
#include <stdint.h>

/* Live source bytes at JP $CC9A / US $CCAD. The caller owns entry into
 * this dispatch, the $C002 call, and all work after the returned boundary. */
typedef struct {
    uint8_t mode, count_00da, selector_00bb, index_00ba, busy;
    uint8_t x_0040, y_0041, direction_003f;
} TheronV1SceneDrawGate;

typedef enum {
    THERON_SCENE_DRAW_GATE_INVALID = -1,
    THERON_SCENE_DRAW_GATE_CALL_C002 = 0,
    THERON_SCENE_DRAW_GATE_CALL_50AF = 1
} TheronV1SceneDrawGateRoute;

typedef struct {
    TheronV1SceneDrawGateRoute route;
    uint8_t x, y, a;
    bool y_valid;
} TheronV1SceneDrawGateCall;

/* The $41FC/$4205 cold allocation call brackets the allocator with
 * INC/STZ $2EFB (US $41FF/$4208, $2EFC). The callback executes the
 * source allocator with the live mode byte visible. The byte is cleared
 * when the callback returns, including when it reports failure. */
typedef bool (*TheronV1SceneColdAllocator)(void *context);
bool theron_v1_scene_cold_allocate_source(uint8_t *mode,
    TheronV1SceneColdAllocator allocator, void *context);

/* $CC9A tests $2EFB (US $CCAD tests $2EFC). With zero it calls
 * $C002 using X=$BA and leaves the modeled bytes untouched. Otherwise
 * $CCA5/$CCB8 enters $CD3F/$CD52 with A=$A0, writes $BB and $BA,
 * and clears the regional busy byte before the call to $50AF/$50B4.
 * Binary arithmetic only. Failure leaves state and output unchanged.
 * The returned registers describe the next call, before it executes. */
bool theron_v1_scene_draw_gate_source(TheronV1SceneDrawGate *state,
    bool decimal_mode, TheronV1SceneDrawGateCall *call);

#endif
