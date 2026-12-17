#include "theron_v1_scene_object_entry.h"

#define ENTRY_TAG UINT32_C(0x4f454e31)

bool theron_v1_scene_object_entry_read(const uint8_t *track,size_t size,
    const char *md5,TheronV1SceneObjectEntrySource *out)
{
    TheronV1SceneObjectEntrySource s={0};
    if (!out || !theron_v1_scene_object_call_read(track,size,md5,&s.call) ||
        !theron_v1_scene_object_render_read(track,size,md5,&s.render)) return false;
    s.tag=ENTRY_TAG;
    *out=s;
    return true;
}

TheronV1SceneObjectEntryAction theron_v1_scene_object_entry_begin(
    const TheronV1SceneObjectEntrySource *s,const TheronV1SceneTileSetup *setup,
    const Theron_V1_World *world,uint8_t *ram,size_t size,
    const TheronV1BitmapBlockBus *bus,TheronV1SceneMapMpr map,
    uint8_t mpr5,uint8_t mpr6,bool decimal,TheronV1SceneObjectEntry *out,
    uint16_t *next)
{
    if (!s || s->tag!=ENTRY_TAG || !setup || !world || !ram || size<8192u ||
        !bus || !bus->read || !bus->write || !bus->map_mpr5 || !map ||
        !out || !next || decimal || mpr5!=0x70u || mpr6!=0x69u)
        return THERON_OBJECT_ENTRY_INVALID;
    TheronV1SceneObjectEntry r={0};
    if (!theron_v1_scene_object_call_begin(&s->call,setup,world,mpr5,ram,size,&r.call))
        return THERON_OBJECT_ENTRY_INVALID;
    if (r.call.next_pc!=0xc1dfu) {
        *next=r.call.next_pc; *out=r;
        return THERON_OBJECT_ENTRY_SKIP;
    }
    /* $C1DF's $5981 consumes the raw JSR return, not the inline address. */
    uint16_t ret=(uint16_t)(r.call.call_pc+2u);
    if (bus->read(bus->context,r.call.call_pc)!=0x20u ||
        bus->read(bus->context,(uint16_t)(r.call.call_pc+1u))!=0xdfu ||
        bus->read(bus->context,ret)!=0xc1u) return THERON_OBJECT_ENTRY_INVALID;
    for (unsigned i=0;i<r.call.inline_size;++i)
        if (bus->read(bus->context,(uint16_t)(r.call.inline_pc+i))!=r.call.inline_bytes[i])
            return THERON_OBJECT_ENTRY_INVALID;
    TheronV1SceneObjectRenderAction a=theron_v1_scene_object_render_begin(
        &s->render,bus,map,ret,mpr5,false,&r.render,next);
    if (a==THERON_OBJECT_RENDER_INVALID) return THERON_OBJECT_ENTRY_INVALID;
    *out=r;
    if (a==THERON_OBJECT_RENDER_TILE) *next=0xc522u;
    return a==THERON_OBJECT_RENDER_TILE ? THERON_OBJECT_ENTRY_TILE :
                                         THERON_OBJECT_ENTRY_RETURN;
}
