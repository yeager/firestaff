/*
 * test_dm1_v1_f0128_scheduler_m11_wiring.c
 *
 * Live-wiring integration test: the M11 game view's DM1 dungeon-view
 * pass must feed the F0128 per-square scheduler bridge
 * (dm1_v1_f0128_per_square_scheduler_pc34_compat, source-locked per
 * ReDMCSB DUNVIEW.C F0128:8318-8561) the live sampled 19-square view,
 * verify the plan, and dispatch the F0115 content loop from the plan's
 * per-square spans only after a mounted PC34 source preflights every step.
 * The published receipt is compared against a plan built directly from the
 * same scene through the contract API and must stay zeroed for non-DM1/
 * inactive frames.
 *
 * Data-free fixture: it verifies the explicit no-fallback boundary when
 * GRAPHICS.DAT is not mounted. No pixels or substitute surfaces are used.
 */
#include "m11_game_view.h"
#include "menu_startup_m12.h"
#include "dm1_v1_f0128_per_square_scheduler_pc34_compat.h"
#include "dm1_v1_wall_ornament_pc34_compat.h"
#include "memory_dungeon_dat_pc34_compat.h"
#include "memory_projectile_pc34_compat.h"
#include "render_sdl_m11.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static int g_assertions = 0;
static int g_failures = 0;
static int g_skipped = 0;

static void expect_int(const char *id, long got, long want, const char *anchor)
{
    ++g_assertions;
    if (got != want) {
        printf("FAIL %s got=%ld want=%ld anchor=%s\n", id, got, want, anchor);
        ++g_failures;
    } else {
        printf("PASS %s == %ld anchor=%s\n", id, want, anchor);
    }
}

static void expect_skip(const char* message)
{
    ++g_skipped;
    printf("SKIP %s\n", message);
}

#define TEST_MAP_W 11
#define TEST_MAP_H 11

static unsigned char square_for_test(int elementType, int attributes)
{
    return (unsigned char)(((elementType & 0x07) << 5) | (attributes & 0x1f));
}

typedef struct TestDungeonFixture {
    struct DungeonDatState_Compat dungeon;
    struct DungeonMapDesc_Compat maps[1];
    struct DungeonMapTiles_Compat tiles[1];
    unsigned char squareData[TEST_MAP_W * TEST_MAP_H];
    unsigned short squareFirstThings[TEST_MAP_W * TEST_MAP_H];
    struct DungeonThings_Compat things;
} TestDungeonFixture;

static void seed_fixture(TestDungeonFixture* fixture)
{
    int i;
    memset(fixture, 0, sizeof(*fixture));
    for (i = 0; i < TEST_MAP_W * TEST_MAP_H; ++i) {
        fixture->squareData[i] =
            square_for_test(DUNGEON_ELEMENT_CORRIDOR, 0);
        fixture->squareFirstThings[i] = THING_ENDOFLIST;
    }
    fixture->dungeon.header.mapCount = 1;
    fixture->dungeon.maps = fixture->maps;
    fixture->dungeon.tiles = fixture->tiles;
    fixture->dungeon.tilesLoaded = 1;
    fixture->maps[0].width = TEST_MAP_W;
    fixture->maps[0].height = TEST_MAP_H;
    fixture->tiles[0].squareData = fixture->squareData;
    fixture->tiles[0].squareCount = TEST_MAP_W * TEST_MAP_H;
    fixture->things.loaded = 1;
    fixture->things.squareFirstThings = fixture->squareFirstThings;
    fixture->things.squareFirstThingCount = TEST_MAP_W * TEST_MAP_H;
}

static void seed_state(M11_GameViewState* state, TestDungeonFixture* fixture)
{
    memset(state, 0, sizeof(*state));
    M11_GameView_Init(state);
    state->active = 1;
    state->sourceKind = M11_GAME_SOURCE_BUILTIN_CATALOG;
    state->world.dungeon = &fixture->dungeon;
    state->world.things = &fixture->things;
    /* Party centered in the 11x11 map facing north so every F0128 view
     * square (D4..D0, L2..R2) samples inside the fixture. */
    state->world.party.mapIndex = 0;
    state->world.party.mapX = 5;
    state->world.party.mapY = 5;
    state->world.party.direction = 0;
    state->world.party.championCount = 1;
    state->world.party.champions[0].present = 1;
    state->world.party.champions[0].hp.current = 100;
    state->world.party.champions[0].hp.maximum = 100;
    state->world.party.champions[0].stamina.current = 100;
    state->world.party.champions[0].stamina.maximum = 100;
    state->world.party.champions[0].food = 2048;
    state->world.party.champions[0].water = 2048;
    state->world.party.champions[0].actionIndex = 255;
    state->world.party.champions[0].name[0] = 'H';
    state->world.party.champions[0].name[1] = 'A';
    state->world.party.champions[0].name[2] = 'L';
    state->world.party.champions[0].name[3] = 'K';
}

/* Expected contract input for the fixture scene: all corridor except
 * the caller-patched D1C element. */
static void expected_corridor_input(
    DM1_V1_F0128SchedulerSquarePc34 squares[DM1_V1_F0128_VIEW_SQUARE_COUNT])
{
    int i;
    for (i = 0; i < DM1_V1_F0128_VIEW_SQUARE_COUNT; ++i) {
        squares[i].element = DM1_V1_F0128_ELEMENT_CORRIDOR;
        squares[i].pitOrTeleporterVisible = 0;
        squares[i].teleporterFieldAlwaysDraw = 0;
        squares[i].frontWallOrnamentIsAlcove = 0;
        squares[i].hasFloorOrnament = 0;
    }
}

static void test_inactive_frame_publishes_no_plan(void)
{
    M11_GameViewState state;
    M11_Dm1F0128PerSquareSchedulerReceipt receipt;
    unsigned char framebuffer[320 * 200];

    M11_GameView_Init(&state);
    memset(framebuffer, 0, sizeof(framebuffer));
    memset(&receipt, 0xff, sizeof(receipt));
    M11_GameView_Draw(&state, framebuffer, 320, 200);
    M11_GameView_GetDm1F0128PerSquareSchedulerReceipt(&receipt);
    expect_int("inactive.valid", receipt.valid, 0,
               "no DM1 frame -> no F0128 scheduler receipt");
    expect_int("inactive.plan_ready", receipt.planReady, 0,
               "no DM1 frame -> no plan");
    expect_int("inactive.step_count", receipt.stepCount, 0,
               "no DM1 frame -> empty receipt");
    M11_GameView_Shutdown(&state);
}

static void test_corridor_scene_matches_contract_plan(void)
{
    M11_GameViewState state;
    TestDungeonFixture fixture;
    M11_Dm1F0128PerSquareSchedulerReceipt receipt;
    DM1_V1_F0128SchedulerSquarePc34 squares[DM1_V1_F0128_VIEW_SQUARE_COUNT];
    DM1_V1_F0128SchedulerPlanPc34 expected;
    unsigned char framebuffer[320 * 200];

    seed_fixture(&fixture);
    seed_state(&state, &fixture);
    memset(framebuffer, 0, sizeof(framebuffer));
    memset(&receipt, 0, sizeof(receipt));
    M11_GameView_Draw(&state, framebuffer, 320, 200);
    M11_GameView_GetDm1F0128PerSquareSchedulerReceipt(&receipt);

    expected_corridor_input(squares);
    expect_int("corridor.expected_builds",
               DM1_V1_F0128_PerSquareSchedulerBuildPc34Compat(squares,
                                                              &expected),
               1, "contract plan for the all-corridor fixture builds");
    expect_int("corridor.receipt_valid", receipt.valid, 1,
               "ReDMCSB DUNVIEW.C F0128:8318-8561 live plan per DM1 frame");
    expect_int("corridor.plan_ready", receipt.planReady, 1,
               "live plan builds and passes invariant re-verify");
    expect_int("corridor.source_plan_dispatched", receipt.sourcePlanDispatched, 0,
               "data-free fixture cannot dispatch source material");
    expect_int("corridor.source_plan_executed_steps",
               receipt.sourcePlanExecutedStepCount, 0,
               "data-free fixture executes no source-plan callbacks");
    expect_int("corridor.plan_not_driven_without_source", receipt.planDrivenContentLoop, 0,
               "data-free fixture cannot enter the source-only content loop");
    expect_int("corridor.step_count", receipt.stepCount,
               expected.stepCount,
               "live plan step count matches the contract API plan");
    expect_int("corridor.schedule_hash", (long)receipt.scheduleHash,
               (long)expected.scheduleHash,
               "live plan receipt hash matches the contract API plan");
    expect_int("corridor.no_fallback_content_count", receipt.f0115ContentSquareCount,
               0, "unmounted source leaves no legacy F0115 content loop");
    M11_GameView_Shutdown(&state);
}

static void test_lateral_front_stairs_scene(void)
{
    M11_GameViewState state;
    TestDungeonFixture fixture;
    M11_Dm1F0128PerSquareSchedulerReceipt receipt;
    DM1_V1_F0128SchedulerSquarePc34 squares[DM1_V1_F0128_VIEW_SQUARE_COUNT];
    DM1_V1_F0128SchedulerPlanPc34 expected;
    unsigned char framebuffer[320 * 200];

    seed_fixture(&fixture);
    /* F0125/F0126 have no C19 case for these side squares. The same
     * orientation at D0C is drawn by F0127, which owns both halves. */
    for (int x = 4; x <= 6; ++x)
        fixture.squareData[x * TEST_MAP_H + 5] =
            square_for_test(DUNGEON_ELEMENT_STAIRS, 0x08 | 0x04);
    seed_state(&state, &fixture);
    memset(framebuffer, 0, sizeof(framebuffer));
    M11_GameView_Draw(&state, framebuffer, 320, 200);
    M11_GameView_GetDm1F0128PerSquareSchedulerReceipt(&receipt);
    expected_corridor_input(squares);
    squares[DM1_V1_F0128_VIEW_SQUARE_D0L].element = DM1_V1_F0128_ELEMENT_STAIRS_FRONT;
    squares[DM1_V1_F0128_VIEW_SQUARE_D0R].element = DM1_V1_F0128_ELEMENT_STAIRS_FRONT;
    squares[DM1_V1_F0128_VIEW_SQUARE_D0C].element = DM1_V1_F0128_ELEMENT_STAIRS_FRONT;
    expect_int("d0.stairs.expected_builds",
               DM1_V1_F0128_PerSquareSchedulerBuildPc34Compat(squares, &expected),
               1, "F0125-F0127 stair schedule");
    expect_int("d0.stairs.live_ready", receipt.planReady, 1,
               "M11 accepts the three front-facing stair squares");
    expect_int("d0.stairs.live_hash", (long)receipt.scheduleHash,
               (long)expected.scheduleHash, "M11 dispatches the source-owned D0 schedule");
    M11_GameView_Shutdown(&state);
}

static void test_door_front_scene_matches_contract_plan(void)
{
    M11_GameViewState state;
    TestDungeonFixture fixture;
    M11_Dm1F0128PerSquareSchedulerReceipt receipt;
    DM1_V1_F0128SchedulerSquarePc34 squares[DM1_V1_F0128_VIEW_SQUARE_COUNT];
    DM1_V1_F0128SchedulerPlanPc34 expected;
    unsigned char framebuffer[320 * 200];
    int start = -1;
    int count = -1;

    seed_fixture(&fixture);
    /* D1C = one tile north of the party.  Door orientation bit 0x08
     * (North-South) matches the north-facing party, so F0172's axis
     * rule makes this a C17 door-front view. */
    fixture.squareData[5 * TEST_MAP_H + 4] =
        square_for_test(DUNGEON_ELEMENT_DOOR, 0x08 | 0x04);
    seed_state(&state, &fixture);
    memset(framebuffer, 0, sizeof(framebuffer));
    memset(&receipt, 0, sizeof(receipt));
    M11_GameView_Draw(&state, framebuffer, 320, 200);
    M11_GameView_GetDm1F0128PerSquareSchedulerReceipt(&receipt);

    expected_corridor_input(squares);
    squares[DM1_V1_F0128_VIEW_SQUARE_D1C].element =
        DM1_V1_F0128_ELEMENT_DOOR_FRONT;
    expect_int("door.expected_builds",
               DM1_V1_F0128_PerSquareSchedulerBuildPc34Compat(squares,
                                                              &expected),
               1, "contract plan for the D1C door-front fixture builds");
    expect_int("door.plan_ready", receipt.planReady, 1,
               "D1C door-front live plan builds and verifies");
    expect_int("door.plan_not_driven_without_source", receipt.planDrivenContentLoop, 0,
               "door scene cannot enter the source-only content loop without GRAPHICS.DAT");
    expect_int("door.step_count", receipt.stepCount, expected.stepCount,
               "D1C door-front live step count matches contract plan");
    expect_int("door.schedule_hash", (long)receipt.scheduleHash,
               (long)expected.scheduleHash,
               "D1C door-front live hash matches contract plan");
    expect_int("door.d1c_span",
               DM1_V1_F0128_PerSquareSchedulerSquareSpanPc34Compat(
                   &expected, DM1_V1_F0128_VIEW_SQUARE_D1C, &start, &count),
               1, "D1C door-front span resolves in the expected plan");
    expect_int("door.d1c_span_count", count, 6,
               "ReDMCSB DUNVIEW.C:7873-7937 D1C F0108/pass1/frame/button/door/pass2");
    expect_int("door.no_fallback_content_count", receipt.f0115ContentSquareCount, 0,
               "no legacy door content loop executes without source material");
    M11_GameView_Shutdown(&state);
}

static void test_authentic_atari_st_view_receipt(void)
{
    const char* dataDir = getenv("FIRESTAFF_DM1_ATARI_STX");
    M11_GameViewState state;
    M12_StartupMenuState menu;
    M12_LauncherRuntimeOptions options;
    M11_Dm1F0128PerSquareSchedulerReceipt receipt;
    unsigned char framebuffer[320 * 200];

    if (!dataDir || !dataDir[0]) {
        expect_skip("authentic Atari STX F0128 receipt requires FIRESTAFF_DM1_ATARI_STX");
        return;
    }
    memset(&options, 0, sizeof(options));
    M12_StartupMenu_InitWithDataDir(&menu, dataDir, "dm1");
    menu.selectedIndex = 0;
    menu.activatedIndex = 0;
    menu.launchRequested = 1;
    M11_GameView_Init(&state);
    if (!M11_GameView_OpenSelectedMenuEntry(&state, &menu)) {
        expect_int("authentic_atari.start", 0, 1,
                   "mounted authentic Atari STX starts through normal game view");
        M11_GameView_Shutdown(&state);
        return;
    }
    expect_int("authentic_atari.level_loaded", state.world.dungeon != NULL, 1,
               "authentic Atari STX owns a mounted dungeon");
    memset(framebuffer, 0, sizeof(framebuffer));
    M11_GameView_Draw(&state, framebuffer, 320, 200);
    memset(&receipt, 0, sizeof(receipt));
    M11_GameView_GetDm1F0128PerSquareSchedulerReceipt(&receipt);
    expect_int("authentic_atari.plan_valid", receipt.valid, 1,
               "normal Atari runtime draw evaluates F0128");
    expect_int("authentic_atari.plan_ready", receipt.planReady, 1,
               "authentic Atari live view builds a source-verified F0128 schedule");
    expect_int("authentic_atari.plan_dispatched", receipt.sourcePlanDispatched, 1,
               "authentic Atari F0128 schedule dispatches source material");
    M11_GameView_Shutdown(&state);
}

static void test_wall_scene_gates_center_content(void)
{
    M11_GameViewState state;
    TestDungeonFixture fixture;
    M11_Dm1F0128PerSquareSchedulerReceipt receipt;
    DM1_V1_F0128SchedulerSquarePc34 squares[DM1_V1_F0128_VIEW_SQUARE_COUNT];
    DM1_V1_F0128SchedulerPlanPc34 expected;
    unsigned char framebuffer[320 * 200];

    seed_fixture(&fixture);
    /* D1C wall: F0124 runs wall material + F0107 predicates and returns
     * before any F0115 pass, so the plan admits no D1C thing layer. */
    fixture.squareData[5 * TEST_MAP_H + 4] =
        square_for_test(DUNGEON_ELEMENT_WALL, 0);
    seed_state(&state, &fixture);
    memset(framebuffer, 0, sizeof(framebuffer));
    memset(&receipt, 0, sizeof(receipt));
    M11_GameView_Draw(&state, framebuffer, 320, 200);
    M11_GameView_GetDm1F0128PerSquareSchedulerReceipt(&receipt);

    expected_corridor_input(squares);
    squares[DM1_V1_F0128_VIEW_SQUARE_D1C].element =
        DM1_V1_F0128_ELEMENT_WALL;
    expect_int("wall.expected_builds",
               DM1_V1_F0128_PerSquareSchedulerBuildPc34Compat(squares,
                                                              &expected),
               1, "contract plan for the D1C wall fixture builds");
    expect_int("wall.plan_ready", receipt.planReady, 1,
               "D1C wall live plan builds and verifies");
    expect_int("wall.plan_not_driven_without_source", receipt.planDrivenContentLoop, 0,
               "wall scene cannot enter the source-only content loop without GRAPHICS.DAT");
    expect_int("wall.step_count", receipt.stepCount, expected.stepCount,
               "D1C wall live step count matches contract plan");
    expect_int("wall.schedule_hash", (long)receipt.scheduleHash,
               (long)expected.scheduleHash,
               "D1C wall live hash matches contract plan");
    expect_int("wall.no_fallback_content_count", receipt.f0115ContentSquareCount, 0,
               "unmounted source executes no legacy content loop");
    M11_GameView_Shutdown(&state);
}

static void test_fakewall_resolves_before_scheduling(void)
{
    for (int open = 0; open <= 1; ++open) {
        M11_GameViewState state;
        TestDungeonFixture fixture;
        M11_Dm1F0128PerSquareSchedulerReceipt receipt;
        DM1_V1_F0128SchedulerSquarePc34 squares[DM1_V1_F0128_VIEW_SQUARE_COUNT];
        DM1_V1_F0128SchedulerPlanPc34 expected;
        unsigned char framebuffer[320 * 200] = {0};

        seed_fixture(&fixture);
        fixture.squareData[5 * TEST_MAP_H + 4] =
            square_for_test(DUNGEON_ELEMENT_FAKEWALL, open ? 4 : 0);
        seed_state(&state, &fixture);
        M11_GameView_Draw(&state, framebuffer, 320, 200);
        M11_GameView_GetDm1F0128PerSquareSchedulerReceipt(&receipt);
        expected_corridor_input(squares);
        squares[DM1_V1_F0128_VIEW_SQUARE_D1C].element = open
            ? DM1_V1_F0128_ELEMENT_CORRIDOR : DM1_V1_F0128_ELEMENT_WALL;
        expect_int("fakewall.expected_builds",
                   DM1_V1_F0128_PerSquareSchedulerBuildPc34Compat(squares, &expected),
                   1, "F0172 resolves fake walls before F0128");
        expect_int("fakewall.live_ready", receipt.planReady, 1,
                   "live fake wall plan is ready");
        expect_int("fakewall.live_hash", (long)receipt.scheduleHash,
                   (long)expected.scheduleHash, "closed is wall, open is corridor");
        M11_GameView_Shutdown(&state);
    }
}

static void test_pc34_fakewall_skips_random_ornament(void)
{
    M11_GameViewState state;
    TestDungeonFixture fixture;
    int ordinal = -1;

    seed_fixture(&fixture);
    seed_state(&state, &fixture);
    state.sourceKind = M11_GAME_SOURCE_DIRECT_DUNGEON;
    strcpy(state.sourceId, "dm1");
    strcpy(state.bootAssetMd5, "fa6b1aa29e191418713bf2cda93d962e");
    fixture.dungeon.header.ornamentRandomSeed = 107;
    fixture.maps[0].randomWallOrnamentCount = 1;
    fixture.squareData[5 * TEST_MAP_H + 4] =
        square_for_test(DUNGEON_ELEMENT_WALL, 2);
    expect_int("wall.sample", M11_GameView_ProbeViewportRenderMetadata(
        &state, 1, 0, NULL, NULL, NULL, &ordinal, NULL, NULL, NULL), 1,
        "public M11 viewport samples the wall");
    expect_int("wall.random", ordinal, 1, "F0171 selects the normal wall ornament");
    fixture.squareData[5 * TEST_MAP_H + 4] =
        square_for_test(DUNGEON_ELEMENT_FAKEWALL, 8);
    ordinal = -1;
    expect_int("fakewall.sample", M11_GameView_ProbeViewportRenderMetadata(
        &state, 1, 0, NULL, NULL, NULL, &ordinal, NULL, NULL, NULL), 1,
        "public M11 viewport samples the closed fake wall");
    expect_int("fakewall.no_random", ordinal, -1,
               "I34E F0172 skips F0171 for closed fake walls");
    M11_GameView_Shutdown(&state);
}

static void test_pc34_diagonal_fakewall_hides_items(void)
{
    static const struct {
        int forward, side, open, element, expected;
    } cases[] = {
        {1, 1, 0, DUNGEON_ELEMENT_FAKEWALL, 0},
        {1, -1, 0, DUNGEON_ELEMENT_FAKEWALL, 0},
        {1, 0, 0, DUNGEON_ELEMENT_FAKEWALL, 1},
        {0, 1, 0, DUNGEON_ELEMENT_FAKEWALL, 1},
        {1, 1, 1, DUNGEON_ELEMENT_FAKEWALL, 1},
        {1, 1, 0, DUNGEON_ELEMENT_WALL, 1}
    };
    unsigned int i;
    for (i = 0; i < sizeof(cases) / sizeof(cases[0]); ++i) {
        M11_GameViewState state;
        TestDungeonFixture fixture;
        unsigned short columns[TEST_MAP_W] = {0};
        unsigned char junk[] = {
            (unsigned char)THING_ENDOFLIST,
            (unsigned char)(THING_ENDOFLIST >> 8), 8, 0
        };
        int x = 5 + cases[i].side, y = 5 - cases[i].forward;
        int sampledX = -1, sampledY = -1, type = -1, floor = -1, summary = -1;
        int col;

        seed_fixture(&fixture);
        seed_state(&state, &fixture);
        /* F0160 indexes the compact SFT list by column prefix. */
        for (col = x + 1; col < TEST_MAP_W; ++col) columns[col] = 1;
        fixture.dungeon.columnsCumulativeSquareFirstThingCount = columns;
        fixture.dungeon.dungeonColumnCount = TEST_MAP_W;
        fixture.squareData[x * TEST_MAP_H + y] = square_for_test(
            cases[i].element, 0x10 | (cases[i].open ? 4 : 0));
        fixture.squareFirstThings[0] = THING_TYPE_JUNK << 10;
        fixture.things.thingCounts[THING_TYPE_JUNK] = 1;
        fixture.things.rawThingData[THING_TYPE_JUNK] = junk;

        expect_int("fakewall.item_sample", M11_GameView_ProbeViewportFloorItemCounts(
            &state, cases[i].forward, cases[i].side, &sampledX, &sampledY,
            &type, &floor, &summary), 1, "public viewport samples the square");
        expect_int("fakewall.item_x", sampledX, x, "north-facing square X");
        expect_int("fakewall.item_y", sampledY, y, "north-facing square Y");
        expect_int("fakewall.item_count", floor, cases[i].expected,
                   "F0172 clears M550 only for diagonal closed fake walls");
        expect_int("fakewall.summary_items", summary, cases[i].expected,
                   "presentation summary follows the admitted chain");
        M11_GameView_Shutdown(&state);
    }
}

static void test_pc34_diagonal_fakewall_hides_live_effects(void)
{
    static const struct {
        int forward, side, open, element, expected;
    } cases[] = {
        {1, 1, 0, DUNGEON_ELEMENT_FAKEWALL, 0},
        {1, -1, 0, DUNGEON_ELEMENT_FAKEWALL, 0},
        {1, 0, 0, DUNGEON_ELEMENT_FAKEWALL, 1},
        {0, 1, 0, DUNGEON_ELEMENT_FAKEWALL, 1},
        {1, 1, 1, DUNGEON_ELEMENT_FAKEWALL, 1},
        {1, 1, 0, DUNGEON_ELEMENT_CORRIDOR, 1}
    };
    unsigned int i;
    for (i = 0; i < sizeof(cases) / sizeof(cases[0]); ++i) {
        M11_GameViewState state;
        TestDungeonFixture fixture;
        int x = 5 + cases[i].side, y = 5 - cases[i].forward;
        int projectiles = -1, explosions = -1, explosionType = -1;
        struct ProjectileInstance_Compat* projectile;
        struct ExplosionInstance_Compat* explosion;

        seed_fixture(&fixture);
        seed_state(&state, &fixture);
        fixture.squareData[x * TEST_MAP_H + y] = square_for_test(
            cases[i].element, cases[i].open ? 4 : 0);
        state.world.projectiles.count = 1;
        projectile = &state.world.projectiles.entries[0];
        projectile->slotIndex = 0;
        projectile->reserved3 = 1;
        projectile->mapIndex = 0;
        projectile->mapX = x;
        projectile->mapY = y;
        state.world.explosions.count = 1;
        explosion = &state.world.explosions.entries[0];
        explosion->slotIndex = 0;
        explosion->reserved0 = 1;
        explosion->explosionType = C000_EXPLOSION_FIREBALL;
        explosion->mapIndex = 0;
        explosion->mapX = x;
        explosion->mapY = y;
        explosion->currentFrame = 2;
        explosion->maxFrames = 4;

        expect_int("fakewall.effect_sample",
            M11_GameView_ProbeViewportArtifactCounts(
                &state, cases[i].forward, cases[i].side, NULL, NULL, NULL,
                &projectiles, &explosions, NULL, &explosionType),
            1, "public viewport samples live effect ownership");
        expect_int("fakewall.projectiles", projectiles, cases[i].expected,
                   "F0172 clears the complete M550 chain");
        expect_int("fakewall.explosions", explosions, cases[i].expected,
                   "F0115 cannot restart from a cleared M550");
        /* D0R has no F0115 C2500/C2900 row. Its raw live count
         * remains observable, but it does not materialize a C15 here. */
        expect_int("fakewall.explosion_type", explosionType,
                   cases[i].expected && cases[i].forward != 0
                       ? C000_EXPLOSION_FIREBALL : -1,
                   "live C15 materialization follows the M550 boundary");
        M11_GameView_Shutdown(&state);
    }
}

static void test_pc34_virtual_wall_rejects_random_alcove(void)
{
    M11_GameViewState state;
    TestDungeonFixture fixture;
    unsigned short columns[TEST_MAP_W] = {0};
    int ordinal = -1;

    seed_fixture(&fixture);
    seed_state(&state, &fixture);
    state.sourceKind = M11_GAME_SOURCE_DIRECT_DUNGEON;
    strcpy(state.sourceId, "dm1");
    strcpy(state.bootAssetMd5, "fa6b1aa29e191418713bf2cda93d962e");
    fixture.dungeon.loaded = 1;
    fixture.dungeon.columnsCumulativeSquareFirstThingCount = columns;
    fixture.dungeon.dungeonColumnCount = TEST_MAP_W;
    fixture.dungeon.header.ornamentRandomSeed = 89;
    fixture.maps[0].randomWallOrnamentCount = 1;
    fixture.maps[0].wallOrnamentCount = 1;
    state.ornamentCacheLoaded[0] = 1;
    state.ornamentCacheSourceValid[0] = 1;
    state.world.party.mapX = 0;
    state.world.party.mapY = 4;
    state.world.party.direction = 3;
    fixture.squareData[4] = square_for_test(DUNGEON_ELEMENT_CORRIDOR, 8);

    /* F0171 selects local ordinal 1 at (-1,4) with seed 89. G0192
     * identifies global 1 as an alcove and global 4 as an ordinary wall. */
    state.wallOrnamentIndices[0][0] = 1;
    expect_int("virtual.alcove_sample", M11_GameView_ProbeViewportRenderMetadata(
        &state, 1, 0, NULL, NULL, NULL, &ordinal, NULL, NULL, NULL), 1,
        "public M11 viewport samples the virtual wall");
    expect_int("virtual.alcove_filtered", ordinal, 0,
               "F0171 removes random alcoves outside the map");

    dm1_v1_wall_ornament_clear_current_map_alcove_list_pc34();
    state.wallOrnamentIndices[0][0] = 4;
    expect_int("virtual.wall_sample", M11_GameView_ProbeViewportRenderMetadata(
        &state, 1, 0, NULL, NULL, NULL, &ordinal, NULL, NULL, NULL), 1,
        "public M11 viewport samples the virtual wall again");
    expect_int("virtual.wall_retained", ordinal, 1,
               "F0171 retains ordinary random wall ornaments outside the map");
    dm1_v1_wall_ornament_clear_current_map_alcove_list_pc34();
    fixture.dungeon.loaded = 0;
    M11_GameView_Shutdown(&state);
}

int main(void)
{
    DM1_V1_F0128_PerSquareSchedulerInitPc34Compat();
    test_authentic_atari_st_view_receipt();
    test_inactive_frame_publishes_no_plan();
    test_corridor_scene_matches_contract_plan();
    test_lateral_front_stairs_scene();
    test_door_front_scene_matches_contract_plan();
    test_wall_scene_gates_center_content();
    test_fakewall_resolves_before_scheduling();
    test_pc34_fakewall_skips_random_ornament();
    test_pc34_diagonal_fakewall_hides_items();
    test_pc34_diagonal_fakewall_hides_live_effects();
    test_pc34_virtual_wall_rejects_random_alcove();

    printf("SUMMARY assertions=%d failures=%d skipped=%d\n",
           g_assertions, g_failures, g_skipped);
    return g_failures == 0 ? 0 : 1;
}
