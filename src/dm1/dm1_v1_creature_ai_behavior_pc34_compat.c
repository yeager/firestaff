/*
 * DM1 V1 Creature AI Behavior System — Implementation
 *
 * Source-locked to ReDMCSB GROUP.C, MOVESENS.C, TIMELINE.C, DEFS.H.
 * See dm1_v1_creature_ai_behavior_pc34_compat.h for full citations.
 *
 * Design: Pure functions, no globals. All randomness via RngState_Compat.
 *
 * Key ReDMCSB source citations per function:
 *   F0810 -> GROUP.C F0209_GROUP_ProcessEvents29to41 (lines 1850-2500)
 *   F0811 -> GROUP.C F0202_GROUP_IsMovementPossible
 *   F0812 -> GROUP.C F0203_GROUP_GetFirstPossibleMovementDirectionOrdinal
 *   F0813 -> GROUP.C F0209 T0209085_SingleSquareMove
 *   F0814 -> GROUP.C F0209 T0209044_SetBehavior6_Attack
 *   F0815 -> GROUP.C F0207_GROUP_IsCreatureAttacking (melee distance)
 *   F0816 -> GROUP.C F0207 (attack range > 1 branch)
 *   F0817 -> GROUP.C F0205_GROUP_SetDirection, F0206_GROUP_SetDirectionGroup
 *   F0818 -> GROUP.C F0200_GROUP_GetDistanceToVisibleParty
 *   F0819 -> GROUP.C F0201_GROUP_GetSmelledPartyPrimaryDirectionOrdinal
 *   F0820 -> GROUP.C F0209 T0209094_FleeFromTarget
 *   F0821 -> GROUP.C F0190 fear test in GetDamageCreatureOutcome
 *   F0822 -> GROUP.C F0193 Giggler steal/flee behavior
 */

#include <string.h>
#include <stdlib.h>
#include "dm1_v1_creature_ai_behavior_pc34_compat.h"
#include "firestaff/dm1/v1/steal_from_slot_indices_pc34_compat.h"
#include "memory_dungeon_dat_pc34_compat.h"

/* Direction deltas — PC DM convention (source: DEFS.H G0233/G0234) */
static const int g_dx[4] = {  0, +1,  0, -1 };
static const int g_dy[4] = { -1,  0, +1,  0 };

/* Normalize direction to 0..3 (source: M021_NORMALIZE) */
static int normalize_dir(int d) { return d & 3; }

/* Opposite direction (source: M018_OPPOSITE) */
static int opposite_dir(int d) { return (d + 2) & 3; }

/* Next direction CW (source: M017_NEXT) */
static int next_dir(int d) { return (d + 1) & 3; }

/* Manhattan distance (source: M038_DISTANCE macro in DEFS.H) */
static int manhattan(int x1, int y1, int x2, int y2) {
    int dx = x1 - x2; if (dx < 0) dx = -dx;
    int dy = y1 - y2; if (dy < 0) dy = -dy;
    return dx + dy;
}

/* Max helper */
static int max_val(int a, int b) { return (a > b) ? a : b; }

static int bounded_val(int min, int value, int max) {
    if (value < min) return min;
    if (value > max) return max;
    return value;
}

static int dm1_group_double_movement_observer(
    const struct DM1GroupBehaviorContext_Compat*,int,int,
    const struct DM1GroupMovementFacts_Compat*,int*,int*,int*,int*,
    const DM1GroupMovementObserver_Compat*);

static void apply_archenemy_double_move_f0204(
    const struct DM1GroupBehaviorContext_Compat* ctx,
    struct DM1BehaviorResult_Compat* result,
    const DM1GroupMovementObserver_Compat* movementObserver)
{
    int direction;
    int blockedByWall;
    int blockedByDoor;
    int blockedByParty;
    int blockedByGroup;

    if (!ctx || !result || !ctx->isArchenemy ||
        result->actionKind != DM1_ACTION_MOVE) {
        return;
    }

    direction = result->moveDirection & 3;
    if (!dm1_group_double_movement_observer(
            ctx, direction, ctx->groupMovementFacts[direction].hasFluxcage,
            &ctx->archenemySecondStepMovementFacts[direction],
            &blockedByWall, &blockedByDoor, &blockedByParty,
            &blockedByGroup, movementObserver)) {
        return;
    }
    result->archenemyDoubleMove = 1;
    result->moveDestMapX += g_dx[direction];
    result->moveDestMapY += g_dy[direction];
}

int F0208_DM1_GROUP_BuildAddEventPlan_Compat(
    int eventType,
    uint32_t eventMapTime,
    uint32_t requestedTime,
    struct DM1GroupAddEventPlan_Compat* out)
{
    if (!out) return 0;
    memset(out, 0, sizeof(*out));

    /* GROUP.C F0208:
     * if (requestedTime < EVENT.Map_Time) {
     *     EVENT.Type -= 5;
     *     EVENT.C.Ticks = EVENT.Map_Time - requestedTime;
     *     EVENT.Map_Time = requestedTime;
     * } else EVENT.C.Ticks = requestedTime - EVENT.Map_Time;
     * F0238 inserts that exact event. */
    out->valid = 1;
    out->eventType = eventType;
    out->mapTime = eventMapTime;
    if (requestedTime < eventMapTime) {
        out->eventType = eventType - 5;
        out->ticks = eventMapTime - requestedTime;
        out->mapTime = requestedTime;
        out->promotedAspectEvent = 1;
    } else {
        out->ticks = requestedTime - eventMapTime;
    }
    return 1;
}

int F0226_DM1_GROUP_GetDistanceBetweenSquares_Compat(
    int sourceMapX,
    int sourceMapY,
    int destinationMapX,
    int destinationMapY)
{
    int distanceX = sourceMapX - destinationMapX;
    int distanceY = sourceMapY - destinationMapY;

    /* GROUP.C F0226 is exactly abs(sourceX - destinationX) plus
     * abs(sourceY - destinationY). */
    if (distanceX < 0) distanceX = -distanceX;
    if (distanceY < 0) distanceY = -distanceY;
    return distanceX + distanceY;
}

int F0227_DM1_GROUP_IsDestinationVisibleFromSource_Compat(
    int direction,
    int sourceMapX,
    int sourceMapY,
    int destinationMapX,
    int destinationMapY)
{
    int temporary;

    /* GROUP.C F0227 rotates every cardinal cone into its west-facing
     * comparison before testing forward distance and lateral spread. */
    switch (direction & 3) {
    case 2:
        temporary = sourceMapX;
        sourceMapX = destinationMapY;
        destinationMapY = temporary;
        temporary = destinationMapX;
        destinationMapX = sourceMapY;
        sourceMapY = temporary;
        break;
    case 1:
        temporary = sourceMapX;
        sourceMapX = destinationMapX;
        destinationMapX = temporary;
        temporary = destinationMapY;
        destinationMapY = sourceMapY;
        sourceMapY = temporary;
        break;
    case 0:
        temporary = sourceMapX;
        sourceMapX = sourceMapY;
        sourceMapY = temporary;
        temporary = destinationMapX;
        destinationMapX = destinationMapY;
        destinationMapY = temporary;
        break;
    default:
        break;
    }
    sourceMapX -= destinationMapX - 1;
    if (sourceMapX <= 0) return 0;
    temporary = sourceMapY - destinationMapY;
    if (temporary < 0) temporary = -temporary;
    return temporary <= sourceMapX;
}

static int get_directions_to_destination(
    int sourceMapX,
    int sourceMapY,
    int destinationMapX,
    int destinationMapY,
    struct RngState_Compat* rng,
    int* outPrimaryDirection,
    int* outSecondaryDirection,
    int theronRules)
{
    int direction;
    int secondary;

    if (!rng || !outPrimaryDirection || !outSecondaryDirection) return 0;
    if (sourceMapX == destinationMapX) {
        *outSecondaryDirection =
            (F0732_COMBAT_RngRandom_Compat(rng, 65536) & 0x02) + 1;
        *outPrimaryDirection = sourceMapY > destinationMapY ? 0 : 2;
        return 1;
    }
    if (sourceMapY == destinationMapY) {
        *outSecondaryDirection =
            F0732_COMBAT_RngRandom_Compat(rng, 65536) & 0x02;
        *outPrimaryDirection = sourceMapX > destinationMapX ? 3 : 1;
        return 1;
    }

    for (direction = 0; direction < 4; ++direction) {
        if (!F0227_DM1_GROUP_IsDestinationVisibleFromSource_Compat(
                direction, sourceMapX, sourceMapY,
                destinationMapX, destinationMapY)) {
            continue;
        }
        secondary = (direction + 1) & 3;
        if (!F0227_DM1_GROUP_IsDestinationVisibleFromSource_Compat(
                secondary, sourceMapX, sourceMapY,
                destinationMapX, destinationMapY)) {
            if (direction != 0 ||
                !F0227_DM1_GROUP_IsDestinationVisibleFromSource_Compat(
                    (direction + 3) & 3,
                    theronRules ? sourceMapY : sourceMapX,
                    theronRules ? sourceMapX : sourceMapY,
                    destinationMapX, destinationMapY)) {
                *outSecondaryDirection =
                    ((F0732_COMBAT_RngRandom_Compat(rng, 65536) & 0x02) +
                     direction + 1) & 3;
                *outPrimaryDirection = direction;
                return 1;
            }
            /* PROJEXPL.C F0228: north paired with west. Without this a
             * target to the north-west was answered with north or east. */
            secondary = (direction + 3) & 3;
        }
        if (F0732_COMBAT_RngRandom_Compat(rng, 2)) {
            *outPrimaryDirection = secondary;
            *outSecondaryDirection = direction;
        } else {
            *outPrimaryDirection = direction;
            *outSecondaryDirection = secondary;
        }
        return 1;
    }
    return 0;
}

int F0228_DM1_GROUP_GetDirectionsWhereDestinationIsVisibleFromSource_Compat(
    int sourceMapX,
    int sourceMapY,
    int destinationMapX,
    int destinationMapY,
    struct RngState_Compat* rng,
    int* outPrimaryDirection,
    int* outSecondaryDirection)
{
    return get_directions_to_destination(sourceMapX, sourceMapY,
        destinationMapX, destinationMapY, rng, outPrimaryDirection,
        outSecondaryDirection, 0);
}

/* F0228 in Theron's Quest (0x8C6F-0x8CCD) takes the column and the row back from
 * the stack in the wrong order (0x8C8B) before it asks whether a target that is
 * to the north also lies to the west, so it asks from another square. A target
 * to the north-west is then mostly answered with north alone. */
int DM1_TheronGroupGetDirections_Compat(
    int sourceMapX,
    int sourceMapY,
    int destinationMapX,
    int destinationMapY,
    struct RngState_Compat* rng,
    int* outPrimaryDirection,
    int* outSecondaryDirection)
{
    return get_directions_to_destination(sourceMapX, sourceMapY,
        destinationMapX, destinationMapY, rng, outPrimaryDirection,
        outSecondaryDirection, 1);
}

int F0229_DM1_GROUP_SetOrderedCellsToAttack_Compat(
    int outOrderedCells[4],
    int targetMapX,
    int targetMapY,
    int attackerMapX,
    int attackerMapY,
    unsigned int cellSource,
    struct RngState_Compat* rng)
{
    static const unsigned char orderedCellsToAttack[8][4] = {
        { 0, 1, 3, 2 }, { 1, 0, 2, 3 },
        { 1, 2, 0, 3 }, { 2, 1, 3, 0 },
        { 3, 2, 0, 1 }, { 2, 3, 1, 0 },
        { 0, 3, 1, 2 }, { 3, 0, 2, 1 }
    };
    int primaryDirection;
    int secondaryDirection;
    int index;
    int i;

    if (!outOrderedCells ||
        !F0228_DM1_GROUP_GetDirectionsWhereDestinationIsVisibleFromSource_Compat(
            targetMapX, targetMapY, attackerMapX, attackerMapY, rng,
            &primaryDirection, &secondaryDirection)) {
        return 0;
    }
    (void)secondaryDirection;
    index = primaryDirection << 1;
    if (!(index & 0x0002)) cellSource++;
    index += (int)((cellSource >> 1) & 0x0001);
    for (i = 0; i < 4; ++i) {
        outOrderedCells[i] = orderedCellsToAttack[index][i];
    }
    return 1;
}

int F0264_DM1_MOVE_IsLevitating_Compat(
    int thingType,
    int creatureAttributes)
{
    /* MOVESENS.C F0264: only C04 reads G0243 Attributes. C14/C15 are the
     * unconditional non-group cases; no decoded-object substitute exists. */
    if (thingType == THING_TYPE_GROUP) {
        return (creatureAttributes & DM1_ATTR_LEVITATION) != 0;
    }
    return thingType == THING_TYPE_PROJECTILE ||
           thingType == THING_TYPE_EXPLOSION;
}

static int packed_group_cell(int cells, int creatureIndex) {
    return (cells >> (creatureIndex * 2)) & 0x03;
}

static int packed_group_cell_is_occupied(int cells, int creatureCount,
                                         int skipCreatureIndex, int cell)
{
    int i;

    for (i = creatureCount; i >= 0; --i) {
        if (i == skipCreatureIndex) continue;
        if (packed_group_cell(cells, i) == (cell & 3)) return 1;
    }
    return 0;
}

static int packed_group_cell_update(int cells, int creatureIndex, int cell)
{
    int shift = creatureIndex * 2;

    return (cells & ~(3 << shift)) | ((cell & 3) << shift);
}

static int resolve_quarter_square_melee_cell_adjustment(
    const struct DM1GroupBehaviorContext_Compat* ctx,
    struct DM1ActiveGroup_Compat* activeGroup,
    int creatureIndex,
    struct RngState_Compat* rng,
    struct DM1BehaviorResult_Compat* result)
{
    int attrs;
    int primaryDir;
    int currentCell;
    int candidateCell;
    int cellFree = 0;
    int centered;

    if (!ctx || !activeGroup || !rng || !result) return 0;
    if (DM1_ATTACK_RANGE(ctx->creatureInfo.ranges) != 1) return 0;

    attrs = ctx->creatureInfo.attributes;
    /* GROUP.C:2388-2393: attack-any back-row creatures get a 3/4 chance
     * to keep attacking from the back row instead of shifting cells. The
     * number is drawn before the size and cell tests. */
    if ((attrs & DM1_ATTR_PREFER_BACK_ROW) != 0) {
        if (F0732_COMBAT_RngRandom_Compat(rng, 4) != 0 &&
            (attrs & DM1_ATTR_ATTACK_ANY_CHAMPION) != 0) {
            return 0;
        }
    }

    if (ctx->creatureSize != DM1_SIZE_QUARTER_SQUARE) return 0;
    if (activeGroup->cells == 0xFF) return 0;

    primaryDir = ctx->currentGroupPrimaryDirToParty & 3;
    currentCell = packed_group_cell(activeGroup->cells, creatureIndex);
    if (currentCell == primaryDir || currentCell == ((primaryDir + 1) & 3)) {
        return 0;
    }

    centered = 0;
    if (ctx->creatureCount == 0 &&
        F0732_COMBAT_RngRandom_Compat(rng, 2) != 0) {
        activeGroup->cells = 0xFF;
        centered = 1;
    } else {
        if ((primaryDir & 1) == (currentCell & 1)) {
            candidateCell = (currentCell - 1) & 3;
        } else {
            candidateCell = (currentCell + 1) & 3;
        }
        /* GROUP.C:2402-2407: the opposite cell replaces an occupied first
         * choice half of the time, and only a free cell is written. */
        cellFree = !packed_group_cell_is_occupied(
            activeGroup->cells, ctx->creatureCount, creatureIndex,
            candidateCell);
        if (!cellFree && F0732_COMBAT_RngRandom_Compat(rng, 2) != 0) {
            candidateCell = (candidateCell + 2) & 3;
            cellFree = !packed_group_cell_is_occupied(
                activeGroup->cells, ctx->creatureCount, creatureIndex,
                candidateCell);
        }
        if (cellFree) {
            activeGroup->cells = packed_group_cell_update(
                activeGroup->cells, creatureIndex, candidateCell);
        }
    }

    result->actionKind = DM1_ACTION_ADJUST_CELL;
    result->newBehavior = DM1_BEHAVIOR_ATTACK;
    result->meleeCellAdjustment = 1;
    result->updatedGroupCells = activeGroup->cells;
    result->adjustedCreatureCell = centered || !cellFree ? -1 :
        packed_group_cell(activeGroup->cells, creatureIndex);
    result->nextEventType = DM1_EVENT_UPDATE_BEHAVIOR_CREATURE_0 + creatureIndex;
    result->nextEventDelayTicks = max_val(1, (ctx->creatureInfo.movementTicks >> 1) +
                                          F0732_COMBAT_RngRandom_Compat(rng, 2));
    return 1;
}

/* =========================================================================
 *  F0822: Giggler steal/flee attack resolution
 *
 *  Source: GROUP.C F0193_GROUP_StealFromChampion lines 1013-1080.
 *  PC/I34 slot order: DATA.C G0025, consumed via the source-locked
 *  dm1_v1_steal_from_slot_indices_pc34 helper.
 * ========================================================================= */

int F0822_DM1_GIGGLER_ResolveStealAttempt_Compat(
    int championDexterity,
    uint32_t occupiedSlotMask,
    int luckyAttemptMask,
    struct RngState_Compat* rng,
    struct DM1GigglerStealResult_Compat* out)
{
    int percentage;
    int counter;
    int attempt = 0;

    if (!rng || !out) return 0;
    memset(out, 0, sizeof(*out));
    out->stealSlotIndex = -1;
    out->newBehavior = DM1_BEHAVIOR_ATTACK;

    if (championDexterity < 0) championDexterity = 0;
    if (championDexterity > 100) championDexterity = 100;

    percentage = 100 - championDexterity;
    counter = F0732_COMBAT_RngRandom_Compat(rng, 8);
    out->initialCounter = counter;

    while (percentage > 0) {
        int slot;
        if (luckyAttemptMask & (1 << attempt)) break;
        slot = (int)dm1_v1_steal_from_slot_indices_pc34(counter & 7);
        if (dm1_v1_steal_from_slot_indices_is_backpack_pc34(
                (unsigned int)slot)) {
            slot += F0732_COMBAT_RngRandom_Compat(
                rng,
                (int)dm1_v1_steal_from_slot_indices_backpack_random_range_pc34());
        }
        out->attemptedSlotCount++;
        if (slot >= 0 && slot < 32 &&
            (occupiedSlotMask & (1u << slot)) != 0u) {
            occupiedSlotMask &= ~(1u << slot);
            out->objectStolen = 1;
            out->stolenSlotMask |= (1u << slot);
            out->stolenCount++;
            if (out->stealSlotIndex < 0) out->stealSlotIndex = slot;
        }
        counter = (counter + 1) & 7;
        percentage -= 20;
        attempt++;
    }

    if (F0732_COMBAT_RngRandom_Compat(rng, 8) == 0 ||
        (out->objectStolen && F0732_COMBAT_RngRandom_Compat(rng, 2) != 0)) {
        out->shouldFlee = 1;
        out->fleeDelayTicks = F0732_COMBAT_RngRandom_Compat(rng, 64) + 20;
        out->newBehavior = DM1_BEHAVIOR_FLEE;
    }

    return 1;
}


/* =========================================================================
 *  F0823: Creature projectile attack launch parameters
 *
 *  Source: GROUP.C F0207_GROUP_IsCreatureAttacking lines 1695-1770.
 *  Source: PROJEXPL.C F0212_PROJECTILE_Create lines 43-92.
 * ========================================================================= */

static int resolve_projectile_attack_pc34(
    const struct DM1GroupBehaviorContext_Compat* ctx,
    const struct DM1ActiveGroup_Compat* activeGroup,
    int creatureIndex,
    struct RngState_Compat* rng,
    struct DM1CreatureProjectileAttack_Compat* out,
    int sourceOrdered, int selectedTargetCell)
{
    uint32_t rngBefore;
    int attackRange;
    int targetCell;
    int energy;

    if (!ctx || !activeGroup || !rng || !out ||
        (sourceOrdered && (selectedTargetCell < 0 || selectedTargetCell > 3))) return 0;
    if (creatureIndex < 0 || creatureIndex > ctx->creatureCount) return 0;
    memset(out, 0, sizeof(*out));
    out->projectileThing = -1;
    out->targetCell = -1;
    out->direction = ctx->currentGroupPrimaryDirToParty & 3;
    out->stepEnergy = 8;
    rngBefore = rng->seed;

    attackRange = DM1_ATTACK_RANGE(ctx->creatureInfo.ranges);
    if (attackRange <= 1) {
        out->rngCallCount = 0;
        return 1;
    }
    /* Preserve legacy policy. MEDIA529 explicitly includes I34E/I34M:
     * its F0207 default initializes FIREBALL even for Order/Grey Lord. */
    if (!sourceOrdered && (ctx->creatureType == DM1_CREATURE_TYPE_LORD_ORDER ||
        ctx->creatureType == DM1_CREATURE_TYPE_GREY_LORD)) {
        out->rngCallCount = 0;
        return 1;
    }
    if (ctx->currentGroupDistanceToParty <= 1 &&
        F0732_COMBAT_RngRandom_Compat(rng, 2) == 0) {
        out->rngCallCount = (int)(rng->seed - rngBefore);
        return 1;
    }

    if (sourceOrdered) {
        targetCell = selectedTargetCell;
    } else if (activeGroup->cells == 0xFF) {
        targetCell = F0732_COMBAT_RngRandom_Compat(rng, 2);
    } else {
        targetCell = ((packed_group_cell(activeGroup->cells, creatureIndex) +
                       5 - out->direction) & 0x0002) >> 1;
    }
    if (!sourceOrdered) targetCell = (targetCell + out->direction) & 0x0003;

    out->shouldLaunch = 1;
    out->targetCell = targetCell;
    out->useSpellSoundFallback = 1;

    switch (ctx->creatureType) {
    case DM1_CREATURE_TYPE_VEXIRK:
    case DM1_CREATURE_TYPE_LORD_CHAOS:
        if (F0732_COMBAT_RngRandom_Compat(rng, 2) != 0) {
            out->projectileThing = DM1_PROJECTILE_THING_FIREBALL;
        } else {
            switch (F0732_COMBAT_RngRandom_Compat(rng, 4)) {
            case 0:
                out->projectileThing = DM1_PROJECTILE_THING_HARM_NON_MATERIAL;
                break;
            case 1:
                out->projectileThing = DM1_PROJECTILE_THING_LIGHTNING_BOLT;
                break;
            case 2:
                out->projectileThing = DM1_PROJECTILE_THING_POISON_CLOUD;
                break;
            default:
                out->projectileThing = DM1_PROJECTILE_THING_OPEN_DOOR;
                break;
            }
        }
        break;
    case DM1_CREATURE_TYPE_SWAMP_SLIME:
        out->projectileThing = DM1_PROJECTILE_THING_SLIME;
        out->useSpellSoundFallback = 0;
        break;
    case DM1_CREATURE_TYPE_WIZARD_EYE:
        out->projectileThing = (F0732_COMBAT_RngRandom_Compat(rng, 8) != 0)
            ? DM1_PROJECTILE_THING_LIGHTNING_BOLT
            : DM1_PROJECTILE_THING_OPEN_DOOR;
        break;
    case DM1_CREATURE_TYPE_MATERIALIZER:
        if (F0732_COMBAT_RngRandom_Compat(rng, 2) != 0) {
            out->projectileThing = DM1_PROJECTILE_THING_POISON_CLOUD;
            break;
        }
        /* FALLTHROUGH */
    case DM1_CREATURE_TYPE_DEMON:
    case DM1_CREATURE_TYPE_RED_DRAGON:
    default:
        out->projectileThing = DM1_PROJECTILE_THING_FIREBALL;
        break;
    }

    energy = (ctx->creatureInfo.attack >> 2) + 1;
    energy += F0732_COMBAT_RngRandom_Compat(rng, energy);
    energy += F0732_COMBAT_RngRandom_Compat(rng, energy);
    out->kineticEnergy = bounded_val(20, energy, 255);
    out->attack = ctx->creatureInfo.dexterity;
    out->rngCallCount = (int)(rng->seed - rngBefore);
    return 1;
}


int F0823_DM1_GROUP_ResolveProjectileAttack_Compat(
    const struct DM1GroupBehaviorContext_Compat* ctx,
    const struct DM1ActiveGroup_Compat* activeGroup, int creatureIndex,
    struct RngState_Compat* rng, struct DM1CreatureProjectileAttack_Compat* out)
{
    return resolve_projectile_attack_pc34(ctx, activeGroup, creatureIndex,
                                         rng, out, 0, -1);
}

int F0823_DM1_GROUP_ResolveProjectileAttackForSelectedCell_Compat(
    const struct DM1GroupBehaviorContext_Compat* ctx,
    const struct DM1ActiveGroup_Compat* activeGroup, int creatureIndex,
    int targetCell, struct RngState_Compat* rng,
    struct DM1CreatureProjectileAttack_Compat* out)
{
    /* GROUP.C F0207:1698-1710: caller already derived this cell before
     * the close-range projectile coin. Never select it a second time. */
    return resolve_projectile_attack_pc34(ctx, activeGroup, creatureIndex,
                                         rng, out, 1, targetCell);
}


static const uint16_t g_fixedPossessionsSkeleton[] = {
    DM1_DROP_OBJECT_FIRST_WEAPON + 9,
    DM1_DROP_OBJECT_FIRST_ARMOUR + 30,
    0
};

static const uint16_t g_fixedPossessionsStoneGolem[] = {
    DM1_DROP_OBJECT_FIRST_WEAPON + 24,
    0
};

static const uint16_t g_fixedPossessionsTrolin[] = {
    DM1_DROP_OBJECT_FIRST_WEAPON + 23,
    0
};

static const uint16_t g_fixedPossessionsAnimatedArmour[] = {
    DM1_DROP_OBJECT_FIRST_ARMOUR + 41,
    DM1_DROP_OBJECT_FIRST_ARMOUR + 40,
    DM1_DROP_OBJECT_FIRST_ARMOUR + 39,
    DM1_DROP_OBJECT_FIRST_WEAPON + 10,
    DM1_DROP_OBJECT_FIRST_ARMOUR + 38,
    DM1_DROP_OBJECT_FIRST_WEAPON + 10,
    0
};

static const uint16_t g_fixedPossessionsRockpile[] = {
    DM1_DROP_OBJECT_FIRST_JUNK + 25,
    (uint16_t)(DM1_DROP_OBJECT_FIRST_JUNK + 25 + DM1_DROP_RANDOM_FLAG),
    (uint16_t)(DM1_DROP_OBJECT_FIRST_WEAPON + 30 + DM1_DROP_RANDOM_FLAG),
    (uint16_t)(DM1_DROP_OBJECT_FIRST_WEAPON + 30 + DM1_DROP_RANDOM_FLAG),
    0
};

static const uint16_t g_fixedPossessionsPainRat[] = {
    DM1_DROP_OBJECT_FIRST_JUNK + 35,
    (uint16_t)(DM1_DROP_OBJECT_FIRST_JUNK + 35 + DM1_DROP_RANDOM_FLAG),
    0
};

static const uint16_t g_fixedPossessionsScreamer[] = {
    DM1_DROP_OBJECT_FIRST_JUNK + 33,
    (uint16_t)(DM1_DROP_OBJECT_FIRST_JUNK + 33 + DM1_DROP_RANDOM_FLAG),
    0
};

static const uint16_t g_fixedPossessionsWorm[] = {
    DM1_DROP_OBJECT_FIRST_JUNK + 34,
    (uint16_t)(DM1_DROP_OBJECT_FIRST_JUNK + 34 + DM1_DROP_RANDOM_FLAG),
    (uint16_t)(DM1_DROP_OBJECT_FIRST_JUNK + 34 + DM1_DROP_RANDOM_FLAG),
    0
};

static const uint16_t g_fixedPossessionsDragon[] = {
    DM1_DROP_OBJECT_FIRST_JUNK + 36,
    DM1_DROP_OBJECT_FIRST_JUNK + 36,
    DM1_DROP_OBJECT_FIRST_JUNK + 36,
    DM1_DROP_OBJECT_FIRST_JUNK + 36,
    DM1_DROP_OBJECT_FIRST_JUNK + 36,
    DM1_DROP_OBJECT_FIRST_JUNK + 36,
    DM1_DROP_OBJECT_FIRST_JUNK + 36,
    DM1_DROP_OBJECT_FIRST_JUNK + 36,
    (uint16_t)(DM1_DROP_OBJECT_FIRST_JUNK + 36 + DM1_DROP_RANDOM_FLAG),
    (uint16_t)(DM1_DROP_OBJECT_FIRST_JUNK + 36 + DM1_DROP_RANDOM_FLAG),
    0
};

static const uint16_t* fixed_possession_table_for_creature(int creatureType,
                                                           int* outCursed)
{
    if (outCursed) *outCursed = 0;
    switch (creatureType) {
    case DM1_CREATURE_TYPE_SKELETON:
        return g_fixedPossessionsSkeleton;
    case DM1_CREATURE_TYPE_STONE_GOLEM:
        return g_fixedPossessionsStoneGolem;
    case DM1_CREATURE_TYPE_TROLIN:
        return g_fixedPossessionsTrolin;
    case DM1_CREATURE_TYPE_ANIMATED_ARMOUR:
        if (outCursed) *outCursed = 1;
        return g_fixedPossessionsAnimatedArmour;
    case DM1_CREATURE_TYPE_ROCKPILE:
        return g_fixedPossessionsRockpile;
    case DM1_CREATURE_TYPE_PAIN_RAT:
        return g_fixedPossessionsPainRat;
    case DM1_CREATURE_TYPE_SCREAMER:
        return g_fixedPossessionsScreamer;
    case DM1_CREATURE_TYPE_MAGENTA_WORM:
        return g_fixedPossessionsWorm;
    case DM1_CREATURE_TYPE_RED_DRAGON:
        return g_fixedPossessionsDragon;
    default:
        return 0;
    }
}

static int fixed_possession_cell(int sourceCell, struct RngState_Compat* rng)
{
    if (sourceCell == DM1_SINGLE_CENTERED_CREATURE_CELL ||
        F0732_COMBAT_RngRandom_Compat(rng, 4) == 0) {
        return F0732_COMBAT_RngRandom_Compat(rng, 4);
    }
    return sourceCell & 3;
}

static int resolve_fixed_possessions(
    int creatureType,
    int sourceCell,
    struct RngState_Compat* rng,
    struct DM1FixedPossessionDrop_Compat* outDrops,
    int maxDrops,
    int* outDropCount,
    int* outWeaponDropped,
    int (*reserve)(void*, const struct DM1FixedPossessionDrop_Compat*),
    void (*publish)(void*, const struct DM1FixedPossessionDrop_Compat*),
    void* context)
{
    const uint16_t* table;
    int cursed;
    int count = 0;
    int ordinal = 0;

    if (!rng || !outDropCount || !outWeaponDropped) return 0;
    if (maxDrops < 0) return 0;
    if (maxDrops > 0 && !outDrops) return 0;
    *outDropCount = 0;
    *outWeaponDropped = 0;

    table = fixed_possession_table_for_creature(creatureType, &cursed);
    if (!table) return 1;

    while (*table) {
        uint16_t raw = *table++;
        int randomFlag = (raw & DM1_DROP_RANDOM_FLAG) != 0;
        int objectIndex = raw & ~DM1_DROP_RANDOM_FLAG;
        struct DM1FixedPossessionDrop_Compat drop;

        ordinal++;
        if (randomFlag && F0732_COMBAT_RngRandom_Compat(rng, 2) != 0) {
            continue;
        }
        if (count >= maxDrops) return 0;

        memset(&drop, 0, sizeof(drop));
        drop.cursed = cursed;
        drop.sourceOrdinal = ordinal;
        drop.sourceHadRandomFlag = randomFlag;

        if (objectIndex >= DM1_DROP_OBJECT_FIRST_JUNK) {
            drop.thingType = DM1_DROP_THING_TYPE_JUNK;
            drop.itemType = objectIndex - DM1_DROP_OBJECT_FIRST_JUNK;
        } else if (objectIndex >= DM1_DROP_OBJECT_FIRST_ARMOUR) {
            drop.thingType = DM1_DROP_THING_TYPE_ARMOUR;
            drop.itemType = objectIndex - DM1_DROP_OBJECT_FIRST_ARMOUR;
        } else {
            drop.thingType = DM1_DROP_THING_TYPE_WEAPON;
            drop.itemType = objectIndex - DM1_DROP_OBJECT_FIRST_WEAPON;
            *outWeaponDropped = 1;
        }
        /* GROUP.C F0186:625-643: failed F0166 allocation skips cell RNG;
         * successful F0267 publication precedes the next optional decision. */
        if (reserve && !reserve(context, &drop)) continue;
        drop.cell = fixed_possession_cell(sourceCell, rng);
        if (publish) publish(context, &drop);
        outDrops[count++] = drop;
    }

    *outDropCount = count;
    return 1;
}

int F0824_DM1_GROUP_ResolveFixedPossessionDrops_Compat(
    int creatureType, int sourceCell, struct RngState_Compat* rng,
    struct DM1FixedPossessionDrop_Compat* outDrops, int maxDrops,
    int* outDropCount, int* outWeaponDropped)
{
    return resolve_fixed_possessions(creatureType, sourceCell, rng, outDrops,
        maxDrops, outDropCount, outWeaponDropped, NULL, NULL, NULL);
}

int F0824_DM1_GROUP_MaterializeFixedPossessionDrops_Compat(
    int creatureType, int sourceCell, struct RngState_Compat* rng,
    int (*reserve)(void*, const struct DM1FixedPossessionDrop_Compat*),
    void (*publish)(void*, const struct DM1FixedPossessionDrop_Compat*),
    void* context, int* outWeaponDropped)
{
    struct DM1FixedPossessionDrop_Compat drops[DM1_MAX_FIXED_POSSESSION_DROPS];
    int count;
    if (!reserve || !publish) return 0;
    return resolve_fixed_possessions(creatureType, sourceCell, rng, drops,
        DM1_MAX_FIXED_POSSESSION_DROPS, &count, outWeaponDropped,
        reserve, publish, context);
}


/* =========================================================================
 *  F0811: Movement possibility check
 *
 *  Source: GROUP.C F0202_GROUP_IsMovementPossible
 *  Checks: wall, stairs, pit, fakewall, door, party, other group
 *
 *  We use the pre-computed adjacency masks from the context since the
 *  actual map tile data isn't accessible in this pure-function layer.
 * ========================================================================= */

static int dm1_group_movement_possible_observer(
    const struct DM1GroupBehaviorContext_Compat* ctx,
    int direction,
    int allowImaginaryPitsAndFakeWalls,
    int* outBlockedByWall,
    int* outBlockedByDoor,
    int* outBlockedByParty,
    int* outBlockedByGroup,
    const DM1GroupMovementObserver_Compat* movementObserver)
{
    const struct DM1GroupMovementFacts_Compat* facts;

    if (!ctx || direction < 0 || direction > 3) return 0;
    if (outBlockedByWall)  *outBlockedByWall  = 0;
    if (outBlockedByDoor)  *outBlockedByDoor  = 0;
    if (outBlockedByParty) *outBlockedByParty = 0;
    if (outBlockedByGroup) *outBlockedByGroup = 0;

    /* Source: F0202 checks immobility first */
    if (ctx->creatureInfo.movementTicks == DM1_IMMOBILE) return 0;

    facts = &ctx->groupMovementFacts[direction];
    if (!facts->available) {
        /* F0202 reads the destination square, door, and Thing chain before
         * returning movement. Without that loaded-map snapshot there is no
         * source basis for treating the square as clear. */
        return 0;
    }

    /* GROUP.C F0202 first rejects the source square's terrain.  The live
     * owner supplies the decoded raw DUNGEON bits; this pure layer never
     * promotes an absent or unsupported square into a clear one. */
    if (!facts->inBounds || facts->isWall || facts->isStairs ||
        (facts->isOpenPit &&
         !(ctx->creatureInfo.attributes & DM1_ATTR_LEVITATION) &&
         !(allowImaginaryPitsAndFakeWalls && facts->isImaginaryPit)) ||
        (facts->isFakeWall && !facts->isOpenFakeWall &&
         !(allowImaginaryPitsAndFakeWalls && facts->isImaginaryFakeWall))) {
        if (outBlockedByWall) *outBlockedByWall = 1;
        return 0;
    }
    /* GROUP.C F0202:1504-1523: Fluxcage is tested after basic terrain,
     * before teleporter/party/door/group. G0385 is sticky and G0386 counts
     * EVERY hit, including an already marked direction. No RNG here. */
    if (facts->hasFluxcage && (ctx->creatureInfo.attributes & DM1_ATTR_ARCHENEMY)) {
        if (movementObserver && movementObserver->fluxcageHit)
            movementObserver->fluxcageHit(movementObserver->user,ctx->currentMapIndex,
                ctx->currentGroupMapX+g_dx[direction],ctx->currentGroupMapY+g_dy[direction],direction);
        if (outBlockedByWall) *outBlockedByWall = 1;
        return 0;
    }
    if (facts->teleporterBlocksCreature) {
        if (outBlockedByWall) *outBlockedByWall = 1;
        return 0;
    }

    /* F0202 checks G0390's party occupancy before the door and C04 chain. */
    if (facts->occupiedByParty) {
        if (outBlockedByParty) *outBlockedByParty = 1;
        return 0;
    }
    if (facts->doorBlocksCreature) {
        if (outBlockedByDoor) *outBlockedByDoor = 1;
        return 0;
    }
    if (facts->occupiedByGroup) {
        if (outBlockedByGroup) *outBlockedByGroup = 1;
        return 0;
    }

    return 1;
}

int F0811_DM1_GROUP_IsMovementPossible_Compat(
    const struct DM1GroupBehaviorContext_Compat* ctx,
    int direction,
    int allowImaginaryPitsAndFakeWalls,
    int* outBlockedByWall,
    int* outBlockedByDoor,
    int* outBlockedByParty,
    int* outBlockedByGroup)
{
    return dm1_group_movement_possible_observer(ctx, direction, allowImaginaryPitsAndFakeWalls, outBlockedByWall, outBlockedByDoor, outBlockedByParty, outBlockedByGroup, NULL);
}

int F0811b_DM1_GROUP_IsMovementPossibleWithObserver_Compat(
    const struct DM1GroupBehaviorContext_Compat* ctx,
    int direction,
    int allowImaginaryPitsAndFakeWalls,
    int* outBlockedByParty,
    const DM1GroupMovementObserver_Compat* movementObserver)
{
    int wall, door, group;
    return dm1_group_movement_possible_observer(ctx, direction,
        allowImaginaryPitsAndFakeWalls, &wall, &door, outBlockedByParty,
        &group, movementObserver);
}

/* =========================================================================
 *  F0812: First possible movement direction
 *
 *  Source: GROUP.C F0203_GROUP_GetFirstPossibleMovementDirectionOrdinal
 *  Iterates N/E/S/W, returns first untested+open direction as ordinal.
 * ========================================================================= */

int F0812_DM1_GROUP_GetFirstPossibleMovementDir_Compat(
    const struct DM1GroupBehaviorContext_Compat* ctx,
    int allowImaginaryPitsAndFakeWalls,
    int* outDirection)
{
    int dir;
    int bw, bd, bp, bg;
    if (!ctx || !outDirection) return 0;
    *outDirection = -1;

    for (dir = 0; dir <= 3; dir++) {
        if (!ctx->groupMovementTestedDirs[dir]) {
            if (F0811_DM1_GROUP_IsMovementPossible_Compat(
                    ctx, dir, allowImaginaryPitsAndFakeWalls,
                    &bw, &bd, &bp, &bg)) {
                *outDirection = dir;
                return 1;
            }
        }
    }
    return 0;
}

/* ReDMCSB GROUP.C F0203 delegates to F0202 for each untested cardinal
 * direction. F0202 writes G0384 before testing, so a blocked direction is
 * still consumed for the current behavior event. */
static int dm1_group_first_movement_observer(
    const struct DM1GroupBehaviorContext_Compat* ctx,
    int testedDirections[4],
    int allowImaginaryPitsAndFakeWalls,
    int* outDirection,
    const DM1GroupMovementObserver_Compat* movementObserver)
{
    int direction;
    int blockedByWall;
    int blockedByDoor;
    int blockedByParty;
    int blockedByGroup;

    if (!ctx || !testedDirections || !outDirection) return 0;
    *outDirection = -1;
    for (direction = 0; direction < 4; ++direction) {
        if (testedDirections[direction]) continue;
        testedDirections[direction] = 1;
        if (dm1_group_movement_possible_observer(
                ctx, direction, allowImaginaryPitsAndFakeWalls,
                &blockedByWall, &blockedByDoor, &blockedByParty,
                &blockedByGroup, movementObserver)) {
            *outDirection = direction;
            return 1;
        }
    }
    return 0;
}

int F0812a_DM1_GROUP_GetFirstPossibleMovementDirWithTestState_Compat(
    const struct DM1GroupBehaviorContext_Compat* ctx,
    int testedDirections[4],
    int allowImaginaryPitsAndFakeWalls,
    int* outDirection)
{
    return dm1_group_first_movement_observer(ctx, testedDirections, allowImaginaryPitsAndFakeWalls, outDirection, NULL);
}

/* ReDMCSB GROUP.C F0204. G0385 already records a first-step Fluxcage from
 * F0202; only then does the source advance once and invoke F0202 again for
 * the second square. */
static int dm1_group_double_movement_observer(
    const struct DM1GroupBehaviorContext_Compat* ctx,
    int direction,
    int firstStepHasFluxcage,
    const struct DM1GroupMovementFacts_Compat* secondStepFacts,
    int* outBlockedByWall,
    int* outBlockedByDoor,
    int* outBlockedByParty,
    int* outBlockedByGroup,
    const DM1GroupMovementObserver_Compat* movementObserver)
{
    struct DM1GroupBehaviorContext_Compat secondStepContext;

    if (!ctx || !secondStepFacts || direction < 0 || direction > 3 ||
        firstStepHasFluxcage) {
        if (outBlockedByWall) *outBlockedByWall = firstStepHasFluxcage ? 1 : 0;
        if (outBlockedByDoor) *outBlockedByDoor = 0;
        if (outBlockedByParty) *outBlockedByParty = 0;
        if (outBlockedByGroup) *outBlockedByGroup = 0;
        return 0;
    }
    secondStepContext = *ctx;
    secondStepContext.currentGroupMapX += g_dx[direction];
    secondStepContext.currentGroupMapY += g_dy[direction];
    secondStepContext.groupMovementFacts[direction] = *secondStepFacts;
    return dm1_group_movement_possible_observer(
        &secondStepContext, direction, 0, outBlockedByWall, outBlockedByDoor,
        outBlockedByParty, outBlockedByGroup, movementObserver);
}

int F0812b_DM1_GROUP_IsArchenemyDoubleMovementPossible_Compat(
    const struct DM1GroupBehaviorContext_Compat* ctx,
    int direction,
    int firstStepHasFluxcage,
    const struct DM1GroupMovementFacts_Compat* secondStepFacts,
    int* outBlockedByWall,
    int* outBlockedByDoor,
    int* outBlockedByParty,
    int* outBlockedByGroup)
{
    return dm1_group_double_movement_observer(ctx, direction, firstStepHasFluxcage, secondStepFacts, outBlockedByWall, outBlockedByDoor, outBlockedByParty, outBlockedByGroup, NULL);
}

/* =========================================================================
 *  F0813: Single-square move direction picker
 *
 *  Source: GROUP.C F0209 T0209085_SingleSquareMove
 *  Order: primary → secondary (50% gated) → opposite → 25% random
 * ========================================================================= */

static int dm1_group_pick_movement_observer(
    const struct DM1GroupBehaviorContext_Compat* ctx,
    int primaryDir,
    int secondaryDir,
    int allowFakeWalls,
    struct RngState_Compat* rng,
    int* outDirection,
    const DM1GroupMovementObserver_Compat* movementObserver)
{
    int bw, bd, bp, bg;
    int opp;
    int roll;

    if (!ctx || !rng || !outDirection) return 0;
    *outDirection = -1;

    /* Primary direction (source: F0209 first IsMovementPossible call) */
    if (dm1_group_movement_possible_observer(
            ctx, primaryDir, allowFakeWalls, &bw, &bd, &bp, &bg, movementObserver)) {
        *outDirection = primaryDir;
        return 1;
    }

    /* Secondary direction, gated by 50% RNG
     * (source: F0209 second IsMovementPossible with M005_RANDOM(2)) */
    if (secondaryDir >= 0 && secondaryDir <= 3) {
        roll = F0732_COMBAT_RngRandom_Compat(rng, 2);
        if (dm1_group_movement_possible_observer(
                ctx, secondaryDir, allowFakeWalls && (roll != 0),
                &bw, &bd, &bp, &bg, movementObserver)) {
            *outDirection = secondaryDir;
            return 1;
        }
    }

    /* Opposite of secondary (source: F0209 M018_OPPOSITE(AL0446_i_Direction)) */
    if (secondaryDir >= 0 && secondaryDir <= 3) {
        opp = opposite_dir(secondaryDir);
        if (dm1_group_movement_possible_observer(
                ctx, opp, 0, &bw, &bd, &bp, &bg, movementObserver)) {
            *outDirection = opp;
            return 1;
        }
    }

    /* 25% chance opposite of primary
     * (source: F0209 !M004_RANDOM(4) && IsMovementPossible(opposite primary)) */
    roll = F0732_COMBAT_RngRandom_Compat(rng, 4);
    if (roll == 0) {
        opp = opposite_dir(primaryDir);
        if (dm1_group_movement_possible_observer(
                ctx, opp, 0, &bw, &bd, &bp, &bg, movementObserver)) {
            *outDirection = opp;
            return 1;
        }
    }

    return 0;
}

int F0813_DM1_GROUP_PickSingleSquareMove_Compat(
    const struct DM1GroupBehaviorContext_Compat* ctx,
    int primaryDir,
    int secondaryDir,
    int allowFakeWalls,
    struct RngState_Compat* rng,
    int* outDirection)
{
    return dm1_group_pick_movement_observer(ctx, primaryDir, secondaryDir, allowFakeWalls, rng, outDirection, NULL);
}

/* =========================================================================
 *  F0814: Should the creature switch to attack behavior?
 *
 *  Source: GROUP.C F0209 condition at T0209044_SetBehavior6_Attack
 *  Requires: visible, in attack range, on same row or column
 * ========================================================================= */

int F0814_DM1_GROUP_ShouldAttack_Compat(
    const struct DM1GroupBehaviorContext_Compat* ctx,
    int* outShouldAttack)
{
    int attackRange;
    int distX, distY;

    if (!ctx || !outShouldAttack) return 0;
    *outShouldAttack = 0;

    /* GROUP.C F0209:2104,2240, MEDIA720 (I34): C255_UNKNOWN
     * disables attack admission; it is not a 255-tick cooldown. */
    if (ctx->creatureInfo.attackTicks == 255) return 1;
    if (ctx->distanceToVisibleParty == 0) return 1; /* Can't see party */

    attackRange = DM1_ATTACK_RANGE(ctx->creatureInfo.ranges);

    /* Source: F0209 condition:
     * (L0452 <= M056_ATTACK_RANGE) && ((!distX) || (!distY))
     * Creature must be on same row or column as party for attack. */
    distX = ctx->currentGroupMapX - ctx->partyMapX;
    if (distX < 0) distX = -distX;
    distY = ctx->currentGroupMapY - ctx->partyMapY;
    if (distY < 0) distY = -distY;

    if (ctx->distanceToVisibleParty <= attackRange &&
        (distX == 0 || distY == 0)) {
        *outShouldAttack = 1;
    }

    return 1;
}

/* =========================================================================
 *  F0815: Melee range check
 *
 *  Source: GROUP.C F0207 — melee means attack range == 1 and distance == 1
 * ========================================================================= */

int F0815_DM1_GROUP_IsMeleeRange_Compat(
    const struct DM1GroupBehaviorContext_Compat* ctx,
    int* outInRange)
{
    if (!ctx || !outInRange) return 0;
    *outInRange = (ctx->distanceToVisibleParty == 1) ? 1 : 0;
    return 1;
}

/* =========================================================================
 *  F0816: Projectile/spell use decision
 *
 *  Source: GROUP.C F0207 — attack range > 1 branch with 50% chance
 *  When distance > 1 or 50% random, creature uses ranged attack.
 * ========================================================================= */

int F0816_DM1_GROUP_ShouldUseProjectile_Compat(
    const struct DM1GroupBehaviorContext_Compat* ctx,
    struct RngState_Compat* rng,
    int* outUseProjectile)
{
    int attackRange;
    int roll;

    if (!ctx || !rng || !outUseProjectile) return 0;
    *outUseProjectile = 0;

    attackRange = DM1_ATTACK_RANGE(ctx->creatureInfo.ranges);
    if (attackRange <= 1) return 1; /* Melee only — no projectile */

    /* Source: F0207 condition:
     * (M056_ATTACK_RANGE > 1) && ((distance > 1) || M005_RANDOM(2)) */
    if (ctx->currentGroupDistanceToParty > 1) {
        *outUseProjectile = 1;
    } else {
        roll = F0732_COMBAT_RngRandom_Compat(rng, 2);
        *outUseProjectile = (roll != 0) ? 1 : 0;
    }

    return 1;
}

/* =========================================================================
 *  F0817: Set direction for creature(s) in group
 *
 *  Source: GROUP.C F0205_GROUP_SetDirection, F0206_GROUP_SetDirectionGroup
 *
 *  F0205: Handles opposite-direction correction (turn one step at a time)
 *  and half-square creature pair synchronization.
 *
 *  F0206: Sets direction for all creatures in group, with 50% chance
 *  for non-index-0 creatures.
 * ========================================================================= */

int F0817_DM1_GROUP_SetGroupDirection_Compat(
    struct DM1ActiveGroup_Compat* activeGroup,
    int direction,
    int creatureIndex,
    int creatureSize,
    int creatureCount)
{
    int currentDir;
    int diff;

    if (!activeGroup || direction < 0 || direction > 3) return 0;

    /* Source: F0205 — if current and new are opposites, turn one step */
    currentDir = (activeGroup->directions >> (creatureIndex * 2)) & 0x03;
    diff = normalize_dir(currentDir - direction);
    if (diff == 2) {
        /* F0205 consumes M006_RANDOM(65536) for this branch. Do not invent
         * a direction when the caller has not supplied the original RNG. */
        return 0;
    }

    /* Update packed directions for this creature */
    activeGroup->directions &= ~(0x03 << (creatureIndex * 2));
    activeGroup->directions |= (direction & 0x03) << (creatureIndex * 2);

    /* Source: F0205 — half-square pairs get synchronized direction */
    if (creatureSize == DM1_SIZE_HALF_SQUARE && creatureCount > 0) {
        int pairIndex = creatureIndex ^ 1;
        if (pairIndex <= creatureCount) {
            activeGroup->directions &= ~(0x03 << (pairIndex * 2));
            activeGroup->directions |= (direction & 0x03) << (pairIndex * 2);
        }
    }

    return 1;
}

static int set_creature_direction_with_rng(
    struct DM1ActiveGroup_Compat* activeGroup,
    int direction,
    int creatureIndex,
    int creatureSize,
    int creatureCount,
    struct RngState_Compat* rng,
    int theronRules)
{
    if (!activeGroup || !rng || direction < 0 || direction > 3 ||
        creatureCount < 0 || creatureCount > 3 || creatureIndex < 0 ||
        creatureIndex > creatureCount) {
        return 0;
    }

    {
        int currentDir = (activeGroup->directions >>
            (theronRules ? 0 : creatureIndex * 2)) & 0x03;
        int newDir = direction;
        if (normalize_dir(currentDir - direction) == (theronRules ? 3 : 2)) {
            newDir = next_dir((F0732_COMBAT_RngRandom_Compat(rng, 65536) & 0x02) +
                              direction);
        }
        activeGroup->directions &= ~(0x03 << (creatureIndex * 2));
        activeGroup->directions |= (newDir & 0x03) << (creatureIndex * 2);
        if (creatureSize == DM1_SIZE_HALF_SQUARE && creatureCount > 0) {
            int pairIndex = creatureIndex ^ 1;
            if (pairIndex <= creatureCount) {
                activeGroup->directions &= ~(0x03 << (pairIndex * 2));
                activeGroup->directions |= (newDir & 0x03) << (pairIndex * 2);
            }
        }
    }
    return 1;
}

int F0817b_DM1_GROUP_SetCreatureDirectionWithRng_Compat(
    struct DM1ActiveGroup_Compat* activeGroup, int direction,
    int creatureIndex, int creatureSize, int creatureCount,
    struct RngState_Compat* rng)
{
    return set_creature_direction_with_rng(activeGroup, direction,
        creatureIndex, creatureSize, creatureCount, rng, 0);
}

/* F0205 in Theron's Quest (0xFA49-0xFA62) takes the packed directions as they
 * are, so it always looks at the first creature's, and clears the carry before
 * it subtracts, so one more than the new direction is taken away. The turn to
 * either side comes when the first creature faces the left of the new
 * direction, and a creature turns right round at once. */
int DM1_TheronGroupSetCreatureDirection_Compat(
    struct DM1ActiveGroup_Compat* activeGroup, int direction,
    int creatureIndex, int creatureSize, int creatureCount,
    struct RngState_Compat* rng)
{
    return set_creature_direction_with_rng(activeGroup, direction,
        creatureIndex, creatureSize, creatureCount, rng, 1);
}

/*
 * ReDMCSB GROUP.C F0184:447-479 and F0194:1094-1107.
 *
 * F0194 scans the active-group table until G0377 reaches zero; each F0184
 * write returns the packed Cells and creature-zero Direction to raw C04,
 * resets unusable behavior to wander, and marks the active slot unused.
 */
int F0817c_DM1_GROUP_RemoveAllActiveGroups_Compat(
    struct DM1ActiveGroup_Compat* activeGroups,
    int activeGroupCapacity,
    int* currentActiveGroupCount,
    struct DungeonGroup_Compat* groups,
    int groupCount)
{
    int activeIndex;
    int activeCount;
    int observedCount = 0;
    int removed = 0;

    if (!activeGroups || !currentActiveGroupCount || !groups ||
        activeGroupCapacity < 0 || groupCount < 0) {
        return 0;
    }
    activeCount = *currentActiveGroupCount;
    if (activeCount < 0 || activeCount > activeGroupCapacity) return 0;

    /* Validate first: original state cannot name a synthetic C04 record. */
    for (activeIndex = 0; activeIndex < activeGroupCapacity; ++activeIndex) {
        int groupIndex = activeGroups[activeIndex].groupThingIndex;
        if (groupIndex < 0) continue;
        if (groupIndex >= groupCount) return 0;
        ++observedCount;
    }
    if (observedCount != activeCount) return 0;

    for (activeIndex = 0; activeCount > 0; ++activeIndex) {
        struct DM1ActiveGroup_Compat* active;
        struct DungeonGroup_Compat* group;
        int groupIndex;

        if (activeIndex >= activeGroupCapacity) return 0;
        active = &activeGroups[activeIndex];
        groupIndex = active->groupThingIndex;
        if (groupIndex < 0) continue;
        group = &groups[groupIndex];

        group->cells = (unsigned char)(active->cells & 0xff);
        group->direction = (unsigned char)(active->directions & 0x03);
        if (group->behavior >= DM1_BEHAVIOR_USELESS4) {
            group->behavior = DM1_BEHAVIOR_WANDER;
        }
        active->groupThingIndex = -1;
        --activeCount;
        ++removed;
    }
    *currentActiveGroupCount = activeCount;
    return removed;
}

/* ReDMCSB GROUP.C F0197/F0198. C3/C4 are the only door states that block
 * sight; imaginary fake walls still block sight but not smell. */
int F0817d_DM1_GROUP_IsViewPartyBlocked_Compat(
    const struct DM1GroupSightSquare_Compat* square)
{
    if (!square) return 1;
    if (square->elementType == DUNGEON_ELEMENT_DOOR) {
        return (square->doorState == 3 || square->doorState == 4) &&
               !square->creaturesCanSeeThrough;
    }
    return square->elementType == DUNGEON_ELEMENT_WALL ||
           (square->elementType == DUNGEON_ELEMENT_FAKEWALL &&
            !square->fakeWallOpen);
}

int F0817e_DM1_GROUP_IsSmellPartyBlocked_Compat(
    const struct DM1GroupSightSquare_Compat* square)
{
    if (!square) return 1;
    return square->elementType == DUNGEON_ELEMENT_WALL ||
           (square->elementType == DUNGEON_ELEMENT_FAKEWALL &&
            !square->fakeWallOpen && !square->fakeWallImaginary);
}

static int dm1_abs_int(int value)
{
    return value < 0 ? -value : value;
}

/* ReDMCSB GROUP.C F0199:1208-1267. This is deliberately callback-bound:
 * route obstruction is a property of the loaded current map, not a default
 * grid that this AI module may invent. */
int F0817f_DM1_GROUP_GetDistanceBetweenUnblockedSquares_Compat(
    int sourceMapX,
    int sourceMapY,
    int destinationMapX,
    int destinationMapY,
    DM1GroupSquareBlockedCallback_Compat isBlocked,
    void* context)
{
    int distanceX = destinationMapX - sourceMapX;
    int distanceY = destinationMapY - sourceMapY;
    int sourceDistance = dm1_abs_int(distanceX) + dm1_abs_int(distanceY);
    int pathMapX;
    int pathMapY;
    int xAxisStep;
    int yAxisStep;
    int largestAxisDistance;
    int valueA;
    int valueB;
    int valueC;
    int distanceXSmallerThanDistanceY;
    int distanceXEqualsDistanceY;

    if (sourceDistance <= 1) return 1;
    if (!isBlocked) return 0;

    distanceX = dm1_abs_int(distanceX);
    distanceY = dm1_abs_int(distanceY);
    distanceXSmallerThanDistanceY = distanceX < distanceY;
    distanceXEqualsDistanceY = distanceX == distanceY;
    pathMapX = destinationMapX;
    pathMapY = destinationMapY;
    xAxisStep = destinationMapX - sourceMapX > 0 ? -1 : 1;
    yAxisStep = destinationMapY - sourceMapY > 0 ? -1 : 1;
    largestAxisDistance = distanceXSmallerThanDistanceY
        ? pathMapY - sourceMapY : pathMapX - sourceMapX;
    /* GROUP.C F0199:1293-1302 scales signed coordinate differences by
     * 64. A negative signed left shift is undefined in C11; multiplication
     * preserves the source arithmetic. Native map coordinates are 0..31,
     * with one-step candidates at -1..32: these products fit int16_t. */
    valueC = largestAxisDistance
        ? (distanceXSmallerThanDistanceY
            ? ((pathMapX - sourceMapX) * 64) / largestAxisDistance
            : ((pathMapY - sourceMapY) * 64) / largestAxisDistance)
        : 0x80;

    do {
        if (distanceXEqualsDistanceY) {
            if ((isBlocked(pathMapX + xAxisStep, pathMapY, context) &&
                 isBlocked(pathMapX, pathMapY + yAxisStep, context)) ||
                isBlocked(pathMapX += xAxisStep, pathMapY += yAxisStep,
                          context)) {
                return 0;
            }
        } else {
            largestAxisDistance = distanceXSmallerThanDistanceY
                ? pathMapY - sourceMapY : pathMapX + xAxisStep - sourceMapX;
            valueA = dm1_abs_int((largestAxisDistance
                ? (distanceXSmallerThanDistanceY
                    ? ((pathMapX + xAxisStep - sourceMapX) * 64) /
                        largestAxisDistance
                    : ((pathMapY - sourceMapY) * 64) / largestAxisDistance)
                : 0x80) - valueC);
            largestAxisDistance = distanceXSmallerThanDistanceY
                ? pathMapY + yAxisStep - sourceMapY : pathMapX - sourceMapX;
            valueB = dm1_abs_int((largestAxisDistance
                ? (distanceXSmallerThanDistanceY
                    ? ((pathMapX - sourceMapX) * 64) / largestAxisDistance
                    : ((pathMapY + yAxisStep - sourceMapY) * 64) /
                        largestAxisDistance)
                : 0x80) - valueC);
            if (valueA < valueB) pathMapX += xAxisStep;
            else pathMapY += yAxisStep;
            if (isBlocked(pathMapX, pathMapY, context) &&
                (valueA != valueB ||
                 isBlocked(pathMapX += xAxisStep, pathMapY -= yAxisStep,
                           context))) {
                return 0;
            }
        }
    } while (dm1_abs_int(pathMapX - sourceMapX) +
             dm1_abs_int(pathMapY - sourceMapY) > 1);

    return sourceDistance;
}

/* Theron's Quest 0xF62D-0xF726. The original keeps its place in registers
 * that other routines change, so this is not the walk of GROUP.C F0199:
 *  - it stops as soon as its place is beside the party, which is after one
 *    step, and never on an exact diagonal (that walk runs on until a wall);
 *  - the first square it looks at has the slope, times 64, for a column
 *    (column 0 when the party is straight ahead);
 *  - the second, tried when the first is blocked, lies diagonally beside the
 *    party, but the nose looks at row 0 of that column.
 * The square reader gets the column in seven bits and the row in eight. */
int F0817g_DM1_GROUP_GetTheronDistanceBetweenSquares_Compat(
    int sourceMapX, int sourceMapY, int destinationMapX, int destinationMapY,
    int smell, DM1GroupSquareBlockedCallback_Compat isBlocked, void* context)
{
    int distanceX = destinationMapX - sourceMapX;
    int distanceY = destinationMapY - sourceMapY;
    int sizeX = dm1_abs_int(distanceX);
    int sizeY = dm1_abs_int(distanceY);
    int slope;
    int column;
    int row;
    if (sizeX + sizeY <= 1) return 1;
    if (!isBlocked || sizeX == sizeY) return 0;
    slope = sizeX < sizeY ? (distanceX * 64) / distanceY
                          : (distanceY * 64) / distanceX;
    column = destinationMapX + (distanceX >= 0 ? -1 : 1);
    row = (destinationMapY + (distanceY >= 0 ? -1 : 1)) & 0xff;
    if (isBlocked(slope & 0x7f, row, context) &&
        isBlocked(column & 0x7f, smell ? 0 : row, context)) return 0;
    return sizeX + sizeY;
}

int F0817a_DM1_GROUP_SetGroupDirectionsWithRng_Compat(
    struct DM1ActiveGroup_Compat* activeGroup,
    int direction,
    int creatureSize,
    int creatureCount,
    struct RngState_Compat* rng)
{
    int creatureIndex;
    int twoHalfSquareCreatures;

    if (!activeGroup || !rng || direction < 0 || direction > 3 ||
        creatureCount < 0 || creatureCount > 3) {
        return 0;
    }

    /* ReDMCSB GROUP.C F0206 lines 1620-1636: a two-creature half-square
     * group starts at creature zero because F0205 writes its paired slot. */
    twoHalfSquareCreatures = creatureCount != 0 &&
        creatureSize == DM1_SIZE_HALF_SQUARE;
    creatureIndex = twoHalfSquareCreatures ? creatureCount - 1 : creatureCount;

    do {
        /* F0206: slot zero always turns; each higher slot gets M005_RANDOM(2). */
        if (creatureIndex != 0 && F0732_COMBAT_RngRandom_Compat(rng, 2) == 0) {
            continue;
        }
        if (!F0817b_DM1_GROUP_SetCreatureDirectionWithRng_Compat(
                activeGroup, direction, creatureIndex, creatureSize,
                creatureCount, rng)) {
            return 0;
        }
    } while (creatureIndex-- != 0);

    return 1;
}

/* =========================================================================
 *  F0818: Distance to visible party
 *
 *  Source: GROUP.C F0200_GROUP_GetDistanceToVisibleParty
 *  Checks creature direction vs party direction, sight range, LoS.
 *  Uses the pre-computed distanceToVisibleParty from context.
 * ========================================================================= */

int F0818_DM1_GROUP_GetDistanceToVisibleParty_Compat(
    const struct DM1GroupBehaviorContext_Compat* ctx,
    int creatureIndex,
    int* outDistance)
{
    (void)creatureIndex; /* v1: uses group-level visibility from context */

    if (!ctx || !outDistance) return 0;

    /* F0200 does not retain a visibility result across map ownership.  The
     * source never walks a cross-map line, so a stale distance must not make
     * a C04 group attack or approach the party after a map transition. */
    if (ctx->currentMapIndex != ctx->partyMapIndex) {
        *outDistance = 0;
        return 1;
    }

    /* Source: F0200 returns the pre-computed distance-to-visible-party.
     * The actual visibility walk (F0199/F0197/F0198) is done by the caller
     * and stored in ctx->distanceToVisibleParty. */
    *outDistance = ctx->distanceToVisibleParty;
    return 1;
}

/* ReDMCSB GROUP.C F0200 and F0227. The old F0818 context adapter remains
 * for callers that only have a previously established sight distance; this
 * form is the live source path and refuses to infer a map route. */
int F0818a_DM1_GROUP_GetDistanceToVisiblePartyWithRoute_Compat(
    const struct DM1GroupBehaviorContext_Compat* ctx,
    const struct DM1ActiveGroup_Compat* activeGroup,
    int creatureIndex,
    struct RngState_Compat* rng,
    int* outDistance)
{
    int viewDirections[4];
    int viewDirectionCount = 0;
    int sightRange;
    int index;

    if (!ctx || !rng || !outDistance ||
        ctx->currentMapIndex != ctx->partyMapIndex ||
        !ctx->isViewSquareBlocked || ctx->creatureCount < 0 ||
        ctx->creatureCount > 3 || creatureIndex > ctx->creatureCount) {
        return 0;
    }
    *outDistance = 0;
    if ((ctx->theronRules ||
         (ctx->creatureInfo.editionRules & DM1_CREATURE_RULES_BEFORE_MEDIA720)) &&
        ctx->partyInvisibilityEventCount &&
        !(ctx->creatureInfo.attributes & 0x0800)) return 0;

    if (ctx->creatureInfo.attributes & 0x0004) {
        viewDirections[viewDirectionCount++] = 0;
    } else {
        if (!activeGroup) return 0;
        if (creatureIndex < 0) {
            for (index = ctx->creatureCount; index >= 0; --index) {
                int direction = (activeGroup->directions >> (index << 1)) & 3;
                int seen = 0;
                int prior;
                for (prior = 0; prior < viewDirectionCount; ++prior) {
                    if (viewDirections[prior] == direction) {
                        seen = 1;
                        break;
                    }
                }
                if (!seen) viewDirections[viewDirectionCount++] = direction;
            }
        } else {
            viewDirections[viewDirectionCount++] =
                (activeGroup->directions >> (creatureIndex << 1)) & 3;
        }
    }

    while (viewDirectionCount-- > 0) {
        if (!(ctx->creatureInfo.attributes & 0x0004) &&
            !F0227_DM1_GROUP_IsDestinationVisibleFromSource_Compat(
                viewDirections[viewDirectionCount], ctx->currentGroupMapX,
                ctx->currentGroupMapY, ctx->partyMapX, ctx->partyMapY)) {
            continue;
        }
        sightRange = DM1_SIGHT_RANGE(ctx->creatureInfo.ranges);
        if (ctx->theronRules) {
            /* Theron's Quest 0xf811-0xf847: no guessing beside the party,
             * and a range kept in one byte. */
            if (!(ctx->creatureInfo.attributes & 0x1000))
                sightRange = (sightRange - (ctx->dungeonViewPaletteIndex >> 1)) & 0xff;
            if (!sightRange) sightRange = 1;
            if (ctx->currentGroupDistanceToParty >= ((sightRange + 1) & 0xff)) return 0;
            *outDistance = F0817g_DM1_GROUP_GetTheronDistanceBetweenSquares_Compat(
                ctx->currentGroupMapX, ctx->currentGroupMapY, ctx->partyMapX,
                ctx->partyMapY, 0, ctx->isViewSquareBlocked, ctx->viewBlockerContext);
            return *outDistance > 0;
        }
        if (ctx->creatureInfo.editionRules & DM1_CREATURE_RULES_BEFORE_MEDIA720) {
            /* GROUP.C F0200 before MEDIA720: a plain, signed range of at
             * least one square, and no luck. */
            if (!(ctx->creatureInfo.attributes & 0x1000))
                sightRange -= ctx->dungeonViewPaletteIndex >> 1;
            if (ctx->currentGroupDistanceToParty > (sightRange < 1 ? 1 : sightRange))
                return 0;
            *outDistance = F0817f_DM1_GROUP_GetDistanceBetweenUnblockedSquares_Compat(
                ctx->currentGroupMapX, ctx->currentGroupMapY, ctx->partyMapX,
                ctx->partyMapY, ctx->isViewSquareBlocked, ctx->viewBlockerContext);
            return *outDistance > 0;
        }
        if (ctx->partyInvisibilityEventCount &&
            !(ctx->creatureInfo.attributes & 0x0800)) {
            sightRange = -10;
        } else if (!(ctx->creatureInfo.attributes & 0x1000)) {
            sightRange -= ctx->dungeonViewPaletteIndex >> 1;
        }
        /* GROUP.C F0200:1394,1401 compares unsigned words: a range below
         * zero (darkness, invisibility) counts as very far, not as blind. */
        if ((uint16_t)ctx->currentGroupDistanceToParty >
            (uint16_t)sightRange) {
            if (ctx->currentGroupDistanceToParty == 1) {
                sightRange += F0732_COMBAT_RngRandom_Compat(
                    rng, DM1_XXX_RANGE(ctx->creatureInfo.ranges) + 1);
                sightRange += F0732_COMBAT_RngRandom_Compat(
                    rng, DM1_SMELL_RANGE(ctx->creatureInfo.ranges) + 1);
                if (!F0732_COMBAT_RngRandom_Compat(rng, 8)) {
                    /* GROUP.C F0200:1398 M005_RANDOM(1) selects
                     * BASE.C F0028:1710-1718 (I34 MEDIA205): one LCG
                     * advance, then bit0 of the shifted16 result. */
                    sightRange += F0732_COMBAT_RngRandom_Compat(rng, 2) + 5;
                }
            }
            if ((uint16_t)ctx->currentGroupDistanceToParty >
                (uint16_t)(sightRange +
                    F0732_COMBAT_RngRandom_Compat(rng, 8) - 3)) {
                return 0;
            }
        }
        *outDistance = F0817f_DM1_GROUP_GetDistanceBetweenUnblockedSquares_Compat(
            ctx->currentGroupMapX, ctx->currentGroupMapY, ctx->partyMapX,
            ctx->partyMapY, ctx->isViewSquareBlocked, ctx->viewBlockerContext);
        return *outDistance > 0;
    }
    return 0;
}

/* =========================================================================
 *  F0819: Smelled party direction ordinal
 *
 *  Source: GROUP.C F0201_GROUP_GetSmelledPartyPrimaryDirectionOrdinal
 *  Returns: direction ordinal (1-based) or 0 if can't smell
 * ========================================================================= */

int F0819_DM1_GROUP_GetSmelledPartyDirOrdinal_Compat(
    const struct DM1GroupBehaviorContext_Compat* ctx,
    int* outDirectionOrdinal)
{
    int smellRange;
    int effectiveSmellRange;

    if (!ctx || !outDirectionOrdinal) return 0;
    *outDirectionOrdinal = 0;

    smellRange = DM1_SMELL_RANGE(ctx->creatureInfo.ranges);
    if (smellRange == 0) return 1; /* No smell ability */

    /* Source: F0201 condition:
     * ((smellRange + 1) >> 1) >= currentGroupDistanceToParty
     * AND path is not blocked by walls */
    effectiveSmellRange = (smellRange + 1) >> 1;
    if (effectiveSmellRange >= (int)ctx->currentGroupDistanceToParty &&
        ctx->currentGroupDistanceToParty > 0) {
        /* Return ordinal (1-based) of primary direction to party */
        *outDirectionOrdinal = ctx->currentGroupPrimaryDirToParty + 1;
    }

    return 1;
}

int F0819a_DM1_GROUP_GetSmelledPartyDirOrdinalFromRoute_Compat(
    const struct DM1GroupBehaviorContext_Compat* ctx,
    int smellRouteDistance,
    int* outDirectionOrdinal)
{
    int smellRange;
    int effectiveSmellRange;

    if (!ctx || !outDirectionOrdinal) return 0;
    *outDirectionOrdinal = 0;

    /* ReDMCSB GROUP.C F0201: the direct scent branch requires both the
     * half-smell-range gate and a non-zero F0199 walk using F0198. M10
     * supplies that path result because this pure DM1 layer owns no map. */
    smellRange = DM1_SMELL_RANGE(ctx->creatureInfo.ranges);
    effectiveSmellRange = (smellRange + 1) >> 1;
    if (smellRange != 0 &&
        effectiveSmellRange >= ctx->currentGroupDistanceToParty &&
        ctx->currentGroupDistanceToParty > 0 &&
        smellRouteDistance > 0) {
        *outDirectionOrdinal = (ctx->currentGroupPrimaryDirToParty & 3) + 1;
    }

    return 1;
}

int F0819b_DM1_GROUP_BuildSmelledPartyDirectionPlan_Compat(
    const struct DM1GroupBehaviorContext_Compat* ctx,
    int smellRouteDistance,
    const struct DM1GroupScent_Compat* scent,
    struct RngState_Compat* rng,
    struct DM1GroupSmellDirectionPlan_Compat* out)
{
    int smellRange;
    int effectiveSmellRange;

    if (!out) return 0;
    memset(out, 0, sizeof(*out));
    if (!ctx) return 0;

    out->valid = 1;
    smellRange = DM1_SMELL_RANGE(ctx->creatureInfo.ranges);
    if (smellRange == 0) return 1;

    effectiveSmellRange = (smellRange + 1) >> 1;
    if (effectiveSmellRange >= ctx->currentGroupDistanceToParty &&
        ctx->currentGroupDistanceToParty > 0 &&
        smellRouteDistance > 0) {
        out->primaryDirection = ctx->currentGroupPrimaryDirToParty & 3;
        out->secondaryDirection = ctx->currentGroupSecondaryDirToParty & 3;
        out->directionOrdinal = out->primaryDirection + 1;
        out->usedDirectPartyRoute = 1;
        return 1;
    }

    /* GROUP.C F0201 only samples party scent after the direct F0199 branch
     * failed. The strict comparison and M004_RANDOM(4) are source order. */
    if (!scent || !scent->present || !rng ||
        scent->strength + F0732_COMBAT_RngRandom_Compat(rng, 4) <=
            /* Theron's Quest 0xf886-0xf896 halves the range instead. */
            (ctx->theronRules ? (60 - smellRange) >> 1 : 30 - (smellRange << 1))) {
        return 1;
    }

    if (!(ctx->theronRules ? DM1_TheronGroupGetDirections_Compat
            : F0228_DM1_GROUP_GetDirectionsWhereDestinationIsVisibleFromSource_Compat)(
            ctx->currentGroupMapX, ctx->currentGroupMapY,
            scent->mapX, scent->mapY, rng,
            &out->primaryDirection, &out->secondaryDirection)) {
        memset(out, 0, sizeof(*out));
        return 0;
    }
    out->directionOrdinal = out->primaryDirection + 1;
    out->usedStoredScent = 1;
    return 1;
}

/* ReDMCSB GROUP.C F0201. The direct route must be read from the current
 * loaded map; a real party scent is separately supplied only for the source
 * fallback after that direct route has failed. */
int F0819c_DM1_GROUP_BuildSmelledPartyDirectionPlanWithRoute_Compat(
    const struct DM1GroupBehaviorContext_Compat* ctx,
    const struct DM1GroupScent_Compat* scent,
    struct RngState_Compat* rng,
    struct DM1GroupSmellDirectionPlan_Compat* out)
{
    int smellRouteDistance;

    if (!ctx || !rng || !out ||
        ctx->currentMapIndex != ctx->partyMapIndex) {
        return 0;
    }
    smellRouteDistance = ctx->theronRules
        ? F0817g_DM1_GROUP_GetTheronDistanceBetweenSquares_Compat(
              ctx->currentGroupMapX, ctx->currentGroupMapY, ctx->partyMapX,
              ctx->partyMapY, 1, ctx->isSmellSquareBlocked, ctx->smellBlockerContext)
        : F0817f_DM1_GROUP_GetDistanceBetweenUnblockedSquares_Compat(
              ctx->currentGroupMapX, ctx->currentGroupMapY, ctx->partyMapX,
              ctx->partyMapY, ctx->isSmellSquareBlocked, ctx->smellBlockerContext);
    return F0819b_DM1_GROUP_BuildSmelledPartyDirectionPlan_Compat(
        ctx, smellRouteDistance, scent, rng, out);
}

/* =========================================================================
 *  F0820: Flee direction computation
 *
 *  Source: GROUP.C F0209 T0209094_FleeFromTarget
 *  Flee runs OPPOSITE of toward-party direction.
 *  Speed boosted: movementTicks -= (movementTicks >> 2)
 * ========================================================================= */

int F0820_DM1_GROUP_GetFleeDirection_Compat(
    const struct DM1GroupBehaviorContext_Compat* ctx,
    int* outPrimaryDir,
    int* outSecondaryDir)
{
    if (!ctx || !outPrimaryDir || !outSecondaryDir) return 0;

    /* Source: F0209 T0209094:
     * primaryDir = M018_OPPOSITE(F0228_...);
     * secondaryDir = M018_OPPOSITE(secondaryDir); */
    *outPrimaryDir   = opposite_dir(ctx->currentGroupPrimaryDirToParty);
    *outSecondaryDir = opposite_dir(ctx->currentGroupSecondaryDirToParty);

    return 1;
}

/* =========================================================================
 *  F0821: Fear check after creature death
 *
 *  Source: GROUP.C F0190_GROUP_GetDamageCreatureOutcome
 *  Lines 1350-1355: fear resistance + creatureCount - 1 < random(16)
 * ========================================================================= */

int F0821_DM1_GROUP_ShouldFrighten_Compat(
    const struct DM1GroupBehaviorContext_Compat* ctx,
    int creatureCount,
    struct RngState_Compat* rng,
    int* outShouldFlee,
    int* outFleeDelay)
{
    int fearResistance;
    int adjustedFear;
    int roll;

    if (!ctx || !rng || !outShouldFlee || !outFleeDelay) return 0;
    *outShouldFlee = 0;
    *outFleeDelay  = 0;

    fearResistance = DM1_FEAR_RESISTANCE(ctx->creatureInfo.properties);
    if (fearResistance == DM1_IMMUNE_TO_FEAR) return 1;

    /* Source: F0190 condition:
     * (fearResistance + creatureCount - 1) < M003_RANDOM(16) */
    adjustedFear = fearResistance + creatureCount - 1;
    roll = F0732_COMBAT_RngRandom_Compat(rng, 16);

    if (adjustedFear < roll) {
        *outShouldFlee = 1;
        /* Source: F0190 delay:
         * M002_RANDOM(100 - (fearResistance << 2)) + 20 */
        int range = 100 - (fearResistance << 2);
        if (range < 1) range = 1;
        *outFleeDelay = F0732_COMBAT_RngRandom_Compat(rng, range) + 20;
    }

    return 1;
}

/* =========================================================================
 *  F0810: Top-level behavior dispatch
 *
 *  Source: GROUP.C F0209_GROUP_ProcessEvents29to41
 *  This is the main creature AI decision function, called each tick.
 *
 *  Event types handled:
 *    C29-C31: Reaction events (danger, projectile hit, party adjacent)
 *    C32-C36: Update aspect events (visual, per-creature)
 *    C37:     Update behavior group (main AI tick)
 *    C38-C41: Update behavior per-creature (attack mode)
 *
 *  Flow (following F0209 structure):
 *    1. If not on party map and event != 32/33/37/38: ignore
 *    2. Freeze life gate (unless archenemy)
 *    3. For reactions (events < 0): create reaction event with delay
 *    4. For C29-C31: process reactions (attack/flee/wander)
 *    5. For C32-C36: process aspect updates (check visibility → attack?)
 *    6. For C37: main behavior dispatch (wander/approach/flee)
 *    7. For C38-C41: per-creature attack behavior
 * ========================================================================= */

/* GROUP.C F0209:2290-2331. Fear's byte decrement and hidden-party
 * RANDOM(2) precede direction selection. M10 owns F0267/F0206 and the
 * common-tail RNG, so a projectile death cannot consume continuation RNG. */
static int plan_flee_f0209(
    const struct DM1GroupBehaviorContext_Compat* ctx,
    struct DM1ActiveGroup_Compat* active,
    struct RngState_Compat* rng, struct DM1BehaviorResult_Compat* result,
    const DM1GroupMovementObserver_Compat* movementObserver)
{
    int movementTicks = ctx->movementTicks == 255 ? 100 : ctx->movementTicks;
    int targetX = active->targetMapX, targetY = active->targetMapY;
    int primary, secondary, direction = -1, home = 0;
    int tested[4], possible;
    result->deferFleeContinuation = 1;
    result->continuationMovementTicks = movementTicks;
    result->nextEventType = DM1_EVENT_UPDATE_BEHAVIOR_GROUP;
    result->newDirectionForGroup = -1;
    result->stopAttacking = ctx->eventType >= DM1_EVENT_UPDATE_BEHAVIOR_CREATURE_0 &&
                            ctx->creatureCount > 0;
    if (ctx->distanceToVisibleParty) {
        targetX = active->targetMapX = ctx->partyMapX;
        targetY = active->targetMapY = ctx->partyMapY;
    } else {
        /* DEFS.H:579 unsigned char; predecrement0 wraps to255. */
        active->delayFleeingFromTarget = (active->delayFleeingFromTarget - 1) & 255;
        if (!active->delayFleeingFromTarget) goto wander;
        if (F0732_COMBAT_RngRandom_Compat(rng, 2)) {
            memcpy(tested, ctx->groupMovementTestedDirs, sizeof(tested));
            if (!dm1_group_first_movement_observer(
                    ctx, tested, 0, &possible, movementObserver) && ctx->currentGroupDistanceToParty <= 1)
                goto wander;
            targetX = active->homeMapX;
            targetY = active->homeMapY;
            home = 1;
        }
    }
    if (!(ctx->theronRules ? DM1_TheronGroupGetDirections_Compat
            : F0228_DM1_GROUP_GetDirectionsWhereDestinationIsVisibleFromSource_Compat)(
            ctx->currentGroupMapX, ctx->currentGroupMapY, targetX, targetY,
            rng, &primary, &secondary)) return 0;
    if (!home) {
        primary = opposite_dir(primary);
        secondary = opposite_dir(secondary);
        movementTicks -= movementTicks >> 2;
    }
    result->continuationMovementTicks = movementTicks;
    dm1_group_pick_movement_observer(
        ctx, primary, secondary, 1, rng, &direction, movementObserver);
    if (direction >= 0) {
        int remaining = (movementTicks >> 1) - ctx->ticksSinceLastMove;
        if (remaining > 0) {
            /* T0209061: no physical move or turn until half-move time. */
            result->continuationMovementTicks = remaining;
            return 1;
        }
        result->actionKind = DM1_ACTION_FLEE_MOVE;
        result->moveDirection = direction;
        result->moveDestMapX = ctx->currentGroupMapX + g_dx[direction];
        result->moveDestMapY = ctx->currentGroupMapY + g_dy[direction];
    } else {
        /* GROUP.C:2287 faces primary when all ordinary moves fail. */
        result->setDirectionOnly = 1;
        result->newDirectionForGroup = primary;
    }
    return 1;
wander:
    /* T0209096 -> T0209073 does not call F0180 or replace the queue. */
    result->newBehavior = DM1_BEHAVIOR_WANDER;
    if (ctx->ticksSinceLastMove >= 0) {
        result->setDirectionOnly = 1;
        result->newDirectionForGroup = F0732_COMBAT_RngRandom_Compat(rng, 4);
    }
    return 1;
}

/* GROUP.C F0209:2415 enters F0207 here. Plans the attack or theft of one
 * creature that has already passed the range, facing and cell tests. */
int F0810d_DM1_GROUP_PlanCreatureAttack_Compat(
    const struct DM1GroupBehaviorContext_Compat* ctx,
    struct DM1ActiveGroup_Compat* activeGroup,
    int creatureIndex,
    struct RngState_Compat* rng,
    struct DM1BehaviorResult_Compat* result)
{
    const int eventType =
        DM1_EVENT_UPDATE_BEHAVIOR_CREATURE_0 + creatureIndex;

    if (!ctx || !activeGroup || !rng || !result) return 0;
    struct DM1CreatureProjectileAttack_Compat projectile;
    if (ctx->creatureType == DM1_CREATURE_TYPE_GIGGLER) {
        if(ctx->f0193I34EProgramAdmitted==1){
            /* ACTION_ATTACK is the real F0207 action token:
             * its owner branches to F0193, never F0230.
             * Defer ALL legacy F0822 and continuation RNG. */
            result->actionKind=DM1_ACTION_ATTACK;
            result->attackIsProjectile=0;
            result->newBehavior=DM1_BEHAVIOR_ATTACK;
            result->nextEventType=eventType;
            result->nextEventDelayTicks=0;
            result->deferF0193Continuation=1;
            return 1;
        }
        struct DM1GigglerStealResult_Compat steal;
        F0822_DM1_GIGGLER_ResolveStealAttempt_Compat(
            ctx->targetChampionDexterity,
            ctx->targetChampionOccupiedSlotMask,
            ctx->targetChampionLuckyAttemptMask,
            rng, &steal);
        result->actionKind = DM1_ACTION_STEAL;
        result->attackIsProjectile = 0;
        result->newBehavior = steal.newBehavior;
        result->stealSlotIndex = steal.stealSlotIndex;
        result->stolenSlotMask = steal.stolenSlotMask;
        result->stolenCount = steal.stolenCount;
        result->gigglerInitialStealCounter =
            steal.initialCounter;
        result->gigglerFleeDelayTicks = steal.fleeDelayTicks;
        if (steal.shouldFlee) {
            activeGroup->delayFleeingFromTarget =
                steal.fleeDelayTicks;
            result->nextEventType =
                DM1_EVENT_UPDATE_BEHAVIOR_GROUP;
            result->nextEventDelayTicks =
                steal.fleeDelayTicks;
        } else {
            result->nextEventType = eventType;
            result->nextEventDelayTicks =
                DM1_NEXT_BEHAVIOR_TICKS(
                    ctx->creatureInfo.animationTicks) +
                F0732_COMBAT_RngRandom_Compat(rng, 2);
            if (result->nextEventDelayTicks < 1)
                result->nextEventDelayTicks = 1;
        }
        return 1;
    }
    if (ctx->f0193I34EProgramAdmitted == 1) {
        /* Admitted native English F0207 owns target-cell,
         * projectile/melee choice and continuation RNG. */
        result->actionKind = DM1_ACTION_ATTACK;
        result->attackIsProjectile = 0;
        result->newBehavior = DM1_BEHAVIOR_ATTACK;
        result->nextEventType = eventType;
        result->nextEventDelayTicks = 0;
        result->deferF0193Continuation = 2;
        return 1;
    }
    F0823_DM1_GROUP_ResolveProjectileAttack_Compat(
        ctx, activeGroup, creatureIndex, rng, &projectile);
    result->actionKind = DM1_ACTION_ATTACK;
    result->attackIsProjectile = projectile.shouldLaunch;
    if (projectile.shouldLaunch) {
        result->attackTargetCell = projectile.targetCell;
        result->projectileThing = projectile.projectileThing;
        result->projectileKineticEnergy = projectile.kineticEnergy;
        result->projectileAttack = projectile.attack;
        result->projectileStepEnergy = projectile.stepEnergy;
        result->projectileDirection = projectile.direction;
        result->projectileUseSpellSoundFallback =
            projectile.useSpellSoundFallback;
    }
    result->newBehavior = DM1_BEHAVIOR_ATTACK;
    result->nextEventType = eventType;
    result->nextEventDelayTicks =
        DM1_NEXT_BEHAVIOR_TICKS(
            ctx->creatureInfo.animationTicks) +
        F0732_COMBAT_RngRandom_Compat(rng, 2);
    if (result->nextEventDelayTicks < 1)
        result->nextEventDelayTicks = 1;
    return 1;
}

int F0810_DM1_GROUP_DispatchBehaviorWithMovementObserver_Compat(
    const struct DM1GroupBehaviorContext_Compat* ctx,
    struct DM1ActiveGroup_Compat* activeGroup,
    struct RngState_Compat* rng,
    struct DM1BehaviorResult_Compat* result,
    const DM1GroupMovementObserver_Compat* movementObserver)
{
    int behavior;
    int eventType;
    int shouldAttack = 0;
    int smellDirOrd = 0;
    int dir = -1;
    int fleeP, fleeS;

    if (!ctx || !activeGroup || !rng || !result) return 0;
    memset(result, 0, sizeof(*result));

    behavior  = ctx->groupBehavior;
    eventType = ctx->eventType;
    result->newBehavior = behavior;
    result->moveDirection = -1;

    /* =======================================================
     * Source: F0209 freeze-life gate (lines ~1920-1946)
     * If freeze-life active and not archenemy, reschedule 4 ticks later.
     * Reactions (eventType < 0) are ignored entirely during freeze.
     * ======================================================= */
    if (ctx->freezeLifeTicks > 0 && !ctx->isArchenemy) {
        if (eventType < 0) {
            result->actionKind = DM1_ACTION_NONE;
            return 1; /* Reaction ignored during freeze life */
        }
        result->actionKind = DM1_ACTION_SKIP_FROZEN;
        result->nextEventType = eventType;
        result->nextEventDelayTicks = 4;
        return 1;
    }

    /* =======================================================
     * Source: F0209 reaction event creation (lines ~1952-1968)
     * If eventType < 0: create a timed reaction event.
     * CM1: party adjacent → 1 tick delay
     * CM2/CM3: based on movement speed and recent move timing
     * ======================================================= */
    if (eventType < 0) {
        int reactionDelay;
        int nextEvType = eventType + DM1_EVENT_UPDATE_ASPECT_GROUP;

        if (eventType == DM1_CM1_REACTION_PARTY_IS_ADJACENT) {
            reactionDelay = 1;
        } else {
            /* Source: F0209 reaction delay:
             * ((movementTicks + 2) >> 2) - ticksSinceLastMove, min 1 */
            reactionDelay = ((ctx->movementTicks + 2) >> 2) - ctx->ticksSinceLastMove;
            if (reactionDelay < 1) reactionDelay = 1;
        }

        result->actionKind = DM1_ACTION_NONE;
        result->nextEventType = nextEvType;
        result->nextEventDelayTicks = reactionDelay;
        return 1;
    }

    /* =======================================================
     * Source: F0209 reaction processing C29-C31
     * ======================================================= */
    if (eventType <= DM1_EVENT_REACTION_PARTY_IS_ADJACENT) {
        int reactionCode = eventType - DM1_EVENT_UPDATE_ASPECT_GROUP;

        switch (reactionCode) {
        case DM1_CM1_REACTION_PARTY_IS_ADJACENT:
            /* Source: F0209 party-adjacent reaction:
             * If not already attacking or fleeing → switch to attack */
            /* GROUP.C F0209:2007-2012, MEDIA720 (I34). */
            if (ctx->creatureInfo.attackTicks != 255 &&
                behavior != DM1_BEHAVIOR_ATTACK &&
                behavior != DM1_BEHAVIOR_FLEE) {
                result->deleteEvents = 1;
                result->newBehavior = DM1_BEHAVIOR_ATTACK;
                result->actionKind = DM1_ACTION_ATTACK;
                activeGroup->targetMapX = ctx->partyMapX;
                activeGroup->targetMapY = ctx->partyMapY;
            } else {
                /* Update target position */
                activeGroup->targetMapX = ctx->partyMapX;
                activeGroup->targetMapY = ctx->partyMapY;
                result->actionKind = DM1_ACTION_NONE;
            }
            return 1;

        case DM1_CM2_REACTION_HIT_BY_PROJECTILE:
            /* Source: F0209 projectile-hit reaction:
             * If attacking or fleeing → no reaction.
             * Otherwise 75% chance: check visibility → approach or wander.
             * If can't see party: look around randomly. */
            if (behavior == DM1_BEHAVIOR_ATTACK ||
                behavior == DM1_BEHAVIOR_FLEE) {
                result->actionKind = DM1_ACTION_NONE;
                return 1;
            }
            {
                int roll = F0732_COMBAT_RngRandom_Compat(rng, 4);
                if (roll > 0) { /* 75% chance */
                    if (ctx->distanceToVisibleParty == 0) {
                        /* Can't see party — look in random direction */
                        result->actionKind = DM1_ACTION_SET_DIRECTION;
                        result->newDirectionForGroup =
                            F0732_COMBAT_RngRandom_Compat(rng, 4);
                        return 1;
                    }
                    /* Can see party but 75% chance still no reaction */
                    roll = F0732_COMBAT_RngRandom_Compat(rng, 4);
                    if (roll > 0) {
                        result->actionKind = DM1_ACTION_NONE;
                        return 1;
                    }
                }
            }
            /* Fall through to danger-on-square handling */
            /* FALLTHROUGH */

        case DM1_CM3_REACTION_DANGER_ON_SQUARE:
            /* Lord Chaos retains the existing F0204 fallback below until
             * its special fluxcage/double-square branch is source-verified. */
            if (eventType == DM1_EVENT_REACTION_DANGER_ON_SQUARE && !ctx->isArchenemy) {
                int startDir = F0732_COMBAT_RngRandom_Compat(rng, 4);
                int referenceDir = startDir;
                int bw, bd, bp, bg;
                /* GROUP.C F0209:2156-2185 tests each candidate, then
                 * throttles a legal move against the low-byte history. */
                do {
                    int x = ctx->currentGroupMapX + g_dx[startDir];
                    int y = ctx->currentGroupMapY + g_dy[startDir];
                    if ((x != activeGroup->priorMapX ||
                         y != activeGroup->priorMapY ||
                         F0732_COMBAT_RngRandom_Compat(rng, 4) == 0) &&
                        dm1_group_movement_possible_observer(
                            ctx, startDir, 0, &bw, &bd, &bp, &bg, movementObserver)) {
                        int movementTicks = ctx->movementTicks == 255
                            ? 100 : ctx->movementTicks;
                        if ((movementTicks >> 1) - ctx->ticksSinceLastMove <= 0) {
                            result->actionKind = DM1_ACTION_MOVE;
                            result->moveDirection = startDir;
                            result->moveDestMapX = x;
                            result->moveDestMapY = y;
                            result->newDirectionForGroup = startDir;
                            if (behavior == DM1_BEHAVIOR_ATTACK)
                                result->newBehavior = DM1_BEHAVIOR_APPROACH;
                            /* GROUP.C:2233 always stops the old event family
                             * after a completed danger move, even in WANDER.
                             * F0267/F0206 must precede cleanup and delay RNG. */
                            result->stopAttacking = 1;
                            result->deferDangerMoveContinuation = 1;
                            result->nextEventType = DM1_EVENT_UPDATE_BEHAVIOR_GROUP;
                            result->nextEventDelayTicks = -1;
                            return 1;
                        }
                        break;
                    }
                    startDir = next_dir(startDir);
                } while (startDir != referenceDir);
                /* GROUP.C:2217 evaluates RANDOM(4) before the final CM3
                 * guard, even when no move completed. Line2226 returns
                 * without F0182, facing changes or a replacement event. */
                (void)F0732_COMBAT_RngRandom_Compat(rng, 4);
                return 1;
            }
            /* CM2 retains its separate existing reaction path below. */
            /* Source: F0209 danger reaction:
             * Move in random direction to avoid danger.
             * If was attacking, will switch to approach after move. */
            {
                int startDir = F0732_COMBAT_RngRandom_Compat(rng, 4);
                int refDir = startDir;
                int found = 0;
                int bw, bd, bp, bg;

                do {
                    int destX = ctx->currentGroupMapX + g_dx[startDir];
                    int destY = ctx->currentGroupMapY + g_dy[startDir];
                    /* Skip prior location 75% of the time */
                    if ((destX != activeGroup->priorMapX ||
                         destY != activeGroup->priorMapY ||
                         F0732_COMBAT_RngRandom_Compat(rng, 4) == 0) &&
                        dm1_group_movement_possible_observer(
                            ctx, startDir, 0, &bw, &bd, &bp, &bg, movementObserver)) {
                        result->actionKind = DM1_ACTION_MOVE;
                        result->moveDirection = startDir;
                        result->moveDestMapX = destX;
                        result->moveDestMapY = destY;
                        apply_archenemy_double_move_f0204(ctx, result, movementObserver);
                        found = 1;
                        break;
                    }
                    startDir = next_dir(startDir);
                } while (startDir != refDir);

                if (!found) {
                    result->actionKind = DM1_ACTION_NONE;
                }

                /* If was attacking, switch to approach after danger move */
                if (behavior == DM1_BEHAVIOR_ATTACK && found) {
                    result->newBehavior = DM1_BEHAVIOR_APPROACH;
                    result->stopAttacking = 1;
                }
            }
            return 1;
        }

        result->actionKind = DM1_ACTION_NONE;
        return 1;
    }

    /* =======================================================
     * Source: F0209 aspect update events C32-C36
     * Check visibility, possibly transition to attack/approach.
     * ======================================================= */
    if (eventType < DM1_EVENT_UPDATE_BEHAVIOR_GROUP) {
        if (ctx->distanceToVisibleParty > 0) {
            if (behavior != DM1_BEHAVIOR_ATTACK &&
                behavior != DM1_BEHAVIOR_FLEE) {
                /* Adjacent → attack */
                /* GROUP.C F0209:2055-2059, MEDIA720 (I34). */
                if (ctx->creatureInfo.attackTicks != 255 &&
                    manhattan(ctx->partyMapX, ctx->partyMapY,
                              ctx->currentGroupMapX, ctx->currentGroupMapY) <= 1) {
                    result->newBehavior = DM1_BEHAVIOR_ATTACK;
                    result->actionKind = DM1_ACTION_ATTACK;
                    activeGroup->targetMapX = ctx->partyMapX;
                    activeGroup->targetMapY = ctx->partyMapY;
                    return 1;
                }
                /* Wander → approach */
                if (behavior == DM1_BEHAVIOR_WANDER) {
                    result->newBehavior = DM1_BEHAVIOR_APPROACH;
                    activeGroup->targetMapX = ctx->partyMapX;
                    activeGroup->targetMapY = ctx->partyMapY;
                    result->actionKind = DM1_ACTION_NONE;
                    result->nextEventType = DM1_EVENT_UPDATE_BEHAVIOR_GROUP;
                    /* GROUP.C T0209054 then T0209136: the approach
                     * increment precedes addition of incoming C.Ticks. */
                    result->nextEventDelayTicks = 1 + ctx->eventTicks;
                    return 1;
                }
            }
            activeGroup->targetMapX = ctx->partyMapX;
            activeGroup->targetMapY = ctx->partyMapY;
        }
        /* Schedule next aspect update */
        result->actionKind = DM1_ACTION_NONE;
        result->nextEventType = eventType + 5; /* aspect → behavior event */
        /* GROUP.C F0209 T0209136: behavior time adds C.Ticks, including
         * zero. F0179 owns a separate aspect deadline for F0208. */
        result->nextEventDelayTicks = ctx->eventTicks;
        return 1;
    }

    /* =======================================================
     * Source: F0209 main behavior dispatch (event C37)
     *
     * This is the core AI decision loop.
     * ======================================================= */
    /* F0401 cannot frighten the fear15 Archenemy; preserve its separate
     * legacy special-movement path rather than inventing a Chaos FLEE move. */
    if (behavior == DM1_BEHAVIOR_FLEE && !ctx->isArchenemy &&
        eventType >= DM1_EVENT_UPDATE_BEHAVIOR_GROUP &&
        eventType <= DM1_EVENT_UPDATE_BEHAVIOR_CREATURE_3)
        return plan_flee_f0209(ctx, activeGroup, rng, result, movementObserver);

    if (eventType == DM1_EVENT_UPDATE_BEHAVIOR_GROUP) {

        /* WANDER behavior (source: F0209 behavior == C0) */
        if (behavior == DM1_BEHAVIOR_WANDER ||
            behavior == DM1_BEHAVIOR_USELESS2 ||
            behavior == DM1_BEHAVIOR_USELESS3) {

            if (ctx->distanceToVisibleParty > 0) {
                /* Can see party */
                F0814_DM1_GROUP_ShouldAttack_Compat(ctx, &shouldAttack);
                if (shouldAttack) {
                    /* In range — switch to attack */
                    result->newBehavior = DM1_BEHAVIOR_ATTACK;
                    result->actionKind = DM1_ACTION_ATTACK;
                    result->deleteEvents = 1;
                    activeGroup->targetMapX = ctx->partyMapX;
                    activeGroup->targetMapY = ctx->partyMapY;

                    /* Source: F0209 T0209044 — set direction and schedule
                     * per-creature attack events */
                    result->newDirectionForGroup =
                        ctx->currentGroupPrimaryDirToParty;
                    result->nextEventType =
                        DM1_EVENT_UPDATE_BEHAVIOR_CREATURE_0;
                    result->nextEventDelayTicks = 1;
                    return 1;
                }
                /* Visible but not in range → approach */
                result->newBehavior = DM1_BEHAVIOR_APPROACH;
                activeGroup->targetMapX = ctx->partyMapX;
                activeGroup->targetMapY = ctx->partyMapY;
                result->actionKind = DM1_ACTION_NONE;
                result->nextEventType = DM1_EVENT_UPDATE_BEHAVIOR_GROUP;
                result->nextEventDelayTicks = 1;
                return 1;
            }

            /* Can't see party — try smell */
            smellDirOrd = ctx->smelledPartyDirectionOrdinal;
            if (smellDirOrd <= 0) {
                F0819_DM1_GROUP_GetSmelledPartyDirOrdinal_Compat(
                    ctx, &smellDirOrd);
            }
            if (smellDirOrd > 0) {
                /* Follow scent */
                int primaryDir = smellDirOrd - 1; /* ordinal to index */
                dm1_group_pick_movement_observer(
                    ctx, primaryDir,
                    ctx->smelledPartyDirectionOrdinal > 0
                        ? ctx->smelledPartySecondaryDirection
                        : ctx->currentGroupSecondaryDirToParty,
                    0, rng, &dir, movementObserver);
                if (dir >= 0) {
                    int halfMove = ctx->movementTicks >> 1;
                    int delay = halfMove - ctx->ticksSinceLastMove;
                    if (delay <= 0) {
                        /* Move immediately */
                        result->actionKind = DM1_ACTION_MOVE;
                        result->moveDirection = dir;
                        result->moveDestMapX =
                            ctx->currentGroupMapX + g_dx[dir];
                        result->moveDestMapY =
                            ctx->currentGroupMapY + g_dy[dir];
                        apply_archenemy_double_move_f0204(ctx, result, movementObserver);
                    } else {
                        /* Delay the move */
                        result->actionKind = DM1_ACTION_NONE;
                    }
                    result->newDirectionForGroup = dir;
                    result->nextEventType = DM1_EVENT_UPDATE_BEHAVIOR_GROUP;
                    result->nextEventDelayTicks = max_val(1,
                        F0732_COMBAT_RngRandom_Compat(rng, 4) +
                        ctx->movementTicks - 1);
                    return 1;
                }
            }

            /* GROUP.C F0209:2153: nonzero M005_RANDOM(2) admits movement.
             * Inverting this bit preserves probability but breaks replay. */
            if (F0732_COMBAT_RngRandom_Compat(rng, 2) != 0) {
                int startDir = F0732_COMBAT_RngRandom_Compat(rng, 4);
                int refDir = startDir;
                int bw, bd, bp, bg;

                do {
                    int destX = ctx->currentGroupMapX + g_dx[startDir];
                    int destY = ctx->currentGroupMapY + g_dy[startDir];
                    if ((destX != activeGroup->priorMapX ||
                         destY != activeGroup->priorMapY ||
                         F0732_COMBAT_RngRandom_Compat(rng, 4) == 0) &&
                        dm1_group_movement_possible_observer(
                            ctx, startDir, 0, &bw, &bd, &bp, &bg, movementObserver)) {
                        int halfMove = ctx->movementTicks >> 1;
                        int delay = halfMove - ctx->ticksSinceLastMove;
                        if (delay <= 0) {
                            result->actionKind = DM1_ACTION_MOVE;
                            result->moveDirection = startDir;
                            result->moveDestMapX = destX;
                            result->moveDestMapY = destY;
                            apply_archenemy_double_move_f0204(ctx, result, movementObserver);
                        } else {
                            result->actionKind = DM1_ACTION_NONE;
                        }
                        result->newDirectionForGroup = startDir;
                        break;
                    }
                    startDir = next_dir(startDir);
                } while (startDir != refDir);
            }

            /* GROUP.C F0209:2217-2222: with no completed move, draw
             * the look-around gate before testing smell distance. A second
             * sample selects facing only when the last-move time permits it.
             * This branch handles C37, not the negative reaction events. */
            if (result->actionKind == DM1_ACTION_NONE &&
                (F0732_COMBAT_RngRandom_Compat(rng, 4) == 0 ||
                 ctx->distanceToVisibleParty <=
                     DM1_SMELL_RANGE(ctx->creatureInfo.ranges))) {
                if (ctx->ticksSinceLastMove >= 0) {
                    result->newDirectionForGroup =
                        F0732_COMBAT_RngRandom_Compat(rng, 4);
                    result->setDirectionOnly = 1;
                }
            }
            result->newBehavior = DM1_BEHAVIOR_WANDER;
            result->nextEventType = DM1_EVENT_UPDATE_BEHAVIOR_GROUP;
            result->nextEventDelayTicks = max_val(1,
                F0732_COMBAT_RngRandom_Compat(rng, 4) +
                ctx->movementTicks - 1);
            return 1;
        }

        /* APPROACH behavior (source: F0209 behavior == C7) */
        if (behavior == DM1_BEHAVIOR_APPROACH) {
            if (ctx->distanceToVisibleParty > 0) {
                /* Can see party */
                F0814_DM1_GROUP_ShouldAttack_Compat(ctx, &shouldAttack);
                if (shouldAttack) {
                    result->newBehavior = DM1_BEHAVIOR_ATTACK;
                    result->actionKind = DM1_ACTION_ATTACK;
                    result->deleteEvents = 1;
                    activeGroup->targetMapX = ctx->partyMapX;
                    activeGroup->targetMapY = ctx->partyMapY;
                    result->newDirectionForGroup =
                        ctx->currentGroupPrimaryDirToParty;
                    result->nextEventType =
                        DM1_EVENT_UPDATE_BEHAVIOR_CREATURE_0;
                    result->nextEventDelayTicks = 1;
                    return 1;
                }

                /* Run toward party (half movement ticks = faster)
                 * Source: F0209 T0209081_RunTowardParty */
                activeGroup->targetMapX = ctx->partyMapX;
                activeGroup->targetMapY = ctx->partyMapY;
                int runTicks = (ctx->movementTicks + 1) >> 1;

                /* GROUP.C F0209:2243-2262: T0209081 falls through to
                 * T0209084 and calls F0228 again, even though F0209 already
                 * computed party directions before dispatch. */
                int targetDirection, targetSecondary;
                if (!(ctx->theronRules ? DM1_TheronGroupGetDirections_Compat
            : F0228_DM1_GROUP_GetDirectionsWhereDestinationIsVisibleFromSource_Compat)(
                        ctx->currentGroupMapX, ctx->currentGroupMapY,
                        activeGroup->targetMapX, activeGroup->targetMapY,
                        rng, &targetDirection, &targetSecondary)) return 0;
                dm1_group_pick_movement_observer(
                    ctx, targetDirection, targetSecondary,
                    1, rng, &dir, movementObserver);
                if (dir >= 0) {
                    int halfMove = runTicks >> 1;
                    int delay = halfMove - ctx->ticksSinceLastMove;
                    if (delay <= 0) {
                        result->actionKind = DM1_ACTION_MOVE;
                        result->moveDirection = dir;
                        result->moveDestMapX =
                            ctx->currentGroupMapX + g_dx[dir];
                        result->moveDestMapY =
                            ctx->currentGroupMapY + g_dy[dir];
                        apply_archenemy_double_move_f0204(ctx, result, movementObserver);
                    }
                }
            } else {
                /* Can't see party — walk toward last known position
                 * Source: F0209 T0209082_WalkTowardTarget */
                if (ctx->currentGroupMapX == activeGroup->targetMapX &&
                    ctx->currentGroupMapY == activeGroup->targetMapY) {
                    /* Reached target, party not there — back to wander */
                    result->newBehavior = DM1_BEHAVIOR_WANDER;
                    result->startWandering = 1;
                    result->newDirectionForGroup =
                        F0732_COMBAT_RngRandom_Compat(rng, 4);
                } else {
                    /* GROUP.C F0209:2250-2262, T0209082/T0209084:
                     * F0228 targets the stored position and consumes the
                     * source cardinal/diagonal direction RNG. */
                    int tgtDir, tgtSec;
                    if (!(ctx->theronRules ? DM1_TheronGroupGetDirections_Compat
            : F0228_DM1_GROUP_GetDirectionsWhereDestinationIsVisibleFromSource_Compat)(
                            ctx->currentGroupMapX, ctx->currentGroupMapY,
                            activeGroup->targetMapX, activeGroup->targetMapY,
                            rng, &tgtDir, &tgtSec)) return 0;
                    dm1_group_pick_movement_observer(
                        ctx, tgtDir, tgtSec, 1, rng, &dir, movementObserver);
                    if (dir >= 0) {
                        int halfMove = ctx->movementTicks >> 1;
                        int delay = halfMove - ctx->ticksSinceLastMove;
                        if (delay <= 0) {
                            result->actionKind = DM1_ACTION_MOVE;
                            result->moveDirection = dir;
                            result->moveDestMapX =
                                ctx->currentGroupMapX + g_dx[dir];
                            result->moveDestMapY =
                                ctx->currentGroupMapY + g_dy[dir];
                            apply_archenemy_double_move_f0204(ctx, result, movementObserver);
                        }
                    }
                }
            }

            if (!result->startWandering && result->newBehavior == 0 &&
                result->actionKind != DM1_ACTION_ATTACK)
                result->newBehavior = DM1_BEHAVIOR_APPROACH;
            result->nextEventType = DM1_EVENT_UPDATE_BEHAVIOR_GROUP;
            result->nextEventDelayTicks = max_val(1,
                F0732_COMBAT_RngRandom_Compat(rng, 4) +
                ctx->movementTicks - 1);
            return 1;
        }

        /* FLEE behavior (source: F0209 behavior == C5)
         * Handled in per-creature events, but group tick also processes */
        if (behavior == DM1_BEHAVIOR_FLEE) {
            F0820_DM1_GROUP_GetFleeDirection_Compat(ctx, &fleeP, &fleeS);
            /* Speed boost: movementTicks -= (movementTicks >> 2)
             * Source: F0209 T0209094: L0461 -= (L0461 >> 2) */
            int fleeTicks = ctx->movementTicks -
                            (ctx->movementTicks >> 2);

            if (ctx->distanceToVisibleParty > 0) {
                activeGroup->targetMapX = ctx->partyMapX;
                activeGroup->targetMapY = ctx->partyMapY;
            } else {
                if (activeGroup->delayFleeingFromTarget > 0) {
                    activeGroup->delayFleeingFromTarget--;
                } else {
                    /* No longer afraid — back to wander */
                    result->newBehavior = DM1_BEHAVIOR_WANDER;
                    result->startWandering = 1;
                    result->nextEventType = DM1_EVENT_UPDATE_BEHAVIOR_GROUP;
                    result->nextEventDelayTicks = max_val(1, fleeTicks);
                    return 1;
                }
            }

            /* Flee: move opposite direction */
            dm1_group_pick_movement_observer(
                ctx, fleeP, fleeS, 1, rng, &dir, movementObserver);
            if (dir >= 0) {
                result->actionKind = DM1_ACTION_FLEE_MOVE;
                result->moveDirection = dir;
                result->moveDestMapX = ctx->currentGroupMapX + g_dx[dir];
                result->moveDestMapY = ctx->currentGroupMapY + g_dy[dir];
                apply_archenemy_double_move_f0204(ctx, result, movementObserver);
            }

            result->newBehavior = DM1_BEHAVIOR_FLEE;
            result->nextEventType = DM1_EVENT_UPDATE_BEHAVIOR_GROUP;
            result->nextEventDelayTicks = max_val(1, fleeTicks);
            return 1;
        }

        /* Default for unhandled behavior */
        result->actionKind = DM1_ACTION_NONE;
        result->nextEventType = DM1_EVENT_UPDATE_BEHAVIOR_GROUP;
        result->nextEventDelayTicks = max_val(1, ctx->movementTicks);
        return 1;
    }

    /* =======================================================
     * Source: F0209 per-creature attack events C38-C41
     *
     * When in ATTACK behavior, each creature gets individual
     * attack/move decisions.
     * ======================================================= */
    if (eventType >= DM1_EVENT_UPDATE_BEHAVIOR_CREATURE_0 &&
        eventType <= DM1_EVENT_UPDATE_BEHAVIOR_CREATURE_3) {

        int creatureIndex = eventType - DM1_EVENT_UPDATE_BEHAVIOR_CREATURE_0;

        /* FLEE override: if group switched to flee, stop attacking */
        if (behavior == DM1_BEHAVIOR_FLEE) {
            if (ctx->creatureCount > 0) {
                result->stopAttacking = 1;
            }
            /* Process as flee */
            F0820_DM1_GROUP_GetFleeDirection_Compat(ctx, &fleeP, &fleeS);
            dm1_group_pick_movement_observer(
                ctx, fleeP, fleeS, 1, rng, &dir, movementObserver);
            if (dir >= 0) {
                result->actionKind = DM1_ACTION_FLEE_MOVE;
                result->moveDirection = dir;
                result->moveDestMapX = ctx->currentGroupMapX + g_dx[dir];
                result->moveDestMapY = ctx->currentGroupMapY + g_dy[dir];
                apply_archenemy_double_move_f0204(ctx, result, movementObserver);
            }
            result->newBehavior = DM1_BEHAVIOR_FLEE;
            int fleeTicks = ctx->movementTicks - (ctx->movementTicks >> 2);
            result->nextEventType = DM1_EVENT_UPDATE_BEHAVIOR_GROUP;
            result->nextEventDelayTicks = max_val(1, fleeTicks);
            return 1;
        }

        /* Already attacking — check if creature is still in attack state */
        if (activeGroup->aspect[creatureIndex] & 0x80) {
            /* Currently marked as attacking → schedule next attack tick */
            result->actionKind = DM1_ACTION_NONE;
            result->nextEventType = eventType;
            result->nextEventDelayTicks = ctx->creatureInfo.attackTicks +
                F0732_COMBAT_RngRandom_Compat(rng, 4) - 1;
            if (result->nextEventDelayTicks < 1)
                result->nextEventDelayTicks = 1;
            return 1;
        }

        /* Not currently attacking — try to attack */
        if (creatureIndex > ctx->creatureCount) {
            /* Invalid creature index */
            result->actionKind = DM1_ACTION_NONE;
            return 1;
        }

        /* Check visibility and range for this creature */
        if (ctx->distanceToVisibleParty > 0) {
            activeGroup->targetMapX = ctx->partyMapX;
            activeGroup->targetMapY = ctx->partyMapY;

            int attackRange = DM1_ATTACK_RANGE(ctx->creatureInfo.ranges);
            int distX = ctx->currentGroupMapX - ctx->partyMapX;
            if (distX < 0) distX = -distX;
            int distY = ctx->currentGroupMapY - ctx->partyMapY;
            if (distY < 0) distY = -distY;

            /* In range and on same row/column */
            if (ctx->distanceToVisibleParty <= attackRange &&
                (distX == 0 || distY == 0)) {

                /* Random attack probability — ReDMCSB F0209:
                 * Longer range creatures are more likely to attack.
                 * Condition: random(16) + 1 >= range means attack.
                 * So range 1 (melee) always attacks, range 15 rarely. */
                int roll = F0732_COMBAT_RngRandom_Compat(rng, 16) + 1;
                if (roll >= attackRange) {
                    if (resolve_quarter_square_melee_cell_adjustment(
                            ctx, activeGroup, creatureIndex, rng, result)) {
                        return 1;
                    }

                    return F0810d_DM1_GROUP_PlanCreatureAttack_Compat(
                        ctx, activeGroup, creatureIndex, rng, result);
                }
            }

            /* Not in attack range — switch to approach */
            result->newBehavior = DM1_BEHAVIOR_APPROACH;
            if (ctx->creatureCount > 0) {
                result->stopAttacking = 1;
            }
            result->actionKind = DM1_ACTION_NONE;
            result->nextEventType = DM1_EVENT_UPDATE_BEHAVIOR_GROUP;
            result->nextEventDelayTicks = 1;
            return 1;
        }

        /* Can't see party — switch to approach toward last known pos */
        result->newBehavior = DM1_BEHAVIOR_APPROACH;
        if (ctx->creatureCount > 0) {
            result->stopAttacking = 1;
        }
        result->actionKind = DM1_ACTION_NONE;
        result->nextEventType = DM1_EVENT_UPDATE_BEHAVIOR_GROUP;
        result->nextEventDelayTicks = 1;
        return 1;
    }

    /* Unhandled event type */
    result->actionKind = DM1_ACTION_NONE;
    result->nextEventType = DM1_EVENT_UPDATE_BEHAVIOR_GROUP;
    result->nextEventDelayTicks = max_val(1, ctx->movementTicks);
    return 1;
}

int F0810_DM1_GROUP_DispatchBehavior_Compat(
    const struct DM1GroupBehaviorContext_Compat* ctx,
    struct DM1ActiveGroup_Compat* activeGroup,
    struct RngState_Compat* rng,
    struct DM1BehaviorResult_Compat* result)
{
    return F0810_DM1_GROUP_DispatchBehaviorWithMovementObserver_Compat(ctx, activeGroup, rng, result, NULL);
}

int F0810b_DM1_GROUP_PlanReactionApply_Compat(
    const struct DM1BehaviorResult_Compat* behavior,
    const struct DM1ActiveGroup_Compat* activeGroup,
    int groupIndex,
    int creatureType,
    int eventMapIndex,
    int eventMapX,
    int eventMapY,
    int groupCells,
    int aiStateWander,
    int aiStateAttack,
    int aiStateApproach,
    int aiStateFlee,
    uint32_t currentTick,
    struct DM1BehaviorReactionApplyPlan_Compat* out)
{
    if (!behavior || !activeGroup || !out) return 0;
    memset(out, 0, sizeof(*out));

    /* ReDMCSB GROUP.C F0209 writes the ACTIVE_GROUP target/current fields
     * and schedules the next C29-C41 event after resolving the behavior
     * branch.  Firestaff keeps the live writes in M10, but the writeback
     * shape is still a DM1 F0209 decision. */
    switch (behavior->newBehavior) {
    case DM1_BEHAVIOR_ATTACK:
        out->newAiStateKind = aiStateAttack;
        break;
    case DM1_BEHAVIOR_APPROACH:
        out->newAiStateKind = aiStateApproach;
        break;
    case DM1_BEHAVIOR_FLEE:
        out->newAiStateKind = aiStateFlee;
        break;
    case DM1_BEHAVIOR_WANDER:
    default:
        out->newAiStateKind = aiStateWander;
        break;
    }

    out->valid = 1;
    out->groupMapIndex = eventMapIndex;
    out->groupMapX = eventMapX;
    out->groupMapY = eventMapY;
    out->groupCells = groupCells;
    out->lastSeenPartyMapX = activeGroup->targetMapX;
    out->lastSeenPartyMapY = activeGroup->targetMapY;
    out->lastSeenPartyTick = (int)currentTick;
    out->groupBehavior = behavior->newBehavior & 0xFF;

    /* GROUP.C F0209 T0209136 permits a behavior deadline of now when
     * EVENT.C.Ticks is zero. A missing event is represented by type zero. */
    if (behavior->nextEventDelayTicks >= 0 && behavior->nextEventType > 0) {
        out->shouldScheduleNextEvent = 1;
        out->nextEventFireAtTick =
            currentTick + (uint32_t)behavior->nextEventDelayTicks;
        out->nextEventMapIndex = eventMapIndex;
        out->nextEventMapX = eventMapX;
        out->nextEventMapY = eventMapY;
        out->nextEventGroupIndex = groupIndex;
        out->nextEventCreatureType = creatureType;
        out->nextEventType = behavior->nextEventType;
    }

    return 1;
}

int F0810c_DM1_GROUP_PlanReactionSchedule_Compat(
    const struct DM1BehaviorResult_Compat* behavior,
    int groupIndex,
    int creatureType,
    int mapIndex,
    int mapX,
    int mapY,
    uint32_t currentTick,
    struct DM1BehaviorReactionSchedulePlan_Compat* out)
{
    if (!behavior || !out) return 0;
    memset(out, 0, sizeof(*out));

    /* ReDMCSB GROUP.C F0209 CM1/CM2/CM3 reaction creation resolves to a
     * concrete C29-C31 event plus delay.  Callers own the host timeline
     * insertion; DM1 owns whether there is a source reaction to insert. */
    if (behavior->nextEventDelayTicks <= 0 || behavior->nextEventType <= 0) {
        return 1;
    }

    out->shouldSchedule = 1;
    out->fireAtTick = currentTick + (uint32_t)behavior->nextEventDelayTicks;
    out->mapIndex = mapIndex;
    out->mapX = mapX;
    out->mapY = mapY;
    out->groupIndex = groupIndex;
    out->creatureType = creatureType;
    out->eventType = behavior->nextEventType;
    return 1;
}
