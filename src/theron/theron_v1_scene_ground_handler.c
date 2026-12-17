#include "theron_v1_scene_ground_handler.h"
#include "theron_v1_scene_media_internal.h"
#include <string.h>
#define TAG UINT32_C(0x47484431)
static const uint8_t jp_code[]={
    0x20,0xdf,0xc1,0xd5,0x64,0x0f,0x82,0x60,
    0xa5,0x48,0x29,0x04,0xf0,0x08,0x20,0xdf,
    0xc1,0x24,0x6e,0x13,0x82,0x60,0x20,0xdf,
    0xc1,0xf3,0x68,0x14,0x82,0x60
};
static const uint8_t us_code[]={
    0x20,0xdf,0xc1,0x7a,0x64,0x0f,0x82,0x60,
    0xa5,0x48,0x29,0x04,0xf0,0x08,0x20,0xdf,
    0xc1,0x18,0x6b,0x13,0x82,0x60,0x20,0xdf,
    0xc1,0xf3,0x65,0x14,0x82,0x60
};
static const uint8_t clear_code[]={0x64,0x47,0x60};
static const uint8_t more_jp[]={
    0x20,0x1d,0xa6,0x18,0x02,0x01,0x20,0xdf,0xc1,0xa3,0x78,0x10,
    0x82,0xa2,0x00,0x20,0x7d,0xac,0x20,0x1d,0xa6,0x49,0x03,0x01,
    0xee,0x1c,0x27,0x60
};
static const uint8_t more_us[]={
    0x20,0x2b,0xa6,0x18,0x02,0x01,0x20,0xdf,0xc1,0xb2,0x75,0x10,
    0x82,0xa2,0x00,0x20,0x8b,0xac,0x20,0x2b,0xa6,0x49,0x03,0x01,
    0xee,0x1c,0x27,0x60
};
static const uint8_t lookup_prefix[]={0x20,0x81,0x59,0x86,0x57,0x84,0x58,
    0xa0,0x03,0xb1,0x01,0x85,0x52,0xa5,0x4b,0xc9,0xfe,0xd0,0x04,
    0xa5,0x4c,0xc9,0xff,0xd0,0x03};
static const uint8_t clear_lookup[]={0x9c,0x27,0x27,0x9c,0x20,0x27,0x9c,
    0x21,0x27,0xa9,0xff,0x8d,0x1b,0x27,0x60};
bool theron_v1_scene_ground_handler_read(const uint8_t *track,size_t size,
    const char *md5,TheronV1SceneGroundHandlerSource *out)
{
    TheronV1SceneGroundHandlerSource s={0};
    if (!out || !md5 || strlen(md5)!=32u ||
        !theron_v1_track02_raw_bytes_match_md5(track,size,md5)) return false;
    bool jp=scene_media_jp(md5);
    bool us=!strcmp(md5,THERON_TRACK02_MD5_US_BIN) || scene_media_us_iso(md5);
    if (!jp && !us) return false;
    size_t base=(jp?0x81800u:0x82000u)+8u*8192u;
    uint8_t actual[sizeof jp_code];
    unsigned pc=jp?0xb120u:0xb1a3u, clear=jp?0xb29cu:0xb31fu;
    if (!scene_media_copy_user(track,size,md5,base+(pc&8191u),actual,sizeof actual) ||
        memcmp(actual,jp?jp_code:us_code,sizeof actual) ||
        !scene_media_copy_user(track,size,md5,base+(clear&8191u),actual,sizeof clear_code) ||
        memcmp(actual,clear_code,sizeof clear_code) ||
        !theron_v1_scene_object_render_read(track,size,md5,&s.render)) return false;
    static const uint8_t tail[]={0x20,0x1d,0xa6,0x21,0x03,0x01,0xee,0x1c,0x27,0x60};
    static const uint8_t tail_us[]={0x20,0x2b,0xa6,0x21,0x03,0x01,0xee,0x1c,0x27,0x60};
    const uint8_t *more=jp?more_jp:more_us;
    if (!scene_media_copy_user(track,size,md5,base+((jp?0xb104u:0xb187u)&8191u),
            actual,sizeof more_jp) || memcmp(actual,more,sizeof more_jp) ||
        !scene_media_copy_user(track,size,md5,base+((jp?0xb13eu:0xb1c1u)&8191u),
            actual,sizeof tail) || memcmp(actual,jp?tail:tail_us,sizeof tail) ||
        !scene_media_copy_user(track,size,md5,base+((jp?0xa61du:0xa62bu)&8191u),
            actual,sizeof lookup_prefix) || actual[0]!=0x20 ||
        actual[1]!=(jp?0x81:0x83) ||
        memcmp(actual+2,lookup_prefix+2,sizeof lookup_prefix-2u))
        return false;
    static const uint8_t end_jp[]={0xa9,0x04,0x4c,0xa3,0x59};
    static const uint8_t end_us[]={0xa9,0x04,0x4c,0xa5,0x59};
    static const uint8_t ac_jp[]={0xa5,0x51,0xd0,0x06,0x20,0x17,0x59,0x4c,0x47,0xad};
    static const uint8_t ac_us[]={0xa5,0x51,0xd0,0x06,0x20,0x19,0x59,0x4c,0x58,0xad};
    static const uint8_t jp_tail[]={0x9c,0x1f,0x27,0x60};
    const uint8_t rts=0x60;
    if (!scene_media_copy_user(track,size,md5,base+((jp?0xa636u:0xa644u)&8191u),
            actual,3) || actual[0]!=0x4c || actual[1]!=(jp?0xdc:0xea) || actual[2]!=0xa6 ||
        !scene_media_copy_user(track,size,md5,base+((jp?0xa6dcu:0xa6eau)&8191u),
            actual,sizeof end_jp) || memcmp(actual,jp?end_jp:end_us,sizeof end_jp) ||
        !scene_media_copy_user(track,size,md5,base+((jp?0xac7du:0xac8bu)&8191u),
            actual,sizeof ac_jp) || memcmp(actual,jp?ac_jp:ac_us,sizeof ac_jp) ||
        !scene_media_copy_user(track,size,md5,(jp?0x81800u+0x1917u:0x82000u+0x1919u),
            actual,sizeof clear_lookup) || memcmp(actual,clear_lookup,sizeof clear_lookup) ||
        !scene_media_copy_user(track,size,md5,base+((jp?0xad47u:0xad58u)&8191u),
            actual,jp?sizeof jp_tail:1u) ||
        memcmp(actual,jp?jp_tail:&rts,jp?sizeof jp_tail:1u)) return false;
    s.jp=jp; s.tag=TAG; *out=s; return true;
}
static TheronV1SceneGroundHandlerAction draw(
    const TheronV1SceneGroundHandlerSource *s,const TheronV1BitmapBlockBus *b,
    TheronV1SceneMapMpr map,uint16_t pc,uint8_t mpr5,bool decimal,
    TheronV1SceneGroundHandler *st,uint16_t *next)
{
    uint16_t raw=(uint16_t)(pc+2u);
    st->expected_pc=(uint16_t)(pc+7u);
    TheronV1SceneObjectRenderAction a=theron_v1_scene_object_render_begin(
        &s->render,b,map,raw,mpr5,decimal,&st->render,next);
    if (a==THERON_OBJECT_RENDER_TILE) {
        st->pending=true; *next=0xc522u; return THERON_GROUND_HANDLER_DRAW;
    }
    if (a==THERON_OBJECT_RENDER_RETURN && *next==st->expected_pc)
        return THERON_GROUND_HANDLER_RETURN; /* caller advances to next draw */
    return THERON_GROUND_HANDLER_INVALID;
}
static bool live(const TheronV1SceneGroundHandlerSource *s,
    const TheronV1BitmapBlockBus *b,TheronV1SceneMapMpr map,uint8_t mpr5,
    bool decimal,TheronV1SceneGroundHandler *st,uint16_t *next)
{
    return s && s->tag==TAG && b && b->read && b->write && b->map_mpr5 &&
        map && st && next && mpr5==0x70u && !decimal;
}
static bool matches(const TheronV1BitmapBlockBus *b,uint16_t pc,
    const uint8_t *bytes,size_t n)
{
    for (size_t i=0;i<n;++i)
        if (b->read(b->context,(uint16_t)(pc+i))!=bytes[i]) return false;
    return true;
}
TheronV1SceneGroundHandlerAction theron_v1_scene_ground_handler_begin(
    const TheronV1SceneGroundHandlerSource *s,const TheronV1BitmapBlockBus *b,
    TheronV1SceneMapMpr map,uint16_t handler,uint8_t mpr5,bool decimal,
    TheronV1SceneGroundHandler *st,uint16_t *next)
{
    if (!live(s,b,map,mpr5,decimal,st,next)) return THERON_GROUND_HANDLER_INVALID;
    uint16_t first=s->jp?0xb120u:0xb1a3u, cond=(uint16_t)(first+8u);
    uint16_t clear=s->jp?0xb29cu:0xb31fu;
    const uint8_t *code=s->jp?jp_code:us_code;
    if (handler!=first && handler!=cond && handler!=clear)
        return THERON_GROUND_HANDLER_UNSUPPORTED;
    if ((handler==clear && !matches(b,clear,clear_code,sizeof clear_code)) ||
        (handler!=clear && !matches(b,first,code,sizeof jp_code)))
        return THERON_GROUND_HANDLER_INVALID;
    memset(st,0,sizeof *st); st->handler=handler;
    if (handler==clear) {
        b->write(b->context,0x2047u,0); *next=(uint16_t)(clear+2u);
        return THERON_GROUND_HANDLER_RETURN;
    }
    uint16_t call=handler;
    if (handler==cond) {
        if (b->read(b->context,0x2048u)&4u) call=(uint16_t)(cond+6u);
        else call=(uint16_t)(cond+14u);
    }
    /* A clipped draw can return immediately. Continue only on the exact
     * source continuation, preserving the conditional second call. */
    for (unsigned i=0;i<2u;++i) {
        TheronV1SceneGroundHandlerAction a=draw(s,b,map,call,mpr5,decimal,st,next);
        if (a!=THERON_GROUND_HANDLER_RETURN) return a;
        if (handler==cond && call==cond+6u) { call=(uint16_t)(cond+14u); continue; }
        return THERON_GROUND_HANDLER_RETURN;
    }
    return THERON_GROUND_HANDLER_INVALID;
}
TheronV1SceneGroundHandlerAction theron_v1_scene_ground_handler_resume(
    const TheronV1SceneGroundHandlerSource *s,const TheronV1BitmapBlockBus *b,
    TheronV1SceneMapMpr map,uint8_t mpr5,bool decimal,uint16_t returned,
    TheronV1SceneGroundHandler *st,uint16_t *next)
{
    if (!live(s,b,map,mpr5,decimal,st,next) || !st->pending ||
        returned!=st->expected_pc) return THERON_GROUND_HANDLER_INVALID;
    st->pending=false;
    if (st->handler==(s->jp?0xb104u:0xb187u)) {
        *next=returned; return THERON_GROUND_HANDLER_CONTINUE;
    }
    uint16_t cond=s->jp?0xb128u:0xb1abu;
    if (st->handler==cond && returned==cond+13u) {
        TheronV1SceneGroundHandlerAction a=draw(s,b,map,(uint16_t)(cond+14u),
                                                 mpr5,decimal,st,next);
        return a;
    }
    *next=returned; return THERON_GROUND_HANDLER_RETURN;
}

/* $A61D's $FFFE branch. $5981 and $59A3 preserve $01/$02
 * across the call and leave the computed continuation in $03/$04. */
static bool sentinel(const TheronV1BitmapBlockBus *b)
{
    return b->read(b->context,0x204b)==0xfe &&
           b->read(b->context,0x204c)==0xff;
}
static void lookup_empty(const TheronV1BitmapBlockBus *b,uint16_t call,
    uint8_t inline_third,uint8_t x,uint8_t y)
{
    uint16_t pc=(uint16_t)(call+6u);
    b->write(b->context,0x2057,x); b->write(b->context,0x2058,y);
    b->write(b->context,0x2052,inline_third);
    b->write(b->context,0x2003,(uint8_t)pc);
    b->write(b->context,0x2004,(uint8_t)(pc>>8));
}
TheronV1SceneGroundHandlerAction theron_v1_scene_ground_handler_begin_xy(
    const TheronV1SceneGroundHandlerSource *s,const TheronV1BitmapBlockBus *b,
    TheronV1SceneMapMpr map,uint16_t handler,uint8_t mpr5,bool decimal,
    uint8_t x,uint8_t y,TheronV1SceneGroundHandler *st,uint16_t *next)
{
    if (!live(s,b,map,mpr5,decimal,st,next)) return THERON_GROUND_HANDLER_INVALID;
    uint16_t first=s->jp?0xb104u:0xb187u, last=s->jp?0xb13eu:0xb1c1u;
    if (handler!=first && handler!=last)
        return theron_v1_scene_ground_handler_begin(s,b,map,handler,mpr5,decimal,st,next);
    const uint8_t *code=s->jp?more_jp:more_us;
    static const uint8_t tail_jp[]={0x20,0x1d,0xa6,0x21,0x03,0x01,0xee,0x1c,0x27,0x60};
    static const uint8_t tail_us[]={0x20,0x2b,0xa6,0x21,0x03,0x01,0xee,0x1c,0x27,0x60};
    if (!sentinel(b)) return THERON_GROUND_HANDLER_UNSUPPORTED;
    if ((handler==first && !matches(b,first,code,sizeof more_jp)) ||
        (handler==last && !matches(b,last,s->jp?tail_jp:tail_us,sizeof tail_jp)))
        return THERON_GROUND_HANDLER_INVALID;
    memset(st,0,sizeof *st); st->handler=handler;
    lookup_empty(b,handler,1u,x,y);
    if (handler==last) {
        b->write(b->context,0x271c,(uint8_t)(b->read(b->context,0x271c)+1u));
        st->return_a=4; st->return_x=0x21; st->return_y=3;
        *next=(uint16_t)(last+9u); return THERON_GROUND_HANDLER_RETURN;
    }
    TheronV1SceneGroundHandlerAction a=draw(s,b,map,(uint16_t)(first+6u),mpr5,
                                          decimal,st,next);
    return a==THERON_GROUND_HANDLER_RETURN ? THERON_GROUND_HANDLER_CONTINUE : a;
}
TheronV1SceneGroundHandlerAction theron_v1_scene_ground_handler_continue_b104(
    const TheronV1SceneGroundHandlerSource *s,const TheronV1BitmapBlockBus *b,
    TheronV1SceneMapMpr map,uint8_t mpr5,bool decimal,uint8_t y,
    TheronV1SceneGroundHandler *st,uint16_t *next)
{
    if (!live(s,b,map,mpr5,decimal,st,next) || st->pending ||
        st->handler!=(s->jp?0xb104u:0xb187u) ||
        st->expected_pc!=(s->jp?0xb111u:0xb194u))
        return THERON_GROUND_HANDLER_INVALID;
    if (!sentinel(b) || b->read(b->context,0x2051))
        return THERON_GROUND_HANDLER_UNSUPPORTED;
    /* $AC7D/$AC8B, $5917/$5919, then $AD47 (JP).
     * US jumps directly to the RTS at $AD58. */
    b->write(b->context,0x2727,0); b->write(b->context,0x2720,0);
    b->write(b->context,0x2721,0); b->write(b->context,0x271b,0xff);
    if (s->jp) b->write(b->context,0x271f,0);
    lookup_empty(b,(uint16_t)(s->jp?0xb116u:0xb199u),1u,0,y);
    b->write(b->context,0x271c,(uint8_t)(b->read(b->context,0x271c)+1u));
    *next=(uint16_t)(s->jp?0xb11fu:0xb1a2u);
    st->return_a=4; st->return_x=0x49; st->return_y=3;
    st->handler=0; return THERON_GROUND_HANDLER_RETURN;
}
