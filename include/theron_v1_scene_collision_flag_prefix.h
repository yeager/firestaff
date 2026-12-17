#ifndef THERON_V1_SCENE_COLLISION_FLAG_PREFIX_H
#define THERON_V1_SCENE_COLLISION_FLAG_PREFIX_H
#include "theron_v1_scene_ground_chain.h"

typedef struct { uint32_t tag; bool jp; } TheronV1SceneCollisionFlagSource;
/* Live inputs immediately after the $459F/$45A5 trampoline. */
typedef struct {
    uint8_t a,x,y,mode_8a,byte_29,byte_3e,party_40,party_41,zp_c4;
} TheronV1SceneCollisionFlagLive;
typedef enum {
    THERON_COLLISION_FLAG_INVALID=-1,
    THERON_COLLISION_FLAG_RETURN=0,
    THERON_COLLISION_FLAG_CALL_479C,
    THERON_COLLISION_FLAG_CALL_D18B
} TheronV1SceneCollisionFlagRoute;
typedef struct {
    uint8_t a,x,y,zp_8b,zp_8c,zp_8d,zp_c4;
    uint16_t call_address;
} TheronV1SceneCollisionFlagResult;

bool theron_v1_scene_collision_flag_read(const uint8_t *,size_t,const char *,
    TheronV1SceneCollisionFlagSource *);
/* $5D62/$5D64 -> banked $7121/$712F, after the caller-owned $459F/$45A5.
 * normal_alu requires decimal and transfer mode clear. The live $6B view
 * supplies the indexed threshold. CALL_D18B names the regional bank-local
 * $D18B/$D199 subroutine. On RETURN call_address is zero. This projection
 * stops before external work and does not model CPU flags or stack effects.
 * Invalid inputs leave out unchanged. */
TheronV1SceneCollisionFlagRoute theron_v1_scene_collision_flag_prefix(
    const TheronV1SceneCollisionFlagSource *,const TheronV1SceneCollisionFlagLive *,
    bool normal_alu,TheronV1SceneGroundBankView,void *,
    TheronV1SceneCollisionFlagResult *);
#endif
