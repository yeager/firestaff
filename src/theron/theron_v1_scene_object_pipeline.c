#include "theron_v1_scene_object_pipeline.h"

#define OBJECT_PIPELINE_TAG UINT32_C(0x4f504c31)

bool theron_v1_scene_object_pipeline_read(const uint8_t *track, size_t size,
    const char *md5, TheronV1SceneObjectPipelineSource *out)
{
    TheronV1SceneObjectPipelineSource s={0};
    if (!out || !theron_v1_scene_object_draw_read(track,size,md5,&s.draw) ||
        !theron_v1_scene_descriptor_source_read(track,size,md5,&s.descriptor) ||
        !theron_v1_scene_clip_pipeline_read(track,size,md5,&s.clip)) return false;
    s.tag=OBJECT_PIPELINE_TAG;
    *out=s;
    return true;
}

TheronV1SceneObjectDrawRoute theron_v1_scene_object_pipeline_begin(
    const TheronV1SceneObjectPipelineSource *s,
    const TheronV1BitmapBlockBus *bus, TheronV1SceneMapMpr map_mpr,
    uint16_t caller_return, bool decimal, TheronV1SceneObjectDraw *state,
    uint8_t *mpr5, uint16_t *next)
{
    uint8_t x,y,a;
    TheronV1SceneDescriptorResult descriptor;
    if (!s || s->tag!=OBJECT_PIPELINE_TAG || !bus || !bus->read || !bus->write ||
        !map_mpr || decimal || !state || !mpr5 || !next ||
        bus->read(bus->context,0xc39e)!=0xf3 ||
        bus->read(bus->context,0xc3a1)!=0x62 ||
        bus->read(bus->context,0xc3a2)!=0x20 ||
        bus->read(bus->context,0xc3a3)!=0x20 ||
        bus->read(bus->context,0xc3a4)!=0x00) return THERON_OBJECT_DRAW_INVALID;
    if (theron_v1_scene_object_draw_begin(&s->draw,bus,caller_return,false,
            state,&x,&y)!=THERON_OBJECT_DRAW_CALL_C39E ||
        !theron_v1_scene_clip_prepare(&s->clip.prefix,bus,false) ||
        !theron_v1_scene_descriptor_decode(&s->descriptor,bus,map_mpr,x,y,false,
            &descriptor) ||
        !theron_v1_scene_clip_pipeline_run(&s->clip,bus,descriptor.y,false,&a))
        return THERON_OBJECT_DRAW_INVALID;
    return theron_v1_scene_object_draw_after_clip(bus,state,a,mpr5,next);
}
