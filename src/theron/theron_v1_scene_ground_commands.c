#include "theron_v1_scene_ground_commands.h"
#include "theron_v1_scene_media_internal.h"
#include <string.h>
#define TAG UINT32_C(0x47434d31)
enum { READY=1, LOOKUP, DRAW, CONTINUE, RTS, EXTERNAL, DONE };
enum { SIMPLE=1, LOOKUP_MODE };

bool theron_v1_scene_ground_commands_read(const uint8_t *data,size_t size,
    const char *md5,TheronV1SceneGroundCommandsSource *out)
{
    TheronV1SceneGroundCommandsSource s={0};
    if (!out || !theron_v1_scene_ground_lookup_bridge_read(data,size,md5,&s.handlers) ||
        !theron_v1_scene_ground_dispatch_read(data,size,md5,&s.dispatch)) return false;
    size_t off=(s.dispatch.jp?0x81800u:0x82000u)+8u*8192u+
        ((s.dispatch.jp?0xb0d9u:0xb15cu)&8191u);
    if (!scene_media_copy_user(data,size,md5,off,s.commands,sizeof s.commands) ||
        s.commands[18]!=0xff) return false;
    s.tag=TAG; *out=s; return true;
}
static bool valid(const TheronV1SceneGroundCommandsSource *s,
    const TheronV1BitmapBlockBus *b,TheronV1SceneMapMpr map,uint8_t mpr5,bool decimal,
    const TheronV1SceneGroundCommands *st,uint16_t *pc)
{
    return s && s->tag==TAG && b && b->read && b->write && b->map_mpr5 &&
        map && mpr5==0x70 && !decimal && st && pc;
}
TheronV1SceneGroundCommandsAction theron_v1_scene_ground_commands_begin(
    const TheronV1SceneGroundCommandsSource *s,const TheronV1BitmapBlockBus *b,
    uint8_t *ram,size_t size,TheronV1SceneGroundCommands *st,uint16_t *pc)
{
    if (!s || s->tag!=TAG || !b || !b->read || !b->write || !ram || size<8192u ||
        !st || st->phase || !pc) return THERON_COMMANDS_INVALID;
    uint16_t call=s->dispatch.jp?0xb0d6u:0xb159u;
    uint16_t parser=s->dispatch.jp?0xb02du:0xb0b0u;
    if (b->read(b->context,call)!=0x20 ||
        b->read(b->context,(uint16_t)(call+1u))!=(uint8_t)parser ||
        b->read(b->context,(uint16_t)(call+2u))!=(uint8_t)(parser>>8u))
        return THERON_COMMANDS_INVALID;
    uint16_t raw=(uint16_t)(call+2u);
    for (unsigned i=0;i<sizeof s->commands;++i)
        if (b->read(b->context,(uint16_t)(raw+1u+i))!=s->commands[i])
            return THERON_COMMANDS_INVALID;
    TheronV1SceneGroundCommands next={0};
    next.saved_pointer=(uint16_t)(ram[1]|(unsigned)ram[2]<<8u);
    next.cursor=1; next.phase=READY;
    ram[1]=(uint8_t)raw; ram[2]=(uint8_t)(raw>>8u);
    uint16_t entry=(uint16_t)(parser+3u);
    ram[3]=(uint8_t)entry; ram[4]=(uint8_t)(entry>>8u);
    ram[0x71c]=0;
    *st=next; *pc=(uint16_t)(parser+8u); return THERON_COMMANDS_NEXT;
}
TheronV1SceneGroundCommandsAction theron_v1_scene_ground_commands_after_owner(
    const TheronV1SceneGroundCommandsSource *s,const TheronV1SceneGroundOwnerCall *call,
    const TheronV1BitmapBlockBus *b,uint8_t *ram,size_t size,
    TheronV1SceneGroundCommands *st,uint16_t *pc)
{
    if (!s || s->tag!=TAG || !call || call->pc!=(s->dispatch.jp?0xb02du:0xb0b0u) ||
        call->inline_address!=(s->dispatch.jp?0xb0d9u:0xb15cu))
        return THERON_COMMANDS_INVALID;
    return theron_v1_scene_ground_commands_begin(s,b,ram,size,st,pc);
}
static TheronV1SceneGroundCommandsAction simple_action(
    TheronV1SceneGroundHandlerAction a,TheronV1SceneGroundCommands *st)
{
    switch (a) {
    case THERON_GROUND_HANDLER_DRAW: st->phase=DRAW; return THERON_COMMANDS_DRAW;
    case THERON_GROUND_HANDLER_CONTINUE: st->phase=CONTINUE; return THERON_COMMANDS_CONTINUE;
    case THERON_GROUND_HANDLER_RETURN: st->phase=RTS; return THERON_COMMANDS_RTS;
    default: return THERON_COMMANDS_INVALID;
    }
}
static TheronV1SceneGroundCommandsAction lookup_action(
    TheronV1SceneGroundLookupBridgeAction a,TheronV1SceneGroundCommands *st)
{
    switch (a) {
    case THERON_LOOKUP_BRIDGE_SCAN: st->phase=LOOKUP; return THERON_COMMANDS_SCAN;
    case THERON_LOOKUP_BRIDGE_DRAW: st->phase=DRAW; return THERON_COMMANDS_DRAW;
    case THERON_LOOKUP_BRIDGE_CONTINUE: st->phase=CONTINUE; return THERON_COMMANDS_CONTINUE;
    case THERON_LOOKUP_BRIDGE_RETURN: st->phase=RTS; return THERON_COMMANDS_RTS;
    case THERON_LOOKUP_BRIDGE_EXTERNAL: st->phase=EXTERNAL; return THERON_COMMANDS_EXTERNAL;
    default: return THERON_COMMANDS_INVALID;
    }
}
TheronV1SceneGroundCommandsAction theron_v1_scene_ground_commands_step(
    const TheronV1SceneGroundCommandsSource *s,const TheronV1BitmapBlockBus *b,
    TheronV1SceneMapMpr map,uint8_t *ram,size_t size,TheronV1SceneGroundBankView view,
    void *ctx,uint8_t mpr5,bool decimal,uint8_t x,TheronV1SceneGroundCommands *st,
    uint16_t *pc)
{
    if (!valid(s,b,map,mpr5,decimal,st,pc) || !ram || size<8192u || !view)
        return THERON_COMMANDS_INVALID;
    if (st->phase==LOOKUP)
        return lookup_action(theron_v1_scene_ground_lookup_bridge_step(&s->handlers,b,map,
            ram,size,view,ctx,mpr5,false,&st->lookup,pc),st);
    if (st->phase!=READY || st->cursor>19u) return THERON_COMMANDS_INVALID;
    uint16_t raw=(uint16_t)(ram[1]|(unsigned)ram[2]<<8u);
    if (raw!=(s->dispatch.jp?0xb0d8u:0xb15bu)) return THERON_COMMANDS_INVALID;
    unsigned off=st->cursor-1u;
    if (off==18u) {
        uint16_t target=(uint16_t)(raw+(uint8_t)(st->cursor+1u));
        ram[3]=(uint8_t)target; ram[4]=(uint8_t)(target>>8u);
        ram[1]=(uint8_t)st->saved_pointer; ram[2]=(uint8_t)(st->saved_pointer>>8u);
        st->phase=DONE; *pc=target; return THERON_COMMANDS_DONE;
    }
    if (off>=18u || off%3u) return THERON_COMMANDS_INVALID;
    uint8_t tag=s->commands[off], family=tag&0xe0u;
    bool selected=family==0xe0u ? tag==ram[0x47] :
        family==ram[0x47] && (!(tag&31u) || ((tag&31u)&ram[0x48]));
    st->cursor=(uint8_t)(st->cursor+3u);
    if (!selected) {
        *pc=s->dispatch.jp?0xb035u:0xb0b8u; return THERON_COMMANDS_NEXT;
    }
    uint16_t handler=(uint16_t)(s->commands[off+1u]|(unsigned)s->commands[off+2u]<<8u);
    uint16_t patch=s->dispatch.jp?0xb06bu:0xb0eeu;
    b->write(b->context,patch,(uint8_t)handler);
    b->write(b->context,(uint16_t)(patch+1u),(uint8_t)(handler>>8u));
    bool special=handler==(s->dispatch.jp?0xb104u:0xb187u) ||
                 handler==(s->dispatch.jp?0xb13eu:0xb1c1u);
    if (special && !(ram[0x4b]==0xfe && ram[0x4c]==0xff)) {
        st->mode=LOOKUP_MODE;
        TheronV1SceneGroundLookupBridgeAction a=theron_v1_scene_ground_lookup_bridge_begin(
            &s->handlers,b,map,ram,size,handler,mpr5,false,x,st->cursor,&st->lookup,pc);
        if (a==THERON_LOOKUP_BRIDGE_UNSUPPORTED) {
            st->phase=EXTERNAL; *pc=handler; return THERON_COMMANDS_EXTERNAL;
        }
        return lookup_action(a,st);
    }
    st->mode=SIMPLE;
    TheronV1SceneGroundHandlerAction a=theron_v1_scene_ground_handler_begin_xy(
        &s->handlers.handler,b,map,handler,mpr5,false,x,st->cursor,&st->simple,pc);
    if (a==THERON_GROUND_HANDLER_UNSUPPORTED) {
        st->phase=EXTERNAL; *pc=handler; return THERON_COMMANDS_EXTERNAL;
    }
    return simple_action(a,st);
}
TheronV1SceneGroundCommandsAction theron_v1_scene_ground_commands_draw_return(
    const TheronV1SceneGroundCommandsSource *s,const TheronV1BitmapBlockBus *b,
    TheronV1SceneMapMpr map,uint8_t mpr5,bool decimal,uint16_t returned,
    TheronV1SceneGroundCommands *st,uint16_t *pc)
{
    if (!valid(s,b,map,mpr5,decimal,st,pc) || st->phase!=DRAW)
        return THERON_COMMANDS_INVALID;
    if (st->mode==LOOKUP_MODE)
        return lookup_action(theron_v1_scene_ground_lookup_bridge_draw_return(
            &s->handlers,returned,&st->lookup,pc),st);
    return simple_action(theron_v1_scene_ground_handler_resume(&s->handlers.handler,b,
        map,mpr5,false,returned,&st->simple,pc),st);
}
TheronV1SceneGroundCommandsAction theron_v1_scene_ground_commands_continue(
    const TheronV1SceneGroundCommandsSource *s,const TheronV1BitmapBlockBus *b,
    TheronV1SceneMapMpr map,uint8_t *ram,size_t size,uint8_t mpr5,bool decimal,
    uint8_t y,TheronV1SceneGroundCommands *st,uint16_t *pc)
{
    if (!valid(s,b,map,mpr5,decimal,st,pc) || !ram || size<8192u ||
        st->phase!=CONTINUE) return THERON_COMMANDS_INVALID;
    if (st->mode==LOOKUP_MODE) {
        TheronV1SceneGroundLookupBridgeAction a=theron_v1_scene_ground_lookup_bridge_continue(
            &s->handlers,b,map,ram,size,mpr5,false,y,&st->lookup,pc);
        if (a==THERON_LOOKUP_BRIDGE_UNSUPPORTED) {
            st->phase=EXTERNAL; *pc=s->dispatch.jp?0xb111u:0xb194u;
            return THERON_COMMANDS_EXTERNAL;
        }
        return lookup_action(a,st);
    }
    TheronV1SceneGroundHandlerAction a=theron_v1_scene_ground_handler_continue_b104(
        &s->handlers.handler,b,map,mpr5,false,y,&st->simple,pc);
    if (a==THERON_GROUND_HANDLER_UNSUPPORTED) {
        st->phase=EXTERNAL; *pc=s->dispatch.jp?0xb111u:0xb194u;
        return THERON_COMMANDS_EXTERNAL;
    }
    return simple_action(a,st);
}
bool theron_v1_scene_ground_commands_rts(const TheronV1SceneGroundCommandsSource *s,
    uint16_t returned,TheronV1SceneGroundCommands *st)
{
    if (!s || s->tag!=TAG || !st || (st->phase!=RTS && st->phase!=EXTERNAL) ||
        returned!=(s->dispatch.jp?0xb06du:0xb0f0u)) return false;
    st->phase=READY; return true;
}

TheronV1SceneGroundCommandsAction theron_v1_scene_ground_commands_draw_step(
    const TheronV1SceneGroundCommandsSource *s,const TheronV1BitmapBlockBus *b,
    TheronV1SceneMapMpr map,Theron_V1_VdcDevice *vdc,uint8_t mpr6,bool decimal,
    TheronV1SceneGroundCommands *st,uint16_t *pc)
{
    if (!s || s->tag!=TAG || !b || !b->read || !b->write || !b->map_mpr5 ||
        !map || !vdc || !st || !pc || st->phase!=DRAW || decimal || mpr6!=0x69u)
        return THERON_COMMANDS_INVALID;
    TheronV1SceneObjectRender *render;
    if (st->mode==SIMPLE) render=&st->simple.render;
    else if (st->mode==LOOKUP_MODE) render=&st->lookup.render;
    else return THERON_COMMANDS_INVALID;
    uint16_t next;
    TheronV1SceneObjectRenderAction a=theron_v1_scene_object_render_step(
        &s->handlers.handler.render,vdc,b,map,mpr6,false,render,&next);
    if (a==THERON_OBJECT_RENDER_TILE) { *pc=next; return THERON_COMMANDS_DRAW; }
    if (a!=THERON_OBJECT_RENDER_RETURN) return THERON_COMMANDS_INVALID;
    /* The object return restored its saved MPR5 through the bus. */
    return theron_v1_scene_ground_commands_draw_return(s,b,map,
        render->object.saved_mpr5,false,next,st,pc);
}
