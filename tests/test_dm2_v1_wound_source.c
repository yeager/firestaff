#include "dm2_v1_wound_source.h"

#include <stdio.h>
#include <string.h>

typedef struct {
    int defense, skill, ability, random, calls, defenses, used, skills, abilities;
    int slot_mask, random16_calls, dir_calls;
} Fixture;

static int16_t defense(void *p, int slot, int used)
{
    Fixture *f = p;
    f->defenses++;
    f->slot_mask |= 1 << slot;
    f->used = used;
    return (int16_t)f->defense;
}

static int16_t skill(void *p, int which)
{
    Fixture *f = p;
    f->skills |= 1 << which;
    return (int16_t)f->skill;
}

static int16_t ability(void *p, DM2_Ability which)
{
    Fixture *f = p;
    f->abilities |= 1 << which;
    return (int16_t)f->ability;
}

static uint32_t random_value(void *p)
{
    Fixture *f = p;
    f->calls++;
    return (uint32_t)f->random;
}

static uint16_t random16(void *p, uint16_t range)
{
    Fixture *f = p;
    f->random16_calls++;
    return range ? (uint16_t)(f->random % range) : 0;
}

static int random_dir(void *p)
{
    Fixture *f = p;
    f->dir_calls++;
    return 0;
}

#define CHECK(c) do { if (!(c)) { fprintf(stderr, "line %d: %s\n", __LINE__, #c); return 1; } } while (0)

int main(void)
{
    DM2_V1_Hero hero;
    DM2_V1_WoundSourceResult result;
    Fixture f;
    DM2_V1_WoundSourceOps ops = {&f, defense, skill, ability, random_value,
                                 random16, random_dir};
    memset(&hero, 0, sizeof(hero));
    memset(&f, 0, sizeof(f));
    f.defense = 40;
    f.ability = 50;
    f.skill = 4;
    CHECK(dm2_v1_wound_source_resolve(&hero, 100, 0, 0, 1, &ops, &result));
    CHECK(result.damage == 100 && !result.injury_mask && !result.wake);
    CHECK(!f.calls && !f.defenses && !f.abilities);
    CHECK(dm2_v1_wound_source_resolve(&hero, 100, 5, (int16_t)0x8004, 1, &ops, &result));
    CHECK(f.defenses == 2 && f.slot_mask == 5 && f.used == 1);
    CHECK(result.damage == 140 && result.injury_mask == 1 && result.wake);
    CHECK(f.abilities & (1 << DM2_ABILITY_VITALITY));

    /* Source types 1 and 5 use different resistance paths. */
    memset(&f, 0, sizeof(f)); f.defense = 40; f.ability = 50;
    CHECK(dm2_v1_wound_source_resolve(&hero, 100, 1, 1, 0, &ops, &result));
    CHECK(result.damage == 130 && (f.abilities & (1 << DM2_ABILITY_ANTIFIRE)));
    memset(&f, 0, sizeof(f)); f.defense = 40; f.ability = 50;
    CHECK(dm2_v1_wound_source_resolve(&hero, 100, 1, 5, 0, &ops, &result));
    CHECK(result.damage == 93 && (f.abilities & (1 << DM2_ABILITY_ANTIMAGIC)));
    memset(&f, 0, sizeof(f)); f.defense = 40; f.ability = 50;
    CHECK(dm2_v1_wound_source_resolve(&hero, 100, 1, 6, 0, &ops, &result));
    CHECK(result.damage == 101 && (f.abilities & (1 << DM2_ABILITY_WIZARDRY)));
    memset(&f, 0, sizeof(f)); f.defense = 40; f.ability = 50; f.skill = 4;
    CHECK(dm2_v1_wound_source_resolve(&hero, 100, 1, 2, 0, &ops, &result));
    CHECK(result.damage == 165 && (f.skills & 2));

    hero.handcmd[0] = 1;
    hero.handdefenseclass[0] = 12;
    memset(&f, 0, sizeof(f)); f.defense = 40; f.ability = 50; f.skill = 4;
    CHECK(dm2_v1_wound_source_resolve(&hero, 100, 1, (int16_t)0x8003, 0, &ops, &result));
    CHECK(result.damage == 119 && (f.skills & (1 << 7)));
    memset(&f, 0, sizeof(f)); f.defense = 40; f.ability = 50; f.skill = 4;
    CHECK(dm2_v1_wound_source_resolve(&hero, 10, 1, (int16_t)0x8003, 0, &ops, &result));
    CHECK(!result.damage && !result.injury_mask && !f.abilities);
    CHECK(!dm2_v1_wound_source_resolve(&hero, 0, 1, 0, 0, &ops, &result));
    return 0;
}
