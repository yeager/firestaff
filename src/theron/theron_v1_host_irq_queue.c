#include "theron_v1_host_irq_queue.h"
#include "theron_v1_scene_media_internal.h"

bool theron_v1_host_irq_queue_read(const uint8_t *track,size_t size,const char *md5,
    TheronV1HostIrqQueueSource *out)
{
    static const uint8_t pad[]={0xa9,1,0x8d,0,0x10,0xa9,3,0x8d,0,0x10,
        0xa9,1,0x8d,0,0x10,0x48,0x68,0xad,0,0x10,0x0a,0x0a,0x0a,0x0a,
        0x8d,0xb8,0x28,0xa9,0,0x8d,0,0x10,0x48,0x68,0xad,0,0x10,0x29,0x0f,
        0x0d,0xb8,0x28,0x49,0xff,0x8d,0xb8,0x28};
    static const uint8_t irq_jp[]={0xad,0x22,0x29,0xf0,4,0xee,0x27,0x29,0x60,
        0xad,0x0d,0x29,0xc9,0,0xd0,7,0xad,0xb8,0x28,0x29,0x0f,0xd0,0x0a,
        0xa9,3,0x20,5,0x45,0x20,0x6b,0xd2};
    static const uint8_t irq_us[]={0xad,0x22,0x29,0xf0,4,0xee,0x27,0x29,0x60,
        0xad,0x0d,0x29,0xc9,0,0xd0,7,0xad,0xb8,0x28,0x29,0x0f,0xd0,0x0a,
        0xa9,3,0x20,0x0b,0x45,0x20,0x79,0xd2};
    TheronV1HostIrqQueueSource result={0};
    uint8_t a[sizeof pad],b[sizeof irq_jp];
    bool jp=scene_media_jp(md5);
    size_t base=jp?0x81800u:0x82000u;
    if (!out || !theron_v1_scene_queue_read(track,size,md5,&result.queue) ||
        !scene_media_copy_user(track,size,md5,base+((jp?0x44b0u:0x44b6u)&8191u),a,sizeof a) ||
        !scene_media_copy_user(track,size,md5,base+((jp?0x4701u:0x4707u)&8191u),b,sizeof b) ||
        memcmp(a,pad,sizeof a) || memcmp(b,jp?irq_jp:irq_us,sizeof b)) return false;
    result.ready=true; *out=result;
    return true;
}

TheronV1HostIrqQueueRoute theron_v1_host_irq_poll_queue(
    const TheronV1HostIrqQueueSource *source,TheronV1SceneLiveIrq *irq,uint8_t held,
    TheronV1ScenePendingInput *pending,TheronV1SceneCc88Queue *queue,
    uint8_t value_2911,bool binary_mode,TheronV1SceneCcbeEntry *entry)
{
    if (!source || !source->ready || !irq || !irq->clock || !irq->pad ||
        !irq->sprites || !pending || !queue || !entry) return THERON_HOST_QUEUE_INVALID;
    TheronV1SceneLiveIrq next=*irq;
    TheronV1SceneClock clock=*irq->clock;
    TheronV1SceneJoypadIrq pad=*irq->pad;
    TheronV1SceneSpriteIrq sprites=*irq->sprites;
    TheronV1ScenePendingInput p=*pending;
    TheronV1SceneCc88Queue q=*queue;
    TheronV1SceneCcbeEntry e={0};
    next.clock=&clock; next.pad=&pad; next.sprites=&sprites;
    TheronV1SceneLiveIrqResult route=theron_v1_host_irq_sample_pad(&next,held);
    TheronV1HostIrqQueueRoute result;
    if (route==THERON_LIVE_IRQ_DONE) result=THERON_HOST_QUEUE_DONE;
    else if (route==THERON_LIVE_IRQ_RESET_E000) result=THERON_HOST_QUEUE_RESET_E000;
    else if (route==THERON_LIVE_IRQ_CALL_D26B) result=THERON_HOST_QUEUE_CALL_D26B;
    else if (route==THERON_LIVE_IRQ_CALL_CC4D) {
        p.zp_cb=pad.zp_cb; p.pending_2e06=pad.gate_2e06;
        p.count_2922=sprites.gate_2922;
        p.sprite_x_2e7a=sprites.x_low[0]; p.sprite_y_2e3a=sprites.y_low[0];
        TheronV1SceneQueueRoute qr=theron_v1_scene_queue_dispatch(&source->queue,
            &next,&p,&q,value_2911,binary_mode,&e);
        if (qr==THERON_QUEUE_IRQ_DONE) result=THERON_HOST_QUEUE_DONE;
        else if (qr==THERON_QUEUE_CONTINUE_CCBE) result=THERON_HOST_QUEUE_CONTINUE_CCBE;
        else return THERON_HOST_QUEUE_INVALID;
    } else return THERON_HOST_QUEUE_INVALID;
    TheronV1SceneClock *live_clock=irq->clock;
    TheronV1SceneJoypadIrq *live_pad=irq->pad;
    TheronV1SceneSpriteIrq *live_sprites=irq->sprites;
    *live_clock=clock; *live_pad=pad; *live_sprites=sprites;
    if (next.stage) {
        next.clock=live_clock; next.pad=live_pad; next.sprites=live_sprites;
    }
    *irq=next; *pending=p; *queue=q;
    if (result==THERON_HOST_QUEUE_CONTINUE_CCBE) *entry=e;
    return result;
}
