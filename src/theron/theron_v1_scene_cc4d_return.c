#include "theron_v1_scene_cc4d_return.h"
#include "theron_v1_scene_media_internal.h"

bool theron_v1_scene_cc4d_read(const uint8_t *track,size_t size,const char *md5,
    TheronV1SceneCc4dSource *out)
{
    static const uint8_t jp_code[]={0xad,0x7a,0x2e,0x85,0xc9,0xa9,5,
        0x20,0x05,0x45,0x20,0x4d,0xcc,0xad,0xb8,0x28,0x29,0x0d,0x8d,0x1d,0x29,0x60};
    static const uint8_t us_code[]={0xad,0x7b,0x2e,0x85,0xc9,0xa9,5,
        0x20,0x0b,0x45,0x20,0x4d,0xcc,0xad,0xb8,0x28,0x29,0x0d,0x8d,0x1d,0x29,0x60};
    TheronV1SceneCc4dSource result={0};
    uint8_t actual[sizeof jp_code];
    bool jp=scene_media_jp(md5);
    if (!out || !theron_v1_scene_input_action_source_read(track,size,md5,&result.action) ||
        !scene_media_copy_user(track,size,md5,(jp?0x81800u:0x82000u)+
            ((jp?0x4768u:0x476eu)&8191u),actual,sizeof actual) ||
        memcmp(actual,jp?jp_code:us_code,sizeof actual)) return false;
    result.ready=true; result.jp=jp; *out=result;
    return true;
}

TheronV1SceneCc4dRoute theron_v1_scene_cc4d_pending_return(
    const TheronV1SceneCc4dSource *source,TheronV1SceneLiveIrq *irq,
    TheronV1ScenePendingInput *pending)
{
    if (!source || !source->ready || !irq || !irq->pad || !irq->sprites ||
        !pending || pending->zp_cb!=irq->pad->zp_cb ||
        pending->pending_2e06!=irq->pad->gate_2e06 ||
        pending->count_2922!=irq->sprites->gate_2922 ||
        pending->sprite_x_2e7a!=irq->sprites->x_low[0] ||
        pending->sprite_y_2e3a!=irq->sprites->y_low[0])
        return THERON_CC4D_INVALID;
    TheronV1ScenePendingInput p=*pending;
    TheronV1ScenePendingRoute route=theron_v1_scene_pending_input(&source->action,&p);
    if (route==THERON_PENDING_INVALID) return THERON_CC4D_INVALID;
    TheronV1SceneJoypadIrq pad=*irq->pad;
    TheronV1SceneSpriteIrq sprites=*irq->sprites;
    TheronV1SceneLiveIrq next=*irq;
    next.pad=&pad; next.sprites=&sprites;
    pad.gate_2e06=p.pending_2e06;
    sprites.gate_2922=p.count_2922;
    sprites.x_low[0]=p.sprite_x_2e7a;
    sprites.y_low[0]=p.sprite_y_2e3a;
    /* Check the live IRQ stage on a private copy. At $CC80 the
     * source has not yet returned, so discard that copy. */
    if (theron_v1_scene_live_irq_after_cc4d(&next)!=THERON_LIVE_IRQ_DONE)
        return THERON_CC4D_INVALID;
    if (route==THERON_PENDING_CONTINUE_CC80) return THERON_CC4D_CONTINUE_CC80;
    *pending=p; *irq->pad=pad; *irq->sprites=sprites; *irq=next;
    return THERON_CC4D_IRQ_DONE;
}
