#ifndef THERON_V1_NATIVE_SCENE_DRAW_PREFIX_H
#define THERON_V1_NATIVE_SCENE_DRAW_PREFIX_H
#include "theron_v1_scene_cold_host.h"

typedef struct {
    uint8_t caller[18],clip[25],reject[5];
    uint32_t tag;
} TheronV1NativeSceneDrawPrefixSource;
bool theron_v1_native_scene_draw_prefix_read(const uint8_t *,size_t,const char *,
    TheronV1NativeSceneDrawPrefixSource *);
typedef enum {
    THERON_NATIVE_DRAW_PREFIX_INVALID=-1,
    THERON_NATIVE_DRAW_PREFIX_STEP,
    THERON_NATIVE_DRAW_PREFIX_CLIP_CALL,
    THERON_NATIVE_DRAW_PREFIX_RETURN
} TheronV1NativeDrawPrefixResult;
/* Execute $C3F8, its $C2D2 helper, and the $C3FB continuation.
 * CLIP_CALL has pushed the $C407 JSR frame and entered $C2EB.
 * RETURN is the helper's nonlocal rejection, which consumes both
 * its own JSR frame and the outer $C39E frame. Caller owns clocks/IRQs. */
TheronV1NativeDrawPrefixResult theron_v1_native_scene_draw_prefix_step(
    const TheronV1NativeSceneDrawPrefixSource *,TheronV1SceneColdMappedBus *,
    TheronV1ColdCpu *,unsigned *cycles);
#endif
