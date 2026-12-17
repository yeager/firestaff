#include "theron_v1_scene_direction_flow.h"

enum { FLOW_D4EC=1, FLOW_D312, FLOW_DONE, FLOW_BRIDGE };

bool theron_v1_scene_direction_flow_read(const uint8_t *track,size_t size,
    const char *md5,TheronV1SceneDirectionFlowSource *out)
{
    TheronV1SceneDirectionFlowSource s={0};
    if (!out || !theron_v1_scene_direction_queue_read(track,size,md5,&s.queue) ||
        !theron_v1_scene_direction_display_read(track,size,md5,&s.display) ||
        !theron_v1_scene_direction_sub312_read(track,size,md5,&s.sub312)) return false;
    s.ready=true; *out=s; return true;
}

bool theron_v1_scene_direction_flow_read_with_bridge(const uint8_t *track,size_t size,
    const char *md5,TheronV1SceneDirectionFlowSource *out)
{
    TheronV1SceneDirectionFlowSource s={0};
    if (!out || !theron_v1_scene_direction_flow_read(track,size,md5,&s) ||
        !theron_v1_scene_direction_bridge_read(track,size,md5,&s.bridge) ||
        s.bridge.follow.jp!=s.sub312.jp) return false;
    *out=s;
    return true;
}

static bool bound(const TheronV1SceneDirectionFlowSource *src,
    const TheronV1SceneLiveIrq *irq,const TheronV1SceneDirectionFlowState *state,
    const TheronV1SceneDirectionFlow *flow,unsigned stage)
{
    return src && src->ready && irq && irq->pad && irq->sprites && state &&
        flow && flow->source==src && flow->irq==irq && flow->state==state && flow->stage==stage;
}

static TheronV1SceneDirectionFlowRoute finish(
    const TheronV1SceneDirectionFlowSource *src,TheronV1SceneLiveIrq *irq,
    TheronV1SceneDirectionFlowState *s,TheronV1SceneDirectionFlow *f,bool binary)
{
    TheronV1SceneDirectionQueueRoute r=theron_v1_scene_direction_queue_zero_finish(
        &src->queue,irq,&s->zero,&f->zero,&s->pending,&s->queue,binary,&s->entry);
    if (r==THERON_DIRECTION_QUEUE_INVALID) return THERON_DIRECTION_FLOW_INVALID;
    *f=(TheronV1SceneDirectionFlow){0};
    return r==THERON_DIRECTION_QUEUE_CONTINUE_CCBE ?
        THERON_DIRECTION_FLOW_CONTINUE_CCBE:THERON_DIRECTION_FLOW_DONE;
}

static TheronV1SceneDirectionFlowRoute advance(
    const TheronV1SceneDirectionFlowSource *,TheronV1SceneLiveIrq *,
    TheronV1SceneDirectionFlowState *,TheronV1SceneDirectionFlow *,
    bool,const uint8_t *,size_t,uint8_t *);

static TheronV1SceneDirectionFlowRoute bridge_yield(TheronV1SceneDirectionFlow *f,
    TheronV1SceneDirectionBridgeRoute r)
{
    f->stage=FLOW_BRIDGE; f->bridge_pending=r;
    switch (r) {
    case THERON_BRIDGE_CALL_D4EC: return THERON_DIRECTION_FLOW_CALL_D4EC;
    case THERON_BRIDGE_CALL_D588: return THERON_DIRECTION_FLOW_CALL_D588;
    case THERON_BRIDGE_CALL_SEARCH: return THERON_DIRECTION_FLOW_CALL_SEARCH;
    case THERON_BRIDGE_CALL_TAIL_SEARCH: return THERON_DIRECTION_FLOW_CALL_TAIL_SEARCH;
    case THERON_BRIDGE_POST_LOOKUP: return THERON_DIRECTION_FLOW_POST_LOOKUP;
    case THERON_BRIDGE_POST_RECHECK: return THERON_DIRECTION_FLOW_POST_RECHECK;
    default: return THERON_DIRECTION_FLOW_INVALID;
    }
}

/* Advance until a caller-owned source call is needed or the IRQ completes. */
static TheronV1SceneDirectionFlowRoute advance(
    const TheronV1SceneDirectionFlowSource *src,TheronV1SceneLiveIrq *irq,
    TheronV1SceneDirectionFlowState *s,TheronV1SceneDirectionFlow *f,
    bool binary,const uint8_t *page,size_t size,uint8_t *count)
{
    for (unsigned i=0;i<3;i++) {
        TheronV1SceneDirectionDisplayRoute d;
        if (!f->display.stage)
            d=theron_v1_scene_direction_display_begin(&src->display,irq,&s->zero,
                &f->zero,&f->display);
        else
            d=theron_v1_scene_direction_display_resume(&src->display,irq,&s->zero,
                &f->zero,&f->display);
        if (d==THERON_DIRECTION_DISPLAY_INVALID) return THERON_DIRECTION_FLOW_INVALID;
        if (d==THERON_DIRECTION_DISPLAY_DONE) return finish(src,irq,s,f,binary);
        if (!theron_v1_scene_direction_refresh_begin(&src->display,irq,&f->display,
                &f->refresh)) return THERON_DIRECTION_FLOW_INVALID;
        if (f->bridge_enabled) {
            f->bridge=(TheronV1SceneDirectionBridge){0};
            TheronV1SceneDirectionBridgeRoute br=theron_v1_scene_direction_bridge_begin(
                &src->bridge,&s->bridge_ram,&f->bridge);
            if (br!=THERON_BRIDGE_DONE) return bridge_yield(f,br);
            if (!theron_v1_scene_direction_refresh_finish(&src->display,irq,&f->display,
                    &f->refresh,page,size,count)) return THERON_DIRECTION_FLOW_INVALID;
            continue;
        }
        f->sub312=(TheronV1SceneDirectionSub312Continuation){0};
        TheronV1SceneDirectionSub312Route sub=theron_v1_scene_direction_sub312_begin(
            &src->sub312,irq,&s->sub312,&f->sub312);
        if (sub==THERON_SUB312_CALL_D4EC) {
            f->stage=FLOW_D4EC;
            return THERON_DIRECTION_FLOW_CALL_D4EC;
        }
        if (sub!=THERON_SUB312_RETURN ||
            !theron_v1_scene_direction_refresh_finish(&src->display,irq,&f->display,
                &f->refresh,page,size,count)) return THERON_DIRECTION_FLOW_INVALID;
    }
    return THERON_DIRECTION_FLOW_INVALID;
}

static TheronV1SceneDirectionFlowRoute flow_begin(
    const TheronV1SceneDirectionFlowSource *src,TheronV1SceneLiveIrq *irq,
    TheronV1SceneDirectionFlowState *s,TheronV1SceneDirectionFlow *f,
    uint8_t base,uint8_t mpr[8],bool decimal,bool binary,
    const uint8_t *page,size_t size,uint8_t *count,bool bridge_enabled)
{
    if (!src || !src->ready || (bridge_enabled && !src->bridge.ready) ||
        !irq || !s || !f || f->stage || f->irq ||
        f->state || f->source || !page || size!=8192u || !count) return THERON_DIRECTION_FLOW_INVALID;
    TheronV1SceneDirectionZeroRoute r=theron_v1_scene_direction_queue_d26b_zero_begin(
        &src->queue,irq,&s->zero,&f->zero,base,mpr,decimal);
    if (r==THERON_DIRECTION_ZERO_INVALID) return THERON_DIRECTION_FLOW_INVALID;
    f->source=src; f->irq=irq; f->state=s; f->binary=binary; f->stage=FLOW_DONE;
    f->bridge_enabled=bridge_enabled;
    if (bridge_enabled) {
        s->bridge_ram.irq=irq; s->bridge_ram.zero=&s->zero; s->bridge_ram.sub=&s->sub312;
    }
    if (r==THERON_DIRECTION_ZERO_RETURN) return finish(src,irq,s,f,binary);
    return advance(src,irq,s,f,binary,page,size,count);
}

TheronV1SceneDirectionFlowRoute theron_v1_scene_direction_flow_begin(
    const TheronV1SceneDirectionFlowSource *src,TheronV1SceneLiveIrq *irq,
    TheronV1SceneDirectionFlowState *s,TheronV1SceneDirectionFlow *f,
    uint8_t base,uint8_t mpr[8],bool decimal,bool binary,
    const uint8_t *page,size_t size,uint8_t *count)
{
    return flow_begin(src,irq,s,f,base,mpr,decimal,binary,page,size,count,false);
}

TheronV1SceneDirectionFlowRoute theron_v1_scene_direction_flow_begin_with_bridge(
    const TheronV1SceneDirectionFlowSource *src,TheronV1SceneLiveIrq *irq,
    TheronV1SceneDirectionFlowState *s,TheronV1SceneDirectionFlow *f,
    uint8_t base,uint8_t mpr[8],bool decimal,bool binary,
    const uint8_t *page,size_t size,uint8_t *count)
{
    return flow_begin(src,irq,s,f,base,mpr,decimal,binary,page,size,count,true);
}

TheronV1SceneDirectionFlowRoute theron_v1_scene_direction_flow_after_d4ec(
    const TheronV1SceneDirectionFlowSource *src,TheronV1SceneLiveIrq *irq,
    TheronV1SceneDirectionFlowState *s,TheronV1SceneDirectionFlow *f)
{
    if (!bound(src,irq,s,f,FLOW_D4EC)) return THERON_DIRECTION_FLOW_INVALID;
    TheronV1SceneDirectionSub312Route r=theron_v1_scene_direction_sub312_resume(
        &src->sub312,irq,&s->sub312,&f->sub312);
    if (r==THERON_SUB312_CONTINUE_D353 || r==THERON_SUB312_CONTINUE_D3BC) {
        f->stage=FLOW_D312;
        return r==THERON_SUB312_CONTINUE_D353 ? THERON_DIRECTION_FLOW_CONTINUE_D353:
            THERON_DIRECTION_FLOW_CONTINUE_D3BC;
    }
    return THERON_DIRECTION_FLOW_INVALID;
}

TheronV1SceneDirectionFlowRoute theron_v1_scene_direction_flow_after_d312(
    const TheronV1SceneDirectionFlowSource *src,TheronV1SceneLiveIrq *irq,
    TheronV1SceneDirectionFlowState *s,TheronV1SceneDirectionFlow *f,bool binary,
    const uint8_t *page,size_t size,uint8_t *count)
{
    if (!bound(src,irq,s,f,FLOW_D312) || binary!=f->binary || !page || size!=8192u || !count ||
        !theron_v1_scene_direction_refresh_finish(&src->display,irq,&f->display,
            &f->refresh,page,size,count)) return THERON_DIRECTION_FLOW_INVALID;
    f->stage=FLOW_DONE;
    return advance(src,irq,s,f,binary,page,size,count);
}

static bool bridge_bound(const TheronV1SceneDirectionFlowSource *src,
    const TheronV1SceneLiveIrq *irq,const TheronV1SceneDirectionFlowState *s,
    const TheronV1SceneDirectionFlow *f,const uint8_t *page,size_t size,
    const uint8_t *count)
{
    return bound(src,irq,s,f,FLOW_BRIDGE) && f->bridge_enabled &&
        s->bridge_ram.irq==irq && s->bridge_ram.zero==&s->zero &&
        s->bridge_ram.sub==&s->sub312 && page && size==8192u && count;
}

static TheronV1SceneDirectionFlowRoute bridge_resume(
    const TheronV1SceneDirectionFlowSource *src,TheronV1SceneLiveIrq *irq,
    TheronV1SceneDirectionFlowState *s,TheronV1SceneDirectionFlow *f,
    TheronV1SceneDirectionBridgeRoute r,const uint8_t *page,size_t size,uint8_t *count)
{
    if (r==THERON_BRIDGE_INVALID) return THERON_DIRECTION_FLOW_INVALID;
    if (r!=THERON_BRIDGE_DONE) return bridge_yield(f,r);
    if (!theron_v1_scene_direction_refresh_finish(&src->display,irq,&f->display,
            &f->refresh,page,size,count)) return THERON_DIRECTION_FLOW_INVALID;
    f->stage=FLOW_DONE;
    return advance(src,irq,s,f,f->binary,page,size,count);
}

TheronV1SceneDirectionFlowRoute theron_v1_scene_direction_flow_after_check(
    const TheronV1SceneDirectionFlowSource *src,TheronV1SceneLiveIrq *irq,
    TheronV1SceneDirectionFlowState *s,TheronV1SceneDirectionFlow *f,
    uint8_t a,bool n,bool z,const uint8_t *page,size_t size,uint8_t *count)
{
    if (!bridge_bound(src,irq,s,f,page,size,count) ||
        f->bridge_pending!=THERON_BRIDGE_CALL_D4EC) return THERON_DIRECTION_FLOW_INVALID;
    TheronV1SceneDirectionBridgeRoute r=theron_v1_scene_direction_bridge_check(
        &src->bridge,&s->bridge_ram,&f->bridge,a,n,z);
    return bridge_resume(src,irq,s,f,r,page,size,count);
}

TheronV1SceneDirectionFlowRoute theron_v1_scene_direction_flow_after_special(
    const TheronV1SceneDirectionFlowSource *src,TheronV1SceneLiveIrq *irq,
    TheronV1SceneDirectionFlowState *s,TheronV1SceneDirectionFlow *f,
    uint8_t a,const uint8_t *page,size_t size,uint8_t *count)
{
    if (!bridge_bound(src,irq,s,f,page,size,count) ||
        f->bridge_pending!=THERON_BRIDGE_CALL_D588) return THERON_DIRECTION_FLOW_INVALID;
    TheronV1SceneDirectionBridgeRoute r=theron_v1_scene_direction_bridge_special(
        &src->bridge,&s->bridge_ram,&f->bridge,a);
    return bridge_resume(src,irq,s,f,r,page,size,count);
}

TheronV1SceneDirectionFlowRoute theron_v1_scene_direction_flow_after_search(
    const TheronV1SceneDirectionFlowSource *src,TheronV1SceneLiveIrq *irq,
    TheronV1SceneDirectionFlowState *s,TheronV1SceneDirectionFlow *f,
    uint8_t a,bool z,const uint8_t *page,size_t size,uint8_t *count)
{
    if (!bridge_bound(src,irq,s,f,page,size,count) ||
        (f->bridge_pending!=THERON_BRIDGE_CALL_SEARCH &&
         f->bridge_pending!=THERON_BRIDGE_CALL_TAIL_SEARCH)) return THERON_DIRECTION_FLOW_INVALID;
    TheronV1SceneDirectionBridgeRoute r=theron_v1_scene_direction_bridge_search(
        &src->bridge,&s->bridge_ram,&f->bridge,a,z);
    return bridge_resume(src,irq,s,f,r,page,size,count);
}

TheronV1SceneDirectionFlowRoute theron_v1_scene_direction_flow_after_post(
    const TheronV1SceneDirectionFlowSource *src,TheronV1SceneLiveIrq *irq,
    TheronV1SceneDirectionFlowState *s,TheronV1SceneDirectionFlow *f,
    const uint8_t *page,size_t size,uint8_t *count)
{
    if (!bridge_bound(src,irq,s,f,page,size,count) ||
        (f->bridge_pending!=THERON_BRIDGE_POST_LOOKUP &&
         f->bridge_pending!=THERON_BRIDGE_POST_RECHECK)) return THERON_DIRECTION_FLOW_INVALID;
    return bridge_resume(src,irq,s,f,THERON_BRIDGE_DONE,page,size,count);
}
