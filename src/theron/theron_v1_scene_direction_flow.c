#include "theron_v1_scene_direction_flow.h"

enum { FLOW_D4EC=1, FLOW_D312, FLOW_DONE };

bool theron_v1_scene_direction_flow_read(const uint8_t *track,size_t size,
    const char *md5,TheronV1SceneDirectionFlowSource *out)
{
    TheronV1SceneDirectionFlowSource s={0};
    if (!out || !theron_v1_scene_direction_queue_read(track,size,md5,&s.queue) ||
        !theron_v1_scene_direction_display_read(track,size,md5,&s.display) ||
        !theron_v1_scene_direction_sub312_read(track,size,md5,&s.sub312)) return false;
    s.ready=true; *out=s; return true;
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

TheronV1SceneDirectionFlowRoute theron_v1_scene_direction_flow_begin(
    const TheronV1SceneDirectionFlowSource *src,TheronV1SceneLiveIrq *irq,
    TheronV1SceneDirectionFlowState *s,TheronV1SceneDirectionFlow *f,
    uint8_t base,uint8_t mpr[8],bool decimal,bool binary,
    const uint8_t *page,size_t size,uint8_t *count)
{
    if (!src || !src->ready || !irq || !s || !f || f->stage || f->irq ||
        f->state || f->source || !page || size!=8192u || !count) return THERON_DIRECTION_FLOW_INVALID;
    TheronV1SceneDirectionZeroRoute r=theron_v1_scene_direction_queue_d26b_zero_begin(
        &src->queue,irq,&s->zero,&f->zero,base,mpr,decimal);
    if (r==THERON_DIRECTION_ZERO_INVALID) return THERON_DIRECTION_FLOW_INVALID;
    f->source=src; f->irq=irq; f->state=s; f->binary=binary; f->stage=FLOW_DONE;
    if (r==THERON_DIRECTION_ZERO_RETURN) return finish(src,irq,s,f,binary);
    return advance(src,irq,s,f,binary,page,size,count);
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
