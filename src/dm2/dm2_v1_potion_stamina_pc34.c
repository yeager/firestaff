#include "dm2_v1_potion_stamina_pc34.h"
#include <limits.h>

/* SKULLWIN/c_hero.cpp::DM2_PLAYER_CONSUME_OBJECT, potion decoding
 * and case 5. Keep the source integer division order. */
int dm2_v1_potion_stamina_apply_pc34(uint16_t item, uint16_t potion_word,
                                    DM2_V1_Hero *hero)
{
    int power, divisor, quotient, gain, available;
    if (!hero || hero->curHP <= 0 || item == 0xffffu || item == 0xfffeu ||
        ((item >> 10) & 15u) != 8u ||
        ((potion_word >> 8) & 0x7fu) != 11u)
        return 0;
    power = potion_word & 0xffu;
    divisor = 32 + ((power + 1) >> 3);
    quotient = ((511 - power) / divisor) / 2;
    if (quotient <= 0 || hero->maxStamina < 0 || hero->curStamina < 0 ||
        hero->curStamina > hero->maxStamina)
        return 0;
    gain = hero->maxStamina / quotient;
    available = hero->maxStamina - hero->curStamina;
    if (gain > available) gain = available;
    hero->curStamina = (int16_t)(hero->curStamina + gain);
    return 1;
}

/* The power divisor above is ((511 - p) / (32 + (p + 1) / 8)) / 2, as in
 * SKWINSPX/src/v4/skchamp.cpp:1402.  SKULLWIN/c_hero.cpp:3126-3136 shows the
 * signed division by eight as "x - (x << 3)" because the sign extension of the
 * compiled code is missing there; taken literally it reaches zero at power 35
 * and turns healing into damage above it. */

/* SKULLWIN/c_hero.cpp::PLAYER_CONSUME_OBJECT case 9. The source
 * computes a preliminary division before selecting the potion kind. */
int dm2_v1_potion_water_apply_pc34(uint16_t item, uint16_t potion_word,
                                    DM2_V1_Hero *hero)
{
    int water;
    if (!hero || hero->curHP <= 0 || item == 0xffffu || item == 0xfffeu ||
        ((item >> 10) & 15u) != 8u ||
        ((potion_word >> 8) & 0x7fu) != 15u)
        return 0;
    water = (int)hero->water + 0x640;
    if (water > 0x800) water = 0x800;
    hero->water = (int16_t)water;
    return 1;
}

/* SKULLWIN/c_hero.cpp::PLAYER_CONSUME_OBJECT case 7. The source caps
 * the candidate at 900 before halving the excess above max(current,maxMP).
 * Reject abnormal source values outside the bounded signed calculation. */
int dm2_v1_potion_mana_apply_pc34(uint16_t item, uint16_t potion_word,
                                   DM2_V1_Hero *hero)
{
    int power, mana, prior;
    if (!hero || hero->curHP <= 0 || item == 0xffffu || item == 0xfffeu ||
        ((item >> 10) & 15u) != 8u ||
        ((potion_word >> 8) & 0x7fu) != 13u ||
        hero->curMP < 0 || hero->curMP > 900 ||
        hero->maxMP < 0 || hero->maxMP > 900)
        return 0;
    power = potion_word & 0xffu;
    mana = hero->curMP + 2 * (power / 25 + 8) - 8;
    if (mana > 900) mana = 900;
    if (mana > hero->maxMP) {
        prior = hero->curMP > hero->maxMP ? hero->curMP : hero->maxMP;
        mana -= (mana - prior) / 2;
    }
    hero->curMP = (int16_t)mana;
    return 1;
}

/* SKULLWIN/c_hero.cpp::PLAYER_CONSUME_OBJECT case 8, no bodyflag path.
 * The preliminary quotient is shared with the stamina potion. Final HP
 * clamping occurs at L_fin2 after the source replaces the flask. */
int dm2_v1_potion_heal_apply_pc34(uint16_t item, uint16_t potion_word,
                                   DM2_V1_Hero *hero)
{
    int power, divisor, quotient, hp;
    if (!hero || hero->curHP <= 0 || hero->maxHP <= 0 || hero->bodyflag != 0 ||
        item == 0xffffu || item == 0xfffeu || ((item >> 10) & 15u) != 8u ||
        ((potion_word >> 8) & 0x7fu) != 14u)
        return 0;
    power = potion_word & 0xffu;
    divisor = 32 + ((power + 1) >> 3);
    quotient = ((511 - power) / divisor) / 2;
    if (quotient <= 0) return 0;
    hp = (int)hero->curHP + hero->maxHP / quotient;
    /* The source writes the signed word before L_fin2 clamps it. */
    if (hp > INT16_MAX) return 0;
    if (hp > hero->maxHP) hp = hero->maxHP;
    hero->curHP = (int16_t)hp;
    return 1;
}
