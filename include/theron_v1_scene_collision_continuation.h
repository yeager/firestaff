#ifndef THERON_V1_SCENE_COLLISION_CONTINUATION_H
#define THERON_V1_SCENE_COLLISION_CONTINUATION_H
#include "theron_v1_scene_collision_gate.h"
#include "theron_v1_scene_cc88_return.h"

typedef struct { uint32_t tag; bool jp; } TheronV1SceneCollisionContinuationSource;
/* Live source shadows. External calls may modify these fields. */
typedef struct {
    uint8_t b8,b3,b6,dir_3f,ba,b9,x40,y41,da;
    uint8_t zp8a,zp8b,ram27cc;
} TheronV1SceneCollisionLive;
typedef struct {
    const TheronV1SceneCollisionContinuationSource *source;
    TheronV1SceneCollisionLive *live;
    unsigned phase;
} TheronV1SceneCollisionContinuation;
typedef struct {
    /* CPU entry, or inline banked target for $45DD calls. */
    uint16_t address;
    uint8_t a,x,y;
} TheronV1SceneCollisionCall;
typedef enum {
    THERON_COLLISION_CONT_INVALID=-1,
    THERON_COLLISION_CONT_CALL=0,
    THERON_COLLISION_CONT_CEA4=1,
    THERON_COLLISION_CONT_CE9E=2
} TheronV1SceneCollisionContinuationRoute;

bool theron_v1_scene_collision_continuation_read(const uint8_t *,size_t,
    const char *,TheronV1SceneCollisionContinuationSource *);
/* Enter $CE4E after a flagged gate with $DA nonzero. normal_alu means
 * decimal and transfer mode clear. The caller owns each yielded call,
 * its side effects and returned A. Resume with that A and updated live RAM.
 * A completed route names the next unexecuted instruction. */
TheronV1SceneCollisionContinuationRoute theron_v1_scene_collision_continue_begin(
    const TheronV1SceneCollisionContinuationSource *,TheronV1SceneCollisionLive *,
    TheronV1SceneCollisionContinuation *,bool normal_alu,TheronV1SceneCollisionCall *);
/* Separate entry at $CE83 after the initial gate with $DA nonzero and
 * $B6 clear. This path is not reached from $CE72. */
TheronV1SceneCollisionContinuationRoute theron_v1_scene_collision_clear_begin(
    const TheronV1SceneCollisionContinuationSource *,TheronV1SceneCollisionLive *,
    TheronV1SceneCollisionContinuation *,TheronV1SceneCollisionCall *);
TheronV1SceneCollisionContinuationRoute theron_v1_scene_collision_continue_resume(
    const TheronV1SceneCollisionContinuationSource *,TheronV1SceneCollisionLive *,
    TheronV1SceneCollisionContinuation *,uint8_t returned_a,TheronV1SceneCollisionCall *);
/* Execute $CE9E..CEA3, including $CC3A and RMB0 $3D. Caller must have
 * reached $CE9E. Other queue fields remain unchanged. Returned A=1,Y=255. */
bool theron_v1_scene_collision_return(const TheronV1SceneCollisionContinuationSource *,
    uint16_t pc,TheronV1SceneCc88Queue *,uint8_t *zp3d);
#endif
