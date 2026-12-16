#ifndef THERON_V1_SCENE_DIRECTION_QUEUE_H
#define THERON_V1_SCENE_DIRECTION_QUEUE_H
#include "theron_v1_scene_direction_return.h"
#include "theron_v1_scene_queue_dispatch.h"

typedef struct {
    TheronV1SceneDirectionReturnSource direction;
    TheronV1SceneQueueSource queue;
    bool ready;
} TheronV1SceneDirectionQueueSource;

bool theron_v1_scene_direction_queue_read(const uint8_t *,size_t,const char *,
    TheronV1SceneDirectionQueueSource *);

/* At $D26B entry only, project its initial STA $2911. The caller owns
 * the remaining $D26B work and all subsequent writes to the shadow. */
bool theron_v1_scene_direction_queue_begin(const TheronV1SceneDirectionQueueSource *,
    TheronV1SceneDirectionSprite *);

typedef enum {
    THERON_DIRECTION_QUEUE_INVALID=-1,
    THERON_DIRECTION_QUEUE_CONTINUE_CCBE,
    THERON_DIRECTION_QUEUE_IRQ_DONE
} TheronV1SceneDirectionQueueRoute;

/* At the supported $D2F9 return, resume $D26B and the IRQ joypad
 * post-processor. If it calls $CC4D, dispatch the queue using the live
 * sprite's $2911 shadow. Other $D26B paths remain caller-owned.
 * Pending supplies the other live queue shadows. Its IRQ aliases are
 * refreshed after joypad post-processing. INVALID leaves inputs unchanged.
 * The queue projection excludes divide scratch and CPU registers. */
TheronV1SceneDirectionQueueRoute theron_v1_scene_direction_queue_return(
    const TheronV1SceneDirectionQueueSource *,TheronV1SceneLiveIrq *,
    const TheronV1SceneInputDispatchState *,const TheronV1SceneDirectionSprite *,
    TheronV1ScenePendingInput *,TheronV1SceneCc88Queue *,bool binary_mode,
    TheronV1SceneCcbeEntry *);
#endif
