#include "theron_v1_scene_direction_bridge.h"

bool theron_v1_scene_direction_bridge_read(const uint8_t *track,size_t size,
    const char *md5,TheronV1SceneDirectionBridgeSource *out)
{
    TheronV1SceneDirectionBridgeSource s={0};
    if (!out || !theron_v1_scene_direction_follow_read(track,size,md5,&s.follow) ||
        !theron_v1_scene_post_search_read(track,size,md5,&s.post) ||
        !theron_v1_scene_mode_source_read(track,size,md5,&s.mode) ||
        !theron_v1_scene_turn_source_read(track,size,md5,&s.turn) ||
        s.follow.jp!=s.post.jp || s.post.jp!=s.mode.jp) return false;
    s.ready=true; *out=s;
    return true;
}

static bool valid(const TheronV1SceneDirectionBridgeSource *s,
    const TheronV1SceneDirectionBridgeRam *r,const TheronV1SceneDirectionBridge *b)
{
    return s && s->ready && r && r->irq && r->irq->pad && r->irq->sprites &&
        r->zero && r->sub && b;
}

/* Source aliases are loaded at each boundary. No CPU registers are inferred. */
static void load(TheronV1SceneDirectionBridgeRam *r,TheronV1SceneDirectionBridge *b)
{
    TheronV1SceneJoypadIrq *p=r->irq->pad;
    TheronV1SceneSpriteIrq *v=r->irq->sprites;
    TheronV1SceneDirectionZeroState *z=r->zero;
    TheronV1SceneInputDispatchState *s=&b->live.input;
    s->gate=r->sub->gate;
    s->gate.input_28b8=p->input_28b8;
    s->gate.mode_290d=p->mode_290d;
    s->gate.repeat_2920=p->byte_2920;
    s->gate.last_directions_2912=z->last_dirs_2912;
    s->c7=p->zp_c7; s->c8=r->c8; s->c9=p->zp_c9; s->ca=r->ca; s->cb=p->zp_cb;
    s->sprite_y_2e3a=v->y_low[0];
    b->live.sprite=(TheronV1SceneDirectionSprite){p->zp_cd,v->y_low[0],v->flags[0],
        z->last_2911,v->x_low[0]};
    b->live.zp_db=r->db;
}

static void store(TheronV1SceneDirectionBridgeRam *r,const TheronV1SceneDirectionBridge *b)
{
    TheronV1SceneJoypadIrq *p=r->irq->pad;
    TheronV1SceneSpriteIrq *v=r->irq->sprites;
    TheronV1SceneDirectionZeroState *z=r->zero;
    const TheronV1SceneInputDispatchState *s=&b->live.input;
    r->sub->gate=s->gate;
    p->input_28b8=s->gate.input_28b8; p->mode_290d=s->gate.mode_290d;
    p->byte_2920=s->gate.repeat_2920;
    p->zp_c7=s->c7; r->c8=s->c8; p->zp_c9=s->c9; r->ca=s->ca; p->zp_cb=s->cb;
    p->zp_cd=b->live.sprite.zp_cd;
    v->x_low[0]=b->live.sprite.sprite_x_2e7a;
    v->y_low[0]=b->live.sprite.sprite_y_2e3a;
    v->flags[0]=b->live.sprite.sprite_flags_2eba;
    r->db=b->live.zp_db;
    z->last_2911=b->live.sprite.last_2911;
    z->last_dirs_2912=s->gate.last_directions_2912;
    z->input_28b8=p->input_28b8; z->phase_2920=p->byte_2920;
    z->x_2e7a=v->x_low[0]; z->y_2e3a=v->y_low[0]; z->flags_2eba=v->flags[0];
}

enum { SUB_CHECK=1,FOLLOW_CHECK,SPECIAL,SEARCH,TAIL,TURN_CHECK,POST,DONE };
static bool active(const TheronV1SceneDirectionBridgeSource *s,
    const TheronV1SceneDirectionBridgeRam *r,const TheronV1SceneDirectionBridge *b)
{
    return valid(s,r,b) && b->ram==r;
}

static TheronV1SceneDirectionBridgeRoute follow_route(
    TheronV1SceneDirectionBridgeRam *r,TheronV1SceneDirectionBridge *b,
    TheronV1SceneDirectionFollowRoute route)
{
    store(r,b);
    switch (route) {
    case THERON_FOLLOW_CALL_D4EC: b->stage=FOLLOW_CHECK; return THERON_BRIDGE_CALL_D4EC;
    case THERON_FOLLOW_CALL_D588: b->stage=SPECIAL; return THERON_BRIDGE_CALL_D588;
    case THERON_FOLLOW_SEARCH: b->stage=SEARCH; return THERON_BRIDGE_CALL_SEARCH;
    case THERON_FOLLOW_TAIL_SEARCH: b->stage=TAIL; return THERON_BRIDGE_CALL_TAIL_SEARCH;
    case THERON_FOLLOW_RETURN:
        b->return_a=b->follow_call.return_a; b->stage=DONE; return THERON_BRIDGE_DONE;
    default: return THERON_BRIDGE_INVALID;
    }
}

static TheronV1SceneTurnState turn_view(const TheronV1SceneDirectionBridge *b)
{
    const TheronV1SceneInputDispatchState *s=&b->live.input;
    return (TheronV1SceneTurnState){s->gate.aux_290e,s->gate.mode_290d,
        s->gate.saved_2910,s->cb,s->c7,s->c8};
}

static void turn_apply(TheronV1SceneDirectionBridge *b,const TheronV1SceneTurnState *t)
{
    TheronV1SceneInputDispatchState *s=&b->live.input;
    s->gate.aux_290e=t->aux_290e; s->gate.mode_290d=t->mode_290d;
    s->gate.saved_2910=t->saved_2910;
    s->cb=t->zp_cb; s->c7=t->zp_c7; s->c8=t->zp_c8;
}

static TheronV1SceneDirectionBridgeRoute turn_route(
    const TheronV1SceneDirectionBridgeSource *s,TheronV1SceneDirectionBridgeRam *r,
    TheronV1SceneDirectionBridge *b,TheronV1SceneTurnRoute route,uint8_t a)
{
    switch (route) {
    case THERON_TURN_NEEDS_CHECK:
        b->stage=TURN_CHECK; store(r,b); return THERON_BRIDGE_CALL_D4EC;
    case THERON_TURN_RETURN:
        b->stage=DONE; b->return_a=a; store(r,b); return THERON_BRIDGE_DONE;
    case THERON_TURN_RECHECK:
        return follow_route(r,b,theron_v1_scene_direction_follow_current(
            &s->follow,&b->live,&b->follow_call));
    case THERON_TURN_IDLE:
        return follow_route(r,b,theron_v1_scene_direction_follow_idle(
            &s->follow,&b->live,&b->follow_call));
    case THERON_TURN_MODE: {
        /* $D3AB stores the selected byte. Mode 5 also clears sprite Y
         * before the $D479 call. */
        TheronV1SceneInputDispatchState *v=&b->live.input;
        v->gate.mode_290d=(v->cb&0x80u)?v->c7:v->c8;
        if (v->gate.mode_290d==5u)
            v->sprite_y_2e3a=b->live.sprite.sprite_y_2e3a=0;
        b->stage=SEARCH; store(r,b); return THERON_BRIDGE_CALL_SEARCH;
    }
    default: return THERON_BRIDGE_INVALID;
    }
}

static TheronV1SceneDirectionBridgeRoute turn_begin(
    const TheronV1SceneDirectionBridgeSource *s,TheronV1SceneDirectionBridgeRam *r,
    TheronV1SceneDirectionBridge *b)
{
    TheronV1SceneTurnState t=turn_view(b);
    TheronV1SceneTurnRoute route=theron_v1_scene_turn_begin(&s->turn,&t);
    turn_apply(b,&t);
    return turn_route(s,r,b,route,0);
}

static TheronV1SceneDirectionBridgeRoute turn_retry(
    const TheronV1SceneDirectionBridgeSource *s,TheronV1SceneDirectionBridgeRam *r,
    TheronV1SceneDirectionBridge *b)
{
    /* $D372 re-samples the live input before changing $290E. */
    uint8_t input=b->live.input.gate.input_28b8;
    if (input&0x80u) --b->live.input.gate.aux_290e;
    else if (input&0x20u) ++b->live.input.gate.aux_290e;
    else return follow_route(r,b,theron_v1_scene_direction_follow_current(
        &s->follow,&b->live,&b->follow_call));
    return turn_begin(s,r,b);
}

static TheronV1SceneDirectionBridgeRoute after_sub(
    const TheronV1SceneDirectionBridgeSource *s,TheronV1SceneDirectionBridgeRam *r,
    TheronV1SceneDirectionBridge *b,TheronV1SceneDirectionSub312Route route)
{
    if (route==THERON_SUB312_INVALID) return THERON_BRIDGE_INVALID;
    r->zero->last_dirs_2912=r->sub->gate.last_directions_2912;
    load(r,b);
    if (route==THERON_SUB312_RETURN) {
        b->stage=DONE; store(r,b); return THERON_BRIDGE_DONE;
    }
    TheronV1SceneDirectionFollowRoute f;
    if (route==THERON_SUB312_CONTINUE_D3BC) {
        f=theron_v1_scene_direction_follow_current(&s->follow,&b->live,&b->follow_call);
    } else {
        TheronV1SceneInputDispatchRoute d=theron_v1_scene_input_dispatch(&s->follow.dispatch,
            &b->live.input);
        b->live.sprite.sprite_y_2e3a=b->live.input.sprite_y_2e3a;
        switch (d) {
        case THERON_INPUT_DISPATCH_CHECK_CURRENT:
            f=theron_v1_scene_direction_follow_current(&s->follow,&b->live,&b->follow_call); break;
        case THERON_INPUT_DISPATCH_IDLE:
            f=theron_v1_scene_direction_follow_idle(&s->follow,&b->live,&b->follow_call); break;
        case THERON_INPUT_DISPATCH_SEARCH:
            store(r,b); b->stage=SEARCH; return THERON_BRIDGE_CALL_SEARCH;
        case THERON_INPUT_DISPATCH_CHECK_TURN:
            return turn_begin(s,r,b);
        default: return THERON_BRIDGE_INVALID;
        }
    }
    return follow_route(r,b,f);
}

TheronV1SceneDirectionBridgeRoute theron_v1_scene_direction_bridge_begin(
    const TheronV1SceneDirectionBridgeSource *s,TheronV1SceneDirectionBridgeRam *r,
    TheronV1SceneDirectionBridge *b)
{
    if (!valid(s,r,b) || b->stage || b->ram) return THERON_BRIDGE_INVALID;
    b->ram=r;
    r->sub->gate.last_directions_2912=r->zero->last_dirs_2912;
    TheronV1SceneDirectionSub312Route route=theron_v1_scene_direction_sub312_begin(
        &s->follow.sub312,r->irq,r->sub,&b->sub_call);
    if (route==THERON_SUB312_CALL_D4EC) {
        b->stage=SUB_CHECK;
        load(r,b); store(r,b);
        return THERON_BRIDGE_CALL_D4EC;
    }
    return after_sub(s,r,b,route);
}

TheronV1SceneDirectionBridgeRoute theron_v1_scene_direction_bridge_check(
    const TheronV1SceneDirectionBridgeSource *s,TheronV1SceneDirectionBridgeRam *r,
    TheronV1SceneDirectionBridge *b,uint8_t a,bool n,bool z)
{
    if (!active(s,r,b) || (b->stage!=SUB_CHECK && b->stage!=FOLLOW_CHECK &&
        b->stage!=TURN_CHECK)) return THERON_BRIDGE_INVALID;
    if (b->stage==TURN_CHECK) {
        load(r,b);
        TheronV1SceneTurnState t=turn_view(b);
        TheronV1SceneTurnCheck check=n?THERON_CHECK_NEGATIVE:
            z?THERON_CHECK_ZERO:THERON_CHECK_NONZERO;
        TheronV1SceneTurnRoute route=theron_v1_scene_turn_finish(&s->turn,&t,check);
        turn_apply(b,&t);
        if (route==THERON_TURN_RETRY) return turn_retry(s,r,b);
        return turn_route(s,r,b,route,a);
    }
    if (b->stage==SUB_CHECK) {
        r->sub->gate.last_directions_2912=r->zero->last_dirs_2912;
        TheronV1SceneDirectionSub312Route route=theron_v1_scene_direction_sub312_resume(
            &s->follow.sub312,r->irq,r->sub,&b->sub_call);
        return after_sub(s,r,b,route);
    }
    load(r,b);
    TheronV1SceneDirectionFollowRoute f=theron_v1_scene_direction_follow_check(
        &s->follow,&b->live,&b->follow_call,a,n,z);
    return follow_route(r,b,f);
}

TheronV1SceneDirectionBridgeRoute theron_v1_scene_direction_bridge_special(
    const TheronV1SceneDirectionBridgeSource *s,TheronV1SceneDirectionBridgeRam *r,
    TheronV1SceneDirectionBridge *b,uint8_t a)
{
    if (!active(s,r,b) || b->stage!=SPECIAL) return THERON_BRIDGE_INVALID;
    load(r,b);
    TheronV1SceneDirectionFollowRoute f=theron_v1_scene_direction_follow_special(
        &s->follow,&b->live,&b->follow_call,a);
    return follow_route(r,b,f);
}

TheronV1SceneDirectionBridgeRoute theron_v1_scene_direction_bridge_search(
    const TheronV1SceneDirectionBridgeSource *s,TheronV1SceneDirectionBridgeRam *r,
    TheronV1SceneDirectionBridge *b,uint8_t a,bool z)
{
    if (!active(s,r,b) || (b->stage!=SEARCH && b->stage!=TAIL))
        return THERON_BRIDGE_INVALID;
    load(r,b);
    bool post=b->stage==SEARCH && z;
    if (b->follow_call.stage) {
        TheronV1SceneDirectionFollowRoute f=theron_v1_scene_direction_follow_search(
            &s->follow,&b->live,&b->follow_call,a,z);
        if (f!=THERON_FOLLOW_RETURN && f!=THERON_FOLLOW_POST_SEARCH)
            return THERON_BRIDGE_INVALID;
    }
    if (!post) {
        b->return_a=a; b->stage=DONE; store(r,b);
        return THERON_BRIDGE_DONE;
    }
    TheronV1ScenePostSearchRoute p=theron_v1_scene_post_search_begin_on_zero(
        &s->post,&s->mode,z,&b->live.input,&b->post);
    if (p!=THERON_POST_SEARCH_LOOKUP && p!=THERON_POST_SEARCH_RECHECK)
        return THERON_BRIDGE_INVALID;
    b->stage=POST; store(r,b);
    return p==THERON_POST_SEARCH_LOOKUP?THERON_BRIDGE_POST_LOOKUP:THERON_BRIDGE_POST_RECHECK;
}

bool theron_v1_scene_direction_bridge_publish(TheronV1SceneDirectionBridgeRam *r,
    TheronV1SceneDirectionBridge *b)
{
    if (!r || !r->irq || !r->irq->pad || !r->irq->sprites || !r->zero || !r->sub ||
        !b || b->ram!=r || (b->stage!=SUB_CHECK && b->stage!=FOLLOW_CHECK &&
        b->stage!=SPECIAL && b->stage!=SEARCH && b->stage!=TAIL &&
        b->stage!=TURN_CHECK && b->stage!=POST) ||
        b->live.input.sprite_y_2e3a!=b->live.sprite.sprite_y_2e3a) return false;
    store(r,b);
    return true;
}

bool theron_v1_scene_direction_bridge_reload(TheronV1SceneDirectionBridgeRam *r,
    TheronV1SceneDirectionBridge *b)
{
    if (!r || !r->irq || !r->irq->pad || !r->irq->sprites || !r->zero || !r->sub ||
        !b || b->ram!=r || (b->stage!=SUB_CHECK && b->stage!=FOLLOW_CHECK &&
        b->stage!=SPECIAL && b->stage!=SEARCH && b->stage!=TAIL &&
        b->stage!=TURN_CHECK && b->stage!=POST)) return false;
    load(r,b);
    return true;
}
