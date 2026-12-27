#include "dm2_v1_potion_ability_pc34.h"

/* SKULLWIN/c_hero.cpp::PLAYER_CONSUME_OBJECT cases 0..3 use
 * DM2_hero_2c1d_0300, including its diminishing-return calculation. */
int dm2_v1_potion_ability_apply_pc34(uint16_t item, uint16_t potion_word,
                                    DM2_V1_Hero *hero)
{
    static const int16_t abilities[] = {
        DM2_ABILITY_DEXTERITY, DM2_ABILITY_STRENGTH,
        DM2_ABILITY_WIZARDRY, DM2_ABILITY_VITALITY
    };
    unsigned kind = ((potion_word >> 8) & 0x7fu);
    int power, delta;
    if (!hero || hero->curHP <= 0 || item == 0xffffu || item == 0xfffeu ||
        ((item >> 10) & 15u) != 8u || kind < 6u || kind > 9u)
        return 0;
    power = potion_word & 0xffu;
    /* The source computes an intermediate division before the switch.
     * Its divisor is zero at power 35. */
    if (32 - (7 * (power + 1) + 7) / 8 == 0) return 0;
    kind -= 6u;
    delta = kind == 1u ? power / 0x23 + 5 : power / 25 + 8;
    dm2_v1_hero_2c1d_0300(hero, abilities[kind], (int16_t)delta);
    return 1;
}
