/* Theron's Quest's own rules, against values read from the original program.
 * The numbers come from calling the routines of dungeon 1 in a development-only
 * player; "file offset" is an offset in that dungeon's block. */
#include "dm1_v1_champion_needs_pc34_compat.h"
#include "memory_combat_pc34_compat.h"
#include "memory_tick_orchestrator_pc34_compat.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* 0x5318: strength plus dice, maximum load, weight, result with full stamina. */
static const short hand[][4] = {
    {46, 360, 33, 58}, {213, 1780, 2, 0}, {196, 1620, 28, 100},
    {138, 1180, 37, 100}, {217, 1710, 10, 0}, {158, 1260, 2, 0},
    {148, 1190, 1, 0}, {68, 540, 2, 58}, {59, 540, 5, 52},
    {32, 230, 11, 31}, {87, 780, 10, 85}, {27, 290, 5, 20},
    {230, 1830, 5, 0}, {92, 810, 33, 100}
};

/* 0xD8EF: health, maximum, stamina, maximum, mana, maximum, food, water,
 * vitality, wisdom, wizard, priest, time, time since the last step, resting;
 * then health, stamina, mana, food and water afterwards. */
static const int needs[][20] = {
    {52,284,424,770,66,271,-462,947,149,128,8,8,21472,81,0, 55,436,72,65066,943},
    {152,182,212,319,163,274,-275,-410,136,42,1,1,15936,80,1, 156,212,162,65253,65122},
    {139,609,141,1545,52,184,1681,-305,122,91,1,1,63200,3,1, 139,241,52,1652,65218},
    {58,609,527,1930,326,488,-529,1585,35,127,1,1,6336,3,1, 58,544,351,64999,1579},
    {339,630,49,137,101,176,383,-705,81,32,4,4,15232,79,0, 344,61,101,370,64827},
    {96,111,62,267,161,230,1215,1523,104,84,1,1,29984,80,1, 98,103,172,1195,1514},
    {35,696,2122,2905,57,86,428,821,118,51,4,4,13344,79,0, 41,2163,60,420,817},
    {47,90,165,260,484,489,-526,917,20,141,6,6,41984,256,0, 48,161,489,65002,913},
    {203,215,1174,2141,117,196,838,-398,94,81,8,8,26912,81,0, 205,1202,122,830,65134},
    {182,758,503,530,425,433,344,1605,138,100,1,1,13440,251,1, 194,520,433,336,1601},
    {481,890,41,560,241,499,-376,-855,93,139,1,1,48192,249,1, 481,22,266,65120,64677},
    {232,477,256,796,90,95,2010,346,93,126,1,1,57920,79,0, 236,273,93,1997,340},
    {302,393,661,1772,85,137,1787,1225,109,91,1,1,4736,3,0, 306,714,89,1774,1219}
};

/* 0x41CD: palette with no torch lit, magical light from 0 to 15 steps. */
static const unsigned char palettes[16] = {5,5,5,4,4,3,2,1,1,1,1,1,0,0,0,0};

int main(void)
{
    struct GameWorld_Compat *world;
    struct DungeonThings_Compat things;
    for (size_t i = 0; i < sizeof hand / sizeof *hand; i++) {
        int value = DM1_TheronHandStrength_Compat(hand[i][0], hand[i][1], hand[i][2]);
        assert((value > 100 ? 100 : value) == hand[i][3]);
    }
    for (size_t i = 0; i < sizeof needs / sizeof *needs; i++) {
        const int *n = needs[i];
        DM1_ChampionNeeds hero;
        DM1_NeedsTickContext when;
        DM1_NeedsTickResult out;
        memset(&hero, 0, sizeof hero);
        memset(&when, 0, sizeof when);
        memset(&out, 0, sizeof out);
        hero.alive = 1;
        hero.current_health = (int16_t)n[0];
        hero.max_health = (int16_t)n[1];
        hero.current_stamina = (int16_t)n[2];
        hero.max_stamina = (int16_t)n[3];
        hero.current_mana = (int16_t)n[4];
        hero.max_mana = (int16_t)n[5];
        hero.food = (int16_t)n[6];
        hero.water = (int16_t)n[7];
        hero.vitality_current = (uint8_t)n[8];
        hero.wisdom_current = (uint8_t)n[9];
        hero.wizard_skill_level = n[10];
        hero.priest_skill_level = n[11];
        when.game_time = (uint32_t)n[12];
        when.last_movement_time = (uint32_t)(n[12] - n[13]);
        when.party_is_resting = n[14];
        dm1_needs_apply_time_effects_with_policy(&hero, &when, &out,
            DM1_NEEDS_EDITION_THERON);
        assert(hero.current_health + out.health_delta == n[15] ||
               (n[15] == n[1] && hero.current_health + out.health_delta > n[1]));
        assert(hero.current_stamina + out.stamina_delta == n[16]);
        assert(hero.current_mana + out.mana_delta == n[17]);
        assert((uint16_t)out.food_after == n[18]);
        assert((uint16_t)out.water_after == n[19]);
    }
    /* 0xB4: every 32 ticks, and every 8 at rest. */
    assert(DM1_V1_Needs_TimeEffectsPassCountForSource(32, 0, DM1_NEEDS_EDITION_THERON) == 1);
    assert(DM1_V1_Needs_TimeEffectsPassCountForSource(40, 0, DM1_NEEDS_EDITION_THERON) == 0);
    assert(DM1_V1_Needs_TimeEffectsPassCountForSource(40, 1, DM1_NEEDS_EDITION_THERON) == 1);

    world = calloc(1, sizeof *world);
    assert(world);
    memset(&things, 0, sizeof things);
    world->things = &things;
    world->dm1MeleeEdition = DM1_MELEE_EDITION_THERON;
    for (int magic = 0; magic < 16; magic++) {
        struct DungeonViewLight_Compat light;
        world->magic.magicalLightAmount = magic;
        assert(F0890b_ORCH_ComputeDungeonViewLight_Compat(world, &light));
        assert(light.paletteIndex == palettes[magic]);
    }
    free(world);
    puts("PASS theron_dm1_rules");
    return 0;
}
