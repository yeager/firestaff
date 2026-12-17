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
    uint16_t cond=s->jp?0xb128u:0xb1abu;
    if (st->handler==cond && returned==cond+13u) {
        TheronV1SceneGroundHandlerAction a=draw(s,b,map,(uint16_t)(cond+14u),
                                                 mpr5,decimal,st,next);
        return a;
    }
    *next=returned; return THERON_GROUND_HANDLER_RETURN;
}
