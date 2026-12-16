#include "theron_v1_scene_stage_candidate.h"
#include "theron_v1_scene_media_internal.h"

#include <string.h>

#define STAGE_TAG UINT32_C(0x53544731)

static bool read_jp(const uint8_t *track, size_t size, const char *md5,
    unsigned bank, unsigned address, uint8_t *out, size_t length)
{
    size_t user = 0x81800u + (bank - 0x68u) * 0x2000u + (address & 0x1fffu);
    return scene_media_copy_user(track,size,md5,user,out,length);
}

bool theron_v1_scene_stage_read(const uint8_t *track, size_t size,
    const char *md5, TheronV1SceneStageSource *out)
{
    static const uint8_t scan[] = {
        0xa9,0x02,0x85,0xb6,0x0a,0xa8,0xa5,0xb3,0x39,0x7a,0x77,0xd0,0x2d,
        0xa5,0xb4,0x39,0x7b,0x77,0xd0,0x26,0xe6,0xb6,0xa5,0xb6,0xc9,0x06,
        0x90,0xe8,0xa9,0x0a,0x85,0xb6,0xa6,0xba,0x20,0x8a,0xcb,0xd0,0x3d,
        0xa0,0x14,0xa5,0xb3,0x39,0x7a,0x77,0xd0,0x0a,0xa5,0xb4,0x39,0x7b,
        0x77,0xd0,0x03,0x4c,0x1b,0xcd,0x4c,0x82,0xcc};
    static const uint8_t candidate[] = {
        0xa5,0xb6,0xa6,0xba,0x20,0x8a,0xcb,0xf0,0x03,0x4c,0x1b,0xcd,
        0xa5,0xb6,0xa6,0xba,0x20,0xd7,0xd7};
    static const uint8_t occupancy[] = {
        0x20,0x8d,0x5b,0xb9,0x0b,0x2c,0xc9,0xff,0xd0,0x05,0xb9,0x83,0x2c,
        0xc9,0xff,0x60};
    static const uint8_t masks[] = {
        0xff,0xff,0xff,0xff,0x02,0x00,0x08,0x00,0x10,0x00,0x20,0x00,
        0x00,0x01,0x80,0x00,0x80,0x00,0x80,0x00,0x04,0x00,0x00,0x01};
    uint8_t check[sizeof scan];
    TheronV1SceneStageSource result = {0};
    if (!track || !md5 || !out || !scene_media_jp(md5) ||
        !theron_v1_track02_raw_bytes_match_md5(track,size,md5) ||
        !read_jp(track,size,md5,0x6a,0xccb7,check,sizeof scan) ||
        memcmp(check,scan,sizeof scan) ||
        !read_jp(track,size,md5,0x6a,0xcc82,check,sizeof candidate) ||
        memcmp(check,candidate,sizeof candidate) ||
        !read_jp(track,size,md5,0x6a,0xcb8a,check,sizeof occupancy) ||
        memcmp(check,occupancy,sizeof occupancy) ||
        !read_jp(track,size,md5,0x6b,0x777a,(uint8_t *)result.masks,sizeof masks) ||
        memcmp(result.masks,masks,sizeof masks))
        return false;
    result.tag = STAGE_TAG;
    *out = result;
    return true;
}

bool theron_v1_scene_stage_candidate(const TheronV1SceneStageSource *source,
    const uint8_t *descriptor, size_t length, uint8_t *stage)
{
    if (!source || source->tag != STAGE_TAG || !descriptor ||
        length < 5u || !stage)
        return false;
    for (unsigned i = 2; i < 6; ++i) {
        if ((descriptor[3] & source->masks[i][0]) ||
            (descriptor[4] & source->masks[i][1])) {
            *stage = (uint8_t)i;
            return true;
        }
    }
    return false;
}
