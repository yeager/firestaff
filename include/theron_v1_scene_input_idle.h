#ifndef THERON_V1_SCENE_INPUT_IDLE_H
#define THERON_V1_SCENE_INPUT_IDLE_H
#include "theron_v1_scene_input_current.h"
#include "theron_v1_scene_idle_dispatch.h"

typedef enum {
    THERON_INPUT_IDLE_INVALID=-1,
    THERON_INPUT_IDLE_OTHER,
    THERON_INPUT_IDLE_RETURN,
    THERON_INPUT_IDLE_SEARCH
} TheronV1SceneInputIdleRoute;

/* Compose the two $D41A/$D428 entries from input dispatch or the
 * current-direction check. Caller owns live $DB and $2E1C/$2E1D.
 * checked reports whether out contains a current-check receipt. When
 * false, out is untouched. SEARCH has initialized the source search
 * continuation even if the selected mode is 0 or $FF. The caller must
 * handle any subsequent unsupported check. OTHER and INVALID leave
 * all outputs unchanged. No movement or collision is performed. */
TheronV1SceneInputIdleRoute theron_v1_scene_input_idle(
    const TheronV1SceneInputCurrentSource *,
    const TheronV1SceneInputDispatchSource *,
    const TheronV1SceneDirectionCheckSource *,
    const TheronV1SceneIdleDispatchSource *,
    const uint8_t *mpr3,size_t size,const TheronV1SceneDirectionSpecialInputs *,
    uint8_t zp_db,uint8_t visibility,
    TheronV1SceneInputDispatchState *,TheronV1SceneDirectionSprite *,
    TheronV1SceneSearchState *,TheronV1SceneDirectionCheckReceipt *out,bool *checked);
#endif
