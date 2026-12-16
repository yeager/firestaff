#ifndef THERON_V1_SCENE_DIRECTION_RETURN_H
#define THERON_V1_SCENE_DIRECTION_RETURN_H

#include "theron_v1_scene_input_dispatch.h"
#include "theron_v1_scene_input_search.h"
#include "theron_v1_scene_live_irq_source.h"

typedef struct { bool ready,jp; } TheronV1SceneDirectionReturnSource;
bool theron_v1_scene_direction_return_read(const uint8_t *,size_t,const char *,
    TheronV1SceneDirectionReturnSource *);

/* Enter only when $D2F9 has returned to the $D27E continuation of
 * $D26B, with the live IRQ still awaiting its $D26B return.
 * Increment $2927, return through $D26B and resume the existing
 * joypad post-processor. The input state and sprite contain the latest
 * direction writes. The pad owns the live $28B8 and other IRQ shadows.
 * CALL_CC4D still requires the caller's bank mapping and execution.
 * INVALID leaves all objects unchanged. Other $D26B paths are excluded. */
TheronV1SceneLiveIrqResult theron_v1_scene_direction_return_irq(
    const TheronV1SceneDirectionReturnSource *,TheronV1SceneLiveIrq *,
    const TheronV1SceneInputDispatchState *,const TheronV1SceneDirectionSprite *);
#endif
