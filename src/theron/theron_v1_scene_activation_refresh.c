#include "theron_v1_scene_activation_refresh.h"
#include "theron_v1_scene_media_internal.h"

#define REFRESH_TAG UINT32_C(0x41524631)

static bool check(const uint8_t *track, size_t size, const char *md5,
                  bool jp, unsigned bank, unsigned address,
                  const uint8_t *expected, size_t count)
{
    uint8_t bytes[32];
    size_t off = (jp ? 0x81800u : 0x82000u) +
                 (bank - 0x68u) * 8192u + (address & 8191u);
    return count <= sizeof bytes &&
        scene_media_copy_user(track, size, md5, off, bytes, count) &&
        !memcmp(bytes, expected, count);
}

bool theron_v1_scene_activation_refresh_read(
    const uint8_t *track, size_t size, const char *md5,
    TheronV1SceneActivationRefreshSource *out)
{
    static const uint8_t compare[] = {
        0xc5,0x3e,0xd0,0x0b,0xe4,0x40,0xd0,0x07,0xc4,0x41,
        0xd0,0x03,0xa9,0x01,0x60,0xa9,0x00,0x60
    };
    static const uint8_t refresh[] = {0xa9,0xff,0x8d,0x36,0x20,0xa9,0xff,0x8d,0x37,0x20};
    uint8_t set[] = {0x09,0x08,0x91,0x14,0xae,0x3a,0x29,0xac,0x3b,0x29,0x20,0x09,0xdc};
    uint8_t gate[] = {0x86,0xbb,0x84,0xba,0xa5,0x29,0x20,0x17,0x58,0xf0,0x0c,
        0x86,0x45,0x84,0x46,0x20,0x7b,0x5d};
    bool jp = scene_media_jp(md5);
    if (!out || !track || !md5 ||
        theron_v1_track02_variant_for_md5(md5) == THERON_TRACK02_VARIANT_UNKNOWN ||
        !theron_v1_track02_raw_bytes_match_md5(track, size, md5))
        return false;
    if (!jp) {
        set[5]=0x3b; set[8]=0x3c; set[11]=0x03;
        gate[7]=0x19; gate[16]=0x7d;
    }
    if (!check(track,size,md5,jp,0x6c,jp?0xdd73u:0xdd6du,set,sizeof set) ||
        !check(track,size,md5,jp,0x6c,jp?0xdc14u:0xdc0eu,gate,sizeof gate) ||
        !check(track,size,md5,jp,0x68,jp?0x5817u:0x5819u,compare,sizeof compare) ||
        !check(track,size,md5,jp,0x68,jp?0x5d7bu:0x5d7du,refresh,sizeof refresh))
        return false;
    out->tag = REFRESH_TAG;
    return true;
}

bool theron_v1_scene_activation_refresh_requested(
    const TheronV1SceneActivationRefreshSource *source,
    uint8_t event_map_29, uint8_t active_map_3e,
    uint8_t target_x, uint8_t target_y, uint8_t active_x, uint8_t active_y)
{
    return source && source->tag == REFRESH_TAG &&
        event_map_29 == active_map_3e &&
        target_x == active_x && target_y == active_y;
}
