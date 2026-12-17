#ifndef THERON_V1_SCENE_COLLISION_WAIT_H
#define THERON_V1_SCENE_COLLISION_WAIT_H
#include "theron_v1_scene_ground_chain.h"

typedef struct { uint32_t tag; bool jp; } TheronV1SceneCollisionWaitSource;
typedef struct { uint8_t a,x,y; } TheronV1SceneCollisionRegisters;
typedef struct {
    const TheronV1SceneCollisionWaitSource *source;
    uint8_t saved_a;
    unsigned phase;
} TheronV1SceneCollisionWait;
typedef struct {
    TheronV1SceneCollisionRegisters regs;
    uint8_t index,fa,fb,f8,f9,ff,fe;
} TheronV1SceneCollisionWaitResult;
typedef enum {
    THERON_COLLISION_WAIT_INVALID=-1,
    THERON_COLLISION_WAIT_CALL_E042,
    THERON_COLLISION_WAIT_CALL_E045,
    THERON_COLLISION_WAIT_JUMP_E03C
} TheronV1SceneCollisionWaitRoute;

bool theron_v1_scene_collision_wait_read(const uint8_t *,size_t,const char *,
    TheronV1SceneCollisionWaitSource *);
/* Enter bank-local $D18B/$D199 after the flag prefix. The caller owns
 * the actual stack, $E042/$E045 calls and hardware timing. */
TheronV1SceneCollisionWaitRoute theron_v1_scene_collision_wait_begin(
    const TheronV1SceneCollisionWaitSource *,uint16_t pc,
    TheronV1SceneCollisionRegisters,TheronV1SceneCollisionWait *);
/* Supply registers returned by the most recent call. A nonzero $E045
 * result requests another $E045. A zero result requires normal binary
 * ALU mode and a live $6B bank view. Only JUMP_E03C publishes out.
 * Invalid input leaves the continuation and out unchanged. The caller
 * must preserve the saved stack byte across external calls. */
TheronV1SceneCollisionWaitRoute theron_v1_scene_collision_wait_resume(
    const TheronV1SceneCollisionWaitSource *,TheronV1SceneCollisionWait *,
    TheronV1SceneCollisionRegisters,bool normal_alu,TheronV1SceneGroundBankView,
    void *,TheronV1SceneCollisionWaitResult *);
#endif
