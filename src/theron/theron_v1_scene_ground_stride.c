#include "theron_v1_scene_ground_stride.h"
#include "theron_v1_scene_media_internal.h"
#include "theron_v1_bitmap_advance.h"

#define STRIDE_TAG UINT32_C(0x47535431)

static const uint8_t code_c71a[] = {
    0xa5,0x92,0xf0,0x03,0x20,0x98,0xca,0xa5,0x20,0xc9,0xc8,0x90,
    0x0b,0x64,0x20,0x18,0x65,0xa0,0x85,0xa0,0x90,0x02,0xe6,0xa1,
    0x18,0xa5,0x96,0x30,0x08,0x65,0x21,0x90,0x0a,0xe6,0x22,0x80,
    0x06,0x65,0x21,0xb0,0x02,0xc6,0x22,0x85,0x21,0x60,
};

bool theron_v1_scene_ground_stride_read(const uint8_t *track, size_t size,
    const char *md5, TheronV1SceneGroundStrideSource *out)
{
    uint8_t bytes[sizeof code_c71a];
    if (!out || !md5 || strlen(md5) != 32u ||
        !theron_v1_track02_raw_bytes_match_md5(track, size, md5)) return false;
    bool jp = scene_media_jp(md5);
    bool us = !strcmp(md5, THERON_TRACK02_MD5_US_BIN) ||
              !strcmp(md5, THERON_TRACK02_MD5_US_ISO);
    if (!jp && !us) return false;
    size_t base = (jp ? 0x81800u : 0x82000u) + 8192u;
    if (!scene_media_copy_user(track, size, md5, base + 0x71au,
                               bytes, sizeof code_c71a) ||
        memcmp(bytes, code_c71a, sizeof code_c71a)) return false;
    *out = (TheronV1SceneGroundStrideSource){.tag = STRIDE_TAG};
    return true;
}

bool theron_v1_scene_ground_stride_execute(
    const TheronV1SceneGroundStrideSource *source, uint8_t *zp, size_t size,
    uint8_t cpu_status, uint8_t *accumulator)
{
    if (!source || source->tag != STRIDE_TAG || !zp || size < 256u ||
        !accumulator || (cpu_status & 8u) || zp[0x92]) return false;

    TheronV1BitmapAdvance state = {
        .source_base = (uint16_t)(zp[0xa0] | (uint16_t)zp[0xa1] << 8u),
        .destination = (uint16_t)(zp[0x21] | (uint16_t)zp[0x22] << 8u),
        .cursor = zp[0x20], .step = zp[0x96], .call_flag = 0
    };
    TheronV1BitmapAdvanceAction action;
    if (!theron_v1_bitmap_advance_begin(&state, false, &action) ||
        action != THERON_BITMAP_ADVANCE_DONE) return false;
    zp[0x20] = state.cursor;
    zp[0xa0] = (uint8_t)state.source_base;
    zp[0xa1] = (uint8_t)(state.source_base >> 8u);
    zp[0x21] = (uint8_t)state.destination;
    zp[0x22] = (uint8_t)(state.destination >> 8u);
    *accumulator = zp[0x21];
    return true;
}
