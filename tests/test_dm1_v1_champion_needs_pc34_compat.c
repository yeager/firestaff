#include "dm1_v1_champion_needs_pc34_compat.h"

#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include "memory_champion_lifecycle_pc34_compat.h"
#include "memory_tick_orchestrator_pc34_compat.h"
#include <string.h>

static void test_constants(void)
{
    assert(DM1_NEEDS_MAX_CHAMPIONS == 4);
    assert(DM1_NEEDS_FOOD_MIN == -1024);
    assert(DM1_NEEDS_FOOD_MAX == 2048);
    assert(DM1_NEEDS_WATER_MIN == -1024);
    assert(DM1_NEEDS_WATER_MAX == 2048);
    assert(DM1_NEEDS_STARVATION_THRESH == -512);
    assert(DM1_NEEDS_MAX_HEALTH == 999);
    assert(DM1_NEEDS_MAX_STAMINA == 9999);
    assert(DM1_NEEDS_MAX_MANA == 900);
}

static void test_bar_colors(void)
{
    assert(DM1_V1_NEEDS_BAR_COLOR_BLACK == 0);
    assert(DM1_V1_NEEDS_BAR_COLOR_RED == 8);
    assert(DM1_V1_NEEDS_BAR_COLOR_YELLOW == 11);
}

static void test_scent_constants(void)
{
    assert(DM1_V1_NEEDS_SCENT_CAPACITY == 24);
    assert(DM1_V1_NEEDS_SCENT_MERGE_CYCLES_PC34 == 0x8000u);
}

static void test_champion_needs_struct(void)
{
    DM1_ChampionNeeds n;
    memset(&n, 0, sizeof(n));
    assert(n.current_health == 0);
    assert(n.food == 0);
    assert(n.water == 0);
    assert(n.alive == 0);
}

static void test_tick_context_struct(void)
{
    DM1_NeedsTickContext ctx;
    memset(&ctx, 0, sizeof(ctx));
    assert(ctx.game_time == 0);
    assert(ctx.party_is_resting == 0);
}

static void test_tick_result_struct(void)
{
    DM1_NeedsTickResult r;
    memset(&r, 0, sizeof(r));
    assert(r.stamina_delta == 0);
    assert(r.health_delta == 0);
    assert(r.starvation_damage == 0);
}

static void test_scent_list_init(void)
{
    DM1_V1_NeedsScentListPc34Compat scents;
    memset(&scents, 0, sizeof(scents));
    assert(scents.count == 0);
    assert(scents.firstScentIndex == 0);
}

static void test_get_scent_ordinal_empty(void)
{
    DM1_V1_NeedsScentListPc34Compat scents;
    memset(&scents, 0, sizeof(scents));
    int ord = DM1_V1_Needs_GetScentOrdinalPc34Compat(&scents, 0, 5, 5);
    (void)ord;
    assert(ord == 0);
}

static void test_bar_width(void)
{
    int w = DM1_V1_Needs_BarWidthPc34Compat(50, 25);
    (void)w;
    assert(w >= 0 && w <= 25);
}

static void test_bar_color(void)
{
    int c = DM1_V1_Needs_BarColorPc34Compat(100, 7);
    (void)c;
    assert(c >= 0);
}

static void test_stamina_amount(void)
{
    int amt = dm1_needs_compute_stamina_amount(100);
    (void)amt;
    assert(amt >= 0);
}

static void test_bar_render_command(void)
{
    DM1_V1_NeedsBarRenderCommandPc34Compat cmd;
    memset(&cmd, 0, sizeof(cmd));
    int r = DM1_V1_Needs_BuildBarRenderCommandPc34Compat(
        10, 20, 25, 3, 1, 50, 7, &cmd);
    (void)r;
    assert(r == 1 || r == 0);
}

/* Keep these source-contract checks active in release builds too. */
#define NEEDS_CHECK(condition) do { if (!(condition)) { \
    fprintf(stderr, "FAIL source needs line %d: %s\n", __LINE__, #condition); \
    exit(1); } } while (0)

static void test_source_cadence_pass_counts(void)
{
    int counts[3][2] = {{0}};
    for (uint32_t t = 1; t <= 1024; ++t) {
        for (int policy = 0; policy < 3; ++policy) {
            for (int rest = 0; rest < 2; ++rest) {
                int n = DM1_V1_Needs_TimeEffectsPassCountForSource(
                    t, rest, (DM1_NeedsEditionPolicy)policy);
                counts[policy][rest] += n;
                if (n) NEEDS_CHECK((t & (rest && policy != 1 ? 15u : 63u)) == 0);
            }
        }
    }
    NEEDS_CHECK(counts[0][0] == 16 && counts[0][1] == 64);
    NEEDS_CHECK(counts[1][0] == 16 && counts[1][1] == 16);
    NEEDS_CHECK(counts[2][0] == 16 && counts[2][1] == 128);
    NEEDS_CHECK(DM1_V1_Needs_TimeEffectsPassCountForSource(15, 1, DM1_NEEDS_EDITION_IIGS_G20_G21) == 0);
    NEEDS_CHECK(DM1_V1_Needs_TimeEffectsPassCountForSource(16, 1, DM1_NEEDS_EDITION_IIGS_G20_G21) == 2);
    NEEDS_CHECK(DM1_V1_Needs_TimeEffectsPassCountForSource(16, 1, DM1_NEEDS_EDITION_EARLY_ATARI) == 0);
    NEEDS_CHECK(DM1_V1_Needs_TimeEffectsPassCountForSource(64, 1, DM1_NEEDS_EDITION_EARLY_ATARI) == 1);
    NEEDS_CHECK(DM1_V1_Needs_TimeEffectsPassCountForSource(65552u, 1, DM1_NEEDS_EDITION_LATER) == 1);
}

static DM1_ChampionNeeds source_needs(void)
{
    DM1_ChampionNeeds n;
    memset(&n, 0, sizeof(n));
    n.alive = 1;
    n.current_health = n.max_health = 256;
    n.current_stamina = n.max_stamina = 1000;
    n.current_mana = 0; n.max_mana = 127;
    n.food = n.water = -1; /* fed recovery disabled, not starving */
    n.wisdom_current = n.vitality_current = 45;
    n.priest_skill_level = 4; n.wizard_skill_level = 3;
    return n;
}

static void test_early_source_mana_stamina_and_health(void)
{
    DM1_ChampionNeeds n = source_needs();
    DM1_NeedsTickContext ctx = {512, 512, 1};
    DM1_NeedsTickResult early, later;
    /* CHAMPION.C:2336-2351: early gain2 costs9; later resting gain7 costs63. */
    dm1_needs_apply_time_effects_with_policy(&n, &ctx, &early, DM1_NEEDS_EDITION_EARLY_ATARI);
    dm1_needs_apply_time_effects(&n, &ctx, &later);
    NEEDS_CHECK(early.mana_delta == 2 && early.stamina_delta == -9);
    NEEDS_CHECK(later.mana_delta == 7 && later.stamina_delta == -63);
    NEEDS_CHECK(early.food_after == -9 && early.water_after == -5);
    n.current_mana = n.max_mana;
    n.current_health = 128; n.has_ekkhard_cross = 1;
    dm1_needs_apply_time_effects_with_policy(&n, &ctx, &early, DM1_NEEDS_EDITION_EARLY_ATARI);
    dm1_needs_apply_time_effects(&n, &ctx, &later);
    /* F0331:2419-2441: (3 + max(1,3/2)) +1 versus (3*2)+(6/2)+1. */
    NEEDS_CHECK(early.health_delta == 5 && later.health_delta == 10);
    n.current_mana = 150;
    dm1_needs_apply_time_effects_with_policy(&n, &ctx, &early, DM1_NEEDS_EDITION_EARLY_ATARI);
    NEEDS_CHECK(early.mana_delta == -1);

    n = source_needs(); n.current_mana = n.max_mana;
    n.max_stamina = 1024; n.current_stamina = 512;
    n.food = n.water = 1000;
    dm1_needs_apply_time_effects_with_policy(&n, &ctx, &early, DM1_NEEDS_EDITION_EARLY_ATARI);
    dm1_needs_apply_time_effects(&n, &ctx, &later);
    NEEDS_CHECK(early.stamina_delta == 32 && later.stamina_delta == 48);
    ctx.party_is_resting = 0; ctx.last_movement_time = 0; ctx.game_time = 96;
    dm1_needs_apply_time_effects_with_policy(&n, &ctx, &early, DM1_NEEDS_EDITION_EARLY_ATARI);
    dm1_needs_apply_time_effects(&n, &ctx, &later);
    NEEDS_CHECK(early.stamina_delta == 24 && later.stamina_delta == 32);
    ctx.game_time = 320;
    dm1_needs_apply_time_effects_with_policy(&n, &ctx, &early, DM1_NEEDS_EDITION_EARLY_ATARI);
    dm1_needs_apply_time_effects(&n, &ctx, &later);
    NEEDS_CHECK(early.stamina_delta == 32 && later.stamina_delta == 40);
}

static void test_early_source_statistic_drift(void)
{
    struct ChampionLifecycleState_Compat early, later;
    memset(&early, 0, sizeof(early));
    early.statistics[LIFECYCLE_STAT_LUCK][LIFECYCLE_STAT_CURRENT] = 80;
    early.statistics[LIFECYCLE_STAT_LUCK][LIFECYCLE_STAT_MAXIMUM] = 20;
    later = early;
    NEEDS_CHECK(!F0846_LIFECYCLE_ApplyStatDriftForSource_Compat(&early, 64, 1, 1));
    NEEDS_CHECK(early.statistics[LIFECYCLE_STAT_LUCK][LIFECYCLE_STAT_CURRENT] == 80);
    NEEDS_CHECK(F0846_LIFECYCLE_ApplyStatDrift_Compat(&later, 64, 1));
    NEEDS_CHECK(later.statistics[LIFECYCLE_STAT_LUCK][LIFECYCLE_STAT_CURRENT] == 76);
    NEEDS_CHECK(F0846_LIFECYCLE_ApplyStatDriftForSource_Compat(&early, 256, 1, 1));
    NEEDS_CHECK(early.statistics[LIFECYCLE_STAT_LUCK][LIFECYCLE_STAT_CURRENT] == 79);
}

static void test_damage_facing_source_producer_and_consumer(void)
{
    struct PartyState_Compat party;
    memset(&party, 0, sizeof(party));
    party.championCount = 3; party.activeChampionIndex = 0;
    for (int i = 0; i < 3; ++i) {
        F0600_CHAMPION_InitEmpty_Compat(&party.champions[i]);
        party.champions[i].present = 1; party.champions[i].hp.current = 10;
    }
    struct ChampionState_Compat *c = &party.champions[2];
    NEEDS_CHECK(DM1_CHAMPION_RecordDamageFacing_Compat(c, 0, 1));
    NEEDS_CHECK(c->maximumDamageReceived == 1 && c->directionMaximumDamageReceived == 3);
    NEEDS_CHECK(DM1_CHAMPION_RecordDamageFacing_Compat(c, 4, 0));
    NEEDS_CHECK(c->maximumDamageReceived == 5 && c->directionMaximumDamageReceived == 2);
    NEEDS_CHECK(!DM1_CHAMPION_RecordDamageFacing_Compat(c, 4, 2));
    NEEDS_CHECK(!DM1_CHAMPION_RecordDamageFacing_Compat(c, 1, 3));
    NEEDS_CHECK(c->maximumDamageReceived == 5 && c->directionMaximumDamageReceived == 2);
    /* GROUP compares int256 > byte5 BEFORE the uchar store truncates it. */
    NEEDS_CHECK(DM1_CHAMPION_RecordDamageFacing_Compat(c, 255, 1));
    NEEDS_CHECK(c->maximumDamageReceived == 0 && c->directionMaximumDamageReceived == 3);
    NEEDS_CHECK(DM1_CHAMPION_RecordDamageFacing_Compat(c, 6, 3));
    for (int i = 0; i < 2; ++i) {
        party.champions[i].maximumDamageReceived = 1;
        party.champions[i].directionMaximumDamageReceived = 2;
    }
    NEEDS_CHECK(!DM1_CHAMPION_RefreshDamageFacing_Compat(&party, 2, 1, 0));
    NEEDS_CHECK(c->maximumDamageReceived == 7);
    NEEDS_CHECK(!DM1_CHAMPION_RefreshDamageFacing_Compat(&party, 2, 0, 1));
    NEEDS_CHECK(c->maximumDamageReceived == 7);
    NEEDS_CHECK(DM1_CHAMPION_RefreshDamageFacing_Compat(&party, 2, 0, 0) == 1);
    NEEDS_CHECK(party.champions[0].direction == 0 && party.champions[1].direction == 0);
    NEEDS_CHECK(c->direction == 1);
    for (int i = 0; i < 3; ++i) NEEDS_CHECK(party.champions[i].maximumDamageReceived == 0);
}

static void test_passive_direction_source_quiet_boundary(void)
{
    struct ChampionState_Compat c;
    F0600_CHAMPION_InitEmpty_Compat(&c);
    c.present = 1; c.hp.current = 10; c.direction = 1; c.maximumDamageReceived = 9;
    NEEDS_CHECK(!DM1_CHAMPION_ResetQuietDirection_Compat(&c, 0, 0, 128, 68));
    NEEDS_CHECK(c.direction == 1 && c.maximumDamageReceived == 9);
    NEEDS_CHECK(!DM1_CHAMPION_ResetQuietDirection_Compat(&c, 0, 1, 128, 67));
    NEEDS_CHECK(DM1_CHAMPION_ResetQuietDirection_Compat(&c, 0, 0, 128, 67));
    NEEDS_CHECK(c.direction == 0 && c.maximumDamageReceived == 0);
    c.direction = 1; c.hp.current = 0;
    NEEDS_CHECK(!DM1_CHAMPION_ResetQuietDirection_Compat(&c, 0, 0, 128, 67));
    c.hp.current = 10;
    /* Preserve signed -200 as uint32 source bits in the unsigned comparison. */
    NEEDS_CHECK(!DM1_CHAMPION_ResetQuietDirection_Compat(&c, 0, 0, 64, UINT32_MAX - 199u));
}

static void test_damage_facing_serialization_and_world_hash(void)
{
    struct GameWorld_Compat world;
    struct ChampionState_Compat decoded;
    unsigned char bytes[CHAMPION_SERIALIZED_SIZE];
    uint32_t zeroHash, maxHash, directionHash;
    memset(&world, 0, sizeof(world));
    for (int i = 0; i < CHAMPION_MAX_PARTY; ++i)
        F0600_CHAMPION_InitEmpty_Compat(&world.party.champions[i]);
    world.party.championCount = 1;
    struct ChampionState_Compat *c = &world.party.champions[0];
    c->present = 1; c->hp.current = 10;
    NEEDS_CHECK(F0891_ORCH_WorldHash_Compat(&world, &zeroHash));
    c->maximumDamageReceived = 17;
    NEEDS_CHECK(F0891_ORCH_WorldHash_Compat(&world, &maxHash));
    NEEDS_CHECK(zeroHash != maxHash);
    c->directionMaximumDamageReceived = 2;
    NEEDS_CHECK(F0891_ORCH_WorldHash_Compat(&world, &directionHash));
    NEEDS_CHECK(maxHash != directionHash);
    NEEDS_CHECK(F0602_CHAMPION_Serialize_Compat(c, bytes, sizeof(bytes)) == CHAMPION_SERIALIZED_SIZE);
    NEEDS_CHECK(bytes[238] == 2 && bytes[239] == 17);
    NEEDS_CHECK(F0603_CHAMPION_Deserialize_Compat(&decoded, bytes, sizeof(bytes)) == CHAMPION_SERIALIZED_SIZE);
    NEEDS_CHECK(decoded.directionMaximumDamageReceived == 2 && decoded.maximumDamageReceived == 17);
    bytes[238] = bytes[239] = 0; /* documented older-writer reserved values */
    NEEDS_CHECK(F0603_CHAMPION_Deserialize_Compat(&decoded, bytes, CHAMPION_SERIALIZED_V1_SIZE) == CHAMPION_SERIALIZED_V1_SIZE);
    NEEDS_CHECK(decoded.directionMaximumDamageReceived == 0 && decoded.maximumDamageReceived == 0);
    bytes[238] = 4;
    NEEDS_CHECK(F0603_CHAMPION_Deserialize_Compat(&decoded, bytes, sizeof(bytes)) == -1);
    c->directionMaximumDamageReceived = 4;
    NEEDS_CHECK(F0602_CHAMPION_Serialize_Compat(c, bytes, sizeof(bytes)) == -1);
}

int main(void)
{
    test_damage_facing_source_producer_and_consumer();
    test_passive_direction_source_quiet_boundary();
    test_damage_facing_serialization_and_world_hash();
    test_source_cadence_pass_counts();
    test_early_source_mana_stamina_and_health();
    test_early_source_statistic_drift();
    test_constants();
    test_bar_colors();
    test_scent_constants();
    test_champion_needs_struct();
    test_tick_context_struct();
    test_tick_result_struct();
    test_scent_list_init();
    test_get_scent_ordinal_empty();
    test_bar_width();
    test_bar_color();
    test_stamina_amount();
    test_bar_render_command();

    puts("ok: DM1 champion needs (Q-DM1-07) 18 tests passed");
    return 0;
}
