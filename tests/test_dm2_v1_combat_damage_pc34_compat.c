/*
 * test_dm2_v1_combat_damage_pc34_compat.c — unit tests for the
 * DM2 combat damage pipeline.
 */

#include <assert.h>
#include <limits.h>
#include <stdio.h>
#include <string.h>

#include "dm2_v1_combat_damage_pc34_compat.h"
#include "dm2_v1_skproject_core.h"

static uint32_t source_rand(DM2_V1_DropRng *rng)
{
    rng->random = rng->random * 0xbb40e62du + 11u;
    return rng->random >> 8;
}

static uint16_t source_rand16(DM2_V1_DropRng *rng, uint16_t n)
{
    return n == 0 ? 0 : (uint16_t)((uint16_t)source_rand(rng) % n);
}

static int16_t source_damage_after_raw(
    int16_t raw, int16_t skill, DM2_V1_DropRng *rng, int *entered)
{
    int32_t damage = raw;
    if (entered) *entered = 0;
    if (raw <= 1) {
        uint16_t direction = (uint16_t)(source_rand(rng) & 3u);
        int32_t low_damage;
        if (direction == 0) return 0;
        damage = direction + 1;
        low_damage = raw + (int32_t)(source_rand(rng) & 0x0fu);
        if (low_damage <= 0 && (source_rand(rng) & 1u) == 0u)
            goto damage_variance;
        damage += (int32_t)(source_rand(rng) & 3u);
        if ((source_rand(rng) & 3u) == 0u) {
            int32_t extra = low_damage + (int32_t)(source_rand(rng) & 0x0fu);
            if (extra > 0) damage += extra;
        }
    }
damage_variance:
    if (entered) *entered = 1;
    damage = (uint16_t)damage >> 1;
    damage += source_rand16(rng, (uint16_t)damage);
    damage += (int32_t)(source_rand(rng) & 3u);
    damage += source_rand16(rng, (uint16_t)damage);
    damage = (uint16_t)damage >> 2;
    damage += (int32_t)(source_rand(rng) & 3u) + 1;
    if (skill > (int16_t)(source_rand(rng) & 0x3fu))
        damage = 2 * damage + 10;
    return (int16_t)(uint16_t)damage;
}

static void test_damage_after_raw_source_order(void)
{
    DM2_V1_DropRng actual, expected;
    int actual_entered, expected_entered;

    dm2_v1_drops_rng_init(&actual);
    expected = actual;
    assert(dm2_v1_combat_attack_damage_after_raw(1, 4, &actual,
                                                  &actual_entered) == 0);
    assert(source_damage_after_raw(1, 4, &expected, &expected_entered) == 0);
    assert(actual_entered == 0 && expected_entered == 0);
    assert(actual.random == expected.random);

    actual.random = expected.random = 1u;
    assert(dm2_v1_combat_attack_damage_after_raw(-1, 63, &actual,
                                                  &actual_entered) ==
           source_damage_after_raw(-1, 63, &expected, &expected_entered));
    assert(actual_entered == expected_entered);
    assert(actual.random == expected.random);

    printf("  PASS: damage_after_raw_source_order\n");
}

static void test_creature_ai_damage_shift(void)
{
    DM2_V1_DropRng rng;
    dm2_v1_drops_rng_init(&rng);
    assert(dm2_v1_combat_attack_apply_ai_damage_shift(
        9, 0x1000u, 0, &rng) == 4);
    assert(rng.random == 11u);
    rng.random = 6u;
    assert(dm2_v1_combat_attack_apply_ai_damage_shift(
        9, 0x1000u, 0, &rng) == 2);
    assert(rng.random == 6u * 0xbb40e62du + 11u);
    rng.random = 11u;
    assert(dm2_v1_combat_attack_apply_ai_damage_shift(
        9, 0x1000u, 1, &rng) == 9);
    assert(rng.random == 11u);
    assert(dm2_v1_combat_attack_apply_ai_damage_shift(
        9, 0u, 0, &rng) == 9);
    assert(rng.random == 11u);
    printf("  PASS: creature_ai_damage_shift\n");
}

static void test_calc_damage_null_safety(void)
{
    DM2_V1_CalcAttackDamageReceipt receipt;
    int r = dm2_v1_calc_player_attack_damage_receipt(NULL, &receipt);
    assert(r == 0);
    assert(receipt.fail_closed == 1);

    r = dm2_v1_calc_player_attack_damage_receipt(NULL, NULL);
    assert(r == 0);

    printf("  PASS: calc_damage_null_safety\n");
}

static void test_calc_damage_dead_hero(void)
{
    DM2_V1_CalcAttackDamageReceipt receipt;
    DM2_V1_CalcAttackDamageRequest req;
    memset(&req, 0, sizeof(req));
    req.hero_hp = 0;
    req.creature_record = 100;
    int r = dm2_v1_calc_player_attack_damage_receipt(&req, &receipt);
    assert(r == 0);
    assert(receipt.miss == 1);

    printf("  PASS: calc_damage_dead_hero\n");
}

static void test_calc_damage_no_creature(void)
{
    DM2_V1_CalcAttackDamageReceipt receipt;
    DM2_V1_CalcAttackDamageRequest req;
    memset(&req, 0, sizeof(req));
    req.hero_hp = 100;
    req.creature_record = -1;
    int r = dm2_v1_calc_player_attack_damage_receipt(&req, &receipt);
    assert(r == 0);
    assert(receipt.miss == 1);

    printf("  PASS: calc_damage_no_creature\n");
}

static void test_calc_damage_valid(void)
{
    DM2_V1_CalcAttackDamageReceipt receipt;
    DM2_V1_CalcAttackDamageRequest req;
    memset(&req, 0, sizeof(req));
    req.hero_index = 0;
    req.hero_hp = 100;
    req.hero_dexterity = 30;
    req.hero_strength = 40;
    req.creature_record = 0x1000;
    req.creature_defense = 10;
    req.power_base = 64;
    req.hero_ability = 40;
    req.hero_max_load = 200;
    req.item_weight = 20;
    req.hero_skill_level = 5;
    req.skill_type = 0;
    req.stamina_adj = 60;
    req.creature_armor = 5;
    req.rand_hit = 8;
    req.rand_defense = 0;
    req.rand_damage = 0;
    req.party_power_level = 3;
    req.creature_skill_exp_factor = 4;
    int r = dm2_v1_calc_player_attack_damage_receipt(&req, &receipt);
    assert(r == 1);
    assert(receipt.valid == 1);
    assert(receipt.fail_closed == 0);
    assert(receipt.hit == 1);
    assert(receipt.final_damage > 0);

    printf("  PASS: calc_damage_valid\n");
}

static void test_calc_damage_source_strength_and_variance_order(void)
{
    DM2_V1_CalcAttackDamageReceipt receipt;
    DM2_V1_CalcAttackDamageRequest req;
    DM2_V1_SkprojectComputePlayerAttackOrThrowStrengthReceipt strength_receipt;
    int16_t strength = 0;
    int32_t expected;

    memset(&req, 0, sizeof(req));
    req.hero_hp = 100;
    req.hero_dexterity = 100;
    req.hero_ability = 40;
    req.hero_max_load = 200;
    req.item_weight = 20;
    req.hero_skill_level = 5;
    req.skill_type = 0;
    req.stamina_adj = 60;
    req.creature_record = 0x1000;
    req.creature_armor = 5;
    req.map_difficulty = 2;
    req.power_base = 128;
    req.rand_strength = 7;
    req.rand_defense = 3;
    req.rand_damage = 29;

    assert(dm2_v1_skproject_compute_player_attack_or_throw_strength(
        req.hero_ability, req.hero_max_load, req.item_weight,
        (uint8_t)req.hero_skill_level, req.skill_type,
        req.dbspec_word5, req.dbspec_word8, req.dbspec_word9,
        req.bodyflag, (uint8_t)req.hand, req.stamina_adj,
        &strength, &strength_receipt) == 1);
    expected = ((int32_t)req.power_base *
                (strength + (req.rand_strength % (strength / 2 + 1)))) >> 5;
    expected -= req.creature_armor + 2 * req.map_difficulty +
                (req.rand_defense & 0x1f);
    expected += req.rand_damage & 0x1f;

    assert(dm2_v1_calc_player_attack_damage_receipt(&req, &receipt) == 1);
    assert(receipt.hit == 1);
    assert(receipt.raw_damage == expected);
    assert(receipt.final_damage == expected);

    printf("  PASS: calc_damage_source_strength_and_variance_order\n");
}

static void test_calc_damage_miss_by_defense(void)
{
    DM2_V1_CalcAttackDamageReceipt receipt;
    DM2_V1_CalcAttackDamageRequest req;
    memset(&req, 0, sizeof(req));
    req.hero_index = 0;
    req.hero_hp = 100;
    req.hero_dexterity = 5;
    req.creature_record = 0x1000;
    req.creature_defense = 80;
    req.rand_hit = 0;
    req.rand_defense = 0;
    req.party_power_level = 10;
    int r = dm2_v1_calc_player_attack_damage_receipt(&req, &receipt);
    assert(r == 1);
    assert(receipt.miss == 1);
    assert(receipt.hit == 0);

    printf("  PASS: calc_damage_miss_by_defense\n");
}

static void test_calc_damage_luck_gate_admits_low_dexterity(void)
{
    DM2_V1_CalcAttackDamageReceipt receipt;
    DM2_V1_CalcAttackDamageRequest req;
    memset(&req, 0, sizeof(req));
    req.hero_hp = 100;
    req.hero_dexterity = 5;
    req.creature_record = 0x1000;
    req.creature_defense = 80;
    req.power_base = 64;
    req.hero_ability = 40;
    req.hero_max_load = 200;
    req.item_weight = 20;
    req.stamina_adj = 60;
    req.party_power_level = 10;
    req.luck_gate_passed = 1;

    assert(dm2_v1_calc_player_attack_damage_receipt(&req, &receipt) == 1);
    assert(receipt.hit == 1);
    assert(receipt.final_damage > 0);

    printf("  PASS: calc_damage_luck_gate_admits_low_dexterity\n");
}

static void test_calc_damage_nonmaterial_wield_gate(void)
{
    DM2_V1_CalcAttackDamageReceipt receipt;
    DM2_V1_CalcAttackDamageRequest req;
    memset(&req, 0, sizeof(req));
    assert(!dm2_v1_combat_attack_hit_roll_allowed(10, 0x0020u, 0u));
    assert(dm2_v1_combat_attack_hit_roll_allowed(10, 0x0020u, 0x8000u));
    assert(!dm2_v1_combat_attack_hit_roll_allowed(0xff, 0u, 0x8000u));
    req.hero_hp = 100;
    req.hero_dexterity = 50;
    req.creature_record = 0x1000;
    req.creature_ai_flags = 0x0020u;
    req.power_base = 64;
    req.hero_ability = 40;
    req.hero_max_load = 200;
    req.item_weight = 20;
    req.stamina_adj = 60;
    req.rand_hit = 0;

    assert(dm2_v1_calc_player_attack_damage_receipt(&req, &receipt) == 1);
    assert(receipt.valid == 1 && receipt.miss == 1 && !receipt.hit);

    req.power_random = INT16_MIN; /* WIELD field 15 supplies argl1 bit 15. */
    assert(dm2_v1_calc_player_attack_damage_receipt(&req, &receipt) == 1);
    assert(receipt.valid == 1 && receipt.hit == 1 && !receipt.miss);

    req.creature_ai_flags = 0;
    req.creature_defense = 0xff;
    assert(dm2_v1_calc_player_attack_damage_receipt(&req, &receipt) == 1);
    assert(receipt.valid == 1 && receipt.miss == 1 && !receipt.hit);
}

static void test_calc_damage_source_hit_roll_uses_five_bits(void)
{
    DM2_V1_CalcAttackDamageReceipt receipt;
    DM2_V1_CalcAttackDamageRequest req;
    memset(&req, 0, sizeof(req));
    req.hero_hp = 100;
    req.hero_dexterity = 10;
    req.creature_record = 0x1000;
    req.creature_defense = 28;
    req.map_difficulty = 0;
    req.party_power_level = 0;
    req.hero_ability = 40;
    req.hero_max_load = 200;
    req.item_weight = 20;
    req.stamina_adj = 60;
    req.power_base = 64;

    /* The five-bit source roll raises the defense threshold. With a roll of
     * zero the threshold is six and dexterity 10 hits. */
    req.rand_hit = 0;
    int r = dm2_v1_calc_player_attack_damage_receipt(&req, &receipt);
    assert(r == 1);
    assert(receipt.hit == 1);
    assert(receipt.miss == 0);

    /* A bit-five roll changes the threshold to fourteen and must miss. */
    req.rand_hit = 0x10;
    r = dm2_v1_calc_player_attack_damage_receipt(&req, &receipt);
    assert(r == 1);
    assert(receipt.hit == 0);
    assert(receipt.miss == 1);

    printf("  PASS: calc_damage_source_hit_roll_uses_five_bits\n");
}

static void test_calc_damage_poison(void)
{
    DM2_V1_CalcAttackDamageReceipt receipt;
    DM2_V1_CalcAttackDamageRequest req;
    memset(&req, 0, sizeof(req));
    req.hero_index = 0;
    req.hero_hp = 100;
    req.hero_dexterity = 50;
    req.creature_record = 0x1000;
    req.creature_defense = 5;
    req.power_base = 64;
    req.hero_ability = 40;
    req.hero_max_load = 200;
    req.item_weight = 20;
    req.stamina_adj = 60;
    req.creature_armor = 0;
    req.creature_poison_resist = (int16_t)(5u << 8);
    req.dbspec_word13 = 5;
    req.rand_poison = 0;
    req.rand_poison_resist_dir = 3;
    req.rand_hit = 8;
    req.party_power_level = 3;
    int r = dm2_v1_calc_player_attack_damage_receipt(&req, &receipt);
    assert(r == 1);
    assert(receipt.hit == 1);
    assert(receipt.poison_applied == 1);
    assert(receipt.damage_before_poison == receipt.raw_damage);
    assert(receipt.poison_adjustment == 9);
    assert(receipt.final_damage == receipt.raw_damage + 9);

    /* A source gate miss does not add the DBSpec poison amount. */
    req.power_base = 8;
    req.rand_poison = 31;
    r = dm2_v1_calc_player_attack_damage_receipt(&req, &receipt);
    assert(r == 1);
    assert(receipt.poison_applied == 0);
    assert(receipt.poison_adjustment == 0);
    assert(receipt.final_damage == receipt.raw_damage);

    /* Resistance nibble 0xf is immune and consumes no resistance effect. */
    req.rand_poison = 0;
    req.creature_poison_resist = (int16_t)(0x0fu << 8);
    r = dm2_v1_calc_player_attack_damage_receipt(&req, &receipt);
    assert(r == 1);
    assert(receipt.poison_applied == 0);
    assert(receipt.poison_adjustment == 0);
    assert(receipt.final_damage == receipt.raw_damage);

    printf("  PASS: calc_damage_poison\n");
}

static void test_calc_damage_skill_exp(void)
{
    DM2_V1_CalcAttackDamageReceipt receipt;
    DM2_V1_CalcAttackDamageRequest req;
    memset(&req, 0, sizeof(req));
    req.hero_index = 0;
    req.hero_hp = 100;
    req.hero_dexterity = 50;
    req.creature_record = 0x1000;
    req.creature_defense = 5;
    req.power_base = 64;
    req.hero_ability = 40;
    req.hero_max_load = 200;
    req.item_weight = 20;
    req.stamina_adj = 60;
    req.creature_armor = 0;
    req.creature_skill_exp_factor = 8;
    req.rand_hit = 8;
    req.party_power_level = 3;
    int r = dm2_v1_calc_player_attack_damage_receipt(&req, &receipt);
    assert(r == 1);
    assert(receipt.hit == 1);
    assert(receipt.skill_exp_awarded >= 3);

    printf("  PASS: calc_damage_skill_exp\n");
}

static void test_wound_null_safety(void)
{
    DM2_V1_WoundPlayerReceipt receipt;
    int r = dm2_v1_wound_player_receipt(NULL, &receipt);
    assert(r == 0);
    assert(receipt.fail_closed == 1);

    r = dm2_v1_wound_player_receipt(NULL, NULL);
    assert(r == 0);

    printf("  PASS: wound_null_safety\n");
}

static void test_wound_zero_damage(void)
{
    DM2_V1_WoundPlayerReceipt receipt;
    DM2_V1_WoundPlayerRequest req;
    memset(&req, 0, sizeof(req));
    req.hero_index = 0;
    req.wound_amount = 0;
    req.hero_hp = 100;
    int r = dm2_v1_wound_player_receipt(&req, &receipt);
    assert(r == 0);
    assert(receipt.hero_wounded == 0);

    printf("  PASS: wound_zero_damage\n");
}

static void test_wound_lethal(void)
{
    DM2_V1_WoundPlayerReceipt receipt;
    DM2_V1_WoundPlayerRequest req;
    memset(&req, 0, sizeof(req));
    req.hero_index = 0;
    req.wound_amount = 200;
    req.hero_hp = 50;
    int r = dm2_v1_wound_player_receipt(&req, &receipt);
    assert(r == 1);
    assert(receipt.hero_wounded == 1);
    assert(receipt.hero_killed == 1);
    assert(receipt.hp_remaining == 0);

    printf("  PASS: wound_lethal\n");
}

static void test_wound_survivable(void)
{
    DM2_V1_WoundPlayerReceipt receipt;
    DM2_V1_WoundPlayerRequest req;
    memset(&req, 0, sizeof(req));
    req.hero_index = 1;
    req.wound_amount = 20;
    req.hero_hp = 100;
    int r = dm2_v1_wound_player_receipt(&req, &receipt);
    assert(r == 1);
    assert(receipt.hero_wounded == 1);
    assert(receipt.hero_killed == 0);
    assert(receipt.hp_remaining == 80);
    assert(receipt.damage_dealt == 20);

    printf("  PASS: wound_survivable\n");
}

static void test_wound_dead_hero(void)
{
    DM2_V1_WoundPlayerReceipt receipt;
    DM2_V1_WoundPlayerRequest req;
    memset(&req, 0, sizeof(req));
    req.hero_index = 0;
    req.wound_amount = 10;
    req.hero_hp = 0;
    int r = dm2_v1_wound_player_receipt(&req, &receipt);
    assert(r == 0);

    printf("  PASS: wound_dead_hero\n");
}

static void test_wound_invalid_index(void)
{
    DM2_V1_WoundPlayerReceipt receipt;
    DM2_V1_WoundPlayerRequest req;
    memset(&req, 0, sizeof(req));
    req.hero_index = 5;
    req.wound_amount = 10;
    req.hero_hp = 100;
    int r = dm2_v1_wound_player_receipt(&req, &receipt);
    assert(r == 0);

    printf("  PASS: wound_invalid_index\n");
}

static void test_attack_party_null_safety(void)
{
    DM2_V1_AttackPartyReceipt receipt;
    int r = dm2_v1_attack_party(NULL, &receipt);
    assert(r == 0);
    assert(receipt.fail_closed == 1);

    r = dm2_v1_attack_party(NULL, NULL);
    assert(r == 0);

    printf("  PASS: attack_party_null_safety\n");
}

static void test_attack_party_zero_damage(void)
{
    DM2_V1_AttackPartyReceipt receipt;
    DM2_V1_AttackPartyRequest req;
    memset(&req, 0, sizeof(req));
    req.base_damage = 0;
    req.heroes_in_party = 4;
    int r = dm2_v1_attack_party(&req, &receipt);
    assert(r == 0);

    printf("  PASS: attack_party_zero_damage\n");
}

static void test_attack_party_valid(void)
{
    DM2_V1_AttackPartyReceipt receipt;
    DM2_V1_AttackPartyRequest req;
    memset(&req, 0, sizeof(req));
    req.base_damage = 50;
    req.damage_type = DM2_DMG_PHYSICAL;
    req.heroes_in_party = 2;
    req.hero_wound[0].hero_hp = 100;
    req.hero_wound[0].hero_index = 0;
    req.hero_wound[1].hero_hp = 80;
    req.hero_wound[1].hero_index = 1;
    req.random_values[0] = 3;
    req.random_values[1] = 7;
    int r = dm2_v1_attack_party(&req, &receipt);
    assert(r == 1);
    assert(receipt.valid == 1);
    assert(receipt.fail_closed == 0);
    assert(receipt.heroes_wounded == 2);
    assert(receipt.per_hero_damage[0] > 0);
    assert(receipt.per_hero_damage[1] > 0);

    printf("  PASS: attack_party_valid\n");
}

static void test_attack_party_source_minimum_wound(void)
{
    DM2_V1_AttackPartyReceipt receipt;
    DM2_V1_AttackPartyRequest req;
    memset(&req, 0, sizeof(req));
    req.base_damage = 1;
    req.damage_type = DM2_DMG_PHYSICAL;
    req.heroes_in_party = 1;
    req.hero_wound[0].hero_hp = 10;
    req.random_values[0] = 0;

    /* c_hero.cpp:3383-3385 clamps the wound passed to WOUND_PLAYER to 1. */
    assert(dm2_v1_attack_party(&req, &receipt) == 1);
    assert(receipt.per_hero_damage[0] == 1);
    assert(receipt.hero_results[0].damage_dealt == 1);
    assert(receipt.heroes_wounded == 1);

    printf("  PASS: attack_party_source_minimum_wound\n");
}

int main(void)
{
    printf("test_dm2_v1_combat_damage_pc34_compat:\n");
    test_damage_after_raw_source_order();
    test_creature_ai_damage_shift();
    test_calc_damage_null_safety();
    test_calc_damage_dead_hero();
    test_calc_damage_no_creature();
    test_calc_damage_valid();
    test_calc_damage_source_strength_and_variance_order();
    test_wound_null_safety();
    test_wound_zero_damage();
    test_wound_lethal();
    test_wound_survivable();
    test_wound_dead_hero();
    test_wound_invalid_index();
    test_attack_party_null_safety();
    test_attack_party_zero_damage();
    test_attack_party_valid();
    test_attack_party_source_minimum_wound();
    test_calc_damage_miss_by_defense();
    test_calc_damage_luck_gate_admits_low_dexterity();
    test_calc_damage_nonmaterial_wield_gate();
    test_calc_damage_source_hit_roll_uses_five_bits();
    test_calc_damage_poison();
    test_calc_damage_skill_exp();
    printf("All combat damage tests passed.\n");
    return 0;
}
