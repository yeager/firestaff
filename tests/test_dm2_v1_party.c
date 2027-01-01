#include "dm2_v1_party.h"
#include <assert.h>
#include <string.h>

int main(void) {
    DM2_V1_Hero hero;
    DM2_V1_Party party;

    /* Armor scaling uses the high byte's low three bits as a multiplier
     * increment. Check every encoded value, including ignored upper bits. */
    for (unsigned high = 0; high < 256; ++high) {
        for (unsigned low = 0; low < 256; ++low) {
            int16_t encoded = (int16_t)((high << 8) | low);
            int expected = (int)((low * (4u + (high & 7u))) >> 3u);
            if (dm2_v1_hero_2c1d_132c(encoded, 1) != expected ||
                dm2_v1_hero_2c1d_132c(encoded, 0) != (int)low)
                return 1;
        }
    }

    /* Hero struct is 263 bytes (savegame layout) */
    assert(sizeof(DM2_V1_Hero) == 263);

    /* Init zeroes all fields */
    dm2_v1_party_hero_init(&hero);
    assert(hero.curHP == 0);
    assert(hero.maxHP == 0);
    assert(hero.heroflag == 0);
    assert(hero.ench_power == 0);

    /* Party init */
    dm2_v1_party_state_init(&party);
    assert(party.heros_in_party == 0);
    assert(party.curactevhero == DM2_HERO_NONE);
    assert(party.handitems[0] == -1);

    /* set_hero_flags sets 0x4000 on all heroes */
    party.heros_in_party = 2;
    party.hero[0].heroflag = 0x0001;
    party.hero[1].heroflag = 0x0002;
    dm2_v1_party_state_set_hero_flags(&party);
    assert(party.hero[0].heroflag == 0x4001);
    assert(party.hero[1].heroflag == 0x4002);

    /* get_adj_ability1 basic: no enchantment */
    dm2_v1_party_hero_init(&hero);
    hero.ability[DM2_ABILITY_STRENGTH][DM2_CUR] = 50;
    hero.ability[DM2_ABILITY_STRENGTH][DM2_MAX] = 60;
    hero.eability[DM2_ABILITY_STRENGTH] = 5;
    int16_t adj = dm2_v1_hero_get_adj_ability1_raw(
        &hero, DM2_ABILITY_STRENGTH, DM2_CUR, 0);
    assert(adj == 55);

    /* get_adj_ability1 clamped to [10, 220] */
    hero.ability[DM2_ABILITY_LUCK][DM2_CUR] = 5;
    hero.eability[DM2_ABILITY_LUCK] = 0;
    adj = dm2_v1_hero_get_adj_ability1_raw(
        &hero, DM2_ABILITY_LUCK, DM2_CUR, 0);
    assert(adj == 10);

    /* use_luck's RANDBIT/RAND16(100) shortcut admits without changing
     * luck; the ordinary roll changes current luck in the source direction. */
    dm2_v1_party_hero_init(&hero);
    hero.ability[DM2_ABILITY_LUCK][DM2_CUR] = 50;
    hero.ability[DM2_ABILITY_LUCK][DM2_MAX] = 60;
    assert(dm2_v1_hero_use_luck_raw(&hero, 50, 1, 80, 0, 0) == 1);
    assert(hero.ability[DM2_ABILITY_LUCK][DM2_CUR] == 50);
    assert(dm2_v1_hero_use_luck_raw(&hero, 50, 0, 0, 0, 51) == 1);
    assert(hero.ability[DM2_ABILITY_LUCK][DM2_CUR] == 48);
    assert(dm2_v1_hero_use_luck_raw(&hero, 50, 0, 0, 0, 0) == 0);
    assert(hero.ability[DM2_ABILITY_LUCK][DM2_CUR] == 50);

    /* get_stamina_adj: full stamina passes through */
    dm2_v1_party_hero_init(&hero);
    hero.curStamina = 100;
    hero.maxStamina = 100;
    int16_t sa = dm2_v1_hero_get_stamina_adj_raw(&hero, 80);
    assert(sa == 80);

    /* get_stamina_adj: half stamina reduces */
    hero.curStamina = 25;
    hero.maxStamina = 100;
    sa = dm2_v1_hero_get_stamina_adj_raw(&hero, 80);
    assert(sa == 60);

    /* get_max_load: basic computation */
    dm2_v1_party_hero_init(&hero);
    hero.ability[DM2_ABILITY_STRENGTH][DM2_CUR] = 50;
    hero.ability[DM2_ABILITY_STRENGTH][DM2_MAX] = 60;
    hero.curStamina = 100;
    hero.maxStamina = 100;
    int16_t ml = dm2_v1_hero_get_max_load_raw(&hero, 0);
    assert(ml > 0);
    assert(ml % 10 == 0);

    /* A strength aura contributes a bounded random bonus to get_max_load. */
    hero.ench_aura = 3; /* strength: aura type - 2 */
    hero.ench_power = 100;
    int16_t ml_aura_low = dm2_v1_hero_get_max_load_raw(&hero, 0);
    int16_t ml_aura_high = dm2_v1_hero_get_max_load_raw(&hero, 39);
    assert(ml_aura_high > ml_aura_low);

    /* c_hero.cpp:82-99 asks a copy of the aura byte, so every query adds the
     * bonus. ((100 * 50) >> 7) + 1 = 40; roll 39 adds 43 strength, and
     * MAX_LOAD rounds (8 * 93 + 100 + 9) down to 850. */
    hero.ench_aura = 3;
    assert(dm2_v1_hero_get_max_load_raw(&hero, 39) == 850);
    assert(hero.ench_aura == 3);
    assert(dm2_v1_hero_get_max_load_raw(&hero, 39) == 850);
    hero.ench_aura = 4;
    assert(dm2_v1_hero_get_max_load_raw(&hero, 39) == 500);
    assert(hero.ench_aura == 4);

    /* 2c1d_0e23: stamina cost from weight */
    assert(dm2_v1_hero_2c1d_0e23(0) == 1);
    assert(dm2_v1_hero_2c1d_0e23(4) == 2);
    assert(dm2_v1_hero_2c1d_0e23(20) == 10);

    /* hero_2c1d_0300: ability adjustment with diminishing curve */
    dm2_v1_party_hero_init(&hero);
    hero.ability[DM2_ABILITY_STRENGTH][DM2_CUR] = 50;
    hero.ability[DM2_ABILITY_STRENGTH][DM2_MAX] = 60;
    dm2_v1_hero_2c1d_0300(&hero, DM2_ABILITY_STRENGTH, 5);
    assert(hero.ability[DM2_ABILITY_STRENGTH][DM2_CUR] == 55);

    /* Source ability slots are unsigned bytes even though Firestaff stores
     * them in int8_t fields. Exercise both sides of the signed-byte boundary. */
    dm2_v1_party_hero_init(&hero);
    uint8_t high_current = 180;
    memcpy(&hero.ability[DM2_ABILITY_STRENGTH][DM2_CUR],
           &high_current, sizeof(high_current));
    hero.ability[DM2_ABILITY_STRENGTH][DM2_MAX] = 100;
    dm2_v1_hero_2c1d_0300(&hero, DM2_ABILITY_STRENGTH, 10);
    assert((uint8_t)hero.ability[DM2_ABILITY_STRENGTH][DM2_CUR] == 184);

    dm2_v1_party_hero_init(&hero);
    hero.ability[DM2_ABILITY_DEXTERITY][DM2_CUR] = 100;
    uint8_t high_maximum = 180;
    memcpy(&hero.ability[DM2_ABILITY_DEXTERITY][DM2_MAX],
           &high_maximum, sizeof(high_maximum));
    /* The DOS program divides by an arithmetic shift, so a negative quarter
     * rounds down: -10, -7, -5, -3, -2. */
    dm2_v1_hero_2c1d_0300(&hero, DM2_ABILITY_DEXTERITY, -10);
    assert((uint8_t)hero.ability[DM2_ABILITY_DEXTERITY][DM2_CUR] == 98);

    /* Small delta within 20 of max: no diminishing */
    dm2_v1_party_hero_init(&hero);
    hero.ability[DM2_ABILITY_DEXTERITY][DM2_CUR] = 45;
    hero.ability[DM2_ABILITY_DEXTERITY][DM2_MAX] = 60;
    dm2_v1_hero_2c1d_0300(&hero, DM2_ABILITY_DEXTERITY, 10);
    assert(hero.ability[DM2_ABILITY_DEXTERITY][DM2_CUR] == 55);

    /* Clamp to [10, 220] */
    dm2_v1_party_hero_init(&hero);
    hero.ability[DM2_ABILITY_LUCK][DM2_CUR] = 5;
    hero.ability[DM2_ABILITY_LUCK][DM2_MAX] = 5;
    dm2_v1_hero_2c1d_0300(&hero, DM2_ABILITY_LUCK, -10);
    assert(hero.ability[DM2_ABILITY_LUCK][DM2_CUR] == 10);

    /* hero_37bea: special force per hero */
    dm2_v1_party_state_init(&party);
    party.heros_in_party = 2;
    party.hero[0].curHP = 50;
    party.hero[0].heroflag = 0;
    party.hero[1].curHP = 0;
    assert(dm2_v1_hero_37bea(&party, 0, 30) == 0x32);
    assert(dm2_v1_hero_37bea(&party, 1, 30) == 0);
    /* No weight, no flag -> 0x28 */
    assert(dm2_v1_hero_37bea(&party, 0, 0) == 0x28);

    /* get_party_special_force: sum of contributions */
    dm2_v1_party_state_init(&party);
    party.heros_in_party = 2;
    party.hero[0].curHP = 50;
    party.hero[0].heroflag = 0;
    party.hero[1].curHP = 40;
    party.hero[1].heroflag = 0x10;
    int16_t weights[4] = {30, 0, 0, 0};
    assert(dm2_v1_party_get_special_force_raw(&party, weights) ==
           (0x32 + 0x32));

    /* reset_squad_dir: all heroes face same direction */
    dm2_v1_party_state_init(&party);
    party.heros_in_party = 3;
    party.hero[0].absdir = 0;
    party.hero[1].absdir = 1;
    party.hero[2].absdir = 2;
    dm2_v1_party_reset_squad_dir(&party, 3);
    assert(party.hero[0].absdir == 3);
    assert(party.hero[1].absdir == 3);
    assert(party.hero[2].absdir == 3);

    /* select_champion_leader: basic selection */
    dm2_v1_party_state_init(&party);
    party.heros_in_party = 2;
    party.hero[0].curHP = 50;
    party.hero[0].heroflag = 0;
    party.hero[1].curHP = 40;
    party.hero[1].heroflag = 0;
    dm2_v1_party_select_champion_leader(&party, 1, -1, 3);
    assert(party.curactevhero == DM2_HERO_1);
    assert((party.hero[1].heroflag & 0x1400) == 0x1400);

    /* select_champion_leader: dead hero rejected */
    dm2_v1_party_state_init(&party);
    party.heros_in_party = 2;
    party.hero[0].curHP = 0;
    dm2_v1_party_select_champion_leader(&party, 0, -1, 2);
    assert(party.curactevhero == DM2_HERO_NONE);

    /* select_champion_leader: same leader is no-op */
    dm2_v1_party_state_init(&party);
    party.heros_in_party = 1;
    party.hero[0].curHP = 50;
    party.curactevhero = DM2_HERO_0;
    dm2_v1_party_select_champion_leader(&party, 0, 0, 1);
    assert(party.hero[0].heroflag == 0);

    /* adjust_hand_cooldown: single hand */
    dm2_v1_party_hero_init(&hero);
    dm2_v1_hero_adjust_hand_cooldown(&hero, 0, 10, 0);
    assert(hero.handcooldown[0] > 0);
    assert(hero.handcooldown[1] == 0);

    /* adjust_hand_cooldown: all hands (hand_idx = -1) */
    dm2_v1_party_hero_init(&hero);
    dm2_v1_hero_adjust_hand_cooldown(&hero, -1, 20, 0);
    assert(hero.handcooldown[0] > 0);
    assert(hero.handcooldown[1] > 0);
    assert(hero.handcooldown[2] > 0);

    /* get_player_weight adds the held object only for the event hero. */
    dm2_v1_party_hero_init(&hero);
    hero.curHP = 20;
    assert(dm2_v1_hero_get_player_weight_raw(&hero, 30, 1, 7) == 37);
    assert(dm2_v1_hero_get_player_weight_raw(&hero, 30, 0, 7) == 30);
    hero.curHP = 0;
    assert(dm2_v1_hero_get_player_weight_raw(&hero, 30, 1, 7) == 0);

    /* adjust_hand_cooldown: savegames1_b04 reduces delay */
    dm2_v1_party_hero_init(&hero);
    dm2_v1_hero_adjust_hand_cooldown(&hero, 0, 40, 0);
    int8_t cd_normal = hero.handcooldown[0];
    dm2_v1_party_hero_init(&hero);
    dm2_v1_hero_adjust_hand_cooldown(&hero, 0, 40, 1);
    assert(hero.handcooldown[0] < cd_normal);

    /* use_dexterity_attribute: basic range check */
    dm2_v1_party_hero_init(&hero);
    hero.ability[DM2_ABILITY_DEXTERITY][DM2_CUR] = 50;
    hero.ability[DM2_ABILITY_DEXTERITY][DM2_MAX] = 60;
    int16_t dex_result = dm2_v1_hero_use_dexterity_attribute_raw(
        &hero, 30, 500, 0, 0, 3, 3, 3);
    assert(dex_result >= 1 && dex_result <= 100);

    /* use_dexterity_attribute: sleep flag halves */
    int16_t dex_awake = dm2_v1_hero_use_dexterity_attribute_raw(
        &hero, 30, 500, 0, 0, 0, 0, 0);
    int16_t dex_sleep = dm2_v1_hero_use_dexterity_attribute_raw(
        &hero, 30, 500, 1, 0, 0, 0, 0);
    assert(dex_sleep <= dex_awake);

    /* A dexterity aura draws independently for the adjusted ability before
     * the three source use-attribute draws. */
    hero.ench_aura = 4; /* dexterity: aura type - 2 */
    hero.ench_power = 100;
    int16_t dex_aura_low = dm2_v1_hero_use_dexterity_attribute_raw(
        &hero, 0, 500, 0, 0, 0, 0, 0);
    int16_t dex_aura_high = dm2_v1_hero_use_dexterity_attribute_raw(
        &hero, 0, 500, 0, 49, 0, 0, 0);
    assert(dex_aura_high > dex_aura_low);

    /* timproc_3a15_1da8: ornate animator toggle */
    assert(dm2_v1_timproc_3a15_1da8(0, 0) == 1);
    assert(dm2_v1_timproc_3a15_1da8(1, 0) == 0);
    assert(dm2_v1_timproc_3a15_1da8(2, 0) == 1);
    assert(dm2_v1_timproc_3a15_1da8(2, 1) == 0);
    assert(dm2_v1_timproc_3a15_1da8(3, 0) == 0);
    assert(dm2_v1_timproc_3a15_1da8(5, 99) == 0);

    return 0;
}
