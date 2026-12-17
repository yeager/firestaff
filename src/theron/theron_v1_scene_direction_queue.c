#include "theron_v1_scene_direction_queue.h"

bool theron_v1_scene_direction_queue_read(const uint8_t *track,size_t size,
    const char *md5,TheronV1SceneDirectionQueueSource *out)
{
    TheronV1SceneDirectionQueueSource result={0};
    if (!out || !theron_v1_scene_direction_return_read(track,size,md5,&result.direction) ||
        !theron_v1_scene_queue_read(track,size,md5,&result.queue) ||
        !theron_v1_scene_direction_zero_read(track,size,md5,&result.zero)) return false;
    result.ready=true; *out=result;
    return true;
}

bool theron_v1_scene_direction_queue_begin(const TheronV1SceneDirectionQueueSource *source,
    TheronV1SceneDirectionSprite *sprite)
{
    if (!source || !source->ready || !sprite) return false;
    sprite->last_2911=0;
    return true;
}

TheronV1SceneDirectionQueueRoute theron_v1_scene_direction_queue_return(
    const TheronV1SceneDirectionQueueSource *source,TheronV1SceneLiveIrq *irq,
    const TheronV1SceneInputDispatchState *state,const TheronV1SceneDirectionSprite *sprite,
    TheronV1ScenePendingInput *pending,TheronV1SceneCc88Queue *queue,bool binary_mode,
    TheronV1SceneCcbeEntry *entry)
{
    if (!source || !source->ready || !irq || !irq->pad || !irq->sprites ||
        !pending || !queue || !entry) return THERON_DIRECTION_QUEUE_INVALID;
    TheronV1SceneLiveIrq next=*irq;
    TheronV1SceneJoypadIrq pad=*irq->pad;
    TheronV1SceneSpriteIrq sprites=*irq->sprites;
    TheronV1ScenePendingInput p=*pending;
    TheronV1SceneCc88Queue q=*queue;
    TheronV1SceneCcbeEntry e={0};
    next.pad=&pad; next.sprites=&sprites;
    TheronV1SceneLiveIrqResult route=theron_v1_scene_direction_return_irq(
        &source->direction,&next,state,sprite);
    if (route==THERON_LIVE_IRQ_CALL_CC4D) {
        p.zp_cb=pad.zp_cb;
        p.pending_2e06=pad.gate_2e06;
        p.count_2922=sprites.gate_2922;
        p.sprite_x_2e7a=sprites.x_low[0];
        p.sprite_y_2e3a=sprites.y_low[0];
        TheronV1SceneQueueRoute qr=theron_v1_scene_queue_dispatch(
            &source->queue,&next,&p,&q,sprite->last_2911,binary_mode,&e);
        if (qr==THERON_QUEUE_INVALID) return THERON_DIRECTION_QUEUE_INVALID;
        route=qr==THERON_QUEUE_IRQ_DONE?THERON_LIVE_IRQ_DONE:THERON_LIVE_IRQ_CALL_CC4D;
        if (qr==THERON_QUEUE_CONTINUE_CCBE) {
            TheronV1SceneJoypadIrq *live_pad=irq->pad;
            TheronV1SceneSpriteIrq *live_sprites=irq->sprites;
            *live_pad=pad; *live_sprites=sprites;
            next.pad=live_pad; next.sprites=live_sprites;
            *irq=next; *pending=p; *queue=q; *entry=e;
            return THERON_DIRECTION_QUEUE_CONTINUE_CCBE;
        }
    }
    if (route!=THERON_LIVE_IRQ_DONE) return THERON_DIRECTION_QUEUE_INVALID;
    TheronV1SceneJoypadIrq *live_pad=irq->pad;
    TheronV1SceneSpriteIrq *live_sprites=irq->sprites;
    *live_pad=pad; *live_sprites=sprites;
    *irq=next; *pending=p; *queue=q;
    return THERON_DIRECTION_QUEUE_IRQ_DONE;
}

/* Validate the suspended $D26B return without advancing the live IRQ. */
static bool zero_irq_ready(const TheronV1SceneLiveIrq *irq)
{
    if (!irq || !irq->pad || !irq->sprites || irq->pad->mode_290d ||
        (irq->pad->input_28b8&15u) || irq->sprites->gate_2922)
        return false;
    TheronV1SceneLiveIrq next=*irq;
    TheronV1SceneJoypadIrq pad=*irq->pad;
    TheronV1SceneSpriteIrq sprites=*irq->sprites;
    next.pad=&pad; next.sprites=&sprites;
    TheronV1SceneLiveIrqResult route=theron_v1_scene_live_irq_after_d26b(&next);
    return route==THERON_LIVE_IRQ_DONE || route==THERON_LIVE_IRQ_CALL_CC4D;
}

TheronV1SceneDirectionZeroRoute theron_v1_scene_direction_queue_zero_begin(
    const TheronV1SceneDirectionQueueSource *source,TheronV1SceneLiveIrq *irq,
    TheronV1SceneDirectionZeroState *state,TheronV1SceneDirectionZeroContinuation *call,
    bool decimal_mode)
{
    if (!source || !source->ready || !state || !call || call->stage || call->irq ||
        !zero_irq_ready(irq)) return THERON_DIRECTION_ZERO_INVALID;
    TheronV1SceneDirectionZeroState s=*state;
    s.input_28b8=irq->pad->input_28b8;
    s.phase_2920=irq->pad->byte_2920;
    s.step_2921=irq->pad->byte_2921;
    s.partial_2927=irq->sprites->partial_2927;
    s.x_2e7a=irq->sprites->x_low[0];
    s.y_2e3a=irq->sprites->y_low[0];
    s.flags_2eba=irq->sprites->flags[0];
    TheronV1SceneDirectionZeroRoute route=theron_v1_scene_direction_zero_begin(
        &source->zero,&s,decimal_mode);
    if (route==THERON_DIRECTION_ZERO_INVALID) return route;
    irq->pad->byte_2920=s.phase_2920;
    irq->pad->byte_2921=s.step_2921;
    irq->sprites->x_low[0]=s.x_2e7a;
    irq->sprites->y_low[0]=s.y_2e3a;
    irq->sprites->flags[0]=s.flags_2eba;
    *state=s;
    call->irq=irq;
    call->stage=route==THERON_DIRECTION_ZERO_CALL_D5C1?1u:2u;
    return route;
}

TheronV1SceneDirectionZeroRoute theron_v1_scene_direction_queue_d26b_zero_begin(
    const TheronV1SceneDirectionQueueSource *source,TheronV1SceneLiveIrq *irq,
    TheronV1SceneDirectionZeroState *state,TheronV1SceneDirectionZeroContinuation *call,
    uint8_t base,uint8_t mpr[8],bool decimal_mode)
{
    if (!source || !source->ready || !mpr || base!=0x68u ||
        mpr[1]!=0xf8u || mpr[2]!=0x68u || mpr[6]!=0x6bu || decimal_mode)
        return THERON_DIRECTION_ZERO_INVALID;
    /* $D26B clears $2911, then $44E7 preserves A/P and writes
     * MPR3=(A=$03)+$00. $D280 replaces $2911 with $50 before
     * any further consumer. The authenticated zero reader checks the
     * $44E7 mapper as well as the $D26B branch and tables. */
    TheronV1SceneDirectionZeroRoute route=theron_v1_scene_direction_queue_zero_begin(
        source,irq,state,call,false);
    if (route!=THERON_DIRECTION_ZERO_INVALID) mpr[3]=(uint8_t)(base+3u);
    return route;
}

TheronV1SceneDirectionQueueRoute theron_v1_scene_direction_queue_zero_finish(
    const TheronV1SceneDirectionQueueSource *source,TheronV1SceneLiveIrq *irq,
    const TheronV1SceneDirectionZeroState *state,TheronV1SceneDirectionZeroContinuation *call,
    TheronV1ScenePendingInput *pending,TheronV1SceneCc88Queue *queue,bool binary_mode,
    TheronV1SceneCcbeEntry *entry)
{
    if (!source || !source->ready || !irq || !state || !call ||
        call->irq!=irq || (call->stage!=1u && call->stage!=2u) ||
        !irq->pad || !irq->sprites || !pending || !queue || !entry)
        return THERON_DIRECTION_QUEUE_INVALID;
    TheronV1SceneLiveIrq next=*irq;
    TheronV1SceneJoypadIrq pad=*irq->pad;
    TheronV1SceneSpriteIrq sprites=*irq->sprites;
    TheronV1ScenePendingInput p=*pending;
    TheronV1SceneCc88Queue q=*queue;
    TheronV1SceneCcbeEntry e={0};
    next.pad=&pad; next.sprites=&sprites;
    /* $D2EA is reached only after the external display call. */
    if (call->stage==1u) ++sprites.partial_2927;
    TheronV1SceneLiveIrqResult route=theron_v1_scene_live_irq_after_d26b(&next);
    TheronV1SceneDirectionQueueRoute result=THERON_DIRECTION_QUEUE_IRQ_DONE;
    if (route==THERON_LIVE_IRQ_CALL_CC4D) {
        p.zp_cb=pad.zp_cb; p.pending_2e06=pad.gate_2e06;
        p.count_2922=sprites.gate_2922;
        p.sprite_x_2e7a=sprites.x_low[0]; p.sprite_y_2e3a=sprites.y_low[0];
        TheronV1SceneQueueRoute qr=theron_v1_scene_queue_dispatch(
            &source->queue,&next,&p,&q,state->last_2911,binary_mode,&e);
        if (qr==THERON_QUEUE_INVALID) return THERON_DIRECTION_QUEUE_INVALID;
        if (qr==THERON_QUEUE_CONTINUE_CCBE)
            result=THERON_DIRECTION_QUEUE_CONTINUE_CCBE;
    } else if (route!=THERON_LIVE_IRQ_DONE) return THERON_DIRECTION_QUEUE_INVALID;
    TheronV1SceneJoypadIrq *live_pad=irq->pad;
    TheronV1SceneSpriteIrq *live_sprites=irq->sprites;
    *live_pad=pad; *live_sprites=sprites;
    if (next.stage) { next.pad=live_pad; next.sprites=live_sprites; }
    *irq=next; *pending=p; *queue=q;
    if (result==THERON_DIRECTION_QUEUE_CONTINUE_CCBE) *entry=e;
    *call=(TheronV1SceneDirectionZeroContinuation){0};
    return result;
}
