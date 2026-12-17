#include "theron_v1_scene_post_search.h"
#include "theron_v1_scene_media_internal.h"

enum { LOOK_FIRST=1, RECHECK, LOOK_FALLBACK, WAIT_FIRST, WAIT_FALLBACK, DONE };

bool theron_v1_scene_post_search_read(const uint8_t *track,size_t size,
    const char *md5,TheronV1ScenePostSearchSource *out)
{
    static const uint8_t jp_code[]={
        0x73,0x0d,0x29,0x0f,0x29,0x02,0x00,0xad,0xb8,0x28,0x4a,0x4a,0x4a,
        0x4a,0xaa,0xbc,0x16,0xd6,0x30,0x07,0xbe,0x71,0xd4,0x44,0x18,0xd0,
        0x36,0xa2,0x03,0x73,0x0f,0x29,0x0d,0x29,0x02,0x00,0x20,0xec,0xd4,
        0x44,0x08,0xd0,0x26,0xca,0x10,0xef,0x4c,0x1a,0xd4,0xbc,0x6d,0xd4,
        0xb9,0xc7,0x20,0xc9,0xff,0xf0,0x14,0xc9,0x00,0xf0,0x10,0xda,0x8d,
        0x0d,0x29,0x20,0x79,0xd4,0xd0,0x03,0xfa,0x80,0xe6,0xfa,0xa9,0x01,
        0x60,0xa9,0x00,0x60};
    static const uint8_t us_code[]={
        0x73,0x0d,0x29,0x0f,0x29,0x02,0x00,0xad,0xb8,0x28,0x4a,0x4a,0x4a,
        0x4a,0xaa,0xbc,0x24,0xd6,0x30,0x07,0xbe,0x7f,0xd4,0x44,0x18,0xd0,
        0x36,0xa2,0x03,0x73,0x0f,0x29,0x0d,0x29,0x02,0x00,0x20,0xfa,0xd4,
        0x44,0x08,0xd0,0x26,0xca,0x10,0xef,0x4c,0x28,0xd4,0xbc,0x7b,0xd4,
        0xb9,0xc7,0x20,0xc9,0xff,0xf0,0x14,0xc9,0x00,0xf0,0x10,0xda,0x8d,
        0x0d,0x29,0x20,0x87,0xd4,0xd0,0x03,0xfa,0x80,0xe6,0xfa,0xa9,0x01,
        0x60,0xa9,0x00,0x60};
    static const uint8_t offsets[]={3,1,2,0,2,3,3,0};
    bool jp=scene_media_jp(md5);
    uint8_t actual[sizeof jp_code];
    TheronV1ScenePostSearchSource result={0};
    if (!track || !md5 || !out ||
        (!jp && strcmp(md5,THERON_TRACK02_MD5_US_BIN) && !scene_media_us_iso(md5)) ||
        !theron_v1_track02_raw_bytes_match_md5(track,size,md5)) return false;
    size_t base=(jp?0x81800u:0x82000u)+3u*8192u;
    if (!scene_media_copy_user(track,size,md5,base+((jp?0xd3c8u:0xd3d6u)&8191u),
            actual,sizeof actual) || memcmp(actual,jp?jp_code:us_code,sizeof actual) ||
        !scene_media_copy_user(track,size,md5,base+((jp?0xd46du:0xd47bu)&8191u),
            result.offsets,sizeof result.offsets) ||
        memcmp(result.offsets,offsets,sizeof offsets)) return false;
    result.ready=true; result.jp=jp; *out=result;
    return true;
}

static bool mode_matches(const TheronV1ScenePostSearchSource *p,
    const TheronV1SceneModeSource *m,const TheronV1SceneDirectionCheckSource *c)
{
    return p && p->ready && m && m->ready && c && c->ready &&
        p->jp==m->jp && m->jp==c->dispatch.coordinates.jp;
}

/* D46D,X selects an offset into the zero-page C7..CA shadows. */
static bool lookup_index(const TheronV1ScenePostSearchSource *p,uint8_t x,uint8_t *out)
{
    if (!p || !p->ready || x>=8u || p->offsets[x]>=4u) return false;
    *out=p->offsets[x];
    return true;
}

TheronV1ScenePostSearchRoute theron_v1_scene_post_search_begin_on_zero(
    const TheronV1ScenePostSearchSource *source,const TheronV1SceneModeSource *mode,
    bool z,TheronV1SceneInputDispatchState *s,TheronV1ScenePostSearch *p)
{
    if (!source || !source->ready || !mode || !mode->ready || source->jp!=mode->jp ||
        !z || !s || !p) return THERON_POST_SEARCH_INVALID;
    TheronV1SceneModeState ms={s->gate.mode_290d,s->gate.aux_290e,
        s->gate.saved_290f,s->gate.saved_2910,s->gate.input_28b8};
    uint8_t x;
    TheronV1SceneModeRoute route=theron_v1_scene_mode_finish(mode,&ms,true,&x);
    if ((route!=THERON_MODE_FIRST_INDEX && route!=THERON_MODE_FALLBACK) || x>=8u)
        return THERON_POST_SEARCH_INVALID;
    s->gate.saved_290f=ms.saved_290f;
    s->gate.saved_2910=ms.saved_2910;
    *p=(TheronV1ScenePostSearch){route==THERON_MODE_FALLBACK?RECHECK:LOOK_FIRST,
        x,route==THERON_MODE_FALLBACK};
    return p->fallback?THERON_POST_SEARCH_RECHECK:THERON_POST_SEARCH_LOOKUP;
}

TheronV1ScenePostSearchRoute theron_v1_scene_post_search_begin(
    const TheronV1ScenePostSearchSource *source,const TheronV1SceneModeSource *mode,
    const TheronV1SceneInputSearchReceipt *r,
    TheronV1SceneInputDispatchState *s,TheronV1ScenePostSearch *p)
{
    if (!r || !r->returned || r->return_a) return THERON_POST_SEARCH_INVALID;
    return theron_v1_scene_post_search_begin_on_zero(source,mode,true,s,p);
}

TheronV1ScenePostSearchRoute theron_v1_scene_post_search_step_with_default(
    const TheronV1ScenePostSearchSource *source,const TheronV1SceneModeSource *mode,
    const TheronV1SceneDirectionCheckSource *check,
    const uint8_t *bank,size_t size,const TheronV1SceneDirectionSpecialInputs *special,
    const TheronV1SceneDirectionDefaultInputs *defaults,
    TheronV1SceneInputDispatchState *state,TheronV1SceneDirectionSprite *sprite,
    TheronV1SceneSearchState *search,TheronV1ScenePostSearch *post,
    TheronV1ScenePostSearchReceipt *out)
{
    if (!mode_matches(source,mode,check) || !state || !sprite || !search || !post ||
        !out || state->sprite_y_2e3a!=sprite->sprite_y_2e3a)
        return THERON_POST_SEARCH_INVALID;
    TheronV1SceneInputDispatchState s=*state;
    TheronV1SceneDirectionSprite sp=*sprite;
    TheronV1SceneSearchState se=*search;
    TheronV1ScenePostSearch p=*post;
    TheronV1ScenePostSearchReceipt receipt={0};
    TheronV1ScenePostSearchRoute route;
    if (p.phase==RECHECK) {
        /* $D3E5 restores the saved pair, then $D3EC calls $D4EC.
         * The returned X, rather than the original X, indexes $D3F9. */
        s.gate.mode_290d=s.gate.saved_290f;
        s.gate.aux_290e=s.gate.saved_2910;
        bool checked;
        if (defaults && (!s.gate.mode_290d || s.gate.mode_290d>=0x0du)) {
            if (!defaults->source || defaults->source->jp!=source->jp)
                return THERON_POST_SEARCH_INVALID;
            checked=theron_v1_scene_direction_check_default(defaults,
                &s.gate.mode_290d,&sp,&receipt.check);
        } else {
            checked=theron_v1_scene_direction_check_with_special(check,bank,size,
                s.gate.mode_290d,s.gate.aux_290e,special,&sp,&receipt.check);
        }
        if (!checked || receipt.check.cpu.x>=8u) return THERON_POST_SEARCH_INVALID;
        receipt.checked=true;
        p.index=receipt.check.cpu.x;
        p.phase=LOOK_FALLBACK;
        s.c7=receipt.check.c7; s.c8=receipt.check.c8;
        s.c9=receipt.check.cpu.c9; s.ca=receipt.check.cpu.ca;
        s.sprite_y_2e3a=sp.sprite_y_2e3a;
        route=THERON_POST_SEARCH_LOOKUP;
    } else if (p.phase==LOOK_FIRST || p.phase==LOOK_FALLBACK) {
        uint8_t y;
        if (!lookup_index(source,p.index,&y)) return THERON_POST_SEARCH_INVALID;
        const uint8_t zp[]={s.c7,s.c8,s.c9,s.ca};
        uint8_t selected=zp[y];
        if (selected && selected!=0xffu) {
            s.gate.mode_290d=selected;
            se.mode_290d=selected;
            se.packed_2eba=sp.sprite_flags_2eba;
            se.coord_2e3a=sp.sprite_y_2e3a;
            se.zp_cd=sp.zp_cd;
            if (theron_v1_scene_search_begin(&check->search,&se)!=THERON_SEARCH_CHECK)
                return THERON_POST_SEARCH_INVALID;
            s.gate.aux_290e=se.aux_290e;
            p.phase=p.fallback?WAIT_FALLBACK:WAIT_FIRST;
            route=THERON_POST_SEARCH_SEARCH;
        } else if (!p.fallback) {
            p.index=3; p.fallback=true; p.phase=RECHECK;
            route=THERON_POST_SEARCH_RECHECK;
        } else if (p.index) {
            --p.index; p.phase=RECHECK;
            route=THERON_POST_SEARCH_RECHECK;
        } else {
            p.phase=DONE;
            route=THERON_POST_SEARCH_IDLE;
        }
    } else return THERON_POST_SEARCH_INVALID;
    *state=s; *sprite=sp; *search=se; *post=p; *out=receipt;
    return route;
}

TheronV1ScenePostSearchRoute theron_v1_scene_post_search_step(
    const TheronV1ScenePostSearchSource *source,const TheronV1SceneModeSource *mode,
    const TheronV1SceneDirectionCheckSource *check,
    const uint8_t *bank,size_t size,const TheronV1SceneDirectionSpecialInputs *special,
    TheronV1SceneInputDispatchState *state,TheronV1SceneDirectionSprite *sprite,
    TheronV1SceneSearchState *search,TheronV1ScenePostSearch *post,
    TheronV1ScenePostSearchReceipt *out)
{
    return theron_v1_scene_post_search_step_with_default(source,mode,check,
        bank,size,special,NULL,state,sprite,search,post,out);
}

TheronV1ScenePostSearchRoute theron_v1_scene_post_search_resume_on_flags(
    const TheronV1SceneInputSearchReceipt *r,bool z,TheronV1ScenePostSearch *p)
{
    if (!r || !r->returned || !p || (p->phase!=WAIT_FIRST && p->phase!=WAIT_FALLBACK))
        return THERON_POST_SEARCH_INVALID;
    if (!z) {
        p->phase=DONE;
        return THERON_POST_SEARCH_RETURN;
    }
    p->phase=p->fallback?LOOK_FALLBACK:LOOK_FIRST;
    return THERON_POST_SEARCH_LOOKUP;
}

TheronV1ScenePostSearchRoute theron_v1_scene_post_search_resume(
    const TheronV1SceneInputSearchReceipt *r,TheronV1ScenePostSearch *p)
{
    if (!r) return THERON_POST_SEARCH_INVALID;
    return theron_v1_scene_post_search_resume_on_flags(r,!r->return_a,p);
}
