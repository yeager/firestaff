#include "theron_v1_scene_object_draw.h"
#include "theron_v1_scene_media_internal.h"

#include <string.h>

#define DRAW_TAG UINT32_C(0x4f445231)

static bool bus_valid(const TheronV1BitmapBlockBus *bus)
{
    return bus && bus->read && bus->write;
}

static uint8_t read_zp(const TheronV1BitmapBlockBus *bus, unsigned a)
{
    return bus->read(bus->context, (uint16_t)(0x2000u + a));
}

static void write_zp(const TheronV1BitmapBlockBus *bus, unsigned a, uint8_t v)
{
    bus->write(bus->context, (uint16_t)(0x2000u + a), v);
}

bool theron_v1_scene_object_draw_read(const uint8_t *track, size_t size,
    const char *md5, TheronV1SceneObjectDrawSource *out)
{
    static const uint8_t entry[] = {
        0x20,0x81,0x59,0x20,0x9e,0xc3,0xf0,0x10,
        0x73,0x90,0x20,0x97,0x28,0x04,0x00,0x43,0x20,0x48,
        0x20,0x15,0xc5,0x68,0x53,0x20,0x20,0x17,0x59,
        0xad,0x2b,0x27,0x4c,0xa3,0x59
    };
    static const uint8_t enter[] = {
        0xfa,0x7a,0xe8,0xd0,0x01,0xc8,0x86,0x03,0x84,0x04,
        0xa6,0x01,0xa4,0x02,0x68,0x85,0x01,0x68,0x85,0x02,
        0x5a,0xda,0xa0,0x01,0xb1,0x01,0xaa,0xc8,0xb1,0x01,
        0xa8,0x6c,0x03,0x20
    };
    static const uint8_t finish[] = {
        0x9c,0x27,0x27,0x9c,0x20,0x27,0x9c,0x21,0x27,
        0xa9,0xff,0x8d,0x1b,0x27,0x60
    };
    static const uint8_t resume[] = {
        0x18,0x65,0x01,0x85,0x03,0x90,0x02,0xe6,0x02,0xa5,
        0x02,0x85,0x04,0x68,0x85,0x01,0x68,0x85,0x02,0x6c,
        0x03,0x20
    };
    uint8_t actual[sizeof enter], code[sizeof entry];
    if (!out || !md5 || strlen(md5) != 32u ||
        !theron_v1_track02_raw_bytes_match_md5(track,size,md5)) return false;
    bool jp=scene_media_jp(md5);
    bool us=!strcmp(md5,THERON_TRACK02_MD5_US_BIN) || scene_media_us_iso(md5);
    if (!jp && !us) return false;
    size_t base=jp ? 0x81800u : 0x82000u;
    if (!scene_media_copy_user(track,size,md5,base+8192u+0x1dfu,code,sizeof code))
        return false;
    uint8_t expected[sizeof entry];
    memcpy(expected,entry,sizeof expected);
    if (us) {
        expected[1]=0x83; expected[25]=0x19; expected[31]=0xa5;
    }
    if (memcmp(code,expected,sizeof code) ||
        !scene_media_copy_user(track,size,md5,base+(us ? 0x1983u : 0x1981u),
                               actual,sizeof enter) ||
        memcmp(actual,enter,sizeof enter) ||
        !scene_media_copy_user(track,size,md5,base+(us ? 0x1919u : 0x1917u),
                               actual,sizeof finish) ||
        memcmp(actual,finish,sizeof finish) ||
        !scene_media_copy_user(track,size,md5,base+(us ? 0x19a5u : 0x19a3u),
                               actual,sizeof resume) ||
        memcmp(actual,resume,sizeof resume)) return false;
    *out=(TheronV1SceneObjectDrawSource){.tag=DRAW_TAG,.us=us};
    return true;
}

TheronV1SceneObjectDrawRoute theron_v1_scene_object_draw_begin(
    const TheronV1SceneObjectDrawSource *source,
    const TheronV1BitmapBlockBus *bus, uint16_t caller_return,
    bool decimal, TheronV1SceneObjectDraw *state, uint8_t *x, uint8_t *y)
{
    if (!source || source->tag!=DRAW_TAG || !bus_valid(bus) || decimal ||
        !state || !x || !y) return THERON_OBJECT_DRAW_INVALID;
    TheronV1SceneObjectDraw s={0};
    s.saved_pointer=(uint16_t)(read_zp(bus,1u)|((unsigned)read_zp(bus,2u)<<8u));
    write_zp(bus,3u,0xe2u); write_zp(bus,4u,0xc1u);
    write_zp(bus,1u,(uint8_t)caller_return);
    write_zp(bus,2u,(uint8_t)(caller_return>>8u));
    *x=bus->read(bus->context,(uint16_t)(caller_return+1u));
    *y=bus->read(bus->context,(uint16_t)(caller_return+2u));
    s.pending=true;
    *state=s;
    return THERON_OBJECT_DRAW_CALL_C39E;
}

static TheronV1SceneObjectDrawRoute finish(const TheronV1BitmapBlockBus *bus,
    TheronV1SceneObjectDraw *state, uint16_t *next)
{
    /* $5917 clears the clipping shadows, then $59A3 advances $01/$02
     * by $272B and restores the pointer saved by $5981. */
    bus->write(bus->context,0x2727u,0);
    bus->write(bus->context,0x2720u,0);
    bus->write(bus->context,0x2721u,0);
    bus->write(bus->context,0x271bu,0xffu);
    uint8_t delta=bus->read(bus->context,0x272bu);
    unsigned lo=(unsigned)read_zp(bus,1u)+delta;
    write_zp(bus,3u,(uint8_t)lo);
    uint8_t hi=read_zp(bus,2u);
    if (lo>255u) { hi=(uint8_t)(hi+1u); write_zp(bus,2u,hi); }
    write_zp(bus,4u,hi);
    write_zp(bus,1u,(uint8_t)state->saved_pointer);
    write_zp(bus,2u,(uint8_t)(state->saved_pointer>>8u));
    *next=(uint16_t)(((unsigned)hi<<8u)|(uint8_t)lo);
    state->pending=false;
    state->awaiting_draw=false;
    return THERON_OBJECT_DRAW_RETURN;
}

TheronV1SceneObjectDrawRoute theron_v1_scene_object_draw_after_clip(
    const TheronV1BitmapBlockBus *bus, TheronV1SceneObjectDraw *state,
    uint8_t a, uint8_t *mpr5, uint16_t *next)
{
    if (!bus_valid(bus) || !state || !state->pending || state->awaiting_draw ||
        !mpr5 || !next) return THERON_OBJECT_DRAW_INVALID;
    if (!a) return finish(bus,state,next);
    for (unsigned i=0;i<4u;++i) {
        uint8_t v=bus->read(bus->context,(uint16_t)(0x2090u+i));
        bus->write(bus->context,(uint16_t)(0x2897u+i),v);
    }
    state->saved_mpr5=*mpr5;
    state->awaiting_draw=true;
    *next=0xc515u;
    return THERON_OBJECT_DRAW_CALL_C515;
}

TheronV1SceneObjectDrawRoute theron_v1_scene_object_draw_after_draw(
    const TheronV1BitmapBlockBus *bus, TheronV1SceneObjectDraw *state,
    uint8_t *mpr5, uint16_t *next)
{
    if (!bus_valid(bus) || !state || !state->pending || !state->awaiting_draw ||
        !mpr5 || !next) return THERON_OBJECT_DRAW_INVALID;
    *mpr5=state->saved_mpr5;
    return finish(bus,state,next);
}
