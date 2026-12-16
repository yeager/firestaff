#ifndef THERON_V1_SCENE_INPUT_DISPATCH_H
#define THERON_V1_SCENE_INPUT_DISPATCH_H
#include "theron_v1_scene_input_action.h"

typedef struct { bool ready, jp; } TheronV1SceneInputDispatchSource;

/* Authenticate the regional $D353/$D361 through mode-store sequence. */
bool theron_v1_scene_input_dispatch_read(const uint8_t *,size_t,const char *,
    TheronV1SceneInputDispatchSource *);

typedef struct {
    TheronV1SceneDirectionGate gate;
    uint8_t c7,c8,c9,ca,cb;
    uint8_t sprite_y_2e3a; /* US $2E3B */
} TheronV1SceneInputDispatchState;

typedef enum {
    THERON_INPUT_DISPATCH_INVALID=-1,
    THERON_INPUT_DISPATCH_CHECK_CURRENT, /* $D3BC/$D3CA calls $D4EC */
    THERON_INPUT_DISPATCH_IDLE,          /* $D41A/$D428 */
    THERON_INPUT_DISPATCH_SEARCH,        /* $D3B5/$D3C3 calls $D479/$D487 */
    THERON_INPUT_DISPATCH_CHECK_TURN     /* $D394/$D3A2 calls $D4EC */
} TheronV1SceneInputDispatchRoute;

/* Enter after THERON_DIRECTION_CONTINUE at $D353/$D361. Supply the live
 * $C7..$CB bytes. CHECK_TURN continues with the existing turn-check owner.
 * CHECK_CURRENT continues with the $D4EC result and its source branch.
 * SEARCH has stored $290D and cleared sprite Y when the mode is 5.
 * Only writes in this bounded source segment are applied. Failure is atomic.
 */
TheronV1SceneInputDispatchRoute theron_v1_scene_input_dispatch(
    const TheronV1SceneInputDispatchSource *,TheronV1SceneInputDispatchState *);
#endif
