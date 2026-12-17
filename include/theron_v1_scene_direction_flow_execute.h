#ifndef THERON_V1_SCENE_DIRECTION_FLOW_EXECUTE_H
#define THERON_V1_SCENE_DIRECTION_FLOW_EXECUTE_H
#include "theron_v1_scene_direction_flow.h"
#include "theron_v1_scene_direction_default.h"

typedef struct {
    TheronV1SceneDirectionCheckSource check;
    TheronV1SceneDirectionDefaultSource fallback;
    uint8_t special18[26];
    bool ready,jp;
} TheronV1SceneDirectionExecuteSource;
bool theron_v1_scene_direction_execute_read(const uint8_t *,size_t,const char *,
    TheronV1SceneDirectionExecuteSource *);

/* Live mapped inputs for this individual $D4EC call. The caller owns
 * $C6; $C5 is the IRQ pad's zp_c5. Entry Y is needed by $D4FE when
 * $D588 leaves Y unchanged. The table must reflect the current mapping. */
typedef struct {
    const uint8_t *mpr3,*special_table;
    size_t mpr3_size,special_size;
    uint8_t entry_y,visibility;
    uint8_t *zp_c6;
} TheronV1SceneDirectionExecuteInputs;

/* Execute one pending $D4EC/$D4FA and resume the integrated flow.
 * Binary arithmetic only. Unsupported mappings leave source shadows
 * unchanged. The current page/count are used only if $D312 returns. */
TheronV1SceneDirectionFlowRoute theron_v1_scene_direction_execute_check(
    const TheronV1SceneDirectionExecuteSource *,const TheronV1SceneDirectionFlowSource *,
    TheronV1SceneLiveIrq *,TheronV1SceneDirectionFlowState *,TheronV1SceneDirectionFlow *,
    const TheronV1SceneDirectionExecuteInputs *,const uint8_t *page3,size_t page_size,
    uint8_t *count_2923);

/* $D588/$D596 entered with X=$18. The indexed window extends
 * into adjacent source bytes. No visibility read occurs on this path. */
typedef struct { uint8_t a,x; bool n,z,c; } TheronV1SceneSpecial18Result;
bool theron_v1_scene_direction_special18(
    const TheronV1SceneDirectionExecuteSource *,const uint8_t *window,size_t,
    uint8_t sprite_x,TheronV1SceneSpecial18Result *);
TheronV1SceneDirectionFlowRoute theron_v1_scene_direction_execute_special(
    const TheronV1SceneDirectionExecuteSource *,const TheronV1SceneDirectionFlowSource *,
    TheronV1SceneLiveIrq *,TheronV1SceneDirectionFlowState *,TheronV1SceneDirectionFlow *,
    const uint8_t *window,size_t window_size,const uint8_t *page3,size_t page_size,
    uint8_t *count_2923);

/* Search scratch is caller-owned live RAM. Begin once per requested
 * $D479/$D487, then step one $D4EC at a time. A MORE result needs a
 * fresh mapped input view for the next step. YIELD supplies the next
 * flow route. Do not copy an active token. */
typedef struct {
    TheronV1SceneDirectionFlow *flow;
    TheronV1SceneSearchState *search;
} TheronV1SceneDirectionExecuteSearch;
typedef enum {
    THERON_EXECUTE_INVALID=-1,
    THERON_EXECUTE_MORE,
    THERON_EXECUTE_YIELD
} TheronV1SceneDirectionExecuteResult;
bool theron_v1_scene_direction_execute_search_begin(
    const TheronV1SceneDirectionExecuteSource *,const TheronV1SceneDirectionFlowSource *,
    TheronV1SceneLiveIrq *,TheronV1SceneDirectionFlowState *,TheronV1SceneDirectionFlow *,
    TheronV1SceneSearchState *,TheronV1SceneDirectionExecuteSearch *);
TheronV1SceneDirectionExecuteResult theron_v1_scene_direction_execute_search_step(
    const TheronV1SceneDirectionExecuteSource *,const TheronV1SceneDirectionFlowSource *,
    TheronV1SceneLiveIrq *,TheronV1SceneDirectionFlowState *,TheronV1SceneDirectionFlow *,
    TheronV1SceneSearchState *,TheronV1SceneDirectionExecuteSearch *,
    const TheronV1SceneDirectionExecuteInputs *,const uint8_t *page3,size_t page_size,
    uint8_t *count_2923,TheronV1SceneDirectionFlowRoute *out);
#endif
