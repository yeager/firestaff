#ifndef FIRESTAFF_DM1_V1_F0267_GROUP_PHYSICAL_PC34_COMPAT_H
#define FIRESTAFF_DM1_V1_F0267_GROUP_PHYSICAL_PC34_COMPAT_H
#include "memory_tick_orchestrator_pc34_compat.h"
/* Explicit F0267 input, not an invented C37/F0209 direction event.
 * Admission is loaded compact native SFT + authenticated source-party-map
 * ACTIVE/source-slot ownership. Dense legacy worlds are rejected here.
 * Initial destination is on source map; native TP/pit chains can change it.
 * Caller owns edition admission and source F0223 selection (no F0708 policy
 * or generic passability fallback is performed). */
typedef struct {
    unsigned short groupThing;
    int sourceMapIndex,sourceMapX,sourceMapY;
    int destinationMapX,destinationMapY;
} DM1_F0267GroupPhysicalRequestPc34;
/* API result0 means rejected owner/error, never 'Lord Chaos is trapped'.
 * On API result1, outSourceReturnNonzero separates native F0267 zero from
 * a nonzero transport/deferred/death return. It does NOT fabricate the exact
 * native >1 ACTIVE index encoding. F0225 calls F0180 only after native0. */
int F0267_DM1_GROUP_MovePhysicalWithContext_Compat(
    struct GameWorld_Compat *world,const DM1_F0267GroupPhysicalRequestPc34 *request,
    struct TickResult_Compat *result,const DM1RuntimeContext_Compat *context,
    int *outSourceReturnNonzero);
int F0180_DM1_GROUP_StartWanderingOnLoadedChain_Compat(
    struct GameWorld_Compat *world,unsigned short groupThing,
    int mapIndex,int mapX,int mapY);
#endif
