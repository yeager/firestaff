/*
 * Combat / damage resolver data layer for ReDMCSB PC 3.4 — Phase 13 of M10.
 *
 * Pure resolvers for champion<->creature melee, damage application
 * primitives, deterministic RNG, and a timeline-event builder bridging
 * into the phase 12 queue.
 *
 * See PHASE13_PLAN.md for the authoritative scope + algorithm spec.
 *
 * Design rules this file honours:
 *   - NO globals, NO hidden state — every call takes (inputs, out) only.
 *   - NO IO, NO UI, NO sound hooks.
 *   - Caller supplies snapshots and an RngState_Compat; nothing is
 *     mutated except out-params.
 *   - MEDIA016 / PC LSB-first serialisation for every struct.
 *
 * F0308 IsLucky now matches ReDMCSB CHAMPION.C:1123-1155 including
 * the (unsigned char) truncation before the <<1 luck doubling.
 * Party shields use per-attack-type selection at snapshot time
 * (spellShieldDefense for C5, fireShieldDefense for C1).
 *
 * Skill-experience awards (F0304) are handled by the tick
 * orchestrator layer via F0849_LIFECYCLE_AddSkillExperience_Compat,
 * not by the combat resolver itself.
 */

#include <string.h>

#include "memory_combat_pc34_compat.h"
#include "memory_creature_ai_pc34_compat.h"  /* CREATURE_TYPE_COUNT, F0192 lookup table */

/* ==========================================================
 *  Internal helpers: LE int32 serialisation (same pattern as
 *  memory_timeline_pc34_compat.c).
 * ========================================================== */

static void write_i32_le(unsigned char* p, int value) {
    unsigned int u = (unsigned int)value;
    p[0] = (unsigned char)(u & 0xFF);
    p[1] = (unsigned char)((u >> 8) & 0xFF);
    p[2] = (unsigned char)((u >> 16) & 0xFF);
    p[3] = (unsigned char)((u >> 24) & 0xFF);
}

static int read_i32_le(const unsigned char* p) {
    unsigned int u =
        ((unsigned int)p[0]) |
        ((unsigned int)p[1] << 8) |
        ((unsigned int)p[2] << 16) |
        ((unsigned int)p[3] << 24);
    return (int)u;
}

static int group_get_packed_creature_value(int packed, int creatureIndex) {
    return (packed >> (creatureIndex << 1)) & 0x03;
}

static int group_set_packed_creature_value(
    int packed,
    int creatureIndex,
    int creatureValue)
{
    int shift = creatureIndex << 1;
    int mask = 0x03 << shift;
    packed &= ~mask;
    packed |= (creatureValue & 0x03) << shift;
    return packed;
}

/* ==========================================================
 *  Static lookup tables (mirrors of Fontanel CHAMPION.C globals).
 * ========================================================== */

/* Mirror of G0050_auc_Graphic562_WoundDefenseFactor.
 *
 * Source-locked to ReDMCSB DATA.C:427 (Atari ST) and DATA.C:1103
 * (Atari ST 2.0): { 5, 5, 4, 6, 3, 1 }.
 *
 * The previous Firestaff values { 0x15, 0x10, 0x1A, 0x1A, 0x12, 0x12 }
 * did NOT match ReDMCSB.  Corrected to the source-locked values
 * per TAB-06 (DM1 V1 functional-divergence-report.md).
 */
static const unsigned char WoundDefenseFactor[6] = {
    0x05, 0x05, 0x04, 0x06, 0x03, 0x01
};

/* DATA.C:887 G0024_auc_Graphic562_WoundProbabilityIndexToWoundMask. */
static const unsigned short WoundProbabilityIndexToWoundMask[4] = {
    COMBAT_WOUND_FEET, COMBAT_WOUND_LEGS, COMBAT_WOUND_TORSO, COMBAT_WOUND_HEAD
};

/* AttackSize_ToExplosionAttack — referenced by the PLAN for the future
 * explosion/smoke follow-up event (we populate followupEventAux0 only). */
static const unsigned char AttackSize_ToExplosionAttack[3] = {
    110, 190, 255
};

/* ==========================================================
 *  Group A — RNG (F0730–F0732).
 *
 *  DM1 PC 3.4 LCG matching ReDMCSB BASE.C F0027:1688-1695.
 *  CEDT002.C defines a different generator; it is not this game's oracle.
 *  Multiplier 0xBB40E62D, increment 11, extract (seed>>8)&0xFFFF.
 * ========================================================== */

int F0730_COMBAT_RngInit_Compat(
    struct RngState_Compat* rng,
    uint32_t seed)
{
    if (rng == 0) return 0;
    rng->seed = seed;
    return 1;
}

uint32_t F0731_COMBAT_RngNextRaw_Compat(
    struct RngState_Compat* rng)
{
    if (rng == 0) return 0;
    rng->seed = rng->seed * UINT32_C(0xBB40E62D) + UINT32_C(11);
    return rng->seed;
}

int F0732_COMBAT_RngRandom_Compat(
    struct RngState_Compat* rng,
    int modulus)
{
    uint32_t raw;
    uint32_t shifted;
    if (rng == 0) return 0;
    if (modulus <= 0) return 0;          /* NOTE: does not advance state (Invariant 16). */
    raw = F0731_COMBAT_RngNextRaw_Compat(rng);
    shifted = (raw >> 8) & 0xFFFF;
    return (int)(shifted % (uint32_t)modulus);
}

/* ==========================================================
 *  Group B — Defence helpers (F0733–F0734).
 * ========================================================== */

/* F0391 in Theron's Quest (file offset 0x6F5E) looks the defense up with the
 * row of the menu instead of the action, and takes the next entry of the byte
 * table as the high byte. The first row thus adds 36 * 256, the second 36 and
 * the third nothing. Returned as the signed word the champion keeps. */
int DM1_TheronActionDefenseBegin_Compat(int defense, int menuRow)
{
    int sum = (defense & 0xFFFF) + (menuRow == 0 ? 0x2400 : menuRow == 1 ? 36 : 0);
    sum &= 0xFFFF;
    return sum >= 0x8000 ? sum - 0x10000 : sum;
}

/* F0253 (0x9DE0) takes the action's own byte from the low byte. A borrow lowers
 * the high byte, and both become zero when that leaves it negative. So a hero
 * who used the first row stays hard to hurt afterwards. */
int DM1_TheronActionDefenseEnd_Compat(int defense, int actionDefense)
{
    int low = (defense & 0xFF) - (actionDefense & 0xFF);
    int high = (defense >> 8) & 0xFF;
    if (low < 0) {
        high = (high - 1) & 0xFF;
        if (high & 0x80) return 0;
        low &= 0xFF;
    }
    return ((high << 8) | low) - (high & 0x80 ? 0x10000 : 0);
}

int F0733_COMBAT_GetChampionWoundDefense_Compat(
    const struct CombatantChampionSnapshot_Compat* champ,
    int woundSlotIndex,
    int useSharpDefense,
    int* outDefense)
{
    int baseline;
    int adjusted;
    if (champ == 0 || outDefense == 0) return 0;
    if (woundSlotIndex < 0 || woundSlotIndex > 5) return 0;

    /* Baseline: caller-precomputed armour/shield contribution for that slot. */
    baseline = champ->woundDefense[woundSlotIndex];

    /* Vitality bonus (mirror of F0313 tail): ActionDefense + ShieldDefense +
     * Party.ShieldDefense are folded into partyShieldDefense at snapshot time.
     * The original also adds M002_RANDOM((vit>>3)+1); in the snapshot path we
     * bake the expected value (vit>>4) into a deterministic add so callers of
     * F0733 get a stable defence number without consuming the rng. The
     * resolver F0736 re-introduces stochasticity at the Attack roll instead. */
    adjusted = baseline + (champ->separateBodyShield ? champ->bodyShieldDefense : champ->partyShieldDefense);
    adjusted = adjusted + ((WoundDefenseFactor[woundSlotIndex] * champ->statisticVitality) >> 8);

    if (useSharpDefense) {
        adjusted = adjusted + (WoundDefenseFactor[woundSlotIndex] >> 1);
    }

    /* ReDMCSB CHAMPION.C F0313 lines 1375-1377 subtracts
     * `8 + M004_RANDOM(4)` when the target slot is already wounded.  F0733 is
     * the deterministic snapshot helper, so it applies the fixed source base
     * penalty here and leaves the random4 term to the future RNG-bearing path. */
    if ((champ->wounds & (1 << woundSlotIndex)) != 0) {
        adjusted = adjusted - 8;
    }

    /* ReDMCSB CHAMPION.C F0313 lines 1378-1382 halves resting defense, halves
     * the accumulated defense again, then calls F0026_MAIN_GetBoundedValue
     * with bounds 0..100. */
    if (champ->isResting) {
        adjusted = adjusted >> 1;
    }
    adjusted = adjusted >> 1;
    if (adjusted < 0) {
        adjusted = 0;
    } else if (adjusted > 100) {
        adjusted = 100;
    }

    *outDefense = adjusted;
    return 1;
}

int F0733b_COMBAT_GetChampionWoundDefenseRng_Compat(
    const struct CombatantChampionSnapshot_Compat* champ,
    int woundSlotIndex,
    int useSharpDefense,
    struct RngState_Compat* rng,
    int* outDefense,
    int* outRngCallCount)
{
    int adjusted;
    int vitalityModulus;
    int randomVitality;
    int rngCalls = 0;

    if (champ == 0 || rng == 0 || outDefense == 0) return 0;
    if (woundSlotIndex < 0 || woundSlotIndex > 5) return 0;

    /* ReDMCSB CHAMPION.C F0313 lines 1350-1354 starts the per-slot defense
     * with M002_RANDOM((Vitality >> 3) + 1), halves that random component for
     * sharp defense, then adds ActionDefense, ShieldDefense, Party.ShieldDefense,
     * shield contribution, and body armour. Firestaff's snapshot folds the
     * non-random defense contributors into woundDefense[] and partyShieldDefense. */
    vitalityModulus = (champ->statisticVitality >> 3) + 1;
    if (vitalityModulus < 1) {
        vitalityModulus = 1;
    }
    randomVitality = F0732_COMBAT_RngRandom_Compat(rng, vitalityModulus);
    rngCalls++;
    if (champ->theronRules) {
        /* Theron's Quest (0x548B-0x5494) draws the number and then loads the
         * edge flag over it: no vitality bonus, and half of the flag, 64,
         * against a sharp blow. */
        randomVitality = useSharpDefense ? 64 : 0;
    } else if (useSharpDefense) {
        randomVitality >>= 1;
    }

    adjusted = champ->woundDefense[woundSlotIndex] +
        (champ->separateBodyShield ? champ->bodyShieldDefense : champ->partyShieldDefense) + randomVitality;

    /* Theron's Quest adds in an unsigned word (0x549E-0x54C8). */
    if (champ->theronRules) adjusted &= 0xFFFF;

    /* ReDMCSB CHAMPION.C F0313 lines 1364-1366 subtracts
     * 8 + M004_RANDOM(4) for an already-wounded target slot. */
    if ((champ->wounds & (1 << woundSlotIndex)) != 0) {
        int penalty = 8 + F0732_COMBAT_RngRandom_Compat(rng, 4);
        /* Theron's Quest (0x54FF) subtracts the low byte from itself. */
        adjusted -= champ->theronRules ? (adjusted & 0xFF) : penalty;
        rngCalls++;
    }

    /* ReDMCSB CHAMPION.C F0313 lines 1367-1370 applies the resting half-scale,
     * then returns the final half-scaled value bounded to 0..100. */
    if (champ->isResting) {
        adjusted >>= 1;
    }
    if (!champ->theronRules) adjusted >>= 1;
    if (adjusted < 0) {
        adjusted = 0;
    } else if (adjusted > 100) {
        adjusted = 100;
    }

    *outDefense = adjusted;
    if (outRngCallCount) {
        *outRngCallCount = rngCalls;
    }
    return 1;
}

int F0734_COMBAT_GetStatisticAdjustedAttackForSource_Compat(
    int statisticCurrent,
    int statisticMaximum,
    int attack,
    int preserveMegamaxBug,
    int* outAdjusted)
{
    int factor;
    int result;
    if (outAdjusted == 0) return 0;

    /* CHAMPION.C F0307.  BUG0_41 is not source C semantics: Megamax-built
     * Atari executables miscompile the statistic read to zero.  Preserve it
     * only when the verified media handoff identifies that package. */
    if (preserveMegamaxBug) statisticCurrent = 0;
    factor = 170 - statisticCurrent;
    if (factor < 16) {
        result = attack >> 3;
    } else {
        /* F0030_MAIN_GetScaledProduct(attack, 7, factor) expands to
         * (attack * factor) / (1 << 7). */
        result = (attack * factor) >> 7;
    }

    /* statisticMaximum is passed for future clamping; unused in v1 — silence
     * -Wunused-parameter without introducing warnings. */
    (void)statisticMaximum;

    *outAdjusted = result;
    return 1;
}

int F0734_COMBAT_GetStatisticAdjustedAttack_Compat(
    int statisticCurrent,
    int statisticMaximum,
    int attack,
    int* outAdjusted)
{
    return F0734_COMBAT_GetStatisticAdjustedAttackForSource_Compat(
        statisticCurrent, statisticMaximum, attack, 0, outAdjusted);
}

/* ==========================================================
 *  Internal helper for F0736 — defender-statistic adjustment
 *  per attack type. Mirror of CHAMPION.C:1860–1896 inside F0321
 *  (the C0..C7 switch on P0665_ui_AttackType). v1 implements the
 *  F0307 / F0030_MAIN_GetScaledProduct call for C1_ATTACK_FIRE and
 *  C5_ATTACK_MAGIC (the only F0230 attack types that route through
 *  the F0307 path). C3/C4/C7 are no-ops here, matching the
 *  `break;` path of the source. C0/C2/C6 are out of scope (see
 *  the F0321 source-locked citations at each site below for
 *  CHAMPION.C:1860-1896).
 * ========================================================== */

/* ── F0308_CHAMPION_IsLucky ───────────────────────────────────
 * ReDMCSB CHAMPION.C:1123-1155.  Returns 1 when the champion is
 * "lucky" for this attack.  The original has a 50% short-circuit
 * (M005_RANDOM(2)) that bypasses the luck check entirely; on the
 * non-short-circuit path the luck statistic is doubled and rolled
 * against the per-attack percentage, then luck itself is bumped
 * by ±2 and clamped to [min, max].  PC 3.4 / I34E uses the later
 * MEDIA722 branch: if luck <= 0 the "lucky" outcome is forced to 0
 * and no random(luck * 2) call is made.  RNG state flows through the
 * caller-owned F0732 (Phase 13) so the test suite stays reproducible.
 *
 * Returns:
 *   1 = champion is lucky
 *   0 = champion is not lucky
 * The luck statistic is updated in-place on the snapshot. */
/* Theron's Quest (0x0630) reduces one random byte to the range instead of
 * scaling a wide number, which favours the low results. */
static int combat_luck_random(
    const struct CombatantChampionSnapshot_Compat* champ,
    struct RngState_Compat* rng, int range)
{
    return champ->theronRules ? F0732_COMBAT_RngRandom_Compat(rng, 256) % range :
        F0732_COMBAT_RngRandom_Compat(rng, range);
}

static int combat_champion_is_lucky(
    struct CombatantChampionSnapshot_Compat* champ,
    struct RngState_Compat* rng,
    int percentage,
    int* outRngCalls)
{
    unsigned int randShort;
    unsigned int randPct;
    int isLucky;
    int luckCur;
    int luckMin;
    int luckMax;
    int luckNew;

    if (champ == 0 || rng == 0) {
        if (outRngCalls) *outRngCalls = 0;
        return 0;
    }
    if (outRngCalls) *outRngCalls = 0;
    /* CHAMPION.C:1140 is a single short-circuit conditional:
     *   if (M005_RANDOM(2) && (M002_RANDOM(100) > Percentage)) return TRUE;
     * Only that combined condition returns early, and it returns WITHOUT
     * touching the luck statistic.  When the M005 draw hits but the
     * percentage comparison fails, control FALLS THROUGH to the luck branch
     * below, which may draw again and always rewrites Luck.
     *
     * This previously treated a non-zero M005 draw as terminal, deriving the
     * result from the percentage roll alone and skipping the luck branch
     * entirely.  That diverged from the source in both the returned verdict
     * and the luck-statistic side effect on the (M005 hit, percentage miss)
     * path. */
    randShort = F0732_COMBAT_RngRandom_Compat(rng, 2);
    if (outRngCalls) *outRngCalls += 1;
    if (randShort != 0) {
        randPct = (unsigned int)combat_luck_random(champ, rng, 100);
        if (outRngCalls) *outRngCalls += 1;
        if (randPct > (unsigned int)percentage) {
            return 1;  /* early TRUE; luck statistic is left untouched */
        }
    }
    {
        luckCur = champ->statisticLuck;
        luckMin = champ->statisticLuckMin;
        luckMax = champ->statisticLuckMax;
        if (champ->useLegacyF0308LuckRange) {
            /* ReDMCSB CHAMPION.C F0308 MEDIA029 (S20/S21/F20/F31):
             * M002_RANDOM uses the unsigned-byte current Luck as its range. */
            const unsigned int range = (unsigned char)luckCur;
            if (range == 0u) {
                isLucky = 0;
            } else {
                unsigned int r = (unsigned int)combat_luck_random(
                    champ, rng, (int)range);
                if (outRngCalls) *outRngCalls += 1;
                isLucky = (r > (unsigned int)percentage) ? 1 : 0;
            }
        } else if (luckCur <= 0) {
            /* ReDMCSB: CHAMPION.C F0308 lines 1146-1151, PC/I34E
             * MEDIA722 branch.  Luck <= 0 forces the non-lucky outcome
             * without drawing random(luck * 2). */
            isLucky = 0;
        } else {
            unsigned int r = F0732_COMBAT_RngRandom_Compat(rng, (unsigned char)luckCur << 1);
            if (outRngCalls) *outRngCalls += 1;
            isLucky = (r > (unsigned int)percentage) ? 1 : 0;
        }
        /* CHAMPION.C F0308:1153 calls F0026 with the actual minimum
         * and maximum. Both bounds apply even when they are positive or zero. */
        luckNew = luckCur + (isLucky ? -2 : 2);
        luckNew = luckNew < luckMin ? luckMin :
            luckNew > luckMax ? luckMax : luckNew;
        champ->statisticLuck = luckNew;
    }
    return isLucky;
}

static int combat_apply_defender_statistic_adjustment(
    int attackType,
    const struct CombatantChampionSnapshot_Compat* defender,
    int attack)
{
    int adjusted = attack;
    int tmp;
    int shieldDef;

    if (defender == 0) return attack;

    switch (attackType) {
        case COMBAT_ATTACK_FIRE:
            /* ReDMCSB CHAMPION.C:1878-1882: F0321 C1 case invokes
             * F0307_CHAMPION_GetStatisticAdjustedAttack with
             * C6_STATISTIC_ANTIFIRE, then subtracts
             * G0407_s_Party.FireShieldDefense.  v1 implements
             * both: the F0307 statistic adjustment AND the
             * party-shield subtraction (sourced from
             * partyShieldDefense on the champion snapshot). */
            if (F0734_COMBAT_GetStatisticAdjustedAttackForSource_Compat(
                    defender->statisticAntifire, 255, adjusted,
                    defender->preserveMegamaxF0307Bug, &tmp)) {
                adjusted = tmp;
            }
            shieldDef = defender->partyShieldDefense;
            if (shieldDef > 0 && adjusted > 0) {
                adjusted -= shieldDef;
                if (adjusted < 0) adjusted = 0;
            }
            break;

        case COMBAT_ATTACK_MAGIC:
            /* ReDMCSB CHAMPION.C:1880: F0321 C5 case invokes
             * F0307_CHAMPION_GetStatisticAdjustedAttack with
             * C5_STATISTIC_ANTIMAGIC, then subtracts
             * G0407_s_Party.SpellShieldDefense.  v1 implements
             * both: F0307 AND the party-shield subtraction. */
            if (F0734_COMBAT_GetStatisticAdjustedAttackForSource_Compat(
                    defender->statisticAntimagic, 255, adjusted,
                    defender->preserveMegamaxF0307Bug, &tmp)) {
                adjusted = tmp;
            }
            shieldDef = defender->partyShieldDefense;
            if (shieldDef > 0 && adjusted > 0) {
                adjusted -= shieldDef;
                if (adjusted < 0) adjusted = 0;
            }
            break;

        case COMBAT_ATTACK_PSYCHIC:
            /* ReDMCSB CHAMPION.C:1893-1896 F0321 C6: invokes F0307 with
             * C0_STATISTIC_WISDOM then goto T0321024 (skip armor scale).
             * Screamer and Ghost/Rive use this attack type. */
            if (F0734_COMBAT_GetStatisticAdjustedAttackForSource_Compat(
                    defender->statisticWisdom, 255, adjusted,
                    defender->preserveMegamaxF0307Bug, &tmp)) {
                adjusted = tmp;
            }
            break;

        case COMBAT_ATTACK_NORMAL:
        case COMBAT_ATTACK_SELF:
        case COMBAT_ATTACK_BLUNT:
        case COMBAT_ATTACK_SHARP:
        case COMBAT_ATTACK_LIGHTNING:
            /* F0321 source: C0 skips the F0321 body, C2/C3/C4/C7 fall
             * through with `break;` (no F0307 call). */
            break;

        default:
            /* Unknown attack type: pass through. */
            break;
    }

    return adjusted;
}

/* ==========================================================
 *  Internal helper for F0736 — F0321 armor+defense scale.
 *
 *  ReDMCSB: CHAMPION.C F0321 lines 1838-1900. After the per-attack-type
 *  statistic adjustment, F0321 sums F0313 (armour+shield+vitality per
 *  wound slot) over the allowedWound bits, averages them, and scales
 *  the attack value by (130 - avgDefense) / 64:
 *
 *      P0663_i_Attack = F0030_MAIN_GetScaledProduct(
 *          P0663_i_Attack, 6, 130 - L0977_ui_Defense);
 *
 *  The C5_MAGIC and C6_PSYCHIC branches `goto T0321024`, which skips
 *  this scale (handled below). C1_FIRE and C2/C3/C4/C7 fall through
 *  to it. C0_ATTACK_NORMAL takes the outer `if (P0665_ui_AttackType
 *  != C0_ATTACK_NORMAL)` short-circuit and never reaches the scale.
 *
 *  In v1 the snapshot pre-bakes the F0313 stochastic term into a
 *  deterministic add (see F0733 doc), so the scale is also
 *  deterministic.
 * ========================================================== */

static int combat_apply_f0321_armor_defense_scale(
    int attackType,
    int attack,
    int allowedWoundMask,
    const struct CombatantChampionSnapshot_Compat* defender)
{
    int slot;
    int defenseSum;
    int defenseCount;
    int avgDefense;
    int useSharpDefense;
    int scaled;

    if (attack <= 0) {
        return attack;
    }
    /* F0321 outer if: C0 short-circuits the entire F0321 body. */
    if (attackType == COMBAT_ATTACK_NORMAL) {
        return attack;
    }
    /* ReDMCSB CHAMPION.C:1908, T0321024 label: F0321 short-circuits
     * the (130 - defense) / 64 scale for COMBAT_ATTACK_MAGIC
     * (C5) and COMBAT_ATTACK_PSYCHIC (C6).  C6 also folds a
     * wisdom-based modifier (F0307 with C0_STATISTIC_WISDOM),
     * which v1 keeps as a no-op since DM1 PC 3.4 has no
     * psychic-damage spells in its spell table; see MAGIC.C:845
     * and the COMBAT_ATTACK_PSYCHIC site in
     * memory_magic_pc34_compat.c.  See CHAMPION.C:1908-1932 for
     * the original jump table. */
    if (attackType == COMBAT_ATTACK_MAGIC ||
        attackType == COMBAT_ATTACK_PSYCHIC) {
        return attack;
    }

    useSharpDefense = (attackType == COMBAT_ATTACK_SHARP) ? 1 : 0;
    defenseSum = 0;
    defenseCount = 0;
    for (slot = 0; slot < 6; ++slot) {
        int bit = (1 << slot);
        if (allowedWoundMask & bit) {
            int perSlot = 0;
            if (F0733_COMBAT_GetChampionWoundDefense_Compat(
                    defender, slot, useSharpDefense, &perSlot)) {
                defenseSum += perSlot;
                defenseCount++;
            }
        }
    }

    /* F0321 starts at zero when no wound slots are allowed. */
    avgDefense = defenseCount > 0 ? defenseSum / defenseCount : 0;
    /* CHAMPION.C:1888-1892, F0321 C2: halve defense, add F0303 Ninja. */
    if (attackType == COMBAT_ATTACK_SELF) {
        avgDefense = (avgDefense / 2) + defender->skillLevelNinja;
    }
    if (avgDefense > 130) {
        avgDefense = 130;
    }
    scaled = (attack * (130 - avgDefense)) >> 6;
    if (scaled < 0) {
        scaled = 0;
    }
    return scaled;
}

static int combat_apply_f0321_armor_defense_scale_rng(
    int attackType,
    int attack,
    int allowedWoundMask,
    const struct CombatantChampionSnapshot_Compat* defender,
    struct RngState_Compat* rng,
    int* ioRngCallCount)
{
    int slot;
    int defenseSum;
    int defenseCount;
    int avgDefense;
    int useSharpDefense;
    int scaled;

    if (attack <= 0) {
        return attack;
    }
    if (attackType == COMBAT_ATTACK_NORMAL) {
        return attack;
    }
    if (attackType == COMBAT_ATTACK_MAGIC ||
        attackType == COMBAT_ATTACK_PSYCHIC) {
        return attack;
    }

    useSharpDefense = (attackType == COMBAT_ATTACK_SHARP) ? 1 : 0;
    defenseSum = 0;
    defenseCount = 0;
    for (slot = 0; slot < 6; ++slot) {
        int bit = (1 << slot);
        if (allowedWoundMask & bit) {
            int perSlot = 0;
            int rngCalls = 0;
            if (F0733b_COMBAT_GetChampionWoundDefenseRng_Compat(
                    defender, slot, useSharpDefense, rng, &perSlot, &rngCalls)) {
                defenseSum += perSlot;
                defenseCount++;
                if (ioRngCallCount) {
                    *ioRngCallCount += rngCalls;
                }
            }
        }
    }

    avgDefense = defenseCount > 0 ? defenseSum / defenseCount : 0;
    /* CHAMPION.C:1888-1892, F0321 C2: halve defense, add F0303 Ninja. */
    if (attackType == COMBAT_ATTACK_SELF) {
        avgDefense = (avgDefense / 2) + defender->skillLevelNinja;
    }
    if (avgDefense > 130) {
        avgDefense = 130;
    }
    scaled = (attack * (130 - avgDefense)) >> 6;
    if (scaled < 0) {
        scaled = 0;
    }
    return scaled;
}

int F0739_COMBAT_ScaleChampionDamageF0321_Compat(
    int attackType,
    int rawAttack,
    int allowedWounds,
    const struct CombatantChampionSnapshot_Compat* defender,
    int* outDamage)
{
    int atk;

    if (outDamage == 0 || defender == 0) return 0;
    if (rawAttack <= 0) {
        *outDamage = 0;
        return 1;
    }

    /* ReDMCSB CHAMPION.C F0321 lines 1842-1900: projectile,
     * explosion, and creature-melee champion damage share the same
     * attack-type statistic adjustment followed by the optional
     * F0313 wound-defense scale. */
    atk = combat_apply_defender_statistic_adjustment(
        attackType, defender, rawAttack);
    atk = combat_apply_f0321_armor_defense_scale(
        attackType, atk, allowedWounds, defender);
    if (atk < 0) atk = 0;

    *outDamage = atk;
    return 1;
}

int F0739b_COMBAT_ScaleChampionDamageF0321Rng_Compat(
    int attackType,
    int rawAttack,
    int allowedWounds,
    const struct CombatantChampionSnapshot_Compat* defender,
    struct RngState_Compat* rng,
    int* outDamage,
    int* outRngCallCount)
{
    int atk;
    int rngCalls = 0;

    if (outDamage == 0 || defender == 0 || rng == 0) return 0;
    if (rawAttack <= 0) {
        *outDamage = 0;
        if (outRngCallCount) *outRngCallCount = 0;
        return 1;
    }

    /* ReDMCSB CHAMPION.C F0321 lines 1842-1900 applies the attack-type
     * statistic adjustment first, then calls F0313 per allowed wound slot.
     * This RNG-bearing variant is for live projectile/explosion paths where
     * F0313 must consume the original vitality and wounded-slot random terms. */
    atk = combat_apply_defender_statistic_adjustment(
        attackType, defender, rawAttack);
    atk = combat_apply_f0321_armor_defense_scale_rng(
        attackType, atk, allowedWounds, defender, rng, &rngCalls);
    if (atk < 0) atk = 0;

    *outDamage = atk;
    if (outRngCallCount) {
        *outRngCallCount = rngCalls;
    }
    return 1;
}

static int combat_select_champion_wounds_f0321_rng(
    int scaledAttack,
    int allowedWounds,
    const struct CombatantChampionSnapshot_Compat* defender,
    struct RngState_Compat* rng,
    int* outWoundMask,
    int* outRngCallCount,
    int sourceComplete)
{
    int adjustedAttack;
    int vitalityAttack;
    int woundMask = 0;
    int rngCalls = 0;

    if (!defender || !rng || !outWoundMask) return 0;
    *outWoundMask = 0;
    if (outRngCallCount) *outRngCallCount = 0;
    if (scaledAttack <= 0 || (!sourceComplete && allowedWounds == 0)) return 1;

    /* ReDMCSB CHAMPION.C F0321 lines 1900-1907: after attack scaling,
     * draw M003_RANDOM(128)+10, adjust it through F0307(VITALITY), then
     * repeatedly OR `1 << RANDOM(8)` filtered by AllowedWounds while the
     * scaled attack remains above the doubled threshold.  The random wound
     * can legitimately hit a disallowed slot and add no wound. */
    vitalityAttack = F0732_COMBAT_RngRandom_Compat(rng, 128) + 10;
    rngCalls++;
    if (!F0734_COMBAT_GetStatisticAdjustedAttackForSource_Compat(
            defender->statisticVitality,
            defender->statisticVitality,
            vitalityAttack,
            defender->preserveMegamaxF0307Bug,
            &adjustedAttack)) {
        return 0;
    }
    if (scaledAttack > adjustedAttack) {
        do {
            woundMask |=
                (1 << F0732_COMBAT_RngRandom_Compat(rng, 8)) &
                allowedWounds;
            rngCalls++;
            adjustedAttack <<= 1;
        } while (scaledAttack > adjustedAttack && adjustedAttack);
    }

    *outWoundMask = woundMask;
    if (outRngCallCount) {
        *outRngCallCount = rngCalls;
    }
    return 1;
}

int F0739c_COMBAT_SelectChampionWoundsF0321Rng_Compat(
    int scaledAttack, int allowedWounds,
    const struct CombatantChampionSnapshot_Compat* defender,
    struct RngState_Compat* rng, int* outWoundMask, int* outRngCallCount)
{
    return combat_select_champion_wounds_f0321_rng(scaledAttack, allowedWounds,
        defender, rng, outWoundMask, outRngCallCount, 0);
}

int F0739c_COMBAT_SelectChampionWoundsF0321ForSourceRng_Compat(
    int scaledAttack, int allowedWounds,
    const struct CombatantChampionSnapshot_Compat* defender,
    struct RngState_Compat* rng, int* outWoundMask, int* outRngCallCount)
{
    /* CHAMPION.C:1900-1907 has no AllowedWounds gate. A disallowed
     * random wound still advances the original generator. */
    return combat_select_champion_wounds_f0321_rng(scaledAttack, allowedWounds,
        defender, rng, outWoundMask, outRngCallCount, 1);
}


/* ==========================================================
 *  Group C — Resolvers (F0735 champion→creature, F0736 creature→champion)
 * ========================================================== */

static int f0735_combat_resolve_champion_melee_compat(
    struct CombatantChampionSnapshot_Compat* attacker,
    const struct WeaponProfile_Compat* weapon,
    const struct CombatantCreatureSnapshot_Compat* defender,
    struct RngState_Compat* rng,
    CombatMeleeStrengthResolver_Compat strengthResolver,
    void* strengthContext,
    struct CombatResult_Compat* out)
{
    int doubledMapDifficulty;
    int nonMaterial;
    int actionHitsNonMat;
    int rand1;
    int rand2;
    int dexThreshold;
    int dexOk;
    int rand2IsZero;
    int luckyHit;
    int canHitMaterialState;
    int baseDamage;
    int bonus;
    int defense;
    int damage0;
    int r;
    int delta;
    int d1;
    int d2;
    int skillRoll;

    if (out == 0) {
        return 0;
    }
    memset(out, 0, sizeof(*out));
    out->outcome = COMBAT_OUTCOME_MISS;
    out->creatureSlotRemoved = -1;
    out->followupEventKind = TIMELINE_EVENT_CREATURE_TICK;

    if (attacker == 0 || weapon == 0 || defender == 0 || rng == 0) return 0;
    if (attacker->championIndex < 0 || attacker->championIndex >= CHAMPION_MAX_PARTY) return 1;
    if (attacker->currentHealth <= 0) return 1;
    if (defender->creatureType < 0 || defender->creatureType > DUNGEON_CREATURE_TYPE_MAX) return 1;

    /* BUG-119 fix: if the C040 candidate panel is open for this
     * creature, the attack must bounce to NO_ACTION. Per ReDMCSB
     * CLIKCHAM.C F0367 lines 24-25, the candidate creature is
     * displayed in the D1C cell as a portrait graphic; while the
     * panel is open the party cannot attack it, otherwise the
     * candidate dies before the player can recruit it.
     * Set outcome to NO_ACTION (not MISS) so the caller knows the
     * attack was a no-op due to candidate state, not a failed roll. */
    if (defender->isCandidateInvulnerable) {
        out->outcome = COMBAT_OUTCOME_NO_ACTION;
        return 1;
    }

    doubledMapDifficulty = defender->doubledMapDifficulty;
    if (defender->dexterity == 255) {
        /* ReDMCSB PROJEXPL.C F0231 lines 1467-1517 (PC/I34E media):
         * CreatureInfo->Dexterity == 255 skips the full hit/damage block
         * and falls through to T0231015, where the attack is a miss and
         * F0231 still owns miss stamina/reaction side effects in the caller. */
        goto done;
    }
    nonMaterial = (defender->attributes >> 6) & 1;        /* MASK0x0040_NON_MATERIAL */
    actionHitsNonMat = (weapon->hitProbability >> 15) & 1; /* MASK0x8000_HIT_NON_MATERIAL_CREATURES */
    canHitMaterialState = (!nonMaterial || actionHitsNonMat);
    if (!canHitMaterialState) {
        goto done;
    }

    /* Dexterity duel (PROJEXPL.C:1439–1445). */
    rand1 = F0732_COMBAT_RngRandom_Compat(rng, 32);
    out->rngCallCount++;
    dexThreshold = rand1 + defender->dexterity + doubledMapDifficulty - 16;
    dexOk = (attacker->dexterity > dexThreshold);

    rand2 = 1;
    rand2IsZero = 0;
    if (!dexOk) {
        rand2 = F0732_COMBAT_RngRandom_Compat(rng, 4);
        out->rngCallCount++;
        rand2IsZero = (rand2 == 0);
    }
    luckyHit = 0;

    /* ReDMCSB PROJEXPL.C F0231 lines 1477-1491: a failed dex/random hit
     * gate may still land when F0308 reports lucky, using
     * 75 - ActionHitProbability as the percentage parameter.  The C
     * expression short-circuits left-to-right: a successful dexterity duel
     * must not consume the random-4 or F0308 luck rolls. */
    if (!dexOk && !rand2IsZero) {
        int luckyRngCalls = 0;
        int lucky = combat_champion_is_lucky(
            attacker, rng, 75 - (weapon->hitProbability & 0x00FF),
            &luckyRngCalls);
        out->rngCallCount += luckyRngCalls;
        if (lucky) {
            luckyHit = 1;
            out->luckyHit = 1;
        }
    }

    if (dexOk || rand2IsZero || luckyHit) {
        out->hitLanded = 1;
        out->rawAttackRoll = rand1;

        if (strengthResolver) {
            int strengthDraws = 0;
            if (!strengthResolver(strengthContext, rng, &baseDamage,
                                 &strengthDraws)) {
                return 0;
            }
            out->rngCallCount += strengthDraws;
        } else {
            baseDamage = attacker->strengthActionHand;
        }
        if (baseDamage == 0) {
            /* BUG0_81 weak-branch entry: uninitialised `damage` in original.
             * We deterministically set damage0 to 0 and walk the recovery arm. */
            damage0 = 0;
            goto weak_branch;
        }
        bonus = F0732_COMBAT_RngRandom_Compat(rng, (baseDamage >> 1) + 1);
        out->rngCallCount++;
        baseDamage += bonus;
        baseDamage = (baseDamage * weapon->damageFactor) >> 5;

        defense = F0732_COMBAT_RngRandom_Compat(rng, 32) + defender->defense + doubledMapDifficulty;
        out->rngCallCount++;
        if (weapon->kineticEnergy /* (unused in defence branch but documented) */ == -0x7FFFFFFF) {
            /* unreachable, silences -Wunused while preserving the field presence */
        }
        if (attacker->actionHandIcon == COMBAT_ICON_DIAMOND_EDGE) {
            defense -= defense >> 2;
        } else if (attacker->actionHandIcon == COMBAT_ICON_HARDCLEAVE_EXECUTIONER) {
            defense -= defense >> 3;
        }
        out->defenseRoll = defense;

        damage0 = F0732_COMBAT_RngRandom_Compat(rng, 32) + baseDamage - defense;
        out->rngCallCount++;

        if (damage0 <= 1) {
        weak_branch:
            r = F0732_COMBAT_RngRandom_Compat(rng, 4);
            out->rngCallCount++;
            if (r == 0) {
                /* ReDMCSB: PROJEXPL.C F0231 lines 1504-1505 jump to
                 * T0231015 when the weak-damage recovery roll is zero.
                 * That is the same miss tail used by a failed hit gate, not
                 * a successful hit with zero damage. */
                out->hitLanded = 0;
                out->damageApplied = 0;
                out->outcome = COMBAT_OUTCOME_MISS;
                goto done;
            }
            baseDamage = r + 1;
            delta = F0732_COMBAT_RngRandom_Compat(rng, 16);
            out->rngCallCount++;
            damage0 += delta;
            if (damage0 > 0 || F0732_COMBAT_RngRandom_Compat(rng, 2) != 0) {
                if (damage0 <= 0) {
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
                /* ReDMCSB: PROJEXPL.C F0231 lines 1530-1531 send a
                 * material-creature Vorpal zero-damage half hit to the same
                 * T0231015 miss tail. */
                out->hitLanded = 0;
                out->damageApplied = 0;
                out->outcome = COMBAT_OUTCOME_MISS;
                goto done;
            }
        }

        skillRoll = F0732_COMBAT_RngRandom_Compat(rng, 64);
        out->rngCallCount++;
        if (skillRoll < attacker->skillLevelAction) {
            baseDamage = baseDamage + baseDamage + 10;
        }

        if (baseDamage < 0) baseDamage = 0;
        out->damageApplied = baseDamage;
        out->outcome = (baseDamage > 0) ? COMBAT_OUTCOME_HIT_DAMAGE
                                        : COMBAT_OUTCOME_HIT_NO_DAMAGE;
    }

done:
    /* Explosion/smoke follow-up populates aux0 for future phase 14 use. */
    out->followupEventAux0 = AttackSize_ToExplosionAttack[0];
    return 1;
}

int F0735_COMBAT_ResolveChampionMelee_Compat(
    struct CombatantChampionSnapshot_Compat* attacker,
    const struct WeaponProfile_Compat* weapon,
    const struct CombatantCreatureSnapshot_Compat* defender,
    struct RngState_Compat* rng,
    struct CombatResult_Compat* out)
{
    return f0735_combat_resolve_champion_melee_compat(
        attacker, weapon, defender, rng, NULL, NULL, out);
}

int F0735_COMBAT_ResolveChampionMeleeWithStrength_Compat(
    struct CombatantChampionSnapshot_Compat* attacker,
    const struct WeaponProfile_Compat* weapon,
    const struct CombatantCreatureSnapshot_Compat* defender,
    struct RngState_Compat* rng,
    CombatMeleeStrengthResolver_Compat strengthResolver,
    void* strengthContext,
    struct CombatResult_Compat* out)
{
    if (!strengthResolver) return 0;
    return f0735_combat_resolve_champion_melee_compat(
        attacker, weapon, defender, rng, strengthResolver,
        strengthContext, out);
}

static int combat_theron_add(int strength, int step)
{
    step &= 0xFF;
    if (step < 0x80) return strength + step > 0xFF ? 100 : strength + step;
    strength = (strength + step) & 0xFF;
    return strength < 0x80 ? strength : 0;
}

int DM1_TheronStrengthRoll_Compat(struct RngState_Compat* rng)
{
    /* 0x4667 ends with an addition of 0xC3, and 0x532C adds without clearing
     * its carry. */
    int roll = F0732_COMBAT_RngRandom_Compat(rng, 256);
    return (roll & 15) + (roll < 0xC3);
}

int DM1_TheronHandStrength_Compat(int strengthPlusRandom, int maximumLoad,
    int objectWeight)
{
    int strength = strengthPlusRandom & 0xFF;
    int weight = objectWeight & 0xFF;
    int sixteenth = (maximumLoad >> 4) & 0xFF;
    int threshold = (sixteenth + (((sixteenth - 12) & 0xFF) >> 1)) & 0xFF;
    return combat_theron_add(strength, weight <= sixteenth ? weight - 12 :
        weight <= threshold ? (weight - sixteenth) >> 1 : (weight - threshold) << 1);
}

/* I34E FIRES F0311 image E170..E1F9; F0230 calls it at 278D before
 * threshold RANDOM32 at 2795. All inputs are ephemeral actual source data.
 * Do not make a read-only champion snapshot consume these three samples. */
static int combat_f0311_dexterity_source(
    const DM1F0230DexteritySourceInputPc34_Compat* source,
    struct RngState_Compat* rng, int* outDexterity, int clampMinimum,
    int theronRules)
{
    int dexterity, high, low;
    int32_t penalty;
    uint16_t word;
    if (!source || !rng || !outDexterity ||
        source->currentDexterity < 0 || source->currentDexterity > 255 ||
        source->load < 0 || source->load > 65535 ||
        source->maximumLoad <= 0 || source->maximumLoad > 65535 ||
        (source->resting != 0 && source->resting != 1)) return 0;
    dexterity = source->currentDexterity + F0732_COMBAT_RngRandom_Compat(rng, 8);
    penalty = ((int32_t)(dexterity >> 1) * source->load) / source->maximumLoad;
    /* Original signed16 -= assignment wraps through the WORD arm. */
    word = (uint16_t)((uint16_t)dexterity - (uint16_t)penalty);
    dexterity = word < UINT16_C(0x8000) ? (int)word : (int)word - 65536;
    if (clampMinimum && dexterity < 2) dexterity = 2; /* MEDIA609. */
    if (source->resting) dexterity >>= 1;
    if (theronRules) { /* 0xD880-0xD89B: the lower limit first */
        low = 1 + F0732_COMBAT_RngRandom_Compat(rng, 8);
        if (low >= dexterity) {
            *outDexterity = low;
            return 1;
        }
        high = 100 - F0732_COMBAT_RngRandom_Compat(rng, 8);
        *outDexterity = dexterity > high ? high : dexterity;
        return 1;
    }
    high = 100 - F0732_COMBAT_RngRandom_Compat(rng, 8);
    low = 1 + F0732_COMBAT_RngRandom_Compat(rng, 8);
    dexterity >>= 1;
    if (dexterity < low) dexterity = low;
    if (dexterity > high) dexterity = high;
    *outDexterity = dexterity;
    return 1;
}

/* Narrow source primitives for F0193; no damage/PARRY/wake work. */
int F0311_COMBAT_GetDexterityForAtariF20Source_Compat(
    const DM1F0230DexteritySourceInputPc34_Compat* source,
    struct RngState_Compat* rng, int* outDexterity)
{
    return combat_f0311_dexterity_source(source, rng, outDexterity, 0, 0);
}

int F0311_COMBAT_GetDexterityForI34ESource_Compat(
    const DM1F0230DexteritySourceInputPc34_Compat* source,
    struct RngState_Compat* rng, int* outDexterity)
{
    return combat_f0311_dexterity_source(source,rng,outDexterity,1,0);
}
/* Exact source primitive with an optional receipt of ACTUAL RNG calls.
 * Exported F0193 ABI below retains the same inputs/output and source order. */
static int combat_f0308_i34e_counted(
    struct CombatantChampionSnapshot_Compat* champion,
    struct RngState_Compat* rng,int percentage,int* outLucky,int* outCalls)
{
    int lucky,current,value,calls=0;
    if(outCalls)*outCalls=0;
    if(!champion||!rng||!outLucky||champion->useLegacyF0308LuckRange||
       percentage<0||percentage>100)return 0;
    ++calls;
    if(F0732_COMBAT_RngRandom_Compat(rng,2)){
        ++calls;
        if(F0732_COMBAT_RngRandom_Compat(rng,100)>percentage){
            *outLucky=1;if(outCalls)*outCalls=calls;return 1;
        }
    }
    /* MEDIA722 reads signed char CURRENT/MIN/MAX. Snapshots can carry
     * either sign-extended values or the raw lifecycle bytes. */
    current=(int8_t)(uint8_t)champion->statisticLuck;lucky=0;
    if(current>0){
        ++calls;
        lucky=F0732_COMBAT_RngRandom_Compat(rng,((unsigned char)current)<<1)>percentage;
    }
    value=current+(lucky?-2:2);
    /* CHAMPION.C F0308:1153; BASE.C F0026:1661-1673 lower-FIRST. */
    {
        int minimum=(int8_t)(uint8_t)champion->statisticLuckMin;
        int maximum=(int8_t)(uint8_t)champion->statisticLuckMax;
        value=value<minimum?minimum:value>maximum?maximum:value;
    }
    champion->statisticLuck=value;
    *outLucky=lucky;if(outCalls)*outCalls=calls;return 1;
}
int F0308_COMBAT_IsChampionLuckyForI34ESource_Compat(
    struct CombatantChampionSnapshot_Compat* champion,
    struct RngState_Compat* rng,int percentage,int* outLucky)
{
    return combat_f0308_i34e_counted(champion,rng,percentage,outLucky,NULL);
}

int F0308_COMBAT_IsChampionLuckyForSource_Compat(
    struct CombatantChampionSnapshot_Compat* champion,
    struct RngState_Compat* rng, int percentage, int* outLucky)
{
    if (!champion || !rng || !outLucky || percentage < 0 || percentage > 100)
        return 0;
    *outLucky = combat_champion_is_lucky(champion, rng, percentage, NULL);
    return 1;
}

static int combat_resolve_creature_melee(
    const struct CombatantCreatureSnapshot_Compat* attacker,
    struct CombatantChampionSnapshot_Compat* defender,
    struct RngState_Compat* rng,
    struct CombatResult_Compat* out,
    DM1ChampionDamageResolver_Compat resolveDamage, void* context,
    DM1CreatureMeleePostlude_Compat* postlude,
    const DM1F0230DexteritySourceInputPc34_Compat* dexteritySource, int i34Source)
{
    int rand1;
    int rand2;
    int dexFails;
    uint32_t woundTest;
    int probs;
    int idx;
    int atk;
    int rnd16;
    int r2;
    int add1;
    int add2;
    int reduceGate;
    int luckyRngCalls;
    int defenderEscapes;
    int shouldAttemptDamage;
    /* Theron's Quest, file offset 0x8D22: one-byte arithmetic, the map's
     * difficulty is not doubled, and dexterity 255 is nothing special. */
    int theron = i34Source == 4;

    if (out == 0) {
        return 0;
    }
    memset(out, 0, sizeof(*out));
    out->outcome = COMBAT_OUTCOME_MISS;
    out->creatureSlotRemoved = -1;
    out->followupEventKind = TIMELINE_EVENT_STATUS_TIMEOUT;

    if (attacker == 0 || defender == 0 || rng == 0) return 0;
    if (defender->currentHealth <= 0) return 1;
    if (defender->championIndex < 0 || defender->championIndex >= CHAMPION_MAX_PARTY) return 1;

    if (!resolveDamage && defender->isResting) {
        out->wakeFromRest = 1;
        /* ReDMCSB CHAMPION.C:1914 (F0321 tail) + CHAMPION.C:1382
         * (F0314_CHAMPION_WakeUp): the original calls
         * F0314 to clear G0300_B_PartyIsResting, then continues
         * the damage application.  v1 sets the
         * wakeFromRest flag (propagated through the timeline
         * event in memory_creature_ai_pc34_compat.c) which has
         * the same effect: the party-resting flag is cleared
         * and the attack continues.  See CHAMPION.C:1914 for
         * the original call-site. */
    }

    /* ReDMCSB PROJEXPL.C F0230:1353-1371. The resting and dexterity-255
     * branches short-circuit before either hit RNG draw. Otherwise the
     * random-4 and F0308 luck call occur only after the dexterity comparison
     * failed, preserving the original left-to-right RNG order. */
    defenderEscapes = 0;
    /* Only MEDIA722 (Amiga 3.x, PC 3.4) tests for a dexterity of 255. */
    shouldAttemptDamage = defender->isResting ||
        (attacker->dexterity == 255 && !theron &&
         (!dexteritySource || i34Source == 1 || i34Source == 2));
    if (!shouldAttemptDamage) {
        int dexterity = defender->dexterity;
        /* Theron's Quest throws the attacker's die before F0311's (0xCD64). */
        if (theron) rand1 = F0732_COMBAT_RngRandom_Compat(rng, 32);
        if (dexteritySource) {
            if (!combat_f0311_dexterity_source(dexteritySource, rng, &dexterity,
                    i34Source == 1 || i34Source == 2, theron)) return 0;
            out->rngCallCount += 3;
        }
        if (!theron) rand1 = F0732_COMBAT_RngRandom_Compat(rng, 32);
        out->rngCallCount++;
        out->rawAttackRoll = rand1;
        if (theron) {
            dexFails = dexterity < ((rand1 + attacker->dexterity +
                (attacker->doubledMapDifficulty >> 1) +
                attacker->creatureDifficulty - 16) & 0xFF);
        } else if (i34Source != 0) {
            /* Every build with 16-bit int (Atari ST, Amiga, PC) compares
             * F0311's unsigned result, and so the whole sum, unsigned. FM
             * Towns has 32-bit int.
             * I34E FIRES image27AD CMP DX,AX / 27AF JB: WORD arithmetic
             * wraps a negative threshold; do not use host signed compare. */
            uint16_t threshold = (uint16_t)rand1;
            threshold = (uint16_t)(threshold + (uint16_t)attacker->dexterity);
            threshold = (uint16_t)(threshold + (uint16_t)attacker->doubledMapDifficulty);
            threshold = (uint16_t)(threshold + (uint16_t)attacker->creatureDifficulty - 16u);
            dexFails = (uint16_t)dexterity < threshold;
        } else {
            dexFails = dexterity <
                (rand1 + attacker->dexterity + attacker->doubledMapDifficulty +
                 attacker->creatureDifficulty - 16);
        }
        if (!dexFails) {
            rand2 = F0732_COMBAT_RngRandom_Compat(rng, 4);
            out->rngCallCount++;
            dexFails = rand2 == 0;
        }
        if (dexFails) {
            luckyRngCalls = 0;
            if(i34Source == 1){
                if(!combat_f0308_i34e_counted(defender,rng,60,
                        &defenderEscapes,&luckyRngCalls))return 0;
            }else{
                defenderEscapes = combat_champion_is_lucky(
                    defender, rng, 60,
                    &luckyRngCalls);
            }
            out->rngCallCount += luckyRngCalls;
            shouldAttemptDamage = !defenderEscapes;
        }
    }

    if (shouldAttemptDamage) {
        /* Wound mask roll (PROJEXPL.C:1372): AL0559_ui_WoundTest =
         * M006_RANDOM(65536).  DEFS.H:5 defines
         *   #define M006_RANDOM(value) F0027_MAIN_Get16bitRandomNumber()
         * i.e. exactly ONE draw of the full unmasked 16-bit value.  This used
         * to synthesise it from two draws (32768 then 2), which consumed an
         * extra RNG step per wound test and desynchronised the whole
         * subsequent stream against the original game.  F0732 already yields
         * ((raw >> 8) & 0xFFFF), so modulus 65536 is the identity and one
         * call reproduces M006 exactly. */
        woundTest = (uint32_t)F0732_COMBAT_RngRandom_Compat(rng, 65536);
        out->rngCallCount++;

        if (woundTest & 0x0070u) {
            probs = attacker->woundProbabilities;
            idx = 0;
            woundTest &= 0x000Fu;
            while ((int)woundTest > (probs & 0x000F)) {
                probs >>= 4;
                idx++;
                if (idx > 3) break;
            }
            if (idx > 3) idx = 3;
            out->woundMaskAdded = WoundProbabilityIndexToWoundMask[idx];
        } else {
            out->woundMaskAdded = (int)(woundTest & 0x0001u);  /* READY_HAND */
        }

        /* Attack value (PROJEXPL.C:1386). */
        rnd16 = F0732_COMBAT_RngRandom_Compat(rng, 16);
        out->rngCallCount++;
        atk = (rnd16 + attacker->attack + attacker->doubledMapDifficulty)
            - (defender->skillLevelParry << 1);
        if (theron) atk = (atk - (attacker->doubledMapDifficulty >> 1)) & 0xFF;

        if (atk <= 1) {
            r2 = F0732_COMBAT_RngRandom_Compat(rng, 2);
            out->rngCallCount++;
            if (r2 != 0) {
                /* Miss branch — matches goto T0230014 path. */
                out->outcome = COMBAT_OUTCOME_MISS;
                out->woundMaskAdded = 0;
                return 1;
            }
            atk = F0732_COMBAT_RngRandom_Compat(rng, 4) + 2;
            out->rngCallCount++;
        }
        atk >>= 1;
        add1 = F0732_COMBAT_RngRandom_Compat(rng, atk > 0 ? atk : 1);
        out->rngCallCount++;
        add2 = F0732_COMBAT_RngRandom_Compat(rng, 4);
        out->rngCallCount++;
        atk += add1 + add2;
        if (theron) atk &= 0xFF;
        add1 = F0732_COMBAT_RngRandom_Compat(rng, atk > 0 ? atk : 1);
        out->rngCallCount++;
        atk += add1;
        if (theron) atk &= 0xFF;
        atk >>= 2;
        atk += F0732_COMBAT_RngRandom_Compat(rng, 4) + 1;
        out->rngCallCount++;

        /* ReDMCSB: PROJEXPL.C F0230_GROUP_GetChampionDamage lines 1401-1402
         * applies one last 50% random reduction before F0321 resolves armor,
         * wound defense, vitality, and pending damage. */
        reduceGate = F0732_COMBAT_RngRandom_Compat(rng, 2);
        out->rngCallCount++;
        if (reduceGate != 0) {
            atk -= F0732_COMBAT_RngRandom_Compat(rng, (atk >> 1) + 1) - 1;
            out->rngCallCount++;
        }

        if (resolveDamage) {
            DM1ChampionDamageResult_Compat damage;
            memset(&damage, 0, sizeof(damage));
            /* PROJEXPL.C:1403 transfers raw attack and AllowedWounds to
             * F0321. Its source owner resolves native equipment, skill,
             * wound RNG and wake ordering before the poison postlude. */
            if (!resolveDamage(context, atk, out->woundMaskAdded,
                    attacker->attackType, rng, &damage) ||
                damage.damage < 0 || damage.wounds < 0 || damage.rngCallCount < 0)
                return 0;
            atk = damage.damage;
            out->woundMaskAdded = damage.wounds;
            out->wakeFromRest = damage.wakeFromRest;
            out->rngCallCount += damage.rngCallCount;
        } else {
            /* Legacy serialized-snapshot contract: this older resolver
             * retains its historical armor-only continuation. Native
             * callers can supply the complete F0321 callback above. */
            atk = combat_apply_defender_statistic_adjustment(
                attacker->attackType, defender, atk);
            atk = combat_apply_f0321_armor_defense_scale_rng(
                attacker->attackType, atk, out->woundMaskAdded, defender,
                rng, &out->rngCallCount);
        }

        if (atk <= 0) {
            out->outcome = COMBAT_OUTCOME_MISS;
            out->woundMaskAdded = 0;
            return 1;
        }

        out->hitLanded = 1;
        out->damageApplied = atk;
        out->defenseRoll = defender->skillLevelParry << 1;
        out->outcome = COMBAT_OUTCOME_HIT_DAMAGE;

        if (attacker->poisonAttack != 0) {
            int coin = F0732_COMBAT_RngRandom_Compat(rng, 2);
            out->rngCallCount++;
            if (coin) {
                if (resolveDamage) {
                    int adjusted;
                    /* PROJEXPL.C:1406-1407, not F0322, owns F0307.
                     * Zero is accepted and must survive the transient
                     * receipt: native unsigned F0322 then underflows it. */
                    if (!F0734_COMBAT_GetStatisticAdjustedAttackForSource_Compat(
                            defender->statisticVitality, defender->statisticVitality,
                            attacker->poisonAttack, defender->preserveMegamaxF0307Bug,
                            &adjusted)) return 0;
                    if (adjusted >= 0) {
                        postlude->poisonTriggered = 1;
                        postlude->adjustedPoisonAttack = adjusted;
                    }
                } else {
                    /* Explicit legacy scalar receipt, never consumed by
                     * the native source continuation. */
                    out->poisonAttackPending = attacker->poisonAttack;
                }
            }
        }
    }
    return 1;
}


int F0736_COMBAT_ResolveCreatureMelee_Compat(
    const struct CombatantCreatureSnapshot_Compat* attacker,
    struct CombatantChampionSnapshot_Compat* defender,
    struct RngState_Compat* rng, struct CombatResult_Compat* out)
{
    return combat_resolve_creature_melee(attacker, defender, rng, out,
        NULL, NULL, NULL, NULL, 0);
}

int F0736_COMBAT_ResolveCreatureMeleeForSource_Compat(
    const struct CombatantCreatureSnapshot_Compat* attacker,
    struct CombatantChampionSnapshot_Compat* defender,
    struct RngState_Compat* rng, struct CombatResult_Compat* out,
    DM1ChampionDamageResolver_Compat resolveDamage, void* context,
    DM1CreatureMeleePostlude_Compat* postlude)
{
    if (postlude) memset(postlude, 0, sizeof(*postlude));
    if (!resolveDamage || !postlude) {
        if (out) memset(out, 0, sizeof(*out));
        return 0;
    }
    return combat_resolve_creature_melee(attacker, defender, rng, out,
        resolveDamage, context, postlude, NULL, 0);
}

int F0736_COMBAT_ResolveCreatureMeleeForI34ESource_Compat(
    const struct CombatantCreatureSnapshot_Compat* attacker,
    struct CombatantChampionSnapshot_Compat* defender,
    struct RngState_Compat* rng, struct CombatResult_Compat* out,
    DM1ChampionDamageResolver_Compat resolveDamage, void* context,
    DM1CreatureMeleePostlude_Compat* postlude,
    const DM1F0230DexteritySourceInputPc34_Compat* dexteritySource)
{
    if (postlude) memset(postlude, 0, sizeof(*postlude));
    if (!resolveDamage || !postlude || !dexteritySource) {
        if (out) memset(out, 0, sizeof(*out));
        return 0;
    }
    return combat_resolve_creature_melee(attacker, defender, rng, out,
        resolveDamage, context, postlude, dexteritySource, 1);
}

/* F0230 on Atari/F20 calls F0311 without MEDIA609's minimum clamp. */
int F0736_COMBAT_ResolveCreatureMeleeForAtariF20Source_Compat(
    const struct CombatantCreatureSnapshot_Compat* attacker,
    struct CombatantChampionSnapshot_Compat* defender,
    struct RngState_Compat* rng, struct CombatResult_Compat* out,
    DM1ChampionDamageResolver_Compat resolveDamage, void* context,
    DM1CreatureMeleePostlude_Compat* postlude,
    const DM1F0230DexteritySourceInputPc34_Compat* dexteritySource,
    DM1MeleeEdition edition)
{
    if (postlude) memset(postlude, 0, sizeof(*postlude));
    if (!resolveDamage || !postlude || !dexteritySource) return 0;
    return combat_resolve_creature_melee(attacker, defender, rng, out,
        resolveDamage, context, postlude, dexteritySource,
        edition == DM1_MELEE_EDITION_THERON ? 4 :
        edition == DM1_MELEE_EDITION_ATARI_AMIGA2 ? 3 : 0);
}

/* MEDIA609 editions use the clamped F0311 calculation without I34E's
 * executable-specific unsigned hit comparison and signed Luck handling. */
int F0736_COMBAT_ResolveCreatureMeleeForClampedSource_Compat(
    const struct CombatantCreatureSnapshot_Compat* attacker,
    struct CombatantChampionSnapshot_Compat* defender,
    struct RngState_Compat* rng, struct CombatResult_Compat* out,
    DM1ChampionDamageResolver_Compat resolveDamage, void* context,
    DM1CreatureMeleePostlude_Compat* postlude,
    const DM1F0230DexteritySourceInputPc34_Compat* dexteritySource)
{
    if (postlude) memset(postlude, 0, sizeof(*postlude));
    if (!resolveDamage || !postlude || !dexteritySource) return 0;
    return combat_resolve_creature_melee(attacker, defender, rng, out,
        resolveDamage, context, postlude, dexteritySource, 2);
}

/* ==========================================================
 *  Group D — Application (F0737–F0738)
 * ========================================================== */

int F0737_COMBAT_ApplyDamageToChampion_Compat(
    const struct CombatResult_Compat* result,
    struct ChampionState_Compat* champ,
    int* outWasKilled)
{
    int newHp;
    if (result == 0 || champ == 0 || outWasKilled == 0) return 0;

    if (champ->hp.current == 0) {
        /* Already dead — combat ignores dead targets (CHAMPION.C:1814). */
        *outWasKilled = 1;
        return 1;
    }

    newHp = (int)champ->hp.current - result->damageApplied;
    if (newHp <= 0) {
        champ->hp.current = 0;
        *outWasKilled = 1;
    } else {
        champ->hp.current = (unsigned short)newHp;
        *outWasKilled = 0;
    }
    champ->wounds |= (unsigned short)result->woundMaskAdded;
    return 1;
}

/* GROUP.C F0190:828-830: Defense C255_IMMUNE_TO_DAMAGE leaves F0190 before the
 * health changes. In G0243 that is Lord Chaos, Lord Order and the Grey Lord. */
int F0190_COMBAT_CreatureIsImmuneToDamage_Compat(int creatureType)
{
    return creatureType == 23 || creatureType == 25 || creatureType == 26;
}

int F0738_COMBAT_ApplyDamageToGroup_Compat(
    const struct CombatResult_Compat* result,
    struct DungeonGroup_Compat* group,
    int creatureIndex,
    int* outOutcome)
{
    int slotHp;
    int damage;
    if (result == 0 || group == 0 || outOutcome == 0) return 0;
    if (creatureIndex < 0 || creatureIndex > 3) return 0;

    /* The caller still shows and rewards the damage, as F0231 does. */
    if (F0190_COMBAT_CreatureIsImmuneToDamage_Compat(group->creatureType)) {
        *outOutcome = COMBAT_OUTCOME_KILLED_NO_CREATURES;
        return 1;
    }

    slotHp = (int)group->health[creatureIndex];
    damage = result->damageApplied;

    if (slotHp > damage) {
        group->health[creatureIndex] = (unsigned short)(slotHp - damage);
        *outOutcome = COMBAT_OUTCOME_KILLED_NO_CREATURES;
    } else {
        if (group->count == 0) {
            group->health[creatureIndex] = 0;
            *outOutcome = COMBAT_OUTCOME_KILLED_ALL_CREATURES;
        } else {
            int i;
            int cells = group->cells;
            /* GROUP.C F0190:831-905 does not zero the killed HP word
             * before partial-group compaction. Preserve all physical HP
             * words outside the copied range, including the old last slot.
             * Full group deletion/clearing belongs to F0189's caller. */
            /* ReDMCSB: GROUP.C F0190 lines 892-905 compacts Health and
             * group cells after a killed member of a multi-creature group,
             * then masks cells with 0x003F and decrements Count. Direction
             * compaction lives in ACTIVE_GROUP and is not represented by
             * DungeonGroup_Compat's single base direction field. */
            for (i = creatureIndex; i < (int)group->count; i++) {
                int nextIndex = i + 1;
                group->health[i] = group->health[nextIndex];
                cells = group_set_packed_creature_value(
                    cells,
                    i,
                    group_get_packed_creature_value(cells, nextIndex));
            }
            group->cells = (unsigned char)(cells & 0x3F);
            group->count = (unsigned char)((int)group->count - 1);
            *outOutcome = COMBAT_OUTCOME_KILLED_SOME_CREATURES;
        }
    }
    return 1;
}

/* ==========================================================
 *  Group D' — Per-creature poison resistance (F0192)
 *
 *  ReDMCSB: GROUP.C F0192_GROUP_GetResistanceAdjustedPoisonAttack
 *  (lines 991-1008). Returns a per-creature-type scaled poison
 *  attack value:
 *      ((poisonAttack + random(4)) << 3) / (poisonResistance + 1)
 *  with the special case that a creature whose poison resistance is
 *  15 (C15_IMMUNE_TO_POISON) takes zero poison damage.
 *
 *  The M061_POISON_RESISTANCE macro (DEFS.H:1664) reads the upper
 *  4 bits of the Resistances field in the DUNGEON.C G0243 table
 *  (the static per-creature resistance value, NOT a per-tick
 *  runtime stat). The values below are extracted from
 *  DUNGEON.C G0243 (PC 3.4 / MEDIA529 build) for all 27 DM1 creature
 *  types; the bit-shifted upper-nibble is what M061 returns.
 *
 *  This table mirrors the g_profiles[] poison-resistance values used
 *  by the projectile / poison-cloud paths and provides a single
 *  source of truth for "what does F0192 do for each creature type".
 *  The C++ resolver dm1_poison_adjusted_attack (in
 *  dm1_v1_combat_pc34_compat.c) takes a pre-computed resistance, so
 *  this table can be used both ways without divergent values.
 * ========================================================== */

#define FIRESTAFF_POISON_IMMUNE 15

/* ReDMCSB DEFS.H M061_POISON_RESISTANCE: (Resistances >> 8) & 0xF.
 * Source: G0243 CreatureInfo[].Resistances field (PC 3.4 I34E).
 * 27 entries; indexed by creature type C00..C26.
 * 15 = C15_IMMUNE_TO_POISON. */
static const unsigned char g_poisonResistance[CREATURE_TYPE_COUNT] = {
    /* C00 Giant Scorpion  */  8,  /* Resistances 0x0876 → (>>8)&F = 0x8 */
    /* C01 Swamp Slime     */ 14,  /* 0x0E42 → 0xE */
    /* C02 Giggler         */  2,  /* 0x0235 → 0x2 */
    /* C03 Wizard Eye      */ 11,  /* 0x0B3C → 0xB */
    /* C04 Pain Rat        */ 10,  /* 0x0A34 → 0xA */
    /* C05 Ruster          */  5,  /* 0x0583 → 0x5 */
    /* C06 Screamer        */  7,  /* 0x0764 → 0x7 */
    /* C07 Rockpile        */  6,  /* 0x06E3 → 0x6 */
    /* C08 Ghost           */ 15,  /* 0x0FC8 → 0xF (IMMUNE) */
    /* C09 Stone Golem     */ 15,  /* 0x0FF7 → 0xF (IMMUNE) */
    /* C10 Mummy           */ 15,  /* 0x0F15 → 0xF (IMMUNE) */
    /* C11 Black Flame     */ 15,  /* 0x0FF9 → 0xF (IMMUNE) */
    /* C12 Skeleton        */ 15,  /* 0x0F63 → 0xF (IMMUNE) */
    /* C13 Couatl          */  6,  /* 0x0638 → 0x6 */
    /* C14 Vexirk          */  3,  /* 0x035B → 0x3 */
    /* C15 Magenta Worm    */ 11,  /* 0x0B93 → 0xB */
    /* C16 Trolin          */  3,  /* 0x0321 → 0x3 */
    /* C17 Giant Wasp      */  0,  /* 0x0004 → 0x0 */
    /* C18 Animated Armour */ 15,  /* 0x0FFA → 0xF (IMMUNE) */
    /* C19 Materializer    */ 15,  /* 0x0F56 → 0xF (IMMUNE) */
    /* C20 Water Elemental */ 14,  /* 0x0EA7 → 0xE */
    /* C21 Oitu            */  8,  /* 0x0859 → 0x8 */
    /* C22 Demon           */ 10,  /* 0x0A5D → 0xA */
    /* C23 Lord Chaos      */ 15,  /* 0x0FBF → 0xF (IMMUNE) */
    /* C24 Red Dragon      */  6,  /* 0x06CD → 0x6 */
    /* C25 Lord Order      */ 15,  /* 0x0FBF → 0xF (IMMUNE) */
    /* C26 Grey Lord       */ 15,  /* 0x0FBF → 0xF (IMMUNE) */
};

/* Public lookup. Returns -1 on out-of-range. */
int F0192_GROUP_GetPoisonResistance_Compat(int creatureType)
{
    if (creatureType < 0 || creatureType >= CREATURE_TYPE_COUNT) return -1;
    return (int)g_poisonResistance[creatureType];
}

/* F0192_GROUP_GetResistanceAdjustedPoisonAttack
 * ReDMCSB: GROUP.C F0192 lines 991-1008.
 *   if (poisonAttack == 0) return 0;
 *   resistance = M061_POISON_RESISTANCE(G0243[creatureType].Resistances);
 *   if (resistance == C15_IMMUNE_TO_POISON) return 0;
 *   return ((poisonAttack + random(4)) << 3) / (resistance + 1);
 *
 * Source: Toolchains/Common/Source/GROUP.C:991-1008
 *         Toolchains/Common/Source/DEFS.H:1664 (M061_POISON_RESISTANCE)
 *         Toolchains/Common/Source/DUNGEON.C:439-470 (G0243 table)
 *
 * Pre-M11 callers (PROJEXPL.C:536 and PROJEXPL.C:863 in the original)
 * pass a raw projectilePoisonAttack and the creatureType of the
 * target group. M11 callers (build_explosion_group_action for
 * C007_EXPLOSION_POISON_CLOUD) wire this in at the point where the
 * damage value is computed for the group action.
 */
int F0192_GROUP_GetResistanceAdjustedPoisonAttack_Compat(
    int creatureType,
    int poisonAttack,
    struct RngState_Compat* rng,
    int* outAdjusted)
{
    int resistance;
    int randomBump;
    int numerator;
    int denominator;
    if (outAdjusted == 0) return 0;
    *outAdjusted = 0;
    if (poisonAttack <= 0) return 1;  /* nothing to adjust */
    if (creatureType < 0 || creatureType >= CREATURE_TYPE_COUNT) return 0;
    /* ReDMCSB always uses an RNG, but v1 callers can pass NULL when
     * they don't have a stateful rng handy (deterministic test harness,
     * projection onto a known creature without a per-tick rng). When
     * rng is NULL we treat the random bump as 0, which is the
     * lower-bound of the ((poisonAttack + random(4)) << 3) term. This
     * keeps the contract "F0192 always returns a number" while still
     * letting tests pin the value. */
    resistance = (int)g_poisonResistance[creatureType];
    if (resistance == FIRESTAFF_POISON_IMMUNE) {
        return 1;  /* immune — caller observes outAdjusted = 0 */
    }
    /* ReDMCSB: ((poisonAttack + random(4)) << 3) / (resistance + 1) */
    randomBump = (rng != 0) ? F0732_COMBAT_RngRandom_Compat(rng, 4) : 0;
    numerator  = (poisonAttack + randomBump) << 3;
    denominator = resistance + 1;
    if (denominator <= 0) denominator = 1;  /* belt-and-braces */
    *outAdjusted = numerator / denominator;
    return 1;
}

/* ==========================================================
 *  Group E — Timeline bridge (F0739)
 * ========================================================== */

int F0739_COMBAT_BuildTimelineEvent_Compat(
    const struct CombatAction_Compat* action,
    const struct CombatResult_Compat* result,
    uint32_t nowTick,
    struct TimelineEvent_Compat* outEvent)
{
    if (action == 0 || result == 0 || outEvent == 0) return 0;

    memset(outEvent, 0, sizeof(*outEvent));

    if (result->followupEventKind == TIMELINE_EVENT_INVALID) {
        outEvent->kind = TIMELINE_EVENT_INVALID;
        return 0;
    }

    outEvent->kind = result->followupEventKind;
    outEvent->fireAtTick = nowTick + (uint32_t)action->scheduleDelayTicks;
    outEvent->mapIndex = action->targetMapIndex;
    outEvent->mapX = action->targetMapX;
    outEvent->mapY = action->targetMapY;
    outEvent->cell = action->targetCell;
    outEvent->aux0 = result->followupEventAux0;
    outEvent->aux1 = action->attackerSlotOrCreatureIndex;
    outEvent->aux2 = action->defenderSlotOrCreatureIndex;
    outEvent->aux3 = result->damageApplied;
    outEvent->aux4 = result->outcome;
    return 1;
}

/* ==========================================================
 *  Group F — Serialisation (F0740–F0747)
 * ========================================================== */

int F0740_COMBAT_ActionSerialize_Compat(
    const struct CombatAction_Compat* action,
    unsigned char* outBuf,
    int outBufSize)
{
    if (action == 0 || outBuf == 0) return 0;
    if (outBufSize < COMBAT_ACTION_SERIALIZED_SIZE) return 0;

    write_i32_le(outBuf +  0, action->kind);
    write_i32_le(outBuf +  4, action->allowedWounds);
    write_i32_le(outBuf +  8, action->attackTypeCode);
    write_i32_le(outBuf + 12, action->rawAttackValue);
    write_i32_le(outBuf + 16, action->targetMapIndex);
    write_i32_le(outBuf + 20, action->targetMapX);
    write_i32_le(outBuf + 24, action->targetMapY);
    write_i32_le(outBuf + 28, action->targetCell);
    write_i32_le(outBuf + 32, action->attackerSlotOrCreatureIndex);
    write_i32_le(outBuf + 36, action->defenderSlotOrCreatureIndex);
    write_i32_le(outBuf + 40, action->scheduleDelayTicks);
    write_i32_le(outBuf + 44, action->flags);
    return 1;
}

int F0741_COMBAT_ActionDeserialize_Compat(
    struct CombatAction_Compat* action,
    const unsigned char* buf,
    int bufSize)
{
    if (action == 0 || buf == 0) return 0;
    if (bufSize < COMBAT_ACTION_SERIALIZED_SIZE) return 0;

    action->kind                        = read_i32_le(buf +  0);
    action->allowedWounds               = read_i32_le(buf +  4);
    action->attackTypeCode              = read_i32_le(buf +  8);
    action->rawAttackValue              = read_i32_le(buf + 12);
    action->targetMapIndex              = read_i32_le(buf + 16);
    action->targetMapX                  = read_i32_le(buf + 20);
    action->targetMapY                  = read_i32_le(buf + 24);
    action->targetCell                  = read_i32_le(buf + 28);
    action->attackerSlotOrCreatureIndex = read_i32_le(buf + 32);
    action->defenderSlotOrCreatureIndex = read_i32_le(buf + 36);
    action->scheduleDelayTicks          = read_i32_le(buf + 40);
    action->flags                       = read_i32_le(buf + 44);
    return 1;
}

int F0742_COMBAT_ResultSerialize_Compat(
    const struct CombatResult_Compat* result,
    unsigned char* outBuf,
    int outBufSize)
{
    if (result == 0 || outBuf == 0) return 0;
    if (outBufSize < COMBAT_RESULT_SERIALIZED_SIZE) return 0;

    write_i32_le(outBuf +  0, result->outcome);
    write_i32_le(outBuf +  4, result->damageApplied);
    write_i32_le(outBuf +  8, result->rawAttackRoll);
    write_i32_le(outBuf + 12, result->defenseRoll);
    write_i32_le(outBuf + 16, result->hitLanded);
    write_i32_le(outBuf + 20, result->wasCritical);
    write_i32_le(outBuf + 24, result->woundMaskAdded);
    write_i32_le(outBuf + 28, result->poisonAttackPending);
    write_i32_le(outBuf + 32, result->targetKilled);
    write_i32_le(outBuf + 36, result->creatureSlotRemoved);
    write_i32_le(outBuf + 40, result->followupEventKind);
    write_i32_le(outBuf + 44, result->followupEventAux0);
    write_i32_le(outBuf + 48, result->rngCallCount);
    write_i32_le(outBuf + 52, result->wakeFromRest);
    return 1;
}

int F0743_COMBAT_ResultDeserialize_Compat(
    struct CombatResult_Compat* result,
    const unsigned char* buf,
    int bufSize)
{
    if (result == 0 || buf == 0) return 0;
    if (bufSize < COMBAT_RESULT_SERIALIZED_SIZE) return 0;

    result->outcome               = read_i32_le(buf +  0);
    result->damageApplied         = read_i32_le(buf +  4);
    result->rawAttackRoll         = read_i32_le(buf +  8);
    result->defenseRoll           = read_i32_le(buf + 12);
    result->hitLanded             = read_i32_le(buf + 16);
    result->wasCritical           = read_i32_le(buf + 20);
    result->woundMaskAdded        = read_i32_le(buf + 24);
    result->poisonAttackPending   = read_i32_le(buf + 28);
    result->targetKilled          = read_i32_le(buf + 32);
    result->creatureSlotRemoved   = read_i32_le(buf + 36);
    result->followupEventKind     = read_i32_le(buf + 40);
    result->followupEventAux0     = read_i32_le(buf + 44);
    result->rngCallCount          = read_i32_le(buf + 48);
    result->wakeFromRest          = read_i32_le(buf + 52);
    return 1;
}

int F0744_COMBAT_ChampionSnapshotSerialize_Compat(
    const struct CombatantChampionSnapshot_Compat* champ,
    unsigned char* outBuf,
    int outBufSize)
{
    int i;
    if (champ == 0 || outBuf == 0) return 0;
    if (outBufSize < COMBATANT_CHAMPION_SERIALIZED_SIZE) return 0;
    /* The legacy format has one shield field; never silently lose the
     * independent F0313 runtime layer. Savegame formats are unchanged. */
    if (champ->separateBodyShield || champ->skillLevelNinja) return 0;

    write_i32_le(outBuf +  0, champ->championIndex);
    write_i32_le(outBuf +  4, champ->currentHealth);
    write_i32_le(outBuf +  8, champ->dexterity);
    write_i32_le(outBuf + 12, champ->strengthActionHand);
    write_i32_le(outBuf + 16, champ->skillLevelParry);
    write_i32_le(outBuf + 20, champ->skillLevelAction);
    write_i32_le(outBuf + 24, champ->statisticVitality);
    write_i32_le(outBuf + 28, champ->statisticAntifire);
    write_i32_le(outBuf + 32, champ->statisticAntimagic);
    write_i32_le(outBuf + 36, champ->actionHandIcon);
    write_i32_le(outBuf + 40, champ->wounds);
    for (i = 0; i < 6; i++) {
        write_i32_le(outBuf + 44 + (i * 4), champ->woundDefense[i]);
    }
    write_i32_le(outBuf + 68, champ->isResting);
    write_i32_le(outBuf + 72, champ->partyShieldDefense);
    return 1;
}

int F0745_COMBAT_ChampionSnapshotDeserialize_Compat(
    struct CombatantChampionSnapshot_Compat* champ,
    const unsigned char* buf,
    int bufSize)
{
    int i;
    if (champ == 0 || buf == 0) return 0;
    if (bufSize < COMBATANT_CHAMPION_SERIALIZED_SIZE) return 0;
    champ->separateBodyShield = 0;
    champ->bodyShieldDefense = 0;
    champ->skillLevelNinja = 0;

    champ->championIndex      = read_i32_le(buf +  0);
    champ->currentHealth      = read_i32_le(buf +  4);
    champ->dexterity          = read_i32_le(buf +  8);
    champ->strengthActionHand = read_i32_le(buf + 12);
    champ->skillLevelParry    = read_i32_le(buf + 16);
    champ->skillLevelAction   = read_i32_le(buf + 20);
    champ->statisticVitality  = read_i32_le(buf + 24);
    champ->statisticAntifire  = read_i32_le(buf + 28);
    champ->statisticAntimagic = read_i32_le(buf + 32);
    champ->actionHandIcon     = read_i32_le(buf + 36);
    champ->wounds             = read_i32_le(buf + 40);
    for (i = 0; i < 6; i++) {
        champ->woundDefense[i] = read_i32_le(buf + 44 + (i * 4));
    }
    champ->isResting          = read_i32_le(buf + 68);
    champ->partyShieldDefense = read_i32_le(buf + 72);
    return 1;
}

int F0746_COMBAT_CreatureSnapshotSerialize_Compat(
    const struct CombatantCreatureSnapshot_Compat* creature,
    unsigned char* outBuf,
    int outBufSize)
{
    if (creature == 0 || outBuf == 0) return 0;
    if (outBufSize < COMBATANT_CREATURE_SERIALIZED_SIZE) return 0;

    write_i32_le(outBuf +  0, creature->creatureType);
    write_i32_le(outBuf +  4, creature->attack);
    write_i32_le(outBuf +  8, creature->defense);
    write_i32_le(outBuf + 12, creature->dexterity);
    write_i32_le(outBuf + 16, creature->baseHealth);
    write_i32_le(outBuf + 20, creature->poisonAttack);
    write_i32_le(outBuf + 24, creature->attackType);
    write_i32_le(outBuf + 28, creature->attributes);
    write_i32_le(outBuf + 32, creature->woundProbabilities);
    write_i32_le(outBuf + 36, creature->properties);
    write_i32_le(outBuf + 40, creature->doubledMapDifficulty);
    write_i32_le(outBuf + 44, creature->creatureIndex);
    write_i32_le(outBuf + 48, creature->healthBefore);
    return 1;
}

int F0747_COMBAT_CreatureSnapshotDeserialize_Compat(
    struct CombatantCreatureSnapshot_Compat* creature,
    const unsigned char* buf,
    int bufSize)
{
    if (creature == 0 || buf == 0) return 0;
    if (bufSize < COMBATANT_CREATURE_SERIALIZED_SIZE) return 0;

    creature->creatureType         = read_i32_le(buf +  0);
    creature->attack               = read_i32_le(buf +  4);
    creature->defense              = read_i32_le(buf +  8);
    creature->dexterity            = read_i32_le(buf + 12);
    creature->baseHealth           = read_i32_le(buf + 16);
    creature->poisonAttack         = read_i32_le(buf + 20);
    creature->attackType           = read_i32_le(buf + 24);
    creature->attributes           = read_i32_le(buf + 28);
    creature->woundProbabilities   = read_i32_le(buf + 32);
    creature->properties           = read_i32_le(buf + 36);
    creature->doubledMapDifficulty = read_i32_le(buf + 40);
    creature->creatureIndex        = read_i32_le(buf + 44);
    creature->healthBefore         = read_i32_le(buf + 48);
    return 1;
}

int F0747a_COMBAT_WeaponProfileSerialize_Compat(
    const struct WeaponProfile_Compat* weapon,
    unsigned char* outBuf,
    int outBufSize)
{
    if (weapon == 0 || outBuf == 0) return 0;
    if (outBufSize < WEAPON_PROFILE_SERIALIZED_SIZE) return 0;

    write_i32_le(outBuf +  0, weapon->weaponType);
    write_i32_le(outBuf +  4, weapon->weaponClass);
    write_i32_le(outBuf +  8, weapon->weaponStrength);
    write_i32_le(outBuf + 12, weapon->kineticEnergy);
    write_i32_le(outBuf + 16, weapon->hitProbability);
    write_i32_le(outBuf + 20, weapon->damageFactor);
    write_i32_le(outBuf + 24, weapon->skillIndex);
    write_i32_le(outBuf + 28, weapon->attributes);
    return 1;
}

int F0747b_COMBAT_WeaponProfileDeserialize_Compat(
    struct WeaponProfile_Compat* weapon,
    const unsigned char* buf,
    int bufSize)
{
    if (weapon == 0 || buf == 0) return 0;
    if (bufSize < WEAPON_PROFILE_SERIALIZED_SIZE) return 0;

    weapon->weaponType     = read_i32_le(buf +  0);
    weapon->weaponClass    = read_i32_le(buf +  4);
    weapon->weaponStrength = read_i32_le(buf +  8);
    weapon->kineticEnergy  = read_i32_le(buf + 12);
    weapon->hitProbability = read_i32_le(buf + 16);
    weapon->damageFactor   = read_i32_le(buf + 20);
    weapon->skillIndex     = read_i32_le(buf + 24);
    weapon->attributes     = read_i32_le(buf + 28);
    return 1;
}
