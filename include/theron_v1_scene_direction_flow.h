#ifndef THERON_V1_SCENE_DIRECTION_FLOW_H
#define THERON_V1_SCENE_DIRECTION_FLOW_H
#include "theron_v1_scene_direction_display.h"
#include "theron_v1_scene_direction_sub312.h"

typedef struct {
    TheronV1SceneDirectionQueueSource queue;
    TheronV1SceneDirectionDisplaySource display;
    TheronV1SceneDirectionSub312Source sub312;
    bool ready;
} TheronV1SceneDirectionFlowSource;
bool theron_v1_scene_direction_flow_read(const uint8_t *,size_t,const char *,
    TheronV1SceneDirectionFlowSource *);

/* Additional live shadows and queue outputs owned by the caller. */
typedef struct {
    TheronV1SceneDirectionZeroState zero;
    TheronV1SceneDirectionSub312State sub312;
    TheronV1ScenePendingInput pending;
    TheronV1SceneCc88Queue queue;
    TheronV1SceneCcbeEntry entry;
} TheronV1SceneDirectionFlowState;
typedef struct {
    const TheronV1SceneDirectionFlowSource *source;
    TheronV1SceneLiveIrq *irq;
    TheronV1SceneDirectionFlowState *state;
    TheronV1SceneDirectionZeroContinuation zero;
    TheronV1SceneDirectionDisplayContinuation display;
    TheronV1SceneDirectionRefresh refresh;
    TheronV1SceneDirectionSub312Continuation sub312;
    unsigned stage;
    bool binary;
} TheronV1SceneDirectionFlow;
typedef enum {
    THERON_DIRECTION_FLOW_INVALID=-1,
    THERON_DIRECTION_FLOW_DONE,
    THERON_DIRECTION_FLOW_CALL_D4EC,
    THERON_DIRECTION_FLOW_CONTINUE_D353,
    THERON_DIRECTION_FLOW_CONTINUE_D3BC,
    THERON_DIRECTION_FLOW_CONTINUE_CCBE
} TheronV1SceneDirectionFlowRoute;

/* Enter at the live $D26B call. The page and counter represent the current
 * MPR3 mapping after $44E7 and $2923. Keep the token zero-initialized until entry, and
 * retain the same IRQ/state through all continuations. A failure after entry
 * can leave source shadows changed. The caller owns external source work,
 * timing and any unsupported path. */
TheronV1SceneDirectionFlowRoute theron_v1_scene_direction_flow_begin(
    const TheronV1SceneDirectionFlowSource *,TheronV1SceneLiveIrq *,
    TheronV1SceneDirectionFlowState *,TheronV1SceneDirectionFlow *,
    uint8_t base,uint8_t mpr[8],bool decimal,bool binary,
    const uint8_t *page3,size_t page_size,uint8_t *count_2923);
/* After $D4EC, publish its live effects before resuming the direction gate. */
TheronV1SceneDirectionFlowRoute theron_v1_scene_direction_flow_after_d4ec(
    const TheronV1SceneDirectionFlowSource *,TheronV1SceneLiveIrq *,
    TheronV1SceneDirectionFlowState *,TheronV1SceneDirectionFlow *);
/* After the complete $D312 subroutine has returned, including any external
 * $D353/$D3BC work, supply the then-current MPR3 page and $2923. */
TheronV1SceneDirectionFlowRoute theron_v1_scene_direction_flow_after_d312(
    const TheronV1SceneDirectionFlowSource *,TheronV1SceneLiveIrq *,
    TheronV1SceneDirectionFlowState *,TheronV1SceneDirectionFlow *,bool binary,
    const uint8_t *page3,size_t page_size,uint8_t *count_2923);
#endif
