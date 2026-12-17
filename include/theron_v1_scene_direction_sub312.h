#ifndef THERON_V1_SCENE_DIRECTION_SUB312_H
#define THERON_V1_SCENE_DIRECTION_SUB312_H

#include "theron_v1_scene_live_irq_source.h"
#include "theron_v1_scene_input_action.h"

typedef struct {
    TheronV1SceneInputActionSource action;
    bool ready, jp;
} TheronV1SceneDirectionSub312Source;

/* Authenticate the regional $D312 and $D440 instruction windows. */
bool theron_v1_scene_direction_sub312_read(const uint8_t *,size_t,const char *,
    TheronV1SceneDirectionSub312Source *);

/* Additional caller-owned RAM at $D312. US shifts the $2E and $2DFA
 * fields by one byte. IRQ-owned pad and sprite shadows remain in the IRQ. */
typedef struct {
    uint8_t queue_a_2e02,queue_b_2e04,count_2925,flag_2dfa;
    TheronV1SceneDirectionGate gate;
} TheronV1SceneDirectionSub312State;

typedef enum {
    THERON_SUB312_INVALID=-1,
    THERON_SUB312_RETURN,
    THERON_SUB312_CALL_D4EC,
    THERON_SUB312_CONTINUE_D353,
    THERON_SUB312_CONTINUE_D3BC
} TheronV1SceneDirectionSub312Route;

/* Zero initialize per invocation. Keep the same IRQ and state alive until
 * completion. CALL_D4EC requires the caller to execute the external source
 * routine and publish its effects before resume. The two CONTINUE routes
 * leave further source execution to the caller. Only RETURN permits the
 * suspended $D2F9 refresh to finish immediately. */
typedef struct {
    TheronV1SceneLiveIrq *irq;
    TheronV1SceneDirectionSub312State *state;
    unsigned stage;
} TheronV1SceneDirectionSub312Continuation;

TheronV1SceneDirectionSub312Route theron_v1_scene_direction_sub312_begin(
    const TheronV1SceneDirectionSub312Source *,TheronV1SceneLiveIrq *,
    TheronV1SceneDirectionSub312State *,TheronV1SceneDirectionSub312Continuation *);
TheronV1SceneDirectionSub312Route theron_v1_scene_direction_sub312_resume(
    const TheronV1SceneDirectionSub312Source *,TheronV1SceneLiveIrq *,
    TheronV1SceneDirectionSub312State *,TheronV1SceneDirectionSub312Continuation *);

#endif
