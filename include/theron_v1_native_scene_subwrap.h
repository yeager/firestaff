#ifndef THERON_V1_NATIVE_SCENE_SUBWRAP_H
#define THERON_V1_NATIVE_SCENE_SUBWRAP_H
#include "theron_v1_native_scene_subbody.h"
typedef struct { uint8_t code[57]; uint16_t pc; uint32_t tag; }
    TheronV1NativeSceneSubwrapSource;
bool theron_v1_native_scene_subwrap_read(const uint8_t *,size_t,const char *,
    TheronV1NativeSceneSubwrapSource *);
typedef enum {
    THERON_NATIVE_SUBWRAP_INVALID=-1, THERON_NATIVE_SUBWRAP_STEP,
    THERON_NATIVE_SUBWRAP_CAMERA, THERON_NATIVE_SUBWRAP_TILE,
    THERON_NATIVE_SUBWRAP_DYNAMIC, THERON_NATIVE_SUBWRAP_RESUME
} TheronV1NativeSceneSubwrapResult;
/* Continue the regional wrapper after $A01B. Each CALL result has
 * *already* pushed its live JSR frame. RESUME has jumped to the regional
 * far-return helper. Caller owns clocks, IRQs and the called bodies. */
TheronV1NativeSceneSubwrapResult theron_v1_native_scene_subwrap_step(
    const TheronV1NativeSceneSubwrapSource *,TheronV1SceneColdMappedBus *,
    TheronV1ColdCpu *,unsigned *);
#endif
