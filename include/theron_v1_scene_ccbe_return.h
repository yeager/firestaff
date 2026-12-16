#ifndef THERON_V1_SCENE_CCBE_RETURN_H
#define THERON_V1_SCENE_CCBE_RETURN_H
#include "theron_v1_scene_cc9e_return.h"

typedef struct {
    TheronV1SceneCc9eSource cc9e;
    bool ready;
} TheronV1SceneCcbeSource;

bool theron_v1_scene_ccbe_read(const uint8_t *,size_t,const char *,
    TheronV1SceneCcbeSource *);

/* Project the in-range $CCBE path's queue write and IRQ return.
 * Requires binary arithmetic. This does not project the divide helper's
 * zero-page scratch writes or CPU registers. The caller owns those shadows.
 * False leaves the queue and IRQ unchanged. */
bool theron_v1_scene_ccbe_return(const TheronV1SceneCcbeSource *,
    TheronV1SceneLiveIrq *,TheronV1ScenePendingInput *,TheronV1SceneCc88Queue *,
    bool binary_mode);
#endif
