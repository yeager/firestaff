#include "theron_v1_scene_direction_mode.h"
#include "theron_v1_scene_media_internal.h"

bool theron_v1_scene_mode_source_read(const uint8_t *track,size_t size,
    const char *md5,TheronV1SceneModeSource *out)
{
    static const uint8_t jp_code[]={
        0x8d,0x0d,0x29,0xc9,5,0xd0,3,0x9c,0x3a,0x2e,0x20,0x79,0xd4,
        0xd0,0x5f,0x80,0x0c,0x20,0xec,0xd4,0xf0,0x59,0x10,0x56,
        0x20,0x79,0xd4,0xd0,0x51,0x73,0x0d,0x29,0x0f,0x29,2,0,
        0xad,0xb8,0x28,0x4a,0x4a,0x4a,0x4a,0xaa,0xbc,0x16,0xd6,
        0x30,7,0xbe,0x71,0xd4,0x44,0x18,0xd0,0x36,0xa2,3
    };
    static const uint8_t us_code[]={
        0x8d,0x0d,0x29,0xc9,5,0xd0,3,0x9c,0x3b,0x2e,0x20,0x87,0xd4,
        0xd0,0x5f,0x80,0x0c,0x20,0xfa,0xd4,0xf0,0x59,0x10,0x56,
        0x20,0x87,0xd4,0xd0,0x51,0x73,0x0d,0x29,0x0f,0x29,2,0,
        0xad,0xb8,0x28,0x4a,0x4a,0x4a,0x4a,0xaa,0xbc,0x24,0xd6,
        0x30,7,0xbe,0x7f,0xd4,0x44,0x18,0xd0,0x36,0xa2,3
    };
    bool jp=scene_media_jp(md5);
    uint8_t actual[sizeof jp_code];
    size_t base=jp?0x81800u:0x82000u;
    size_t bank=base+3u*8192u;
    TheronV1SceneModeSource s={0};
    if (!track || !md5 || !out ||
        (!jp && strcmp(md5,THERON_TRACK02_MD5_US_BIN) && !scene_media_us_iso(md5)) ||
        !theron_v1_track02_raw_bytes_match_md5(track,size,md5) ||
        !scene_media_copy_user(track,size,md5,bank+((jp?0xd3abu:0xd3b9u)&8191u),actual,sizeof actual) ||
        memcmp(actual,jp?jp_code:us_code,sizeof actual) ||
        !scene_media_copy_user(track,size,md5,bank+((jp?0xd616u:0xd624u)&8191u),s.direction_to_row,16) ||
        !scene_media_copy_user(track,size,md5,bank+((jp?0xd471u:0xd47fu)&8191u),s.row_to_index,8))
        return false;
    s.ready=true; s.jp=jp; *out=s;
    return true;
}

TheronV1SceneModeRoute theron_v1_scene_mode_begin(
    const TheronV1SceneModeSource *source,TheronV1SceneModeState *s,uint8_t mode)
{
    if (!source || !source->ready || !s || !mode || mode==255u) return THERON_MODE_INVALID;
    if (mode==5u) return THERON_MODE_DEFER_FIVE;
    s->mode_290d=mode;
    return THERON_MODE_CHECK;
}

TheronV1SceneModeRoute theron_v1_scene_mode_finish(
    const TheronV1SceneModeSource *source,TheronV1SceneModeState *s,
    bool check_zero,uint8_t *index)
{
    if (!source || !source->ready || !s || !index) return THERON_MODE_INVALID;
    if (!check_zero) return THERON_MODE_RETURN;
    s->saved_290f=s->mode_290d;
    s->saved_2910=s->aux_290e;
    uint8_t row=source->direction_to_row[s->input_28b8>>4u];
    if (row&0x80u) { *index=3; return THERON_MODE_FALLBACK; }
    if (row>=8u) return THERON_MODE_INVALID;
    *index=source->row_to_index[row];
    return THERON_MODE_FIRST_INDEX;
}
