#include "dm2_v1_potion_ability_pc34.h"
#include <assert.h>
#include <string.h>

int main(void)
{
    const int abilities[] = {DM2_ABILITY_DEXTERITY, DM2_ABILITY_STRENGTH,
                             DM2_ABILITY_WIZARDRY, DM2_ABILITY_VITALITY};
    DM2_V1_Hero hero, before;
    for (unsigned kind = 0; kind < 4; ++kind) {
        memset(&hero, 0, sizeof(hero));
        hero.curHP = 10;
        for (int i = 0; i < 7; ++i) {
            hero.ability[i][DM2_CUR] = 50;
            hero.ability[i][DM2_MAX] = 50;
        }
        before = hero;
        assert(dm2_v1_potion_ability_apply_pc34(0x2001,
               (uint16_t)(((kind + 6u) << 8) | 50u), &hero));
        for (int i = 0; i < 7; ++i) {
            int expected = i == abilities[kind] ? (kind == 1 ? 56 : 60) : 50;
            assert((uint8_t)hero.ability[i][DM2_CUR] == expected);
            assert(hero.ability[i][DM2_MAX] == before.ability[i][DM2_MAX]);
        }
    }
    memset(&hero, 0, sizeof(hero));
    hero.curHP = 10;
    hero.ability[DM2_ABILITY_DEXTERITY][DM2_CUR] = 70;
    hero.ability[DM2_ABILITY_DEXTERITY][DM2_MAX] = 50;
    assert(dm2_v1_potion_ability_apply_pc34(0x2001, 0x0600, &hero));
    assert(hero.ability[DM2_ABILITY_DEXTERITY][DM2_CUR] == 76);
    before = hero;
    assert(dm2_v1_potion_ability_apply_pc34(0x2001, 0x0623, &hero));
    assert(hero.ability[DM2_ABILITY_DEXTERITY][DM2_CUR] > 76);
    before = hero;
    assert(!dm2_v1_potion_ability_apply_pc34(0x2001, 0x0b00, &hero));
    assert(!dm2_v1_potion_ability_apply_pc34(0x2401, 0x0600, &hero));
    assert(!dm2_v1_potion_ability_apply_pc34(0x2001, 0x0600, NULL));
    assert(memcmp(&hero, &before, sizeof(hero)) == 0);
    return 0;
}
