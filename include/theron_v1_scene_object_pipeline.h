#ifndef THERON_V1_SCENE_OBJECT_PIPELINE_H
#define THERON_V1_SCENE_OBJECT_PIPELINE_H

#include "theron_v1_scene_object_draw.h"
#include "theron_v1_scene_descriptor.h"
#include "theron_v1_scene_clip_pipeline.h"

typedef struct {
    TheronV1SceneObjectDrawSource draw;
    TheronV1SceneDescriptorSource descriptor;
    TheronV1SceneClipPipelineSource clip;
    uint32_t tag;
} TheronV1SceneObjectPipelineSource;

bool theron_v1_scene_object_pipeline_read(const uint8_t *track, size_t size,
    const char *md5, TheronV1SceneObjectPipelineSource *out);

/* Enter $C1DF, execute $C39E/$C200 and return through $C1E5.
 * A draw route leaves $C515 and its MPR5 ownership to the caller.
 * Complete that route with object_draw_after_draw. The caller supplies live
 * writable $C39F operands, mappings and the JSR return address. */
TheronV1SceneObjectDrawRoute theron_v1_scene_object_pipeline_begin(
    const TheronV1SceneObjectPipelineSource *source,
    const TheronV1BitmapBlockBus *bus, TheronV1SceneMapMpr map_mpr,
    uint16_t caller_return, bool decimal_mode, TheronV1SceneObjectDraw *state,
    uint8_t *mpr5, uint16_t *next_pc);
#endif
