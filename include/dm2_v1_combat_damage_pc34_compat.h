#ifndef FIRESTAFF_DM2_V1_COMBAT_DAMAGE_PC34_COMPAT_H
#define FIRESTAFF_DM2_V1_COMBAT_DAMAGE_PC34_COMPAT_H

/*
 * dm2_v1_combat_damage_pc34_compat.h — DM2 combat damage pipeline.
 *
 * Ports DM2_CALC_PLAYER_ATTACK_DAMAGE, DM2_WOUND_PLAYER, and
 * DM2_ATTACK_PARTY from skproject/SKULLWIN/c_hero.cpp.
 *
 * CALC_PLAYER_ATTACK_DAMAGE: hit/luck gate, source strength and damage
 * rolls, low-damage fallback, final randomization, skill bonus, poison and
 * skill experience. Source stamina and creature-flag adjustments are still
 * bound by the caller.
 *
 * WOUND_PLAYER: applies damage to a hero, distributing across armor
 * slots based on damage type, reducing HP, potentially killing.
 *
 * ATTACK_PARTY: creature attacks all party members with randomized
 * damage per hero, calling WOUND_PLAYER for each.
 *
 * Source: c_hero.cpp:232-430, 1496-1740, 3346-3394
 */

#include <stdint.h>

#include "dm2_v1_caii_alloc_pc34_compat.h"
#include "dm2_v1_drops.h"
#include "dm2_v1_dungeon_loader.h"

#ifdef __cplusplus
extern "C" {
#endif

/* Damage types from skengage.cpp CMDSTR entry 0x10 */
typedef enum {
    DM2_DMG_PHYSICAL   = 0,
    DM2_DMG_FIRE       = 1,
    DM2_DMG_LIGHTNING  = 2,
    DM2_DMG_MAGIC      = 3,
    DM2_DMG_SHARP      = 4,
    DM2_DMG_POISON     = 5
} DM2_V1_DamageType;

/* CALC_PLAYER_ATTACK_DAMAGE request.
 * c_hero.cpp:232-430. Caller supplies all RNG draws and creature spec
 * values so the function stays deterministic and testable. */
typedef struct {
    int hero_index;
    int16_t hero_hp;
    int16_t hero_dexterity;
    int16_t hero_strength;
    int16_t hero_luck;
    int16_t hero_skill_level;
    int16_t hand;
    int16_t item_handle;
    int16_t creature_record;
    int16_t creature_defense;
    int16_t creature_armor;
    uint16_t creature_ai_flags; /* AIDefinition w0; bit 0x20 is nonmaterial */
    int16_t creature_poison_resist; /* raw AI-spec word 0x18 */
    int16_t target_x;
    int16_t target_y;
    int16_t damage_type;
    int16_t skill_type;
    int16_t power_base;
    int16_t power_random;
    uint16_t rand_hit;
    /* Source RANDDIR/use_luck admission when dexterity misses the threshold. */
    int luck_gate_passed;
    uint16_t rand_strength; /* RAND16(source strength / 2 + 1) */
    uint16_t rand_defense; /* RAND() & 0x1f, subtracted with AI ArmorClass */
    uint16_t rand_damage; /* RAND() & 0x1f, added to attack power */
    uint16_t rand_poison; /* c_hero.cpp:413: DM2_RAND() & 0x1f */
    uint16_t rand_poison_resist_dir; /* c_creature.cpp:50: DM2_RANDDIR() */
    uint8_t hero_ability;
    uint16_t hero_max_load;
    uint16_t item_weight;
    uint16_t dbspec_word5;
    uint16_t dbspec_word8;
    uint16_t dbspec_word9;
    uint16_t dbspec_word13; /* weapon poison amount */
    uint8_t bodyflag;
    int16_t stamina_adj;
    /* High byte low nibble of AI-spec w22, used by the source XP formula
     * (c_hero.cpp:417-419). This is not ArmorClass. */
    uint8_t creature_skill_exp_factor;
    /* DM2_CALC_PLAYER_ATTACK_DAMAGE reads these independently: the map
     * descriptor's high-nibble difficulty (ddat.v1e03c0->w_0c >> 12), and
     * the current party-power value (ddat.v1e0286).  They are not the map
     * index and must be supplied by the source-state owner. */
    int16_t map_difficulty;
    int16_t party_power_level;
    /* Set by the source RNG bridge after c_hero.cpp's raw-damage branch. */
    int16_t finalized_attack_damage;
    uint8_t attack_damage_finalized;
} DM2_V1_CalcAttackDamageRequest;

/* CALC_PLAYER_ATTACK_DAMAGE receipt */
typedef struct {
    int valid;
    int fail_closed;
    int hit;
    int miss;
    int16_t raw_damage;
    int16_t damage_before_poison; /* includes skill bonus, before DBSpec 13 */
    int16_t final_damage;
    int16_t poison_adjustment;
    int16_t poison_applied;
    int16_t skill_exp_awarded;
    int attack_damage_branch_entered;
} DM2_V1_CalcAttackDamageReceipt;

typedef int (*DM2_V1_AttackDamageEpilogueFn)(
    void *context, const DM2_V1_CalcAttackDamageRequest *request,
    const DM2_V1_CalcAttackDamageReceipt *receipt, DM2_V1_DropRng *rng);

/* WOUND_PLAYER request */
typedef struct {
    int16_t hero_index;
    int16_t wound_amount;
    int16_t damage_type;
    uint16_t armor_mask;
    int16_t hero_hp;
    int16_t hero_max_hp;
    int16_t hero_armor_slots[6];
    int16_t hero_vitality_skill;
} DM2_V1_WoundPlayerRequest;

/* WOUND_PLAYER receipt */
typedef struct {
    int valid;
    int fail_closed;
    int hero_wounded;
    int hero_killed;
    int16_t damage_absorbed;
    int16_t damage_dealt;
    int16_t hp_remaining;
} DM2_V1_WoundPlayerReceipt;

/* ATTACK_PARTY request */
typedef struct {
    int16_t base_damage;
    int16_t damage_type;
    int16_t damage_flags;
    int16_t heroes_in_party;
    DM2_V1_WoundPlayerRequest hero_wound[4];
    uint16_t random_values[4];
} DM2_V1_AttackPartyRequest;

/* ATTACK_PARTY receipt */
typedef struct {
    int valid;
    int fail_closed;
    uint32_t heroes_hit_mask;
    int16_t heroes_wounded;
    DM2_V1_WoundPlayerReceipt hero_results[4];
    int16_t per_hero_damage[4];
} DM2_V1_AttackPartyReceipt;

int dm2_v1_calc_player_attack_damage_receipt(
    const DM2_V1_CalcAttackDamageRequest *request,
    DM2_V1_CalcAttackDamageReceipt *receipt);

/* SKULLWIN/c_hero.cpp early rejection before hit/dexterity RNG. */
int dm2_v1_combat_attack_hit_roll_allowed(
    int16_t creature_defense, uint16_t creature_ai_flags,
    uint16_t argl1);

/* c_hero.cpp:323-390 low-damage fallback, final randomization and skill bonus. */
int16_t dm2_v1_combat_attack_damage_after_raw(
    int16_t raw_damage, int16_t skill_level, DM2_V1_DropRng *rng,
    int *damage_path_entered);
int16_t dm2_v1_combat_attack_apply_ai_damage_shift(
    int16_t damage, uint16_t ai_w24, int16_t argw4,
    DM2_V1_DropRng *rng);

/* Source-owned bridge for the live party→creature route.  Keeping the
 * caller-authored damage receipt and the CAII mutation in this module lets
 * the runtime bind only the authenticated request, not the fixture seam. */
int dm2_v1_combat_attack_creature_source(
    const DM2_V1_CalcAttackDamageRequest *request,
    DM2_V1_RecordPoolSet *pool_set,
    const DM2_V1_DungeonData *dungeon,
    DM2_V1_CaiiArray *caii,
    DM2_V1_SourceTimerQueue *queue,
    DM2_V1_DropRng *rng,
    int map_id,
    unsigned long game_tick,
    int x, int y,
    int target_x, int target_y,
    DM2_V1_CalcAttackDamageReceipt *out_damage,
    DM2_V1_CaiiAttackReceipt *receipt,
    DM2_V1_AttackDamageEpilogueFn epilogue,
    void *epilogue_context);

int dm2_v1_wound_player_receipt(
    const DM2_V1_WoundPlayerRequest *request,
    DM2_V1_WoundPlayerReceipt *receipt);

int dm2_v1_attack_party(
    const DM2_V1_AttackPartyRequest *request,
    DM2_V1_AttackPartyReceipt *receipt);

#ifdef __cplusplus
}
#endif

#endif /* FIRESTAFF_DM2_V1_COMBAT_DAMAGE_PC34_COMPAT_H */
