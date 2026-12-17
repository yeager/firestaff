#ifndef THERON_V1_NATIVE_SCENE_CLIP_ENTRY_H
#define THERON_V1_NATIVE_SCENE_CLIP_ENTRY_H
#include "theron_v1_scene_cold_host.h"
typedef struct { uint8_t code[64]; uint32_t tag; } TheronV1NativeSceneClipEntrySource;
bool theron_v1_native_scene_clip_entry_read(const uint8_t *,size_t,const char *,
    TheronV1NativeSceneClipEntrySource *);
typedef enum {
    THERON_NATIVE_CLIP_ENTRY_INVALID=-1,
    THERON_NATIVE_CLIP_ENTRY_STEP,
    THERON_NATIVE_CLIP_ENTRY_MAPPER
} TheronV1NativeClipEntryResult;
/* Execute $C39E TAI, JSR and $C200 classification up to $C240.
 * At MAPPER the next JSR is unexecuted. Caller owns clocks and IRQs.
 * MPR2=$68, MPR6=$69; binary mode and T clear. */
TheronV1NativeClipEntryResult theron_v1_native_scene_clip_entry_step(
    const TheronV1NativeSceneClipEntrySource *,TheronV1SceneColdMappedBus *,
    TheronV1ColdCpu *,unsigned *cycles);
#endif
