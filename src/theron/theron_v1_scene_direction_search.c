#include "theron_v1_scene_direction_search.h"
#include "theron_v1_scene_media_internal.h"

static const uint8_t jp_code[]={
    0xad,0xba,0x2e,0x4a,0xad,0x3a,0x2e,0x6a,0x85,0xce,0xa9,0xff,
    0x8d,0x0e,0x29,0xee,0x0e,0x29,0x20,0xec,0xd4,0x30,0xf8,0xf0,
    0x59,0xa5,0xcd,0xc5,0xce,0xb0,0x51,0xa9,0x14,0x8d,0x0e,0x29,
    0xce,0x0e,0x29,0x20,0xec,0xd4,0xf0,0xf8,0x30,0xf6,0xa5,0xcd,
    0x38,0xe5,0xce,0x90,0x3b,0x48,0x73,0x0d,0x29,0xcb,0x20,0x02,
    0x00,0xce,0x0e,0x29,0x20,0xec,0xd4,0x30,0xf8,0xf0,0x1e,0xa5,
    0xcd,0x38,0xe5,0xce,0x90,0x0b,0xfa,0x48,0x73,0x0d,0x29,0xcb,
    0x20,0x02,0x00,0x80,0xe4,0xfa,0x86,0xce,0x49,0xff,0x1a,0xc5,
    0xce,0x90,0x0d,0xb0,0x01,0x68,0x73,0xcb,0x20,0x0d,0x29,0x02,
    0x00,0x4c,0xec,0xd4,0xa9,0x01,0x60,
};
static const uint8_t us_code[]={
    0xad,0xbb,0x2e,0x4a,0xad,0x3b,0x2e,0x6a,0x85,0xce,0xa9,0xff,
    0x8d,0x0e,0x29,0xee,0x0e,0x29,0x20,0xfa,0xd4,0x30,0xf8,0xf0,
    0x59,0xa5,0xcd,0xc5,0xce,0xb0,0x51,0xa9,0x14,0x8d,0x0e,0x29,
    0xce,0x0e,0x29,0x20,0xfa,0xd4,0xf0,0xf8,0x30,0xf6,0xa5,0xcd,
    0x38,0xe5,0xce,0x90,0x3b,0x48,0x73,0x0d,0x29,0xcb,0x20,0x02,
    0x00,0xce,0x0e,0x29,0x20,0xfa,0xd4,0x30,0xf8,0xf0,0x1e,0xa5,
    0xcd,0x38,0xe5,0xce,0x90,0x0b,0xfa,0x48,0x73,0x0d,0x29,0xcb,
    0x20,0x02,0x00,0x80,0xe4,0xfa,0x86,0xce,0x49,0xff,0x1a,0xc5,
    0xce,0x90,0x0d,0xb0,0x01,0x68,0x73,0xcb,0x20,0x0d,0x29,0x02,
    0x00,0x4c,0xfa,0xd4,0xa9,0x01,0x60,
};

bool theron_v1_scene_search_source_read(const uint8_t *track,size_t size,
    const char *md5,TheronV1SceneSearchSource *out)
{
    bool jp=scene_media_jp(md5);
    uint8_t actual[sizeof jp_code];
    size_t offset=(jp?0x81800u:0x82000u)+3u*8192u+((jp?0xd479u:0xd487u)&8191u);
    if (!track || !md5 || !out ||
        (!jp && strcmp(md5,THERON_TRACK02_MD5_US_BIN) && !scene_media_us_iso(md5)) ||
        !theron_v1_track02_raw_bytes_match_md5(track,size,md5) ||
        !scene_media_copy_user(track,size,md5,offset,actual,sizeof actual) ||
        memcmp(actual,jp?jp_code:us_code,sizeof actual)) return false;
    *out=(TheronV1SceneSearchSource){true,jp};
    return true;
}

enum { FIRST=1, SECOND, THIRD, TAIL, DONE };
static TheronV1SceneSearchRoute finish(TheronV1SceneSearchState *s,
    TheronV1SceneSearchRoute route)
{
    s->phase=DONE;
    return route;
}
static TheronV1SceneSearchRoute request(TheronV1SceneSearchState *s,uint8_t phase,
    TheronV1SceneSearchRoute route)
{
    s->phase=phase;
    return route;
}
static void save_pair(TheronV1SceneSearchState *s)
{
    s->scratch_20cb=s->mode_290d;
    s->scratch_20cc=s->aux_290e;
}
static TheronV1SceneSearchRoute restore_pair(TheronV1SceneSearchState *s)
{
    s->mode_290d=s->scratch_20cb;
    s->aux_290e=s->scratch_20cc;
    return request(s,TAIL,THERON_SEARCH_TAIL_CHECK);
}
TheronV1SceneSearchRoute theron_v1_scene_search_begin(
    const TheronV1SceneSearchSource *source,TheronV1SceneSearchState *s)
{
    if (!source || !source->ready || !s) return THERON_SEARCH_INVALID;
    s->zp_ce=(uint8_t)((s->packed_2eba&1u)<<7u | (s->coord_2e3a>>1u));
    s->aux_290e=0;
    s->stack_distance=0;
    return request(s,FIRST,THERON_SEARCH_CHECK);
}
TheronV1SceneSearchRoute theron_v1_scene_search_resume(
    const TheronV1SceneSearchSource *source,TheronV1SceneSearchState *s,
    TheronV1SceneSearchCheck check)
{
    if (!source || !source->ready || !s ||
        check<THERON_SEARCH_NEGATIVE || check>THERON_SEARCH_IS_ZERO)
        return THERON_SEARCH_INVALID;
    switch (s->phase) {
    case FIRST:
        if (check==THERON_SEARCH_NEGATIVE) {
            ++s->aux_290e;
            return THERON_SEARCH_CHECK;
        }
        if (check==THERON_SEARCH_IS_ZERO) return finish(s,THERON_SEARCH_ZERO);
        if (s->zp_cd>=s->zp_ce) return finish(s,THERON_SEARCH_ONE);
        s->aux_290e=19;
        return request(s,SECOND,THERON_SEARCH_CHECK);
    case SECOND:
        if (check!=THERON_SEARCH_NONZERO) {
            --s->aux_290e;
            return THERON_SEARCH_CHECK;
        }
        if (s->zp_cd<s->zp_ce) return finish(s,THERON_SEARCH_ONE);
        s->stack_distance=(uint8_t)(s->zp_cd-s->zp_ce);
        save_pair(s);
        --s->aux_290e;
        return request(s,THIRD,THERON_SEARCH_CHECK);
    case THIRD:
        if (check==THERON_SEARCH_NEGATIVE) {
            --s->aux_290e;
            return THERON_SEARCH_CHECK;
        }
        if (check==THERON_SEARCH_IS_ZERO) return restore_pair(s);
        if (s->zp_cd<s->zp_ce) {
            uint8_t distance=(uint8_t)(s->zp_ce-s->zp_cd);
            s->zp_ce=s->stack_distance;
            if (distance<s->zp_ce) return finish(s,THERON_SEARCH_ONE);
            return restore_pair(s);
        }
        s->stack_distance=(uint8_t)(s->zp_cd-s->zp_ce);
        save_pair(s);
        --s->aux_290e;
        return THERON_SEARCH_CHECK;
    case TAIL:
        return finish(s,THERON_SEARCH_TAIL_RESULT);
    default:
        return THERON_SEARCH_INVALID;
    }
}
