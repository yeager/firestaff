#ifndef THERON_V1_NATIVE_SCENE_CLIP_MAPPER_H
#define THERON_V1_NATIVE_SCENE_CLIP_MAPPER_H
#include "theron_v1_scene_cold_host.h"
typedef struct { uint8_t calls[7],mapper[20]; uint16_t mapper_pc; uint32_t tag; }
    TheronV1NativeSceneClipMapperSource;
bool theron_v1_native_scene_clip_mapper_read(const uint8_t *,size_t,const char *,
    TheronV1NativeSceneClipMapperSource *);
typedef enum {
    THERON_NATIVE_CLIP_MAPPER_INVALID=-1,
    THERON_NATIVE_CLIP_MAPPER_STEP,
    THERON_NATIVE_CLIP_MAPPER_DONE
} TheronV1NativeClipMapperResult;
/* Execute $C240 and $C244 and their source mapper callees. DONE leaves
 * $C247 unexecuted. Caller owns clocks and IRQ sampling. */
TheronV1NativeClipMapperResult theron_v1_native_scene_clip_mapper_step(
    const TheronV1NativeSceneClipMapperSource *,TheronV1SceneColdMappedBus *,
    TheronV1ColdCpu *,unsigned *cycles);
#endif
