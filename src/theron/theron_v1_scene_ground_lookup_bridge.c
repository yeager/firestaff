#include "theron_v1_scene_ground_lookup_bridge.h"
#include <string.h>
#define TAG UINT32_C(0x474c4231)
enum { FIRST=1,LAST,DRAW,AFTER_DRAW,FINISHED,EXTERNAL };

bool theron_v1_scene_ground_lookup_bridge_read(const uint8_t *data,size_t size,
    const char *md5,TheronV1SceneGroundLookupBridgeSource *out)
{
    TheronV1SceneGroundLookupBridgeSource s={0};
    if (!out || !theron_v1_scene_ground_handler_read(data,size,md5,&s.handler) ||
        !theron_v1_scene_lookup_traversal_read(data,size,md5,&s.lookup) ||
        !theron_v1_scene_lookup_finish_read(data,size,md5,&s.finish)) return false;
    s.tag=TAG; *out=s; return true;
}
static bool valid(const TheronV1SceneGroundLookupBridgeSource *s,
    const TheronV1BitmapBlockBus *b,TheronV1SceneMapMpr map,uint8_t *ram,size_t size,
    uint8_t mpr5,bool decimal,TheronV1SceneGroundLookupBridge *state,uint16_t *pc)
{
    return s && s->tag==TAG && b && b->read && b->write && b->map_mpr5 &&
        map && ram && size>=8192u && mpr5==0x70u && !decimal && state && pc;
}
static bool eligible(const uint8_t *ram,uint8_t x,uint8_t y)
{
    return x<8u && (x|y) && !(ram[0x4b]==0xfe && ram[0x4c]==0xff);
}
static bool start(const TheronV1SceneGroundLookupBridgeSource *s,uint8_t *ram,
    size_t size,uint16_t call,uint8_t x,uint8_t y,TheronV1SceneGroundLookupBridge *st)
{
    if (!eligible(ram,x,y)) return false;
    st->saved_pointer=(uint16_t)(ram[1]|(unsigned)ram[2]<<8u);
    uint16_t raw=(uint16_t)(call+2u), target=s->handler.jp?0xa620u:0xa62eu;
    ram[1]=(uint8_t)raw; ram[2]=(uint8_t)(raw>>8u);
    ram[3]=(uint8_t)target; ram[4]=(uint8_t)(target>>8u);
    ram[0x57]=x; ram[0x58]=y; ram[0x52]=1;
    st->lookup.active=false;
    return theron_v1_scene_lookup_traversal_begin(&s->lookup,ram,size,false,&st->lookup)==
        THERON_LOOKUP_TRAVERSAL_NEXT;
}
TheronV1SceneGroundLookupBridgeAction theron_v1_scene_ground_lookup_bridge_begin(
    const TheronV1SceneGroundLookupBridgeSource *s,const TheronV1BitmapBlockBus *b,
    TheronV1SceneMapMpr map,uint8_t *ram,size_t size,uint16_t handler,uint8_t mpr5,
    bool decimal,uint8_t x,uint8_t y,TheronV1SceneGroundLookupBridge *st,uint16_t *pc)
{
    if (!valid(s,b,map,ram,size,mpr5,decimal,st,pc) || st->phase)
        return THERON_LOOKUP_BRIDGE_INVALID;
    if ((handler!=(s->handler.jp?0xb104u:0xb187u) &&
         handler!=(s->handler.jp?0xb13eu:0xb1c1u)) || !eligible(ram,x,y))
        return THERON_LOOKUP_BRIDGE_UNSUPPORTED;
    uint16_t lookup_call=handler;
    if (b->read(b->context,handler)!=0x20 ||
        b->read(b->context,(uint16_t)(handler+1u))!=(s->handler.jp?0x1d:0x2b) ||
        b->read(b->context,(uint16_t)(handler+2u))!=0xa6 ||
        b->read(b->context,(uint16_t)(handler+5u))!=1)
        return THERON_LOOKUP_BRIDGE_INVALID;
    memset(st,0,sizeof *st); st->handler=handler;
    if (!start(s,ram,size,lookup_call,x,y,st)) return THERON_LOOKUP_BRIDGE_INVALID;
    st->phase=FIRST; *pc=s->handler.jp?0xa63fu:0xa64du;
    return THERON_LOOKUP_BRIDGE_SCAN;
}
TheronV1SceneGroundLookupBridgeAction theron_v1_scene_ground_lookup_bridge_step(
    const TheronV1SceneGroundLookupBridgeSource *s,const TheronV1BitmapBlockBus *b,
    TheronV1SceneMapMpr map,uint8_t *ram,size_t size,TheronV1SceneGroundBankView view,
    void *ctx,uint8_t mpr5,bool decimal,TheronV1SceneGroundLookupBridge *st,uint16_t *pc)
{
    if (!valid(s,b,map,ram,size,mpr5,decimal,st,pc) ||
        (st->phase!=FIRST && st->phase!=LAST)) return THERON_LOOKUP_BRIDGE_INVALID;
    TheronV1SceneLookupTraversalStep step;
    TheronV1SceneLookupTraversalAction a=theron_v1_scene_lookup_traversal_step(
        &s->lookup,&st->lookup,ram,size,false,view,map,ctx,&step);
    if (a==THERON_LOOKUP_TRAVERSAL_INVALID) return THERON_LOOKUP_BRIDGE_INVALID;
    if (a==THERON_LOOKUP_TRAVERSAL_UNSUPPORTED) {
        st->phase=EXTERNAL; *pc=s->handler.jp?0xa63fu:0xa64du;
        return THERON_LOOKUP_BRIDGE_EXTERNAL;
    }
    if (a==THERON_LOOKUP_TRAVERSAL_NEXT) {
        *pc=s->handler.jp?0xa63fu:0xa64du; return THERON_LOOKUP_BRIDGE_SCAN;
    }
    uint16_t returned;
    if (!theron_v1_scene_lookup_finish(&s->finish,ram,size,st->saved_pointer,false,&returned)) {
        /* $A686 can loop to $A63C/$A2D3. Admit its early $A48F
         * return and the $27BC=0 preparation only. */
        if ((ram[0x57]|ram[0x58]) && !ram[0x7b1] && !ram[0x7b2] &&
            !ram[0x7b3] && !ram[0x7bc] && ram[0x7af]==0xff && ram[0x7b0]==0xff) {
            bool count=ram[0x53]<2u || ram[0x7c4]==1u;
            ram[0x7c3]=(uint8_t)(count && (ram[0x57]&15u)<3u);
            uint8_t direction=(uint8_t)((ram[0x57]&15u)-1u);
            ram[0x53]=ram[0x7bd]=direction;
            uint16_t pair=(uint16_t)(ram[0x57]|(unsigned)ram[0x58]<<8u);
            pair>>=4u; ram[0x57]=(uint8_t)pair; ram[0x58]=(uint8_t)(pair>>8u);
            ++ram[0x7c4]; ram[0x54]=(uint8_t)((ram[0x3f]+direction)&3u);
            ram[0x36]=ram[0x55]; ram[0x37]=ram[0x56];
            ram[0x7c8]=(uint8_t)((ram[0x54]&1u)<<3u);
            st->lookup.active=true;
            *pc=s->handler.jp?0xa63fu:0xa64du;
            return THERON_LOOKUP_BRIDGE_SCAN;
        }
        st->phase=EXTERNAL; *pc=s->handler.jp?0xa686u:0xa694u;
        return THERON_LOOKUP_BRIDGE_EXTERNAL;
    }
    uint16_t first=s->handler.jp?0xb104u:0xb187u;
    if (st->phase==LAST || st->handler!=first) {
        uint16_t expected=st->phase==LAST ?
            (uint16_t)(s->handler.jp?0xb11cu:0xb19fu) : (uint16_t)(st->handler+6u);
        if (returned!=expected) return THERON_LOOKUP_BRIDGE_INVALID;
        ram[0x71c]=(uint8_t)(ram[0x71c]+1u);
        *pc=st->phase==LAST ? (uint16_t)(s->handler.jp?0xb11fu:0xb1a2u) :
                              (uint16_t)(st->handler+9u);
        st->phase=FINISHED; return THERON_LOOKUP_BRIDGE_RETURN;
    }
    uint16_t draw=s->handler.jp?0xb10au:0xb18du;
    if (returned!=draw) return THERON_LOOKUP_BRIDGE_INVALID;
    uint16_t next;
    TheronV1SceneObjectRenderAction render=theron_v1_scene_object_render_begin(
        &s->handler.render,b,map,(uint16_t)(draw+2u),mpr5,false,&st->render,&next);
    if (render==THERON_OBJECT_RENDER_TILE) {
        st->phase=DRAW; *pc=0xc522u; return THERON_LOOKUP_BRIDGE_DRAW;
    }
    if (render==THERON_OBJECT_RENDER_RETURN && next==(uint16_t)(draw+7u)) {
        st->phase=AFTER_DRAW; *pc=next; return THERON_LOOKUP_BRIDGE_CONTINUE;
    }
    return THERON_LOOKUP_BRIDGE_INVALID;
}
TheronV1SceneGroundLookupBridgeAction theron_v1_scene_ground_lookup_bridge_draw_return(
    const TheronV1SceneGroundLookupBridgeSource *s,uint16_t returned,
    TheronV1SceneGroundLookupBridge *st,uint16_t *pc)
{
    if (!s || s->tag!=TAG || !st || !pc || st->phase!=DRAW ||
        st->render.object.pending || returned!=(s->handler.jp?0xb111u:0xb194u))
        return THERON_LOOKUP_BRIDGE_INVALID;
    st->phase=AFTER_DRAW; *pc=returned; return THERON_LOOKUP_BRIDGE_CONTINUE;
}
TheronV1SceneGroundLookupBridgeAction theron_v1_scene_ground_lookup_bridge_continue(
    const TheronV1SceneGroundLookupBridgeSource *s,const TheronV1BitmapBlockBus *b,
    TheronV1SceneMapMpr map,uint8_t *ram,size_t size,uint8_t mpr5,bool decimal,
    uint8_t y,TheronV1SceneGroundLookupBridge *st,uint16_t *pc)
{
    if (!valid(s,b,map,ram,size,mpr5,decimal,st,pc) || st->phase!=AFTER_DRAW)
        return THERON_LOOKUP_BRIDGE_INVALID;
    if (ram[0x51] || !eligible(ram,0,y)) return THERON_LOOKUP_BRIDGE_UNSUPPORTED;
    ram[0x727]=ram[0x720]=ram[0x721]=0; ram[0x71b]=0xff;
    if (s->handler.jp) ram[0x71f]=0;
    if (!start(s,ram,size,s->handler.jp?0xb116u:0xb199u,0,y,st))
        return THERON_LOOKUP_BRIDGE_INVALID;
    st->phase=LAST; *pc=s->handler.jp?0xa63fu:0xa64du;
    return THERON_LOOKUP_BRIDGE_SCAN;
}
