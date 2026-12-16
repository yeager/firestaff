#ifndef THERON_V1_SCENE_CC80_RETURN_H
#define THERON_V1_SCENE_CC80_RETURN_H
#include "theron_v1_scene_cc4d_return.h"

typedef struct {
    TheronV1SceneCc4dSource cc4d;
    bool ready;
} TheronV1SceneCc80Source;

bool theron_v1_scene_cc80_read(const uint8_t *,size_t,const char *,
    TheronV1SceneCc80Source *);

typedef enum {
    THERON_CC80_INVALID=-1,
    THERON_CC80_CONTINUE_CC88,
    THERON_CC80_IRQ_DONE
} TheronV1SceneCc80Route;

/* Continue a zero-pending $CC4D invocation. The caller supplies live
 * $2909 and $2908. Unequal indices leave the IRQ active at $CC88, with
 * A=0 and X=$2909. Equal indices return through the IRQ caller.
 * Invalid inputs leave the live objects unchanged. */
TheronV1SceneCc80Route theron_v1_scene_cc80_return(
    const TheronV1SceneCc80Source *,TheronV1SceneLiveIrq *,
    TheronV1ScenePendingInput *,uint8_t queue_read_2909,uint8_t queue_write_2908);
#endif
