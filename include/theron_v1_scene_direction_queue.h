#ifndef THERON_V1_SCENE_DIRECTION_QUEUE_H
#define THERON_V1_SCENE_DIRECTION_QUEUE_H
#include "theron_v1_scene_direction_return.h"
#include "theron_v1_scene_direction_zero.h"
#include "theron_v1_scene_queue_dispatch.h"

typedef struct {
    TheronV1SceneDirectionReturnSource direction;
    TheronV1SceneDirectionZeroSource zero;
    TheronV1SceneQueueSource queue;
    bool ready;
} TheronV1SceneDirectionQueueSource;

bool theron_v1_scene_direction_queue_read(const uint8_t *,size_t,const char *,
    TheronV1SceneDirectionQueueSource *);

/* At $D26B entry only, project its initial STA $2911. The caller owns
 * the remaining $D26B work and all subsequent writes to the shadow. */
bool theron_v1_scene_direction_queue_begin(const TheronV1SceneDirectionQueueSource *,
    TheronV1SceneDirectionSprite *);

typedef enum {
    THERON_DIRECTION_QUEUE_INVALID=-1,
    THERON_DIRECTION_QUEUE_CONTINUE_CCBE,
    THERON_DIRECTION_QUEUE_IRQ_DONE
} TheronV1SceneDirectionQueueRoute;

/* At the supported $D2F9 return, resume $D26B and the IRQ joypad
 * post-processor. If it calls $CC4D, dispatch the queue using the live
 * sprite's $2911 shadow. Other $D26B paths remain caller-owned.
 * Pending supplies the other live queue shadows. Its IRQ aliases are
 * refreshed after joypad post-processing. INVALID leaves inputs unchanged.
 * The queue projection excludes divide scratch and CPU registers. */
TheronV1SceneDirectionQueueRoute theron_v1_scene_direction_queue_return(
    const TheronV1SceneDirectionQueueSource *,TheronV1SceneLiveIrq *,
    const TheronV1SceneInputDispatchState *,const TheronV1SceneDirectionSprite *,
    TheronV1ScenePendingInput *,TheronV1SceneCc88Queue *,bool binary_mode,
    TheronV1SceneCcbeEntry *);
/* Mode-zero $D26B path. Begin at $D280 after the caller has executed
 * $44E7 and confirmed $290D=0. The active IRQ owns $28B8, $2911,
 * $2920/$2921 and sprite 0 coordinates/flags/$2927. The remaining
 * zero-state bytes are caller-owned live source shadows. A successful
 * begin projects the changes back to the IRQ objects. CALL_D5C1 leaves
 * that external call to the caller. RETURN needs no external call.
 * The continuation token must be zero initialized and kept with this IRQ. */
typedef struct {
    TheronV1SceneLiveIrq *irq;
    unsigned stage;
} TheronV1SceneDirectionZeroContinuation;
/* Enter at the live IRQ's $D26B call. $44E7 maps $00+3 into MPR3
 * before the mode-zero branch. This bounded route requires $00=$68,
 * MPR1=$F8, MPR2=$68, MPR6=$6B, and binary arithmetic. MPR3 is
 * updated on success only. Other modes/mappings remain caller-owned.
 * The return identifies the $D5C1 external call or the negative-row
 * return; finish with zero_finish after applying any external effects. */
TheronV1SceneDirectionZeroRoute theron_v1_scene_direction_queue_d26b_zero_begin(
    const TheronV1SceneDirectionQueueSource *,TheronV1SceneLiveIrq *,
    TheronV1SceneDirectionZeroState *,TheronV1SceneDirectionZeroContinuation *,
    uint8_t base_0000,uint8_t mpr[8],bool decimal_mode);
TheronV1SceneDirectionZeroRoute theron_v1_scene_direction_queue_zero_begin(
    const TheronV1SceneDirectionQueueSource *,TheronV1SceneLiveIrq *,
    TheronV1SceneDirectionZeroState *,TheronV1SceneDirectionZeroContinuation *,
    bool decimal_mode);

/* After the indicated $D5C1/$D5CF has returned, or immediately after
 * RETURN, resume $D26B and IRQ post-processing. The caller must apply
 * external call writes to the live IRQ objects and zero-state shadows
 * before finishing. Queue handling follows the existing $CC4D bridge.
 * INVALID leaves all inputs and the continuation token unchanged. */
TheronV1SceneDirectionQueueRoute theron_v1_scene_direction_queue_zero_finish(
    const TheronV1SceneDirectionQueueSource *,TheronV1SceneLiveIrq *,
    const TheronV1SceneDirectionZeroState *,TheronV1SceneDirectionZeroContinuation *,
    TheronV1ScenePendingInput *,TheronV1SceneCc88Queue *,bool binary_mode,
    TheronV1SceneCcbeEntry *);
#endif
