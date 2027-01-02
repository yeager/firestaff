/* Theron's Quest's own rules, against values read from the original program.
 * The numbers come from calling the routines of dungeon 1 in a development-only
 * player; "file offset" is an offset in that dungeon's block. */
#include "dm1_v1_champion_needs_pc34_compat.h"
#include "dm1_v1_creature_ai_behavior_pc34_compat.h"
#include "dm1_v1_event_timer_pc34_compat.h"
#include "memory_projectile_pc34_compat.h"
#include "dm1_v1_inventory_consumables_pc34_compat.h"
#include "dm1_pc34_c13_native_pc34_compat.h"
#include "dm1_pc34_c70_native_timeline.h"
#include "theron_dm1_campaign.h"
#include "dm1_v1_movement_command_core_pc34_compat.h"
#include "dm1_v1_projectile_impact_attack_f0216_pc34_compat.h"
#include "dm1_skill_accumulator_policy.h"
#include "memory_champion_lifecycle_pc34_compat.h"
#include "memory_champion_stamina_adjusted_pc34_compat.h"
#include "memory_combat_pc34_compat.h"
#include "memory_runtime_dynamics_pc34_compat.h"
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

static int clear_square(int x, int y, void* user)
{
    (void)user; (void)x; (void)y;
    return 0;
}

/* 0xF811: how far a monster sees.  Read from the program, not called. */
static int sees(int range, int palette, int distance, int invisible)
{
    struct DM1GroupBehaviorContext_Compat ctx;
    struct DM1ActiveGroup_Compat group;
    struct RngState_Compat rng = {1};
    int out = 0;
    memset(&ctx, 0, sizeof ctx);
    memset(&group, 0, sizeof group);
    ctx.theronRules = 1;
    ctx.creatureInfo.ranges = (uint16_t)range;
    ctx.dungeonViewPaletteIndex = palette;
    ctx.partyInvisibilityEventCount = invisible;
    ctx.currentGroupMapY = distance;      /* looking north */
    ctx.currentGroupDistanceToParty = distance;
    ctx.isViewSquareBlocked = clear_square;
    F0818a_DM1_GROUP_GetDistanceToVisiblePartyWithRoute_Compat(&ctx, &group, 0, &rng, &out);
    assert(rng.seed == 1);                /* no dice, unlike Dungeon Master */
    return out;
}

static int smells(int range, int strength, uint32_t seed)
{
    struct DM1GroupBehaviorContext_Compat ctx;
    struct DM1GroupScent_Compat scent;
    struct DM1GroupSmellDirectionPlan_Compat plan;
    struct RngState_Compat rng;
    memset(&ctx, 0, sizeof ctx);
    memset(&scent, 0, sizeof scent);
    rng.seed = seed;
    ctx.theronRules = 1;
    ctx.creatureInfo.ranges = (uint16_t)(range << 8);
    ctx.currentGroupDistanceToParty = 20;
    scent.present = 1;
    scent.strength = strength;
    scent.mapX = 3;
    assert(F0819b_DM1_GROUP_BuildSmelledPartyDirectionPlan_Compat(&ctx, 0, &scent, &rng, &plan));
    return plan.usedStoredScent;
}

/* 0xF62D: who sees or smells whom over open and blocked squares. Calls of the
 * original on three levels gave the same answers as this rule. */
struct looked { int count; int blocked[2][2]; };

static int look(int x, int y, void* user)
{
    struct looked* at = user;
    int i = at->count++;
    assert(i < 2);
    at->blocked[i][0] = x;
    at->blocked[i][1] = y;
    return 1;
}

static void walks(void)
{
    struct looked at;
#define WALK F0817g_DM1_GROUP_GetTheronDistanceBetweenSquares_Compat
    assert(WALK(14, 14, 14, 13, 0, look, &at) == 1);
    /* Straight ahead: column 0, then the square diagonally beside the party. */
    memset(&at, 0, sizeof at);
    assert(WALK(14, 14, 14, 11, 0, look, &at) == 0 && at.count == 2);
    assert(at.blocked[0][0] == 0 && at.blocked[0][1] == 12);
    assert(at.blocked[1][0] == 13 && at.blocked[1][1] == 12);
    /* The nose looks at row 0 instead. */
    memset(&at, 0, sizeof at);
    assert(WALK(14, 14, 14, 11, 1, look, &at) == 0 && at.count == 2);
    assert(at.blocked[1][0] == 13 && at.blocked[1][1] == 0);
    /* A slope: one to the east, four to the north is -16, in seven bits. */
    memset(&at, 0, sizeof at);
    assert(WALK(5, 9, 6, 5, 0, look, &at) == 0);
    assert(at.blocked[0][0] == 112 && at.blocked[0][1] == 6);
    assert(at.blocked[1][0] == 5 && at.blocked[1][1] == 6);
    /* An exact diagonal is never seen; anything else over open floor is. */
    assert(WALK(5, 5, 8, 8, 0, clear_square, NULL) == 0);
    assert(WALK(5, 5, 8, 7, 0, clear_square, NULL) == 5);
#undef WALK
}

/* 0x4F0D and 0x507D: when a level comes, and what it gives. */
static void levels(void)
{
    struct ChampionLifecycleState_Compat hero;
    struct LevelUpMarker_Compat marker;
    int most = 0;
    for (uint32_t seed = 1; seed < 400; seed++) {
        struct RngState_Compat rng = {seed};
        memset(&hero, 0, sizeof hero);
        hero.maxHealth = 100;
        hero.maxStamina = 6400;       /* a sixteenth is 400, of which 144 stay */
        assert(F0850T_LIFECYCLE_ApplyTheronLevelUp_Compat(&hero, 0, 4, &rng, &marker));
        assert(hero.maxHealth >= 104 && hero.maxHealth <= 106); /* 4, not 12 */
        assert(hero.maxStamina >= 6400 + 144 && hero.maxStamina <= 6400 + 216);
        assert(hero.maxMana == 0);
        if (hero.maxHealth > most) most = hero.maxHealth;
    }
    assert(most == 106);
#define LEVEL(xp) dm1_skill_accumulator_level(xp, 0, 0, 0, 0, 0, DM1_SKILL_ACCUMULATOR_THERON)
    assert(LEVEL(243) == 1 && LEVEL(244) == 2 && LEVEL(487) == 2 && LEVEL(488) == 3);
#undef LEVEL
}

/* 0xC60C: the blow of a lightning bolt, its sum kept in one byte. */
static void lightning(void)
{
    struct DungeonThings_Compat things;
    struct DungeonProjectile_Compat bolt;
    unsigned char raw[8] = {0xfe, 0xff, 0x82, 0xff, 250, 255, 0, 0};
    memset(&things, 0, sizeof things);
    memset(&bolt, 0, sizeof bolt);
    bolt.next = THING_ENDOFLIST;
    bolt.slot = 0xff82u;
    bolt.kineticEnergy = 250;
    bolt.attack = 255;
    things.loaded = 1;
    things.projectiles = &bolt;
    things.projectileCount = 1;
    things.thingCounts[THING_TYPE_PROJECTILE] = 1;
    things.rawThingData[THING_TYPE_PROJECTILE] = raw;
    for (uint32_t seed = 1; seed < 200; seed++) {
        struct RngState_Compat a = {seed}, b = {seed};
        DM1_F0216ImpactReceiptPc34 hit;
        int sum = (F0732_COMBAT_RngRandom_Compat(&b, 16));
        sum = (sum + F0732_COMBAT_RngRandom_Compat(&b, 16) + 10) * 5;
        sum = (((sum + 250) & 0xff) >> 4) + 1;
        sum += F0732_COMBAT_RngRandom_Compat(&b, (sum >> 1) + 1);
        sum += F0732_COMBAT_RngRandom_Compat(&b, 4);
        assert(dm1_v1_projectile_get_impact_attack_f0216_from_source_for_profile_pc34(
            &things, &bolt, DM1_F0216_SOURCE_THERON, &a, &hit));
        assert(hit.impactAttack == (sum - 1 > sum / 2 ? sum - 1 : sum / 2));
    }
}

/* Ticks until a square that made monsters may make new ones, as the original
 * wrote them into its event list. Dungeon Master takes 126 away first. */
static void generators(void)
{
    static const int wait[][3] = {
        {64, 64, 64}, {127, 127, 127}, {128, 8192, 128}, {129, 8256, 192},
        {200, 12800, 4736}, {255, 16320, 8256}
    };
    struct GeneratorContext_Compat ctx;
    struct TimelineEvent_Compat event;
    size_t i;
    memset(&ctx, 0, sizeof ctx);
    for (i = 0; i < sizeof wait / sizeof wait[0]; i++) {
        ctx.ticksRaw = wait[i][0];
        ctx.plainLongTicks = 1;
        assert(F0863_RUNTIME_BuildGeneratorReEnableEvent_Compat(&ctx, 1000, &event));
        assert(event.fireAtTick == 1000u + (unsigned)wait[i][1]);
        ctx.plainLongTicks = 0;
        assert(F0863_RUNTIME_BuildGeneratorReEnableEvent_Compat(&ctx, 1000, &event));
        assert(event.fireAtTick == 1000u + (unsigned)wait[i][2]);
    }
}

/* Experience for blows in the first ticks of a dungeon and around an attack:
 * 150 ticks without one halve it, fewer than 25 double it (0x4FCB, 0x501E). */
static void attackClock(struct GameWorld_Compat *world)
{
    static const int gain[][3] = { /* now, last attack or -200, times eight */
        {5, -200, 240}, {24, -200, 240}, {25, -200, 120}, {149, -200, 120},
        {150, -200, 56}, {100, 76, 240}, {100, 75, 120}, {300, 151, 120},
        {300, 150, 56}
    };
    struct LevelUpMarker_Compat marker;
    size_t i;
    memset(world, 0, sizeof *world);
    world->dm1MeleeEdition = DM1_MELEE_EDITION_THERON;
    world->dm1AttackClockBias = 0x80000000u;
    world->skillAccumulatorPolicy = DM1_SKILL_ACCUMULATOR_THERON;
    world->party.championCount = 1;
    world->party.champions[0].present = 1;
    for (i = 0; i < sizeof gain / sizeof gain[0]; i++) {
        world->lifecycle.champions[0].skills20[9].experience = 0;
        world->gameTick = (uint32_t)gain[i][0];
        world->lifecycle.lastCreatureAttackTime = (uint32_t)gain[i][1];
        F0884_WORLD_AwardSkillExperience_Compat(world, 0, 9, 15, 8, &marker);
        assert(world->lifecycle.champions[0].skills20[9].experience == gain[i][2]);
    }
    /* SWING is never doubled. */
    world->gameTick = 100;
    world->lifecycle.lastCreatureAttackTime = 99;
    F0884_WORLD_AwardSkillExperience_Compat(world, 0, 4, 9, 8, &marker);
    assert(world->lifecycle.champions[0].skills20[4].experience == 72);
    memset(world, 0, sizeof *world);
}

/* What a step takes from a hero of strength 50 and 2000 stamina, and how long
 * the party waits after it, measured in the original. */
static void loadedSteps(void)
{
    static const int steps[][3] = { /* load, stamina cost, ticks */
        {20, 1, 2}, {170, 1, 2}, {200, 2, 2}, {300, 2, 2}, {340, 2, 3},
        {350, 3, 3}, {500, 3, 4}, {660, 4, 4}, {840, 5, 5}, {1000, 6, 6}
    };
    static struct PartyState_Compat party;
    struct Dm1V1MovementPreStepStaminaApplyPlanPc34Compat plan;
    struct ChampionState_Compat *hero = &party.champions[0];
    party.championCount = 1;
    party.theronStepRules = 1;
    hero->present = 1;
    hero->hp.current = hero->hp.maximum = 100;
    hero->stamina.maximum = 2000;
    hero->attributes[CHAMPION_ATTR_STRENGTH] = 50;
    hero->maxLoad = 500;
    for (size_t i = 0; i < sizeof steps / sizeof *steps; i++) {
        hero->load = (unsigned short)steps[i][0];
        hero->stamina.current = 2000;
        assert(DM1_V1_MovementCommandCore_PreStepStaminaApplyPlanPc34Compat(&party, &plan));
        assert(plan.staminaCost[0] == steps[i][1]);
        assert(DM1_V1_MovementTiming_ComputePartyStepTicksPc34Compat(&party, NULL) == steps[i][2]);
        /* Below half the stamina a step always costs one. */
        hero->stamina.current = 999;
        assert(DM1_V1_MovementCommandCore_PreStepStaminaApplyPlanPc34Compat(&party, &plan));
        assert(plan.staminaCost[0] == 1);
    }
    party.theronStepRules = 0;
    hero->load = 1000;
    assert(DM1_V1_MovementTiming_ComputePartyStepTicksPc34Compat(&party, NULL) == 8);
}

/* Two potions measured in the original: the gain in health is always even, and
 * a mana potion that would pass the maximum does nothing. */
static void potions(void)
{
    static const int health[][3] = { /* maximum, power, gain */
        {900, 100, 226}, {900, 60, 180}, {900, 0, 128}, {904, 0, 130},
        {996, 60, 200}, {500, 100, 126}, {500, 0, 72}, {40, 100, 10}, {40, 0, 6}
    };
    static const int mana[][4] = { /* now, maximum, power, after */
        {20, 50, 40, 30}, {20, 50, 200, 44}, {30, 50, 200, 30}, {45, 50, 200, 45}
    };
    DM1ConsumableChampionPc34 hero;
    DM1ConsumableResultPc34 result;
    for (size_t i = 0; i < sizeof health / sizeof *health; i++) {
        memset(&hero, 0, sizeof hero);
        hero.statisticRules = DM1_CONSUMABLE_STAT_RULES_THERON;
        hero.maximumHealth = (int16_t)health[i][0];
        hero.currentHealth = 3;
        assert(dm1_inventory_consume_potion_pc34(&hero, 14, health[i][1], NULL, 0, &result));
        assert(hero.currentHealth == 3 + health[i][2]);
    }
    for (size_t i = 0; i < sizeof mana / sizeof *mana; i++) {
        memset(&hero, 0, sizeof hero);
        hero.statisticRules = DM1_CONSUMABLE_STAT_RULES_THERON;
        hero.currentMana = (int16_t)mana[i][0];
        hero.maximumMana = (int16_t)mana[i][1];
        assert(dm1_inventory_consume_potion_pc34(&hero, 13, mana[i][2], NULL, 0, &result));
        assert(hero.currentMana == mana[i][3]);
    }
    /* Food: an apple is an apple, a drumstick is not. */
    assert(theron_dm1_food_amount(0, 29) == 500);
    assert(theron_dm1_food_amount(0, 35) == 350);
    assert(theron_dm1_food_amount(2, 35) == 550);
    assert(theron_dm1_food_amount(6, 30) == 600);
    assert(theron_dm1_food_amount(6, 35) == 650);
    assert(theron_dm1_food_amount(3, 29) == 0);
    memset(&hero, 0, sizeof hero);
    hero.food = 200;
    hero.foodAmount = 350;
    assert(dm1_inventory_consume_food_junk_pc34(&hero, 168 + 6, &result));
    assert(hero.food == 550);
}

/* What a hero's own actions do for the defense, as seen in the original: the
 * first row of the menu with an action of defense 5, twice, a parry of 29 on
 * the second row, and the fourth blow, after which the sum is negative. */
static void actionDefense(void)
{
    int word = DM1_TheronActionDefenseBegin_Compat(0, 0);
    assert(word == 0x2400);
    word = DM1_TheronActionDefenseEnd_Compat(word, 5);
    assert(word == 0x23FB);
    word = DM1_TheronActionDefenseEnd_Compat(DM1_TheronActionDefenseBegin_Compat(word, 0), 5);
    assert(word == 0x47F6);
    assert(DM1_TheronActionDefenseEnd_Compat(0x2400, -5) == 0x2305);
    assert(DM1_TheronActionDefenseEnd_Compat(DM1_TheronActionDefenseBegin_Compat(0, 1), 29) == 7);
    assert(DM1_TheronActionDefenseEnd_Compat(DM1_TheronActionDefenseBegin_Compat(0, 1), 36) == 0);
    assert(DM1_TheronActionDefenseBegin_Compat(5, 2) == 5);
    word = DM1_TheronActionDefenseBegin_Compat(0x6C00, 0);
    assert(word == 0x9000 - 0x10000);
    assert(DM1_TheronActionDefenseEnd_Compat(word, 5) == 0);
    assert(DM1_TheronActionDefenseEnd_Compat(word, 0) == word);
}

/* A light spell of 5 steps goes out step by step and leaves the dark as it
 * was; darkness comes back the same way. */
static void lightGoesOut(void)
{
    static struct GameWorld_Compat world;
    static struct TickResult_Compat result;
    for (int power = -5; power <= 5; power += 10) {
        memset(&world, 0, sizeof world);
        assert(F0881_WORLD_InitDefault_Compat(&world, 123));
        world.gameTick = 100;
        assert(F0730_TIMELINE_InitNativePC34_Compat(&world.timeline, 100, 8));
        world.dm1MeleeEdition = DM1_MELEE_EDITION_THERON;
        world.magic.magicalLightAmount = -power;
        memset(&result, 0, sizeof result);
        assert(DM1_PC34_C70CreateLightEvent(&world, power, 50, &result));
        for (unsigned tick = 101; tick <= 180; tick++) {
            int steps = tick < 150 ? 0 : 1 + (int)(tick - 150) / 4;
            if (steps > 5) steps = 5;
            assert(F0724_TIMELINE_Tick_Compat(&world.timeline, 1));
            world.gameTick = tick;
            memset(&result, 0, sizeof result);
            assert(F0887_ORCH_DispatchTimelineEvents_Compat(&world, &result) >= 0);
            assert(world.magic.magicalLightAmount ==
                   (power < 0 ? 5 - steps : steps - 5));
        }
    }
}

/* The altar gives a hero back with the whole of the lowered maximum. */
static void altar(void)
{
    static struct GameWorld_Compat world;
    world.party.championCount = 2;
    world.party.champions[0].present = world.party.champions[1].present = 1;
    world.party.champions[0].hp.current = 10;
    world.party.champions[1].hp.maximum = 900;
    world.dm1MeleeEdition = DM1_MELEE_EDITION_THERON;
    assert(DM1_PC34_C13Revive(&world, 1));
    assert(world.party.champions[1].hp.current == 885);
    assert(world.party.champions[1].hp.maximum == 885);
}

/* The trail of scent, 0xD177-0xD1B5 and 0xD8EF-0xD928. */
static void scents(void)
{
    DM1_V1_NeedsScentListPc34Compat trail;
    memset(&trail, 0, sizeof trail);
    trail.count = 3;
    for (int i = 0; i < 3; i++) {
        trail.entries[i].mapX = (uint16_t)(4 + i);
        trail.entries[i].mapY = 7;
        trail.entries[i].strength = (uint8_t)(20 + 90 * (i == 0));
    }
    /* Never less than 80, and the strengths are counted from the back. */
    assert(DM1_V1_Needs_AddScentStrengthTheronCompat(&trail, 0, 4, 7, 5));
    assert(trail.entries[2].strength == 80 && trail.entries[0].strength == 110);
    assert(DM1_V1_Needs_AddScentStrengthTheronCompat(&trail, 0, 6, 7, 5));
    assert(trail.entries[0].strength == 115);
    /* Only what lies on the heroes' own square fades. */
    trail.entries[1].strength = 2;
    DM1_V1_Needs_DecayScentsTheronCompat(&trail, 0, 5, 7);
    assert(trail.count == 3 && trail.entries[1].strength == 1);
    assert(trail.entries[0].strength == 115 && trail.entries[2].strength == 80);
    DM1_V1_Needs_DecayScentsTheronCompat(&trail, 1, 5, 7);
    assert(trail.entries[1].strength == 1);
    trail.entries[0].strength = 1;
    DM1_V1_Needs_DecayScentsTheronCompat(&trail, 0, 4, 7);
    assert(trail.count == 3 && trail.entries[0].strength == 0);
}

/* 0xA9EF: of two events that are equal in all things, the higher slot goes first. */
static void eventOrder(void)
{
    struct DM1_EventQueue_V1 *queue = calloc(1, sizeof *queue);
    struct DM1_Event_V1 event;
    assert(queue && dm1v1_event_queue_init(queue, 10));
    assert(dm1v1_event_queue_use_theron_order(queue));
    memset(&event, 0, sizeof event);
    event.map_time = DM1_MAP_TIME_MAKE(1, 10);
    event.type = 37;
    event.priority = 5;
    for (int i = 0; i < 3; i++) {
        event.b_mapX = (uint8_t)i;
        assert(dm1v1_event_add(queue, &event) >= 0);
    }
    for (int i = 2; i >= 0; i--) {
        assert(dm1v1_event_extract_first(queue, &event));
        assert(event.b_mapX == i);
    }
    free(queue);
}

/* 0xFA49 and 0x8C6F: how monsters turn and where they look for the heroes. */
static void turns(void)
{
    for (int now = 0; now < 4; now++) for (int want = 0; want < 4; want++) {
        int sideways = 0;
        for (uint32_t seed = 1; seed < 200; seed++) {
            struct DM1ActiveGroup_Compat group;
            struct RngState_Compat rng = {seed};
            memset(&group, 0, sizeof group);
            group.directions = now | 2 << 2;
            assert(DM1_TheronGroupSetCreatureDirection_Compat(
                &group, want, 1, 0, 1, &rng));
            assert((group.directions & 3) == now);
            sideways += (group.directions >> 2 & 3) != want;
            assert((rng.seed != seed) == (((now - want) & 3) == 3));
        }
        /* The turn goes to one of the two sides, by the first one's look. */
        assert(sideways == (((now - want) & 3) == 3 ? 199 : 0));
    }
    for (uint32_t seed = 1; seed < 200; seed++) {
        struct RngState_Compat rng = {seed};
        int first = -1, second = -1;
        assert(DM1_TheronGroupGetDirections_Compat(9, 9, 9, 2, &rng, &first, &second));
        assert(first == 0 && (second == 1 || second == 3));
        /* North-west, as seen from (10,2): the square (2,10) has neither the
         * target (8,1) to its west, so north is answered alone. */
        assert(DM1_TheronGroupGetDirections_Compat(10, 2, 8, 1, &rng, &first, &second));
        assert(first == 0 || first == 3);
    }
}

/* 0xC1D9-0xC1F3: a fireball against a monster that stands fire. */
static void bursts(void)
{
    struct ExplosionInstance_Compat fire;
    struct CellContentDigest_Compat square;
    struct ExplosionTickResult_Compat plain, hard;
    memset(&fire, 0, sizeof fire);
    memset(&square, 0, sizeof square);
    fire.explosionType = C000_EXPLOSION_FIREBALL;
    fire.attack = 90;
    square.destHasCreatureGroup = 1;
    for (uint32_t seed = 1; seed < 200; seed++) {
        struct RngState_Compat one = {seed}, two = {seed};
        assert(F0213_EXPLOSION_ComputeInitialBurst_Compat(&fire, &square, 0, &one, &plain));
        assert(DM1_TheronExplosionComputeInitialBurst_Compat(&fire, &square, 0, &two, &hard));
        assert(plain.outActionGroup.rawAttackValue ==
               hard.outActionGroup.rawAttackValue + 1);
        assert(DM1_TheronExplosionComputeInitialBurst_Compat(&fire, &square, 15, &two, &hard));
        assert(!hard.emittedCombatActionGroupCount);
    }
}

int main(void)
{
    struct GameWorld_Compat *world;
    struct DungeonThings_Compat things;
    generators();
    scents();
    eventOrder();
    turns();
    bursts();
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

    /* 0x52CA and 0xD73B: what a tired or wounded hero can carry, and the strength
     * of a tired one's hand; strength, stamina, most stamina, wounds, kilograms. */
    {
        static const int loads[][5] = {
            {52, 889, 1780, 0, 30}, {52, 700, 1780, 0, 32}, {52, 120, 1780, 0, 30},
            {77, 575, 1780, 8, 33}, {120, 650, 1780, 16, 42}, {150, 31, 1780, 32, 59},
            {99, 1, 1780, 1, 40}, {200, 800, 1780, 48, 66}, {52, 400, 1780, 0, 30},
            {70, 1300, 2750, 63, 27}, {70, 2750, 2750, 0, 66}, {60, 2000, 2000, 3, 51}};
        static const int hands[][3] = {
            {29, 1000, 29}, {29, 999, 27}, {29, 700, 23}, {29, 333, 18}, {29, 50, 14},
            {79, 1000, 79}, {79, 999, 77}, {79, 700, 66}, {79, 333, 51}, {79, 50, 40}};
        for (size_t i = 0; i < sizeof loads / sizeof *loads; i++) {
            struct ChampionState_Compat hero;
            memset(&hero, 0, sizeof hero);
            hero.attributes[CHAMPION_ATTR_STRENGTH] = (unsigned char)loads[i][0];
            hero.stamina.current = (unsigned short)loads[i][1];
            hero.stamina.maximum = (unsigned short)loads[i][2];
            hero.wounds = (unsigned short)loads[i][3];
            assert(F0309_CHAMPION_GetMaximumLoadForSource_Compat(
                       &hero, -1, DM1_F0306_ORDER_THERON) == 10 * loads[i][4]);
        }
        for (size_t i = 0; i < sizeof hands / sizeof *hands; i++)
            assert(F0306_CHAMPION_GetStaminaAdjustedValueForSource_Compat(
                       hands[i][1], 1000, hands[i][0], DM1_F0306_ORDER_THERON) == hands[i][2]);
    }

    world = calloc(1, sizeof *world);
    assert(world);
    attackClock(world);
    loadedSteps();
    potions();
    lightGoesOut();
    altar();
    actionDefense();
    memset(&things, 0, sizeof things);
    world->things = &things;
    world->dm1MeleeEdition = DM1_MELEE_EDITION_THERON;
    /* 0x548B: a sharp blow finds 64 more armour and vitality never helps. */
    for (int vitality = 0; vitality < 256; vitality += 51) {
        struct CombatantChampionSnapshot_Compat hero;
        struct RngState_Compat rng = {7};
        int blunt = 0, sharp = 0;
        memset(&hero, 0, sizeof hero);
        hero.theronRules = 1;
        hero.statisticVitality = vitality;
        assert(F0733b_COMBAT_GetChampionWoundDefenseRng_Compat(&hero, 3, 0, &rng, &blunt, NULL));
        assert(F0733b_COMBAT_GetChampionWoundDefenseRng_Compat(&hero, 3, 1, &rng, &sharp, NULL));
        assert(blunt == 0 && sharp == 64);
    }
    for (int magic = 0; magic < 16; magic++) {
        struct DungeonViewLight_Compat light;
        world->magic.magicalLightAmount = magic;
        assert(F0890b_ORCH_ComputeDungeonViewLight_Compat(world, &light));
        assert(light.paletteIndex == palettes[magic]);
    }
    free(world);

    assert(sees(5, 0, 5, 0) == 5 && !sees(5, 0, 6, 0));
    assert(sees(5, 5, 3, 0) == 3 && !sees(5, 5, 4, 0));
    assert(sees(2, 5, 1, 0) == 1 && !sees(2, 5, 2, 0));
    assert(!sees(1, 5, 1, 0));            /* the range wraps to nothing */
    assert(!sees(5, 0, 1, 1) && sees(5, 0, 1, 1) == 0);
    for (uint32_t seed = 1; seed < 50; seed++) {
        assert(!smells(8, 23, seed));     /* needs 27 with at most 3 added */
        assert(smells(8, 27, seed));
    }
    walks();
    levels();
    lightning();
    puts("PASS theron_dm1_rules");
    return 0;
}
