#ifndef THERON_V1_SCENE_INPUT_SEARCH_H
#define THERON_V1_SCENE_INPUT_SEARCH_H

#include "theron_v1_scene_input_dispatch.h"
#include "theron_v1_scene_direction_check.h"

typedef struct {
    TheronV1SceneDirectionCheckReceipt check;
    bool returned;
    uint8_t return_a; /* meaningful only when returned */
} TheronV1SceneInputSearchReceipt;

/* Execute one pending $D479/$D487 check. The caller supplies the
 * currently mapped 8192-byte MPR3 view on every call. No bank or
 * special context is retained. The input and search mode/aux and
 * the sprite shadows must agree at entry. All changes are atomic
 * on INVALID. CHECK and TAIL_CHECK require another caller-scheduled
 * step. ZERO, ONE and TAIL_RESULT return to the original caller,
 * whose next operation remains caller-owned. */
TheronV1SceneSearchRoute theron_v1_scene_input_search_step(
    const TheronV1SceneDirectionCheckSource *,const uint8_t *mpr3,size_t size,
    const TheronV1SceneDirectionSpecialInputs *,
    TheronV1SceneInputDispatchState *,TheronV1SceneDirectionSprite *,
    TheronV1SceneSearchState *,TheronV1SceneInputSearchReceipt *);
#endif
