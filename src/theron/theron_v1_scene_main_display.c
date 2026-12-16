#include "theron_v1_scene_main_display.h"
#include "theron_v1_scene_media_internal.h"

#include <string.h>

#define DISPLAY_TAG UINT32_C(0x4d445350)

static bool check(const uint8_t *track, size_t size, const char *md5,
    size_t base, unsigned address, const uint8_t *expected, size_t length)
{
    uint8_t bytes[64];
    return length <= sizeof bytes &&
        scene_media_copy_user(track, size, md5, base + (address & 8191u),
                              bytes, length) &&
        !memcmp(bytes, expected, length);
}

bool theron_v1_scene_main_display_read(const uint8_t *track, size_t size,
    const char *md5, TheronV1SceneMainDisplaySource *out)
{
    static const uint8_t jp[] = {
        0xa9,0x08,0x20,0xfb,0x44,0x20,0x97,0xa0,0x20,0xc5,0x43,
        0xad,0xa0,0x27,0x0d,0x26,0x29,0x8d,0x26,0x29,0x9c,0xa0,0x27,
        0xad,0xfe,0x2d,0xf0,0x06,0x20,0x98,0x43,0x9c,0xfe,0x2d,0x60
    };
    static const uint8_t us[] = {
        0xa9,0x08,0x20,0x01,0x45,0x20,0x97,0xa0,0x20,0xc8,0x43,
        0xad,0xa0,0x27,0x0d,0x26,0x29,0x8d,0x26,0x29,0x9c,0xa0,0x27,
        0xad,0xff,0x2d,0xf0,0x06,0x20,0x9b,0x43,0x9c,0xff,0x2d,0x60
    };
    static const uint8_t irq[] = {0x78,0xe6,0x05,0xe6,0x06,0x58,0x60};
    static const uint8_t map[] = {0x08,0x48,0x18,0x65,0x00,0x53,0x20,0x68,0x28,0x60};
    static const uint8_t queue[] = {
        0x64,0xd3,0xa9,0x28,0x85,0xd0,0xa9,0xbc,0x85,0xcf,
        0x64,0xd1,0x64,0xd2,0xa9,0x10,0x85,0xd3,0x60
    };
    if (!out || !track || !md5 ||
        !theron_v1_track02_raw_bytes_match_md5(track,size,md5)) return false;
    bool is_jp = scene_media_jp(md5);
    bool is_us = !strcmp(md5,THERON_TRACK02_MD5_US_BIN) ||
                 !strcmp(md5,THERON_TRACK02_MD5_US_ISO);
    if (!is_jp && !is_us) return false;
    size_t base = is_jp ? 0x81800u : 0x82000u;
    if (!check(track,size,md5,base,is_jp?0x4222u:0x4225u,
               is_jp?jp:us,sizeof jp) ||
        !check(track,size,md5,base,is_jp?0x43c5u:0x43c8u,irq,sizeof irq) ||
        !check(track,size,md5,base,is_jp?0x44fbu:0x4501u,map,sizeof map) ||
        !check(track,size,md5,base,is_jp?0x4398u:0x439bu,queue,sizeof queue))
        return false;
    out->tag = DISPLAY_TAG;
    return true;
}

TheronV1SceneMainDisplayRoute theron_v1_scene_main_display_begin(
    TheronV1SceneMainDisplay *s, const TheronV1SceneMainDisplaySource *source,
    TheronV1SceneMainDisplayRam *ram, uint8_t base)
{
    if (!s || s->route != THERON_MAIN_DISPLAY_DONE || !source ||
        source->tag != DISPLAY_TAG || !ram) return THERON_MAIN_DISPLAY_INVALID;
    ram->mpr5 = (uint8_t)(base + 8u);
    return s->route = THERON_MAIN_DISPLAY_CALL_A097;
}

TheronV1SceneMainDisplayRoute theron_v1_scene_main_display_after_a097(
    TheronV1SceneMainDisplay *s, TheronV1SceneMainDisplayRam *ram)
{
    if (!s || !ram || s->route != THERON_MAIN_DISPLAY_CALL_A097)
        return THERON_MAIN_DISPLAY_INVALID;
    ++ram->zp05;
    ++ram->zp06;
    ram->irq_enabled = true;
    return s->route = THERON_MAIN_DISPLAY_MERGE;
}

TheronV1SceneMainDisplayRoute theron_v1_scene_main_display_merge(
    TheronV1SceneMainDisplay *s, TheronV1SceneMainDisplayRam *ram)
{
    if (!s || !ram || s->route != THERON_MAIN_DISPLAY_MERGE)
        return THERON_MAIN_DISPLAY_INVALID;
    ram->redraw_2926 |= ram->pending_27a0;
    ram->pending_27a0 = 0;
    return s->route = ram->palette_2dfe ? THERON_MAIN_DISPLAY_CALL_4398 :
                                         THERON_MAIN_DISPLAY_DONE;
}

TheronV1SceneMainDisplayRoute theron_v1_scene_main_display_after_4398(
    TheronV1SceneMainDisplay *s, TheronV1SceneMainDisplayRam *ram)
{
    if (!s || !ram || s->route != THERON_MAIN_DISPLAY_CALL_4398)
        return THERON_MAIN_DISPLAY_INVALID;
    ram->palette_2dfe = 0;
    return s->route = THERON_MAIN_DISPLAY_DONE;
}
