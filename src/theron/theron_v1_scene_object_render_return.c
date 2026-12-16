#include "theron_v1_scene_object_render_return.h"
#include "theron_v1_scene_media_internal.h"

#include <string.h>

#define RETURN_TAG UINT32_C(0x52545231)

static bool source_bytes(const uint8_t *track, size_t size, const char *md5,
    unsigned bank, unsigned address, const uint8_t *expected, size_t length)
{
    uint8_t bytes[64];
    size_t user = 0x81800u + (bank - 0x68u) * 0x2000u + (address & 0x1fffu);
    return length <= sizeof bytes &&
        scene_media_copy_user(track,size,md5,user,bytes,length) &&
        !memcmp(bytes,expected,length);
}

static const uint8_t stage_route[] = {
    0xa5,0xbb,0xc9,0x02,0xb0,0x5b,0xa5,0xbb,
};

static const uint8_t stage_ten[] = {
    0xa5,0xbb,0xc9,0x0a,0xd0,
};

static const uint8_t return_route[] = {
    0xa6,0xba,0xa5,0xbb,0x20,0x9c,0xd6,0xa5,0xb8,0xf0,0x07,0xa6,
    0xba,0xa9,0x00,0x20,0xa3,0x5b,0xee,0x26,0x29,0x60,
};

static const uint8_t draw_guard[] = {
    0x20,0x3a,0x45,0x07,0x85,0xbb,0x86,0xba,0xa9,0xff,0x85,0xb5,
    0xbd,0x77,0x29,0x1d,0x7b,0x29,0xd0,0x01,0x60,0x20,0x97,0x5b,
    0x84,0xb8,0x85,0xb9,0xa5,0xb9,0xd0,0x17,0xa9,0x01,0xc5,0xbb,
    0xb0,0x01,0x60,0xad,
};

static const uint8_t direction_guard[] = {
    0x8a,0x1a,0xa8,0xc5,0xdb,0xd0,0x03,0xa9,0x01,0x60,0x62,
};

static const uint8_t prologue[] = {
    0x85,0xd8,0x84,0xd9,0x68,0x18,0x69,0x01,0x85,0xd4,0x68,0x69,
    0x00,0x85,0xd5,0xa9,
};

bool theron_v1_scene_object_render_return_read_jp(const uint8_t *track,
    size_t size, const char *md5, TheronV1SceneObjectRenderReturnSource *out)
{
    if (!out || !scene_media_jp(md5) ||
        !theron_v1_track02_raw_bytes_match_md5(track,size,md5))
        return false;
    if (!source_bytes(track,size,md5,0x6au,0xd83eu,
        stage_route,sizeof stage_route)) return false;
    if (!source_bytes(track,size,md5,0x6au,0xd89fu,
        stage_ten,sizeof stage_ten)) return false;
    if (!source_bytes(track,size,md5,0x6au,0xd8cbu,
        return_route,sizeof return_route)) return false;
    if (!source_bytes(track,size,md5,0x6au,0xd69cu,
        draw_guard,sizeof draw_guard)) return false;
    if (!source_bytes(track,size,md5,0x68u,0x5b97u,
        direction_guard,sizeof direction_guard)) return false;
    if (!source_bytes(track,size,md5,0x68u,0x453au,
        prologue,sizeof prologue)) return false;
    out->tag = RETURN_TAG;
    return true;
}

bool theron_v1_scene_object_render_return_jp(
    const TheronV1SceneObjectRenderReturnSource *source,
    uint8_t stage, uint8_t direction, uint8_t db, uint16_t bounds,
    uint8_t b8, uint8_t *redraw_counter)
{
    if (!source || source->tag != RETURN_TAG || !redraw_counter ||
        stage < 2u || stage > 5u || direction >= 4u || !bounds || b8 ||
        (uint8_t)(direction + 1u) == db)
        return false;
    /* $D69C saves its locals, then returns at $D6C2 after $5B97
     * returns zero and the stage is greater than one. $D8CB sees
     * the restored zero $B8 and reaches INC $2926 at $D8DD. */
    *redraw_counter = (uint8_t)(*redraw_counter + 1u);
    return true;
}
