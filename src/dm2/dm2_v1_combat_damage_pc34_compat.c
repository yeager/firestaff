/*
 * dm2_v1_combat_damage_pc34_compat.c — DM2 combat damage pipeline.
 *
 * Source: skproject/SKULLWIN/c_hero.cpp
 *   DM2_CALC_PLAYER_ATTACK_DAMAGE:232-430
 *   DM2_WOUND_PLAYER:1496-1740
 *   DM2_ATTACK_PARTY:3346-3394
 *
 * The damage pipeline has three stages:
 *
 * 1. CALC_PLAYER_ATTACK_DAMAGE — hero attacks creature:
 *    - Guard: hero alive, valid creature, party size
 *    - Hit check: dexterity vs (2*map_difficulty + creature_defense +
 *      rand(32) + 2*party_power - 16)/2
 *    - Luck check: 0x4B - armor_mask, hero.use_luck
 *    - Strength: COMPUTE_PLAYER_ATTACK_OR_THROW_STRENGTH
 *    - Damage: strength roll, AI armor/map difficulty reduction, second
 *      variance roll, low-damage fallback, final randomization and skill bonus
 *    - Weapon poison/resistance and post-poison skill-experience calculation
 *    - Source stamina and creature-flag damage adjustment remain caller work
 *
 * 2. WOUND_PLAYER — apply damage to hero:
 *    - Guard: hero alive, valid index, wound > 0
 *    - Armor absorption: iterate 6 slots, distribute by damage type
 *    - HP reduction: hero.curHP -= (wound - absorbed)
 *    - Kill check: if curHP <= 0, DM2_KILL_CHAMPION
 *
 * 3. ATTACK_PARTY — creature attacks all party heroes:
 *    - Base damage split: damage/8 + 1 randomization range
 *    - Per hero: RAND16(range) + base, then WOUND_PLAYER
 *    - Returns bitmask of wounded heroes
 *
 * All three are fail-closed: they classify inputs and produce receipts
 * but do not mutate live game state until bound to the hero/creature
 * data structures.
 */

#include "dm2_v1_combat_damage_pc34_compat.h"
#include "dm2_v1_skproject_core.h"
#include "dm2_v1_drops.h"

#include <limits.h>
#include <string.h>

int dm2_v1_combat_attack_hit_roll_allowed(
    int16_t creature_defense, uint16_t creature_ai_flags,
    uint16_t argl1)
{
    return creature_defense != 0xff &&
        ((creature_ai_flags & 0x0020u) == 0u ||
         (argl1 & 0x8000u) != 0u);
}

int16_t dm2_v1_combat_attack_damage_after_raw(
    int16_t raw_damage, int16_t skill_level, DM2_V1_DropRng *rng,
    int *damage_path_entered)
{
    int32_t damage;
    uint16_t rand16;

    if (damage_path_entered) *damage_path_entered = 0;
    if (!rng) return 0;

    damage = raw_damage;
    if (raw_damage <= 1) {
        int32_t low_damage;
        uint16_t direction = dm2_v1_drops_randdir(rng);
        if (direction == 0u) return 0;
        damage = (int32_t)direction + 1;
        low_damage = (int32_t)raw_damage +
            (int32_t)(dm2_v1_drops_rand24(rng) & 0x0fu);
        if (low_damage <= 0 && dm2_v1_drops_randbit(rng) == 0u)
            goto damage_variance;

        damage += (int32_t)dm2_v1_drops_randdir(rng);
        if (dm2_v1_drops_randdir(rng) == 0u) {
            int32_t extra = low_damage +
                (int32_t)(dm2_v1_drops_rand24(rng) & 0x0fu);
            if (extra > 0) damage += extra;
        }
    }

damage_variance:
    if (damage_path_entered) *damage_path_entered = 1;
    damage = (uint16_t)damage >> 1;
    rand16 = dm2_v1_drops_rand16(rng, (uint16_t)damage);
    damage += (int32_t)rand16 + (int32_t)dm2_v1_drops_randdir(rng);
    rand16 = dm2_v1_drops_rand16(rng, (uint16_t)damage);
    damage += rand16;
    damage = (uint16_t)damage >> 2;
    damage += (int32_t)dm2_v1_drops_randdir(rng) + 1;
    if (skill_level > (int16_t)(dm2_v1_drops_rand24(rng) & 0x3fu))
        damage = 2 * damage + 10;

    return (int16_t)(uint16_t)damage;
}

int16_t dm2_v1_combat_attack_apply_ai_damage_shift(
    int16_t damage, uint16_t ai_w24, int16_t argw4,
    DM2_V1_DropRng *rng)
{
    uint16_t shift;
    /* SKULLWIN/c_hero.cpp:428-437 tests AI byte@0x19 (w24 bit 12),
     * skips for argw4==1 (CMDSTR field 16), then shifts damage by 1 or 2. */
    if (!rng || (ai_w24 & 0x1000u) == 0u || argw4 == 1)
        return damage;
    shift = (uint16_t)(dm2_v1_drops_randbit(rng) + 1u);
    return (int16_t)((uint16_t)damage >> shift);
}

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
    void *epilogue_context)
{
    DM2_V1_CalcAttackDamageReceipt damage;
    DM2_V1_CalcAttackDamageRequest resolved;
    DM2_V1_CalcAttackDamageRequest preliminary;

    if (!request || !receipt || !rng) return 0;
    resolved = *request;
    preliminary = resolved;
    preliminary.dbspec_word13 = 0;
    memset(&damage, 0, sizeof(damage));
    (void)dm2_v1_calc_player_attack_damage_receipt(&preliminary, &damage);
    if (damage.valid && !damage.fail_closed && damage.hit) {
        int damage_path_entered = 0;
        resolved.attack_damage_finalized = 1;
        resolved.finalized_attack_damage =
            dm2_v1_combat_attack_damage_after_raw(
                damage.raw_damage, resolved.hero_skill_level, rng,
                &damage_path_entered);
        memset(&damage, 0, sizeof(damage));
        (void)dm2_v1_calc_player_attack_damage_receipt(&resolved, &damage);
        damage.attack_damage_branch_entered = damage_path_entered;
    }
    /* The source consumes these draws only after a positive hit, and the
     * resistance draw only when the damage roll passes and the creature is
     * not immune. Keep the RNG in this source bridge so failed/non-poisoned
     * attacks do not advance it speculatively. */
    if (damage.valid && !damage.fail_closed && damage.hit &&
        resolved.dbspec_word13 != 0u && damage.damage_before_poison > 0) {
        resolved.rand_poison =
            (uint16_t)(dm2_v1_drops_rand24(rng) & 0x1fu);
        if (damage.damage_before_poison > resolved.rand_poison &&
            (((uint16_t)resolved.creature_poison_resist >> 8) & 0x0fu) !=
                0x0fu) {
            resolved.rand_poison_resist_dir = dm2_v1_drops_randdir(rng);
        }
        {
            /* A poisoned hit costs the stamina of a hit as well. */
            const int entered = damage.attack_damage_branch_entered;
            memset(&damage, 0, sizeof(damage));
            (void)dm2_v1_calc_player_attack_damage_receipt(&resolved, &damage);
            damage.attack_damage_branch_entered = entered;
        }
    }
    if (!damage.valid || damage.fail_closed) {
        if (out_damage) *out_damage = damage;
        return damage.valid && !damage.fail_closed;
    }
    if (epilogue && !epilogue(epilogue_context, &resolved, &damage, rng))
        return 0;
    damage.final_damage = dm2_v1_combat_attack_apply_ai_damage_shift(
        damage.final_damage,
        (uint16_t)resolved.creature_poison_resist,
        resolved.damage_type, rng);
    if (out_damage) *out_damage = damage;
    return dm2_v1_caii_attack_creature(
        pool_set, dungeon, caii, queue, rng, map_id, game_tick,
        request->creature_record, x, y, target_x, target_y,
        /* c_hero.cpp:460: half of the blows turn the creature round, and nine
         * of ten are noticed, whatever the weapon. */
        0x6002u, 0x5a, damage.hit ? damage.final_damage : 0, receipt);
}

int dm2_v1_calc_player_attack_damage_receipt(
    const DM2_V1_CalcAttackDamageRequest *request,
    DM2_V1_CalcAttackDamageReceipt *receipt)
{
    if (!receipt) return 0;
    memset(receipt, 0, sizeof(*receipt));

    if (!request) {
        receipt->fail_closed = 1;
        return 0;
    }

    receipt->valid = 1;

    if (request->hero_hp <= 0) {
        receipt->miss = 1;
        return 0;
    }

    if (request->creature_record < 0) {
        receipt->miss = 1;
        return 0;
    }

    /* SKULLWIN/c_hero.cpp:2611-2617 rejects undestroyable creatures;
     * lines 2648-2656 require WIELD argl1 bit 15 for nonmaterial targets. */
    if (!dm2_v1_combat_attack_hit_roll_allowed(
            request->creature_defense, request->creature_ai_flags,
            (uint16_t)request->power_random)) {
        receipt->miss = 1;
        return 1;
    }

    {
        /* SKWINSPX v5/skhero.cpp:273-281 reads the five-bit random roll
         * into the *defense* side of the comparison.  The old host formula
         * added it to dexterity and substituted the map index for the two
         * separate source globals, which made an authenticated DM2 party
         * hit (or miss) on the wrong boundary. */
        int32_t def_val =
            (2 * (int32_t)request->map_difficulty +
             (int32_t)request->creature_defense +
             (int32_t)(request->rand_hit & 0x1F) +
             2 * (int32_t)request->party_power_level - 16) / 2;
        if ((int32_t)request->hero_dexterity <= def_val &&
            !request->luck_gate_passed) {
            receipt->miss = 1;
            return 1;
        }
    }

    receipt->hit = 1;

    {
        int16_t strength = 0;
        DM2_V1_SkprojectComputePlayerAttackOrThrowStrengthReceipt str_receipt;
        dm2_v1_skproject_compute_player_attack_or_throw_strength(
            request->hero_ability,
            request->hero_max_load,
            request->item_weight,
            (uint8_t)request->hero_skill_level,
            request->skill_type,
            request->dbspec_word5,
            request->dbspec_word8,
            request->dbspec_word9,
            request->bodyflag,
            (uint8_t)request->hand,
            request->stamina_adj,
            &strength, &str_receipt);

        {
            int32_t rolled_strength = (int32_t)strength +
                (int32_t)(request->rand_strength %
                    ((uint16_t)(strength / 2) + 1u));
            int32_t damage = (int32_t)request->power_base *
                             rolled_strength >> 5;
            /* SKULLWIN/c_hero.cpp:308-320: a strength roll is followed by
             * AI ArmorClass + twice map difficulty + RAND&31 subtraction,
             * then a second RAND&31 is added to attack power. */
            damage -= (int32_t)request->creature_armor;
            damage -= 2 * (int32_t)request->map_difficulty;
            damage -= (int32_t)(request->rand_defense & 0x1fu);
            damage += (int32_t)(request->rand_damage & 0x1fu);
            receipt->raw_damage = (int16_t)(damage > 32767 ? 32767 : damage);

            if (request->attack_damage_finalized)
                damage = request->finalized_attack_damage;

            if (damage <= 0) {
                receipt->final_damage = 0;
                return 1;
            }

            receipt->damage_before_poison = (int16_t)(damage > INT16_MAX
                ? INT16_MAX : damage);
            /* SKULLWIN/c_hero.cpp:411-422. Word 13 is the weapon's poison
             * amount. The source first rolls RAND() & 0x1f and, when damage
             * exceeds that roll, adds the amount returned by
             * APPLY_CREATURE_POISON_RESISTANCE. The resistance is the high
             * byte's low nibble of AI-spec word 0x18. */
            if (request->dbspec_word13 != 0u &&
                damage > (int32_t)(request->rand_poison & 0x1fu)) {
                uint16_t resistance =
                    ((uint16_t)request->creature_poison_resist >> 8) & 0x0fu;
                if (resistance != 0x0fu) {
                    int32_t numerator =
                        ((int32_t)request->dbspec_word13 +
                         (int32_t)(request->rand_poison_resist_dir & 3u)) << 3;
                    int32_t adjustment = numerator /
                        ((int32_t)resistance + 2);
                    receipt->poison_adjustment = (int16_t)adjustment;
                    receipt->poison_applied = adjustment > 0;
                    damage += adjustment;
                }
            }

            receipt->final_damage = (int16_t)(damage > 32767 ? 32767 : damage);

            {
                int16_t exp = (int16_t)(
                    ((int32_t)request->creature_skill_exp_factor * damage >> 4) + 3);
                receipt->skill_exp_awarded = exp;
            }
        }
    }

    return 1;
}

int dm2_v1_wound_player_receipt(
    const DM2_V1_WoundPlayerRequest *request,
    DM2_V1_WoundPlayerReceipt *receipt)
{
    if (!receipt) return 0;
    memset(receipt, 0, sizeof(*receipt));

    if (!request) {
        receipt->fail_closed = 1;
        return 0;
    }

    receipt->valid = 1;

    if (request->hero_index < 0 || request->hero_index > 3) {
        return 0;
    }

    if (request->wound_amount <= 0) {
        return 0;
    }

    if (request->hero_hp <= 0) {
        return 0;
    }

    /* Armor absorption loop: c_hero.cpp:1496-1740.
     * Each armor slot absorbs damage based on type:
     *   physical/sharp: full armor value
     *   fire/lightning/magic: armor_value / 2
     *   poison: no absorption */
    {
        int16_t remaining = request->wound_amount;
        int16_t total_absorbed = 0;
        int i;

        if (request->damage_type != DM2_DMG_POISON) {
            for (i = 0; i < 6 && remaining > 0; i++) {
                int16_t armor_val;
                if (!(request->armor_mask & (1u << i)))
                    continue;
                armor_val = request->hero_armor_slots[i];
                if (armor_val <= 0)
                    continue;
                if (request->damage_type == DM2_DMG_FIRE ||
                    request->damage_type == DM2_DMG_LIGHTNING ||
                    request->damage_type == DM2_DMG_MAGIC) {
                    armor_val /= 2;
                }
                if (armor_val > remaining)
                    armor_val = remaining;
                remaining -= armor_val;
                total_absorbed += armor_val;
            }
        }

        receipt->damage_absorbed = total_absorbed;
        receipt->damage_dealt = remaining;
        receipt->hero_wounded = (remaining > 0) ? 1 : 0;
        receipt->hp_remaining = request->hero_hp - remaining;

        if (receipt->hp_remaining <= 0) {
            receipt->hp_remaining = 0;
            receipt->hero_killed = 1;
        }
    }

    return 1;
}

int dm2_v1_attack_party(
    const DM2_V1_AttackPartyRequest *request,
    DM2_V1_AttackPartyReceipt *receipt)
{
    if (!receipt) return 0;
    memset(receipt, 0, sizeof(*receipt));

    if (!request) {
        receipt->fail_closed = 1;
        return 0;
    }

    receipt->valid = 1;

    if (request->base_damage <= 0) {
        return 0;
    }

    if (request->heroes_in_party <= 0 || request->heroes_in_party > 4) {
        return 0;
    }

    /* Per-hero damage randomization and WOUND_PLAYER.
     * SKProject c_hero.cpp:3365-3392:
     *   range = damage/8 + 1
     *   per_hero = DM2_MAX(1, RAND16(2*range) + (damage - range))
     * Then WOUND_PLAYER for each living hero. */
    {
        int16_t range = request->base_damage / 8 + 1;
        int16_t base = request->base_damage - range;
        int i;

        for (i = 0; i < request->heroes_in_party && i < 4; i++) {
            int16_t per_dmg = (int16_t)(request->random_values[i] % (uint16_t)(2 * range)) + base;
            /* The source never permits a zero wound once a party attack is
             * dispatched: DM2_MAX(1, RG4W) is passed to WOUND_PLAYER. */
            if (per_dmg < 1) per_dmg = 1;
            receipt->per_hero_damage[i] = per_dmg;

            if (request->hero_wound[i].hero_hp > 0) {
                DM2_V1_WoundPlayerRequest wound_req = request->hero_wound[i];
                wound_req.wound_amount = per_dmg;
                wound_req.damage_type = request->damage_type;
                wound_req.hero_index = (int16_t)i;

                dm2_v1_wound_player_receipt(&wound_req, &receipt->hero_results[i]);
                if (receipt->hero_results[i].hero_wounded) {
                    receipt->heroes_hit_mask |= (1u << i);
                    receipt->heroes_wounded++;
                }
            }
        }
    }

    return 1;
}
