#ifndef REDMCSB_MEMORY_COMBAT_PC34_COMPAT_H
#define REDMCSB_MEMORY_COMBAT_PC34_COMPAT_H

/*
 * Combat / damage resolver data layer for ReDMCSB PC 3.4 — Phase 13 of M10.
 *
 * Pure, caller-driven resolvers for the two most common combat
 * interactions (champion<->creature melee) plus the shared damage
 * application + RNG primitives.
 *
 * Conventions inherited from earlier phases:
 *   - All symbols suffixed _pc34_compat / _Compat.
 *   - All serialisation is MEDIA016 / PC LSB-first, 4-byte int32.
 *   - NO globals, NO UI, NO IO, NO hidden RNG. Randomness comes via
 *     an explicit RngState_Compat parameter.
 *   - Function numbering continues after timeline (F0720–F0728) and
 *     claims F0730–F0747.
 *
 * In scope for v1 (see PHASE13_PLAN.md §1):
 *   - Champion -> creature melee resolver         (mirror of F0231)
 *   - Creature -> champion melee resolver         (mirror of F0230)
 *   - Apply damage to champion / group            (mirror of F0321 / F0190)
 *   - Deterministic RNG primitive                 (LCG)
 *   - Timeline-event builder for follow-ups      (bridges to phase 12)
 *
 * Out of scope (see §1 "Explicitly OUT"):
 *   - Projectile flight / explosion AoE           -> phase 14
 *   - Magic / spells / shields                    -> phase 14 magic
 *   - Skill experience, stamina tick, poison tick -> phase 15+
 *   - Fear / flee / aspect-update AI events       -> post-M10
 *   - Sound hooks, save-file integration          -> later phases
 */

#include <stdint.h>

#include "memory_champion_state_pc34_compat.h"
#include "memory_dungeon_dat_pc34_compat.h"
#include "memory_timeline_pc34_compat.h"

/* -------- Serialised sizes (MEDIA016, 4-byte int32 fields) -------- */

#define RNG_STATE_SERIALIZED_SIZE              4   /*  1 uint32 */
#define COMBAT_ACTION_SERIALIZED_SIZE         48   /* 12 int32  */
#define COMBAT_RESULT_SERIALIZED_SIZE         56   /* 14 int32  */
#define COMBATANT_CHAMPION_SERIALIZED_SIZE    76   /* 19 int32  */
#define COMBATANT_CREATURE_SERIALIZED_SIZE    52   /* 13 int32  */
#define WEAPON_PROFILE_SERIALIZED_SIZE        32   /*  8 int32  */

/* -------- Outcome codes (mirror of DEFS.H combat outcomes) -------- */

#define COMBAT_OUTCOME_INVALID                (-1)
#define COMBAT_OUTCOME_MISS                    0
#define COMBAT_OUTCOME_HIT_NO_DAMAGE           1
#define COMBAT_OUTCOME_HIT_DAMAGE              2
#define COMBAT_OUTCOME_KILLED_NO_CREATURES     3  /* mirror C0_OUTCOME_KILLED_NO_CREATURES_IN_GROUP */
#define COMBAT_OUTCOME_KILLED_SOME_CREATURES   4  /* mirror C1_OUTCOME_KILLED_SOME_CREATURES_IN_GROUP */
#define COMBAT_OUTCOME_KILLED_ALL_CREATURES    5  /* mirror C2_OUTCOME_KILLED_ALL_CREATURES_IN_GROUP */
#define COMBAT_OUTCOME_CHAMPION_DOWN           6
#define COMBAT_OUTCOME_NO_ACTION               7  /* BUG-119: attack was
                                                    * blocked by state, not
                                                    * a failed roll (e.g.
                                                    * C040 candidate panel
                                                    * invulnerability) */

/* -------- Combat action kinds -------- */

#define COMBAT_ACTION_CHAMPION_MELEE           1
#define COMBAT_ACTION_CREATURE_MELEE           2
#define COMBAT_ACTION_APPLY_DAMAGE_CHAMPION    3
#define COMBAT_ACTION_APPLY_DAMAGE_GROUP       4

/* -------- Combat action flag bits -------- */

#define COMBAT_FLAG_USE_SHARP_DEFENSE          0x0001
#define COMBAT_FLAG_NON_MATERIAL_HIT           0x0002

/* -------- Wound masks, DEFS.H:735-741. Bit n is champion slot n. -------- */

#define COMBAT_WOUND_NONE                      0x0000
#define COMBAT_WOUND_READY_HAND                0x0001
#define COMBAT_WOUND_ACTION_HAND               0x0002
#define COMBAT_WOUND_HEAD                      0x0004
#define COMBAT_WOUND_TORSO                     0x0008
#define COMBAT_WOUND_LEGS                      0x0010
#define COMBAT_WOUND_FEET                      0x0020

/* -------- Attack types (mirror of DEFS.H C0..C7_ATTACK_* set) -------- */

#define COMBAT_ATTACK_NORMAL                   0
#define COMBAT_ATTACK_FIRE                     1
#define COMBAT_ATTACK_SELF                     2
#define COMBAT_ATTACK_BLUNT                    3
#define COMBAT_ATTACK_SHARP                    4
#define COMBAT_ATTACK_MAGIC                    5
#define COMBAT_ATTACK_PSYCHIC                  6
#define COMBAT_ATTACK_LIGHTNING                7

/* -------- Weapon icon indices used by armour-piercing branches -------- */

#define COMBAT_ICON_DIAMOND_EDGE              39   /* C039_ICON_WEAPON_DIAMOND_EDGE */
#define COMBAT_ICON_VORPAL_BLADE              40   /* C040_ICON_WEAPON_VORPAL_BLADE */
#define COMBAT_ICON_HARDCLEAVE_EXECUTIONER    43   /* C043_ICON_WEAPON_HARDCLEAVE_EXECUTIONER */

/* -------- RNG state (pure LCG, 32-bit seed) -------- */

struct RngState_Compat {
    uint32_t seed;
};

/*
 * Caller-owned snapshot of a champion. Combat never touches live
 * ChampionState_Compat — the caller pre-computes all derived values
 * (strength, dexterity, per-slot wound defence) and passes this blob.
 *
 * Field order matches serialisation offsets (each entry 4 bytes LE int):
 *   +00 championIndex
 *   +04 currentHealth
 *   +08 dexterity
 *   +12 strengthActionHand
 *   +16 skillLevelParry
 *   +20 skillLevelAction
 *   +24 statisticVitality
 *   +28 statisticAntifire
 *   +32 statisticAntimagic
 *   +36 actionHandIcon
 *   +40 wounds
 *   +44 woundDefense[0]
 *   +48 woundDefense[1]
 *   +52 woundDefense[2]
 *   +56 woundDefense[3]
 *   +60 woundDefense[4]
 *   +64 woundDefense[5]
 *   +68 isResting
 *   +72 partyShieldDefense
 *   = 76 bytes
 */
struct CombatantChampionSnapshot_Compat {
    int championIndex;
    int currentHealth;
    int dexterity;
    int strengthActionHand;
    int skillLevelParry;
    int skillLevelAction;
    int statisticVitality;
    int statisticAntifire;
    int statisticAntimagic;
    int statisticWisdom;        /* CHAMPION.C:1908 C6 psychic F0307 factor */
    int statisticLuck;          /* CHAMPION.C:1123 F0308 — current luck */
    int statisticLuckMax;       /* CHAMPION.C:1138 luck cap */
    int statisticLuckMin;       /* CHAMPION.C:1138 luck floor (cursed items can push negative) */
    int actionHandIcon;
    int wounds;
    int woundDefense[6];
    int isResting;
    int partyShieldDefense;
    /* Runtime-only F0313 body layer, independent of F0321 elemental
     * subtraction. Legacy 76-byte snapshots cannot encode this split. */
    int separateBodyShield;
    int bodyShieldDefense;
    /* ReDMCSB CHAMPION.C BUG0_41 is emitted by the Megamax C Atari
     * builds: F0307 observes every statistic as zero.  This is selected
     * from verified source media at world handoff, never from a user toggle. */
    int preserveMegamaxF0307Bug;
    /* ReDMCSB CHAMPION.C F0308 MEDIA029 (including Atari/FMTowns) uses
     * M002_RANDOM(Luck), while MEDIA722 uses M002_RANDOM((uint8_t)Luck << 1).
     * Set from the authenticated CSB media variant; zero keeps PC/I34 rules. */
    int useLegacyF0308LuckRange;
    int theronRules; /* F0313 keeps the full sum; a wounded part has no defense. */
    /* Live F0303 Ninja level used by F0321 C2 self damage. */
    int skillLevelNinja;
};

/*
 * Caller-owned snapshot of a creature, mirror of selected CREATURE_INFO
 * fields plus the group-slot context needed to apply the damage later.
 */
struct CombatantCreatureSnapshot_Compat {
    int creatureType;
    int attack;
    int defense;
    int dexterity;
    int baseHealth;
    int poisonAttack;
    int attackType;
    int attributes;
    int woundProbabilities;
    int properties;
    int doubledMapDifficulty;
    int creatureDifficulty; /* F0230 invisibility/night-vision/palette term */
    int creatureIndex;
    int healthBefore;
    int isCandidateInvulnerable; /* BUG-119: 1 when C040 panel is open
                                 * for this creature; champion attacks
                                 * should bounce to outcome NO_ACTION */
};

/*
 * Caller-supplied weapon stats. weaponType == -1 and weaponClass == -1
 * denote an unarmed (fist) attack; in that case weaponStrength is the
 * champion's action-hand contribution and damageFactor / hitProbability
 * carry the action's own numbers.
 */
struct WeaponProfile_Compat {
    int weaponType;
    int weaponClass;
    int weaponStrength;
    int kineticEnergy;
    int hitProbability;
    int damageFactor;
    int skillIndex;
    int attributes;
};

/*
 * One pending combat invocation — the data handed to the resolvers.
 */
struct CombatAction_Compat {
    int kind;
    int allowedWounds;
    int attackTypeCode;
    int rawAttackValue;
    int targetMapIndex;
    int targetMapX;
    int targetMapY;
    int targetCell;
    int attackerSlotOrCreatureIndex;
    int defenderSlotOrCreatureIndex;
    int scheduleDelayTicks;
    int flags;
};

/*
 * Output of every resolver. Pure result; no pointers, no aliasing.
 */
struct CombatResult_Compat {
    int outcome;
    int damageApplied;
    int rawAttackRoll;
    int defenseRoll;
    int hitLanded;
    int wasCritical;
    int luckyHit;                /* F0308 — set when luck turned a miss into a hit */
    int woundMaskAdded;
    int poisonAttackPending;
    int targetKilled;
    int creatureSlotRemoved;
    int followupEventKind;
    int followupEventAux0;
    int rngCallCount;
    int wakeFromRest;
};

/* ==========================================================
 * Group A — RNG primitives (F0730–F0732).
 * Side-effect is through out-params / the rng state only.
 * ========================================================== */

int F0730_COMBAT_RngInit_Compat(
    struct RngState_Compat* rng,
    uint32_t seed);

uint32_t F0731_COMBAT_RngNextRaw_Compat(
    struct RngState_Compat* rng);

int F0732_COMBAT_RngRandom_Compat(
    struct RngState_Compat* rng,
    int modulus);

/* ==========================================================
 * Group B — Defence helpers (F0733–F0734).
 * ========================================================== */

int F0733_COMBAT_GetChampionWoundDefense_Compat(
    const struct CombatantChampionSnapshot_Compat* champ,
    int woundSlotIndex,
    int useSharpDefense,
    int* outDefense);

int F0733b_COMBAT_GetChampionWoundDefenseRng_Compat(
    const struct CombatantChampionSnapshot_Compat* champ,
    int woundSlotIndex,
    int useSharpDefense,
    struct RngState_Compat* rng,
    int* outDefense,
    int* outRngCallCount);

int F0734_COMBAT_GetStatisticAdjustedAttack_Compat(
    int statisticCurrent,
    int statisticMaximum,
    int attack,
    int* outAdjusted);

/* Variant-aware F0307 surface.  `preserveMegamaxBug` is nonzero only for
 * original Megamax-built Atari DM1 media, where BUG0_41 makes the observed
 * current statistic zero.  The unsuffixed API keeps the non-Megamax route. */
int F0734_COMBAT_GetStatisticAdjustedAttackForSource_Compat(
    int statisticCurrent,
    int statisticMaximum,
    int attack,
    int preserveMegamaxBug,
    int* outAdjusted);

int F0739_COMBAT_ScaleChampionDamageF0321_Compat(
    int attackType,
    int rawAttack,
    int allowedWounds,
    const struct CombatantChampionSnapshot_Compat* defender,
    int* outDamage);

int F0739b_COMBAT_ScaleChampionDamageF0321Rng_Compat(
    int attackType,
    int rawAttack,
    int allowedWounds,
    const struct CombatantChampionSnapshot_Compat* defender,
    struct RngState_Compat* rng,
    int* outDamage,
    int* outRngCallCount);

int F0739c_COMBAT_SelectChampionWoundsF0321Rng_Compat(
    int scaledAttack,
    int allowedWounds,
    const struct CombatantChampionSnapshot_Compat* defender,
    struct RngState_Compat* rng,
    int* outWoundMask,
    int* outRngCallCount);

/* Native NONNORMAL F0321 always performs the vitality/wound RNG loop,
 * including AllowedWounds==0. The caller bypasses this for C0 NORMAL. */
int F0739c_COMBAT_SelectChampionWoundsF0321ForSourceRng_Compat(
    int scaledAttack,
    int allowedWounds,
    const struct CombatantChampionSnapshot_Compat* defender,
    struct RngState_Compat* rng,
    int* outWoundMask,
    int* outRngCallCount);

/* ==========================================================
 * Group C — Resolvers (F0735–F0736).
 * Pure except for the RNG advance, recorded in out->rngCallCount.
 * ========================================================== */

int F0735_COMBAT_ResolveChampionMelee_Compat(
    struct CombatantChampionSnapshot_Compat* attacker,
    const struct WeaponProfile_Compat* weapon,
    const struct CombatantCreatureSnapshot_Compat* defender,
    struct RngState_Compat* rng,
    struct CombatResult_Compat* out);

typedef int (*CombatMeleeStrengthResolver_Compat)(
    void* context,
    struct RngState_Compat* rng,
    int* outStrength,
    int* outRngCallCount);

/* Variant for source runtimes where F0231 invokes F0312 only after the hit
 * gate. The legacy entry above keeps callers with precomputed strength intact. */
int F0735_COMBAT_ResolveChampionMeleeWithStrength_Compat(
    struct CombatantChampionSnapshot_Compat* attacker,
    const struct WeaponProfile_Compat* weapon,
    const struct CombatantCreatureSnapshot_Compat* defender,
    struct RngState_Compat* rng,
    CombatMeleeStrengthResolver_Compat strengthResolver,
    void* strengthContext,
    struct CombatResult_Compat* out);

/* The builds of DM1 whose combat code differs from PC 3.4. Unknown keeps the
 * older isolated-caller behavior; PC 3.4 English is admitted on its own. */
typedef enum DM1MeleeEdition {
    DM1_MELEE_EDITION_UNKNOWN = 0,
    DM1_MELEE_EDITION_ATARI_AMIGA2, /* MEDIA009: 16-bit int, unsigned Luck */
    DM1_MELEE_EDITION_FMTOWNS,      /* MEDIA488: 32-bit int, unsigned Luck */
    DM1_MELEE_EDITION_AMIGA36,      /* MEDIA722, as PC 3.4 */
    DM1_MELEE_EDITION_THERON        /* Theron's Quest: 8-bit arithmetic */
} DM1MeleeEdition;

/* F0312 in Theron's Quest (file offset 0x5318 of every dungeon), up to the
 * stamina adjustment. The sum is one byte: a step above 255 gives 100, and a
 * negative step gives 0 unless the result is 0..127. The caller adjusts for
 * stamina, halves for a wounded hand and bounds to 100, without DM1's final
 * halving. A weapon adds only its weight: the original looks at what the hero
 * wears on the feet when it decides whether to add a weapon's strength. */
/* The defense a hero's own action gives in Theron's Quest, as the original's
 * two bytes: begun with a row of the action menu, ended with the action. */
int DM1_TheronActionDefenseBegin_Compat(int defense, int menuRow);
int DM1_TheronActionDefenseEnd_Compat(int defense, int actionDefense);
int DM1_TheronHandStrength_Compat(int strengthPlusRandom, int maximumLoad,
    int objectWeight);
/* The number added to Strength: 0..15, and the carry left by the dice. */
int DM1_TheronStrengthRoll_Compat(struct RngState_Compat* rng);

int F0736_COMBAT_ResolveCreatureMelee_Compat(
    const struct CombatantCreatureSnapshot_Compat* attacker,
    struct CombatantChampionSnapshot_Compat* defender,
    struct RngState_Compat* rng,
    struct CombatResult_Compat* out);

/* Ephemeral F0230 -> full native F0321 continuation. These are not added
 * to the serialized CombatResult snapshot or any World/save state. */
typedef struct DM1ChampionDamageResult_Compat {
    int damage;
    int wounds;
    int wakeFromRest;
    int rngCallCount;
} DM1ChampionDamageResult_Compat;

typedef int (*DM1ChampionDamageResolver_Compat)(
    void* context, int rawAttack, int allowedWounds, int attackType,
    struct RngState_Compat* rng, DM1ChampionDamageResult_Compat* out);

typedef struct DM1CreatureMeleePostlude_Compat {
    int poisonTriggered;
    int adjustedPoisonAttack; /* zero is a valid accepted F0307 result */
} DM1CreatureMeleePostlude_Compat;

/* Authenticated English I34E F0311 inputs, borrowed for one F0230 call.
 * No serialized snapshot or World fields. Required only when the hit gate
 * reaches F0311; resting/creature-DEX255 short circuits consume no samples. */
typedef struct DM1F0230DexteritySourceInputPc34_Compat {
    int currentDexterity;
    int load;
    int maximumLoad;
    int resting;
} DM1F0230DexteritySourceInputPc34_Compat;

/* Additive F0193 source primitives. Snapshot query remains read-only;
 * these explicit consumers own F0311/F0308 RNG and live Luck writeback. */
int F0311_COMBAT_GetDexterityForAtariF20Source_Compat(
    const DM1F0230DexteritySourceInputPc34_Compat* source,
    struct RngState_Compat* rng, int* outDexterity);
int F0311_COMBAT_GetDexterityForI34ESource_Compat(
    const DM1F0230DexteritySourceInputPc34_Compat* source,
    struct RngState_Compat* rng,int* outDexterity);
int F0308_COMBAT_IsChampionLuckyForSource_Compat(
    struct CombatantChampionSnapshot_Compat* champion,
    struct RngState_Compat* rng, int percentage, int* outLucky);
int F0308_COMBAT_IsChampionLuckyForI34ESource_Compat(
    struct CombatantChampionSnapshot_Compat* champion,
    struct RngState_Compat* rng,int percentage,int* outLucky);

/* PROJEXPL.C F0230:1387-1407: invoke the native damage owner before the
 * poison coin/F0307. Missing callback/postlude fails closed; no legacy
 * damage or scalar poison fallback is used on this source boundary. */
int F0736_COMBAT_ResolveCreatureMeleeForClampedSource_Compat(
    const struct CombatantCreatureSnapshot_Compat* attacker,
    struct CombatantChampionSnapshot_Compat* defender,
    struct RngState_Compat* rng, struct CombatResult_Compat* out,
    DM1ChampionDamageResolver_Compat resolveDamage, void* context,
    DM1CreatureMeleePostlude_Compat* postlude,
    const DM1F0230DexteritySourceInputPc34_Compat* dexteritySource);
int F0736_COMBAT_ResolveCreatureMeleeForAtariF20Source_Compat(
    const struct CombatantCreatureSnapshot_Compat* attacker,
    struct CombatantChampionSnapshot_Compat* defender,
    struct RngState_Compat* rng, struct CombatResult_Compat* out,
    DM1ChampionDamageResolver_Compat resolveDamage, void* context,
    DM1CreatureMeleePostlude_Compat* postlude,
    const DM1F0230DexteritySourceInputPc34_Compat* dexteritySource,
    DM1MeleeEdition edition);

int F0736_COMBAT_ResolveCreatureMeleeForSource_Compat(
    const struct CombatantCreatureSnapshot_Compat* attacker,
    struct CombatantChampionSnapshot_Compat* defender,
    struct RngState_Compat* rng,
    struct CombatResult_Compat* out,
    DM1ChampionDamageResolver_Compat resolveDamage,
    void* context,
    DM1CreatureMeleePostlude_Compat* postlude);

/* Additive I34E-only F0230 gate: F0311's base/upper/lower samples precede
 * threshold RANDOM32 and its CMP/JB uses unsigned WORD operands. Other
 * source/standalone callers keep the existing entry points unchanged. */
int F0736_COMBAT_ResolveCreatureMeleeForI34ESource_Compat(
    const struct CombatantCreatureSnapshot_Compat* attacker,
    struct CombatantChampionSnapshot_Compat* defender,
    struct RngState_Compat* rng, struct CombatResult_Compat* out,
    DM1ChampionDamageResolver_Compat resolveDamage, void* context,
    DM1CreatureMeleePostlude_Compat* postlude,
    const DM1F0230DexteritySourceInputPc34_Compat* dexteritySource);

/* ==========================================================
 * Group D — Application (F0737–F0738). Pure mutators.
 * ========================================================== */

int F0737_COMBAT_ApplyDamageToChampion_Compat(
    const struct CombatResult_Compat* result,
    struct ChampionState_Compat* champ,
    int* outWasKilled);

int F0190_COMBAT_CreatureIsImmuneToDamage_Compat(int creatureType);
int F0738_COMBAT_ApplyDamageToGroup_Compat(
    const struct CombatResult_Compat* result,
    struct DungeonGroup_Compat* group,
    int creatureIndex,
    int* outOutcome);

/* ==========================================================
 * Group D' — Per-creature poison resistance (F0192).
 *
 *   F0192_GROUP_GetPoisonResistance_Compat:
 *     Returns the DUNGEON.C G0243 upper-nibble poison resistance for
 *     a creature type (0..14), or -1 if the type is out of range.
 *     15 means immune (caller must treat 15 as zero damage).
 *
 *   F0192_GROUP_GetResistanceAdjustedPoisonAttack_Compat:
 *     Source-locked port of GROUP.C F0192 (lines 991-1008). Looks up
 *     the per-creature-type resistance and applies the
 *     ((poisonAttack + random(4)) << 3) / (resistance + 1) formula,
 *     with the special case that resistance == 15 yields zero.
 *     OutAdjusted is set to 0 for immune or no-poison cases.
 *
 * Source: Toolchains/Common/Source/GROUP.C:991-1008
 *         Toolchains/Common/Source/DEFS.H:1664 (M061_POISON_RESISTANCE)
 *         Toolchains/Common/Source/DUNGEON.C:439-470 (G0243 table)
 * ========================================================== */

int F0192_GROUP_GetPoisonResistance_Compat(int creatureType);

int F0192_GROUP_GetResistanceAdjustedPoisonAttack_Compat(
    int creatureType,
    int poisonAttack,
    struct RngState_Compat* rng,
    int* outAdjusted);

/* ==========================================================
 * Group E — Timeline bridge (F0739).
 * Returns 1 iff a follow-up event should be scheduled.
 * ========================================================== */

int F0739_COMBAT_BuildTimelineEvent_Compat(
    const struct CombatAction_Compat* action,
    const struct CombatResult_Compat* result,
    uint32_t nowTick,
    struct TimelineEvent_Compat* outEvent);

/* ==========================================================
 * Group F — Serialisation (F0740–F0747 + internal helpers).
 * MEDIA016 / PC LSB-first. Every struct round-trips bit-identical.
 * ========================================================== */

int F0740_COMBAT_ActionSerialize_Compat(
    const struct CombatAction_Compat* action,
    unsigned char* outBuf,
    int outBufSize);

int F0741_COMBAT_ActionDeserialize_Compat(
    struct CombatAction_Compat* action,
    const unsigned char* buf,
    int bufSize);

int F0742_COMBAT_ResultSerialize_Compat(
    const struct CombatResult_Compat* result,
    unsigned char* outBuf,
    int outBufSize);

int F0743_COMBAT_ResultDeserialize_Compat(
    struct CombatResult_Compat* result,
    const unsigned char* buf,
    int bufSize);

int F0744_COMBAT_ChampionSnapshotSerialize_Compat(
    const struct CombatantChampionSnapshot_Compat* champ,
    unsigned char* outBuf,
    int outBufSize);

int F0745_COMBAT_ChampionSnapshotDeserialize_Compat(
    struct CombatantChampionSnapshot_Compat* champ,
    const unsigned char* buf,
    int bufSize);

int F0746_COMBAT_CreatureSnapshotSerialize_Compat(
    const struct CombatantCreatureSnapshot_Compat* creature,
    unsigned char* outBuf,
    int outBufSize);

int F0747_COMBAT_CreatureSnapshotDeserialize_Compat(
    struct CombatantCreatureSnapshot_Compat* creature,
    const unsigned char* buf,
    int bufSize);

/* Internal helpers for WeaponProfile (sharing F0747 numbering range,
 * per PHASE13_PLAN.md §3 F0747.1 / F0747.2 note). */
int F0747a_COMBAT_WeaponProfileSerialize_Compat(
    const struct WeaponProfile_Compat* weapon,
    unsigned char* outBuf,
    int outBufSize);

int F0747b_COMBAT_WeaponProfileDeserialize_Compat(
    struct WeaponProfile_Compat* weapon,
    const unsigned char* buf,
    int bufSize);

#endif /* REDMCSB_MEMORY_COMBAT_PC34_COMPAT_H */
