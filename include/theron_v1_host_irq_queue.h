#ifndef THERON_V1_HOST_IRQ_QUEUE_H
#define THERON_V1_HOST_IRQ_QUEUE_H
#include "theron_v1_host_pad_adapter.h"
#include "theron_v1_scene_queue_dispatch.h"

typedef struct {
    TheronV1SceneQueueSource queue;
    bool ready;
} TheronV1HostIrqQueueSource;

bool theron_v1_host_irq_queue_read(const uint8_t *,size_t,const char *,
    TheronV1HostIrqQueueSource *);

typedef enum {
    THERON_HOST_QUEUE_INVALID=-1,
    THERON_HOST_QUEUE_DONE,
    THERON_HOST_QUEUE_RESET_E000,
    THERON_HOST_QUEUE_CALL_D26B,
    THERON_HOST_QUEUE_CONTINUE_CCBE
} TheronV1HostIrqQueueRoute;

/* At the live IRQ's POLL_PAD boundary, sample held controls once.
 * CALL_D26B and CONTINUE_CCBE leave the IRQ active for caller work.
 * Queue shadows and $2911 are caller-owned. Invalid input is atomic.
 * This does not schedule an IRQ or infer CPU cycles from host time. */
TheronV1HostIrqQueueRoute theron_v1_host_irq_poll_queue(
    const TheronV1HostIrqQueueSource *,TheronV1SceneLiveIrq *,uint8_t held,
    TheronV1ScenePendingInput *,TheronV1SceneCc88Queue *,uint8_t value_2911,
    bool binary_mode,TheronV1SceneCcbeEntry *);
#endif
