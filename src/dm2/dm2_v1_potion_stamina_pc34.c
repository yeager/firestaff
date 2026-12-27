#include "dm2_v1_potion_stamina_pc34.h"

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
    if (power >= 35) return 0;
    divisor = 32 - (7 * (power + 1) + 7) / 8;
    if (divisor <= 0) return 0;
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

/* SKULLWIN/c_hero.cpp::PLAYER_CONSUME_OBJECT case 9. The source
 * computes a preliminary division before selecting the potion kind. */
int dm2_v1_potion_water_apply_pc34(uint16_t item, uint16_t potion_word,
                                    DM2_V1_Hero *hero)
{
    int power, water;
    if (!hero || hero->curHP <= 0 || item == 0xffffu || item == 0xfffeu ||
        ((item >> 10) & 15u) != 8u ||
        ((potion_word >> 8) & 0x7fu) != 15u)
        return 0;
    power = potion_word & 0xffu;
    if (32 - (7 * (power + 1) + 7) / 8 == 0) return 0;
    water = (int)hero->water + 0x640;
    if (water > 0x800) water = 0x800;
    hero->water = (int16_t)water;
    return 1;
}
