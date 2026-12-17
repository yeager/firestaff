#include "theron_v1_scene_clip_pipeline.h"

#define PIPELINE_TAG UINT32_C(0x43504c31)

bool theron_v1_scene_clip_pipeline_read(const uint8_t *track, size_t size,
    const char *md5, TheronV1SceneClipPipelineSource *out)
{
    TheronV1SceneClipPipelineSource s={0};
    if (!out ||
        !theron_v1_scene_clip_source_read(track,size,md5,&s.prefix) ||
        !theron_v1_scene_clip_finish_source_read(track,size,md5,&s.finish))
        return false;
    s.tag=PIPELINE_TAG;
    *out=s;
    return true;
}

bool theron_v1_scene_clip_pipeline_run(
    const TheronV1SceneClipPipelineSource *source,
    const TheronV1BitmapBlockBus *bus, uint8_t y, bool decimal,
    uint8_t *accumulator)
{
    TheronV1SceneClipPrefixResult prefix;
    TheronV1SceneClipFinishAction finish;
    if (!source || source->tag!=PIPELINE_TAG || !bus || !bus->read ||
        !bus->write || !accumulator || decimal) return false;
    if (!theron_v1_scene_clip_prefix(&source->prefix,bus,y,false,&prefix))
        return false;
    if (prefix.action==THERON_CLIP_REJECT_RETURN) {
        *accumulator=0;
        return true;
    }
    if (!theron_v1_scene_clip_finish(&source->finish,bus,false,&finish))
        return false;
    *accumulator=finish==THERON_CLIP_FINISH_DRAW ? 1u : 0u;
    return true;
}
