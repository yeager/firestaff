#include "dm2_v1_potion_stamina_pc34.h"
#include <assert.h>
#include <string.h>

int main(void)
{
    DM2_V1_Hero hero, before;
    memset(&hero, 0, sizeof(hero));
    hero.curHP = 10;
    hero.maxStamina = 800;
    hero.curStamina = 100;
    /* Power 0 gives divisor 31, then quotient 16 / 2 = 8. */
    assert(dm2_v1_potion_stamina_apply_pc34(0x2001, 0x0b00, &hero));
    assert(hero.curStamina == 200);
    /* Power 10 gives divisor 22, then quotient 22 / 2 = 11. */
    assert(dm2_v1_potion_stamina_apply_pc34(0x2001, 0x0b0a, &hero));
    assert(hero.curStamina == 272);
    hero.curStamina = 790;
    assert(dm2_v1_potion_stamina_apply_pc34(0x2001, 0x0b00, &hero));
    assert(hero.curStamina == 800);
    before = hero;
    assert(!dm2_v1_potion_stamina_apply_pc34(0x2001, 0x0b23, &hero));
    assert(!dm2_v1_potion_stamina_apply_pc34(0x2001, 0x0a00, &hero));
    assert(!dm2_v1_potion_stamina_apply_pc34(0x2401, 0x0b00, &hero));
    assert(!dm2_v1_potion_stamina_apply_pc34(0xffff, 0x0b00, &hero));
    assert(!dm2_v1_potion_stamina_apply_pc34(0x2001, 0x0b00, NULL));
    assert(memcmp(&hero, &before, sizeof(hero)) == 0);
    hero.water = 100;
    assert(dm2_v1_potion_water_apply_pc34(0x2001, 0x0f00, &hero));
    assert(hero.water == 1700);
    assert(dm2_v1_potion_water_apply_pc34(0x2001, 0x0f01, &hero));
    assert(hero.water == 0x800);
    before = hero;
    assert(!dm2_v1_potion_water_apply_pc34(0x2001, 0x0f23, &hero));
    assert(!dm2_v1_potion_water_apply_pc34(0x2001, 0x0b00, &hero));
    assert(memcmp(&hero, &before, sizeof(hero)) == 0);
    hero.curMP = 90;
    hero.maxMP = 100;
    assert(dm2_v1_potion_mana_apply_pc34(0x2001, 0x0d00, &hero));
    assert(hero.curMP == 98);
    assert(dm2_v1_potion_mana_apply_pc34(0x2001, 0x0d19, &hero));
    assert(hero.curMP == 104);
    hero.curMP = 898;
    hero.maxMP = 900;
    assert(dm2_v1_potion_mana_apply_pc34(0x2001, 0x0d00, &hero));
    assert(hero.curMP == 900);
    before = hero;
    assert(!dm2_v1_potion_mana_apply_pc34(0x2001, 0x0d23, &hero));
    assert(!dm2_v1_potion_mana_apply_pc34(0x2001, 0x0f00, &hero));
    assert(memcmp(&hero, &before, sizeof(hero)) == 0);
    hero.curHP = 100;
    hero.maxHP = 800;
    hero.bodyflag = 0;
    assert(dm2_v1_potion_heal_apply_pc34(0x2001, 0x0e00, &hero));
    assert(hero.curHP == 200);
    hero.curHP = 790;
    assert(dm2_v1_potion_heal_apply_pc34(0x2001, 0x0e00, &hero));
    assert(hero.curHP == 800);
    hero.bodyflag = 1;
    before = hero;
    assert(!dm2_v1_potion_heal_apply_pc34(0x2001, 0x0e00, &hero));
    assert(memcmp(&hero, &before, sizeof(hero)) == 0);
    hero.bodyflag = 0;
    before = hero;
    assert(!dm2_v1_potion_heal_apply_pc34(0x2001, 0x0e23, &hero));
    assert(memcmp(&hero, &before, sizeof(hero)) == 0);
    hero.curHP = 32000;
    hero.maxHP = 32767;
    before = hero;
    assert(!dm2_v1_potion_heal_apply_pc34(0x2001, 0x0e00, &hero));
    assert(memcmp(&hero, &before, sizeof(hero)) == 0);
    hero.curHP = 0;
    assert(!dm2_v1_potion_stamina_apply_pc34(0x2001, 0x0b00, &hero));
    return 0;
}
