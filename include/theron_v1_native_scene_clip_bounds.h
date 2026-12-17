#ifndef THERON_V1_NATIVE_SCENE_CLIP_BOUNDS_H
#define THERON_V1_NATIVE_SCENE_CLIP_BOUNDS_H
#include "theron_v1_scene_cold_host.h"
typedef struct { uint8_t bounds[0x50],flip[19]; uint32_t tag; }
    TheronV1NativeSceneClipBoundsSource;
bool theron_v1_native_scene_clip_bounds_read(const uint8_t *,size_t,const char *,
    TheronV1NativeSceneClipBoundsSource *);
typedef enum {
    THERON_NATIVE_CLIP_BOUNDS_INVALID=-1,
    THERON_NATIVE_CLIP_BOUNDS_STEP,
    THERON_NATIVE_CLIP_BOUNDS_CONTINUE,
    THERON_NATIVE_CLIP_BOUNDS_RETURN
} TheronV1NativeClipBoundsResult;
/* Execute $C3A8..$C3F6 and nested $C2BF. CONTINUE stops at $C3F8
 * before the draw JSR. RETURN has consumed the outer caller frame.
 * Caller owns clock and interrupt arbitration. */
TheronV1NativeClipBoundsResult theron_v1_native_scene_clip_bounds_step(
    const TheronV1NativeSceneClipBoundsSource *,TheronV1SceneColdMappedBus *,
    TheronV1ColdCpu *,unsigned *cycles);
#endif
