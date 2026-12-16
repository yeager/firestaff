#include "theron_v1_scene_direction_queue.h"

bool theron_v1_scene_direction_queue_read(const uint8_t *track,size_t size,
    const char *md5,TheronV1SceneDirectionQueueSource *out)
{
    TheronV1SceneDirectionQueueSource result={0};
    if (!out || !theron_v1_scene_direction_return_read(track,size,md5,&result.direction) ||
        !theron_v1_scene_queue_read(track,size,md5,&result.queue)) return false;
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
