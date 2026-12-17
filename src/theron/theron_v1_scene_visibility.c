#include "theron_v1_scene_visibility.h"
#include "theron_v1_scene_media_internal.h"

#include <string.h>

#define VIS_TAG UINT32_C(0x56534931)

static bool check(const uint8_t *track, size_t size, const char *md5,
                  bool jp, unsigned bank, unsigned address,
                  const uint8_t *expected, size_t count)
{
    uint8_t bytes[64];
    size_t off = (jp ? 0x81800u : 0x82000u) +
                 (bank - 0x68u) * 8192u + (address & 8191u);
    return count <= sizeof bytes &&
        scene_media_copy_user(track, size, md5, off, bytes, count) &&
        !memcmp(bytes, expected, count);
}

bool theron_v1_scene_visibility_read(const uint8_t *track, size_t size,
    const char *md5, TheronV1SceneVisibilitySource *out)
{
    uint8_t entry[] = {0x20,0x3a,0x45,0x16,0x86,0xba,0x64,0xbb,
        0x84,0xb8,0x64,0xb9,0x73,0x45,0x20,0xb6,0x20,0x02,0x00,
        0x64,0xaa,0xf3,0x1d,0x41,0xae,0x20,0x04,0x00,
        0xa5,0x36,0xc9,0xff,0xd0,0x1c,0xa5,0x37,0xc9,0xff,0xd0,0x16,
        0xa9,0xfe,0x85,0xad,0x82,0x8a,0x20,0x40,0x5b,0x30,0x04,
        0x8a,0x1a,0x95,0xae,0xe8,0xe0,0x04,0x90,0xf1};
    uint8_t find[] = {0xda,0x85,0x8a,0xa6,0xda,0xca,0x30,0x14,
        0xbd,0x47,0x29,0xc5,0x8a,0xd0,0xf6,0xbd,0x77,0x29,
        0x1d,0x7b,0x29,0xf0,0x05,0x8a,0xfa,0x29,0xff,0x60,
        0xfa,0xa9,0xff,0x60};
    static const uint8_t defaults[] = {0x00,0x00};
    static const uint8_t neighbor[] = {0xff,0xb6,0x7b,0xa5,0xba,0x38,
        0xe5,0xb6,0x10,0x03,0x49,0xff,0x1a,0x85,0xac,0xa5,0xb8,
        0x38,0xe5,0xb7,0x10,0x03,0x49,0xff,0x1a,0x18,0x65,0xac,
        0xc9,0x01,0xd0,0x5e};
    static const uint8_t resume[] = {0xa5,0xaa,0xf0,0x19,0xa5,0xb6,
        0x85,0xa9,0x1a,0x85,0xbb,0xa5,0xb7,0x85,0xa8,0x85,0xb9,
        0x73,0xb2,0x20,0xae,0x20,0x04,0x00,0x64,0xaa,0x4c,0x5a,0xc8,
        0xa9,0x00,0x60};
    bool jp = scene_media_jp(md5);
    if (!track || !md5 || !out ||
        theron_v1_track02_variant_for_md5(md5) == THERON_TRACK02_VARIANT_UNKNOWN ||
        !theron_v1_track02_raw_bytes_match_md5(track,size,md5)) return false;
    if (!jp) {
        entry[1]=0x40; entry[47]=0x42;
        find[9]=0x48; find[16]=0x78; find[19]=0x7c;
    }
    if (!check(track,size,md5,jp,0x6e,0xc761,entry,sizeof entry) ||
        !check(track,size,md5,jp,0x68,jp?0x5b40:0x5b42,find,sizeof find) ||
        !check(track,size,md5,jp,0x68,0x411d,defaults,sizeof defaults) ||
        !check(track,size,md5,jp,0x6e,0xc7d4,neighbor,sizeof neighbor) ||
        !check(track,size,md5,jp,0x6e,0xc8cc,resume,sizeof resume)) return false;
    TheronV1SceneVisibilitySource result = {VIS_TAG,{0,0,0,0}};
    *out = result;
    return true;
}

bool theron_v1_scene_visibility_start(
    const TheronV1SceneVisibilitySource *source, uint16_t handle,
    uint8_t x, uint8_t y, uint8_t view_x, uint8_t view_y,
    const TheronV1SceneStageSlot slots[4], uint8_t count,
    TheronV1SceneVisibilityStart *out)
{
    if (!source || source->tag != VIS_TAG || handle != 0xffffu ||
        !slots || !out || count > 4u) return false;
    TheronV1SceneVisibilityStart result = {
        x,0,y,0,view_x,view_y,0,0xfe,{0,0,0,0}
    };
    for (unsigned direction=0; direction<4; ++direction) {
        result.ae[direction]=source->defaults_ae[direction];
        for (unsigned i=count; i>0; --i) {
            const TheronV1SceneStageSlot *slot=&slots[i-1];
            if (slot->direction==direction &&
                (slot->bound_2977 | slot->bound_297b)) {
                result.ae[direction]=(uint8_t)(direction+1u);
                break;
            }
        }
    }
    *out=result;
    return true;
}

static uint8_t magnitude(uint8_t lhs, uint8_t rhs)
{
    uint8_t d=(uint8_t)(lhs-rhs);
    return (d & 0x80u) ? (uint8_t)(0u-d) : d;
}

TheronV1SceneVisibilityRoute theron_v1_scene_visibility_neighbor(
    const TheronV1SceneVisibilitySource *source, uint8_t ba, uint8_t b8,
    uint8_t b6, uint8_t b7, uint8_t *ac)
{
    if (!source || source->tag!=VIS_TAG || !ac) return THERON_VIS_INVALID;
    if (b6 & 0x80u) return THERON_VIS_SAMPLE_C852;
    *ac=magnitude(ba,b6);
    uint8_t sum=(uint8_t)(*ac+magnitude(b8,b7));
    return sum==1u ? THERON_VIS_ADJACENT_C7F4 : THERON_VIS_SAMPLE_C852;
}

bool theron_v1_scene_visibility_resume(
    const TheronV1SceneVisibilitySource *source, uint8_t aa,
    uint8_t b6, uint8_t b7, const uint8_t b2[4],
    TheronV1SceneVisibilityResume *out)
{
    if (!source || source->tag!=VIS_TAG || !aa || !b2 || !out) return false;
    TheronV1SceneVisibilityResume result = {b6,(uint8_t)(b6+1u),b7,b7,0,{0}};
    memcpy(result.ae,b2,4);
    *out=result;
    return true;
}
