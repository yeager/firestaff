#include "theron_v1_scene_turn_validate.h"
#include "theron_v1_scene_media_internal.h"

bool theron_v1_scene_turn_source_read(const uint8_t *track,size_t size,
    const char *md5,TheronV1SceneTurnSource *out)
{
    static const uint8_t jp_code[]={
        0xad,0x0e,0x29,0x85,0xcb,0xad,0x0d,0x29,0xc9,0,0xf0,0x0d,
        0x20,0xec,0xd4,0x30,0xd9,0xd0,0x7e,0xad,0x10,0x29,0x8d,0x0e,
        0x29,0xa5,0xc7,0xa6,0xcb,0x30,0xc0,0xa5,0xc8,0x80,0xbc
    };
    static const uint8_t us_code[]={
        0xad,0x0e,0x29,0x85,0xcb,0xad,0x0d,0x29,0xc9,0,0xf0,0x0d,
        0x20,0xfa,0xd4,0x30,0xd9,0xd0,0x7e,0xad,0x10,0x29,0x8d,0x0e,
        0x29,0xa5,0xc7,0xa6,0xcb,0x30,0xc0,0xa5,0xc8,0x80,0xbc
    };
    bool jp=scene_media_jp(md5);
    uint8_t actual[sizeof jp_code];
    size_t offset=(jp?0x81800u:0x82000u)+3u*8192u+((jp?0xd388u:0xd396u)&8191u);
    if (!track || !md5 || !out ||
        (!jp && strcmp(md5,THERON_TRACK02_MD5_US_BIN) && !scene_media_us_iso(md5)) ||
        !theron_v1_track02_raw_bytes_match_md5(track,size,md5) ||
        !scene_media_copy_user(track,size,md5,offset,actual,sizeof actual) ||
        memcmp(actual,jp?jp_code:us_code,sizeof actual)) return false;
    *out=(TheronV1SceneTurnSource){true,jp};
    return true;
}

static TheronV1SceneTurnRoute select_value(const TheronV1SceneTurnState *s)
{
    uint8_t value=(s->zp_cb&0x80u)?s->zp_c7:s->zp_c8;
    if (value==0xffu) return THERON_TURN_RECHECK;
    if (!value) return THERON_TURN_IDLE;
    return THERON_TURN_MODE;
}

TheronV1SceneTurnRoute theron_v1_scene_turn_begin(
    const TheronV1SceneTurnSource *source,TheronV1SceneTurnState *s)
{
    if (!source || !source->ready || !s) return THERON_TURN_INVALID;
    s->zp_cb=s->aux_290e;
    if (s->mode_290d) return THERON_TURN_NEEDS_CHECK;
    return select_value(s);
}

TheronV1SceneTurnRoute theron_v1_scene_turn_finish(
    const TheronV1SceneTurnSource *source,TheronV1SceneTurnState *s,
    TheronV1SceneTurnCheck check)
{
    if (!source || !source->ready || !s) return THERON_TURN_INVALID;
    switch (check) {
    case THERON_CHECK_NEGATIVE: return THERON_TURN_RETRY;
    case THERON_CHECK_NONZERO: return THERON_TURN_RETURN;
    case THERON_CHECK_ZERO:
        s->aux_290e=s->saved_2910;
        return select_value(s);
    default: return THERON_TURN_INVALID;
    }
}
