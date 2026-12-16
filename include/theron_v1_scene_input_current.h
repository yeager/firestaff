#ifndef THERON_V1_SCENE_INPUT_CURRENT_H
#define THERON_V1_SCENE_INPUT_CURRENT_H
#include "theron_v1_scene_input_dispatch.h"
#include "theron_v1_scene_direction_check.h"

typedef struct { bool ready,jp; } TheronV1SceneInputCurrentSource;
/* Authenticate the $D3BC/$D3CA current-direction branch. */
bool theron_v1_scene_input_current_read(const uint8_t *,size_t,const char *,
    TheronV1SceneInputCurrentSource *);

typedef enum {
    THERON_INPUT_CURRENT_INVALID=-1,
    THERON_INPUT_CURRENT_OTHER, /* caller handles the original dispatch */
    THERON_INPUT_CURRENT_IDLE,  /* $D41A/$D428 */
    THERON_INPUT_CURRENT_RETURN, /* $D419/$D427 */
    THERON_INPUT_CURRENT_SEARCH  /* $D479/$D487 requests its first check */
} TheronV1SceneInputCurrentRoute;

/* Compose $D353 dispatch only when it selects the $D3BC current check.
 * Input, sprite and search scratch are caller-owned live shadows. On OTHER
 * or INVALID all outputs are unchanged. SEARCH initializes the search
 * continuation; IDLE and RETURN leave search unchanged. The caller owns
 * other dispatch branches and any subsequent search/mode processing.
 * No collision decision or movement is made. */
TheronV1SceneInputCurrentRoute theron_v1_scene_input_current(
    const TheronV1SceneInputCurrentSource *,
    const TheronV1SceneInputDispatchSource *,
    const TheronV1SceneDirectionCheckSource *,
    const uint8_t *mpr3,size_t size,const TheronV1SceneDirectionSpecialInputs *,
    TheronV1SceneInputDispatchState *,TheronV1SceneDirectionSprite *,
    TheronV1SceneSearchState *,TheronV1SceneDirectionCheckReceipt *);
#endif
