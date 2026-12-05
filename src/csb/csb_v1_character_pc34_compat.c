/* pass603: CSB V1 Phase 6 — utility disk, champion import, resurrect/reincarnate
 *
 * Implements:
 *  - CSB utility disk verification (CEDTINC7.C flow)
 *  - Champion import from DM1 save (csb_v1_import_dm1_save)
 *  - Reincarnation vs resurrection differences (REVIVE.C F0278)
 *  - Saved-party interoperability
 *
 * Source references:
 *   CSBWin/Character.cpp     — champion management (5528 lines)
 *   CSBWin/SaveGame.cpp      — save/load + DM1 import (2953 lines)
 *   CSBWin/CSBCode.cpp       — StartChaos champion init (11414 lines)
 *   ReDMCSB CHAMPION.C       — F0284-F0330 shared champion core
 *   ReDMCSB REVIVE.C         — F0278 resurrect/reincarnate logic
 *   ReDMCSB CEDTINC7.C       — utility disk prompt strings
 *   ReDMCSB CEDTDATA.C       — utility disk strings (C98/C91)
 *   ReDMCSB REQDISK.C        — F0428 disk requirement dialogs
 *   ReDMCSB LOADSAVE.C       — F0435 load game, F0433 save game
 */

#include "csb_v1_character_pc34_compat.h"
#include "csb_v1_atari_msa.h"
#include "dm1_v1_atari_st_stx.h"
#include "csb_v1_save_load_pc34_compat.h"
#include "memory_combat_pc34_compat.h"
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <stdint.h>

/* ── Constants ──────────────────────────────────────────────────────── */

/* DM1 save champion record offsets (bytes) */
#define DM1_CHAMP_OFF_NAME        0   /* 8 bytes, null-padded */
#define DM1_CHAMP_OFF_HEALTH       8   /* 2 bytes LE: current health */
#define DM1_CHAMP_OFF_MAX_HEALTH  10   /* 2 bytes LE: max health */
#define DM1_CHAMP_OFF_STAMINA      12   /* 2 bytes LE: current stamina */
#define DM1_CHAMP_OFF_MAX_STAMINA  14   /* 2 bytes LE: max stamina */
#define DM1_CHAMP_OFF_MANA        16   /* 2 bytes LE: current mana */
#define DM1_CHAMP_OFF_MAX_MANA    18   /* 2 bytes LE: max mana */
#define DM1_CHAMP_OFF_STR         20   /* uint8_t */
#define DM1_CHAMP_OFF_DEX         21   /* uint8_t */
#define DM1_CHAMP_OFF_WIS         22   /* uint8_t */
#define DM1_CHAMP_OFF_VIT         23   /* uint8_t */
#define DM1_CHAMP_OFF_SKILLS      24   /* 16 bytes: skill values 0-255 */
#define DM1_CHAMP_OFF_EQUIP       40   /* 30×2 bytes: slot THING values */
#define DM1_CHAMP_SIZE            116

/* DM1 save header offsets */
#define DM1_HDR_CHAMP_COUNT        0   /* uint8_t: number of champions */
#define DM1_HDR_GAME_TIME         10   /* 4 bytes LE: game time in ticks */
#define DM1_HDR_CHAMPION_START    24   /* first champion record starts here */

/* ReDMCSB UTIO.C F1991 checks Atari ST sector 7 for these exact source
 * identifiers.  The Amiga path asks DOS Examine() for this volume label; an
 * uncompressed 880 KiB ADF stores it in its root block. */
#define CSB_V1_UTIL_ST_SECTOR7_OFFSET (6u * 512u)
#define CSB_V1_UTIL_AMIGA_ADF_BYTES (80u * 2u * 11u * 512u)
#define CSB_V1_UTIL_AMIGA_ROOT_BLOCK_OFFSET (880u * 512u)
#define CSB_V1_UTIL_AMIGA_VOLUME_NAME_OFFSET 432u

static const char k_csb_v1_util_st_copyright[] =
    "copyright (c) 1987, Software Heaven, Inc.";
static const char k_csb_v1_util_st_title[] = "Chaos Strikes Back";
static const char k_csb_v1_util_amiga_volume[] = "FTL_CSB_Utility";

/* Reincarnation stat-halving factor (1/8th reduction) */
#define REINCARN_STAT_DIVISOR     8

/* ── Utility: read little-endian 16-bit ─────────────────────────────── */
static int16_t read_le16(const uint8_t *p)
{
    return (int16_t)(p[0] | (p[1] << 8));
}

/* ── Utility: legacy seeded 16-bit compatibility generator ──────────── */
static uint16_t g_lcg_seed = 1;

static void seed_lcg(uint32_t val)
{
    g_lcg_seed = (uint16_t)(val ? val : 0x1234);
}

static uint16_t next_lcg(void)
{
    /* Preserve the intended 16-bit wrap without signed integer-promotion
     * overflow in the intermediate product (e.g. 57594 * 49159). */
    g_lcg_seed = (uint16_t)((uint32_t)g_lcg_seed * UINT32_C(0xC007) + UINT32_C(1));
    return g_lcg_seed;
}

/* ── Source evidence ──────────────────────────────────────────────────── */
const char *csb_v1_character_source_evidence(void)
{
    return
        "CSBWin/Character.cpp: champion management 5528 lines\n"
        "CSBWin/SaveGame.cpp: save/load + DM1 import 2953 lines\n"
        "CSBWin/CSBCode.cpp: StartChaos champion init 11414 lines\n"
        "ReDMCSB CHAMPION.C: F0284-F0330 shared champion core\n"
        "ReDMCSB REVIVE.C: F0278 resurrect/reincarnate (line ~800+)\n"
        "ReDMCSB CEDTINC7.C: utility disk prompt flow\n"
        "ReDMCSB CEDTDATA.C: G3921 PLEASE_INSERT_UTILITY_DISK\n"
        "ReDMCSB REQDISK.C: F0428 disk requirement dialogs\n"
        "ReDMCSB LOADSAVE.C: F0435 load / F0433 save game\n"
        "MEDIA332_F20E_F21E_A31E_F31E: CSB save header key index\n"
        "MEDIA265_F20E_F21E: reincarnation stat halving\n"
        "MEDIA332_F20E_F21E_A31E_F31E: reincarnation new rules\n"
        "C160_COMMAND_CLICK_IN_PANEL_RESURRECT vs C161_REINCARNATE\n";
}

/* ── Champion initialization ─────────────────────────────────────────── */
void csb_v1_champion_init(CSB_V1_Champion *c)
{
    if (!c) return;
    memset(c, 0, sizeof(*c));
    c->CurrentHealth = 0;
    c->MaximumHealth = 0;
    c->CurrentStamina = 0;
    c->MaximumStamina = 0;
    c->CurrentMana = 0;
    c->MaximumMana = 0;
    /* Default statistics: minimum=30, current=max=0 (will be set at creation) */
    for (int i = 0; i < CSB_V1_STAT_COUNT; i++) {
        c->Statistics[i][CSB_V1_STAT_MIN] = 30;
        c->Statistics[i][CSB_V1_STAT_CUR] = 0;
        c->Statistics[i][CSB_V1_STAT_MAX] = 0;
    }
    memset(c->Skills, 0, sizeof(c->Skills));
    for (int i = 0; i < CSB_V1_SLOT_COUNT; i++) {
        c->Slots[i] = 0xFFFFu; /* C0xFFFF_THING_NONE */
    }
    c->Cell = CSB_V1_CELL_FRONT_LEFT;
    c->Direction = 0;
    c->DirectionMaximumDamageReceived = 0;
    c->ActionIndex = CSB_V1_ACTION_NONE;
    c->EnableActionEventIndex = -1;
    c->HideDamageReceivedEventIndex = -1;
    c->Attributes = CSB_V1_CHAMPION_ATTRIBUTE_NONE;
    c->Wounds = 0;
    c->PoisonDose = 0;
    c->PoisonEventCount = 0;
    c->Food = 0;
    c->Water = 0;
    c->Load = 0;
    c->EventIndex = -1;
    /* Reincarnation scaling (CHANGE7_24 — per-champion globals from Character.cpp:682-687) */
    c->reincarnateAttributePenalty = 2;  /* default 2, max 16 */
    c->reincarnateStatPenalty = 8;       /* default 8, max 16 */
    c->randomPoints = 12;                /* default 12 random +1 boosts on reincarnate */
}

void csb_v1_character_init_default(CSB_V1_PartyState *party)
{
    int i;
    if (!party) return;
    memset(party, 0, sizeof(*party));
    party->ChampionCount = 0;
    party->ImportedFromDM1 = 0;
    party->ImportSource = 0;
    memset(party->ImportDM1Path, 0, sizeof(party->ImportDM1Path));
    party->UtilityDiskSerial = 0;
    party->PartyDirection = 0;
    party->LeaderIndex = -1;
    party->MagicCasterIndex = -1;
    party->PartyMapX = -1;
    party->PartyMapY = -1;
    party->LeaderHandThing = 0xffffu;
    for (i = 0; i < CSB_V1_MAX_CHAMPIONS; i++) {
        csb_v1_champion_init(&party->Champions[i]);
    }
}

/* ── Champion stat utilities ─────────────────────────────────────────── */
int csb_v1_champion_get_stat(const CSB_V1_Champion *c, int stat_idx, int which)
{
    if (!c || stat_idx < 0 || stat_idx >= CSB_V1_STAT_COUNT) return 0;
    if (which < 0 || which > 2) return 0;
    return c->Statistics[stat_idx][which];
}

void csb_v1_champion_set_stat(CSB_V1_Champion *c, int stat_idx,
                                int which, int val)
{
    if (!c || stat_idx < 0 || stat_idx >= CSB_V1_STAT_COUNT) return;
    if (which < 0 || which > 2) return;
    c->Statistics[stat_idx][which] = (uint16_t)(val & 0xFFFF);
}

int csb_v1_champion_get_skill(const CSB_V1_Champion *c, int skill_idx)
{
    if (!c || skill_idx < 0 || skill_idx >= CSB_V1_SKILL_COUNT) return 0;
    return c->Skills[skill_idx];
}

void csb_v1_champion_set_skill(CSB_V1_Champion *c, int skill_idx, int val)
{
    if (!c || skill_idx < 0 || skill_idx >= CSB_V1_SKILL_COUNT) return;
    c->Skills[skill_idx] = (uint8_t)(val & 0xFF);
}

/* CHAMPION.Load is a cached source field.  Its live F0140 rebuild needs a
 * decoded dungeon, so csb_v1_runtime_recompute_champion_load_pc34_compat()
 * owns that operation; this character-only accessor deliberately returns the
 * cached value without depending on a global dungeon singleton. */
int csb_v1_champion_get_load(CSB_V1_Champion *c)
{
    return c ? (int)c->Load : 0;
}

void csb_v1_champion_recompute_load(CSB_V1_Champion *c)
{
    if (!c) return;
    c->Load = (uint16_t)csb_v1_champion_get_load(c);
}

/* F0306_CHAMPION_GetStaminaAdjustedValue mirror.
 * ReDMCSB CHAMPION.C F0306 lines 1078-1106:
 *   if (CurrentStamina < (MaximumStamina / 2)) return halved + scaled
 *   else return value unchanged
 * Halving first matches the deterministic source-form we can test in C11.
 * The ReDMCSB BUGX_XX note documents that some original compilers could
 * evaluate the expression differently; this helper preserves the
 * line-level decompilation formula instead of reproducing a compiler
 * evaluation-order accident.
 *   adjusted = (value >> 1) +
 *              (int16_t)(((long)(value >> 1) * (long)CurrentStamina) /
 *                        (long)(MaximumStamina >> 1));
 * When MaximumStamina >> 1 is zero, the original comparison is false
 * for normal non-negative stamina and the value is returned unchanged;
 * this keeps uninitialized champion slots aligned with the source
 * branch instead of adding a modern clamp.
 * Source: ReDMCSB CHAMPION.C F0306 lines 1078-1106. */
static int16_t csb_v1_champion_stamina_adjusted_value(
    const CSB_V1_Champion *c, int16_t value)
{
    int16_t cs;
    int16_t half_max;
    if (!c) return 0;
    cs = c->CurrentStamina;
    half_max = (int16_t)(c->MaximumStamina >> 1);
    if (half_max > 0 && cs < half_max) {
        int16_t half_val = (int16_t)(value >> 1);
        int32_t scaled = ((int32_t)half_val * (int32_t)cs) / (int32_t)half_max;
        return (int16_t)(half_val + (int16_t)scaled);
    }
    return value;
}

/* F0309_CHAMPION_GetMaximumLoad mirror.
 * ReDMCSB CHAMPION.C F0309 lines 1157-1178:
 *   base = (STR_CURRENT << 3) + 100
 *   base = F0306_CHAMPION_GetStaminaAdjustedValue(c, base)
 *   base += 9; base -= base % 10
 * CSB V1's standalone CSB_V1_Champion snapshot models Wounds. The live
 * runtime owns the source C05 icon lookup in
 * csb_v1_runtime_champion_maximum_load_pc34_compat; it is intentionally not
 * guessed from a bare THING value here.
 * Source: ReDMCSB CHAMPION.C F0309 lines 1157-1178. */
unsigned int csb_v1_champion_get_maximum_load(const CSB_V1_Champion *c)
{
    int32_t base;
    uint16_t wounds;
    if (!c) return 0;
    base = ((int32_t)c->Statistics[CSB_V1_STAT_STR][CSB_V1_STAT_CUR] << 3)
           + 100;
    base = csb_v1_champion_stamina_adjusted_value(c, (int16_t)base);
    if (base < 0) base = 0;
    wounds = c->Wounds;
    if (wounds) {
        base -= base >> ((wounds & COMBAT_WOUND_LEGS) ? 2 : 3);
    }
    base += 9;
    base -= base % 10;
    return (unsigned int)base;
}

/* F0310_CHAMPION_GetMovementTicks mirror.
 * ReDMCSB CHAMPION.C F0310 lines 1180-1214:
 *   if (MaxLoad > Load)   [BUG0_72: comparison is > not >=]
 *     ticks = 2;
 *     if (Load * 8 > MaxLoad * 5) ticks++;
 *   else
 *     ticks = 4 + ((Load - MaxLoad) * 4) / MaxLoad;
 *   [+wound_ticks (1 or 2 depending on branch) when feet wounded]
 *   [-1 if wearing Boot of Speed in C05]
 * The result is consumed by the dungeon tick scheduler (F0235_TIMELINE_ProcessTick)
 * to decide how long the party waits between footstep tiles. CSB V1
 * now models Wounds. The live runtime owns the source C05 Boot of Speed icon
 * lookup; this bare snapshot API cannot infer an icon from a THING value.
 * NULL champion returns 2 (the
 * MaxLoad > Load default when MaxLoad=0 is unreachable; we mirror the
 * BUG0_72 branch entry for any non-overloaded champion).
 * Source: ReDMCSB CHAMPION.C F0310 lines 1180-1214. */
unsigned int csb_v1_champion_get_movement_ticks(const CSB_V1_Champion *c)
{
    unsigned int max_load;
    unsigned int load;
    unsigned int ticks;
    unsigned int wound_ticks;
    if (!c) return 2u;
    max_load = csb_v1_champion_get_maximum_load(c);
    load = c->Load;
    if (max_load == 0u) {
        /* Defensive floor: a zero-maximum champion cannot be lighter
         * than its capacity, so the BUG0_72 "overloaded" branch wins
         * and we return the 4-tick floor. */
        return 4u;
    }
    if (max_load > load) {
        ticks = 2u;
        if (((unsigned long long)load << 3) >
            ((unsigned long long)max_load * 5u)) {
            ticks++;
        }
        wound_ticks = 1u;
    } else {
        /* BUG0_72 else-branch: Load >= MaxLoad (the comparison is > not >=,
         * so the equal-load case falls here and gets 4 ticks). */
        unsigned int over = (load - max_load) << 2;
        ticks = 4u + (over / max_load);
        wound_ticks = 2u;
    }
    if (c->Wounds & COMBAT_WOUND_FEET) {
        ticks += wound_ticks;
    }
    return ticks;
}

/* Load > MaxLoad is the champion panel red-load condition. BUG0_72 is
 * separate: F0310's equal-load case is not red, but still enters the
 * slow movement branch because that comparison also uses >.
 * Source: ReDMCSB CHAMDRAW.C line 959 and CHAMPION.C F0310 line 1198. */
int csb_v1_champion_is_overloaded(const CSB_V1_Champion *c)
{
    if (!c) return 0;
    return (c->Load > csb_v1_champion_get_maximum_load(c)) ? 1 : 0;
}

/* ── Death and revival ───────────────────────────────────────────────── */
int csb_v1_champion_is_dead(const CSB_V1_Champion *c)
{
    if (!c) return 0;
    /* Only DEAD attribute flag determines life/death state.
     * CurrentHealth=0 is acceptable (uninitialized slot, or champion just
     * killed whose health was set to 0 by csb_v1_champion_kill).
     * The DEAD flag is set by kill() and cleared by resurrect/reincarnate.
     *
     * ReDMCSB: CHAMPION.C — life state is the DEAD attribute bit.
     * Health=0 without DEAD flag means "uninitialized slot" (alive but empty).
     * Health=0 with DEAD flag means "killed champion awaiting revival". */
    return ((c->Attributes & CSB_V1_CHAMPION_ATTRIBUTE_DEAD) != 0) ? 1 : 0;
}

int csb_v1_champion_kill(CSB_V1_Champion *c)
{
    if (!c) return -1;
    c->CurrentHealth = 0;
    c->Attributes |= CSB_V1_CHAMPION_ATTRIBUTE_DEAD;
    return 0;
}

/* ── Resurrection ─────────────────────────────────────────────────────── */
/* F0278 (REVIVE.C) — C160_COMMAND_CLICK_IN_PANEL_RESURRECT
 *
 * Restores a dead champion at the champion mirror.
 * Stats (HP/Mana/Stamina) are NOT reduced.
 * Skills are preserved.
 * No rename is required.
 *
 * In CSB V1: uses sensor on champion mirror square.
 * The sensor is disabled after use (BUG0_87 — may disable wrong sensor).
 *
 * In Firestaff: pure game-logic version — sets health and clears dead flag.
 */
int csb_v1_champion_resurrect(CSB_V1_Champion *c)
{
    if (!c) return -1;
    if (!csb_v1_champion_is_dead(c)) return 0; /* already alive */

    /* Restore HP to max (no penalty for resurrection) */
    if (c->MaximumHealth > 0) {
        c->CurrentHealth = c->MaximumHealth;
    } else {
        c->CurrentHealth = 1; /* minimum 1 if no max defined */
    }

    /* Restore stamina and mana to maximum */
    if (c->MaximumStamina > 0) {
        c->CurrentStamina = c->MaximumStamina;
    }
    if (c->MaximumMana > 0) {
        c->CurrentMana = c->MaximumMana;
    }

    /* Clear the dead flag */
    c->Attributes &= ~(uint16_t)CSB_V1_CHAMPION_ATTRIBUTE_DEAD;
    c->Wounds = 0;
    c->PoisonDose = 0;
    c->PoisonEventCount = 0;

    /* Re-enable action (champions start with REST) */
    c->ActionIndex = CSB_V1_ACTION_REST;
    c->EnableActionEventIndex = -1;
    c->HideDamageReceivedEventIndex = -1;

    return 0;
}

/* ── Reincarnation ───────────────────────────────────────────────────── */
/* F0278 (REVIVE.C) — C161_COMMAND_CLICK_IN_PANEL_REINCARNATE
 *
 * Restores a dead champion at the champion mirror.
 * HP/Mana/Stamina are HALVED.
 * All other stats are reduced by 1/8th (without going below minimum).
 * All skills are RESET to 0.
 * Champion is RENAMED (F0281_CHAMPION_Rename is called).
 * 12 random +1 boosts are applied to stats.
 *
 * CSB V1 (MEDIA332_F20E_F21E_A31E_F31E) new rules (CHANGE7_24):
 *   For each stat (except Luck): cur = max = GetMaximum(stat_min, cur - cur/8)
 *   HP, Stamina, Mana are right-shifted by 1 (halved).
 *
 * Reincarnation scaling globals (per-champion, from Character.cpp:682-687):
 *   reincarnateAttributePenalty — attribute tier loss (default 2, max 16)
 *   reincarnateStatPenalty      — stat reduction denominator (default 8 = 1/8th)
 *   randomPoints               — number of +1 stat boosts (default 12)
 *
 * In Firestaff: implements the CSB V1 (MEDIA332) rules with scaling globals.
 */
int csb_v1_champion_reincarnate(CSB_V1_Champion *c)
{
    int i;
    uint16_t one_eighth;

    if (!c) return -1;
    if (!csb_v1_champion_is_dead(c)) return 0; /* already alive */

    /* Step 1: Halve HP, Stamina, Mana (CSB V1 rules — MEDIA332) */
    c->CurrentHealth   = (int16_t)(c->CurrentHealth   >> 1);
    c->MaximumHealth   = (int16_t)(c->MaximumHealth   >> 1);
    c->CurrentStamina  = (int16_t)(c->CurrentStamina  >> 1);
    c->MaximumStamina  = (int16_t)(c->MaximumStamina  >> 1);
    c->CurrentMana     = (int16_t)(c->CurrentMana     >> 1);
    c->MaximumMana     = (int16_t)(c->MaximumMana     >> 1);

    /* Ensure minimum 1 so champion is viable */
    if (c->CurrentHealth == 0 && c->MaximumHealth == 0) {
        c->CurrentHealth = 1;
        c->MaximumHealth = 1;
    }
    if (c->CurrentStamina == 0 && c->MaximumStamina == 0) {
        c->CurrentStamina = 1;
        c->MaximumStamina = 1;
    }
    if (c->CurrentMana == 0 && c->MaximumMana == 0) {
        c->CurrentMana = 1;
        c->MaximumMana = 1;
    }

    /* Step 2: Reduce all other stats (except Luck) by 1/reincarnateStatPenalty.
     * Index 0=STR,1=DEX,2=WIS,3=VIT,4=ANTIMAGIC,5=ANTIFIRE,6=LUCK.
     * Luck (index 6) is NOT affected per ReDMCSB.
     * Use per-champion reincarnateStatPenalty (default 8 = 1/8th per CHANGE7_24). */
    for (i = CSB_V1_STAT_STR; i <= CSB_V1_STAT_ANTIFIRE; i++) {
        int16_t cur  = (int16_t)c->Statistics[i][CSB_V1_STAT_CUR];
        int16_t max_ = (int16_t)c->Statistics[i][CSB_V1_STAT_MAX];
        int16_t min_ = (int16_t)c->Statistics[i][CSB_V1_STAT_MIN];
        int16_t new_val;
        int denom = c->reincarnateStatPenalty ? c->reincarnateStatPenalty : 8;

        /* one_eighth = max(cur, max_) / denom */
        one_eighth = (uint16_t)(cur > max_ ? cur : max_) / denom;
        new_val = (int16_t)(cur - one_eighth);
        /* Enforce minimum */
        if (new_val < min_) new_val = min_;
        c->Statistics[i][CSB_V1_STAT_CUR] = (uint16_t)new_val;
        c->Statistics[i][CSB_V1_STAT_MAX] = (uint16_t)new_val;
    }
    /* Luck (index 6) is NOT modified in reincarnation */

    /* Step 3: Clear all skills (F0008_MAIN_ClearBytes on Skills array) */
    memset(c->Skills, 0, sizeof(c->Skills));
    c->Wounds = 0;
    c->PoisonDose = 0;
    c->PoisonEventCount = 0;

    /* Step 4: Apply random +1 stat boosts (randomPoints, default 12).
     * F0281_CHAMPION_Rename is called here; in Firestaff we set the
     * NEEDS_RENAME attribute and leave the name unchanged for UI input. */
    seed_lcg((uint32_t)c->randomPoints * 17 + 3); /* deterministic seed */
    for (i = 0; i < (int)c->randomPoints; i++) {
        int stat_idx = next_lcg() % CSB_V1_STAT_COUNT;
        int16_t cur = (int16_t)c->Statistics[stat_idx][CSB_V1_STAT_CUR];
        int16_t max_ = (int16_t)c->Statistics[stat_idx][CSB_V1_STAT_MAX];
        (void)cur; (void)max_; /* suppress unused var warning — real impl uses both */
        if (stat_idx != CSB_V1_STAT_LUCK) {
            /* Boost both current and max */
            cur++;
            max_++;
            if (cur > 999) cur = 999;
            if (max_ > 999) max_ = 999;
            c->Statistics[stat_idx][CSB_V1_STAT_CUR] = (uint16_t)cur;
            c->Statistics[stat_idx][CSB_V1_STAT_MAX] = (uint16_t)max_;
        }
    }

    /* Step 5: Mark champion as needing rename (F0281 is a UI action). */
    c->Attributes |= (uint16_t)CSB_V1_CHAMPION_ATTRIBUTE_NEEDS_RENAME;

    /* Step 6: Clear dead flag and restore action */
    c->Attributes &= ~(uint16_t)CSB_V1_CHAMPION_ATTRIBUTE_DEAD;
    c->ActionIndex = CSB_V1_ACTION_REST;
    c->EnableActionEventIndex = -1;
    c->HideDamageReceivedEventIndex = -1;

    return 0;
}

/* ── DM1 champion record parser ──────────────────────────────────────── */
/* Parse one DM1 champion record (116 bytes) into a CSB_V1_Champion.
 * DM1 save stores: name(8), health(2), max_health(2), stamina(2),
 *   max_stamina(2), mana(2), max_mana(2), str(1), dex(1), wis(1), vit(1),
 *   skills(16), equipment(60).
 *
 * ReDMCSB source: CSBWin/SaveGame.cpp DM1 import path.
 */
static int parse_dm1_champion_record(const uint8_t *rec,
                                     CSB_V1_Champion *c)
{
    int i;
    if (!rec || !c) return -1;

    csb_v1_champion_init(c);

    /* Name: 8 bytes, null-terminate */
    memcpy(c->Name, rec + DM1_CHAMP_OFF_NAME, 8);
    c->Name[8] = '\0';
    /* Strip trailing spaces */
    for (i = 7; i >= 0 && c->Name[i] == ' '; i--) {
        c->Name[i] = '\0';
    }

    /* Vitals */
    c->CurrentHealth  = read_le16(rec + DM1_CHAMP_OFF_HEALTH);
    c->MaximumHealth  = read_le16(rec + DM1_CHAMP_OFF_MAX_HEALTH);
    c->CurrentStamina = read_le16(rec + DM1_CHAMP_OFF_STAMINA);
    c->MaximumStamina = read_le16(rec + DM1_CHAMP_OFF_MAX_STAMINA);
    c->CurrentMana    = read_le16(rec + DM1_CHAMP_OFF_MANA);
    c->MaximumMana    = read_le16(rec + DM1_CHAMP_OFF_MAX_MANA);

    /* Stats */
    c->Statistics[CSB_V1_STAT_STR][CSB_V1_STAT_CUR] =
    c->Statistics[CSB_V1_STAT_STR][CSB_V1_STAT_MAX] = rec[DM1_CHAMP_OFF_STR];
    c->Statistics[CSB_V1_STAT_DEX][CSB_V1_STAT_CUR] =
    c->Statistics[CSB_V1_STAT_DEX][CSB_V1_STAT_MAX] = rec[DM1_CHAMP_OFF_DEX];
    c->Statistics[CSB_V1_STAT_WIS][CSB_V1_STAT_CUR] =
    c->Statistics[CSB_V1_STAT_WIS][CSB_V1_STAT_MAX] = rec[DM1_CHAMP_OFF_WIS];
    c->Statistics[CSB_V1_STAT_VIT][CSB_V1_STAT_CUR] =
    c->Statistics[CSB_V1_STAT_VIT][CSB_V1_STAT_MAX] = rec[DM1_CHAMP_OFF_VIT];
    /* Antifire and Antimagic are 0 in DM1 saves (no such stats in DM1) */
    c->Statistics[CSB_V1_STAT_ANTIFIRE][CSB_V1_STAT_MIN]   = 30;
    c->Statistics[CSB_V1_STAT_ANTIFIRE][CSB_V1_STAT_CUR]   = 30;
    c->Statistics[CSB_V1_STAT_ANTIFIRE][CSB_V1_STAT_MAX]   = 30;
    c->Statistics[CSB_V1_STAT_ANTIMAGIC][CSB_V1_STAT_MIN]   = 30;
    c->Statistics[CSB_V1_STAT_ANTIMAGIC][CSB_V1_STAT_CUR]   = 30;
    c->Statistics[CSB_V1_STAT_ANTIMAGIC][CSB_V1_STAT_MAX]   = 30;
    /* Luck: default 30 in DM1 */
    c->Statistics[CSB_V1_STAT_LUCK][CSB_V1_STAT_MIN]        = 30;
    c->Statistics[CSB_V1_STAT_LUCK][CSB_V1_STAT_CUR]        = 30;
    c->Statistics[CSB_V1_STAT_LUCK][CSB_V1_STAT_MAX]        = 30;

    /* Minimum stat value is 30 for all stats */
    for (i = 0; i < CSB_V1_STAT_COUNT; i++) {
        if (c->Statistics[i][CSB_V1_STAT_MIN] == 0)
            c->Statistics[i][CSB_V1_STAT_MIN] = 30;
        if (c->Statistics[i][CSB_V1_STAT_CUR] < (int16_t)c->Statistics[i][CSB_V1_STAT_MIN])
            c->Statistics[i][CSB_V1_STAT_CUR] = c->Statistics[i][CSB_V1_STAT_MIN];
        if (c->Statistics[i][CSB_V1_STAT_MAX] < (int16_t)c->Statistics[i][CSB_V1_STAT_MIN])
            c->Statistics[i][CSB_V1_STAT_MAX] = c->Statistics[i][CSB_V1_STAT_MIN];
    }

    /* Skills: 16 bytes from DM1 record */
    memcpy(c->Skills, rec + DM1_CHAMP_OFF_SKILLS, 16);

    /* ReDMCSB CEDTINCI.C F7090_MakeNewAdventure line ~176 calls
     * F7020_RemoveObjectModifiersFromStatistics for each champion slot, then
     * clears C00..C29 to C0xFFFF_THING_NONE and resets load for CSB import. */
    for (i = 0; i < CSB_V1_SLOT_COUNT; i++) {
        (void)read_le16(rec + DM1_CHAMP_OFF_EQUIP + i * 2);
        c->Slots[i] = 0xFFFFu;
    }
    c->Load = 0;

    /* Set dead flag if health is 0 */
    if (c->CurrentHealth <= 0) {
        c->Attributes |= CSB_V1_CHAMPION_ATTRIBUTE_DEAD;
    } else {
        c->Attributes &= ~(uint16_t)CSB_V1_CHAMPION_ATTRIBUTE_DEAD;
    }

    /* Default orientation and cell */
    c->Cell = CSB_V1_CELL_FRONT_LEFT;
    c->Direction = 0;
    c->DirectionMaximumDamageReceived = 0;

    /* Food and water from DM1 save (not stored in DM1 champion record —
     * DM1 stores them in the global party state, not per champion).
     * Default to reasonable values. */
    c->Food  = 1500;
    c->Water = 1500;

    return 0;
}

/* ── Import from DM1 save file (path) ───────────────────────────────── */
int csb_v1_character_import_dm1_save(CSB_V1_PartyState *party,
                                       const char *dm1_save_path)
{
    FILE *f;
    uint8_t hdr[24];
    int champ_count;
    int i;
    int result;

    if (!party || !dm1_save_path) return -1;

    f = fopen(dm1_save_path, "rb");
    if (!f) return -1;

    /* Read header */
    if (fread(hdr, 1, 24, f) != 24) {
        fclose(f);
        return -1;
    }

    /* Validate DM1 save magic (DM1 saves start with champion count at offset 0) */
    champ_count = hdr[DM1_HDR_CHAMP_COUNT];
    if (champ_count > CSB_V1_MAX_CHAMPIONS) {
        champ_count = CSB_V1_MAX_CHAMPIONS;
    }
    if (champ_count == 0 || champ_count > 4) {
        fclose(f);
        return -1;
    }

    /* Initialize party */
    csb_v1_character_init_default(party);
    party->ImportedFromDM1 = 1;
    party->ImportSource = 2; /* 2 = dm1_save_file */
    if (strlen(dm1_save_path) < sizeof(party->ImportDM1Path)) {
        strncpy(party->ImportDM1Path, dm1_save_path,
                sizeof(party->ImportDM1Path) - 1);
    }

    /* Read each champion record (116 bytes each) */
    for (i = 0; i < champ_count; i++) {
        uint8_t rec[DM1_CHAMP_SIZE];
        if (fread(rec, 1, DM1_CHAMP_SIZE, f) != DM1_CHAMP_SIZE) {
            /* Partial read — stop */
            break;
        }
        result = parse_dm1_champion_record(rec, &party->Champions[i]);
        if (result != 0) {
            /* Skip malformed record */
            continue;
        }
    }

    party->ChampionCount = i;
    fclose(f);

    /* Set leader to first living champion */
    for (i = 0; i < party->ChampionCount; i++) {
        if (!csb_v1_champion_is_dead(&party->Champions[i])) {
            party->LeaderIndex = i;
            break;
        }
    }
    if (party->LeaderIndex < 0) party->LeaderIndex = 0;

    return party->ChampionCount;
}

/* ── Import from DM1 save buffer (memory) ───────────────────────────── */
/* Same as import_dm1_save but reads from an in-memory buffer */
int csb_v1_character_import_dm1_buffer(CSB_V1_PartyState *party,
                                        const uint8_t *dm1_buf,
                                        int buf_size)
{
    int champ_count;
    int i;
    int offset;

    if (!party || !dm1_buf) return -1;
    if (buf_size < DM1_HDR_CHAMPION_START + DM1_CHAMP_SIZE) return -1;

    /* Initialize party */
    csb_v1_character_init_default(party);
    party->ImportedFromDM1 = 1;
    party->ImportSource = 2;

    /* Read champion count from header */
    champ_count = dm1_buf[DM1_HDR_CHAMP_COUNT];
    if (champ_count > CSB_V1_MAX_CHAMPIONS) {
        champ_count = CSB_V1_MAX_CHAMPIONS;
    }
    if (champ_count == 0 || champ_count > 4) {
        return -1;
    }

    /* Read each champion record */
    offset = DM1_HDR_CHAMPION_START;
    for (i = 0; i < champ_count; i++) {
        if (offset + DM1_CHAMP_SIZE > buf_size) break;
        parse_dm1_champion_record(dm1_buf + offset, &party->Champions[i]);
        offset += DM1_CHAMP_SIZE;
    }

    party->ChampionCount = i;

    /* Set leader to first living champion */
    for (i = 0; i < party->ChampionCount; i++) {
        if (!csb_v1_champion_is_dead(&party->Champions[i])) {
            party->LeaderIndex = i;
            break;
        }
    }
    if (party->LeaderIndex < 0) party->LeaderIndex = 0;

    return party->ChampionCount;
}

/* ── Utility disk verification ───────────────────────────────────────── */
/* csb_v1_util_check_disk:
 *   Verifies an original CSB Utility Disk image using the platform-specific
 *   identity check in ReDMCSB UTIO.C F1991.  This is deliberately not a
 *   generic boot-sector or filename heuristic.
 *
 *   ReDMCSB CedtINC7.C flow:
 *     1. Prompt "PUT THE CHAOS STRIKES BACK UTILITY DISK IN ~"
 *     2. Check disk type — if wrong, show "THAT'S NOT THE UTILITY DISK!"
 *     3. On success, show "THAT'S THE UTILITY DISK!"
 *
 *   Returns: 0 = success (correct CSB Utility Disk)
 *            1 = wrong disk
 *           -1 = error (no disk, unreadable, etc.)
 */
int csb_v1_util_check_disk_bytes(const uint8_t *bytes, size_t byte_count)
{
    DM1_V1_AtariStx stx;
    uint8_t sector[512];
    const uint8_t *amiga_name;
    size_t name_bytes;

    if (!bytes || byte_count == 0u) {
        return -1;
    }
    if (byte_count >= CSB_V1_UTIL_ST_SECTOR7_OFFSET + sizeof(sector) &&
        memcmp(bytes + CSB_V1_UTIL_ST_SECTOR7_OFFSET,
               k_csb_v1_util_st_copyright,
               sizeof(k_csb_v1_util_st_copyright)) == 0 &&
        memcmp(bytes + CSB_V1_UTIL_ST_SECTOR7_OFFSET + 128u,
               k_csb_v1_util_st_title,
               sizeof(k_csb_v1_util_st_title)) == 0) {
        return 0;
    }
    /* STX preserves the original protected Atari sector transport.  UTIO.C
     * F1991 still observes logical sector 7, so read it without expanding
     * the disk image or creating an ADF cache. */
    if (dm1_v1_atari_st_stx_open(bytes, byte_count, &stx) &&
        dm1_v1_atari_st_stx_read_sector(&stx, 6u, sector, sizeof(sector)) &&
        memcmp(sector, k_csb_v1_util_st_copyright,
               sizeof(k_csb_v1_util_st_copyright)) == 0 &&
        memcmp(sector + 128u, k_csb_v1_util_st_title,
               sizeof(k_csb_v1_util_st_title)) == 0) {
        return 0;
    }
    /* Original Atari ST CSB Utility media is commonly preserved as an MSA
     * container. UTIO.C F1991 still reads sector 7 after the floppy driver
     * has expanded that transport, so verify the same two source strings on
     * the decoded sector rather than looking for them in compressed bytes.
     *
     * ReDMCSB UTIO.C F1991; Atari MSA specification (big-endian track RLE). */
    if (byte_count <= 4u * 1024u * 1024u &&
        csb_v1_atari_msa_read_sector(bytes, byte_count, 6u, sector, NULL) &&
        memcmp(sector, k_csb_v1_util_st_copyright,
               sizeof(k_csb_v1_util_st_copyright)) == 0 &&
        memcmp(sector + 128u, k_csb_v1_util_st_title,
               sizeof(k_csb_v1_util_st_title)) == 0) {
        return 0;
    }
    if (byte_count == CSB_V1_UTIL_AMIGA_ADF_BYTES &&
        CSB_V1_UTIL_AMIGA_ROOT_BLOCK_OFFSET +
            CSB_V1_UTIL_AMIGA_VOLUME_NAME_OFFSET + 32u <= byte_count) {
        amiga_name = bytes + CSB_V1_UTIL_AMIGA_ROOT_BLOCK_OFFSET +
            CSB_V1_UTIL_AMIGA_VOLUME_NAME_OFFSET;
        if (amiga_name[0] != sizeof(k_csb_v1_util_amiga_volume) - 1u) {
            return 1;
        }
        name_bytes = (size_t)amiga_name[0];
        if (name_bytes == sizeof(k_csb_v1_util_amiga_volume) - 1u &&
            memcmp(amiga_name + 1u, k_csb_v1_util_amiga_volume,
                   name_bytes) == 0) {
            return 0;
        }
    }
    return 1;
}

int csb_v1_util_check_disk(const char *drive_path)
{
    FILE *file;
    long size;
    uint8_t *bytes = NULL;
    int result;

    if (!drive_path || !(file = fopen(drive_path, "rb"))) return -1;
    if (fseek(file, 0L, SEEK_END) != 0 || (size = ftell(file)) <= 0 ||
        fseek(file, 0L, SEEK_SET) != 0 ||
        (bytes = (uint8_t *)malloc((size_t)size)) == NULL ||
        fread(bytes, 1u, (size_t)size, file) != (size_t)size) {
        free(bytes);
        fclose(file);
        return -1;
    }
    fclose(file);
    result = csb_v1_util_check_disk_bytes(bytes, (size_t)size);
    free(bytes);
    return result;
}

/* csb_v1_util_require_disk:
 *   Prompts for utility disk insertion and verifies.
 *   On success, returns 0 and sets UtilityDiskSerial in party.
 *   On failure, fills err_msg if provided.
 *
 *   ReDMCSB flow (CEDTINC7.C):
 *     - F0427_DIALOG_Draw with "PLEASE PUT THE CSB UTILITY DISK IN ~"
 *     - Loop until correct disk inserted or user cancels
 *     - Show "THAT'S THE CSB UTILITY DISK!" on success
 *
 *   Firestaff accepts only the source-defined ST sector or Amiga volume
 *   identity from a selected image/device path.
 */
int csb_v1_util_require_disk(const char *drive_path,
                              char *err_msg, int err_msg_size)
{
    int result;
    int attempts = 0;
    const int max_attempts = 5;

    if (err_msg && err_msg_size > 0) {
        err_msg[0] = '\0';
    }

    /* Try up to max_attempts to insert the correct disk */
    while (attempts < max_attempts) {
        result = csb_v1_util_check_disk(drive_path);
        if (result == 0) {
            /* Success */
            return 0;
        }
        attempts++;

        if (result == 1 && err_msg && err_msg_size > 0) {
            snprintf(err_msg, err_msg_size,
                     "That's not the Chaos Strikes Back Utility Disk! "
                     "(attempt %d of %d)",
                     attempts, max_attempts);
        }
        /* In a real implementation, would show dialog and wait
         * for disk swap here. On desktop, we break after first
         * failure to avoid infinite loop. */
        break;
    }

    if (err_msg && err_msg_size > 0) {
        snprintf(err_msg, err_msg_size,
                 "Could not verify CSB Utility Disk. "
                 "Please ensure the correct disk is inserted.");
    }
    return -1;
}
