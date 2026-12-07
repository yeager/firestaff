#ifndef FIRESTAFF_DM1_F0213_FUSE_HNM_PC34_COMPAT_H
#define FIRESTAFF_DM1_F0213_FUSE_HNM_PC34_COMPAT_H
#include "memory_tick_orchestrator_pc34_compat.h"
/* PC34 F0225's centered HNM255 creation, using real F0166/F0213/F0064.
 * API0 is malformed/publish/sound-owner error, never trapped.
 * API1 created0 is original valid C15 exhaustion: F0225 continues silently.
 * API1 created1 owns actual C15/C25/runtime publication and source SPELL.
 * No initial HNM burst is fabricated; F0220 owns subsequent HNM damage. */
/* ENDGAME.C F0446 uses the same native F0213 owner for centered
 * Fireball/HNM bursts. Preserve void pool-exhaustion and prelink F0064:
 * Fireball attack>80 requests STRONG, otherwise WEAK; HNM requests SPELL. */
int F0213_ORCH_CreateCenteredFuseBurstWithContext_Compat(
    struct GameWorld_Compat *world,int map,int x,int y,int explosionType,int attack,
    struct TickResult_Compat *result,const DM1RuntimeContext_Compat *context,
    int *outCreated);
int F0213_ORCH_CreateFuseHnmWithContext_Compat(
    struct GameWorld_Compat *world,int map,int x,int y,
    struct TickResult_Compat *result,const DM1RuntimeContext_Compat *context,
    int *outCreated);
#endif
