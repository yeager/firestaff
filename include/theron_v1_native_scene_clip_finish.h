#ifndef THERON_V1_NATIVE_SCENE_CLIP_FINISH_H
#define THERON_V1_NATIVE_SCENE_CLIP_FINISH_H
#include "theron_v1_scene_cold_host.h"
typedef struct {
    uint8_t clip[204],continuation[179],multiply[37];
    uint16_t multiply_pc;
    uint32_t tag;
} TheronV1NativeSceneClipFinishSource;
bool theron_v1_native_scene_clip_finish_read(const uint8_t *,size_t,const char *,
    TheronV1NativeSceneClipFinishSource *);
typedef enum {
    THERON_NATIVE_CLIP_FINISH_INVALID=-1,
    THERON_NATIVE_CLIP_FINISH_STEP,
    THERON_NATIVE_CLIP_FINISH_REJECT,
    THERON_NATIVE_CLIP_FINISH_DRAW
} TheronV1NativeSceneClipFinishResult;
/* Execute $C407 through the clip continuation and its nested source routines.
 * A nonlocal rejection or a successful $C4AA RTS returns to $C1E5.
 * The caller owns clock advancement, IRQ sampling, and subsequent rendering. */
TheronV1NativeSceneClipFinishResult theron_v1_native_scene_clip_finish_step(
    const TheronV1NativeSceneClipFinishSource *,TheronV1SceneColdMappedBus *,
    TheronV1ColdCpu *,unsigned *cycles);
#endif
