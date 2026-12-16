#ifndef THERON_V1_SCENE_QUEUE_DISPATCH_H
#define THERON_V1_SCENE_QUEUE_DISPATCH_H
#include "theron_v1_scene_ccbe_return.h"

typedef struct {
    TheronV1SceneCcbeSource ccbe;
    bool ready;
} TheronV1SceneQueueSource;

bool theron_v1_scene_queue_read(const uint8_t *,size_t,const char *,
    TheronV1SceneQueueSource *);
typedef enum {
    THERON_QUEUE_INVALID=-1,
    THERON_QUEUE_CONTINUE_CCBE,
    THERON_QUEUE_IRQ_DONE
} TheronV1SceneQueueRoute;

/* At the IRQ's pending $CC4D call. Queue and $2911 are live caller
 * shadows. A nonbinary in-range path yields $CCBE with entry populated.
 * Otherwise the supported path returns through the IRQ. The caller
 * owns divide scratch and CPU state. Invalid inputs leave state unchanged. */
TheronV1SceneQueueRoute theron_v1_scene_queue_dispatch(
    const TheronV1SceneQueueSource *,TheronV1SceneLiveIrq *,
    TheronV1ScenePendingInput *,TheronV1SceneCc88Queue *,uint8_t value_2911,
    bool binary_mode,TheronV1SceneCcbeEntry *entry);
#endif
