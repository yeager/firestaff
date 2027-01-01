#include "dm1_v1_pc34_program_identity.h"
#include "dm1_v1_melee_action_f0402_pc34_compat.h"

#include <limits.h>
#include <string.h>

#include "dm1_v1_action_xp_graphic560_pc34_compat.h"
#include "dm1_v1_champion_needs_pc34_compat.h"
#include "memory_champion_stamina_adjusted_pc34_compat.h"
#include "dm1_v1_creature_ai_behavior_pc34_compat.h"
#include "dm1_v1_skill_experience_pc34_compat.h"
#include "firestaff/dm1/v1/G0492_pc34_compat.h"
#include "firestaff/dm1/v1/G0493_pc34_compat.h"

/* Exact PC34 graphics/program pairing. No broader F0216 policy bucket:
 * that bucket also contains Amiga3.6, whose compiler order is not this proof. */
int dm1_v1_melee_source_program_admitted_pc34(const char* graphicsMd5)
{
    return dm1_v1_pc34_program(graphicsMd5);
}

int dm1_v1_melee_f0190_fear_for_source_pc34(
    const struct DM1GroupBehaviorContext_Compat* context, int rawCountMinusOne,
    struct RngState_Compat* rng, int* shouldFlee, int* fleeDelay)
{
    int fear, adjusted;
    if (!context || !rng || !shouldFlee || !fleeDelay ||
        rawCountMinusOne < 1 || rawCountMinusOne > 3) return 0;
    *shouldFlee = *fleeDelay = 0;
    fear = DM1_FEAR_RESISTANCE(context->creatureInfo.properties);
    if (fear == DM1_IMMUNE_TO_FEAR) return 1;
    /* GROUP.C F0190:883-889: the compound assignment updates the same
     * local later used by the delay modulus, not just the gate threshold. */
    adjusted = fear + rawCountMinusOne - 1;
    if (adjusted < F0732_COMBAT_RngRandom_Compat(rng, 16)) {
        *shouldFlee = 1;
        *fleeDelay = F0732_COMBAT_RngRandom_Compat(rng,
            100 - (adjusted << 2)) + 20;
    }
    return 1;
}

enum {
    DM1_MELEE_CREATURE_ATTR_NON_MATERIAL_PC34 = 0x0040
};

static int dm1_v1_group_creature_cell_f0190_pc34(
    const struct DungeonGroup_Compat* group,
    int creatureIndex) {
    if (!group) return EXPLOSION_CELL_CENTERED;
    if (group->cells == 0xFFu) return EXPLOSION_CELL_CENTERED;
    return (group->cells >> (creatureIndex << 1)) & 0x03;
}

static const unsigned char s_dm1_f0177_ordered_cells_pc34[8][4] = {
    { 0, 1, 3, 2 },
    { 1, 0, 2, 3 },
    { 1, 2, 0, 3 },
    { 2, 1, 3, 0 },
    { 3, 2, 0, 1 },
    { 2, 3, 1, 0 },
    { 0, 3, 1, 2 },
    { 3, 0, 2, 1 }
};

static int dm1_v1_f0176_creature_occupies_cell_pc34(
    const DM1_MeleeF0177TargetCreatureInputPc34* in,
    int creatureIndex,
    int cell) {
    int creatureCell;
    int queryCell;
    if (!in) return 0;
    if (creatureIndex < 0 || creatureIndex > in->groupCount ||
        creatureIndex >= 4) {
        return 0;
    }
    if (in->creatureHealth[creatureIndex] <= 0) return 0;
    creatureCell = (in->groupCells >> (creatureIndex << 1)) & 0x03;
    queryCell = cell & 3;
    if ((in->creatureSize & 3) == DM1_CREATURE_SIZE_HALF_SQUARE) {
        if (((in->groupDirection & 1) == (queryCell & 1))) {
            queryCell = (queryCell + 3) & 3;
        }
        return creatureCell == queryCell ||
               creatureCell == ((queryCell + 1) & 3);
    }
    return creatureCell == queryCell;
}

int dm1_v1_melee_action_tick_plan_f0402_pc34(
    const DM1_MeleeActionTickInputPc34* in,
    DM1_MeleeActionTickPlanPc34* out) {
    if (!out) return 0;
    memset(out, 0, sizeof(*out));
    if (!in) return 0;
    if (!in->championPresent) return 0;
    if (in->championIndex < 0 || in->championIndex >= CHAMPION_MAX_PARTY) {
        return 0;
    }
    if (in->actionIndex < 0 ||
        in->actionIndex >= DM1_GRAPHIC560_ACTION_COUNT) {
        return 0;
    }
    if (!dm1_v1_action_is_melee_contact_f0407_pc34(in->actionIndex)) {
        return 0;
    }

    /* ReDMCSB: MENU.C F0407 lines 1266-1269 computes the target square from
     * the acting champion direction, then lines 1331-1334 dispatch F0402.
     * M10 still resolves F0177/F0231; this receipt keeps M11 from assembling
     * the source-shaped CMD_ATTACK transport inline. */
    out->valid = 1;
    out->command = CMD_ATTACK;
    out->commandArg1 = (unsigned char)in->championIndex;
    out->commandArg2 = CMD_ATTACK_TARGET_AUTO_GROUP_PC34;
    out->reserved = CMD_ATTACK_CREATURE_AUTO_PC34;
    out->targetDirection = in->championDirection & 3;
    out->hasTargetDirection = 1;
    out->reserved2 = CMD_ATTACK_RESERVED2_ACTION_INDEX_VALID |
                     (unsigned int)(in->actionIndex &
                                    CMD_ATTACK_RESERVED2_ACTION_INDEX_MASK) |
                     CMD_ATTACK_RESERVED2_TARGET_DIRECTION_VALID |
                     (((unsigned int)out->targetDirection
                       << CMD_ATTACK_RESERVED2_TARGET_DIRECTION_SHIFT) &
                      CMD_ATTACK_RESERVED2_TARGET_DIRECTION_MASK);
    return 1;
}

int dm1_v1_melee_damage_emission_plan_f0231_pc34(
    const DM1_MeleeDamageEmissionInputPc34* in,
    DM1_MeleeDamageEmissionPlanPc34* out) {
    if (!out) return 0;
    memset(out, 0, sizeof(*out));
    if (!in) return 0;

    /* ReDMCSB: MENU.C F0402 lines 1053-1056 treats F0231 as performed once a
     * target creature exists.  PROJEXPL.C F0231 lines 1514-1517 then may
     * return zero damage; only positive G0513 damage is rendered as feedback. */
    out->valid = 1;
    out->damage = in->damage;
    out->performed = in->combatOutcome != COMBAT_OUTCOME_INVALID;
    out->showDamageFeedback = in->damage > 0;
    return 1;
}

int dm1_v1_melee_runtime_outcome_plan_f0407_f0231_pc34(
    const DM1_MeleeRuntimeOutcomeInputPc34* in,
    DM1_MeleeRuntimeOutcomePlanPc34* out) {
    DM1_MeleeDamageEmissionInputPc34 damageIn;
    DM1_MeleeDamageEmissionPlanPc34 damagePlan;
    int ticks;
    if (!out) return 0;
    memset(out, 0, sizeof(*out));
    if (!in) return 0;
    if (in->actionIndex < 0 ||
        in->actionIndex >= DM1_GRAPHIC560_ACTION_COUNT) {
        return 0;
    }
    if (!dm1_v1_action_is_melee_contact_f0407_pc34(in->actionIndex)) {
        return 0;
    }

    ticks = in->defaultDisabledTicks;
    if (ticks < 0) ticks = 0;
    if (ticks > 255) ticks = 255;

    memset(&damageIn, 0, sizeof(damageIn));
    damageIn.damage = in->observedAttackDamage;
    damageIn.combatOutcome = in->combatOutcome;
    if (!dm1_v1_melee_damage_emission_plan_f0231_pc34(
            &damageIn, &damagePlan) ||
        !damagePlan.valid) {
        return 0;
    }

    out->valid = 1;
    out->performed = damagePlan.performed ||
                     in->closedDoorBranchPerformed ||
                     in->directParryEmptyFront;
    out->showDamageFeedback = damagePlan.showDamageFeedback;
    out->damage = damagePlan.damage;

    /* ReDMCSB: MENU.C F0407 lines 1308-1342 treat the closed-door
     * BASH/HACK/BERZERK/KICK/SWING/CHOP branch as performed before F0402 and
     * override ActionDisabledTicks to 6.  Other failed F0402 melee actions
     * enter the halved XP/tick tail at lines 1331-1337. */
    if (in->closedDoorBranchPerformed && in->closedDoorDisabledTicks > 0) {
        ticks = in->closedDoorDisabledTicks;
        if (ticks > 255) ticks = 255;
    }
    out->disabledTicks = ticks;
    out->meleeFailureTail = !out->performed;
    return 1;
}

int dm1_v1_melee_kill_notify_plan_f0231_pc34(
    const DM1_MeleeKillNotifyInputPc34* in,
    DM1_MeleeKillNotifyPlanPc34* out) {
    if (!out) return 0;
    memset(out, 0, sizeof(*out));
    if (!in) return 0;

    /* ReDMCSB: PROJEXPL.C F0231 lines 1531-1536 already performs the
     * source XP/stamina side effects before any UI kill notification reaches
     * M11. There is no second health-based kill bonus: this notification
     * must remain presentation-only, including a living active champion. */
    out->valid = 1;
    out->shouldLogDefeated = 1;
    out->creatureType = in->creatureType;
    if (in->activeChampionIndex < 0 ||
        in->activeChampionIndex >= CHAMPION_MAX_PARTY ||
        !in->activeChampionPresent) {
        return 1;
    }

    out->championIndex = in->activeChampionIndex;
    return 1;
}

int dm1_v1_melee_reach_gate_plan_f0402_pc34(
    const DM1_MeleeReachGateInputPc34* in,
    DM1_MeleeReachGatePlanPc34* out) {
    int i;
    int relativeCell;
    int blockingCell = -1;
    int count;
    if (!out) return 0;
    memset(out, 0, sizeof(*out));
    out->blockingChampionIndex = -1;
    out->blockingCell = -1;
    out->combatOutcome = COMBAT_OUTCOME_INVALID;
    if (!in) return 0;
    if (in->championIndex < 0 || in->championIndex >= CHAMPION_MAX_PARTY) {
        return 0;
    }

    out->valid = 1;
    if (!in->championPresent || in->championCurrentHealth <= 0) {
        return 1;
    }

    relativeCell = ((in->championCell & 3) + 4 - (in->targetDirection & 3)) & 3;
    out->relativeCell = relativeCell;
    out->sourceFixedBackRowGate = 1;
    if (relativeCell == 2) {
        blockingCell = ((in->championCell & 3) + 3) & 3;
    } else if (relativeCell == 3) {
        blockingCell = ((in->championCell & 3) + 1) & 3;
    } else {
        return 1;
    }
    out->blockingCell = blockingCell;

    /* ReDMCSB: MENU.C F0402 lines 1031-1041 (MEDIA240+ / PC34) fixes the
     * old back-row reach bug by checking only relative cells 2 and 3, then
     * testing the corresponding front cell before F0231. */
    out->scannedFrontCell = 1;
    count = in->partyChampionCount;
    if (count < 0 || count > CHAMPION_MAX_PARTY) count = CHAMPION_MAX_PARTY;
    for (i = 0; i < count; ++i) {
        if (i == in->championIndex) continue;
        if (in->otherChampionPresent[i] &&
            in->otherChampionCurrentHealth[i] > 0 &&
            ((in->otherChampionCell[i] & 3) == blockingCell)) {
            out->blocked = 1;
            out->blockingChampionIndex = i;
            out->damage = 0;
            out->combatOutcome = COMBAT_OUTCOME_INVALID;
            return 1;
        }
    }
    return 1;
}

int dm1_v1_melee_weapon_profile_plan_f0402_f0231_pc34(
    const DM1_MeleeWeaponProfileInputPc34* in,
    DM1_MeleeWeaponProfilePlanPc34* out) {
    int actionIndex;
    int hitProbability;
    int damageFactor;
    if (!out) return 0;
    memset(out, 0, sizeof(*out));
    if (!in) return 0;

    actionIndex = in->actionIndex;
    hitProbability = dm1_v1_graphic560_action_hit_probability_get_pc34(
        actionIndex);
    damageFactor = dm1_v1_graphic560_action_damage_factor_get_pc34(
        actionIndex);
    if (hitProbability < 0 || damageFactor < 0) {
        actionIndex = CMD_ATTACK_DEFAULT_ACTION_INDEX_PC34;
        hitProbability = dm1_v1_graphic560_action_hit_probability_get_pc34(
            actionIndex);
        damageFactor = dm1_v1_graphic560_action_damage_factor_get_pc34(
            actionIndex);
    }
    if (hitProbability < 0 || damageFactor < 0) {
        return 0;
    }

    out->valid = 1;
    out->normalizedActionIndex = actionIndex;
    out->hitProbability = hitProbability;
    out->damageFactor = damageFactor;
    if (in->weaponType == COMBAT_ICON_VORPAL_BLADE ||
        actionIndex == DM1_ACTION_DISRUPT) {
        hitProbability |= 0x8000;
        out->hitNonMaterialFlagSet = 1;
    }

    /* ReDMCSB: MENU.C F0402 lines 1045-1056 reads G0493 hit probability
     * and G0492 damage factor, sets MASK0x8000_HIT_NON_MATERIAL_CREATURES
     * for Vorpal Blade or DISRUPT, then calls PROJEXPL.C F0231 with those
     * action parameters. */
    out->weaponProfile.weaponType = in->weaponType;
    out->weaponProfile.weaponClass = in->weaponClass;
    out->weaponProfile.weaponStrength = in->weaponStrength;
    out->weaponProfile.kineticEnergy = in->kineticEnergy;
    out->weaponProfile.hitProbability = hitProbability;
    out->weaponProfile.damageFactor = damageFactor;
    out->weaponProfile.skillIndex = in->actionSkillIndex;
    out->weaponProfile.attributes = in->weaponAttributes;
    return 1;
}

int dm1_v1_melee_side_effect_plan_f0231_pc34(
    const DM1_MeleeF0231SideEffectInputPc34* in,
    DM1_MeleeF0231SideEffectPlanPc34* out) {
    int16_t stamina;
    int pendingDamage;
    int randomValue;
    if (!out) return 0;
    memset(out, 0, sizeof(*out));
    if (!in) return 0;
    if (in->championIndex < 0 || in->championIndex >= CHAMPION_MAX_PARTY) {
        return 0;
    }

    out->valid = 1;
    out->shouldWriteChampionState = 1;
    out->championIndex = in->championIndex;
    out->currentStaminaAfter = in->currentStamina;
    out->currentHealthAfter = in->currentHealth;
    if (in->damageApplied > 0) {
        int creatureExperience = (in->creatureProperties >> 8) & 0x000F;
        out->shouldAwardXp = in->actionSkillIndex >= 0;
        out->xpChampionIndex = in->championIndex;
        out->skillIndex = in->actionSkillIndex;
        out->experienceGain =
            ((in->damageApplied * creatureExperience) >> 4) + 3;
        out->xpMapDifficulty = in->mapDifficulty;
        out->xpCurrentTick = in->currentTick;
        out->xpLastCreatureAttackTime = in->lastCreatureAttackTime;
        out->staminaRandomModulus = 4;
        out->staminaBaseCost = 4;
    } else {
        out->skillIndex = in->actionSkillIndex;
        out->staminaRandomModulus = 2;
        out->staminaBaseCost = 2;
    }

    randomValue = in->staminaRandomValue;
    if (out->staminaRandomModulus > 0) {
        randomValue %= out->staminaRandomModulus;
        if (randomValue < 0) randomValue += out->staminaRandomModulus;
    } else {
        randomValue = 0;
    }
    out->staminaCost = randomValue + out->staminaBaseCost;

    /* ReDMCSB: PROJEXPL.C F0231 lines 1534-1539 awards damage XP, then
     * decrements stamina by M004_RANDOM(4)+4 on damage, or
     * M005_RANDOM(2)+2 on the miss/no-damage tail.  DM1 also carries the
     * XP call context plus champion-state/XP writeback receipts; M10 only
     * writes/calls the returned fields. */
    stamina = (int16_t)in->currentStamina;
    pendingDamage = dm1_needs_decrement_stamina(
        &stamina, (int16_t)in->maximumStamina, (int16_t)out->staminaCost);
    out->currentStaminaAfter = (int)stamina;
    out->pendingHealthDamage = pendingDamage;
    if (pendingDamage > 0) {
        int health = in->currentHealth - pendingDamage;
        out->currentHealthAfter = health > 0 ? health : 0;
    }
    return 1;
}

int dm1_v1_melee_weapon_availability_plan_f0402_pc34(
    const DM1_MeleeF0402WeaponAvailabilityInputPc34* in,
    DM1_MeleeF0402WeaponAvailabilityPlanPc34* out) {
    if (!out) return 0;
    memset(out, 0, sizeof(*out));
    out->weaponClass = -1;
    if (!in) return 0;

    out->valid = 1;
    if (in->hasWeaponInfo) {
        out->useActionHandWeaponInfo = 1;
        out->hasUsableF0231WeaponInfo = 1;
        return 1;
    }
    if (in->hasLiveActionIndex && in->actionHandEmpty) {
        /* ReDMCSB: MENU.C F0389 lines 717-718 opens action set 2
         * (PUNCH/KICK/WAR CRY) when the action hand is empty.  MENU.C F0402
         * then still reaches F0231 with F0312(action hand), but without
         * WEAPON_INFO strength/class additions. */
        out->useEmptyHandWeaponInfo = 1;
        out->hasUsableF0231WeaponInfo = 1;
        out->weaponClass = 255;
    }
    return 1;
}

int dm1_v1_melee_command_decode_plan_f0402_pc34(
    const DM1_MeleeF0402CommandDecodeInputPc34* in,
    DM1_MeleeF0402CommandDecodePlanPc34* out) {
    DM1_ActionXpRoute route;
    int actionIndex;
    if (!out) return 0;
    memset(out, 0, sizeof(*out));
    out->actionIndex = CMD_ATTACK_DEFAULT_ACTION_INDEX_PC34;
    out->actionSkillIndex = -1;
    out->directGroupIndex = -1;
    out->directCreatureIndex = -1;
    if (!in) return 0;

    out->valid = 1;
    out->targetDirection = in->partyDirection & 3;
    out->targetMapIndex = in->partyMapIndex;
    out->targetMapX = in->partyMapX;
    out->targetMapY = in->partyMapY;
    out->hasLiveActionIndex =
        (in->reserved2 & CMD_ATTACK_RESERVED2_ACTION_INDEX_VALID) != 0u;
    out->hasLegacyMarker =
        (in->reserved2 & CMD_ATTACK_RESERVED2_LEGACY_MARKER_VALID) != 0u;
    out->hasTargetDirection =
        (in->reserved2 & CMD_ATTACK_RESERVED2_TARGET_DIRECTION_VALID) != 0u;
    if (out->hasTargetDirection) {
        out->targetDirection =
            (int)((in->reserved2 & CMD_ATTACK_RESERVED2_TARGET_DIRECTION_MASK) >>
                  CMD_ATTACK_RESERVED2_TARGET_DIRECTION_SHIFT) & 3;
    }
    switch (out->targetDirection & 3) {
    case DIR_NORTH: out->targetMapY--; break;
    case DIR_EAST:  out->targetMapX++; break;
    case DIR_SOUTH: out->targetMapY++; break;
    case DIR_WEST:  out->targetMapX--; break;
    }

    out->requestedAutoTarget =
        in->commandArg2 == CMD_ATTACK_TARGET_AUTO_GROUP_PC34;
    out->requestedAutoCreature =
        in->reserved == CMD_ATTACK_CREATURE_AUTO_PC34;
    if (!out->requestedAutoTarget) {
        out->directGroupIndex = (int)in->commandArg2;
    }
    if (!out->requestedAutoCreature) {
        out->directCreatureIndex = (int)in->reserved;
    }

    actionIndex = out->hasLiveActionIndex
        ? (int)(in->reserved2 & CMD_ATTACK_RESERVED2_ACTION_INDEX_MASK)
        : CMD_ATTACK_DEFAULT_ACTION_INDEX_PC34;
    if (dm1_v1_graphic560_action_damage_factor_get_pc34(actionIndex) < 0 ||
        dm1_v1_graphic560_action_hit_probability_get_pc34(actionIndex) < 0) {
        actionIndex = CMD_ATTACK_DEFAULT_ACTION_INDEX_PC34;
    }
    out->actionIndex = actionIndex;

    if (!dm1_v1_action_xp_route(actionIndex, &route) || !route.valid) {
        if (!dm1_v1_action_xp_route(
                CMD_ATTACK_DEFAULT_ACTION_INDEX_PC34, &route) ||
            !route.valid) {
            return 1;
        }
    }
    out->actionSkillIndex = route.skillIndex;

    /* ReDMCSB: MENU.C F0407 lines 1266-1272 selects target square/direction,
     * G0496 skill route, and G0492/G0493 action tables before F0402.  The
     * Firestaff CMD_ATTACK transport stores those source facts in arg/reserved2
     * fields; DM1 owns the decode/default policy, M10 supplies the raw tick and
     * later resolves live thing-list data. */
    return 1;
}

int dm1_v1_melee_target_creature_plan_f0177_pc34(
    const DM1_MeleeF0177TargetCreatureInputPc34* in,
    DM1_MeleeF0177TargetCreaturePlanPc34* out) {
    unsigned int cellSource;
    unsigned int tableIndex;
    const unsigned char* row = NULL;
    int i;
    int c;
    int groupCount;
    if (!out) return 0;
    memset(out, 0, sizeof(*out));
    out->firstLivingCreatureIndex = -1;
    out->selectedCreatureIndex = -1;
    if (!in) return 0;
    if (in->groupCount < 0) return 0;

    out->valid = 1;
    groupCount = in->groupCount;
    if (groupCount >= 4) groupCount = 3;
    for (i = 0; i <= groupCount; ++i) {
        if (out->firstLivingCreatureIndex < 0 &&
            in->creatureHealth[i] > 0) {
            out->firstLivingCreatureIndex = i;
        }
    }

    /* ReDMCSB: GROUP.C F0177 lines 109-158 builds the ordered target cells
     * through F0229, then calls F0176 lines 69-107.  F0176 treats a
     * C0xFF single-centered group as occupying all cells; otherwise it scans
     * creatures from Count down to 0 and applies the half-square two-cell
     * occupancy rule before returning an ordinal. */
    if (in->groupCells == DM1_GROUP_CELLS_SINGLE_CENTERED) {
        out->singleCenteredGroup = 1;
        out->selectedCreatureIndex = out->firstLivingCreatureIndex;
        return 1;
    }

    cellSource = (unsigned int)(in->championCell & 3);
    if (!in->hasOrderedCells) {
        if (((in->targetDirection & 1) == 0) &&
            ((in->targetDirection & 3) < 4)) {
            cellSource = (cellSource + 1) & 3;
        }
        tableIndex = ((unsigned int)(in->targetDirection & 3) << 1) |
                     ((cellSource >> 1) & 1u);
        if (tableIndex > 7u) tableIndex = 0u;
        row = s_dm1_f0177_ordered_cells_pc34[tableIndex];
    }
    for (c = 0; c < 4; ++c) {
        /* F0229 publishes four int cells, not four bytes of the first
         * cell. The compiled default order table remains byte-sized. */
        int want = in->hasOrderedCells ? in->orderedCells[c] : (int)row[c];
        for (i = groupCount; i >= 0; --i) {
            if (dm1_v1_f0176_creature_occupies_cell_pc34(in, i, want)) {
                out->selectedCreatureIndex = i;
                return 1;
            }
        }
    }
    return 1;
}

int dm1_v1_melee_preflight_plan_f0402_pc34(
    const DM1_MeleeF0402PreflightInputPc34* in,
    DM1_MeleeF0402PreflightPlanPc34* out) {
    if (!out) return 0;
    memset(out, 0, sizeof(*out));
    out->emitOutcome = COMBAT_OUTCOME_INVALID;
    if (!in) return 0;

    out->valid = 1;
    if (!in->targetResolved) {
        if (in->requestedAutoTarget ||
            in->hasLiveActionIndex ||
            in->hasLiveGroupTable) {
            /* ReDMCSB: MENU.C F0402 lines 1021-1057 reaches F0231 only
             * after a concrete G0517 action-target group and creature
             * ordinal exist.  Live runtime calls without that target are
             * handled no-ops, not synthetic marker damage. */
            out->shouldReturnHandled = 1;
            return 1;
        }
        out->canUseLegacyMarker = 1;
        return 1;
    }

    if (in->reachBlocked || in->disruptBlocked) {
        out->shouldReturnHandled = 1;
        out->shouldEmitDamageDealt = 1;
        out->emitOutcome = COMBAT_OUTCOME_INVALID;
        return 1;
    }
    if (in->candidateInvulnerable) {
        out->shouldReturnHandled = 1;
        return 1;
    }
    if (!in->championSnapshotReady || !in->creatureSnapshotReady) {
        /* ReDMCSB: F0402 enters F0231 only after a target creature ordinal
         * exists; PROJEXPL.C F0231 then returns before side effects when the
         * champion snapshot is invalid or dead. */
        out->shouldReturnHandled = 1;
        return 1;
    }

    out->canResolveDamage = 1;
    return 1;
}

int dm1_v1_melee_strength_plan_f0312_pc34(
    const DM1_MeleeF0312StrengthInputPc34* in,
    DM1_MeleeF0312StrengthPlanPc34* out) {
    int strength;
    int maxLoad;
    int oneSixteenthMaximumLoad;
    int objectWeight;
    if (!out) return 0;
    memset(out, 0, sizeof(*out));
    if (!in) return 0;

    out->valid = 1;
    strength = (in->random16 & 15) + in->championStrength;
    maxLoad = in->maximumLoad;
    if (maxLoad <= 0) {
        maxLoad = (in->championStrength << 3) + 100;
    }
    oneSixteenthMaximumLoad = maxLoad >> 4;
    out->oneSixteenthMaximumLoad = oneSixteenthMaximumLoad;
    objectWeight = in->hasActionHandWeapon ? in->objectWeight : 0;
    if (objectWeight <= oneSixteenthMaximumLoad) {
        strength += objectWeight - 12;
    } else {
        int loadThreshold =
            oneSixteenthMaximumLoad + ((oneSixteenthMaximumLoad - 12) >> 1);
        out->loadThreshold = loadThreshold;
        if (objectWeight <= loadThreshold) {
            strength += (objectWeight - oneSixteenthMaximumLoad) >> 1;
        } else {
            strength -= (objectWeight - loadThreshold) << 1;
        }
    }

    if (in->hasActionHandWeapon) {
        strength += in->weaponStrength;
        strength += in->weaponSkillBonus << 1;
    }
    out->strengthBeforeStamina = strength;

    if (in->maximumStamina > 0 &&
        in->currentStamina < (in->maximumStamina >> 1)) {
        int halfValue = strength >> 1;
        int halfMaximumStamina = in->maximumStamina >> 1;
        if (halfMaximumStamina > 0) {
            strength = halfValue +
                (int)(((long)halfValue * (long)in->currentStamina) /
                      (long)halfMaximumStamina);
        }
    }
    out->strengthAfterStamina = strength;

    if (in->actionHandWounded) {
        strength >>= 1;
    }
    out->strengthAfterWound = strength;
    strength >>= 1;
    if (strength < 0) strength = 0;
    if (strength > 100) strength = 100;
    out->strengthActionHand = strength;

    /* ReDMCSB: CHAMPION.C F0312 lines 1264-1306 starts with RANDOM(16)
     * plus current Strength, applies held-object weight/max-load pressure,
     * weapon strength, F0303 skill bonus << 1, F0306 stamina adjustment,
     * action-hand wound halving, then returns bounded strength >> 1. */
    return 1;
}

int dm1_v1_melee_champion_snapshot_plan_f0231_pc34(
    const DM1_MeleeF0231ChampionSnapshotInputPc34* in,
    DM1_MeleeF0231ChampionSnapshotPlanPc34* out) {
    int actionSkillIndex;
    if (!out) return 0;
    memset(out, 0, sizeof(*out));
    out->normalizedActionSkillIndex = -1;
    if (!in) return 0;
    if (in->championIndex < 0 || in->championIndex >= CHAMPION_MAX_PARTY) {
        return 0;
    }
    if (!in->championPresent || in->currentHealth == 0) {
        return 0;
    }

    actionSkillIndex = in->actionSkillIndex;
    if (actionSkillIndex < 0 || actionSkillIndex >= DM1_TOTAL_SKILL_COUNT) {
        if (in->weaponClass >= DM1_WEAPON_CLASS_FIRST_BOW &&
            in->weaponClass < DM1_WEAPON_CLASS_FIRST_MAGIC_WEAPON) {
            actionSkillIndex = DM1_SKILL_IDX_SHOOT;
        } else if (in->weaponClass == 0) {
            actionSkillIndex = DM1_SKILL_IDX_SWING;
        } else {
            actionSkillIndex = DM1_SKILL_IDX_THROW;
        }
    }

    out->valid = 1;
    out->normalizedActionSkillIndex = actionSkillIndex;
    out->snapshot.championIndex = in->championIndex;
    out->snapshot.currentHealth = in->currentHealth;
    out->snapshot.dexterity = in->dexterity;
    out->snapshot.strengthActionHand = in->strengthActionHand;
    out->snapshot.skillLevelParry = in->skillLevelParry;
    out->snapshot.skillLevelAction = in->skillLevelAction;
    out->snapshot.statisticVitality = in->statisticVitality;
    out->snapshot.statisticAntifire = in->statisticAntifire;
    out->snapshot.statisticAntimagic = in->statisticAntimagic;
    out->snapshot.statisticWisdom = in->statisticWisdom;
    out->snapshot.statisticLuck = in->statisticLuck;
    out->snapshot.statisticLuckMax = in->statisticLuckMax;
    out->snapshot.statisticLuckMin = in->statisticLuckMin;
    out->snapshot.actionHandIcon = in->actionHandIcon;
    out->snapshot.wounds = in->wounds;
    out->snapshot.isResting = in->isResting;
    out->snapshot.partyShieldDefense = in->partyShieldDefense;

    /* ReDMCSB: MENU.C F0402 passes the live champion and action skill into
     * PROJEXPL.C F0231.  Firestaff snapshots only the immutable facts F0231
     * consumes, including F0312 strength, F0303 parry/action skill levels,
     * current Luck for F0308, and action-hand icon special cases. */
    return 1;
}

int dm1_v1_melee_creature_snapshot_plan_f0231_pc34(
    const DM1_MeleeF0231CreatureSnapshotInputPc34* in,
    DM1_MeleeF0231CreatureSnapshotPlanPc34* out) {
    if (!out) return 0;
    memset(out, 0, sizeof(*out));
    out->snapshot.creatureType = -1;
    out->snapshot.creatureIndex = -1;
    if (!in) return 0;
    if (in->groupIndex < 0) return 0;
    if (in->creatureIndex < 0 || in->creatureIndex > 3) return 0;
    if (in->creatureIndex > in->groupCount) return 0;
    if (in->groupCreatureType < 0) return 0;

    out->valid = 1;
    out->snapshot.creatureType = in->groupCreatureType;
    out->snapshot.attack = in->profileAttack;
    out->snapshot.defense = in->profileDefense;
    out->snapshot.dexterity = in->profileDexterity;
    out->snapshot.baseHealth = in->profileBaseHealth;
    out->snapshot.poisonAttack = in->profilePoisonAttack;
    out->snapshot.attackType = in->profileAttackType;
    out->snapshot.attributes = in->profileAttributes;
    out->snapshot.woundProbabilities = in->profileWoundProbabilities;
    out->snapshot.properties = in->profileProperties;
    out->snapshot.doubledMapDifficulty = in->doubledMapDifficulty;
    out->snapshot.creatureDifficulty = in->creatureDifficulty;
    out->snapshot.creatureIndex = in->creatureIndex;
    out->snapshot.healthBefore = in->creatureHealth;
    out->snapshot.isCandidateInvulnerable =
        in->candidateInvulnerableEnabled &&
        in->candidateInvulnerableGroupIndex == in->groupIndex &&
        in->candidateInvulnerableCreatureIndex == in->creatureIndex;

    /* ReDMCSB: PROJEXPL.C F0231 lines 1438-1457 reads the live GROUP slot
     * and G0243 creature info before hit gating.  Firestaff keeps M10 as the
     * live data reader, while DM1 owns the F0231-facing creature snapshot
     * shape, including C040 candidate-panel invulnerability. */
    return 1;
}

int dm1_v1_melee_runtime_result_plan_f0231_pc34(
    const DM1_MeleeF0231RuntimeResultInputPc34* in,
    DM1_MeleeF0231RuntimeResultPlanPc34* out) {
    if (!out) return 0;
    memset(out, 0, sizeof(*out));
    out->groupDamageGroupIndex = -1;
    out->groupDamageCreatureIndex = -1;
    out->groupDamageFallbackOutcome = COMBAT_OUTCOME_INVALID;
    out->emitChampionIndex = -1;
    out->emitGroupIndex = -1;
    if (!in) return 0;

    out->valid = 1;
    if (in->combatOutcome == COMBAT_OUTCOME_NO_ACTION) {
        out->shouldReturnHandledNoAction = 1;
        return 1;
    }

    /* ReDMCSB: PROJEXPL.C F0231 lines 1531-1547 applies champion luck,
     * XP, and stamina side effects after the attack resolves, calls
     * GROUP.C F0190 only when damage is positive, and still treats zero
     * damage as a handled melee result before F0209 reaction scheduling. */
    out->shouldWriteBackLuck = 1;
    out->shouldApplySideEffects = 1;
    out->shouldApplyGroupDamage =
        in->damageApplied > 0 &&
        in->groupIndex >= 0 &&
        in->groupIndex < in->groupCount &&
        in->creatureIndex >= 0;
    if (out->shouldApplyGroupDamage) {
        out->groupDamageGroupIndex = in->groupIndex;
        out->groupDamageCreatureIndex = in->creatureIndex;
        out->groupDamageApplied = in->damageApplied;
        out->groupDamageFallbackOutcome = in->combatOutcome;
    }
    out->shouldEmitDamageDealt = 1;
    out->emitChampionIndex = in->championIndex;
    out->emitGroupIndex = in->groupIndex;
    out->emitDamageApplied = in->damageApplied;
    return 1;
}

int dm1_v1_melee_runtime_apply_plan_f0231_pc34(
    const DM1_MeleeF0231RuntimeResultPlanPc34* runtimePlan,
    DM1_MeleeF0231RuntimeApplyPlanPc34* out) {
    if (!out) return 0;
    memset(out, 0, sizeof(*out));
    out->groupDamageGroupIndex = -1;
    out->groupDamageCreatureIndex = -1;
    out->groupDamageFallbackOutcome = COMBAT_OUTCOME_INVALID;
    out->emitChampionIndex = -1;
    out->emitGroupIndex = -1;
    if (!runtimePlan || !runtimePlan->valid) return 0;

    out->valid = 1;
    out->shouldReturnHandledNoAction =
        runtimePlan->shouldReturnHandledNoAction;
    out->shouldWriteBackLuck = runtimePlan->shouldWriteBackLuck;
    out->shouldApplySideEffects = runtimePlan->shouldApplySideEffects;
    out->shouldApplyGroupDamage = runtimePlan->shouldApplyGroupDamage;
    out->shouldEmitDamageDealt = runtimePlan->shouldEmitDamageDealt;
    out->groupDamageGroupIndex = runtimePlan->groupDamageGroupIndex;
    out->groupDamageCreatureIndex = runtimePlan->groupDamageCreatureIndex;
    out->groupDamageApplied = runtimePlan->groupDamageApplied;
    out->groupDamageFallbackOutcome =
        runtimePlan->groupDamageFallbackOutcome;
    out->emitChampionIndex = runtimePlan->emitChampionIndex;
    out->emitGroupIndex = runtimePlan->emitGroupIndex;
    out->emitDamageApplied = runtimePlan->emitDamageApplied;

    /* ReDMCSB: PROJEXPL.C F0231 lines 1531-1549 owns the post-resolve
     * luck, stamina/XP, group-damage, damage feedback, and reaction gates.
     * This apply receipt keeps those gates in DM1 instead of M10. */
    return 1;
}

int dm1_v1_melee_luck_writeback_plan_f0231_pc34(
    const DM1_MeleeF0231LuckWritebackInputPc34* in,
    DM1_MeleeF0231LuckWritebackPlanPc34* out) {
    int luck;
    if (!out) return 0;
    memset(out, 0, sizeof(*out));
    if (!in) return 0;

    out->valid = 1;
    out->championIndex = in->championIndex;
    if (in->championIndex < 0 ||
        in->championIndex >= in->championCount) {
        return 1;
    }

    luck = in->snapshotLuck;
    if (luck < 0) luck = 0;
    if (luck > 255) luck = 255;
    out->shouldWriteBack = 1;
    out->clampedLuck = luck;

    /* ReDMCSB: PROJEXPL.C F0231 lines 1531-1536 writes back the Luck
     * mutated by CHAMPION.C F0308 after melee resolution.  DM1 owns the
     * champion index gate and byte clamp; M10 only writes the receipt. */
    return 1;
}

int dm1_v1_melee_damage_gate_plan_f0231_pc34(
    const DM1_MeleeF0231DamageGateInputPc34* in,
    DM1_MeleeF0231DamageGatePlanPc34* out) {
    if (!out) return 0;
    memset(out, 0, sizeof(*out));
    out->resolvedOutcome = COMBAT_OUTCOME_MISS;
    if (!in) return 0;

    out->valid = 1;
    out->normalizedHitProbability = in->actionHitProbability & 0x00FF;
    out->creatureIsNonMaterial =
        (in->creatureAttributes & DM1_MELEE_CREATURE_ATTR_NON_MATERIAL_PC34) != 0;
    out->actionHitsNonMaterial =
        (in->actionHitProbability & 0x8000) != 0;

    if (in->championIndex < 0 || in->championIndex >= CHAMPION_MAX_PARTY ||
        in->championCurrentHealth <= 0 ||
        in->creatureType < 0 ||
        in->creatureType > DUNGEON_CREATURE_TYPE_MAX) {
        out->shouldReturnResolved = 1;
        return 1;
    }
    if (in->isCandidateInvulnerable) {
        out->shouldReturnResolved = 1;
        out->resolvedOutcome = COMBAT_OUTCOME_NO_ACTION;
        return 1;
    }
    if (in->creatureDexterity == 255) {
        out->shouldReturnResolved = 1;
        return 1;
    }
    if (out->creatureIsNonMaterial && !out->actionHitsNonMaterial) {
        out->shouldReturnResolved = 1;
        return 1;
    }

    /* ReDMCSB: PROJEXPL.C F0231 lines 1459-1481 rejects invalid/dead
     * champions, candidate-panel creatures, dexterity-255 creatures, and
     * non-material targets without MASK0x8000 before the damage RNG block. */
    out->canEnterDamageBlock = 1;
    return 1;
}

int dm1_v1_melee_aftermath_plan_f0231_pc34(
    const DM1_MeleeF0231AftermathInputPc34* in,
    DM1_MeleeF0231AftermathPlanPc34* out) {
    int size;
    if (!out) return 0;
    memset(out, 0, sizeof(*out));
    out->outcome = COMBAT_OUTCOME_INVALID;
    out->smokeAttack = 110;
    out->smokeCell = EXPLOSION_CELL_CENTERED;
    out->reactionEventKind = DM1_EVENT_REACTION_PARTY_IS_ADJACENT;
    out->killNotifyGroupIndex = -1;
    out->killNotifyCreatureIndex = -1;
    out->killNotifyOutcome = COMBAT_OUTCOME_INVALID;
    out->killNotifyCreatureType = -1;
    out->reactionMapIndex = -1;
    out->reactionMapX = -1;
    out->reactionMapY = -1;
    out->reactionGroupIndex = -1;
    out->reactionCreatureType = -1;
    out->mutationOutcome = COMBAT_OUTCOME_INVALID;
    out->mutationGroupIndex = -1;
    out->mutationKilledCreatureIndex = -1;
    out->mutationOriginalGroupCount = -1;
    out->mutationCreatureType = -1;
    out->mutationMapIndex = -1;
    out->mutationMapX = -1;
    out->mutationMapY = -1;
    out->mutationPartyMapIndex = -1;
    out->mutationPartyMapX = -1;
    out->mutationPartyMapY = -1;
    if (!in) return 0;

    out->valid = 1;
    out->outcome = (in->damageOutcome != COMBAT_OUTCOME_INVALID)
        ? in->damageOutcome
        : in->fallbackCombatOutcome;
    out->smokeCell = (in->killedCell == EXPLOSION_CELL_CENTERED)
        ? EXPLOSION_CELL_CENTERED
        : (in->killedCell & 3);
    size = in->creatureAttributes & DM1_ATTR_SIZE_MASK;
    if (size == DM1_SIZE_FULL_SQUARE) {
        out->smokeAttack = 255;
    } else if (size == DM1_SIZE_HALF_SQUARE) {
        out->smokeAttack = 190;
    }

    if (in->damageOutcome != COMBAT_OUTCOME_INVALID) {
        out->shouldWriteRawGroup = 1;
        if (in->damageOutcome == COMBAT_OUTCOME_KILLED_SOME_CREATURES ||
            in->damageOutcome == COMBAT_OUTCOME_KILLED_ALL_CREATURES) {
            DM1_MeleeF0190DeathSmokeInputPc34 smokeIn;
            DM1_MeleeF0190DeathSmokePlanPc34 smokeOut;
            out->shouldDropPossessions = 1;
            out->shouldCreateDeathSmoke = 1;
            out->shouldEmitKillNotify = 1;
            out->killNotifyGroupIndex = in->groupIndex;
            out->killNotifyCreatureIndex = in->creatureIndex;
            out->killNotifyOutcome = in->damageOutcome;
            out->killNotifyCreatureType = in->creatureType;
            memset(&smokeIn, 0, sizeof(smokeIn));
            memset(&smokeOut, 0, sizeof(smokeOut));
            smokeIn.shouldCreate = 1;
            smokeIn.smokeAttack = out->smokeAttack;
            smokeIn.smokeCell = out->smokeCell;
            smokeIn.mapIndex = in->targetMapIndex;
            smokeIn.mapX = in->targetMapX;
            smokeIn.mapY = in->targetMapY;
            smokeIn.currentTick = (int)in->currentTick;
            if (dm1_v1_melee_death_smoke_plan_f0190_pc34(&smokeIn, &smokeOut) &&
                smokeOut.valid && smokeOut.shouldCreate) {
                out->smokeCreateInput = smokeOut.createInput;
            } else {
                out->shouldCreateDeathSmoke = 0;
            }
        }
        out->shouldApplyKilledSomeState =
            in->damageOutcome == COMBAT_OUTCOME_KILLED_SOME_CREATURES;
        out->shouldApplyKilledAllSideEffects =
            in->damageOutcome == COMBAT_OUTCOME_KILLED_ALL_CREATURES;
        if (out->shouldDropPossessions ||
            out->shouldApplyKilledSomeState ||
            out->shouldApplyKilledAllSideEffects) {
            out->mutationOutcome = in->damageOutcome;
            out->mutationGroupIndex = in->groupIndex;
            out->mutationGroupBehavior = in->groupBehavior;
            out->mutationKilledCreatureIndex = in->creatureIndex;
            out->mutationOriginalGroupCount = in->originalGroupCount;
            out->mutationCreatureType = in->creatureType;
            out->mutationCreatureAttributes = in->creatureAttributes;
            out->mutationCreatureProperties = in->creatureProperties;
            out->mutationKilledCell = in->killedCell;
            out->mutationMapIndex = in->targetMapIndex;
            out->mutationMapX = in->targetMapX;
            out->mutationMapY = in->targetMapY;
            out->mutationPartyMapIndex = in->partyMapIndex;
            out->mutationPartyMapX = in->partyMapX;
            out->mutationPartyMapY = in->partyMapY;
        }
    }

    /* ReDMCSB: PROJEXPL.C F0231 lines 1548-1549 schedules the physical
     * attack reaction event after every melee action except killed-all.
     * GROUP.C F0190 lines 814-917 owns the killed creature drops, group
     * compaction/unlink outcome and smoke attack 110/190/255 by size. */
    out->shouldScheduleReaction =
        !in->fearTriggered &&
        out->outcome != COMBAT_OUTCOME_KILLED_ALL_CREATURES;
    if (out->shouldScheduleReaction && in->groupIndex >= 0) {
        out->reactionFireAtTick = in->currentTick + 1u;
        out->reactionMapIndex = in->targetMapIndex;
        out->reactionMapX = in->targetMapX;
        out->reactionMapY = in->targetMapY;
        out->reactionGroupIndex = in->groupIndex;
        out->reactionCreatureType = in->creatureType;
    }
    return 1;
}

int dm1_v1_melee_aftermath_raw_group_writeback_plan_f0231_pc34(
    const DM1_MeleeF0231AftermathPlanPc34* aftermathPlan,
    DM1_MeleeF0231RawGroupWritebackPlanPc34* out) {
    if (!out) return 0;
    memset(out, 0, sizeof(*out));
    out->groupIndex = -1;
    if (!aftermathPlan || !aftermathPlan->valid) return 0;

    out->valid = 1;
    out->shouldWriteRawGroup = aftermathPlan->shouldWriteRawGroup;
    out->groupIndex = aftermathPlan->mutationGroupIndex >= 0
        ? aftermathPlan->mutationGroupIndex
        : (aftermathPlan->killNotifyGroupIndex >= 0
            ? aftermathPlan->killNotifyGroupIndex
            : aftermathPlan->reactionGroupIndex);
    if (out->shouldWriteRawGroup && out->groupIndex < 0) {
        out->shouldWriteRawGroup = 0;
    }

    /* ReDMCSB: GROUP.C F0190 lines 892-917 mutates the live group after
     * F0231 damage.  DM1 owns the raw-record writeback gate and group. */
    return 1;
}

int dm1_v1_melee_reaction_plan_f0231_pc34(
    const DM1_MeleeF0231ReactionInputPc34* in,
    DM1_MeleeF0231ReactionPlanPc34* out) {
    if (!out) return 0;
    memset(out, 0, sizeof(*out));
    out->eventKind = DM1_EVENT_REACTION_PARTY_IS_ADJACENT;
    if (!in) return 0;

    out->valid = 1;
    out->groupIndex = in->groupIndex;
    out->creatureType = in->creatureType;
    out->mapIndex = in->mapIndex;
    out->mapX = in->mapX;
    out->mapY = in->mapY;
    out->fireAtTick = in->currentTick + 1u;
    if (in->groupIndex < 0) return 1;
    if (in->outcome == COMBAT_OUTCOME_KILLED_ALL_CREATURES) return 1;
    out->shouldSchedule = 1;

    /* ReDMCSB: PROJEXPL.C F0231 lines 1548-1549 queues
     * CM1_EVENT_CREATE_REACTION_EVENT_31_PARTY_IS_ADJACENT after physical
     * melee unless all creatures in the group were killed. */
    return 1;
}

int dm1_v1_melee_death_smoke_plan_f0190_pc34(
    const DM1_MeleeF0190DeathSmokeInputPc34* in,
    DM1_MeleeF0190DeathSmokePlanPc34* out) {
    if (!out) return 0;
    memset(out, 0, sizeof(*out));
    if (!in) return 0;

    out->valid = 1;
    if (!in->shouldCreate) return 1;
    out->shouldCreate = 1;
    out->createInput.explosionType = C040_EXPLOSION_SMOKE;
    out->createInput.attack = in->smokeAttack;
    out->createInput.mapIndex = in->mapIndex;
    out->createInput.mapX = in->mapX;
    out->createInput.mapY = in->mapY;
    out->createInput.cell =
        (in->smokeCell == EXPLOSION_CELL_CENTERED)
            ? EXPLOSION_CELL_CENTERED
            : (in->smokeCell & 3);
    out->createInput.centered =
        out->createInput.cell == EXPLOSION_CELL_CENTERED;
    out->createInput.currentTick = in->currentTick;
    out->createInput.ownerKind = PROJECTILE_OWNER_CHAMPION;
    out->createInput.ownerIndex = -1;
    out->createInput.creatorProjectileSlot = -1;

    /* ReDMCSB: GROUP.C F0190 lines 907-917 creates smoke with the
     * size-derived attack and killed cell; PROJEXPL.C F0213 then owns the
     * explosion allocation/timeline.  DM1 owns the create input, M10 owns
     * the live allocation. */
    return 1;
}

int dm1_v1_melee_moving_killed_all_afterplay_plan_f0190_pc34(
    const DM1_MeleeF0190MovingKilledAllAfterplayInputPc34* in,
    DM1_MeleeF0190MovingKilledAllAfterplayPlanPc34* out) {
    int attack;

    if (!out) return 0;
    memset(out, 0, sizeof(*out));
    out->groupIndex = -1;
    if (!in) return 0;

    /* ReDMCSB GROUP.C F0190:834-839 bypasses F0188/F0189 when the final
     * creature is killed while moving. Lines 907-917 nevertheless call
     * F0213 with P0371/P0372, the source coordinate. F0267 alone owns the
     * later destination cleanup, so this plan admits no inferred locations. */
    if (in->outcome != COMBAT_OUTCOME_KILLED_ALL_CREATURES ||
        in->groupIndex < 0 || in->sourceMapIndex < 0 ||
        in->sourceMapX < 0 || in->sourceMapY < 0 ||
        in->destinationMapIndex < 0 || in->destinationMapX < 0 ||
        in->destinationMapY < 0 ||
        in->currentTick > (unsigned int)INT_MAX ||
        (in->sourceCell != EXPLOSION_CELL_CENTERED &&
         (in->sourceCell < 0 || in->sourceCell > 3))) {
        return 1;
    }

    attack = dm1_v1_melee_death_smoke_attack_f0190_pc34(
        in->creatureAttributes);
    if (attack != 110 && attack != 190 && attack != 255) {
        return 1;
    }

    out->valid = 1;
    out->shouldPresentSourceSmoke = 1;
    out->requiresDeferredDestinationCleanup = 1;
    out->groupIndex = in->groupIndex;
    out->destinationMapIndex = in->destinationMapIndex;
    out->destinationMapX = in->destinationMapX;
    out->destinationMapY = in->destinationMapY;
    out->sourceSmokeCreateInput.explosionType = C040_EXPLOSION_SMOKE;
    out->sourceSmokeCreateInput.attack = attack;
    out->sourceSmokeCreateInput.mapIndex = in->sourceMapIndex;
    out->sourceSmokeCreateInput.mapX = in->sourceMapX;
    out->sourceSmokeCreateInput.mapY = in->sourceMapY;
    out->sourceSmokeCreateInput.cell = in->sourceCell;
    out->sourceSmokeCreateInput.centered =
        in->sourceCell == EXPLOSION_CELL_CENTERED;
    out->sourceSmokeCreateInput.currentTick = (int)in->currentTick;
    out->sourceSmokeCreateInput.ownerKind = PROJECTILE_OWNER_CHAMPION;
    out->sourceSmokeCreateInput.ownerIndex = -1;
    out->sourceSmokeCreateInput.creatorProjectileSlot = -1;
    return 1;
}

int dm1_v1_melee_death_smoke_attack_f0190_pc34(int creatureAttributes) {
    int size = creatureAttributes & DM1_ATTR_SIZE_MASK;

    /* ReDMCSB: GROUP.C F0190 lines 907-917 creates death smoke with
     * attack 110 for quarter-square/default, 190 for half-square, and
     * 255 for full-square creatures. */
    if (size == DM1_SIZE_HALF_SQUARE) return 190;
    if (size == DM1_SIZE_FULL_SQUARE) return 255;
    return 110;
}

int dm1_v1_melee_possession_drop_plan_f0190_pc34(
    const DM1_MeleeF0190PossessionDropInputPc34* in,
    DM1_MeleeF0190PossessionDropPlanPc34* out) {
    if (!out) return 0;
    memset(out, 0, sizeof(*out));
    if (!in) return 0;

    out->valid = 1;
    out->creatureType = in->creatureType;
    out->creatureCell = (in->killedCell == EXPLOSION_CELL_CENTERED)
        ? EXPLOSION_CELL_CENTERED
        : (in->killedCell & 3);
    out->mapIndex = in->mapIndex;
    out->mapX = in->mapX;
    out->mapY = in->mapY;
    if (in->outcome == COMBAT_OUTCOME_KILLED_ALL_CREATURES) {
        out->shouldDropGroupFixedPossessions = 1;
        out->shouldDropGroupSlotPossessions = 1;
    } else if (in->outcome == COMBAT_OUTCOME_KILLED_SOME_CREATURES &&
               (in->creatureAttributes & DM1_ATTR_DROP_FIXED_POSS) != 0) {
        out->shouldDropCreatureFixedPossessions = 1;
    }

    /* ReDMCSB: GROUP.C F0190 lines 824-847 drops all group possessions
     * when the group dies, or the killed creature fixed possessions when a
     * multi-creature group loses one not-moving creature.  M10 materializes
     * the thing chains; DM1 owns this source branch policy. */
    return 1;
}

int dm1_v1_melee_group_fixed_drop_cells_plan_f0190_pc34(
    const struct DungeonGroup_Compat* group,
    DM1_MeleeF0190FixedDropCellsPlanPc34* out) {
    int creatureIndex;
    int groupCells;

    if (!out) return 0;
    memset(out, 0, sizeof(*out));
    if (!group) return 0;

    creatureIndex = group->count;
    if (creatureIndex < 0) creatureIndex = 0;
    if (creatureIndex > 3) creatureIndex = 3;
    groupCells = group->cells;

    out->valid = 1;
    do {
        int cell = (groupCells == 0xFF)
            ? EXPLOSION_CELL_CENTERED
            : ((groupCells >> (creatureIndex << 1)) & 0x03);
        if (out->dropCellCount < 4) {
            out->dropCells[out->dropCellCount++] = cell;
        }
    } while (creatureIndex--);

    /* ReDMCSB: GROUP.C F0188 lines 716-721 drops fixed possessions from
     * Count down to 0 before F0190 drops the GROUP.Slot chain. */
    return 1;
}

int dm1_v1_melee_drop_creature_fixed_possessions_receipt_f0186_pc34(
    int creatureType,
    int sourceCell,
    struct RngState_Compat* rng,
    DM1_MeleeF0186FixedPossessionReceiptPc34* out) {
    int dropCount = 0;
    int weaponDropped = 0;

    if (!out) return 0;
    memset(out, 0, sizeof(*out));
    if (!rng) return 0;
    if (!F0824_DM1_GROUP_ResolveFixedPossessionDrops_Compat(
            creatureType, sourceCell, rng, out->drops,
            DM1_MAX_FIXED_POSSESSION_DROPS, &dropCount,
            &weaponDropped)) {
        return 0;
    }

    out->valid = 1;
    out->creatureType = creatureType;
    out->sourceCell = sourceCell;
    out->dropCount = dropCount;
    out->weaponDropped = weaponDropped;
    out->sourceLineStart = 580;
    out->sourceLineEnd = 645;
    out->sourceSymbol = "F0186_GROUP_DropCreatureFixedPossessions";
    return 1;
}

int dm1_v1_melee_possession_drop_apply_plan_f0190_pc34(
    const DM1_MeleeF0190PossessionDropPlanPc34* dropPlan,
    const struct DungeonGroup_Compat* group,
    DM1_MeleeF0190PossessionDropApplyPlanPc34* out) {
    DM1_MeleeF0190FixedDropCellsPlanPc34 fixedCells;
    int i;

    if (!out) return 0;
    memset(out, 0, sizeof(*out));
    if (!dropPlan || !dropPlan->valid) return 0;

    out->valid = 1;
    out->mapIndex = dropPlan->mapIndex;
    out->mapX = dropPlan->mapX;
    out->mapY = dropPlan->mapY;
    out->creatureType = dropPlan->creatureType;
    out->creatureCell = dropPlan->creatureCell;
    out->shouldDropCreatureFixedPossessions =
        dropPlan->shouldDropCreatureFixedPossessions;
    out->shouldDropGroupSlotPossessions =
        dropPlan->shouldDropGroupSlotPossessions;
    if (dropPlan->shouldDropGroupFixedPossessions) {
        memset(&fixedCells, 0, sizeof(fixedCells));
        if (!dm1_v1_melee_group_fixed_drop_cells_plan_f0190_pc34(
                group, &fixedCells) ||
            !fixedCells.valid) {
            return 0;
        }
        out->shouldDropGroupFixedPossessions = 1;
        out->groupFixedCellCount = fixedCells.dropCellCount;
        for (i = 0; i < fixedCells.dropCellCount && i < 4; ++i) {
            out->groupFixedCells[i] = fixedCells.dropCells[i];
        }
    }

    /* ReDMCSB: GROUP.C F0190 lines 824-847 and F0188 lines 716-736 order
     * group fixed cells before GROUP.Slot and killed-creature fixed drops.
     * M10 materializes things, but DM1 owns the ordered drop receipt. */
    return 1;
}

int dm1_v1_melee_moving_fixed_drop_cells_plan_f0187_pc34(
    const unsigned char* movingFixedDropCells,
    int movingFixedDropCellCount,
    DM1_MeleeF0190FixedDropCellsPlanPc34* out) {
    int i;

    if (!out) return 0;
    memset(out, 0, sizeof(*out));
    out->valid = 1;
    if (!movingFixedDropCells || movingFixedDropCellCount <= 0) {
        return 1;
    }
    if (movingFixedDropCellCount > 4) movingFixedDropCellCount = 4;
    for (i = movingFixedDropCellCount - 1; i >= 0; --i) {
        out->dropCells[out->dropCellCount++] =
            movingFixedDropCells[i] & 0x03;
    }

    /* ReDMCSB: GROUP.C F0187 lines 670-672 consumes the moving fixed
     * possession cell accumulator as a stack when F0267 rejects movement. */
    return 1;
}

int dm1_v1_melee_drop_moving_creature_fixed_possessions_receipt_f0187_pc34(
    const unsigned char* movingFixedDropCells,
    int movingFixedDropCellCount,
    DM1_MeleeF0187MovingFixedPossessionReceiptPc34* out) {
    DM1_MeleeF0190FixedDropCellsPlanPc34 plan;
    int i;

    if (!out) return 0;
    memset(out, 0, sizeof(*out));
    memset(&plan, 0, sizeof(plan));
    if (!dm1_v1_melee_moving_fixed_drop_cells_plan_f0187_pc34(
            movingFixedDropCells, movingFixedDropCellCount, &plan)) {
        return 0;
    }

    out->valid = plan.valid;
    out->movingFixedDropCellCount = movingFixedDropCellCount;
    out->dropCellCount = plan.dropCellCount;
    for (i = 0; i < plan.dropCellCount && i < 4; ++i) {
        out->dropCells[i] = plan.dropCells[i];
    }
    out->sourceLineStart = 648;
    out->sourceLineEnd = 674;
    out->sourceSymbol = "F0187_GROUP_DropMovingCreatureFixedPossessions";
    return 1;
}

int dm1_v1_melee_group_slot_drop_plan_f0188_pc34(
    const DM1_MeleeF0188GroupSlotDropInputPc34* in,
    DM1_MeleeF0188GroupSlotDropPlanPc34* out) {
    unsigned short current;
    int i;

    if (!out) return 0;
    memset(out, 0, sizeof(*out));
    if (!in) return 0;

    out->valid = 1;
    if (in->slotHead == THING_NONE || in->slotHead == THING_ENDOFLIST) {
        return 1;
    }

    out->shouldDrop = 1;
    /* ReDMCSB GROUP.C F0188:724-736 moves each saved Slot entry, then
     * GROUP.C F0189 retires the group without clearing GROUP.Slot. */
    out->shouldClearGroupSlot = 0;
    current = in->slotHead;
    for (i = 0; i < in->chainEntryCount &&
                i < DM1_MELEE_F0188_GROUP_SLOT_DROP_MAX_PC34; ++i) {
        int cell;
        int thingType;
        DM1_MeleeF0188GroupSlotDropStepPc34* step;

        if (current == THING_NONE || current == THING_ENDOFLIST) break;
        if (in->chain[i].thing != current) {
            out->truncated = 1;
            break;
        }
        cell = (i < in->randomCellCount) ? (in->randomCells[i] & 3) : 0;
        thingType = (int)THING_GET_TYPE(current);
        step = &out->steps[out->stepCount++];
        step->sourceThing = current;
        step->nextThing = in->chain[i].nextThing;
        step->dropCell = cell;
        step->thingType = thingType;
        step->droppedThing =
            (unsigned short)((current & 0x3FFFu) |
                             (((unsigned short)cell & 3u) << 14));
        if (thingType == THING_TYPE_WEAPON) {
            out->weaponDropped = 1;
        }
        current = in->chain[i].nextThing;
    }
    if (current != THING_NONE && current != THING_ENDOFLIST) {
        out->truncated = 1;
    }
    out->soundId = out->weaponDropped ? 0 : 4;

    /* ReDMCSB: GROUP.C F0188 lines 724-736 walks GROUP.Slot in chain
     * order, snapshots NextThing before M015_THING_WITH_NEW_CELL(random 4),
     * records whether any dropped thing is C05 weapon for the thud sound,
     * then materializes the dropped thing at the group square. */
    return 1;
}

int dm1_v1_melee_drop_group_possessions_receipt_f0188_pc34(
    const DM1_MeleeF0188GroupSlotDropInputPc34* in,
    DM1_MeleeF0188GroupPossessionReceiptPc34* out) {
    DM1_MeleeF0188GroupSlotDropPlanPc34 plan;
    int i;

    if (!out) return 0;
    memset(out, 0, sizeof(*out));
    memset(&plan, 0, sizeof(plan));
    if (!dm1_v1_melee_group_slot_drop_plan_f0188_pc34(in, &plan)) {
        return 0;
    }

    out->valid = plan.valid;
    out->shouldDrop = plan.shouldDrop;
    out->shouldClearGroupSlot = plan.shouldClearGroupSlot;
    out->stepCount = plan.stepCount;
    out->truncated = plan.truncated;
    out->weaponDropped = plan.weaponDropped;
    out->soundId = plan.soundId;
    for (i = 0; i < plan.stepCount &&
                i < DM1_MELEE_F0188_GROUP_SLOT_DROP_MAX_PC34; ++i) {
        out->steps[i] = plan.steps[i];
    }
    out->sourceLineStart = 676;
    out->sourceLineEnd = 737;
    out->sourceSymbol = "F0188_GROUP_DropGroupPossessions";
    return 1;
}

int dm1_v1_melee_killed_some_state_plan_f0190_pc34(
    const DM1_MeleeF0190KilledSomeStateInputPc34* in,
    DM1_MeleeF0190KilledSomeStatePlanPc34* out) {
    if (!out) return 0;
    memset(out, 0, sizeof(*out));
    out->newGroupBehavior = -1;
    out->newAiStateKind = -1;
    if (!in) return 0;

    out->valid = 1;
    out->groupIndex = in->groupIndex;
    out->killedCreatureIndex = in->killedCreatureIndex;
    out->originalGroupCount = in->originalGroupCount;
    out->mapIndex = in->mapIndex;
    out->mapX = in->mapX;
    out->mapY = in->mapY;
    if (in->outcome != COMBAT_OUTCOME_KILLED_SOME_CREATURES) return 1;
    if (in->groupBehavior != DM1_BEHAVIOR_ATTACK) return 1;
    if (in->killedCreatureIndex < 0 || in->killedCreatureIndex > 3) return 1;

    out->shouldCleanupCreatureEvents = 1;
    if (in->mapIndex == in->partyMapIndex) {
        out->shouldEvaluateFear = 1;
        out->fearContext.currentMapIndex = in->mapIndex;
        out->fearContext.currentGroupMapX = in->mapX;
        out->fearContext.currentGroupMapY = in->mapY;
        out->fearContext.partyMapIndex = in->partyMapIndex;
        out->fearContext.partyMapX = in->partyMapX;
        out->fearContext.partyMapY = in->partyMapY;
        out->fearContext.creatureType = in->creatureType;
        out->fearContext.creatureInfo.properties = in->creatureProperties;
        out->fearContext.groupBehavior = in->groupBehavior;
        out->fearContext.creatureCount = in->originalGroupCount;
    }

    /* ReDMCSB: GROUP.C F0190 lines 848-889 only cleans C33-C36/C38-C41
     * events and evaluates fear on killed-some groups already in ATTACK.
     * Fear is evaluated only on the party map. */
    return 1;
}

int dm1_v1_melee_killed_some_fear_apply_plan_f0190_pc34(
    const DM1_MeleeF0190KilledSomeStateInputPc34* in,
    int shouldFlee,
    int fleeDelay,
    DM1_MeleeF0190KilledSomeStatePlanPc34* out) {
    if (!dm1_v1_melee_killed_some_state_plan_f0190_pc34(in, out)) {
        return 0;
    }
    return dm1_v1_melee_killed_some_fear_apply_from_state_plan_f0190_pc34(
        out, shouldFlee, fleeDelay, out);
}

int dm1_v1_melee_killed_some_fear_apply_from_state_plan_f0190_pc34(
    const DM1_MeleeF0190KilledSomeStatePlanPc34* statePlan,
    int shouldFlee,
    int fleeDelay,
    DM1_MeleeF0190KilledSomeStatePlanPc34* out) {
    if (!out) return 0;
    if (!statePlan) {
        memset(out, 0, sizeof(*out));
        return 0;
    }
    if (out != statePlan) {
        *out = *statePlan;
    }
    if (!out->valid || !out->shouldEvaluateFear || !shouldFlee) return 1;

    out->shouldApplyFear = 1;
    out->newGroupBehavior = DM1_BEHAVIOR_FLEE;
    out->newAiStateKind = AI_STATE_FLEE;
    out->fearCounter = fleeDelay;

    /* ReDMCSB: GROUP.C F0190 lines 887-889 stores
     * DelayFleeingFromTarget and switches the group to C5 FLEE after a
     * successful fear roll. */
    return 1;
}

int dm1_v1_melee_killed_some_state_apply_plan_f0190_pc34(
    const DM1_MeleeF0190KilledSomeStatePlanPc34* statePlan,
    DM1_MeleeF0190KilledSomeStateApplyPlanPc34* out) {
    if (!out) return 0;
    memset(out, 0, sizeof(*out));
    if (!statePlan || !statePlan->valid) return 0;

    out->valid = 1;
    out->groupIndex = statePlan->groupIndex;
    out->killedCreatureIndex = statePlan->killedCreatureIndex;
    out->mapIndex = statePlan->mapIndex;
    out->mapX = statePlan->mapX;
    out->mapY = statePlan->mapY;
    out->shouldCleanupCreatureEvents =
        statePlan->shouldCleanupCreatureEvents;
    out->shouldApplyFear = statePlan->shouldApplyFear;
    out->newGroupBehavior = statePlan->newGroupBehavior;
    out->newAiStateKind = statePlan->newAiStateKind;
    out->fearCounter = statePlan->fearCounter;

    /* ReDMCSB: GROUP.C F0190 lines 848-889 deletes/shifts killed-creature
     * events and may write C5 FLEE plus DelayFleeingFromTarget.  DM1 owns
     * the apply receipt; M10 only materializes the returned live writes. */
    return 1;
}

int dm1_v1_melee_killed_all_state_plan_f0190_pc34(
    const DM1_MeleeF0190KilledAllStateInputPc34* in,
    DM1_MeleeF0190KilledAllStatePlanPc34* out) {
    if (!out) return 0;
    memset(out, 0, sizeof(*out));
    if (!in) return 0;

    out->valid = 1;
    out->groupIndex = in->groupIndex;
    out->mapIndex = in->targetMapIndex;
    out->mapX = in->targetMapX;
    out->mapY = in->targetMapY;
    if (in->outcome != COMBAT_OUTCOME_KILLED_ALL_CREATURES) return 1;
    if (in->groupIndex < 0) return 1;

    out->shouldUnlinkGroupFromSquare = 1;
    out->shouldClearGroupHealth = 1;
    out->shouldClearGroupNext = 1;
    out->shouldRemoveActiveGroupState = 1;
    out->shouldDeleteGroupEvents = 1;
    out->shouldWriteRawGroup = 1;

    /* ReDMCSB: GROUP.C F0190 lines 824-829 drops possessions and calls
     * F0189_GROUP_Delete when the last creature dies.  Firestaff keeps the
     * live unlink/raw-write operations in M10, but DM1 owns the branch
     * policy and target square. */
    return 1;
}

int dm1_v1_melee_killed_all_state_apply_plan_f0190_pc34(
    const DM1_MeleeF0190KilledAllStatePlanPc34* statePlan,
    DM1_MeleeF0190KilledAllStateApplyPlanPc34* out) {
    if (!out) return 0;
    memset(out, 0, sizeof(*out));
    if (!statePlan || !statePlan->valid) return 0;

    out->valid = 1;
    out->groupIndex = statePlan->groupIndex;
    out->mapIndex = statePlan->mapIndex;
    out->mapX = statePlan->mapX;
    out->mapY = statePlan->mapY;
    if (statePlan->groupIndex < 0) return 1;

    out->shouldUnlinkGroupFromSquare =
        statePlan->shouldUnlinkGroupFromSquare;
    out->shouldClearGroupHealth = statePlan->shouldClearGroupHealth;
    out->shouldClearGroupNext = statePlan->shouldClearGroupNext;
    out->shouldRemoveActiveGroupState =
        statePlan->shouldRemoveActiveGroupState;
    out->shouldDeleteGroupEvents = statePlan->shouldDeleteGroupEvents;
    out->groupThing = (unsigned short)(
        ((unsigned short)THING_TYPE_GROUP << 10) |
        ((unsigned short)statePlan->groupIndex & 0x03FFu));
    out->clearedNextThing = THING_NONE;

    /* ReDMCSB: GROUP.C F0189 lines 753-767 unlinks the GROUP thing,
     * clears GROUP.Next, and removes the active-group entry.  DM1 owns the
     * concrete apply receipt; M10 only performs the requested live writes. */
    return 1;
}

int dm1_v1_melee_killed_all_afterplay_receipt_f0190_pc34(
    const DM1_MeleeF0231AftermathApplyPlanPc34* aftermathApplyPlan,
    DM1_MeleeF0190KilledAllAfterplayReceiptPc34* out) {
    const DM1_MeleeF0190MutationDispatchPlanPc34* dispatch;
    const DM1_MeleeF0190KilledAllStatePlanPc34* statePlan;
    DM1_MeleeF0190KilledAllStateApplyPlanPc34 stateApply;
    int attack;

    if (!out) return 0;
    memset(out, 0, sizeof(*out));
    out->groupIndex = -1;
    out->mapIndex = -1;
    out->mapX = -1;
    out->mapY = -1;
    memset(&stateApply, 0, sizeof(stateApply));
    if (!aftermathApplyPlan || !aftermathApplyPlan->valid) return 0;

    dispatch = &aftermathApplyPlan->mutationDispatchPlan;
    if (!aftermathApplyPlan->shouldApplyMutationDispatch ||
        !dispatch->valid ||
        !dispatch->shouldApplyKilledAllSideEffects ||
        dispatch->shouldApplyKilledSomeState ||
        !aftermathApplyPlan->shouldCreateDeathSmoke) {
        return 1;
    }

    statePlan = &dispatch->killedAllStatePlan;
    if (!dm1_v1_melee_killed_all_state_apply_plan_f0190_pc34(
            statePlan, &stateApply) ||
        !stateApply.valid ||
        !stateApply.shouldUnlinkGroupFromSquare ||
        !stateApply.shouldRemoveActiveGroupState ||
        !stateApply.shouldDeleteGroupEvents) {
        return 1;
    }

    attack = aftermathApplyPlan->smokeCreateInput.attack;
    if (aftermathApplyPlan->smokeCreateInput.explosionType !=
            C040_EXPLOSION_SMOKE ||
        (attack != 110 && attack != 190 && attack != 255)) {
        return 1;
    }

    out->valid = 1;
    out->shouldPresentSourceSmoke = 1;
    out->requiresKilledAllMutationFirst = 1;
    out->shouldCommitKilledAllWorldMutation = 1;
    out->shouldSuppressReactionEvent = 1;
    out->shouldSuppressGroupLosMoveAfterDeath = 1;
    out->groupIndex = stateApply.groupIndex;
    out->mapIndex = stateApply.mapIndex;
    out->mapX = stateApply.mapX;
    out->mapY = stateApply.mapY;
    out->killedAllStateApplyPlan = stateApply;
    out->sourceSmokeCreateInput = aftermathApplyPlan->smokeCreateInput;

    /* ReDMCSB: GROUP.C F0190 lines 824-829 completes F0189 group deletion
     * before lines 907-917 append the C040 death smoke.  The killed-all
     * branch also suppresses F0231's follow-up C31 reaction, so no later
     * F0209/LoS group movement may be materialized for that group. */
    return 1;
}

int dm1_v1_melee_delete_group_receipt_f0189_pc34(
    const DM1_MeleeF0190KilledAllStatePlanPc34* statePlan,
    DM1_MeleeF0189DeleteGroupReceiptPc34* out) {
    DM1_MeleeF0190KilledAllStateApplyPlanPc34 apply;

    if (!out) return 0;
    memset(out, 0, sizeof(*out));
    memset(&apply, 0, sizeof(apply));
    if (!dm1_v1_melee_killed_all_state_apply_plan_f0190_pc34(
            statePlan, &apply)) {
        return 0;
    }

    out->valid = apply.valid;
    out->groupIndex = apply.groupIndex;
    out->mapIndex = apply.mapIndex;
    out->mapX = apply.mapX;
    out->mapY = apply.mapY;
    out->shouldUnlinkGroupFromSquare = apply.shouldUnlinkGroupFromSquare;
    out->shouldClearGroupHealth = apply.shouldClearGroupHealth;
    out->shouldClearGroupNext = apply.shouldClearGroupNext;
    out->shouldRemoveActiveGroupState = apply.shouldRemoveActiveGroupState;
    out->shouldDeleteGroupEvents = apply.shouldDeleteGroupEvents;
    out->groupThing = apply.groupThing;
    out->clearedNextThing = apply.clearedNextThing;
    out->sourceLineStart = 739;
    out->sourceLineEnd = 762;
    out->sourceSymbol = "F0189_GROUP_Delete";
    return 1;
}

static int dm1_v1_melee_event_creature_index_f0190_pc34(int eventType) {
    if (eventType >= DM1_EVENT_UPDATE_ASPECT_CREATURE_0 &&
        eventType < DM1_EVENT_UPDATE_BEHAVIOR_GROUP) {
        return eventType - DM1_EVENT_UPDATE_ASPECT_CREATURE_0;
    }
    if (eventType >= DM1_EVENT_UPDATE_BEHAVIOR_CREATURE_0 &&
        eventType <= DM1_EVENT_UPDATE_BEHAVIOR_CREATURE_3) {
        return eventType - DM1_EVENT_UPDATE_BEHAVIOR_CREATURE_0;
    }
    return -1;
}

static int dm1_v1_melee_champion_is_lucky_f0308_pc34(
    struct CombatantChampionSnapshot_Compat* champ,
    struct RngState_Compat* rng,
    int percentage,
    int* outRngCalls) {
    unsigned int randShort;
    unsigned int randPct;
    int luckCur;
    int luckMin;
    int luckMax;
    int luckNew;
    int isLucky = 0;
    int rngCalls = 0;
    if (outRngCalls) *outRngCalls = 0;
    if (!champ || !rng) return 0;

    /* Source (CHAMPION.C F0308 line 1140):
     *   if (M005_RANDOM(2) && (M002_RANDOM(100) > Percentage)) return TRUE;
     * Only that combined condition returns early WITHOUT touching luck.
     * When M005 hits but the percentage comparison fails, control falls
     * through to the luck branch below (which always rewrites Luck).  The
     * shared combat_champion_is_lucky mirrors this; keep this local F0231
     * copy structurally identical so their outcomes match seed-for-seed. */
    randShort = (unsigned int)F0732_COMBAT_RngRandom_Compat(rng, 2);
    rngCalls++;
    if (randShort != 0) {
        randPct = (unsigned int)F0732_COMBAT_RngRandom_Compat(rng, 100);
        rngCalls++;
        if (randPct > (unsigned int)percentage) {
            if (outRngCalls) *outRngCalls = rngCalls;
            return 1;  /* early TRUE; luck statistic is left untouched */
        }
    }
    luckCur = champ->statisticLuck;
    luckMin = champ->statisticLuckMin;
    luckMax = champ->statisticLuckMax;
    if (luckCur <= 0) {
        /* PC/I34E MEDIA722: Luck <= 0 forces non-lucky without draw. */
        isLucky = 0;
    } else {
        unsigned int r = (unsigned int)F0732_COMBAT_RngRandom_Compat(
            rng, (unsigned char)luckCur << 1);
        rngCalls++;
        isLucky = r > (unsigned int)percentage;
    }
    /* CHAMPION.C F0308:1138 rewrites Luck via F0026 with (minimum, luckNew,
     * maximum).  When maximum is 0 (or otherwise <= new) the F0026 clamp
     * still applies and the result becomes 0.  Do not short-circuit the
     * clamp on luckMax==0 — that leaves the illegal +2 in place and breaks
     * the F0308 "bounds luck to zero maximum" contract. */
    luckNew = isLucky ? luckCur - 2 : luckCur + 2;
    if (luckNew > luckMax) luckNew = luckMax;
    if (luckNew < luckMin) luckNew = luckMin;
    if (luckNew < 0) luckNew = 0;
    champ->statisticLuck = luckNew;
    if (outRngCalls) *outRngCalls = rngCalls;

    /* ReDMCSB: CHAMPION.C F0308 lines 1120-1155 uses the same two-stage
     * random/luck mutation path that F0231 calls after failed dex/random hit,
     * then F0026-bounds current luck to [minimum, maximum]. */
    return isLucky;
}

/* CHAMPION.C F0308 MEDIA722; inspected PC34 FIRES imageDFBC..E062.
 * DFF6 signed JG and E029/E02E/E047 CBW bind all three Luck bytes to
 * signed char. Keep encoded bytes in the snapshot for normal raw writeback.
 * The old local helper above remains the compatibility contract. */
/* The Atari ST, Amiga 2.x and FM Towns builds. */
static int melee_source_media009(const DM1_MeleeNativeSourceInputPc34* source)
{
    return source->edition == DM1_MELEE_EDITION_ATARI_AMIGA2 ||
        source->edition == DM1_MELEE_EDITION_FMTOWNS ||
        source->edition == DM1_MELEE_EDITION_THERON;
}

static int melee_lucky_for_source_pc34(
    struct CombatantChampionSnapshot_Compat* champion,
    struct RngState_Compat* rng, int percentage, int* calls, int unsignedLuck)
{
    int lucky=0, current, minimum, maximum, next;
    *calls=1;
    if (F0732_COMBAT_RngRandom_Compat(rng,2)) {
        ++*calls;
        if (F0732_COMBAT_RngRandom_Compat(rng,100)>percentage) return 1;
    }
    current=(int8_t)(uint8_t)champion->statisticLuck;
    minimum=(int8_t)(uint8_t)champion->statisticLuckMin;
    maximum=(int8_t)(uint8_t)champion->statisticLuckMax;
    if (unsignedLuck) {
        /* MEDIA029 reads unsigned bytes and does not double Luck. */
        current=(uint8_t)champion->statisticLuck;
        minimum=(uint8_t)champion->statisticLuckMin;
        maximum=(uint8_t)champion->statisticLuckMax;
    }
    if (current>0) {
        ++*calls;
        lucky=F0732_COMBAT_RngRandom_Compat(rng,
            unsignedLuck?current:(int)((unsigned)current<<1))>percentage;
    }
    next=current+(lucky?-2:2);
    /* Original F0026 tests the lower bound first, then the upper bound. */
    next=next<minimum?minimum:next>maximum?maximum:next;
    champion->statisticLuck=(uint8_t)next;
    return lucky;
}

static int melee_timeline_cleanup_plan_f0190_policy(
    const DM1_MeleeF0190TimelineCleanupInputPc34* in,
    DM1_MeleeF0190TimelineCleanupPlanPc34* out, int sourceI34E) {
    int eventCreatureIndex;
    if (!out) return 0;
    memset(out, 0, sizeof(*out));
    out->shouldKeepEvent = 1;
    out->newEventType = -1;
    out->eventCreatureIndex = -1;
    if (!in) return 0;
    if (in->killedCreatureIndex < 0 || in->killedCreatureIndex > 3) return 0;

    out->valid = 1;
    out->newEventType = in->eventType;
    if (in->eventKind != TIMELINE_EVENT_CREATURE_REACTION) return 1;
    if (in->eventMapIndex != in->targetMapIndex ||
        in->eventMapX != in->targetMapX ||
        in->eventMapY != in->targetMapY) {
        return 1;
    }

    eventCreatureIndex =
        dm1_v1_melee_event_creature_index_f0190_pc34(in->eventType);
    /* GROUP.C F0190:852,865-881; I34E FIRES body62f0..633b:
     * unsigned (37-38) becomes65535, so C37 decrements to C36.
     * Caller retains partial-death/ATTACK policy; map/location checked above.
     * Preserve every payload field: original changes Type only. */
    if (sourceI34E && in->eventType == DM1_EVENT_UPDATE_BEHAVIOR_GROUP)
        eventCreatureIndex = 65535;
    out->eventCreatureIndex = eventCreatureIndex;
    if (eventCreatureIndex < 0) return 1;
    if (eventCreatureIndex == in->killedCreatureIndex) {
        out->shouldKeepEvent = 0;
        return 1;
    }
    if (eventCreatureIndex > in->killedCreatureIndex) {
        out->newEventType = in->eventType - 1;
    }

    /* ReDMCSB: GROUP.C F0190 lines 848-872 scans C33-C36 aspect and C38-C41
     * behavior events on the killed group square, deletes the killed creature's
     * event, and decrements later creature event types after group compaction. */
    return 1;
}

static int melee_timeline_cleanup_batch_plan_f0190_policy(
    const DM1_MeleeF0190TimelineCleanupBatchInputPc34* in,
    DM1_MeleeF0190TimelineCleanupBatchPlanPc34* out, int sourceI34E) {
    int readIndex;
    int writeIndex = 0;

    if (!out) return 0;
    memset(out, 0, sizeof(*out));
    if (!in) return 0;
    if (in->eventCount < 0 || in->eventCount > TIMELINE_QUEUE_STORAGE_CAPACITY) {
        return 0;
    }
    if (in->killedCreatureIndex < 0 || in->killedCreatureIndex > 3) {
        return 0;
    }

    out->valid = 1;
    out->oldEventCount = in->eventCount;
    for (readIndex = 0; readIndex < in->eventCount; ++readIndex) {
        struct TimelineEvent_Compat ev = in->events[readIndex];
        DM1_MeleeF0190TimelineCleanupInputPc34 cleanupIn;
        DM1_MeleeF0190TimelineCleanupPlanPc34 cleanupPlan;

        memset(&cleanupIn, 0, sizeof(cleanupIn));
        memset(&cleanupPlan, 0, sizeof(cleanupPlan));
        cleanupIn.eventKind = ev.kind;
        cleanupIn.eventMapIndex = ev.mapIndex;
        cleanupIn.eventMapX = ev.mapX;
        cleanupIn.eventMapY = ev.mapY;
        cleanupIn.eventType = ev.aux2;
        cleanupIn.targetMapIndex = in->targetMapIndex;
        cleanupIn.targetMapX = in->targetMapX;
        cleanupIn.targetMapY = in->targetMapY;
        cleanupIn.killedCreatureIndex = in->killedCreatureIndex;

        if (melee_timeline_cleanup_plan_f0190_policy(
                &cleanupIn, &cleanupPlan, sourceI34E) &&
            cleanupPlan.valid) {
            if (!cleanupPlan.shouldKeepEvent) {
                ++out->deletedEventCount;
                continue;
            }
            ev.aux2 = cleanupPlan.newEventType;
        }
        out->events[writeIndex++] = ev;
    }
    out->newEventCount = writeIndex;

    /* ReDMCSB: GROUP.C F0190 lines 848-872 compacts the timeline after
     * deleting/shifting killed-creature aspect/behavior events.  DM1 owns the
     * compacted event list; M10 only copies it back to the queue. */
    return 1;
}

int dm1_v1_melee_timeline_cleanup_plan_f0190_pc34(
    const DM1_MeleeF0190TimelineCleanupInputPc34* in,
    DM1_MeleeF0190TimelineCleanupPlanPc34* out) {
    return melee_timeline_cleanup_plan_f0190_policy(in, out, 0);
}

int dm1_v1_melee_timeline_cleanup_plan_f0190_source_i34e(
    const DM1_MeleeF0190TimelineCleanupInputPc34* in,
    DM1_MeleeF0190TimelineCleanupPlanPc34* out) {
    return melee_timeline_cleanup_plan_f0190_policy(in, out, 1);
}

int dm1_v1_melee_timeline_cleanup_batch_plan_f0190_pc34(
    const DM1_MeleeF0190TimelineCleanupBatchInputPc34* in,
    DM1_MeleeF0190TimelineCleanupBatchPlanPc34* out) {
    return melee_timeline_cleanup_batch_plan_f0190_policy(in, out, 0);
}

int dm1_v1_melee_timeline_cleanup_batch_plan_f0190_source_i34e(
    const DM1_MeleeF0190TimelineCleanupBatchInputPc34* in,
    DM1_MeleeF0190TimelineCleanupBatchPlanPc34* out) {
    return melee_timeline_cleanup_batch_plan_f0190_policy(in, out, 1);
}

int dm1_v1_melee_mutation_dispatch_plan_f0190_pc34(
    const DM1_MeleeF0190MutationDispatchInputPc34* in,
    DM1_MeleeF0190MutationDispatchPlanPc34* out) {
    DM1_MeleeF0190PossessionDropInputPc34 dropIn;
    DM1_MeleeF0190KilledSomeStateInputPc34 killedSomeIn;
    DM1_MeleeF0190KilledAllStateInputPc34 killedAllIn;

    if (!out) return 0;
    memset(out, 0, sizeof(*out));
    if (!in) return 0;

    out->valid = 1;
    if (in->outcome != COMBAT_OUTCOME_KILLED_SOME_CREATURES &&
        in->outcome != COMBAT_OUTCOME_KILLED_ALL_CREATURES) {
        return 1;
    }

    memset(&dropIn, 0, sizeof(dropIn));
    dropIn.outcome = in->outcome;
    dropIn.creatureType = in->creatureType;
    dropIn.creatureAttributes = in->creatureAttributes;
    dropIn.killedCell = in->killedCell;
    dropIn.mapIndex = in->mapIndex;
    dropIn.mapX = in->mapX;
    dropIn.mapY = in->mapY;
    if (!dm1_v1_melee_possession_drop_plan_f0190_pc34(
            &dropIn, &out->possessionDropPlan)) {
        memset(out, 0, sizeof(*out));
        return 0;
    }
    out->shouldDropPossessions =
        out->possessionDropPlan.shouldDropGroupFixedPossessions ||
        out->possessionDropPlan.shouldDropGroupSlotPossessions ||
        out->possessionDropPlan.shouldDropCreatureFixedPossessions;

    memset(&killedSomeIn, 0, sizeof(killedSomeIn));
    killedSomeIn.outcome = in->outcome;
    killedSomeIn.groupBehavior = in->groupBehavior;
    killedSomeIn.groupIndex = in->groupIndex;
    killedSomeIn.killedCreatureIndex = in->killedCreatureIndex;
    killedSomeIn.originalGroupCount = in->originalGroupCount;
    killedSomeIn.mapIndex = in->mapIndex;
    killedSomeIn.mapX = in->mapX;
    killedSomeIn.mapY = in->mapY;
    killedSomeIn.partyMapIndex = in->partyMapIndex;
    killedSomeIn.partyMapX = in->partyMapX;
    killedSomeIn.partyMapY = in->partyMapY;
    killedSomeIn.creatureType = in->creatureType;
    killedSomeIn.creatureProperties = in->creatureProperties;
    if (!dm1_v1_melee_killed_some_state_plan_f0190_pc34(
            &killedSomeIn, &out->killedSomeStatePlan)) {
        memset(out, 0, sizeof(*out));
        return 0;
    }
    out->shouldApplyKilledSomeState =
        out->killedSomeStatePlan.shouldCleanupCreatureEvents ||
        out->killedSomeStatePlan.shouldEvaluateFear;

    memset(&killedAllIn, 0, sizeof(killedAllIn));
    killedAllIn.outcome = in->outcome;
    killedAllIn.groupIndex = in->groupIndex;
    killedAllIn.targetMapIndex = in->mapIndex;
    killedAllIn.targetMapX = in->mapX;
    killedAllIn.targetMapY = in->mapY;
    if (!dm1_v1_melee_killed_all_state_plan_f0190_pc34(
            &killedAllIn, &out->killedAllStatePlan)) {
        memset(out, 0, sizeof(*out));
        return 0;
    }
    out->shouldApplyKilledAllSideEffects =
        out->killedAllStatePlan.shouldUnlinkGroupFromSquare ||
        out->killedAllStatePlan.shouldClearGroupHealth ||
        out->killedAllStatePlan.shouldClearGroupNext ||
        out->killedAllStatePlan.shouldRemoveActiveGroupState ||
        out->killedAllStatePlan.shouldDeleteGroupEvents;

    /* ReDMCSB: GROUP.C F0190 lines 824-917 orders possession drops,
     * killed-some event/fear cleanup, killed-all group deletion, and death
     * smoke around the same damage outcome.  This receipt keeps branch
     * dispatch in DM1 while M10 only materializes the requested mutations. */
    return 1;
}

int dm1_v1_melee_aftermath_mutation_dispatch_plan_f0231_pc34(
    const DM1_MeleeF0231AftermathPlanPc34* aftermathPlan,
    DM1_MeleeF0190MutationDispatchPlanPc34* out) {
    DM1_MeleeF0190MutationDispatchInputPc34 in;

    if (!out) return 0;
    memset(out, 0, sizeof(*out));
    if (!aftermathPlan || !aftermathPlan->valid) return 0;

    memset(&in, 0, sizeof(in));
    in.outcome = aftermathPlan->mutationOutcome;
    in.groupIndex = aftermathPlan->mutationGroupIndex;
    in.groupBehavior = aftermathPlan->mutationGroupBehavior;
    in.killedCreatureIndex = aftermathPlan->mutationKilledCreatureIndex;
    in.originalGroupCount = aftermathPlan->mutationOriginalGroupCount;
    in.creatureType = aftermathPlan->mutationCreatureType;
    in.creatureAttributes = aftermathPlan->mutationCreatureAttributes;
    in.creatureProperties = aftermathPlan->mutationCreatureProperties;
    in.killedCell = aftermathPlan->mutationKilledCell;
    in.mapIndex = aftermathPlan->mutationMapIndex;
    in.mapX = aftermathPlan->mutationMapX;
    in.mapY = aftermathPlan->mutationMapY;
    in.partyMapIndex = aftermathPlan->mutationPartyMapIndex;
    in.partyMapX = aftermathPlan->mutationPartyMapX;
    in.partyMapY = aftermathPlan->mutationPartyMapY;

    /* ReDMCSB: PROJEXPL.C F0231 hands the F0190 aftermath facts directly to
     * GROUP.C F0190.  Keep the F0231-to-F0190 transport in DM1, not M10. */
    return dm1_v1_melee_mutation_dispatch_plan_f0190_pc34(&in, out);
}

int dm1_v1_melee_aftermath_apply_plan_f0231_pc34(
    const DM1_MeleeF0231AftermathPlanPc34* aftermathPlan,
    DM1_MeleeF0231AftermathApplyPlanPc34* out) {
    if (!out) return 0;
    memset(out, 0, sizeof(*out));
    out->killNotifyGroupIndex = -1;
    out->killNotifyCreatureIndex = -1;
    out->reactionGroupIndex = -1;
    if (!aftermathPlan || !aftermathPlan->valid) return 0;

    out->valid = 1;
    out->shouldCreateDeathSmoke = aftermathPlan->shouldCreateDeathSmoke;
    if (out->shouldCreateDeathSmoke) {
        out->smokeCreateInput = aftermathPlan->smokeCreateInput;
    }

    if (aftermathPlan->shouldDropPossessions ||
        aftermathPlan->shouldApplyKilledSomeState ||
        aftermathPlan->shouldApplyKilledAllSideEffects) {
        if (!dm1_v1_melee_aftermath_mutation_dispatch_plan_f0231_pc34(
                aftermathPlan, &out->mutationDispatchPlan)) {
            memset(out, 0, sizeof(*out));
            return 0;
        }
        out->shouldApplyMutationDispatch =
            out->mutationDispatchPlan.valid &&
            (out->mutationDispatchPlan.shouldDropPossessions ||
             out->mutationDispatchPlan.shouldApplyKilledSomeState ||
             out->mutationDispatchPlan.shouldApplyKilledAllSideEffects);
    }

    if (!dm1_v1_melee_aftermath_raw_group_writeback_plan_f0231_pc34(
            aftermathPlan, &out->rawGroupWritebackPlan)) {
        memset(out, 0, sizeof(*out));
        return 0;
    }
    out->shouldWriteRawGroup =
        out->rawGroupWritebackPlan.valid &&
        out->rawGroupWritebackPlan.shouldWriteRawGroup;

    out->shouldEmitKillNotify = aftermathPlan->shouldEmitKillNotify;
    if (out->shouldEmitKillNotify) {
        out->killNotifyGroupIndex = aftermathPlan->killNotifyGroupIndex;
        out->killNotifyCreatureIndex =
            aftermathPlan->killNotifyCreatureIndex;
        out->killNotifyOutcome = aftermathPlan->killNotifyOutcome;
        out->killNotifyCreatureType =
            aftermathPlan->killNotifyCreatureType;
    }

    out->shouldScheduleReaction = aftermathPlan->shouldScheduleReaction;
    if (out->shouldScheduleReaction) {
        out->reactionFireAtTick = aftermathPlan->reactionFireAtTick;
        out->reactionMapIndex = aftermathPlan->reactionMapIndex;
        out->reactionMapX = aftermathPlan->reactionMapX;
        out->reactionMapY = aftermathPlan->reactionMapY;
        out->reactionGroupIndex = aftermathPlan->reactionGroupIndex;
        out->reactionCreatureType = aftermathPlan->reactionCreatureType;
        out->reactionEventKind = aftermathPlan->reactionEventKind;
    }

    /* ReDMCSB: PROJEXPL.C F0231 lines 1534-1549 and GROUP.C F0190 lines
     * 824-917 pair death smoke, mutation dispatch, raw group writeback, kill
     * notification, and reaction scheduling after melee damage.  DM1 owns
     * the combined apply receipt; M10 only materializes it. */
    return 1;
}

int dm1_v1_melee_mutation_dispatch_apply_plan_f0190_pc34(
    const DM1_MeleeF0190MutationDispatchPlanPc34* dispatchPlan,
    DM1_MeleeF0190MutationDispatchApplyPlanPc34* out) {
    if (!out) return 0;
    memset(out, 0, sizeof(*out));
    if (!dispatchPlan || !dispatchPlan->valid) return 0;

    out->valid = 1;
    out->shouldDropPossessions = dispatchPlan->shouldDropPossessions;
    out->shouldApplyKilledSomeState =
        dispatchPlan->shouldApplyKilledSomeState;
    out->shouldApplyKilledAllSideEffects =
        dispatchPlan->shouldApplyKilledAllSideEffects;
    out->possessionDropPlan = dispatchPlan->possessionDropPlan;
    out->killedSomeStatePlan = dispatchPlan->killedSomeStatePlan;
    out->killedAllStatePlan = dispatchPlan->killedAllStatePlan;
    if (out->shouldApplyKilledSomeState &&
        out->killedSomeStatePlan.valid &&
        out->killedSomeStatePlan.shouldEvaluateFear) {
        out->shouldEvaluateFear = 1;
    }

    /* ReDMCSB: GROUP.C F0190 lines 824-917 owns the ordered mutation
     * materialization gates after damage.  DM1 returns one dispatch apply
     * receipt so M10 no longer reads the raw dispatch booleans directly. */
    return 1;
}

int dm1_v1_melee_mutation_dispatch_fear_roll_plan_f0190_pc34(
    const DM1_MeleeF0190MutationDispatchPlanPc34* dispatchPlan,
    DM1_MeleeF0190FearRollPlanPc34* out) {
    if (!out) return 0;
    memset(out, 0, sizeof(*out));
    if (!dispatchPlan || !dispatchPlan->valid ||
        !dispatchPlan->shouldApplyKilledSomeState ||
        !dispatchPlan->killedSomeStatePlan.valid) {
        return 0;
    }

    out->valid = 1;
    if (!dispatchPlan->killedSomeStatePlan.shouldEvaluateFear) return 1;
    out->shouldEvaluateFear = 1;
    out->originalGroupCount =
        dispatchPlan->killedSomeStatePlan.originalGroupCount;
    out->fearContext = dispatchPlan->killedSomeStatePlan.fearContext;

    /* ReDMCSB: GROUP.C F0190 lines 873-889 evaluates fear only for the
     * killed-some ATTACK branch.  The dispatch receipt owns that gate. */
    return 1;
}

int dm1_v1_melee_mutation_dispatch_fear_apply_plan_f0190_pc34(
    const DM1_MeleeF0190MutationDispatchPlanPc34* dispatchPlan,
    int shouldFlee,
    int fleeDelay,
    DM1_MeleeF0190KilledSomeStatePlanPc34* out) {
    if (!out) return 0;
    memset(out, 0, sizeof(*out));
    if (!dispatchPlan || !dispatchPlan->valid ||
        !dispatchPlan->shouldApplyKilledSomeState ||
        !dispatchPlan->killedSomeStatePlan.valid) {
        return 0;
    }

    /* ReDMCSB: GROUP.C F0190 lines 887-889 applies the fear result after the
     * F0190 dispatch gate; M10 only materializes the returned writeback. */
    return dm1_v1_melee_killed_some_fear_apply_from_state_plan_f0190_pc34(
        &dispatchPlan->killedSomeStatePlan, shouldFlee, fleeDelay, out);
}

static int melee_resolve_damage_internal(
    struct CombatantChampionSnapshot_Compat* attacker,
    const struct WeaponProfile_Compat* weapon,
    const struct CombatantCreatureSnapshot_Compat* defender,
    struct RngState_Compat* rng,
    struct CombatResult_Compat* out,
    const DM1_MeleeNativeSourceInputPc34* source) {
    DM1_MeleeF0231DamageGateInputPc34 gateIn;
    DM1_MeleeF0231DamageGatePlanPc34 gatePlan;
    int doubledMapDifficulty;
    int nonMaterial;
    int rand1;
    int rand2;
    int dexThreshold;
    int dexOk;
    int rand2IsZero;
    int luckyHit;
    int baseDamage;
    int bonus;
    int defense;
    int damage0;
    int r;
    int delta;
    int d1;
    int d2;
    int skillRoll;
    /* Theron's Quest, file offset 0x8EB6 of every dungeon. */
    int theron = source && source->edition == DM1_MELEE_EDITION_THERON;
    if (!out) return 0;
    memset(out, 0, sizeof(*out));
    out->outcome = COMBAT_OUTCOME_MISS;
    out->creatureSlotRemoved = -1;
    out->followupEventKind = TIMELINE_EVENT_CREATURE_TICK;
    if (!attacker || !weapon || !defender || !rng) return 0;

    memset(&gateIn, 0, sizeof(gateIn));
    memset(&gatePlan, 0, sizeof(gatePlan));
    gateIn.championIndex = attacker->championIndex;
    gateIn.championCurrentHealth = attacker->currentHealth;
    gateIn.creatureType = defender->creatureType;
    gateIn.creatureDexterity = defender->dexterity;
    /* MEDIA720 alone skips the attack for dexterity 255. */
    if (source && melee_source_media009(source)) gateIn.creatureDexterity = 0;
    gateIn.creatureAttributes = defender->attributes;
    gateIn.isCandidateInvulnerable = defender->isCandidateInvulnerable;
    gateIn.actionHitProbability = weapon->hitProbability;
    (void)dm1_v1_melee_damage_gate_plan_f0231_pc34(&gateIn, &gatePlan);
    if (!gatePlan.valid) return 0;
    if (gatePlan.shouldReturnResolved) {
        out->outcome = gatePlan.resolvedOutcome;
        return 1;
    }

    doubledMapDifficulty = defender->doubledMapDifficulty;
    nonMaterial =
        (defender->attributes & DM1_MELEE_CREATURE_ATTR_NON_MATERIAL_PC34) != 0;

    /* PROJEXPL.C F0231:1488 and actual PC34 image29C4..29EE:
     * F0311(base8, F0309, upper8, lower8) precedes threshold RANDOM32.
     * Legacy snapshots intentionally keep their previous no-F0311 contract. */
    {
        int dexterity = attacker->dexterity;
        if (source) {
            int high, low;
            if (source->maximumLoad <= 0) return 0;
            dexterity = source->currentDexterity +
                F0732_COMBAT_RngRandom_Compat(rng, 8);
            dexterity -= (int)(((long)(dexterity >> 1) * source->load) /
                               source->maximumLoad);
            /* MEDIA609 */
            if (dexterity < 2 && !melee_source_media009(source)) dexterity = 2;
            if (source->resting) dexterity >>= 1;
            high = 100 - F0732_COMBAT_RngRandom_Compat(rng, 8);
            low = 1 + F0732_COMBAT_RngRandom_Compat(rng, 8);
            if (!theron) dexterity >>= 1;
            if (dexterity < low) dexterity = low;
            if (dexterity > high) dexterity = high;
            out->rngCallCount += 3;
        }
        rand1 = F0732_COMBAT_RngRandom_Compat(rng, 32);
        out->rngCallCount++;
        dexThreshold = rand1 + defender->dexterity + doubledMapDifficulty - 16;
        /* MEDIA722: darkness. */
        if (source && !melee_source_media009(source))
            dexThreshold += source->paletteIndex << 1;
        /* PC34 FIRES image29EE CMP/29F0 JA: unsigned WORD comparison.
         * A negative threshold wraps; legacy int snapshots keep old policy. */
        if (theron) dexThreshold = ((dexThreshold + 16) & 0xFF) - 16;
        dexOk = source && !theron && source->edition != DM1_MELEE_EDITION_FMTOWNS ? ((uint16_t)dexterity > (uint16_t)dexThreshold)
                       : dexterity > dexThreshold;
    }

    rand2 = 1;
    rand2IsZero = 0;
    if (!dexOk) {
        rand2 = F0732_COMBAT_RngRandom_Compat(rng, 4);
        out->rngCallCount++;
        rand2IsZero = rand2 == 0;
    }
    luckyHit = 0;
    if (!dexOk && !rand2IsZero) {
        int luckyRngCalls = 0;
        int lucky = source ? melee_lucky_for_source_pc34(
            attacker, rng, 75-gatePlan.normalizedHitProbability, &luckyRngCalls,
            melee_source_media009(source))
            : dm1_v1_melee_champion_is_lucky_f0308_pc34(
                attacker, rng, 75-gatePlan.normalizedHitProbability, &luckyRngCalls);
        out->rngCallCount += luckyRngCalls;
        if (lucky) {
            luckyHit = 1;
            out->luckyHit = 1;
        }
    }

    if (!(dexOk || rand2IsZero || luckyHit)) {
        goto done;
    }

    out->hitLanded = 1;
    out->rawAttackRoll = rand1;
    baseDamage = attacker->strengthActionHand;
    if (source) {
        DM1_MeleeF0312StrengthInputPc34 strength = source->strength;
        DM1_MeleeF0312StrengthPlanPc34 plan;
        int value;
        /* F0312 only after successful hit gate (actual image2A1E). */
        strength.random16 = theron ? DM1_TheronStrengthRoll_Compat(rng)
            : F0732_COMBAT_RngRandom_Compat(rng, 16);
        out->rngCallCount++;
        strength.maximumLoad = source->maximumLoad;
        /* F0140 weight applies to every held object, not just C05 weapons.
         * The existing arithmetic plan gates weight with this legacy flag;
         * zero only the weapon additions for a genuine non-weapon. */
        if (!strength.hasActionHandWeapon) {
            strength.weaponStrength = 0;
            strength.weaponSkillBonus = 0;
        }
        strength.hasActionHandWeapon = 1;
        if (!dm1_v1_melee_strength_plan_f0312_pc34(&strength, &plan)) return 0;
        value = F0306_CHAMPION_GetStaminaAdjustedValueForSource_Compat(
            strength.currentStamina, strength.maximumStamina >> 1,
            theron ? DM1_TheronHandStrength_Compat(
                strength.random16 + strength.championStrength,
                strength.maximumLoad, strength.objectWeight)
                : plan.strengthBeforeStamina, source->firstOperandFirst);
        if (strength.actionHandWounded) value >>= 1;
        if (!theron) value >>= 1;
        if (value < 0) value = 0;
        if (value > 100) value = 100;
        baseDamage = value;
    }
    if (baseDamage == 0) {
        damage0 = 0;
        goto weak_branch;
    }

    bonus = F0732_COMBAT_RngRandom_Compat(rng, (baseDamage >> 1) + 1);
    out->rngCallCount++;
    baseDamage += bonus;
    baseDamage = (baseDamage * weapon->damageFactor) >> 5;

    defense = F0732_COMBAT_RngRandom_Compat(rng, 32) +
              defender->defense + doubledMapDifficulty;
    out->rngCallCount++;
    if (attacker->actionHandIcon == COMBAT_ICON_DIAMOND_EDGE) {
        defense -= defense >> 2;
    } else if (attacker->actionHandIcon ==
               COMBAT_ICON_HARDCLEAVE_EXECUTIONER) {
        defense -= defense >> 3;
    }
    out->defenseRoll = defense;

    damage0 = F0732_COMBAT_RngRandom_Compat(rng, 32) +
              baseDamage - defense;
    out->rngCallCount++;
    if (damage0 <= 1) {
weak_branch:
        r = F0732_COMBAT_RngRandom_Compat(rng, 4);
        out->rngCallCount++;
        if (r == 0) {
            out->hitLanded = 0;
            out->damageApplied = 0;
            out->outcome = COMBAT_OUTCOME_MISS;
            goto done;
        }
        baseDamage = r + 1;
        delta = F0732_COMBAT_RngRandom_Compat(rng, 16);
        out->rngCallCount++;
        damage0 += delta;
        /* Legacy counted this conditional sample only when it was true.
         * Native diagnostic counts every actual draw, including false; RNG
         * state and legacy API behavior are unchanged. */
        int recovered = damage0 > 0;
        if (!recovered) {
            recovered = F0732_COMBAT_RngRandom_Compat(rng, 2) != 0;
            if (source) out->rngCallCount++;
        }
        if (recovered) {
            if (!source && damage0 <= 0) {
                out->rngCallCount++;
            }
            baseDamage += F0732_COMBAT_RngRandom_Compat(rng, 4);
            out->rngCallCount++;
            if (F0732_COMBAT_RngRandom_Compat(rng, 4) == 0) {
                out->rngCallCount++;
                delta = F0732_COMBAT_RngRandom_Compat(rng, 16);
                out->rngCallCount++;
                if (damage0 + delta > 0) {
                    baseDamage += damage0 + delta;
                }
                out->wasCritical = 1;
            } else {
                out->rngCallCount++;
            }
        }
    } else {
        baseDamage = damage0;
    }

    baseDamage >>= 1;
    d1 = F0732_COMBAT_RngRandom_Compat(rng, baseDamage > 0 ? baseDamage : 1);
    out->rngCallCount++;
    d2 = F0732_COMBAT_RngRandom_Compat(rng, 4);
    out->rngCallCount++;
    baseDamage += d1 + d2;
    d1 = F0732_COMBAT_RngRandom_Compat(rng, baseDamage > 0 ? baseDamage : 1);
    out->rngCallCount++;
    baseDamage += d1;
    baseDamage >>= 2;
    baseDamage += F0732_COMBAT_RngRandom_Compat(rng, 4) + 1;
    out->rngCallCount++;

    if (attacker->actionHandIcon == COMBAT_ICON_VORPAL_BLADE && !nonMaterial) {
        baseDamage >>= 1;
        if (baseDamage == 0) {
            out->hitLanded = 0;
            out->damageApplied = 0;
            out->outcome = COMBAT_OUTCOME_MISS;
            goto done;
        }
    }

    skillRoll = F0732_COMBAT_RngRandom_Compat(rng, 64);
    out->rngCallCount++;
    if (skillRoll < attacker->skillLevelAction) {
        baseDamage = (theron ? baseDamage : baseDamage + baseDamage) + 10;
    }
    if (baseDamage < 0) baseDamage = 0;
    out->damageApplied = baseDamage;
    out->outcome = baseDamage > 0 ? COMBAT_OUTCOME_HIT_DAMAGE
                                  : COMBAT_OUTCOME_HIT_NO_DAMAGE;

done:
    out->followupEventAux0 = 110;
    /* ReDMCSB: PROJEXPL.C F0231 lines 1477-1534 owns the dex/random/luck
     * hit gate, damage RNG, weak branch, Vorpal halving, skill critical, and
     * final damage value.  DM1 keeps this source-shaped resolver local; CSB
     * can continue using shared F0735 for its separate runtime path. */
    return 1;
}

int dm1_v1_melee_resolve_damage_f0231_pc34(
    struct CombatantChampionSnapshot_Compat* attacker,
    const struct WeaponProfile_Compat* weapon,
    const struct CombatantCreatureSnapshot_Compat* defender,
    struct RngState_Compat* rng, struct CombatResult_Compat* out) {
    return melee_resolve_damage_internal(attacker, weapon, defender, rng, out, 0);
}

static int melee_resolve_runtime_internal(
    struct CombatantChampionSnapshot_Compat* attacker,
    const struct WeaponProfile_Compat* weapon,
    const struct CombatantCreatureSnapshot_Compat* defender,
    struct RngState_Compat* rng,
    const DM1_MeleeF0231ResolveRuntimeInputPc34* in,
    DM1_MeleeF0231ResolveRuntimePlanPc34* out,
    const DM1_MeleeNativeSourceInputPc34* source) {
    DM1_MeleeF0231RuntimeResultInputPc34 runtimeIn;
    if (!out) return 0;
    memset(out, 0, sizeof(*out));
    if (!in) return 0;
    if (!melee_resolve_damage_internal(
            attacker, weapon, defender, rng, &out->combatResult, source)) {
        return 0;
    }

    memset(&runtimeIn, 0, sizeof(runtimeIn));
    runtimeIn.championIndex = in->championIndex;
    runtimeIn.combatOutcome = out->combatResult.outcome;
    runtimeIn.damageApplied = out->combatResult.damageApplied;
    runtimeIn.groupIndex = in->groupIndex;
    runtimeIn.creatureIndex = in->creatureIndex;
    runtimeIn.groupCount = in->groupCount;
    if (!dm1_v1_melee_runtime_result_plan_f0231_pc34(
            &runtimeIn, &out->runtimeResultPlan) ||
        !out->runtimeResultPlan.valid) {
        return 0;
    }

    /* ReDMCSB: PROJEXPL.C F0231 lines 1477-1547 resolves melee damage and
     * immediately routes to luck/stamina/XP/group-apply side effects.  Keep
     * that damage+runtime decision pair DM1-owned; M10 only applies returned
     * live mutations. */
    out->valid = 1;
    return 1;
}

int dm1_v1_melee_resolve_runtime_f0231_pc34(
    struct CombatantChampionSnapshot_Compat* attacker,
    const struct WeaponProfile_Compat* weapon,
    const struct CombatantCreatureSnapshot_Compat* defender,
    struct RngState_Compat* rng,
    const DM1_MeleeF0231ResolveRuntimeInputPc34* in,
    DM1_MeleeF0231ResolveRuntimePlanPc34* out) {
    return melee_resolve_runtime_internal(attacker, weapon, defender, rng, in, out, 0);
}
int dm1_v1_melee_resolve_runtime_f0231_for_source_pc34(
    struct CombatantChampionSnapshot_Compat* attacker,
    const struct WeaponProfile_Compat* weapon,
    const struct CombatantCreatureSnapshot_Compat* defender,
    struct RngState_Compat* rng,
    const DM1_MeleeF0231ResolveRuntimeInputPc34* in,
    const DM1_MeleeNativeSourceInputPc34* source,
    DM1_MeleeF0231ResolveRuntimePlanPc34* out) {
    if (!source || source->maximumLoad <= 0 || source->paletteIndex < 0 ||
        source->paletteIndex > 5) return 0;
    return melee_resolve_runtime_internal(attacker, weapon, defender, rng, in, out, source);
}

int dm1_v1_melee_apply_group_damage_f0190_pc34(
    const struct CombatResult_Compat* result,
    struct DungeonGroup_Compat* group,
    int creatureIndex,
    int* outOutcome) {
    DM1_MeleeF0190GroupDamageApplyPlanPc34 plan;
    if (!dm1_v1_melee_apply_group_damage_plan_f0190_pc34(
            result, group, creatureIndex, &plan) ||
        !plan.valid) {
        return 0;
    }
    if (outOutcome) *outOutcome = plan.outcome;
    return plan.shouldApplyDamage;
}

int dm1_v1_melee_apply_group_damage_plan_f0190_pc34(
    const struct CombatResult_Compat* result,
    struct DungeonGroup_Compat* group,
    int creatureIndex,
    DM1_MeleeF0190GroupDamageApplyPlanPc34* out) {
    int outcome = COMBAT_OUTCOME_INVALID;
    if (!out) return 0;
    memset(out, 0, sizeof(*out));
    out->killedCell = EXPLOSION_CELL_CENTERED;
    out->outcome = COMBAT_OUTCOME_INVALID;
    if (!result || !group || creatureIndex < 0 || creatureIndex > (int)group->count) {
        return 0;
    }
    out->valid = 1;
    out->originalGroupCount = (int)group->count;
    out->killedCell =
        dm1_v1_group_creature_cell_f0190_pc34(group, creatureIndex);
    out->damageApplied = result->damageApplied;
    if (result->damageApplied <= 0) {
        out->outcome = result->outcome;
        return 1;
    }

    /* ReDMCSB: PROJEXPL.C F0231 line 1533 applies final damage through
     * GROUP.C F0190.  GROUP.C F0190 lines 787-917 reads the original group
     * count/cell before mutating health, compacting survivors, dropping death
     * smoke/possessions, and returning the killed-some/killed-all outcome.
     * Firestaff still uses the shared compact group-slot mutator for DM1/CSB,
     * but this DM1 receipt owns the F0231->F0190 apply gate and facts M10 must
     * consume after mutation. */
    if (!F0738_COMBAT_ApplyDamageToGroup_Compat(
            result, group, creatureIndex, &outcome)) {
        out->outcome = COMBAT_OUTCOME_INVALID;
        return 0;
    }
    out->shouldApplyDamage = 1;
    out->outcome = outcome;
    return 1;
}

int dm1_v1_melee_disrupt_material_gate_plan_f0402_pc34(
    const DM1_MeleeDisruptMaterialGateInputPc34* in,
    DM1_MeleeDisruptMaterialGatePlanPc34* out) {
    if (!out) return 0;
    memset(out, 0, sizeof(*out));
    out->combatOutcome = COMBAT_OUTCOME_INVALID;
    if (!in) return 0;
    if (in->actionIndex < 0 ||
        in->actionIndex >= DM1_GRAPHIC560_ACTION_COUNT) {
        return 0;
    }

    out->valid = 1;
    if (in->actionIndex != DM1_ACTION_DISRUPT) {
        return 1;
    }

    /* ReDMCSB: MENU.C F0402 lines 1042-1043 rejects DISRUPT before F0231
     * unless F0144 reports MASK0x0040_NON_MATERIAL for the target group. */
    if ((in->targetCreatureAttributes &
         DM1_MELEE_CREATURE_ATTR_NON_MATERIAL_PC34) == 0) {
        out->blocked = 1;
        out->damage = 0;
        out->combatOutcome = COMBAT_OUTCOME_INVALID;
    }
    return 1;
}
