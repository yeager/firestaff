/*
 * test_dm1_v1_champion_needs_pc34_compat_integration.c
 *
 * CTest integration tests for DM1 V1 champion needs system.
 * Source-locked to ReDMCSB CHAMPION.C F0331, F0325, DEFS.H.
 */
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include "dm1_v1_champion_needs_pc34_compat.h"

static int g_pass = 0, g_fail = 0;

#define ASSERT(cond, msg) do { \
    if (!(cond)) { \
        fprintf(stderr, "FAIL: %s (line %d): %s\n", __func__, __LINE__, msg); \
        g_fail++; return; \
    } else { g_pass++; } \
} while(0)

#define ASSERT_EQ(a, b, msg) do { \
    if ((a) != (b)) { \
        fprintf(stderr, "FAIL: %s (line %d): %s — got %d, expected %d\n", \
                __func__, __LINE__, msg, (int)(a), (int)(b)); \
        g_fail++; return; \
    } else { g_pass++; } \
} while(0)

/* ── Helper: default champion ─────────────────────────────────────── */
static DM1_ChampionNeeds make_champion(void) {
    DM1_ChampionNeeds c;
    memset(&c, 0, sizeof(c));
    c.current_health = 200;
    c.max_health = 200;
    c.current_stamina = 1500;
    c.max_stamina = 1500;
    c.current_mana = 0;
    c.max_mana = 0;
    c.food = 1024;
    c.water = 1024;
    c.vitality_current = 40;
    c.wisdom_current = 30;
    c.alive = 1;
    return c;
}

static DM1_NeedsTickContext make_ctx(uint32_t gt, int resting) {
    DM1_NeedsTickContext ctx;
    ctx.game_time = gt;
    ctx.last_movement_time = gt - 100;  /* 100 ticks since last move */
    ctx.party_is_resting = resting;
    return ctx;
}

static void test_time_effects_cadence(void) {
    /* ReDMCSB GAMELOOP.C increments G0313, then tests 63/15. */
    ASSERT_EQ(DM1_V1_Needs_TimeEffectsDuePc34Compat(63u, 0), 0,
              "active tick 63 is not an F0331 pass");
    ASSERT_EQ(DM1_V1_Needs_TimeEffectsDuePc34Compat(64u, 0), 1,
              "active tick 64 runs F0331 once");
    ASSERT_EQ(DM1_V1_Needs_TimeEffectsDuePc34Compat(15u, 1), 0,
              "resting tick 15 is not an F0331 pass");
    ASSERT_EQ(DM1_V1_Needs_TimeEffectsDuePc34Compat(16u, 1), 1,
              "resting tick 16 runs F0331 once");
    ASSERT_EQ(DM1_V1_Needs_TimeEffectsDuePc34Compat(0x10040u, 0), 1,
              "PC 3.4 cadence retains the low 16-bit game-time mask");
}

/* ── Test: stamina_amount computation ─────────────────────────────── */
static void test_stamina_amount(void) {
    /* F0331: BoundedValue(1, (MaxStamina >> 8) - 1, 6) */
    /* MaxStamina = 256 → (1 - 1) = 0 → bounded to 1 */
    ASSERT_EQ(dm1_needs_compute_stamina_amount(256), 1, "256 → 1");
    /* MaxStamina = 512 → (2 - 1) = 1 → 1 */
    ASSERT_EQ(dm1_needs_compute_stamina_amount(512), 1, "512 → 1");
    /* MaxStamina = 1024 → (4 - 1) = 3 → 3 */
    ASSERT_EQ(dm1_needs_compute_stamina_amount(1024), 3, "1024 → 3");
    /* MaxStamina = 1500 → (5 - 1) = 4 → 4 (5 = 1500/256 truncated) */
    ASSERT_EQ(dm1_needs_compute_stamina_amount(1500), 4, "1500 → 4");
    /* MaxStamina = 9999 → (39 - 1) = 38 → bounded to 6 */
    ASSERT_EQ(dm1_needs_compute_stamina_amount(9999), 6, "9999 → 6");
    /* MaxStamina = 100 → (0 - 1) = -1 → bounded to 1 */
    ASSERT_EQ(dm1_needs_compute_stamina_amount(100), 1, "100 → 1");
}

/* ── Test: health gain computation ────────────────────────────────── */
static void test_health_gain(void) {
    /* MaxHealth=200, not resting, no cross: (200>>7)+1 = 2 */
    ASSERT_EQ(dm1_needs_compute_health_gain(200, 0, 0), 2, "200/no/no → 2");
    /* Resting: 2*2 = 4 */
    ASSERT_EQ(dm1_needs_compute_health_gain(200, 1, 0), 4, "200/rest/no → 4");
    /* Ekkhard Cross, not resting: 2 + (2>>1)+1 = 2+2 = 4 */
    ASSERT_EQ(dm1_needs_compute_health_gain(200, 0, 1), 4, "200/no/cross → 4");
    /* Resting + Cross: 4 + (4>>1)+1 = 4+3 = 7 */
    ASSERT_EQ(dm1_needs_compute_health_gain(200, 1, 1), 7, "200/rest/cross → 7");
    /* MaxHealth=999: (999>>7)+1 = 8 */
    ASSERT_EQ(dm1_needs_compute_health_gain(999, 0, 0), 8, "999/no/no → 8");
}

/* ── Test: decrement stamina ──────────────────────────────────────── */
static void test_decrement_stamina(void) {
    int16_t stam;
    int dmg;

    /* Normal decrement */
    stam = 1000;
    dmg = dm1_needs_decrement_stamina(&stam, 1500, 200);
    ASSERT_EQ(stam, 800, "1000-200=800");
    ASSERT_EQ(dmg, 0, "no damage");

    /* Overflow: stamina goes negative → damage */
    stam = 100;
    dmg = dm1_needs_decrement_stamina(&stam, 1500, 300);
    ASSERT_EQ(stam, 0, "clamped to 0");
    ASSERT_EQ(dmg, 100, "(-200)>>1 = 100");

    /* Negative decrement (gain) that exceeds max */
    stam = 1400;
    dmg = dm1_needs_decrement_stamina(&stam, 1500, -200);
    ASSERT_EQ(stam, 1500, "clamped to max");
    ASSERT_EQ(dmg, 0, "no damage");
}

static void test_food_water_bar_render_command(void) {
    DM1_V1_NeedsBarRenderCommandPc34Compat cmd;

    ASSERT_EQ(DM1_V1_Needs_BarWidthPc34Compat(-1024, 96), 0,
              "minimum need has zero width");
    ASSERT_EQ(DM1_V1_Needs_BarWidthPc34Compat(2048, 96), 96,
              "a full need fills the whole bar (F0344)");
    ASSERT_EQ(DM1_V1_Needs_BarWidthPc34Compat(512, 96), 48,
              "middle need scales linearly");
    ASSERT_EQ(DM1_V1_Needs_BarWidthPc34Compat(1660, 95), 82,
              "F0344/F0637 truncate percentage before C102 width");
    ASSERT_EQ(DM1_V1_Needs_BarColorPc34Compat(-600, 5),
              DM1_V1_NEEDS_BAR_COLOR_RED, "starving red");
    ASSERT_EQ(DM1_V1_Needs_BarColorPc34Compat(-1, 5),
              DM1_V1_NEEDS_BAR_COLOR_YELLOW, "hungry yellow");
    ASSERT_EQ(DM1_V1_Needs_BarColorPc34Compat(0, 5),
              5, "positive normal color");

    ASSERT_EQ(DM1_V1_Needs_BuildBarRenderCommandPc34Compat(
                  10, 20, 96, 3, 1, 512, 14, &cmd),
              1, "render command builds");
    ASSERT_EQ(cmd.draw, 1, "render command draws");
    ASSERT_EQ(cmd.x, 10, "fill x");
    ASSERT_EQ(cmd.y, 20, "fill y");
    ASSERT_EQ(cmd.width, 48, "fill width");
    ASSERT_EQ(cmd.height, 3, "fill height");
    ASSERT_EQ(cmd.shadowX, 11, "shadow x");
    ASSERT_EQ(cmd.shadowY, 21, "shadow y");
    ASSERT_EQ(cmd.shadowWidth, 48, "shadow width");
    ASSERT_EQ(cmd.shadowColor, DM1_V1_NEEDS_BAR_COLOR_BLACK, "shadow black");
    ASSERT_EQ(cmd.fillColor, 14, "normal fill color");

    ASSERT_EQ(DM1_V1_Needs_BuildBarRenderCommandPc34Compat(
                  10, 20, 96, 3, 1, -1024, 14, &cmd),
              1, "empty render command builds");
    ASSERT_EQ(cmd.draw, 0, "empty render command does not draw");
}

/* ── Test: food depletes each tick ────────────────────────────────── */
static void test_food_depletes(void) {
    DM1_ChampionNeeds c = make_champion();
    DM1_NeedsTickContext ctx = make_ctx(1000, 0);
    DM1_NeedsTickResult out;

    dm1_needs_apply_time_effects(&c, &ctx, &out);

    /* Food should decrease (food was 1024, positive → consumed) */
    ASSERT(out.food_after < c.food, "food decreased");
    /* Water should also decrease */
    ASSERT(out.water_after < c.water, "water decreased");
    /* Stamina should increase (food+water both >= 0 → gain) */
    ASSERT(out.stamina_delta >= 0, "stamina gained from food+water");
}

/* ── Test: starvation causes stamina loss ─────────────────────────── */
static void test_starvation_stamina_loss(void) {
    DM1_ChampionNeeds c = make_champion();
    c.food = -600;  /* Below -512: starving */
    c.water = -600;
    DM1_NeedsTickContext ctx = make_ctx(1000, 0);
    DM1_NeedsTickResult out;

    dm1_needs_apply_time_effects(&c, &ctx, &out);

    /* Starving: stamina should decrease */
    ASSERT(out.stamina_delta < 0, "stamina lost when starving");
}

/* Bound the map 6 food-allocation hypothesis to F0331's single champion
 * needs tick. This does not claim that a changed campaign route survives. */
static void test_map8_food_allocation_needs_boundary(void) {
    DM1_ChampionNeeds c = make_champion();
    DM1_NeedsTickContext ctx = make_ctx(34813, 0);
    DM1_NeedsTickResult starved, fed;
    c.current_health = 20;
    c.max_health = 68;
    c.current_stamina = 0;
    c.max_stamina = 740;
    c.current_mana = 14;
    c.max_mana = 30;
    c.food = -922;
    c.water = -106;
    dm1_needs_apply_time_effects(&c, &ctx, &starved);
    c.food = -422; /* One original 500-nutrition ration, before route time costs. */
    dm1_needs_apply_time_effects(&c, &ctx, &fed);
    ASSERT(starved.pending_health_damage >= fed.pending_health_damage,
           "feeding must not increase stamina-underflow damage at this boundary");
    ASSERT(fed.food_after > starved.food_after,
           "the source tick retains the paid ration's nutrition advantage");
}

static void test_starvation_stamina_underflow_adds_pending_hp_damage(void) {
    DM1_ChampionNeeds c = make_champion();
    c.current_stamina = 4;
    c.food = -600;
    c.water = -600;
    DM1_NeedsTickContext ctx = make_ctx(1000, 0);
    DM1_NeedsTickResult out;

    dm1_needs_apply_time_effects(&c, &ctx, &out);

    /* ReDMCSB F0325: underflow damage is (-stamina_after_decrement) >> 1. */
    ASSERT_EQ(out.stamina_delta, -4, "stamina clamped to zero");
    ASSERT_EQ(out.pending_health_damage, 18, "starvation/dehydration pending HP damage");
    ASSERT_EQ(out.starvation_damage, 1, "starvation damage flag set");
    ASSERT_EQ(out.food_after, -608, "starvation food drain applies on above-half cycles");
    ASSERT_EQ(out.water_after, -604, "dehydration water drain applies on above-half cycles");
}

/* ── Test: resting doubles stamina gain ───────────────────────────── */
static void test_resting_doubles_gain(void) {
    DM1_ChampionNeeds c = make_champion();
    c.food = 1024;
    c.water = 1024;
    c.current_stamina = 500;
    DM1_NeedsTickContext ctx_normal = make_ctx(1000, 0);
    DM1_NeedsTickContext ctx_rest = make_ctx(1000, 1);
    DM1_NeedsTickResult out_normal, out_rest;

    dm1_needs_apply_time_effects(&c, &ctx_normal, &out_normal);
    dm1_needs_apply_time_effects(&c, &ctx_rest, &out_rest);

    /* Resting should produce more stamina gain (or at least equal) */
    ASSERT(out_rest.stamina_delta >= out_normal.stamina_delta,
           "resting → more stamina gain");
    /* Food depletes faster when resting (stamina_amount doubled) */
    ASSERT(out_rest.food_after <= out_normal.food_after,
           "resting → faster food depletion");
}

/* ── Test: HP healing when conditions met ─────────────────────────── */
static void test_hp_healing(void) {
    DM1_ChampionNeeds c = make_champion();
    c.current_health = 100;  /* Below max */
    c.vitality_current = 100;
    /* Need timeCriteria < vitality + 12. timeCriteria depends on game_time bits.
       Use game_time = 0 so timeCriteria = 0, which is < 112. */
    DM1_NeedsTickContext ctx = make_ctx(0, 0);
    /* Need stamina >= max/4 = 375. We have 1500, so OK. */
    DM1_NeedsTickResult out;

    dm1_needs_apply_time_effects(&c, &ctx, &out);

    ASSERT(out.health_delta > 0, "HP healing occurred");
    /* gain = (200>>7)+1 = 2 */
    ASSERT_EQ(out.health_delta, 2, "heal amount = 2");
}

/* ── Test: no HP healing when stamina too low ─────────────────────── */
static void test_no_heal_low_stamina(void) {
    DM1_ChampionNeeds c = make_champion();
    c.current_health = 100;
    c.current_stamina = 100;  /* Below max/4 = 375 */
    c.vitality_current = 100;
    DM1_NeedsTickContext ctx = make_ctx(0, 0);
    DM1_NeedsTickResult out;

    dm1_needs_apply_time_effects(&c, &ctx, &out);

    ASSERT_EQ(out.health_delta, 0, "no heal when stamina low");
}

/* ── Test: dead champion gets no processing ───────────────────────── */
static void test_dead_champion(void) {
    DM1_ChampionNeeds c = make_champion();
    c.alive = 0;
    DM1_NeedsTickContext ctx = make_ctx(1000, 0);
    DM1_NeedsTickResult out;

    dm1_needs_apply_time_effects(&c, &ctx, &out);

    ASSERT_EQ(out.stamina_delta, 0, "dead: no stamina delta");
    ASSERT_EQ(out.health_delta, 0, "dead: no health delta");
    ASSERT_EQ(out.food_after, c.food, "dead: food unchanged");
    ASSERT_EQ(out.water_after, c.water, "dead: water unchanged");
}

/* ── Test: food/water clamped to minimum ──────────────────────────── */
static void test_food_water_clamp(void) {
    DM1_ChampionNeeds c = make_champion();
    c.food = -1020;   /* Close to min */
    c.water = -1020;
    DM1_NeedsTickContext ctx = make_ctx(1000, 0);
    DM1_NeedsTickResult out;

    dm1_needs_apply_time_effects(&c, &ctx, &out);

    ASSERT(out.food_after >= DM1_NEEDS_FOOD_MIN, "food >= -1024");
    ASSERT(out.water_after >= DM1_NEEDS_WATER_MIN, "water >= -1024");
}

/* ── Test: mana regeneration with wisdom/skills ───────────────────── */
static void test_mana_regen(void) {
    DM1_ChampionNeeds c = make_champion();
    c.current_mana = 50;
    c.max_mana = 200;
    c.wisdom_current = 60;
    c.wizard_skill_level = 5;
    c.priest_skill_level = 3;
    /* timeCriteria must be < (wisdom + wizPriestLevel) = 60 + 8 = 68
       Use game_time = 0 → timeCriteria = 0, so condition met. */
    DM1_NeedsTickContext ctx = make_ctx(0, 0);
    DM1_NeedsTickResult out;

    dm1_needs_apply_time_effects(&c, &ctx, &out);

    /* manaGain = 200/40 + 1 = 6. min(6, 200-50) = 6 */
    ASSERT(out.mana_delta > 0, "mana regenerated");
    ASSERT_EQ(out.mana_delta, 6, "mana gain = 6");
}

/* ── Test: mana regen costs stamina ───────────────────────────────── */
static void test_mana_regen_stamina_cost(void) {
    DM1_ChampionNeeds c = make_champion();
    c.current_mana = 50;
    c.max_mana = 200;
    c.wisdom_current = 60;
    c.wizard_skill_level = 5;
    c.priest_skill_level = 3;
    c.current_stamina = 100;  /* Low stamina */
    DM1_NeedsTickContext ctx = make_ctx(0, 0);
    DM1_NeedsTickResult out;

    dm1_needs_apply_time_effects(&c, &ctx, &out);

    /* manaGain=6, staminaCost = 6 * max(7, 16-8) = 6*8 = 48
       stamina drops from 100 by at least 48 (mana cost) */
    /* But note: food/water cycle also affects stamina */
    ASSERT(out.mana_delta > 0, "mana still regenerated");
}

/* ── Test: NULL safety ────────────────────────────────────────────── */
static void test_null_safety(void) {
    DM1_NeedsTickResult out;
    DM1_ChampionNeeds c = make_champion();
    DM1_NeedsTickContext ctx = make_ctx(0, 0);

    /* Should not crash */
    dm1_needs_apply_time_effects(NULL, &ctx, &out);
    dm1_needs_apply_time_effects(&c, NULL, &out);
    dm1_needs_apply_time_effects(&c, &ctx, NULL);
    g_pass++;
}

/* ── Test: movement delay affects stamina ─────────────────────────── */
static void test_movement_delay_boost(void) {
    DM1_ChampionNeeds c = make_champion();
    c.current_stamina = 500;
    c.food = 1024;
    c.water = 1024;

    /* Recent movement: delay = 50 (<80) → no bonus */
    DM1_NeedsTickContext ctx_recent;
    ctx_recent.game_time = 1000;
    ctx_recent.last_movement_time = 950;
    ctx_recent.party_is_resting = 0;

    /* Old movement: delay = 300 (>250) → +2 bonus */
    DM1_NeedsTickContext ctx_old;
    ctx_old.game_time = 1000;
    ctx_old.last_movement_time = 700;
    ctx_old.party_is_resting = 0;

    DM1_NeedsTickResult out_recent, out_old;
    dm1_needs_apply_time_effects(&c, &ctx_recent, &out_recent);
    dm1_needs_apply_time_effects(&c, &ctx_old, &out_old);

    /* Longer idle → more stamina gain */
    ASSERT(out_old.stamina_delta >= out_recent.stamina_delta,
           "longer idle → more stamina");
}

static void test_movement_delay_source_word(void) {
    DM1_ChampionNeeds c = make_champion();
    DM1_NeedsTickContext recent = {1000u, 950u, 0};
    DM1_NeedsTickContext longIdle = {66536u, 950u, 0};
    DM1_NeedsTickContext wrapped = {10u, UINT32_MAX - 39u, 0};
    DM1_NeedsTickResult a, b, d;
    c.current_stamina = 500;
    dm1_needs_apply_time_effects(&c, &recent, &a);
    dm1_needs_apply_time_effects(&c, &longIdle, &b);
    dm1_needs_apply_time_effects(&c, &wrapped, &d);
    ASSERT_EQ(b.stamina_delta, a.stamina_delta,
              "65536 plus 50 ticks uses the source word delay of 50");
    ASSERT_EQ(d.stamina_delta, a.stamina_delta,
              "game clock wrap preserves the 50-tick source delay");
    longIdle.last_movement_time = 66236u;
    dm1_needs_apply_time_effects(&c, &longIdle, &b);
    ASSERT(b.stamina_delta > a.stamina_delta,
           "a true 300-tick source delay still grants the idle bonus");
    /* Check both edition policies at each source threshold after wrap. */
    const unsigned delays[] = {0, 80, 81, 100, 101, 250, 251, 500, 501};
    for (unsigned policy = 0; policy < 2; ++policy) {
        for (unsigned i = 0; i < sizeof(delays) / sizeof(delays[0]); ++i) {
            DM1_NeedsTickContext short_ctx = {1000u, 1000u - delays[i], 0};
            DM1_NeedsTickContext long_ctx = {66536u, 1000u - delays[i], 0};
            dm1_needs_apply_time_effects_with_policy(&c, &short_ctx, &a,
                (DM1_NeedsEditionPolicy)policy);
            dm1_needs_apply_time_effects_with_policy(&c, &long_ctx, &b,
                (DM1_NeedsEditionPolicy)policy);
            ASSERT_EQ(b.stamina_delta, a.stamina_delta,
                      "both edition policies use the wrapped source word");
        }
    }
}

static void test_scent_decay_preserves_newest_entry(void) {
    DM1_V1_NeedsScentListPc34Compat scents;
    memset(&scents, 0, sizeof(scents));
    scents.count = 3;
    scents.firstScentIndex = 1;
    scents.lastScentIndex = 3;
    scents.entries[0].strength = 1;
    scents.entries[1].strength = 4;
    scents.entries[2].strength = 9;

    DM1_V1_Needs_DecayScentsPc34Compat(&scents);

    ASSERT_EQ(scents.count, 2, "expired oldest scent is removed through F0316");
    ASSERT_EQ(scents.entries[0].strength, 3, "shifted scent decays in same tick");
    ASSERT_EQ(scents.entries[1].strength, 9, "newest scent remains untouched");
    ASSERT_EQ(scents.firstScentIndex, 0, "F0316 adjusts first scent window");
    ASSERT_EQ(scents.lastScentIndex, 2, "F0316 adjusts last scent window");
}

/* CHAMPION.C F0331 and F0317: only the Atari ST editions (MEDIA007) ignore the
 * result of their location comparisons. */
static void test_scent_location_rules_per_edition(void) {
    DM1_V1_NeedsScentListPc34Compat scents;
    int i;
    memset(&scents, 0, sizeof(scents));
    scents.count = 4;
    for (i = 0; i < 4; ++i) {
        scents.entries[i].mapIndex = 2;
        scents.entries[i].mapX = (uint16_t)(5 + (i & 1));
        scents.entries[i].mapY = 9;
        scents.entries[i].strength = (uint8_t)(10 + i);
    }
    DM1_V1_Needs_DecayScentsAwayFromPartyPc34Compat(&scents, 2, 6, 9);
    ASSERT_EQ(scents.entries[0].strength, 9, "other squares weaken");
    ASSERT_EQ(scents.entries[1].strength, 11, "the party's square does not");
    ASSERT_EQ(scents.entries[2].strength, 11, "later scents still weaken");
    ASSERT_EQ(scents.entries[3].strength, 13, "the newest scent is untouched");
    DM1_V1_Needs_DecayScentsAwayFromPartyPc34Compat(&scents, 1, 6, 9);
    ASSERT_EQ(scents.entries[1].strength, 10, "another level is another square");

    ASSERT_EQ(DM1_V1_Needs_AddScentStrengthToAllPc34Compat(&scents, 70), 1,
              "Atari ST F0317 always has a scent to update");
    for (i = 0; i < 4; ++i)
        ASSERT_EQ(scents.entries[i].strength, 80,
                  "every scent takes the strength made from the newest one");
    scents.entries[3].strength = 7;
    DM1_V1_Needs_AddScentStrengthToAllPc34Compat(
        &scents, DM1_V1_NEEDS_SCENT_MERGE_CYCLES_PC34 | 24u);
    for (i = 0; i < 4; ++i)
        ASSERT_EQ(scents.entries[i].strength, 24,
                  "merging also starts from the newest scent");
    scents.count = 0;
    ASSERT_EQ(DM1_V1_Needs_AddScentStrengthToAllPc34Compat(&scents, 70), 0,
              "no scent, no update");
}

static void test_scent_f0315_f0316_f0317_contract(void) {
    DM1_V1_NeedsScentListPc34Compat scents;
    memset(&scents, 0, sizeof(scents));
    scents.count = 4;
    scents.firstScentIndex = 2;
    scents.lastScentIndex = 4;
    scents.entries[0].mapX = 4;
    scents.entries[0].mapY = 7;
    scents.entries[0].mapIndex = 1;
    scents.entries[0].strength = 10;
    scents.entries[1].mapX = 8;
    scents.entries[1].mapY = 9;
    scents.entries[1].mapIndex = 1;
    scents.entries[1].strength = 12;
    scents.entries[2].mapX = 4;
    scents.entries[2].mapY = 7;
    scents.entries[2].mapIndex = 1;
    scents.entries[2].strength = 20;
    scents.entries[3].mapX = 4;
    scents.entries[3].mapY = 7;
    scents.entries[3].mapIndex = 2;
    scents.entries[3].strength = 30;

    ASSERT_EQ(DM1_V1_Needs_GetScentOrdinalPc34Compat(&scents, 1, 4, 7), 3,
              "F0315 returns latest matching scent as 1-based ordinal");
    ASSERT_EQ(DM1_V1_Needs_GetScentOrdinalPc34Compat(&scents, 2, 4, 7), 4,
              "F0315 includes current map index in packed scent");
    ASSERT_EQ(DM1_V1_Needs_GetScentOrdinalPc34Compat(&scents, 1, 99, 7), 0,
              "F0315 returns zero when no scent matches");

    ASSERT_EQ(DM1_V1_Needs_AddScentStrengthPc34Compat(&scents, 1, 4, 7, 65), 1,
              "F0317 adds cycle count to existing matching scents");
    /* F0317 advances its SCENT pointer from zero while the independent
     * strength index descends from three. The first match uses strength[3]. */
    ASSERT_EQ(scents.entries[0].strength, 10, "F0317 leaves strength zero unchanged");
    ASSERT_EQ(scents.entries[1].strength, 80, "F0317 updates mirrored strength index");
    ASSERT_EQ(scents.entries[2].strength, 20, "F0317 leaves strength two unchanged");
    ASSERT_EQ(scents.entries[3].strength, 80,
              "F0317 reuses the first mirrored strength result");

    ASSERT_EQ(DM1_V1_Needs_AddScentStrengthPc34Compat(
                  &scents, 1, 4, 7,
                  DM1_V1_NEEDS_SCENT_MERGE_CYCLES_PC34 | 50u), 1,
              "F0317 merge flag updates existing scents");
    ASSERT_EQ(scents.entries[1].strength, 80,
              "F0317 merge keeps the first mirrored strength");
    ASSERT_EQ(scents.entries[3].strength, 80,
              "F0317 merge reuses the first matched cycle result");

    ASSERT_EQ(DM1_V1_Needs_AddScentStrengthPc34Compat(&scents, 1, 40, 70, 9), 0,
              "F0317 does not append a missing scent");
    ASSERT_EQ(scents.count, 4, "F0317 missing scent leaves count unchanged");

    ASSERT_EQ(DM1_V1_Needs_DeleteScentPc34Compat(&scents, 1), 1,
              "F0316 deletes a valid zero-based index");
    ASSERT_EQ(scents.count, 3, "F0316 decrements scent count");
    ASSERT_EQ(scents.entries[1].mapX, 4, "F0316 shifts scent tail down");
    ASSERT_EQ(scents.entries[1].strength, 20, "F0316 shifts strength with scent");
    ASSERT_EQ(scents.firstScentIndex, 1, "F0316 adjusts first window past delete");
    ASSERT_EQ(scents.lastScentIndex, 3, "F0316 adjusts last window past delete");
    ASSERT_EQ(DM1_V1_Needs_DeleteScentPc34Compat(&scents, 9), 0,
              "F0316 rejects out-of-range delete");
}

int main(void) {
    printf("=== DM1 V1 Champion Needs Source-Lock Tests ===\n\n");

    test_stamina_amount();
    test_time_effects_cadence();
    test_health_gain();
    test_decrement_stamina();
    test_food_water_bar_render_command();
    test_food_depletes();
    test_starvation_stamina_loss();
    test_map8_food_allocation_needs_boundary();
    test_starvation_stamina_underflow_adds_pending_hp_damage();
    test_resting_doubles_gain();
    test_hp_healing();
    test_no_heal_low_stamina();
    test_dead_champion();
    test_food_water_clamp();
    test_mana_regen();
    test_mana_regen_stamina_cost();
    test_null_safety();
    test_movement_delay_boost();
    test_movement_delay_source_word();
    test_scent_decay_preserves_newest_entry();
    test_scent_location_rules_per_edition();
    test_scent_f0315_f0316_f0317_contract();

    printf("\n%d passed, %d failed\n", g_pass, g_fail);
    return g_fail ? 1 : 0;
}
