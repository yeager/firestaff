#ifndef THERON_V1_SCENE_CC4D_RETURN_H
#define THERON_V1_SCENE_CC4D_RETURN_H
#include "theron_v1_scene_input_action.h"
#include "theron_v1_scene_live_irq_source.h"

typedef struct {
    TheronV1SceneInputActionSource action;
    bool ready,jp;
} TheronV1SceneCc4dSource;
bool theron_v1_scene_cc4d_read(const uint8_t *,size_t,const char *,
    TheronV1SceneCc4dSource *);

typedef enum {
    THERON_CC4D_INVALID=-1,
    THERON_CC4D_CONTINUE_CC80,
    THERON_CC4D_IRQ_DONE
} TheronV1SceneCc4dRoute;

/* At the IRQ's pending $CC4D call, supply the live pending shadows.
 * Nonzero pending takes the source's bounded return path and finishes
 * the IRQ. Zero pending leaves the invocation unchanged at $CC80,
 * with A=0, N=0, Z=1 on entry to that caller-owned continuation.
 * The caller owns bank mapping and any work at $CC80. Invalid inputs
 * leave all objects unchanged. */
TheronV1SceneCc4dRoute theron_v1_scene_cc4d_pending_return(
    const TheronV1SceneCc4dSource *,TheronV1SceneLiveIrq *,
    TheronV1ScenePendingInput *);
#endif
