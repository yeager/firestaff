#ifndef DM1_V1_MOVEMENT_COMMAND_CORE_PC34_COMPAT_H
#define DM1_V1_MOVEMENT_COMMAND_CORE_PC34_COMPAT_H

#include "dm1_v1_input_command_queue_pc34_compat.h"
#include "dm1_v1_movement_timing_pc34_compat.h"
#include "memory_movement_pc34_compat.h"
#include "memory_sensor_execution_pc34_compat.h"

#ifdef __cplusplus
extern "C" {
#endif

/*
 * DM1 V1 party movement command seam.
 *
 * Source lock (ReDMCSB WIP20210206, Toolchains/Common/Source):
 * - COMMAND.C:2045-2156 F0380_COMMAND_ProcessQueue_CPSC locks the queue,
 *   respects movement cooldown gates, dequeues one command, then dispatches
 *   C001/C002 turns to F0365 and C003..C006 steps to F0366.
 * - CLIKMENU.C:142-179 F0365 removes/re-adds the party on the same square
 *   around F0284_CHAMPION_SetPartyDirection and releases input wait.
 * - CLIKMENU.C:180-347 F0366 decrements living champion stamina for every
 *   dequeued step command before stairs/blocker resolution, resolves relative step destination, takes
 *   stairs immediately on turn/backward/current-square and target-square
 *   stairs consequences, rejects walls/closed doors/closed real
 *   fake-walls/groups, requests the party-adjacent group reaction on
 *   group blocks, calls F0267_MOVE for source/destination/sensor
 *   mutation, applies movement cooldown only after accepted non-stairs party
 *   movement, and releases input wait after accepted command effects.
 * - MOVESENS.C:752-783 timestamps true party square changes; MOVESENS.C:1553-1794
 *   walks party leave/enter sensors; GAMELOOP.C:90 and DRAWVIEW.C:709-724 redraw
 *   and present the viewport from the mutated party state on the next loop.
 */
struct Dm1V1MovementTurnReceiptPc34Compat {
    int applied;
    int command;
    int oldDirection;
    int newDirection;
    int delta;
    int quarterTurnSteps;
    int animationFrames;
    int intermediateFrames;
    int stopWaitingForPlayerInput;
    int redrawOnNextGameLoop;
    int wallBlockCheck;
    int highlightLeft;
    int highlightRight;
};

struct Dm1V1MovementBlockedResolutionPlanPc34Compat {
    int valid;
    int movementBlocked;
    int blockedByGroup;
    int blockedByWallOrDoorDamageRequested;
    int blockedByWallOrDoorDamageAttack;
    int blockedByWallOrDoorDamageAttackTypeSelf;
    unsigned short blockedByWallOrDoorDamageAllowedWounds;
    int blockedByWallOrDoorDamageFirstCell;
    int blockedByWallOrDoorDamageSecondCell;
    int groupReactionPartyAdjacentRequested;
    int inputDiscardRequested;
    int blockedMovementVblankWaitRequested;
};

struct Dm1V1MovementStairsApplyPlanPc34Compat {
    int valid;
    int fromMapIndex;
    int toMapIndex;
    int newMapX;
    int newMapY;
    int newDirection;
    int movementResultCode;
    int stairTransitionApplied;
    int stairDestinationEnterDeferred;
    int stopWaitingForPlayerInput;
    int viewportRedrawRequested;
};

struct Dm1V1MovementSuccessfulStepApplyPlanPc34Compat {
    int valid;
    int newMapIndex;
    int newMapX;
    int newMapY;
    int newDirection;
    int movementResultCode;
    int stepApplied;
    int stopWaitingForPlayerInput;
    int viewportRedrawRequested;
};

struct Dm1V1MovementPreStepStaminaApplyPlanPc34Compat {
    int valid;
    int affectedCount;
    int shouldApply[CHAMPION_MAX_PARTY];
    int staminaCost[CHAMPION_MAX_PARTY];
    int staminaAfter[CHAMPION_MAX_PARTY];
    int healthAfter[CHAMPION_MAX_PARTY];
    int staminaDamage[CHAMPION_MAX_PARTY];
    int staminaDamageFlash[CHAMPION_MAX_PARTY];
    int staminaAppliedAttributeMask[CHAMPION_MAX_PARTY];
};

struct Dm1V1MovementCommandCoreResultPc34Compat {
    struct Dm1V1InputQueueProcessResultPc34Compat queue;
    struct MovementResult_Compat movement;
    struct Dm1V1MovementTimingResultPc34Compat timing;
    struct Dm1V1MovementTurnReceiptPc34Compat turning;
    struct SensorEffectList_Compat leaveEffects;
    struct SensorEffectList_Compat enterEffects;
    int staminaCost[CHAMPION_MAX_PARTY];
    int staminaDamage[CHAMPION_MAX_PARTY];
    int staminaDamageFlash[CHAMPION_MAX_PARTY];
    int staminaAppliedAttributeMask[CHAMPION_MAX_PARTY];
    int staminaAffectedCount;
    int commandHandled;
    int turnApplied;
    int stepApplied;
    int movementBlocked;
    int blockedByGroup;
    int blockedByWallOrDoorDamageRequested;
    int blockedByWallOrDoorDamageAttack;
    int blockedByWallOrDoorDamageAttackTypeSelf;
    unsigned short blockedByWallOrDoorDamageAllowedWounds;
    int blockedByWallOrDoorDamageFirstCell;
    int blockedByWallOrDoorDamageSecondCell;
    int groupReactionPartyAdjacentRequested;
    int inputDiscardRequested;
    int blockedMovementVblankWaitRequested;
    int stopWaitingForPlayerInput;
    int viewportRedrawRequested;
    int sourceMapIndex;
    int sourceMapX;
    int sourceMapY;
    int sourceDirection;
    int stairTransitionApplied;
    int stairSourceLeaveProcessed;
    int stairTargetLeaveProcessed;
    int stairDestinationEnterDeferred;
    int sourceStairsWalkOffSkipped;
};

int DM1_V1_MovementCommandCore_ProcessOnePc34Compat(
    struct Dm1V1InputCommandQueuePc34Compat* queue,
    const struct DungeonDatState_Compat* dungeon,
    const struct DungeonThings_Compat* things,
    struct PartyState_Compat* party,
    int disabledMovementTicks,
    int projectileDisabledMovementTicks,
    int lastProjectileDisabledMovementDirection,
    unsigned long currentGameTick,
    unsigned long previousLastPartyMovementTime,
    const int footwearIcons[CHAMPION_MAX_PARTY],
    struct Dm1V1MovementCommandCoreResultPc34Compat* outResult);

/* MOVESENS.C F0274:1300-1306: G4055 is separate from champion slots. */
int DM1_V1_MovementCommandCore_ProcessOneWithLeaderHandPc34Compat(
    struct Dm1V1InputCommandQueuePc34Compat* queue,
    const struct DungeonDatState_Compat* dungeon,
    const struct DungeonThings_Compat* things,
    struct PartyState_Compat* party,
    unsigned short leaderHandThing,
    int disabledMovementTicks,
    int projectileDisabledMovementTicks,
    int lastProjectileDisabledMovementDirection,
    unsigned long currentGameTick,
    unsigned long previousLastPartyMovementTime,
    const int footwearIcons[CHAMPION_MAX_PARTY],
    struct Dm1V1MovementCommandCoreResultPc34Compat* outResult);

/* Additive synchronous source owner; old entry passes NULL. */
int DM1_V1_MovementCommandCore_ProcessOneWithSourceDiscardPc34Compat(
    struct Dm1V1InputCommandQueuePc34Compat* queue,
    const struct DungeonDatState_Compat* dungeon,
    const struct DungeonThings_Compat* things,
    struct PartyState_Compat* party,
    unsigned short leaderHandThing,
    int disabledMovementTicks,
    int projectileDisabledMovementTicks,
    int lastProjectileDisabledMovementDirection,
    unsigned long currentGameTick,
    unsigned long previousLastPartyMovementTime,
    const int footwearIcons[CHAMPION_MAX_PARTY],
    Dm1V1RawKeyboardDiscardPc34Compat discardRaw, void *rawUser,
    struct Dm1V1MovementCommandCoreResultPc34Compat* outResult);

const char* DM1_V1_MovementCommandCore_SourceEvidencePc34Compat(void);

int DM1_V1_MovementCommandCore_BlockedResolutionPlanPc34Compat(
    const struct PartyState_Compat* party,
    int movementArrowIndex,
    int movementResultCode,
    int blockedByGroup,
    struct Dm1V1MovementBlockedResolutionPlanPc34Compat* outPlan);

int DM1_V1_MovementCommandCore_StairsApplyPlanPc34Compat(
    const struct StairsTransitionResult_Compat* stairs,
    struct Dm1V1MovementStairsApplyPlanPc34Compat* outPlan);

int DM1_V1_MovementCommandCore_SuccessfulStepApplyPlanPc34Compat(
    const struct MovementResult_Compat* movement,
    struct Dm1V1MovementSuccessfulStepApplyPlanPc34Compat* outPlan);

int DM1_V1_MovementCommandCore_PreStepStaminaApplyPlanPc34Compat(
    const struct PartyState_Compat* party,
    struct Dm1V1MovementPreStepStaminaApplyPlanPc34Compat* outPlan);

#ifdef __cplusplus
}
#endif

#endif
