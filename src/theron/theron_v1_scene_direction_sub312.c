#include "theron_v1_scene_direction_sub312.h"
#include "theron_v1_scene_media_internal.h"

bool theron_v1_scene_direction_sub312_read(const uint8_t *track,size_t size,
    const char *md5,TheronV1SceneDirectionSub312Source *out)
{
    static const uint8_t pre_jp[]={0xad,2,0x2e,0x0d,4,0x2e,0x0d,0x25,0x29,0xd0,
        0xf4,0xad,0xfa,0x2d,0xf0,3,0x4c,0x40,0xd4};
    static const uint8_t pre_us[]={0xad,3,0x2e,0x0d,5,0x2e,0x0d,0x25,0x29,0xd0,
        0xf4,0xad,0xfb,0x2d,0xf0,3,0x4c,0x4e,0xd4};
    static const uint8_t reset_jp[]={0xa9,0,0x8d,0x0d,0x29,0x9c,0x20,0x29,
        0xad,0x7a,0x2e,0xc9,0x2e,0xb0,5,0xa9,0x2e,0x8d,0x7a,0x2e,
        0xad,0xba,0x2e,0x29,1,0xd0,7,0xad,0x3a,0x2e,0xc9,0xde,0x90,0x0a,
        0xa9,0,0x8d,0xba,0x2e,0xa9,0xde,0x8d,0x3a,0x2e,0x60};
    static const uint8_t reset_us[]={0xa9,0,0x8d,0x0d,0x29,0x9c,0x20,0x29,
        0xad,0x7b,0x2e,0xc9,0x2e,0xb0,5,0xa9,0x2e,0x8d,0x7b,0x2e,
        0xad,0xbb,0x2e,0x29,1,0xd0,7,0xad,0x3b,0x2e,0xc9,0xde,0x90,0x0a,
        0xa9,0,0x8d,0xbb,0x2e,0xa9,0xde,0x8d,0x3b,0x2e,0x60};
    TheronV1SceneDirectionSub312Source s={0};
    uint8_t actual[sizeof reset_jp];
    if (!out || !theron_v1_scene_input_action_source_read(track,size,md5,&s.action))
        return false;
    s.jp=s.action.jp;
    size_t base=(s.jp?0x81800u:0x82000u)+3u*8192u;
    if (!scene_media_copy_user(track,size,md5,base+((s.jp?0xd312u:0xd320u)&8191u),
            actual,sizeof pre_jp) || memcmp(actual,s.jp?pre_jp:pre_us,sizeof pre_jp) ||
        !scene_media_copy_user(track,size,md5,base+((s.jp?0xd440u:0xd44eu)&8191u),
            actual,sizeof reset_jp) || memcmp(actual,s.jp?reset_jp:reset_us,sizeof reset_jp))
        return false;
    s.ready=true;
    *out=s;
    return true;
}

static bool valid(const TheronV1SceneDirectionSub312Source *source,
    TheronV1SceneLiveIrq *irq,TheronV1SceneDirectionSub312State *state,
    TheronV1SceneDirectionSub312Continuation *c)
{
    return source && source->ready && source->action.ready && irq && irq->pad &&
        irq->sprites && state && c;
}

static void read_gate(const TheronV1SceneLiveIrq *irq,TheronV1SceneDirectionGate *g)
{
    g->input_28b8=irq->pad->input_28b8;
    g->mode_290d=irq->pad->mode_290d;
    g->repeat_2920=irq->pad->byte_2920;
}

TheronV1SceneDirectionSub312Route theron_v1_scene_direction_sub312_begin(
    const TheronV1SceneDirectionSub312Source *source,TheronV1SceneLiveIrq *irq,
    TheronV1SceneDirectionSub312State *s,TheronV1SceneDirectionSub312Continuation *c)
{
    if (!valid(source,irq,s,c) || c->stage) return THERON_SUB312_INVALID;
    read_gate(irq,&s->gate);
    *c=(TheronV1SceneDirectionSub312Continuation){irq,s,3};
    if (s->queue_a_2e02 || s->queue_b_2e04 || s->count_2925)
        return THERON_SUB312_RETURN;
    if (s->flag_2dfa) {
        irq->pad->mode_290d=s->gate.mode_290d=0;
        irq->pad->byte_2920=s->gate.repeat_2920=0;
        TheronV1SceneSpriteIrq *v=irq->sprites;
        if (v->x_low[0]<0x2e) v->x_low[0]=0x2e;
        if ((v->flags[0]&1u) || v->y_low[0]>=0xde) {
            v->flags[0]=0;
            v->y_low[0]=0xde;
        }
        return THERON_SUB312_RETURN;
    }
    c->stage=1;
    return THERON_SUB312_CALL_D4EC;
}

TheronV1SceneDirectionSub312Route theron_v1_scene_direction_sub312_resume(
    const TheronV1SceneDirectionSub312Source *source,TheronV1SceneLiveIrq *irq,
    TheronV1SceneDirectionSub312State *s,TheronV1SceneDirectionSub312Continuation *c)
{
    if (!valid(source,irq,s,c) || c->stage!=1 || c->irq!=irq || c->state!=s)
        return THERON_SUB312_INVALID;
    read_gate(irq,&s->gate);
    TheronV1SceneDirectionRoute route=theron_v1_scene_direction_gate(&source->action,&s->gate);
    if (route==THERON_DIRECTION_INVALID) return THERON_SUB312_INVALID;
    irq->pad->byte_2920=s->gate.repeat_2920;
    c->stage=3;
    return route==THERON_DIRECTION_CONTINUE ?
        THERON_SUB312_CONTINUE_D353 : THERON_SUB312_CONTINUE_D3BC;
}
