#ifndef THERON_V1_SCENE_DIRECTION_FLOW_H
#define THERON_V1_SCENE_DIRECTION_FLOW_H
#include "theron_v1_scene_direction_display.h"
#include "theron_v1_scene_direction_sub312.h"
#include "theron_v1_scene_direction_bridge.h"

typedef struct {
    TheronV1SceneDirectionQueueSource queue;
    TheronV1SceneDirectionDisplaySource display;
    TheronV1SceneDirectionSub312Source sub312;
    TheronV1SceneDirectionBridgeSource bridge;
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
    /* Set c8/ca/db from live source RAM before an integrated invocation. */
    TheronV1SceneDirectionBridgeRam bridge_ram;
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
    bool binary,bridge_enabled;
    TheronV1SceneDirectionBridge bridge;
    TheronV1SceneDirectionBridgeRoute bridge_pending;
} TheronV1SceneDirectionFlow;
typedef enum {
    THERON_DIRECTION_FLOW_INVALID=-1,
    THERON_DIRECTION_FLOW_DONE,
    THERON_DIRECTION_FLOW_CALL_D4EC,
    THERON_DIRECTION_FLOW_CONTINUE_D353,
    THERON_DIRECTION_FLOW_CONTINUE_D3BC,
    THERON_DIRECTION_FLOW_CONTINUE_CCBE,
    THERON_DIRECTION_FLOW_CALL_D588,
    THERON_DIRECTION_FLOW_CALL_SEARCH,
    THERON_DIRECTION_FLOW_CALL_TAIL_SEARCH,
    THERON_DIRECTION_FLOW_POST_LOOKUP,
    THERON_DIRECTION_FLOW_POST_RECHECK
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
/* Opt in to the source-owned $D312 bridge. The caller initializes
 * state.bridge_ram.c8/ca/db from live RAM. The remaining RAM pointers
 * are bound by begin. Use read_with_bridge to authenticate this path. */
bool theron_v1_scene_direction_flow_read_with_bridge(const uint8_t *,size_t,
    const char *,TheronV1SceneDirectionFlowSource *);
TheronV1SceneDirectionFlowRoute theron_v1_scene_direction_flow_begin_with_bridge(
    const TheronV1SceneDirectionFlowSource *,TheronV1SceneLiveIrq *,
    TheronV1SceneDirectionFlowState *,TheronV1SceneDirectionFlow *,
    uint8_t base,uint8_t mpr[8],bool decimal,bool binary,
    const uint8_t *page3,size_t page_size,uint8_t *count_2923);

/* External calls must publish live source writes to bridge_ram and IRQ
 * before resuming. If an adapter used flow.bridge.live, publish it with
 * direction_bridge_publish first. Supply real CPU flags and the current
 * MPR3 page/count at each boundary. */
TheronV1SceneDirectionFlowRoute theron_v1_scene_direction_flow_after_check(
    const TheronV1SceneDirectionFlowSource *,TheronV1SceneLiveIrq *,
    TheronV1SceneDirectionFlowState *,TheronV1SceneDirectionFlow *,
    uint8_t a,bool n,bool z,const uint8_t *page3,size_t page_size,uint8_t *count_2923);
TheronV1SceneDirectionFlowRoute theron_v1_scene_direction_flow_after_special(
    const TheronV1SceneDirectionFlowSource *,TheronV1SceneLiveIrq *,
    TheronV1SceneDirectionFlowState *,TheronV1SceneDirectionFlow *,
    uint8_t a,const uint8_t *page3,size_t page_size,uint8_t *count_2923);
TheronV1SceneDirectionFlowRoute theron_v1_scene_direction_flow_after_search(
    const TheronV1SceneDirectionFlowSource *,TheronV1SceneLiveIrq *,
    TheronV1SceneDirectionFlowState *,TheronV1SceneDirectionFlow *,
    uint8_t a,bool z,const uint8_t *page3,size_t page_size,uint8_t *count_2923);
/* Complete the post-search work using flow.bridge.live and .post,
 * publishing each adapter's writes. Call this only after $D312 actually
 * returns. The refresh is finished with the then-current MPR3 and count. */
TheronV1SceneDirectionFlowRoute theron_v1_scene_direction_flow_after_post(
    const TheronV1SceneDirectionFlowSource *,TheronV1SceneLiveIrq *,
    TheronV1SceneDirectionFlowState *,TheronV1SceneDirectionFlow *,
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
