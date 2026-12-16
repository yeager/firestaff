#include "theron_v1_scene_queue_dispatch.h"

bool theron_v1_scene_queue_read(const uint8_t *track,size_t size,const char *md5,
    TheronV1SceneQueueSource *out)
{
    TheronV1SceneQueueSource result={0};
    if (!out || !theron_v1_scene_ccbe_read(track,size,md5,&result.ccbe)) return false;
    result.ready=true; *out=result;
    return true;
}

TheronV1SceneQueueRoute theron_v1_scene_queue_dispatch(
    const TheronV1SceneQueueSource *source,TheronV1SceneLiveIrq *irq,
    TheronV1ScenePendingInput *pending,TheronV1SceneCc88Queue *queue,
    uint8_t value_2911,bool binary_mode,TheronV1SceneCcbeEntry *entry)
{
    if (!source || !source->ready || !queue || !entry) return THERON_QUEUE_INVALID;
    /* The bank mapper uses ADC on the nonzero-$CD route. */
    if (!binary_mode && irq && irq->pad && pending && !pending->pending_2e06 &&
        queue->read_2908!=queue->write_2909 && irq->pad->zp_cd)
        return THERON_QUEUE_INVALID;
    const TheronV1SceneCc9eSource *cc9e=&source->ccbe.cc9e;
    const TheronV1SceneCc88Source *cc88=&cc9e->cc88;
    const TheronV1SceneCc80Source *cc80=&cc88->cc80;
    const TheronV1SceneCc4dSource *cc4d=&cc80->cc4d;
    TheronV1SceneCc4dRoute pending_route=theron_v1_scene_cc4d_pending_return(cc4d,irq,pending);
    if (pending_route==THERON_CC4D_IRQ_DONE) return THERON_QUEUE_IRQ_DONE;
    if (pending_route!=THERON_CC4D_CONTINUE_CC80) return THERON_QUEUE_INVALID;
    TheronV1SceneCc80Route empty=theron_v1_scene_cc80_return(cc80,irq,pending,
        queue->read_2908,queue->write_2909);
    if (empty==THERON_CC80_IRQ_DONE) return THERON_QUEUE_IRQ_DONE;
    if (empty!=THERON_CC80_CONTINUE_CC88) return THERON_QUEUE_INVALID;
    TheronV1SceneCc88Route insert=theron_v1_scene_cc88_return(cc88,irq,pending,queue);
    if (insert==THERON_CC88_IRQ_DONE) return THERON_QUEUE_IRQ_DONE;
    if (insert!=THERON_CC88_CONTINUE_CC9E) return THERON_QUEUE_INVALID;
    TheronV1SceneCcbeEntry next;
    TheronV1SceneCc9eRoute select=theron_v1_scene_cc9e_return(cc9e,irq,pending,
        queue,value_2911,&next);
    if (select==THERON_CC9E_IRQ_DONE) return THERON_QUEUE_IRQ_DONE;
    if (select!=THERON_CC9E_CONTINUE_CCBE) return THERON_QUEUE_INVALID;
    if (!binary_mode) {
        *entry=next;
        return THERON_QUEUE_CONTINUE_CCBE;
    }
    if (!theron_v1_scene_ccbe_return(&source->ccbe,irq,pending,queue,true))
        return THERON_QUEUE_INVALID;
    return THERON_QUEUE_IRQ_DONE;
}
