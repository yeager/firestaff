#ifndef THERON_V1_SCENE_VBLANK_WAIT_H
#define THERON_V1_SCENE_VBLANK_WAIT_H
#include "theron_v1_scene_clock_source.h"
#include <stddef.h>

typedef struct { bool ready,jp; } TheronV1SceneVblankWaitSource;
bool theron_v1_scene_vblank_wait_source_read(const uint8_t *track,size_t size,
    const char *md5,TheronV1SceneVblankWaitSource *out);

typedef struct {
    uint8_t phase,first,last;
    bool saved_irq_enabled;
} TheronV1SceneVblankWait;
typedef enum {
    THERON_VBLANK_WAIT_INVALID=-1,
    THERON_VBLANK_WAIT_SAMPLE,
    THERON_VBLANK_WAIT_PENDING,
    THERON_VBLANK_WAIT_DONE
} TheronV1SceneVblankWaitResult;

/* At $4526 / $452C, PHP and CLI. Sample the timer separately because an
 * IRQ may occur after CLI and before LDA $28B7. irq_enabled represents
 * the caller's live I flag (inverted). */
TheronV1SceneVblankWaitResult theron_v1_scene_vblank_wait_enter(
    const TheronV1SceneVblankWaitSource *source,TheronV1SceneVblankWait *wait,
    bool *irq_enabled);
TheronV1SceneVblankWaitResult theron_v1_scene_vblank_wait_sample(
    const TheronV1SceneVblankWaitSource *source,TheronV1SceneVblankWait *wait,
    const TheronV1SceneClock *clock);
/* Poll only between completed IRQs. On a changed timer, PLP restores
 * the prior interrupt-enable state. Other saved processor flags remain
 * caller-owned. first/last can be passed to the startup BAT wait. */
TheronV1SceneVblankWaitResult theron_v1_scene_vblank_wait_poll(
    const TheronV1SceneVblankWaitSource *source,TheronV1SceneVblankWait *wait,
    const TheronV1SceneClock *clock,bool *irq_enabled);
#endif
