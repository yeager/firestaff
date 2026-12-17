#ifndef THERON_V1_NATIVE_SCENE_CLIP_DESCRIPTOR_H
#define THERON_V1_NATIVE_SCENE_CLIP_DESCRIPTOR_H
#include "theron_v1_scene_cold_host.h"
typedef struct { uint8_t code[0x78]; uint32_t tag; } TheronV1NativeSceneClipDescriptorSource;
bool theron_v1_native_scene_clip_descriptor_read(const uint8_t *,size_t,const char *,
    TheronV1NativeSceneClipDescriptorSource *);
typedef enum {
    THERON_NATIVE_CLIP_DESCRIPTOR_INVALID=-1,
    THERON_NATIVE_CLIP_DESCRIPTOR_STEP,
    THERON_NATIVE_CLIP_DESCRIPTOR_RETURN
} TheronV1NativeClipDescriptorResult;
/* Execute $C247..$C2BE after the mapper calls. RETURN consumes the live
 * caller frame. Caller owns clocks and IRQ sampling. */
TheronV1NativeClipDescriptorResult theron_v1_native_scene_clip_descriptor_step(
    const TheronV1NativeSceneClipDescriptorSource *,TheronV1SceneColdMappedBus *,
    TheronV1ColdCpu *,unsigned *cycles);
#endif
