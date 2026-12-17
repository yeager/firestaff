#ifndef THERON_V1_SCENE_CLIP_PIPELINE_H
#define THERON_V1_SCENE_CLIP_PIPELINE_H

#include "theron_v1_scene_clip_prefix.h"
#include "theron_v1_scene_clip_finish.h"

typedef struct {
    TheronV1SceneClipSource prefix;
    TheronV1SceneClipFinishSource finish;
    uint32_t tag;
} TheronV1SceneClipPipelineSource;

bool theron_v1_scene_clip_pipeline_read(const uint8_t *track, size_t size,
    const char *md5, TheronV1SceneClipPipelineSource *out);

/* Resume $C39E at $C3A8 after the caller has executed $C200.
 * Run the prefix and remaining clipping in source order. The returned
 * accumulator is the $C39E result for $C1E5. The caller owns live mappings,
 * stack, flags and timing. Invalid arguments leave the bus unchanged. */
bool theron_v1_scene_clip_pipeline_run(
    const TheronV1SceneClipPipelineSource *source,
    const TheronV1BitmapBlockBus *bus, uint8_t y, bool decimal_mode,
    uint8_t *accumulator);
#endif
