/*
 * Source-lock gate for M11 action-menu stamina drain.
 *
 * ReDMCSB evidence:
 *   MENU.C G0491 lines 157-201: source action-disabled tick table.
 *   MENU.C G0494 lines 292-337: source action-stamina table.
 *   MENU.C G0495 lines 337-381: source action-defense table.
 *   MENU.C F0407 lines 1246-1272: action stamina is table value plus
 *     M005_RANDOM(2).
 *   MENU.C F0391 lines 829-839: action defense is applied before
 *     F0407 stores Champion.ActionIndex.
 *   MENU.C F0407 lines 1623-1624 and CHAMPION.C F0325 lines 2025-2048:
 *     the common action tail decrements stamina and clamps underflow.
 *   MENU.C F0407 lines 1620-1622 and TIMELINE.C F0253 lines 1588-1598:
 *     the common action tail disables champion actions until the enable
 *     event clears the disabled state.
 */

#include "m11_game_view.h"
#include "csb_v1_boot.h"
#include "dm1_v1_mouse_routes_pc34_compat.h"
#include "dm1_v1_action_xp_graphic560_pc34_compat.h"
#include "dm1_v1_center_door_render_pc34_compat.h"
#include "dm1_v1_c15_layout_pc34_compat.h"
#include "dm1_v1_endgame_layout_pc34_compat.h"
#include "dm1_v1_endgame_system_pc34_compat.h"
#include "dm1_v1_skill_experience_pc34_compat.h"
#include "dm1_v1_side_door_render_pc34_compat.h"
#include "dm1_v1_spell_casting_pc34_compat.h"
#include "dm1_v1_sensor_trigger_pc34_compat.h"
#include "dm1_v1_creature_ai_behavior_pc34_compat.h"
#include "dm1_v1_sound_pc34_compat.h"
#include "dm1_v1_dungeon_thing_data_pc34_compat.h"
#include "dm1_v1_viewport_3d_pc34_compat.h"
#include "dm1_v1_viewport_fakewall_pc34_compat.h"
#include "dm1_v1_viewport_runtime_materialization_pc34_compat.h"
#include "dm1_v1_wall_ornament_pc34_compat.h"
#include "memory_champion_lifecycle_pc34_compat.h"
#include "memory_combat_pc34_compat.h"
#include "memory_magic_pc34_compat.h"
#include "firestaff/dm1/v1/G0491_pc34_compat.h"
#include "firestaff/dm1/v1/G0492_pc34_compat.h"
#include "firestaff/dm1/v1/G0494_pc34_compat.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

unsigned short G2157_;
unsigned char* G2159_puc_Bitmap_Source;
unsigned char* G2160_puc_Bitmap_Destination;

static int g_pass = 0;
static int g_fail = 0;

#define ASSERT_EQ(actual, expected, msg) do { \
    int a_ = (int)(actual); \
    int e_ = (int)(expected); \
    if (a_ == e_) { ++g_pass; } \
    else { ++g_fail; fprintf(stderr, "FAIL: %s: got %d expected %d\n", (msg), a_, e_); } \
} while (0)

#define ASSERT_STR_EQ(actual, expected, msg) do { \
    const char* a_ = (actual); \
    const char* e_ = (expected); \
    if (a_ && e_ && strcmp(a_, e_) == 0) { ++g_pass; } \
    else { ++g_fail; fprintf(stderr, "FAIL: %s: got \"%s\" expected \"%s\"\n", \
                             (msg), a_ ? a_ : "(null)", e_ ? e_ : "(null)"); } \
} while (0)

static unsigned short make_thing(int type, int index) {
    return (unsigned short)(((type & 0x0f) << 10) | (index & 0x03ff));
}

static unsigned short read_u16_le_for_test(const unsigned char* raw) {
    return (unsigned short)(raw[0] | ((unsigned short)raw[1] << 8));
}

static unsigned short pack_text3(int a, int b, int c) {
    return (unsigned short)(((a & 31) << 10) | ((b & 31) << 5) | (c & 31));
}

static unsigned char square_for_test(int elementType, int attributes) {
    return (unsigned char)(((elementType & 0x07) << 5) | (attributes & 0x1f));
}

/* The retired M11 diagnostic wrappers were deliberately replaced by their
 * source-locked DM1 owners.  Keep this broad integration test on those
 * owners rather than reviving a second presentation API. */
#define M11_GameView_ProbeViewportArtifactCounts test_viewport_artifact_counts
#define M11_GameView_GetV1EndgameRestartBox test_endgame_restart_box
#define M11_GameView_GetV1EndgameQuitBox test_endgame_quit_box
#define M11_GameView_ProbeDm1PrimarySideWallMaxForward dm1_viewport_3d_primary_side_wall_max_forward_pc34
#define M11_GameView_ProbeViewportCellClass test_viewport_cell_class
#define M11_GameView_ProbeSideWallDrawEligibility test_side_wall_draw_eligibility
#define M11_GameView_ProbeSideWallRuntimeBlit test_side_wall_runtime_blit
#define M11_GameView_ProbeDm1D1CThievesEyeMaskBlit test_d1c_thieves_eye_mask_blit
#define M11_GameView_ProbeDm1CenterDoorPanelBlit test_center_door_panel_blit
#define M11_GameView_ProbeDm1SideDoorPanelBlit test_side_door_panel_blit
#define M11_GameView_ProbeDm1WallOrnamentFlip test_wall_ornament_flip

static int test_endgame_restart_box(int inner, int* x, int* y, int* w, int* h) {
    DM1_V1_EndgameRectPc34 rect;
    if (!dm1_v1_endgame_restart_box_pc34(inner, &rect)) return 0;
    if (x) *x = rect.x; if (y) *y = rect.y;
    if (w) *w = rect.w; if (h) *h = rect.h;
    return 1;
}

static int test_endgame_quit_box(int inner, int* x, int* y, int* w, int* h) {
    DM1_V1_EndgameRectPc34 rect;
    if (!dm1_v1_endgame_quit_box_pc34(inner, &rect)) return 0;
    if (x) *x = rect.x; if (y) *y = rect.y;
    if (w) *w = rect.w; if (h) *h = rect.h;
    return 1;
}

static int test_viewport_cell_class(const M11_GameViewState* state, int forward,
                                    int side, int* outX, int* outY,
                                    unsigned char* outRaw, int* outElement,
                                    int* outEffective, int* outWallLike, int* outOpen) {
    const struct DungeonMapDesc_Compat* map;
    const struct DungeonMapTiles_Compat* tiles;
    int16_t x = 0, y = 0;
    int index;
    unsigned char square;
    if (!state || !state->active || !state->world.dungeon ||
        state->world.party.mapIndex < 0 ||
        state->world.party.mapIndex >= (int)state->world.dungeon->header.mapCount ||
        !state->world.dungeon->maps || !state->world.dungeon->tiles ||
        !state->world.dungeon->tilesLoaded ||
        !dm1_viewport_3d_resolve_relative_map_xy(state->world.party.direction,
            forward, side, state->world.party.mapX, state->world.party.mapY, &x, &y)) return 0;
    map = &state->world.dungeon->maps[state->world.party.mapIndex];
    tiles = &state->world.dungeon->tiles[state->world.party.mapIndex];
    if (x < 0 || y < 0 || x >= map->width || y >= map->height || !tiles->squareData) return 0;
    index = (int)x * map->height + (int)y;
    if (index < 0 || index >= tiles->squareCount) return 0;
    square = tiles->squareData[index];
    if (outX) *outX = x; if (outY) *outY = y;
    if (outRaw) *outRaw = square;
    if (outElement) *outElement = (square >> 5) & 7;
    if (outEffective) *outEffective = DM1_V1_Viewport_EffectiveElementForSquarePc34Compat(square);
    if (outWallLike) *outWallLike = DM1_V1_Viewport_SquareIsWallLikePc34Compat(square);
    if (outOpen) *outOpen = DM1_V1_Viewport_SquareIsOpenPc34Compat(square);
    return 1;
}

static int test_viewport_artifact_counts(const M11_GameViewState* state, int forward,
                                         int side, int* outX, int* outY, int* outElement,
                                         int* outProjectiles, int* outExplosions,
                                         int* outProjectileGraphic, int* outExplosionType) {
    DM1_V1_ViewportRuntimeMaterializationInputPc34 input;
    DM1_V1_ViewportRuntimeMaterializationDecisionPc34 decision;
    int x = 0, y = 0, element = 0;
    if (!test_viewport_cell_class(state, forward, side, &x, &y, NULL,
            &element, NULL, NULL, NULL)) return 0;
    memset(&input, 0, sizeof(input));
    input.relativeForward = forward; input.relativeSide = side;
    input.elementType = element; input.mapIndex = state->world.party.mapIndex;
    input.mapX = x; input.mapY = y; input.partyDirection = state->world.party.direction;
    input.liveProjectiles = &state->world.projectiles;
    input.liveExplosions = &state->world.explosions;
    input.suppressFluxcages = M11_GameView_GetEndgameDoNotDrawFluxcages(state);
    input.sourceBoundFluxcage =
        dm1_v1_viewport_runtime_fluxcage_source_bound_pc34(
            state->world.dungeon, state->world.things,
            &state->world.explosions, state->world.party.mapIndex, x, y);
    input.runtimeOrigin = DM1_V1_VIEWPORT_RUNTIME_ORIGIN_NEW_START_PC34;
    if (!dm1_v1_viewport_runtime_materialization_decide_pc34(&input, &decision)) return 0;
    if (outX) *outX = x; if (outY) *outY = y; if (outElement) *outElement = element;
    if (outProjectiles) *outProjectiles = decision.liveRenderableProjectileCount;
    if (outExplosions) *outExplosions = decision.liveExplosionCount;
    if (outProjectileGraphic) *outProjectileGraphic = decision.liveProjectileSubtype;
    if (outExplosionType) *outExplosionType = decision.liveExplosionType;
    return 1;
}

static int test_side_wall_draw_eligibility(const M11_GameViewState* state, int forward,
                                           int side, int* outLaneClear, int* outDraws) {
    int centerValid[3] = {0}, centerOpen[3] = {0}, centerDoor[3] = {0};
    int leftOpen[3] = {0}, rightOpen[3] = {0}, depth, element, wallLike = 0;
    DM1_ViewportLaneVisibilityReceiptPc34 visibility;
    if (!state || side == 0 || forward < 0) return 0;
    for (depth = 0; depth < 3; ++depth) {
        element = -1;
        (void)test_viewport_cell_class(state, depth + 1, 0, NULL, NULL, NULL,
            &element, NULL, NULL, &centerOpen[depth]);
        centerValid[depth] = element >= 0;
        centerDoor[depth] = element == DUNGEON_ELEMENT_DOOR;
        (void)test_viewport_cell_class(state, depth + 1, -1, NULL, NULL, NULL,
            NULL, NULL, NULL, &leftOpen[depth]);
        (void)test_viewport_cell_class(state, depth + 1, 1, NULL, NULL, NULL,
            NULL, NULL, NULL, &rightOpen[depth]);
    }
    visibility = dm1_viewport_3d_lane_visibility_from_cells_pc34(centerValid, centerOpen,
        centerDoor, leftOpen, rightOpen);
    if (!test_viewport_cell_class(state, forward, side, NULL, NULL, NULL,
            NULL, NULL, &wallLike, NULL)) return 0;
    if (outLaneClear) *outLaneClear =
        dm1_viewport_3d_side_lane_clear_from_visibility_pc34(&visibility, forward, side);
    if (outDraws) *outDraws = wallLike;
    return 1;
}

static int test_side_wall_runtime_blit(int forward, int side, int* outGraphic,
                                       int* outX, int* outY, int* outW, int* outH) {
    const DM1_ViewportWallDrawSpec* spec =
        dm1_viewport_3d_get_side_wall_draw_spec_for_rel(forward, side);
    if (!spec) return 0;
    if (outGraphic) *outGraphic = 93 + (int)spec->native_wall;
    if (outX) *outX = spec->runtime_dst_x; if (outY) *outY = spec->runtime_dst_y;
    if (outW) *outW = spec->runtime_width; if (outH) *outH = spec->runtime_height;
    return 1;
}

static int test_d1c_thieves_eye_mask_blit(int state, int* sx, int* sy, int* dx,
                                           int* dy, int* width, int* height) {
    DM1_CenterDoorBlitPc34 panels[2];
    if (dm1_v1_center_door_panel_blits_for_cell_pc34(0, state, 1, panels) <= 0) return 0;
    if (sx) *sx = panels[0].srcX; if (sy) *sy = panels[0].srcY;
    if (dx) *dx = panels[0].dstX; if (dy) *dy = panels[0].dstY;
    if (width) *width = panels[0].width; if (height) *height = panels[0].height;
    return 1;
}

static int test_center_door_panel_blit(int depth, int state, int vertical, int index,
                                       int* sx, int* sy, int* dx, int* dy, int* width, int* height) {
    DM1_CenterDoorBlitPc34 panels[2];
    int count = dm1_v1_center_door_panel_blits_for_cell_pc34(depth, state, vertical, panels);
    if (index < 0) return count;
    if (count <= 0 || index >= count) return 0;
    if (sx) *sx = panels[index].srcX; if (sy) *sy = panels[index].srcY;
    if (dx) *dx = panels[index].dstX; if (dy) *dy = panels[index].dstY;
    if (width) *width = panels[index].width; if (height) *height = panels[index].height;
    return 1;
}

static int test_side_door_panel_blit(int forward, int side, int state, int vertical, int index,
                                     int* sx, int* sy, int* dx, int* dy, int* width, int* height) {
    DM1_SideDoorRenderPlanPc34 plan;
    DM1_SideDoorBlitPc34 panels[2];
    int count;
    if (!dm1_v1_side_door_render_plan_for_rel_pc34(forward, side, &plan)) return 0;
    count = dm1_v1_side_door_panel_blits_for_draw_pc34(&plan, state, vertical, panels);
    if (index < 0) return count;
    if (count <= 0 || index >= count) return 0;
    if (sx) *sx = panels[index].srcX; if (sy) *sy = panels[index].srcY;
    if (dx) *dx = panels[index].dstX; if (dy) *dy = panels[index].dstY;
    if (width) *width = panels[index].width; if (height) *height = panels[index].height;
    return 1;
}

static int test_wall_ornament_flip(int viewWallIndex) {
    return (viewWallIndex < 0 || viewWallIndex >= 13) ? -1 :
        dm1_v1_wall_ornament_flip_horizontal_pc34(viewWallIndex);
}

static void mark_raw_object_slots_unused_for_test(unsigned char* raw, int count) {
    int i;
    for (i = 0; i < count; ++i) {
        raw[i * 4 + 0] = 0xFFu;
        raw[i * 4 + 1] = 0xFFu;
        raw[i * 4 + 2] = 0;
        raw[i * 4 + 3] = 0;
    }
}

static unsigned short object_next_for_test(
    const struct DungeonThings_Compat* things,
    unsigned short thing) {
    int type = THING_GET_TYPE(thing);
    int index = THING_GET_INDEX(thing);
    switch (type) {
        case THING_TYPE_WEAPON:
            return things->weapons[index].next;
        case THING_TYPE_ARMOUR:
            return things->armours[index].next;
        case THING_TYPE_JUNK:
            return things->junks[index].next;
        default:
            return THING_ENDOFLIST;
    }
}

static int is_melee_action_index(unsigned char actionIndex) {
    int damageFactor;
    if (actionIndex == DM1_ACTION_BLOCK) return 0;
    damageFactor = dm1_v1_graphic560_action_damage_factor_get_pc34(
        (int)actionIndex);
    return damageFactor > 0;
}

static unsigned char action_disabled_ticks_for_test(unsigned char actionIndex) {
    int ticks = dm1_v1_graphic560_action_disabled_ticks_get_pc34(actionIndex);
    return ticks < 0 ? 0u : (unsigned char)ticks;
}

static void assert_public_c11_deadline(const M11_GameViewState* state,
                                      uint32_t commandTime, int duration) {
    int count = 0;
    ASSERT_EQ(state->world.gameTick, commandTime + 1u,
              "public StopWaiting opens exactly the next input time");
    for (int i = 0; i < state->world.timeline.count; ++i) {
        const struct TimelineEvent_Compat* event = &state->world.timeline.events[i];
        if (event->kind != TIMELINE_EVENT_ENABLE_CHAMPION_ACTION ||
            event->aux0 != DM1_EVENT_ENABLE_CHAMPION_ACTION ||
            event->aux2 != DM1_EVENT_ENABLE_CHAMPION_ACTION || event->aux4 != 0)
            continue;
        ++count;
        ASSERT_EQ(event->fireAtTick, commandTime + (uint32_t)duration,
                  "actual native C11 stores command T plus source duration");
    }
    ASSERT_EQ(count, 1, "exactly one native C11 owns the public action lock");
}

static void test_melee_contact_gate_reads_g0492_with_block_exception(void) {
    ASSERT_EQ(dm1_v1_graphic560_action_damage_factor_get_pc34(DM1_ACTION_BLOCK),
              15,
              "source G0492 gives BLOCK a damage factor");
    ASSERT_EQ(is_melee_action_index(DM1_ACTION_BLOCK), 0,
              "BLOCK is excluded from F0402 melee-contact routing");
    ASSERT_EQ(dm1_v1_graphic560_action_damage_factor_get_pc34(DM1_ACTION_PARRY),
              8,
              "source G0492 gives PARRY a damage factor");
    ASSERT_EQ(is_melee_action_index(DM1_ACTION_PARRY), 1,
              "PARRY remains in the F0402 melee-contact routing");
    ASSERT_EQ(dm1_v1_graphic560_action_damage_factor_get_pc34(DM1_ACTION_DISRUPT),
              55,
              "source G0492 gives DISRUPT a damage factor");
    ASSERT_EQ(is_melee_action_index(DM1_ACTION_DISRUPT), 1,
              "DISRUPT remains in the F0402 melee-contact routing");
    ASSERT_EQ(dm1_v1_graphic560_action_damage_factor_get_pc34(DM1_ACTION_SHOOT),
              0,
              "source G0492 keeps SHOOT outside melee-contact routing");
    ASSERT_EQ(is_melee_action_index(DM1_ACTION_SHOOT), 0,
              "SHOOT remains a bounded non-melee F0407 action");
}

static void test_projectile_action_required_mana_uses_g0496_route(void) {
    DM1_ActionXpRoute route;

    ASSERT_EQ(dm1_v1_action_xp_route(DM1_ACTION_FIREBALL, &route), 1,
              "FIREBALL has a source G0496 route");
    ASSERT_EQ(route.skillIndex, DM1_SKILL_IDX_FIRE,
              "FIREBALL required mana uses G0496 Fire skill");
    ASSERT_EQ(dm1_v1_action_xp_route(DM1_ACTION_SPIT, &route), 1,
              "SPIT has a source G0496 route");
    ASSERT_EQ(route.skillIndex, DM1_SKILL_IDX_FIRE,
              "SPIT required mana uses G0496 Fire skill");
    ASSERT_EQ(dm1_v1_action_xp_route(DM1_ACTION_DISPELL, &route), 1,
              "DISPELL has a source G0496 route");
    ASSERT_EQ(route.skillIndex, DM1_SKILL_IDX_AIR,
              "DISPELL required mana uses G0496 Air skill");
    ASSERT_EQ(dm1_v1_action_xp_route(DM1_ACTION_LIGHTNING, &route), 1,
              "LIGHTNING has a source G0496 route");
    ASSERT_EQ(route.skillIndex, DM1_SKILL_IDX_AIR,
              "LIGHTNING required mana uses G0496 Air skill");
    ASSERT_EQ(dm1_v1_action_xp_route(DM1_ACTION_INVOKE, &route), 1,
              "INVOKE has a source G0496 route");
    ASSERT_EQ(route.skillIndex, DM1_SKILL_IDX_WIZARD,
              "INVOKE required mana uses G0496 Wizard skill");
}

/* SDL's CDDA stream retains userdata=&state.audioState even without a
 * playing track. Fixture states therefore have static lifetime, and the
 * previous audio owner is closed before any state is initialized/reseeded.
 * Do not shut down the whole view: many worlds borrow stack Thing banks. */
static M11_AudioState* g_fixture_audio_owner;

static void close_fixture_audio(void) {
    if (g_fixture_audio_owner) {
        M11_Audio_Shutdown(g_fixture_audio_owner);
        g_fixture_audio_owner = NULL;
    }
}

static void init_fixture_state(M11_GameViewState* state) {
    close_fixture_audio();
    memset(state, 0, sizeof(*state));
    M11_GameView_Init(state);
    g_fixture_audio_owner = &state->audioState;
}

static void seed_state(M11_GameViewState* state,
                       unsigned short stamina,
                       unsigned int tick) {
    init_fixture_state(state);
    state->active = 1;
    state->world.gameTick = tick;
    state->world.party.championCount = 1;
    state->world.party.champions[0].present = 1;
    state->world.party.champions[0].hp.current = 100;
    state->world.party.champions[0].hp.maximum = 100;
    state->world.party.champions[0].stamina.current = stamina;
    state->world.party.champions[0].stamina.maximum = 100;
    state->world.party.champions[0].food = -1;
    state->world.party.champions[0].water = -1;
    state->world.party.champions[0].inventory[CHAMPION_SLOT_ACTION_HAND] =
        THING_NONE;
    state->world.party.champions[0].actionIndex = 255;
    state->world.party.champions[0].name[0] = 'H';
    state->world.party.champions[0].name[1] = 'A';
    state->world.party.champions[0].name[2] = 'L';
    state->world.party.champions[0].name[3] = 'K';
}

static void attach_fluxcage_c15_source_fixture(
    M11_GameViewState* state,
    struct DungeonDatState_Compat* dungeon,
    struct DungeonMapDesc_Compat maps[1],
    struct DungeonMapTiles_Compat tiles[1],
    unsigned char* squareData,
    unsigned short* squareFirstThings,
    unsigned short* columnsCumulativeSquareFirstThingCount,
    struct DungeonThings_Compat* things,
    struct DungeonExplosion_Compat* explosions,
    unsigned char* rawExplosions,
    int width,
    int height)
{
    int i;
    memset(dungeon, 0, sizeof(*dungeon));
    memset(maps, 0, sizeof(*maps));
    memset(tiles, 0, sizeof(*tiles));
    memset(things, 0, sizeof(*things));
    memset(explosions, 0, 2u * sizeof(*explosions));
    memset(rawExplosions, 0xff, 8u);
    for (i = 0; i < width * height; ++i) {
        squareData[i] = square_for_test(DUNGEON_ELEMENT_CORRIDOR, 0);
        squareFirstThings[i] = THING_ENDOFLIST;
    }
    /* F0514 inserts a C15 only in the compact PC34 SFT representation.
     * Reserve the final sentinel and provide a real cumulative-column base. */
    squareFirstThings[width * height] = THING_NONE;
    for (i = 0; i < width; ++i) {
        columnsCumulativeSquareFirstThingCount[i] = 0;
    }
    dungeon->header.mapCount = 1;
    dungeon->maps = maps;
    dungeon->tiles = tiles;
    dungeon->tilesLoaded = 1;
    dungeon->columnsCumulativeSquareFirstThingCount =
        columnsCumulativeSquareFirstThingCount;
    dungeon->dungeonColumnCount = width;
    maps[0].width = (unsigned char)width;
    maps[0].height = (unsigned char)height;
    tiles[0].squareData = squareData;
    tiles[0].squareCount = width * height;
    things->loaded = 1;
    things->squareFirstThings = squareFirstThings;
    things->squareFirstThingCount = width * height + 1;
    things->explosions = explosions;
    things->explosionCount = 2;
    things->thingCounts[THING_TYPE_EXPLOSION] = 2;
    things->rawThingData[THING_TYPE_EXPLOSION] = rawExplosions;
    explosions[0].next = THING_NONE;
    explosions[1].next = THING_NONE;
    state->world.dungeon = dungeon;
    state->world.things = things;
}

static void test_melee_action_row_uses_auto_target_and_action_index(void) {
    static M11_GameViewState state;
    struct DungeonDatState_Compat dungeon;
    struct DungeonMapDesc_Compat maps[1];
    struct DungeonMapTiles_Compat tiles[1];
    unsigned char squareData[9];
    unsigned short squareFirstThings[1];
    struct DungeonThings_Compat things;
    struct DungeonWeapon_Compat weapons[1];
    struct DungeonGroup_Compat groups[1];
    unsigned char actions[3];
    int meleeRow = -1;
    int damageEmission = -1;
    int i;

    seed_state(&state, 100, 7);
    memset(&dungeon, 0, sizeof(dungeon));
    memset(maps, 0, sizeof(maps));
    memset(tiles, 0, sizeof(tiles));
    memset(squareData, 0, sizeof(squareData));
    memset(squareFirstThings, 0, sizeof(squareFirstThings));
    memset(&things, 0, sizeof(things));
    memset(weapons, 0, sizeof(weapons));
    memset(groups, 0, sizeof(groups));

    dungeon.header.mapCount = 1;
    dungeon.maps = maps;
    dungeon.tiles = tiles;
    dungeon.tilesLoaded = 1;
    maps[0].width = 3;
    maps[0].height = 3;
    tiles[0].squareData = squareData;
    tiles[0].squareCount = 9;
    squareData[(2 * 3) + 1] = DUNGEON_SQUARE_MASK_THING_LIST;
    squareFirstThings[0] = make_thing(THING_TYPE_GROUP, 0);
    state.world.dungeon = &dungeon;
    state.world.party.mapIndex = 0;
    state.world.partyMapIndex = 0;
    state.world.party.mapX = 1;
    state.world.party.mapY = 1;
    state.world.party.direction = 1;
    state.world.party.activeChampionIndex = 0;

    weapons[0].type = 8; /* Dagger: source ActionSet contains melee rows. */
    state.world.party.champions[0].inventory[CHAMPION_SLOT_ACTION_HAND] =
        make_thing(THING_TYPE_WEAPON, 0);
    state.world.party.champions[0].attributes[CHAMPION_ATTR_STRENGTH] = 100;
    state.world.party.champions[0].attributes[CHAMPION_ATTR_DEXTERITY] = 100;
    state.world.party.champions[0].attributes[CHAMPION_ATTR_VITALITY] = 100;
    state.world.lifecycle.champions[0]
        .skills20[DM1_SKILL_IDX_FIGHTER].experience = 500;
    state.world.lifecycle.champions[0]
        .skills20[DM1_SKILL_IDX_SWING].experience = 500;

    groups[0].next = THING_ENDOFLIST;
    groups[0].creatureType = 0;
    groups[0].count = 0;
    groups[0].health[0] = 200;
    groups[0].cells = 0xFF;
    things.loaded = 1;
    things.squareFirstThings = squareFirstThings;
    things.squareFirstThingCount = 1;
    things.weapons = weapons;
    things.weaponCount = 1;
    things.groups = groups;
    things.groupCount = 1;
    state.world.things = &things;

    ASSERT_EQ(M11_GameView_SetActingChampion(&state, 0), 1,
              "dagger champion opens action menu");
    ASSERT_EQ(M11_GameView_GetActingActionIndices(&state, actions), 1,
              "dagger action menu resolves source action rows");
    for (i = 0; i < 3; ++i) {
        if (is_melee_action_index(actions[i])) {
            meleeRow = i;
            break;
        }
    }
    ASSERT_EQ(meleeRow >= 0, 1, "dagger action menu exposes a melee row");
    if (meleeRow < 0) return;
    ASSERT_EQ(M11_GameView_TriggerActionRow(&state, meleeRow), 1,
              "melee action row commits attack tick");

    for (i = 0; i < state.lastTickResult.emissionCount; ++i) {
        if (state.lastTickResult.emissions[i].kind == EMIT_DAMAGE_DEALT) {
            damageEmission = i;
            break;
        }
    }
    ASSERT_EQ(damageEmission >= 0, 1,
              "melee action row emits live damage result");
    if (damageEmission >= 0) {
        ASSERT_EQ(state.lastTickResult.emissions[damageEmission].payload[1], 0,
                  "M11 melee row uses M10 front-square auto group target");
    }
    ASSERT_EQ(M11_GameView_GetActingChampionOrdinal(&state), 0,
              "F0391 clears acting champion after melee action");
}

static int run_melee_action_row_target_case(int initialHealth, int actor, int* outDamage) {
    static M11_GameViewState state;
    struct DungeonDatState_Compat dungeon;
    struct DungeonMapDesc_Compat maps[1];
    struct DungeonMapTiles_Compat tiles[1];
    unsigned char squareData[9];
    unsigned short squareFirstThings[1];
    struct DungeonThings_Compat things;
    struct DungeonWeapon_Compat weapons[1];
    struct DungeonGroup_Compat groups[1];
    unsigned char actions[3];
    int meleeRow = -1;
    int damageEmission = -1;
    int logBefore;
    int logAfter;
    int damageLogSeen = 0;
    int damageDealt = 0;
    int i;

    seed_state(&state, 100, 7);
    memset(&dungeon, 0, sizeof(dungeon));
    memset(maps, 0, sizeof(maps));
    memset(tiles, 0, sizeof(tiles));
    memset(squareData, 0, sizeof(squareData));
    memset(squareFirstThings, 0, sizeof(squareFirstThings));
    memset(&things, 0, sizeof(things));
    memset(weapons, 0, sizeof(weapons));
    memset(groups, 0, sizeof(groups));

    dungeon.header.mapCount = 1;
    dungeon.maps = maps;
    dungeon.tiles = tiles;
    dungeon.tilesLoaded = 1;
    maps[0].width = 3;
    maps[0].height = 3;
    tiles[0].squareData = squareData;
    tiles[0].squareCount = 9;
    squareData[(2 * 3) + 1] = DUNGEON_SQUARE_MASK_THING_LIST;
    squareFirstThings[0] = make_thing(THING_TYPE_GROUP, 0);
    state.world.dungeon = &dungeon;
    state.world.party.mapIndex = 0;
    state.world.partyMapIndex = 0;
    state.world.party.mapX = 1;
    state.world.party.mapY = 1;
    /* Bounded RAM combat fixture, not original-media parity evidence.
     * MENU.C F0407:1263-1269 chooses actor weapon/facing independently
     * of the leader. MENU.C:1031-1041 permits actor cell2 facing south
     * (relative front cell0) in a complete four-champion formation. */
    if (actor != 0) {
        for (int slot = 1; slot < 4; ++slot) {
            state.world.party.champions[slot] = state.world.party.champions[0];
            state.world.party.champions[slot].cell = slot;
        }
        state.world.party.champions[2].cell = 3;
        state.world.party.champions[0].direction = 1;
        state.world.party.champions[0].cell = 0;
        state.world.party.champions[actor].cell = 2;
    }
    state.world.party.championCount = actor + 1;
    state.world.party.direction = 1; /* Party east: front square is empty. */
    state.world.party.activeChampionIndex = 0;
    state.world.party.champions[actor].direction = 2; /* Champion south. */

    weapons[0].type = 8;
    state.world.party.champions[actor].inventory[CHAMPION_SLOT_ACTION_HAND] =
        make_thing(THING_TYPE_WEAPON, 0);
    state.world.party.champions[actor].attributes[CHAMPION_ATTR_STRENGTH] = 100;
    state.world.party.champions[actor].attributes[CHAMPION_ATTR_DEXTERITY] = 100;
    state.world.party.champions[actor].attributes[CHAMPION_ATTR_VITALITY] = 100;
    state.world.lifecycle.champions[actor]
        .skills20[DM1_SKILL_IDX_FIGHTER].experience = 500;
    state.world.lifecycle.champions[actor]
        .skills20[DM1_SKILL_IDX_SWING].experience = 500;

    groups[0].next = THING_ENDOFLIST;
    groups[0].creatureType = 0;
    groups[0].count = 0;
    groups[0].health[0] = initialHealth;
    groups[0].cells = 0xFF;
    things.loaded = 1;
    things.squareFirstThings = squareFirstThings;
    things.squareFirstThingCount = 1;
    things.weapons = weapons;
    things.weaponCount = 1;
    things.groups = groups;
    things.groupCount = 1;
    state.world.things = &things;

    ASSERT_EQ(M11_GameView_SetActingChampion(&state, actor), 1,
              "champion-facing melee fixture opens action menu");
    ASSERT_EQ(M11_GameView_GetActingActionIndices(&state, actions), 1,
              "champion-facing melee fixture resolves source action rows");
    for (i = 0; i < 3; ++i) {
        if (is_melee_action_index(actions[i])) {
            meleeRow = i;
            break;
        }
    }
    ASSERT_EQ(meleeRow >= 0, 1,
              "champion-facing fixture exposes a melee row");
    if (meleeRow < 0) return -1;
    logBefore = M11_GameView_GetMessageLogCount(&state);
    ASSERT_EQ(M11_GameView_TriggerActionRow(&state, meleeRow), 1,
              "melee action row uses champion-facing F0407 target");

    for (i = 0; i < state.lastTickResult.emissionCount; ++i) {
        if (state.lastTickResult.emissions[i].kind == EMIT_DAMAGE_DEALT) {
            damageEmission = i;
            damageDealt = state.lastTickResult.emissions[i].payload[2];
            break;
        }
    }
    ASSERT_EQ(damageEmission >= 0, 1,
              "champion-facing melee row emits live damage result");
    if (damageEmission >= 0) {
        ASSERT_EQ(state.lastTickResult.emissions[damageEmission].payload[0], actor,
                  "resolved combat receipt belongs to the acting champion");
        ASSERT_EQ(state.lastTickResult.emissions[damageEmission].payload[1], 0,
                  "champion-facing melee row targets the south group");
        ASSERT_EQ(damageDealt > 0, 1,
                  "live F0231 emission carries positive damage");
    }
    ASSERT_EQ(groups[0].health[0] < initialHealth, 1,
              "champion-facing melee row damages the south group");
    ASSERT_EQ(initialHealth - groups[0].health[0],
              damageDealt > initialHealth ? initialHealth : damageDealt,
              "live F0231 damage emission matches group HP writeback");
    /* ReDMCSB: PROJEXPL.C F0231 lines 1531-1536 writes creature damage
     * before returning the positive damage value; MENU.C F0390 lines
     * 779-783 draws G0513 action damage through F0385 on the next action
     * area refresh.  M11 presents that same positive tick emission as the
     * DAMAGE log plus C014 creature-hit overlay. */
    logAfter = M11_GameView_GetMessageLogCount(&state);
    ASSERT_EQ(logAfter >= logBefore + 2, 1,
              "live F0407/F0231 action writes action cue and damage feedback");
    for (i = 0; i < logAfter - logBefore; ++i) {
        const char* entry = M11_GameView_GetMessageLogEntry(&state, i);
        if (entry && strstr(entry, "DAMAGE ") && strstr(entry, " DEALT")) {
            damageLogSeen = 1;
            break;
        }
    }
    ASSERT_EQ(damageLogSeen, 1,
              "live F0231 positive damage reaches the M11 DAMAGE feedback log");
    ASSERT_EQ(M11_GameView_GetCreatureHitOverlayTimer(&state) > 0, 1,
              "live F0231 positive damage arms the C014 hit overlay");
    ASSERT_EQ(state.world.party.direction, 1,
              "melee action does not rewrite party direction");
    ASSERT_EQ(state.world.party.champions[actor].direction, 2,
              "melee action preserves champion direction");
    ASSERT_EQ(state.world.party.activeChampionIndex, 0,
              "resolved combat never replaces the party leader");
    if (actor != 0) {
        ASSERT_EQ(state.world.party.champions[0].direction, 1,
                  "non-acting leader retains independent facing");
        ASSERT_EQ(state.world.party.champions[0].actionIndex, 255,
                  "non-acting leader receives no action");
        for (int skill = 0; skill < 20; ++skill)
            ASSERT_EQ(state.world.lifecycle.champions[0]
                          .skills20[skill].experience, 0,
                      "non-acting leader receives no combat XP in any skill");
    }
    *outDamage = damageDealt;
    if (initialHealth == 1) {
        int killReceipt = 0;
        ASSERT_EQ(groups[0].health[0], 0,
                  "one-health target is killed by the action");
        for (int e = 0; e < state.lastTickResult.emissionCount; ++e)
            if (state.lastTickResult.emissions[e].kind == EMIT_KILL_NOTIFY) killReceipt = 1;
        ASSERT_EQ(killReceipt, 1, "fatal action exercises M11 kill-notification dispatch");
    }
    /* A dagger can select STAB (Ninja), so checking Fighter alone would
     * make the no-duplicate-XP comparison vacuous. Include all 20 skills. */
    int totalXp = 0;
    for (int skill = 0; skill < 20; ++skill)
        totalXp += state.world.lifecycle.champions[actor].skills20[skill].experience;
    return totalXp;
}

static void test_melee_action_row_targets_pref0407_champion_direction(void) {
    for (int actor = 0; actor < 4; actor += 3) {
        int survivingDamage = 0, killingDamage = 0;
        int survivingXp = run_melee_action_row_target_case(200, actor, &survivingDamage);
        int killingXp = run_melee_action_row_target_case(1, actor, &killingDamage);
        ASSERT_EQ(survivingXp > 1000, 1, "successful attack awards XP to its actor");
        /* F0231 awards calculated-damage XP, not a second kill reward. */
        ASSERT_EQ(killingDamage, survivingDamage, "same seed produces same calculated damage");
        ASSERT_EQ(killingXp, survivingXp, "kill notification must not add a second XP reward");
    }
}

static void test_melee_action_row_closed_door_targets_pref0407_champion_direction(void) {
    static M11_GameViewState state;
    struct DungeonDatState_Compat dungeon;
    struct DungeonMapDesc_Compat maps[1];
    struct DungeonMapTiles_Compat tiles[1];
    unsigned char squareData[9];
    unsigned short squareFirstThings[1];
    struct DungeonThings_Compat things;
    struct DungeonWeapon_Compat weapons[1];
    struct DungeonDoor_Compat doors[1];
    unsigned char rawWeapon[4] = {0xfe,0xff,2,0};
    unsigned char rawDoor[4] = {0xfe,0xff,0,1};
    unsigned char actions[3];
    int swingRow = -1;
    int sawDestruction = 0;
    int sawThud = 0;
    int i;

    seed_state(&state, 100, 7);
    memset(&dungeon, 0, sizeof(dungeon));
    memset(maps, 0, sizeof(maps));
    memset(tiles, 0, sizeof(tiles));
    memset(squareData, 0, sizeof(squareData));
    memset(squareFirstThings, 0, sizeof(squareFirstThings));
    memset(&things, 0, sizeof(things));
    memset(weapons, 0, sizeof(weapons));
    memset(doors, 0, sizeof(doors));

    dungeon.header.mapCount = 1;
    dungeon.maps = maps;
    dungeon.tiles = tiles;
    dungeon.tilesLoaded = 1;
    maps[0].width = 3;
    maps[0].height = 3;
    maps[0].doorSet0 = 1; /* Wooden door, defense 42 in G0254. */
    tiles[0].squareData = squareData;
    tiles[0].squareCount = 9;
    squareData[(1 * 3) + 2] =
        square_for_test(DUNGEON_ELEMENT_DOOR,
                        DUNGEON_SQUARE_MASK_THING_LIST | 4);
    squareFirstThings[0] = make_thing(THING_TYPE_DOOR, 0);

    state.world.dungeon = &dungeon;
    state.world.party.mapIndex = 0;
    state.world.partyMapIndex = 0;
    state.world.party.mapX = 1;
    state.world.party.mapY = 1;
    state.world.party.direction = 1; /* Party east: no door in front. */
    state.world.party.activeChampionIndex = 0;
    state.world.party.champions[0].direction = 2; /* Champion south. */
    state.world.party.champions[0].inventory[CHAMPION_SLOT_ACTION_HAND] =
        make_thing(THING_TYPE_WEAPON, 0);
    state.world.party.champions[0].attributes[CHAMPION_ATTR_STRENGTH] = 100;
    state.world.party.champions[0].attributes[CHAMPION_ATTR_DEXTERITY] = 100;
    state.world.party.champions[0].attributes[CHAMPION_ATTR_VITALITY] = 100;
    state.world.lifecycle.champions[0]
        .skills20[DM1_SKILL_IDX_FIGHTER].experience = 500;
    state.world.lifecycle.champions[0]
        .skills20[DM1_SKILL_IDX_SWING].experience = 500;

    weapons[0].type = 2; /* ActionSet 5: SWING. */
    weapons[0].next = THING_ENDOFLIST;
    doors[0].next = THING_ENDOFLIST;
    doors[0].type = 0;
    doors[0].meleeDestructible = 1;
    things.loaded = 1;
    things.squareFirstThings = squareFirstThings;
    things.squareFirstThingCount = 1;
    things.weapons = weapons;
    things.weaponCount = 1;
    things.thingCounts[THING_TYPE_WEAPON] = 1;
    things.rawThingData[THING_TYPE_WEAPON] = rawWeapon;
    things.doors = doors;
    things.doorCount = 1;
    things.thingCounts[THING_TYPE_DOOR] = 1;
    things.rawThingData[THING_TYPE_DOOR] = rawDoor;
    state.world.things = &things;

    ASSERT_EQ(M11_GameView_SetActingChampion(&state, 0), 1,
              "champion-facing door fixture opens action menu");
    ASSERT_EQ(M11_GameView_GetActingActionIndices(&state, actions), 1,
              "champion-facing door fixture resolves source action rows");
    for (i = 0; i < 3; ++i) {
        if (actions[i] == DM1_ACTION_SWING) {
            swingRow = i;
            break;
        }
    }
    ASSERT_EQ(swingRow >= 0, 1,
              "champion-facing door fixture exposes SWING row");
    if (swingRow < 0) return;

    /* F0721 sorts new C20/C02 ahead of this existing native-format future
     * traffic. An old-count..new-count scan sees only the displaced rows. */
    for (i = 0; i < 2; ++i) {
        struct TimelineEvent_Compat prior;
        memset(&prior, 0, sizeof(prior));
        prior.kind = TIMELINE_EVENT_PLAY_SOUND;
        prior.fireAtTick = 47u + (unsigned)i;
        prior.mapX = 1; prior.mapY = 2;
        prior.aux0 = DM1_SND_WOODEN_THUD;
        prior.aux2 = DM1_EVENT_PLAY_SOUND; prior.aux4 = 10;
        ASSERT_EQ(F0721_TIMELINE_Schedule_Compat(&state.world.timeline, &prior), 1,
                  "future native C20 traffic precedes the door command");
    }
    ASSERT_EQ(M11_GameView_TriggerActionRow(&state, swingRow), 1,
              "SWING row uses champion-facing F0407 door target");
    ASSERT_EQ(state.world.gameTick, 8,
              "closed-door branch ends input once despite sorted timeline insertion");
    ASSERT_EQ(state.actionDisabledTicks[0], 5,
              "source closed-door six-tick lock has five ticks left at next input phase");
    ASSERT_EQ(state.lastTickResult.closedDoorMelee.valid, 1,
              "current command retains its authoritative closed-door receipt");

    /* ReDMCSB MENU.C F0407 lines 1266-1275 computes L1251/L1252 from
     * Champion.Direction, then lines 1308-1317 route SWING against a
     * closed door through F0232. */
    for (i = 0; i < state.world.timeline.count; ++i) {
        const struct TimelineEvent_Compat* event = &state.world.timeline.events[i];
        if (event->kind == TIMELINE_EVENT_DOOR_DESTRUCTION &&
            event->mapX == 1 && event->mapY == 2 &&
            (int)event->fireAtTick == 9) {
            sawDestruction = 1;
        }
        /* MENU.C F0407:1316 requests the delayed wooden thud at the
         * PARTY square, independently of the champion-facing door target. */
        if (event->kind == TIMELINE_EVENT_PLAY_SOUND &&
            event->mapX == 1 && event->mapY == 1 &&
            event->aux0 == DM1_SND_WOODEN_THUD &&
            event->aux2 == DM1_EVENT_PLAY_SOUND && event->aux4 == 10 &&
            (int)event->fireAtTick == 8) {
            sawThud = 1;
        }
    }
    ASSERT_EQ(sawDestruction, 1,
              "champion-facing SWING schedules south door destruction");
    ASSERT_EQ(sawThud, 1,
              "champion-facing SWING schedules canonical thud at party square");
    ASSERT_EQ((squareData[(1 * 3) + 2] & 0x07), 4,
              "F0232 door destruction remains scheduled before dispatch");

    {
        struct TickResult_Compat dispatchResult;
        memset(&dispatchResult, 0, sizeof(dispatchResult));
        state.world.gameTick = 9;
        ASSERT_EQ(F0887_ORCH_DispatchTimelineEvents_Compat(
                      &state.world, &dispatchResult),
                  2,
                  "scheduled champion-facing door thud and destruction dispatch");
        ASSERT_EQ((squareData[(1 * 3) + 2] & 0x07), 5,
                  "scheduled champion-facing door destruction hits south door");
    }
    ASSERT_EQ(state.world.party.direction, 1,
              "door melee action does not rewrite party direction");
    ASSERT_EQ(state.world.party.champions[0].direction, 2,
              "door melee action preserves champion direction");
}

static void test_closed_door_receipt_rejects_unrelated_thuds(void)
{
    static M11_GameViewState state;
    struct DungeonDatState_Compat dungeon;
    struct DungeonMapDesc_Compat map;
    struct DungeonMapTiles_Compat tiles;
    struct DungeonThings_Compat things;
    struct DungeonWeapon_Compat weapon;
    struct DungeonDoor_Compat door;
    unsigned char squares[9], rawWeapon[4], rawDoor[4], actions[3];
    unsigned short head[1], columns[3] = {0,0,1};
    /* Cases: unbreakable melee target, weak attack below iron defense,
     * empty champion-facing front with either native or generic old thud. */
    for (int kind = 0; kind < 4; ++kind) {
        struct RngState_Compat oracle;
        int row=-1, newThuds=0, destruction=0, oldThuds=0;
        int expectedCost;
        seed_state(&state, 100, 17);
        /* Bind the live DM1 F0407 source owner. Generic diagnostic views
         * deliberately use their independent cost model without F0028. */
        state.sourceKind=M11_GAME_SOURCE_DIRECT_DUNGEON;
        strcpy(state.sourceId,"dm1");
        memset(&dungeon,0,sizeof(dungeon)); memset(&map,0,sizeof(map));
        memset(&tiles,0,sizeof(tiles)); memset(&things,0,sizeof(things));
        memset(&weapon,0,sizeof(weapon)); memset(&door,0,sizeof(door));
        memset(squares,0x20,sizeof(squares)); memset(rawWeapon,0,sizeof(rawWeapon));
        memset(rawDoor,0,sizeof(rawDoor));
        dungeon.loaded=dungeon.tilesLoaded=1; dungeon.header.mapCount=1;
        dungeon.maps=&map; dungeon.tiles=&tiles;
        dungeon.columnsCumulativeSquareFirstThingCount=columns; dungeon.dungeonColumnCount=3;
        map.width=map.height=3; map.doorSet0=kind==1?2:1;
        tiles.squareData=squares; tiles.squareCount=9;
        squares[5]=square_for_test(DUNGEON_ELEMENT_DOOR,DUNGEON_SQUARE_MASK_THING_LIST|4);
        head[0]=make_thing(THING_TYPE_DOOR,0);
        door.next=THING_ENDOFLIST; door.meleeDestructible=kind!=0;
        weapon.next=THING_ENDOFLIST; weapon.type=2;
        rawWeapon[0]=rawDoor[0]=0xfe; rawWeapon[1]=rawDoor[1]=0xff;
        rawWeapon[2]=2; rawDoor[3]=(unsigned char)(door.meleeDestructible?1:0);
        things.loaded=1; things.squareFirstThings=head; things.squareFirstThingCount=1;
        things.doors=&door; things.doorCount=things.thingCounts[THING_TYPE_DOOR]=1;
        things.weapons=&weapon; things.weaponCount=things.thingCounts[THING_TYPE_WEAPON]=1;
        things.rawThingData[THING_TYPE_DOOR]=rawDoor;
        things.rawThingData[THING_TYPE_WEAPON]=rawWeapon;
        state.world.dungeon=&dungeon; state.world.things=&things;
        state.world.party.mapIndex=state.world.partyMapIndex=0;
        state.world.party.mapX=state.world.party.mapY=1;
        state.world.party.direction=1;
        state.world.party.champions[0].direction=kind<2?2:1;
        state.world.party.champions[0].inventory[CHAMPION_SLOT_ACTION_HAND]=make_thing(THING_TYPE_WEAPON,0);
        state.world.party.champions[0].attributes[CHAMPION_ATTR_STRENGTH]=100;
        state.world.party.champions[0].attributes[CHAMPION_ATTR_VITALITY]=100;
        for(int i=0;i<2;++i) {
            struct TimelineEvent_Compat old;
            memset(&old,0,sizeof(old)); old.kind=TIMELINE_EVENT_PLAY_SOUND;
            old.fireAtTick=57u+(unsigned)i; old.mapX=1; old.mapY=2;
            old.aux0=DM1_SND_WOODEN_THUD;
            if(kind!=3) { old.aux2=DM1_EVENT_PLAY_SOUND; old.aux4=10; }
            ASSERT_EQ(F0721_TIMELINE_Schedule_Compat(&state.world.timeline,&old),1,
                      "unrelated future thuds enter native sorted queue");
        }
        ASSERT_EQ(M11_GameView_SetActingChampion(&state,0),1,
                  "door receipt control opens actual action menu");
        ASSERT_EQ(M11_GameView_GetActingActionIndices(&state,actions),1,
                  "door receipt control reads source action rows");
        for(int i=0;i<3;++i) if(actions[i]==DM1_ACTION_SWING) row=i;
        ASSERT_EQ(row>=0,1,"door receipt control exposes SWING");
        if(row<0) continue;
        oracle=state.world.masterRng;
        expectedCost=dm1_v1_graphic560_action_stamina_get_pc34(DM1_ACTION_SWING)+
            F0732_COMBAT_RngRandom_Compat(&oracle,2);
        /* MENU.C:1272 F0407 stamina draw precedes F0312:1266's one
         * strength draw on a closed door; empty-front F0402 has none. */
        if(kind<2) (void)F0732_COMBAT_RngRandom_Compat(&oracle,16);
        (void)M11_GameView_TriggerActionRow(&state,row);
        ASSERT_EQ(state.world.gameTick,kind<2?18:17,
                  "only actual closed-door branch closes input; old thuds prove no action");
        ASSERT_EQ(state.lastTickResult.closedDoorMelee.valid,kind<2,
                  "only current authenticated closed door publishes performed receipt");
        ASSERT_EQ(state.world.party.champions[0].stamina.current,100-expectedCost,
                  "door receipt does not duplicate or omit source action stamina tail");
        ASSERT_EQ(state.world.masterRng.seed,oracle.seed,
                  "door receipt preserves exact source stamina and conditional F0312 RNG");
        if(kind<2) ASSERT_EQ(state.actionDisabledTicks[0],5,
                  "failed F0232 still performs full six-tick door disable");
        for(int i=0;i<state.world.timeline.count;++i) {
            const struct TimelineEvent_Compat* e=&state.world.timeline.events[i];
            destruction+=e->kind==TIMELINE_EVENT_DOOR_DESTRUCTION;
            newThuds+=e->kind==TIMELINE_EVENT_PLAY_SOUND && e->fireAtTick==18 &&
                e->aux0==DM1_SND_WOODEN_THUD && e->aux2==DM1_EVENT_PLAY_SOUND && e->aux4==10;
            oldThuds+=e->kind==TIMELINE_EVENT_PLAY_SOUND && e->fireAtTick>=57;
        }
        ASSERT_EQ(destruction,0,"unbreakable/iron door and empty front create no C02");
        ASSERT_EQ(newThuds,kind<2?1:0,"only real door branch creates its exact C20 at T+1");
        ASSERT_EQ(oldThuds,2,"unrelated native or generic thuds remain independently owned");
        ASSERT_EQ(squares[5]&7,4,"receipt does not directly destroy the door");
        ASSERT_EQ(state.world.party.direction,1,"door receipt preserves party facing");
        ASSERT_EQ(state.world.party.champions[0].direction,kind<2?2:1,
                  "door target uses original champion facing");
    }
}

static void test_parry_action_row_routes_through_f0402_f0231(void) {
    static M11_GameViewState state;
    struct DungeonDatState_Compat dungeon;
    struct DungeonMapDesc_Compat maps[1];
    struct DungeonMapTiles_Compat tiles[1];
    unsigned char squareData[9];
    unsigned short squareFirstThings[1];
    struct DungeonThings_Compat things;
    struct DungeonWeapon_Compat weapons[1];
    struct DungeonGroup_Compat groups[1];
    unsigned char actions[3];
    DM1_ActionXpRoute route;
    int parryRow = -1;
    int damageEmission = -1;
    int minActionXp;
    int i;

    seed_state(&state, 80, 11);
    memset(&dungeon, 0, sizeof(dungeon));
    memset(maps, 0, sizeof(maps));
    memset(tiles, 0, sizeof(tiles));
    memset(squareData, 0, sizeof(squareData));
    memset(squareFirstThings, 0, sizeof(squareFirstThings));
    memset(&things, 0, sizeof(things));
    memset(weapons, 0, sizeof(weapons));
    memset(groups, 0, sizeof(groups));

    ASSERT_EQ(dm1_v1_action_xp_route(DM1_ACTION_PARRY, &route), 1,
              "PARRY has a source G0496/G0497 route for action-row XP");
    if (!route.valid) return;
    /* Tick 11: F0304 unsigned stale halve applies without recent bonus. */
    minActionXp = route.experienceGain >> 1;
    state.world.lifecycle.lastCreatureAttackTime = state.world.gameTick;

    dungeon.header.mapCount = 1;
    dungeon.maps = maps;
    dungeon.tiles = tiles;
    dungeon.tilesLoaded = 1;
    maps[0].width = 3;
    maps[0].height = 3;
    tiles[0].squareData = squareData;
    tiles[0].squareCount = 9;
    squareData[(2 * 3) + 1] = DUNGEON_SQUARE_MASK_THING_LIST;
    squareFirstThings[0] = make_thing(THING_TYPE_GROUP, 0);
    state.world.dungeon = &dungeon;
    state.world.party.mapIndex = 0;
    state.world.partyMapIndex = 0;
    state.world.party.mapX = 1;
    state.world.party.mapY = 1;
    state.world.party.direction = 1;
    state.world.party.activeChampionIndex = 0;
    state.world.party.champions[0].direction = 1;
    state.world.party.champions[0].inventory[CHAMPION_SLOT_ACTION_HAND] =
        make_thing(THING_TYPE_WEAPON, 0);
    state.world.party.champions[0].attributes[CHAMPION_ATTR_STRENGTH] = 100;
    state.world.party.champions[0].attributes[CHAMPION_ATTR_DEXTERITY] = 100;
    state.world.party.champions[0].attributes[CHAMPION_ATTR_VITALITY] = 100;
    state.world.lifecycle.champions[0]
        .skills20[DM1_SKILL_IDX_FIGHTER].experience = 500;
    state.world.lifecycle.champions[0]
        .skills20[DM1_SKILL_IDX_PARRY].experience = 500;

    weapons[0].type = 9; /* ActionSet 13: SWING, PARRY, CHOP. */
    groups[0].next = THING_ENDOFLIST;
    groups[0].creatureType = 0;
    groups[0].count = 0;
    groups[0].health[0] = 200;
    groups[0].cells = 0xFF;
    things.loaded = 1;
    things.squareFirstThings = squareFirstThings;
    things.squareFirstThingCount = 1;
    things.weapons = weapons;
    things.weaponCount = 1;
    things.groups = groups;
    things.groupCount = 1;
    state.world.things = &things;

    ASSERT_EQ(M11_GameView_SetActingChampion(&state, 0), 1,
              "PARRY fixture opens action menu");
    ASSERT_EQ(M11_GameView_GetActingActionIndices(&state, actions), 1,
              "PARRY fixture resolves source action rows");
    for (i = 0; i < 3; ++i) {
        if (actions[i] == DM1_ACTION_PARRY) {
            parryRow = i;
            break;
        }
    }
    ASSERT_EQ(parryRow >= 0, 1,
              "ActionSet 13 exposes PARRY row");
    if (parryRow < 0) return;

    {
        uint32_t commandTime = state.world.gameTick;
        ASSERT_EQ(M11_GameView_TriggerActionRow(&state, parryRow), 1,
                  "PARRY action row routes through F0402/F0231 when target exists");
        assert_public_c11_deadline(&state, commandTime,
            action_disabled_ticks_for_test(DM1_ACTION_PARRY));
    }

    for (i = 0; i < state.lastTickResult.emissionCount; ++i) {
        if (state.lastTickResult.emissions[i].kind == EMIT_DAMAGE_DEALT) {
            damageEmission = i;
            break;
        }
    }
    ASSERT_EQ(damageEmission >= 0, 1,
              "PARRY action row emits live F0231 damage result");
    ASSERT_EQ(state.actionDisabledTicks[0],
              action_disabled_ticks_for_test(DM1_ACTION_PARRY) - 1,
              "PARRY C11=T+duration; post-End T+1 has duration-1 remaining");
    ASSERT_EQ(state.actionDisabledIndex[0], DM1_ACTION_PARRY,
              "successful action-row PARRY records PARRY as disabled action");
    ASSERT_EQ(state.world.lifecycle.champions[0]
                  .skills20[route.skillIndex].experience >=
                  500 + minActionXp,
              1,
              "successful action-row PARRY awards at least full G0497 Parry XP");
    ASSERT_EQ(state.world.lifecycle.champions[0]
                  .skills20[route.baseSkillIndex].experience >=
                  500 + minActionXp,
              1,
              "successful action-row PARRY propagates at least full G0497 Fighter XP");
}

static void test_melee_action_row_halves_disable_ticks_when_f0402_fails(void) {
    static M11_GameViewState state;
    struct DungeonDatState_Compat dungeon;
    struct DungeonMapDesc_Compat maps[1];
    struct DungeonMapTiles_Compat tiles[1];
    unsigned char squareData[9];
    struct DungeonThings_Compat things;
    struct DungeonWeapon_Compat weapons[1];
    unsigned char actions[3];
    int meleeRow = -1;
    int damageEmission = -1;
    unsigned char chosen = 0xFFu;
    int staminaBefore;
    DM1_ActionXpRoute route;
    int expectedActionXp;
    int i;

    seed_state(&state, 100, 7);
    memset(&dungeon, 0, sizeof(dungeon));
    memset(maps, 0, sizeof(maps));
    memset(tiles, 0, sizeof(tiles));
    memset(squareData, 0, sizeof(squareData));
    memset(&things, 0, sizeof(things));
    memset(weapons, 0, sizeof(weapons));

    dungeon.header.mapCount = 1;
    dungeon.maps = maps;
    dungeon.tiles = tiles;
    dungeon.tilesLoaded = 1;
    maps[0].width = 3;
    maps[0].height = 3;
    tiles[0].squareData = squareData;
    tiles[0].squareCount = 9;
    state.world.dungeon = &dungeon;
    state.world.party.mapIndex = 0;
    state.world.partyMapIndex = 0;
    state.world.party.mapX = 1;
    state.world.party.mapY = 1;
    state.world.party.direction = 1;
    state.world.party.activeChampionIndex = 0;

    weapons[0].type = 8;
    state.world.party.champions[0].inventory[CHAMPION_SLOT_ACTION_HAND] =
        make_thing(THING_TYPE_WEAPON, 0);
    state.world.party.champions[0].attributes[CHAMPION_ATTR_STRENGTH] = 100;
    state.world.party.champions[0].attributes[CHAMPION_ATTR_DEXTERITY] = 100;
    state.world.party.champions[0].attributes[CHAMPION_ATTR_VITALITY] = 100;

    things.loaded = 1;
    things.weapons = weapons;
    things.weaponCount = 1;
    state.world.things = &things;

    ASSERT_EQ(M11_GameView_SetActingChampion(&state, 0), 1,
              "dagger champion opens action menu for empty-front test");
    ASSERT_EQ(M11_GameView_GetActingActionIndices(&state, actions), 1,
              "dagger action rows resolve for empty-front test");
    for (i = 0; i < 3; ++i) {
        if (is_melee_action_index(actions[i])) {
            meleeRow = i;
            chosen = actions[i];
            break;
        }
    }
    ASSERT_EQ(meleeRow >= 0, 1, "empty-front fixture exposes a melee row");
    if (meleeRow < 0) return;
    ASSERT_EQ(dm1_v1_action_xp_route((int)chosen, &route), 1,
              "chosen melee action has a source G0496/G0497 route");
    if (!route.valid) return;

    state.world.lifecycle.lastCreatureAttackTime = state.world.gameTick;
    /* Tick 7: F0407 failure halve, then F0304 unsigned startup halve. */
    expectedActionXp = (route.experienceGain >> 1) >> 1;
    staminaBefore = (int)state.world.party.champions[0].stamina.current;
    ASSERT_EQ(M11_GameView_TriggerActionRow(&state, meleeRow), 0,
              "empty-front melee row reports F0402 failure");

    for (i = 0; i < state.lastTickResult.emissionCount; ++i) {
        if (state.lastTickResult.emissions[i].kind == EMIT_DAMAGE_DEALT) {
            damageEmission = i;
            break;
        }
    }
    ASSERT_EQ(damageEmission, -1,
              "empty-front F0402 failure emits no melee damage");
    ASSERT_EQ(state.actionDisabledTicks[0],
              action_disabled_ticks_for_test(chosen) >> 1,
              "F0407 halves disabled ticks when F0402 returns false");
    ASSERT_EQ(state.actionDisabledIndex[0],
              (action_disabled_ticks_for_test(chosen) >> 1) ? chosen : 255,
              "halved F0402 failure stores matching disabled action index");
    ASSERT_EQ((int)state.world.party.champions[0].stamina.current < staminaBefore,
              1,
              "F0407 still spends action stamina after F0402 failure");
    ASSERT_EQ(state.world.lifecycle.champions[0]
                  .skills20[route.skillIndex].experience,
              expectedActionXp,
              "F0407 halves G0497 action XP when F0402 returns false");
    ASSERT_EQ(state.world.lifecycle.champions[0]
                  .skills20[route.baseSkillIndex].experience,
              expectedActionXp,
              "F0304 propagates halved action XP to the base skill");
    ASSERT_EQ(M11_GameView_GetActingChampionOrdinal(&state), 0,
              "F0391 clears acting champion after failed melee action");
}

static void test_melee_action_row_respects_live_candidate_no_action(void) {
    static M11_GameViewState state;
    struct DungeonDatState_Compat dungeon;
    struct DungeonMapDesc_Compat maps[1];
    struct DungeonMapTiles_Compat tiles[1];
    unsigned char squareData[9];
    unsigned short squareFirstThings[1];
    struct DungeonThings_Compat things;
    struct DungeonWeapon_Compat weapons[1];
    struct DungeonGroup_Compat groups[1];
    unsigned char actions[3];
    int meleeRow = -1;
    int damageEmission = -1;
    int i;

    seed_state(&state, 100, 7);
    memset(&dungeon, 0, sizeof(dungeon));
    memset(maps, 0, sizeof(maps));
    memset(tiles, 0, sizeof(tiles));
    memset(squareData, 0, sizeof(squareData));
    memset(squareFirstThings, 0, sizeof(squareFirstThings));
    memset(&things, 0, sizeof(things));
    memset(weapons, 0, sizeof(weapons));
    memset(groups, 0, sizeof(groups));

    dungeon.header.mapCount = 1;
    dungeon.maps = maps;
    dungeon.tiles = tiles;
    dungeon.tilesLoaded = 1;
    maps[0].width = 3;
    maps[0].height = 3;
    tiles[0].squareData = squareData;
    tiles[0].squareCount = 9;
    squareData[(2 * 3) + 1] = DUNGEON_SQUARE_MASK_THING_LIST;
    squareFirstThings[0] = make_thing(THING_TYPE_GROUP, 0);
    state.world.dungeon = &dungeon;
    state.world.party.mapIndex = 0;
    state.world.partyMapIndex = 0;
    state.world.party.mapX = 1;
    state.world.party.mapY = 1;
    state.world.party.direction = 1;
    state.world.party.activeChampionIndex = 0;

    weapons[0].type = 8;
    state.world.party.champions[0].inventory[CHAMPION_SLOT_ACTION_HAND] =
        make_thing(THING_TYPE_WEAPON, 0);
    state.world.party.champions[0].attributes[CHAMPION_ATTR_STRENGTH] = 100;
    state.world.party.champions[0].attributes[CHAMPION_ATTR_DEXTERITY] = 100;
    state.world.party.champions[0].attributes[CHAMPION_ATTR_VITALITY] = 100;
    state.world.lifecycle.champions[0]
        .skills20[DM1_SKILL_IDX_FIGHTER].experience = 500;
    state.world.lifecycle.champions[0]
        .skills20[DM1_SKILL_IDX_SWING].experience = 500;

    groups[0].next = THING_ENDOFLIST;
    groups[0].creatureType = 0;
    groups[0].count = 0;
    groups[0].health[0] = 200;
    groups[0].cells = 0xFF;
    things.loaded = 1;
    things.squareFirstThings = squareFirstThings;
    things.squareFirstThingCount = 9;
    things.weapons = weapons;
    things.weaponCount = 1;
    things.groups = groups;
    things.groupCount = 1;
    state.world.things = &things;

    ASSERT_EQ(M11_GameView_SetActingChampion(&state, 0), 1,
              "candidate-panel fixture opens action menu before candidate takeover");
    ASSERT_EQ(M11_GameView_GetActingActionIndices(&state, actions), 1,
              "candidate-panel fixture resolves source action rows");
    for (i = 0; i < 3; ++i) {
        if (is_melee_action_index(actions[i])) {
            meleeRow = i;
            break;
        }
    }
    ASSERT_EQ(meleeRow >= 0, 1, "candidate-panel fixture exposes a melee row");
    if (meleeRow < 0) return;
    state.candidateMirrorPanelActive = 1;
    state.candidateMirrorPartyIndex = 0;
    state.candidateMirrorOrdinal = 1;
    ASSERT_EQ(M11_GameView_TriggerActionRow(&state, meleeRow), 0,
              "candidate-panel melee row is rejected before action stamina");

    for (i = 0; i < state.lastTickResult.emissionCount; ++i) {
        if (state.lastTickResult.emissions[i].kind == EMIT_DAMAGE_DEALT) {
            damageEmission = i;
            break;
        }
    }
    ASSERT_EQ(damageEmission, -1,
              "candidate-panel melee row should not emit damage");
    ASSERT_EQ(groups[0].health[0], 200,
              "candidate-panel melee row leaves group HP unchanged");
    ASSERT_EQ(state.world.party.champions[0].stamina.current, 100,
              "candidate-panel melee row leaves stamina unchanged");
    ASSERT_EQ(M11_GameView_GetActingChampionOrdinal(&state), 0,
              "candidate-panel melee row clears acting champion");
    ASSERT_EQ(state.world.candidateAttackInvulnerableEnabled, 0,
              "candidate marker is not left set when action row is rejected");
}

static void test_disrupt_action_row_rejects_material_creature(void) {
    static M11_GameViewState state;
    struct DungeonDatState_Compat dungeon;
    struct DungeonMapDesc_Compat maps[1];
    struct DungeonMapTiles_Compat tiles[1];
    unsigned char squareData[9];
    unsigned short squareFirstThings[1];
    struct DungeonThings_Compat things;
    struct DungeonWeapon_Compat weapons[1];
    struct DungeonGroup_Compat groups[1];
    unsigned char actions[3];
    int disruptRow = -1;
    int damageEmission = -1;
    int i;

    seed_state(&state, 100, 7);
    memset(&dungeon, 0, sizeof(dungeon));
    memset(maps, 0, sizeof(maps));
    memset(tiles, 0, sizeof(tiles));
    memset(squareData, 0, sizeof(squareData));
    memset(squareFirstThings, 0, sizeof(squareFirstThings));
    memset(&things, 0, sizeof(things));
    memset(weapons, 0, sizeof(weapons));
    memset(groups, 0, sizeof(groups));

    dungeon.header.mapCount = 1;
    dungeon.maps = maps;
    dungeon.tiles = tiles;
    dungeon.tilesLoaded = 1;
    maps[0].width = 3;
    maps[0].height = 3;
    tiles[0].squareData = squareData;
    tiles[0].squareCount = 9;
    squareData[(2 * 3) + 1] = DUNGEON_SQUARE_MASK_THING_LIST;
    squareFirstThings[0] = make_thing(THING_TYPE_GROUP, 0);
    state.world.dungeon = &dungeon;
    state.world.party.mapIndex = 0;
    state.world.partyMapIndex = 0;
    state.world.party.mapX = 1;
    state.world.party.mapY = 1;
    state.world.party.direction = 1;
    state.world.party.activeChampionIndex = 0;

    weapons[0].type = 16; /* ActionSet 18: JAB, CLEAVE, DISRUPT. */
    state.world.party.champions[0].inventory[CHAMPION_SLOT_ACTION_HAND] =
        make_thing(THING_TYPE_WEAPON, 0);
    state.world.party.champions[0].attributes[CHAMPION_ATTR_STRENGTH] = 100;
    state.world.party.champions[0].attributes[CHAMPION_ATTR_DEXTERITY] = 100;
    state.world.party.champions[0].attributes[CHAMPION_ATTR_VITALITY] = 100;
    state.world.lifecycle.champions[0]
        .skills20[DM1_SKILL_IDX_FIGHTER].experience = 500;
    state.world.lifecycle.champions[0]
        .skills20[DM1_SKILL_IDX_SWING].experience = 500;

    /* MENU.C G0496[DISRUPT24]=AIR17; G0489 set18 row2 needs level4.
     * F0303:752-770 averages AIR/WIZARD XP:2000 gives threshold level4.
     * Retain the independent Fighter/Swing combat setup above. */
    state.world.lifecycle.champions[0].skills20[DM1_SKILL_IDX_WIZARD].experience = 2000;
    state.world.lifecycle.champions[0].skills20[DM1_SKILL_IDX_AIR].experience = 2000;

    groups[0].next = THING_ENDOFLIST;
    groups[0].creatureType = DM1_CREATURE_TYPE_ANIMATED_ARMOUR;
    groups[0].count = 0;
    groups[0].health[0] = 200;
    groups[0].cells = 0xFF;
    things.loaded = 1;
    things.squareFirstThings = squareFirstThings;
    things.squareFirstThingCount = 1;
    things.weapons = weapons;
    things.weaponCount = 1;
    things.groups = groups;
    things.groupCount = 1;
    state.world.things = &things;

    ASSERT_EQ(M11_GameView_GetSkillLevel(&state, 0, DM1_SKILL_IDX_AIR), 4,
              "DISRUPT actual AIR level meets source row2 minimum4");
    ASSERT_EQ(M11_GameView_SetActingChampion(&state, 0), 1,
              "DISRUPT material fixture opens action menu");
    ASSERT_EQ(M11_GameView_GetActingActionIndices(&state, actions), 1,
              "DISRUPT material fixture resolves source action rows");
    for (i = 0; i < 3; ++i) {
        if (actions[i] == DM1_ACTION_DISRUPT) {
            disruptRow = i;
            break;
        }
    }
    ASSERT_EQ(disruptRow >= 0, 1,
              "ActionSet 18 exposes DISRUPT as an action row");
    if (disruptRow < 0) return;
    ASSERT_EQ(M11_GameView_TriggerActionRow(&state, disruptRow), 0,
              "DISRUPT against material creature is rejected before F0231");

    for (i = 0; i < state.lastTickResult.emissionCount; ++i) {
        if (state.lastTickResult.emissions[i].kind == EMIT_DAMAGE_DEALT) {
            damageEmission = i;
            break;
        }
    }
    ASSERT_EQ(damageEmission >= 0, 1,
              "material DISRUPT emits invalid melee result through CMD_ATTACK");
    if (damageEmission >= 0) {
        ASSERT_EQ(state.lastTickResult.emissions[damageEmission].payload[2], 0,
                  "material DISRUPT damage payload is zero");
        ASSERT_EQ(state.lastTickResult.emissions[damageEmission].payload[3],
                  COMBAT_OUTCOME_INVALID,
                  "material DISRUPT reports invalid outcome");
    }
    ASSERT_EQ(groups[0].health[0], 200,
              "material DISRUPT leaves group HP unchanged");
    ASSERT_EQ(state.actionDisabledTicks[0],
              action_disabled_ticks_for_test(DM1_ACTION_DISRUPT) >> 1,
              "material DISRUPT halves disabled ticks after F0402 failure");
    ASSERT_EQ(state.actionDisabledIndex[0], DM1_ACTION_DISRUPT,
              "material DISRUPT stores disabled action index");
}

static void test_disrupt_action_row_hits_non_material_creature(void) {
    static M11_GameViewState state;
    struct DungeonDatState_Compat dungeon;
    struct DungeonMapDesc_Compat maps[1];
    struct DungeonMapTiles_Compat tiles[1];
    unsigned char squareData[9];
    unsigned short squareFirstThings[1];
    struct DungeonThings_Compat things;
    struct DungeonWeapon_Compat weapons[1];
    struct DungeonGroup_Compat groups[1];
    unsigned char actions[3];
    int disruptRow = -1;
    int damageEmission = -1;
    int i;

    seed_state(&state, 100, 7);
    memset(&dungeon, 0, sizeof(dungeon));
    memset(maps, 0, sizeof(maps));
    memset(tiles, 0, sizeof(tiles));
    memset(squareData, 0, sizeof(squareData));
    memset(squareFirstThings, 0, sizeof(squareFirstThings));
    memset(&things, 0, sizeof(things));
    memset(weapons, 0, sizeof(weapons));
    memset(groups, 0, sizeof(groups));

    dungeon.header.mapCount = 1;
    dungeon.maps = maps;
    dungeon.tiles = tiles;
    dungeon.tilesLoaded = 1;
    maps[0].width = 3;
    maps[0].height = 3;
    tiles[0].squareData = squareData;
    tiles[0].squareCount = 9;
    squareData[(2 * 3) + 1] = DUNGEON_SQUARE_MASK_THING_LIST;
    squareFirstThings[0] = make_thing(THING_TYPE_GROUP, 0);
    state.world.dungeon = &dungeon;
    state.world.party.mapIndex = 0;
    state.world.partyMapIndex = 0;
    state.world.party.mapX = 1;
    state.world.party.mapY = 1;
    state.world.party.direction = 1;
    state.world.party.activeChampionIndex = 0;

    weapons[0].type = 16; /* ActionSet 18: JAB, CLEAVE, DISRUPT. */
    state.world.party.champions[0].inventory[CHAMPION_SLOT_ACTION_HAND] =
        make_thing(THING_TYPE_WEAPON, 0);
    state.world.party.champions[0].attributes[CHAMPION_ATTR_STRENGTH] = 200;
    state.world.party.champions[0].attributes[CHAMPION_ATTR_DEXTERITY] = 200;
    state.world.party.champions[0].attributes[CHAMPION_ATTR_VITALITY] = 200;
    state.world.lifecycle.champions[0]
        .skills20[DM1_SKILL_IDX_FIGHTER].experience = 5000;
    state.world.lifecycle.champions[0]
        .skills20[DM1_SKILL_IDX_SWING].experience = 5000;

    /* MENU.C G0496[DISRUPT24]=AIR17; G0489 set18 row2 needs level4.
     * F0303:752-770 averages AIR/WIZARD XP:2000 gives threshold level4.
     * Retain the independent Fighter/Swing combat setup above. */
    state.world.lifecycle.champions[0].skills20[DM1_SKILL_IDX_WIZARD].experience = 2000;
    state.world.lifecycle.champions[0].skills20[DM1_SKILL_IDX_AIR].experience = 2000;

    groups[0].next = THING_ENDOFLIST;
    groups[0].creatureType = CREATURE_TYPE_GHOST;
    groups[0].count = 0;
    groups[0].health[0] = 200;
    groups[0].cells = 0xFF;
    things.loaded = 1;
    things.squareFirstThings = squareFirstThings;
    things.squareFirstThingCount = 1;
    things.weapons = weapons;
    things.weaponCount = 1;
    things.groups = groups;
    things.groupCount = 1;
    state.world.things = &things;

    ASSERT_EQ(M11_GameView_GetSkillLevel(&state, 0, DM1_SKILL_IDX_AIR), 4,
              "DISRUPT actual AIR level meets source row2 minimum4");
    ASSERT_EQ(M11_GameView_SetActingChampion(&state, 0), 1,
              "DISRUPT ghost fixture opens action menu");
    ASSERT_EQ(M11_GameView_GetActingActionIndices(&state, actions), 1,
              "DISRUPT ghost fixture resolves source action rows");
    for (i = 0; i < 3; ++i) {
        if (actions[i] == DM1_ACTION_DISRUPT) {
            disruptRow = i;
            break;
        }
    }
    ASSERT_EQ(disruptRow >= 0, 1,
              "ActionSet 18 exposes DISRUPT for ghost fixture");
    if (disruptRow < 0) return;
    {
        uint32_t commandTime = state.world.gameTick;
        ASSERT_EQ(M11_GameView_TriggerActionRow(&state, disruptRow), 1,
                  "DISRUPT against non-material creature routes through F0231");
        assert_public_c11_deadline(&state, commandTime,
            action_disabled_ticks_for_test(DM1_ACTION_DISRUPT));
    }

    for (i = 0; i < state.lastTickResult.emissionCount; ++i) {
        if (state.lastTickResult.emissions[i].kind == EMIT_DAMAGE_DEALT) {
            damageEmission = i;
            break;
        }
    }
    ASSERT_EQ(damageEmission >= 0, 1,
              "ghost DISRUPT emits melee damage result");
    if (damageEmission >= 0) {
        ASSERT_EQ(state.lastTickResult.emissions[damageEmission].payload[1], 0,
                  "ghost DISRUPT targets front-square group");
        ASSERT_EQ(state.lastTickResult.emissions[damageEmission].payload[2] > 0,
                  1,
                  "ghost DISRUPT deals positive damage");
    }
    ASSERT_EQ(groups[0].health[0] < 200, 1,
              "ghost DISRUPT reduces non-material group HP");
    ASSERT_EQ(state.actionDisabledTicks[0],
              action_disabled_ticks_for_test(DM1_ACTION_DISRUPT) - 1,
              "DISRUPT C11=T+duration; post-End T+1 has duration-1 remaining");
    ASSERT_EQ(state.actionDisabledIndex[0], DM1_ACTION_DISRUPT,
              "successful DISRUPT stores disabled action index");
}

static void test_candidate_panel_blocks_action_menu_open(void) {
    static M11_GameViewState state;

    seed_state(&state, 100, 7);
    state.candidateMirrorPanelActive = 1;
    state.candidateMirrorPartyIndex = 0;
    state.candidateMirrorOrdinal = 1;
    state.actingChampionOrdinal = 1;

    ASSERT_EQ(M11_GameView_SetActingChampion(&state, 0), 0,
              "candidate panel blocks new action-menu open");
    ASSERT_EQ(M11_GameView_GetActingChampionOrdinal(&state), 0,
              "candidate panel clears stale acting champion on open attempt");
}

static void test_direct_non_melee_respects_candidate_panel_gate(void) {
    static M11_GameViewState state;
    int staminaBefore;
    uint32_t tickBefore;

    seed_state(&state, 100, 7);
    state.candidateMirrorPanelActive = 1;
    state.candidateMirrorPartyIndex = 0;
    state.candidateMirrorOrdinal = 1;
    state.actingChampionOrdinal = 1;
    staminaBefore = (int)state.world.party.champions[0].stamina.current;
    tickBefore = state.world.gameTick;

    ASSERT_EQ(M11_GameView_TriggerNonMeleeActionByIndex(
                  &state, 0, DM1_ACTION_BLOCK),
              0,
              "direct non-melee helper rejects candidate-panel actions");
    ASSERT_EQ(M11_GameView_GetActingChampionOrdinal(&state), 0,
              "candidate-panel direct helper clears acting champion");
    ASSERT_EQ((int)state.world.party.champions[0].stamina.current,
              staminaBefore,
              "candidate-panel direct helper leaves stamina unchanged");
    ASSERT_EQ(state.actionDisabledTicks[0], 0,
              "candidate-panel direct helper does not disable action");
    ASSERT_EQ(state.world.party.champions[0].actionDefense, 0,
              "candidate-panel direct helper does not stack action defense");
    ASSERT_EQ(state.world.gameTick, tickBefore,
              "candidate-panel direct helper does not advance time");
}

static void test_empty_hand_punch_action_row_uses_live_melee(void) {
    static M11_GameViewState state;
    struct DungeonDatState_Compat dungeon;
    struct DungeonMapDesc_Compat maps[1];
    struct DungeonMapTiles_Compat tiles[1];
    unsigned char squareData[9];
    unsigned short squareFirstThings[1];
    struct DungeonThings_Compat things;
    struct DungeonGroup_Compat groups[1];
    unsigned char actions[3];
    int damageEmission = -1;
    int punchRow = -1;
    int i;

    seed_state(&state, 100, 7);
    memset(&dungeon, 0, sizeof(dungeon));
    memset(maps, 0, sizeof(maps));
    memset(tiles, 0, sizeof(tiles));
    memset(squareData, 0, sizeof(squareData));
    memset(squareFirstThings, 0, sizeof(squareFirstThings));
    memset(&things, 0, sizeof(things));
    memset(groups, 0, sizeof(groups));

    dungeon.header.mapCount = 1;
    dungeon.maps = maps;
    dungeon.tiles = tiles;
    dungeon.tilesLoaded = 1;
    maps[0].width = 3;
    maps[0].height = 3;
    tiles[0].squareData = squareData;
    tiles[0].squareCount = 9;
    squareData[(2 * 3) + 1] = DUNGEON_SQUARE_MASK_THING_LIST;
    squareFirstThings[0] = make_thing(THING_TYPE_GROUP, 0);
    state.world.dungeon = &dungeon;
    state.world.party.mapIndex = 0;
    state.world.partyMapIndex = 0;
    state.world.party.mapX = 1;
    state.world.party.mapY = 1;
    state.world.party.direction = 1;
    state.world.party.activeChampionIndex = 0;

    state.world.party.champions[0].inventory[CHAMPION_SLOT_ACTION_HAND] =
        THING_NONE;
    state.world.party.champions[0].attributes[CHAMPION_ATTR_STRENGTH] = 100;
    state.world.party.champions[0].attributes[CHAMPION_ATTR_DEXTERITY] = 100;
    state.world.party.champions[0].attributes[CHAMPION_ATTR_VITALITY] = 100;

    groups[0].next = THING_ENDOFLIST;
    groups[0].creatureType = 0;
    groups[0].count = 0;
    groups[0].health[0] = 200;
    groups[0].cells = 0xFF;
    things.loaded = 1;
    things.squareFirstThings = squareFirstThings;
    things.squareFirstThingCount = 1;
    things.groups = groups;
    things.groupCount = 1;
    state.world.things = &things;

    ASSERT_EQ(M11_GameView_SetActingChampion(&state, 0), 1,
              "empty-hand champion opens source action set 2");
    ASSERT_EQ(M11_GameView_GetActingActionIndices(&state, actions), 1,
              "empty-hand action menu resolves PUNCH/KICK/WAR CRY");
    ASSERT_EQ(actions[0], 6, "empty-hand first row is PUNCH");
    ASSERT_EQ(actions[1], 7, "empty-hand second row is KICK");
    ASSERT_EQ(actions[2], 8, "empty-hand third row is WAR CRY");
    for (i = 0; i < 3; ++i) {
        if (actions[i] == 6) {
            punchRow = i;
            break;
        }
    }
    ASSERT_EQ(punchRow >= 0, 1, "empty-hand fixture exposes PUNCH row");
    if (punchRow < 0) return;

    ASSERT_EQ(M11_GameView_TriggerActionRow(&state, punchRow), 1,
              "empty-hand PUNCH row commits attack tick");
    for (i = 0; i < state.lastTickResult.emissionCount; ++i) {
        if (state.lastTickResult.emissions[i].kind == EMIT_DAMAGE_DEALT) {
            damageEmission = i;
            break;
        }
    }
    ASSERT_EQ(damageEmission >= 0, 1,
              "empty-hand PUNCH row emits live damage result");
    if (damageEmission >= 0) {
        ASSERT_EQ(state.lastTickResult.emissions[damageEmission].payload[1], 0,
                  "empty-hand PUNCH uses M10 front-square auto target");
        ASSERT_EQ(state.lastTickResult.emissions[damageEmission].payload[2] > 0,
                  1,
                  "empty-hand PUNCH produces live damage");
    }
    ASSERT_EQ(groups[0].health[0] < 200, 1,
              "empty-hand PUNCH mutates live group HP");
    ASSERT_EQ(M11_GameView_GetActingChampionOrdinal(&state), 0,
              "F0391 clears acting champion after empty-hand PUNCH");
}

/* Genuine C04 ownership for successful F0401/F0182/F0180 transactions. */
static void bind_f0401_native_group_fixture(M11_GameViewState* state,
    struct DungeonDatState_Compat* dungeon, struct DungeonThings_Compat* things,
    unsigned char raw[16])
{
    struct DungeonGroup_Compat* group = &things->groups[0];
    static unsigned short columns[3];
    int used = 0;
    /* DUNGEON.C F0160 requires genuine compact per-column prefixes. */
    dungeon->dungeonColumnCount = dungeon->maps[0].width;
    dungeon->columnsCumulativeSquareFirstThingCount = columns;
    for (int x = 0; x < dungeon->maps[0].width; ++x) {
        columns[x] = (unsigned short)used;
        for (int y = 0; y < dungeon->maps[0].height; ++y)
            if (dungeon->tiles[0].squareData[x * dungeon->maps[0].height + y] &
                DUNGEON_SQUARE_MASK_THING_LIST) ++used;
    }
    memset(raw, 0, 16);
    dungeon->loaded = 1;
    dungeon->header.thingCounts[THING_TYPE_GROUP] = 1;
    things->thingCounts[THING_TYPE_GROUP] = 1;
    things->rawThingData[THING_TYPE_GROUP] = raw;
    group->slot = THING_ENDOFLIST;
    raw[0] = (unsigned char)group->next; raw[1] = (unsigned char)(group->next >> 8);
    raw[2] = 0xfe; raw[3] = 0xff;
    raw[4] = group->creatureType; raw[5] = group->cells;
    for (int i = 0; i < 4; ++i) {
        raw[6 + i * 2] = (unsigned char)group->health[i];
        raw[7 + i * 2] = (unsigned char)(group->health[i] >> 8);
    }
    raw[14] = group->behavior | (group->count << 5);
    raw[15] = group->direction;
    state->world.pc34ActiveGroupSourceCount = 1;
    state->world.pc34ActiveGroupSourceSlot[0] = 0;
    state->world.pc34ActiveGroupSourceSlotValid[0] = 1;
    state->world.pc34ActiveGroupDirections[0] = group->direction;
    state->world.pc34ActiveGroupHomeMapX[0] = state->world.creatureAI[0].groupMapX;
    state->world.pc34ActiveGroupHomeMapY[0] = state->world.creatureAI[0].groupMapY;
}

static void test_empty_hand_war_cry_frightens_front_group(void) {
    static M11_GameViewState state;
    struct DungeonDatState_Compat dungeon;
    struct DungeonMapDesc_Compat maps[1];
    struct DungeonMapTiles_Compat tiles[1];
    unsigned char squareData[9];
    unsigned short squareFirstThings[1];
    struct DungeonThings_Compat things;
    struct DungeonGroup_Compat groups[1];
    unsigned char rawFrightGroup[16];
    unsigned char actions[3];
    int warCryRow = -1;
    int i;

    seed_state(&state, 100, 7);
    memset(&dungeon, 0, sizeof(dungeon));
    memset(maps, 0, sizeof(maps));
    memset(tiles, 0, sizeof(tiles));
    memset(squareData, 0, sizeof(squareData));
    memset(squareFirstThings, 0, sizeof(squareFirstThings));
    memset(&things, 0, sizeof(things));
    memset(groups, 0, sizeof(groups));

    dungeon.header.mapCount = 1;
    dungeon.maps = maps;
    dungeon.tiles = tiles;
    dungeon.tilesLoaded = 1;
    maps[0].width = 3;
    maps[0].height = 3;
    tiles[0].squareData = squareData;
    tiles[0].squareCount = 9;
    squareData[(2 * 3) + 1] = DUNGEON_SQUARE_MASK_THING_LIST;
    squareFirstThings[0] = make_thing(THING_TYPE_GROUP, 0);
    state.world.dungeon = &dungeon;
    state.world.party.mapIndex = 0;
    state.world.partyMapIndex = 0;
    state.world.party.mapX = 1;
    state.world.party.mapY = 1;
    state.world.party.direction = 1;
    state.world.party.activeChampionIndex = 0;
    state.world.party.champions[0].direction = 1;

    state.world.party.champions[0].inventory[CHAMPION_SLOT_ACTION_HAND] =
        THING_NONE;
    state.world.party.champions[0].attributes[CHAMPION_ATTR_STRENGTH] = 100;
    state.world.party.champions[0].attributes[CHAMPION_ATTR_DEXTERITY] = 100;
    state.world.party.champions[0].attributes[CHAMPION_ATTR_VITALITY] = 100;

    groups[0].next = THING_ENDOFLIST;
    groups[0].creatureType = 2; /* Giggler: fear resistance 0. */
    groups[0].count = 0;
    groups[0].health[0] = 25;
    groups[0].cells = 0xFF;
    groups[0].behavior = DM1_BEHAVIOR_ATTACK;
    things.loaded = 1;
    things.squareFirstThings = squareFirstThings;
    things.squareFirstThingCount = 1;
    things.groups = groups;
    things.groupCount = 1;
    state.world.things = &things;
    state.world.creatureAICount = 1;
    state.world.creatureAI[0].stateKind = AI_STATE_ATTACK;
    state.world.creatureAI[0].groupMapIndex = 0;
    state.world.creatureAI[0].groupMapX = 2;
    state.world.creatureAI[0].groupMapY = 1;
    state.world.creatureAI[0].reserved0 = 0;
    bind_f0401_native_group_fixture(&state, &dungeon, &things, rawFrightGroup);
    for (i = 0; i < 4; ++i) state.world.creatureAI[0].aspect[i] = 0x80 | (i + 1);
    for (i = 0; i < 4; ++i) {
        struct TimelineEvent_Compat ev;
        memset(&ev, 0, sizeof(ev));
        ev.kind = i == 3 ? TIMELINE_EVENT_DOOR_ANIMATE : TIMELINE_EVENT_CREATURE_REACTION;
        ev.fireAtTick = 500;
        ev.mapIndex = i == 1 ? 1 : 0;
        ev.mapX = i == 2 ? 1 : 2; ev.mapY = 1;
        ev.aux0 = 0; ev.aux2 = DM1_EVENT_UPDATE_BEHAVIOR_CREATURE_0;
        F0721_TIMELINE_Schedule_Compat(&state.world.timeline, &ev);
    }
    /* Stale raw ownership must be rejected before queue/aspect mutation. */
    rawFrightGroup[0] = 0xff;
    ASSERT_EQ(F0401_DM1_GROUP_CommitFrightened_Compat(&state.world, 0, 0, 2, 1, 21),
              0, "F0401 refuses stale raw C04 ownership");
    ASSERT_EQ(state.world.timeline.count, 4, "stale source preserves every queued event");
    ASSERT_EQ(state.world.creatureAI[0].aspect[0], 0x81, "stale source preserves attack aspect");
    rawFrightGroup[0] = 0xfe;

    ASSERT_EQ(M11_GameView_SetActingChampion(&state, 0), 1,
              "empty-hand champion opens source action set 2 for WAR CRY");
    ASSERT_EQ(M11_GameView_GetActingActionIndices(&state, actions), 1,
              "empty-hand action menu resolves WAR CRY row");
    for (i = 0; i < 3; ++i) {
        if (actions[i] == 8) {
            warCryRow = i;
            break;
        }
    }
    ASSERT_EQ(warCryRow >= 0, 1, "empty-hand fixture exposes WAR CRY row");
    if (warCryRow < 0) return;

    ASSERT_EQ(M11_GameView_TriggerActionRow(&state, warCryRow), 1,
              "WAR CRY frightens front group");
    ASSERT_EQ(groups[0].behavior, DM1_BEHAVIOR_FLEE,
              "WAR CRY switches group behavior to FLEE");
    ASSERT_EQ(state.world.creatureAI[0].stateKind, AI_STATE_FLEE,
              "WAR CRY switches active group state to FLEE");
    /* MENU.C F0401: ((16 - fearResistance) << 2) / movementTicks;
     * real Giggler profile values 0 and 3 yield 21. */
    ASSERT_EQ(state.world.creatureAI[0].fearCounter, 21,
              "WAR CRY sets source DelayFleeingFromTarget");
    ASSERT_EQ(rawFrightGroup[14] & 15, DM1_BEHAVIOR_FLEE, "successful fright publishes raw C04 FLEE");
    for (i = 0; i < 4; ++i)
        ASSERT_EQ(state.world.creatureAI[0].aspect[i], i + 1,
                  "F0182 clears attacking bit and preserves remaining Aspect bits");
    {
        int targetContinuation = 0, unrelated = 0;
        for (i = 0; i < state.world.timeline.count; ++i) {
            const struct TimelineEvent_Compat* ev = &state.world.timeline.events[i];
            if (ev->kind == TIMELINE_EVENT_CREATURE_REACTION &&
                ev->mapIndex == 0 && ev->mapX == 2 && ev->mapY == 1) {
                ++targetContinuation;
                ASSERT_EQ(ev->aux2, DM1_EVENT_UPDATE_BEHAVIOR_GROUP, "F0180 replaces attack by C37");
                ASSERT_EQ(ev->fireAtTick, 8, "F0180 exact GT+1 continuation");
                ASSERT_EQ(ev->aux3, 0, "F0180 native C.Ticks zero");
                ASSERT_EQ(ev->aux4 & 0x100, 0x100, "native zero time explicitly tagged");
                ASSERT_EQ(ev->aux4 & 255, 252, "Giggler source priority255-movement3");
            } else if (ev->fireAtTick == 500) ++unrelated;
        }
        ASSERT_EQ(targetContinuation, 1, "exactly one successful ATTACK fright continuation");
        ASSERT_EQ(unrelated, 3, "F0181 preserves other maps/squares and nonreaction events");
    }
    ASSERT_EQ(state.world.lifecycle.champions[0]
                  .skills20[DM1_SKILL_IDX_INFLUENCE].experience,
              12,
              "WAR CRY awards full Influence XP on fright success");
    ASSERT_EQ(M11_GameView_GetActingChampionOrdinal(&state), 0,
              "F0391 clears acting champion after WAR CRY");
}

static void test_war_cry_targets_pref0407_champion_direction(void) {
    static M11_GameViewState state;
    struct DungeonDatState_Compat dungeon;
    struct DungeonMapDesc_Compat maps[1];
    struct DungeonMapTiles_Compat tiles[1];
    unsigned char squareData[9];
    unsigned short squareFirstThings[1];
    struct DungeonThings_Compat things;
    struct DungeonGroup_Compat groups[1];
    unsigned char rawFrightGroup[16];

    seed_state(&state, 100, 7);
    memset(&dungeon, 0, sizeof(dungeon));
    memset(maps, 0, sizeof(maps));
    memset(tiles, 0, sizeof(tiles));
    memset(squareData, 0, sizeof(squareData));
    memset(squareFirstThings, 0, sizeof(squareFirstThings));
    memset(&things, 0, sizeof(things));
    memset(groups, 0, sizeof(groups));

    dungeon.header.mapCount = 1;
    dungeon.maps = maps;
    dungeon.tiles = tiles;
    dungeon.tilesLoaded = 1;
    maps[0].width = 3;
    maps[0].height = 3;
    tiles[0].squareData = squareData;
    tiles[0].squareCount = 9;
    squareData[(1 * 3) + 2] = DUNGEON_SQUARE_MASK_THING_LIST;
    squareFirstThings[0] = make_thing(THING_TYPE_GROUP, 0);
    state.world.dungeon = &dungeon;
    state.world.party.mapIndex = 0;
    state.world.partyMapIndex = 0;
    state.world.party.mapX = 1;
    state.world.party.mapY = 1;
    state.world.party.direction = 1; /* party east: no group on that square. */
    state.world.party.activeChampionIndex = 0;
    state.world.party.champions[0].direction = 2; /* champion south. */
    state.world.party.champions[0].inventory[CHAMPION_SLOT_ACTION_HAND] =
        THING_NONE;

    groups[0].next = THING_ENDOFLIST;
    groups[0].creatureType = 2; /* Giggler: fear resistance 0. */
    groups[0].count = 0;
    groups[0].health[0] = 25;
    groups[0].cells = 0xFF;
    groups[0].behavior = DM1_BEHAVIOR_ATTACK;
    things.loaded = 1;
    things.squareFirstThings = squareFirstThings;
    things.squareFirstThingCount = 1;
    things.groups = groups;
    things.groupCount = 1;
    state.world.things = &things;
    state.world.creatureAICount = 1;
    state.world.creatureAI[0].stateKind = AI_STATE_ATTACK;
    state.world.creatureAI[0].groupMapIndex = 0;
    state.world.creatureAI[0].groupMapX = 1;
    state.world.creatureAI[0].groupMapY = 2;
    state.world.creatureAI[0].reserved0 = 0;
    bind_f0401_native_group_fixture(&state, &dungeon, &things, rawFrightGroup);

    ASSERT_EQ(M11_GameView_TriggerNonMeleeActionByIndex(&state, 0, 8), 1,
              "WAR CRY targets the pre-F0407 champion-facing square");
    ASSERT_EQ(state.world.party.champions[0].direction, 2,
              "WAR CRY does not run F0406 direction sync");
    ASSERT_EQ(groups[0].behavior, DM1_BEHAVIOR_FLEE,
              "champion-facing WAR CRY switches the south group to FLEE");
    ASSERT_EQ(state.world.creatureAI[0].stateKind, AI_STATE_FLEE,
              "champion-facing WAR CRY switches the active south group");
    ASSERT_EQ(state.world.lifecycle.champions[0]
                  .skills20[DM1_SKILL_IDX_INFLUENCE].experience,
              12,
              "champion-facing WAR CRY awards full F0401 Influence XP");
}

static void test_blow_horn_frightens_front_group_with_f0401_values(void) {
    static M11_GameViewState state;
    struct DungeonDatState_Compat dungeon;
    struct DungeonMapDesc_Compat maps[1];
    struct DungeonMapTiles_Compat tiles[1];
    unsigned char squareData[9];
    unsigned short squareFirstThings[1];
    struct DungeonThings_Compat things;
    struct DungeonGroup_Compat groups[1];
    unsigned char rawFrightGroup[16];

    seed_state(&state, 100, 7);
    memset(&dungeon, 0, sizeof(dungeon));
    memset(maps, 0, sizeof(maps));
    memset(tiles, 0, sizeof(tiles));
    memset(squareData, 0, sizeof(squareData));
    memset(squareFirstThings, 0, sizeof(squareFirstThings));
    memset(&things, 0, sizeof(things));
    memset(groups, 0, sizeof(groups));

    dungeon.header.mapCount = 1;
    dungeon.maps = maps;
    dungeon.tiles = tiles;
    dungeon.tilesLoaded = 1;
    maps[0].width = 3;
    maps[0].height = 3;
    tiles[0].squareData = squareData;
    tiles[0].squareCount = 9;
    squareData[(2 * 3) + 1] = DUNGEON_SQUARE_MASK_THING_LIST;
    squareFirstThings[0] = make_thing(THING_TYPE_GROUP, 0);
    state.world.dungeon = &dungeon;
    state.world.party.mapIndex = 0;
    state.world.partyMapIndex = 0;
    state.world.party.mapX = 1;
    state.world.party.mapY = 1;
    state.world.party.direction = 1;
    state.world.party.activeChampionIndex = 0;
    state.world.party.champions[0].direction = 1;

    state.world.party.champions[0].attributes[CHAMPION_ATTR_STRENGTH] = 100;
    state.world.party.champions[0].attributes[CHAMPION_ATTR_DEXTERITY] = 100;
    state.world.party.champions[0].attributes[CHAMPION_ATTR_VITALITY] = 100;

    groups[0].next = THING_ENDOFLIST;
    groups[0].creatureType = 2;
    groups[0].count = 0;
    groups[0].health[0] = 25;
    groups[0].cells = 0xFF;
    groups[0].behavior = DM1_BEHAVIOR_ATTACK;
    things.loaded = 1;
    things.squareFirstThings = squareFirstThings;
    things.squareFirstThingCount = 1;
    things.groups = groups;
    things.groupCount = 1;
    state.world.things = &things;
    state.world.creatureAICount = 1;
    state.world.creatureAI[0].stateKind = AI_STATE_ATTACK;
    state.world.creatureAI[0].groupMapIndex = 0;
    state.world.creatureAI[0].groupMapX = 2;
    state.world.creatureAI[0].groupMapY = 1;
    state.world.creatureAI[0].reserved0 = 0;
    bind_f0401_native_group_fixture(&state, &dungeon, &things, rawFrightGroup);

    ASSERT_EQ(M11_GameView_TriggerNonMeleeActionByIndex(&state, 0, 4), 1,
              "BLOW HORN frightens front group");
    ASSERT_EQ(groups[0].behavior, DM1_BEHAVIOR_FLEE,
              "BLOW HORN switches group behavior to FLEE");
    ASSERT_EQ(state.world.creatureAI[0].stateKind, AI_STATE_FLEE,
              "BLOW HORN switches active group state to FLEE");
    ASSERT_EQ(state.world.creatureAI[0].fearCounter, 21,
              "BLOW HORN sets source DelayFleeingFromTarget");
    ASSERT_EQ(state.world.lifecycle.champions[0]
                  .skills20[DM1_SKILL_IDX_INFLUENCE].experience,
              21,
              "BLOW HORN awards F0401 Influence XP plus G0497 table XP");
}

static void test_calm_frightens_front_group_with_f0401_values(void) {
    static M11_GameViewState state;
    struct DungeonDatState_Compat dungeon;
    struct DungeonMapDesc_Compat maps[1];
    struct DungeonMapTiles_Compat tiles[1];
    unsigned char squareData[9];
    unsigned short squareFirstThings[1];
    struct DungeonThings_Compat things;
    struct DungeonGroup_Compat groups[1];
    unsigned char rawFrightGroup[16];

    seed_state(&state, 100, 7);
    memset(&dungeon, 0, sizeof(dungeon));
    memset(maps, 0, sizeof(maps));
    memset(tiles, 0, sizeof(tiles));
    memset(squareData, 0, sizeof(squareData));
    memset(squareFirstThings, 0, sizeof(squareFirstThings));
    memset(&things, 0, sizeof(things));
    memset(groups, 0, sizeof(groups));

    dungeon.header.mapCount = 1;
    dungeon.maps = maps;
    dungeon.tiles = tiles;
    dungeon.tilesLoaded = 1;
    maps[0].width = 3;
    maps[0].height = 3;
    tiles[0].squareData = squareData;
    tiles[0].squareCount = 9;
    squareData[(2 * 3) + 1] = DUNGEON_SQUARE_MASK_THING_LIST;
    squareFirstThings[0] = make_thing(THING_TYPE_GROUP, 0);
    state.world.dungeon = &dungeon;
    state.world.party.mapIndex = 0;
    state.world.partyMapIndex = 0;
    state.world.party.mapX = 1;
    state.world.party.mapY = 1;
    state.world.party.direction = 1;
    state.world.party.activeChampionIndex = 0;
    state.world.party.champions[0].direction = 1;

    state.world.party.champions[0].attributes[CHAMPION_ATTR_STRENGTH] = 100;
    state.world.party.champions[0].attributes[CHAMPION_ATTR_DEXTERITY] = 100;
    state.world.party.champions[0].attributes[CHAMPION_ATTR_VITALITY] = 100;

    groups[0].next = THING_ENDOFLIST;
    groups[0].creatureType = 2;
    groups[0].count = 0;
    groups[0].health[0] = 25;
    groups[0].cells = 0xFF;
    groups[0].behavior = DM1_BEHAVIOR_ATTACK;
    things.loaded = 1;
    things.squareFirstThings = squareFirstThings;
    things.squareFirstThingCount = 1;
    things.groups = groups;
    things.groupCount = 1;
    state.world.things = &things;
    state.world.creatureAICount = 1;
    state.world.creatureAI[0].stateKind = AI_STATE_ATTACK;
    state.world.creatureAI[0].groupMapIndex = 0;
    state.world.creatureAI[0].groupMapX = 2;
    state.world.creatureAI[0].groupMapY = 1;
    state.world.creatureAI[0].reserved0 = 0;
    bind_f0401_native_group_fixture(&state, &dungeon, &things, rawFrightGroup);

    ASSERT_EQ(M11_GameView_TriggerNonMeleeActionByIndex(&state, 0, 37), 1,
              "CALM frightens front group");
    ASSERT_EQ(groups[0].behavior, DM1_BEHAVIOR_FLEE,
              "CALM switches group behavior to FLEE");
    ASSERT_EQ(state.world.creatureAI[0].stateKind, AI_STATE_FLEE,
              "CALM switches active group state to FLEE");
    ASSERT_EQ(state.world.creatureAI[0].fearCounter, 21,
              "CALM sets source DelayFleeingFromTarget");
    ASSERT_EQ(state.world.lifecycle.champions[0]
                  .skills20[DM1_SKILL_IDX_INFLUENCE].experience,
              36,
              "CALM awards F0401 Influence XP plus G0497 table XP");
}

static void test_brandish_frightens_front_group_with_f0401_values(void) {
    static M11_GameViewState state;
    struct DungeonDatState_Compat dungeon;
    struct DungeonMapDesc_Compat maps[1];
    struct DungeonMapTiles_Compat tiles[1];
    unsigned char squareData[9];
    unsigned short squareFirstThings[1];
    struct DungeonThings_Compat things;
    struct DungeonGroup_Compat groups[1];
    unsigned char rawFrightGroup[16];

    seed_state(&state, 100, 7);
    memset(&dungeon, 0, sizeof(dungeon));
    memset(maps, 0, sizeof(maps));
    memset(tiles, 0, sizeof(tiles));
    memset(squareData, 0, sizeof(squareData));
    memset(squareFirstThings, 0, sizeof(squareFirstThings));
    memset(&things, 0, sizeof(things));
    memset(groups, 0, sizeof(groups));

    dungeon.header.mapCount = 1;
    dungeon.maps = maps;
    dungeon.tiles = tiles;
    dungeon.tilesLoaded = 1;
    maps[0].width = 3;
    maps[0].height = 3;
    tiles[0].squareData = squareData;
    tiles[0].squareCount = 9;
    squareData[(2 * 3) + 1] = DUNGEON_SQUARE_MASK_THING_LIST;
    squareFirstThings[0] = make_thing(THING_TYPE_GROUP, 0);
    state.world.dungeon = &dungeon;
    state.world.party.mapIndex = 0;
    state.world.partyMapIndex = 0;
    state.world.party.mapX = 1;
    state.world.party.mapY = 1;
    state.world.party.direction = 1;
    state.world.party.activeChampionIndex = 0;
    state.world.party.champions[0].direction = 1;

    state.world.party.champions[0].attributes[CHAMPION_ATTR_STRENGTH] = 100;
    state.world.party.champions[0].attributes[CHAMPION_ATTR_DEXTERITY] = 100;
    state.world.party.champions[0].attributes[CHAMPION_ATTR_VITALITY] = 100;

    groups[0].next = THING_ENDOFLIST;
    groups[0].creatureType = 2;
    groups[0].count = 0;
    groups[0].health[0] = 25;
    groups[0].cells = 0xFF;
    groups[0].behavior = DM1_BEHAVIOR_ATTACK;
    things.loaded = 1;
    things.squareFirstThings = squareFirstThings;
    things.squareFirstThingCount = 1;
    things.groups = groups;
    things.groupCount = 1;
    state.world.things = &things;
    state.world.creatureAICount = 1;
    state.world.creatureAI[0].stateKind = AI_STATE_ATTACK;
    state.world.creatureAI[0].groupMapIndex = 0;
    state.world.creatureAI[0].groupMapX = 2;
    state.world.creatureAI[0].groupMapY = 1;
    state.world.creatureAI[0].reserved0 = 0;
    bind_f0401_native_group_fixture(&state, &dungeon, &things, rawFrightGroup);

    ASSERT_EQ(M11_GameView_TriggerNonMeleeActionByIndex(&state, 0, 41), 1,
              "BRANDISH frightens front group");
    ASSERT_EQ(groups[0].behavior, DM1_BEHAVIOR_FLEE,
              "BRANDISH switches group behavior to FLEE");
    ASSERT_EQ(state.world.creatureAI[0].stateKind, AI_STATE_FLEE,
              "BRANDISH switches active group state to FLEE");
    ASSERT_EQ(state.world.creatureAI[0].fearCounter, 21,
              "BRANDISH sets source DelayFleeingFromTarget");
    ASSERT_EQ(state.world.lifecycle.champions[0]
                  .skills20[DM1_SKILL_IDX_INFLUENCE].experience,
              33,
              "BRANDISH awards F0401 Influence XP plus G0497 table XP");
}

static void test_confuse_decrements_charges_and_frightens_front_group(void) {
    static M11_GameViewState state;
    struct DungeonDatState_Compat dungeon;
    struct DungeonMapDesc_Compat maps[1];
    struct DungeonMapTiles_Compat tiles[1];
    unsigned char squareData[9];
    unsigned short squareFirstThings[1];
    struct DungeonThings_Compat things;
    struct DungeonWeapon_Compat weapons[1];
    struct DungeonGroup_Compat groups[1];
    unsigned char rawFrightGroup[16];

    seed_state(&state, 100, 7);
    memset(&dungeon, 0, sizeof(dungeon));
    memset(maps, 0, sizeof(maps));
    memset(tiles, 0, sizeof(tiles));
    memset(squareData, 0, sizeof(squareData));
    memset(squareFirstThings, 0, sizeof(squareFirstThings));
    memset(&things, 0, sizeof(things));
    memset(weapons, 0, sizeof(weapons));
    memset(groups, 0, sizeof(groups));

    dungeon.header.mapCount = 1;
    dungeon.maps = maps;
    dungeon.tiles = tiles;
    dungeon.tilesLoaded = 1;
    maps[0].width = 3;
    maps[0].height = 3;
    tiles[0].squareData = squareData;
    tiles[0].squareCount = 9;
    squareData[(2 * 3) + 1] = DUNGEON_SQUARE_MASK_THING_LIST;
    squareFirstThings[0] = make_thing(THING_TYPE_GROUP, 0);
    state.world.dungeon = &dungeon;
    state.world.party.mapIndex = 0;
    state.world.partyMapIndex = 0;
    state.world.party.mapX = 1;
    state.world.party.mapY = 1;
    state.world.party.direction = 1;
    state.world.party.activeChampionIndex = 0;
    state.world.party.champions[0].direction = 1;

    weapons[0].type = 1;
    weapons[0].chargeCount = 2;
    state.world.party.champions[0].inventory[CHAMPION_SLOT_ACTION_HAND] =
        make_thing(THING_TYPE_WEAPON, 0);
    state.world.party.champions[0].attributes[CHAMPION_ATTR_STRENGTH] = 100;
    state.world.party.champions[0].attributes[CHAMPION_ATTR_DEXTERITY] = 100;
    state.world.party.champions[0].attributes[CHAMPION_ATTR_VITALITY] = 100;

    groups[0].next = THING_ENDOFLIST;
    groups[0].creatureType = 2;
    groups[0].count = 0;
    groups[0].health[0] = 25;
    groups[0].cells = 0xFF;
    groups[0].behavior = DM1_BEHAVIOR_ATTACK;
    things.loaded = 1;
    things.squareFirstThings = squareFirstThings;
    things.squareFirstThingCount = 1;
    things.weapons = weapons;
    things.weaponCount = 1;
    things.groups = groups;
    things.groupCount = 1;
    state.world.things = &things;
    state.world.creatureAICount = 1;
    state.world.creatureAI[0].stateKind = AI_STATE_ATTACK;
    state.world.creatureAI[0].groupMapIndex = 0;
    state.world.creatureAI[0].groupMapX = 2;
    state.world.creatureAI[0].groupMapY = 1;
    state.world.creatureAI[0].reserved0 = 0;
    bind_f0401_native_group_fixture(&state, &dungeon, &things, rawFrightGroup);

    ASSERT_EQ(M11_GameView_TriggerNonMeleeActionByIndex(&state, 0, 22), 1,
              "CONFUSE frightens front group");
    ASSERT_EQ(weapons[0].chargeCount, 1,
              "CONFUSE decrements action-hand weapon charges through F0405");
    ASSERT_EQ(groups[0].behavior, DM1_BEHAVIOR_FLEE,
              "CONFUSE switches group behavior to FLEE");
    ASSERT_EQ(state.world.creatureAI[0].stateKind, AI_STATE_FLEE,
              "CONFUSE switches active group state to FLEE");
    ASSERT_EQ(state.world.creatureAI[0].fearCounter, 21,
              "CONFUSE sets source DelayFleeingFromTarget");
    ASSERT_EQ(state.world.lifecycle.champions[0]
                  .skills20[DM1_SKILL_IDX_INFLUENCE].experience,
              45,
              "CONFUSE awards full Influence XP on fright success");
}

static void test_war_cry_resistance_halves_xp_without_flee(void) {
    static M11_GameViewState state;
    struct DungeonDatState_Compat dungeon;
    struct DungeonMapDesc_Compat maps[1];
    struct DungeonMapTiles_Compat tiles[1];
    unsigned char squareData[9];
    unsigned short squareFirstThings[1];
    struct DungeonThings_Compat things;
    struct DungeonGroup_Compat groups[1];

    seed_state(&state, 100, 7);
    memset(&dungeon, 0, sizeof(dungeon));
    memset(maps, 0, sizeof(maps));
    memset(tiles, 0, sizeof(tiles));
    memset(squareData, 0, sizeof(squareData));
    memset(squareFirstThings, 0, sizeof(squareFirstThings));
    memset(&things, 0, sizeof(things));
    memset(groups, 0, sizeof(groups));

    dungeon.header.mapCount = 1;
    dungeon.maps = maps;
    dungeon.tiles = tiles;
    dungeon.tilesLoaded = 1;
    maps[0].width = 3;
    maps[0].height = 3;
    tiles[0].squareData = squareData;
    tiles[0].squareCount = 9;
    squareData[(2 * 3) + 1] = DUNGEON_SQUARE_MASK_THING_LIST;
    squareFirstThings[0] = make_thing(THING_TYPE_GROUP, 0);
    state.world.dungeon = &dungeon;
    state.world.party.mapIndex = 0;
    state.world.partyMapIndex = 0;
    state.world.party.mapX = 1;
    state.world.party.mapY = 1;
    state.world.party.direction = 1;
    state.world.party.activeChampionIndex = 0;
    state.world.party.champions[0].direction = 1;

    state.world.party.champions[0].inventory[CHAMPION_SLOT_ACTION_HAND] =
        THING_NONE;
    state.world.party.champions[0].attributes[CHAMPION_ATTR_STRENGTH] = 100;
    state.world.party.champions[0].attributes[CHAMPION_ATTR_DEXTERITY] = 100;
    state.world.party.champions[0].attributes[CHAMPION_ATTR_VITALITY] = 100;

    groups[0].next = THING_ENDOFLIST;
    groups[0].creatureType = 0; /* Giant Scorpion: fear resistance 9. */
    groups[0].count = 0;
    groups[0].health[0] = 80;
    groups[0].cells = 0xFF;
    groups[0].behavior = DM1_BEHAVIOR_ATTACK;
    things.loaded = 1;
    things.squareFirstThings = squareFirstThings;
    things.squareFirstThingCount = 1;
    things.groups = groups;
    things.groupCount = 1;
    state.world.things = &things;
    state.world.creatureAICount = 1;
    state.world.creatureAI[0].stateKind = AI_STATE_ATTACK;
    state.world.creatureAI[0].groupMapIndex = 0;
    state.world.creatureAI[0].groupMapX = 2;
    state.world.creatureAI[0].groupMapY = 1;
    state.world.creatureAI[0].reserved0 = 0;

    ASSERT_EQ(M11_GameView_TriggerNonMeleeActionByIndex(&state, 0, 8), 0,
              "WAR CRY resisted by fear resistance returns not frightened");
    ASSERT_EQ(groups[0].behavior, DM1_BEHAVIOR_ATTACK,
              "resisted WAR CRY does not switch group behavior to FLEE");
    ASSERT_EQ(state.world.creatureAI[0].stateKind, AI_STATE_ATTACK,
              "resisted WAR CRY does not switch active group state to FLEE");
    ASSERT_EQ(state.world.creatureAI[0].fearCounter, 0,
              "resisted WAR CRY leaves DelayFleeingFromTarget unchanged");
    ASSERT_EQ(state.world.lifecycle.champions[0]
                  .skills20[DM1_SKILL_IDX_INFLUENCE].experience,
              6,
              "resisted WAR CRY awards half Influence XP");
}

static void test_blow_horn_immune_halves_xp_without_flee(void) {
    static M11_GameViewState state;
    struct DungeonDatState_Compat dungeon;
    struct DungeonMapDesc_Compat maps[1];
    struct DungeonMapTiles_Compat tiles[1];
    unsigned char squareData[9];
    unsigned short squareFirstThings[1];
    struct DungeonThings_Compat things;
    struct DungeonGroup_Compat groups[1];
    struct RngState_Compat oracle;

    seed_state(&state, 100, 7);
    memset(&dungeon, 0, sizeof(dungeon));
    memset(maps, 0, sizeof(maps));
    memset(tiles, 0, sizeof(tiles));
    memset(squareData, 0, sizeof(squareData));
    memset(squareFirstThings, 0, sizeof(squareFirstThings));
    memset(&things, 0, sizeof(things));
    memset(groups, 0, sizeof(groups));

    dungeon.header.mapCount = 1;
    dungeon.maps = maps;
    dungeon.tiles = tiles;
    dungeon.tilesLoaded = 1;
    maps[0].width = 3;
    maps[0].height = 3;
    tiles[0].squareData = squareData;
    tiles[0].squareCount = 9;
    squareData[(2 * 3) + 1] = DUNGEON_SQUARE_MASK_THING_LIST;
    squareFirstThings[0] = make_thing(THING_TYPE_GROUP, 0);
    state.world.dungeon = &dungeon;
    state.world.party.mapIndex = 0;
    state.world.partyMapIndex = 0;
    state.world.party.mapX = 1;
    state.world.party.mapY = 1;
    state.world.party.direction = 1;
    state.world.party.activeChampionIndex = 0;
    state.world.party.champions[0].direction = 1;

    state.world.party.champions[0].attributes[CHAMPION_ATTR_STRENGTH] = 100;
    state.world.party.champions[0].attributes[CHAMPION_ATTR_DEXTERITY] = 100;
    state.world.party.champions[0].attributes[CHAMPION_ATTR_VITALITY] = 100;

    groups[0].next = THING_ENDOFLIST;
    groups[0].creatureType = 9; /* Stone Golem: fear resistance 15. */
    groups[0].count = 0;
    groups[0].health[0] = 145;
    groups[0].cells = 0xFF;
    groups[0].behavior = DM1_BEHAVIOR_ATTACK;
    things.loaded = 1;
    things.squareFirstThings = squareFirstThings;
    things.squareFirstThingCount = 1;
    things.groups = groups;
    things.groupCount = 1;
    state.world.things = &things;
    state.world.creatureAICount = 1;
    state.world.creatureAI[0].stateKind = AI_STATE_ATTACK;
    state.world.creatureAI[0].groupMapIndex = 0;
    state.world.creatureAI[0].groupMapX = 2;
    state.world.creatureAI[0].groupMapY = 1;
    state.world.creatureAI[0].reserved0 = 0;

    strcpy(state.sourceId, "dm1");
    oracle = state.world.masterRng;
    /* F0407:1272 stamina draw precedes F0401:975, even for immune15. */
    (void)F0732_COMBAT_RngRandom_Compat(&oracle, 2);
    (void)F0732_COMBAT_RngRandom_Compat(&oracle,
        dm1_v1_action_fright_random_range_f0401_pc34(4,
            M11_GameView_GetSkillLevel(&state, 0, DM1_SKILL_IDX_INFLUENCE)));
    ASSERT_EQ(M11_GameView_TriggerNonMeleeActionByIndex(&state, 0, 4), 0,
              "BLOW HORN against fear-immune group returns not frightened");
    ASSERT_EQ(state.world.masterRng.seed, oracle.seed,
              "fear15 still consumes the original F0401 RNG draw after stamina");
    ASSERT_EQ(groups[0].behavior, DM1_BEHAVIOR_ATTACK,
              "fear-immune BLOW HORN does not switch group behavior to FLEE");
    ASSERT_EQ(state.world.creatureAI[0].stateKind, AI_STATE_ATTACK,
              "fear-immune BLOW HORN does not switch active group state");
    ASSERT_EQ(state.world.creatureAI[0].fearCounter, 0,
              "fear-immune BLOW HORN leaves DelayFleeingFromTarget unchanged");
    ASSERT_EQ(state.world.lifecycle.champions[0]
                  .skills20[DM1_SKILL_IDX_INFLUENCE].experience,
              11,
              "fear-immune BLOW HORN awards half F0401 XP plus G0497 XP");
}

static void test_blow_horn_uses_f0304_influence_xp_semantics(void) {
    static M11_GameViewState state;
    struct DungeonDatState_Compat dungeon;
    struct DungeonMapDesc_Compat maps[1];
    struct DungeonMapTiles_Compat tiles[1];
    unsigned char squareData[9];
    unsigned short squareFirstThings[1];
    struct DungeonThings_Compat things;
    struct DungeonGroup_Compat groups[1];
    unsigned char rawFrightGroup[16];

    seed_state(&state, 100, 7);
    memset(&dungeon, 0, sizeof(dungeon));
    memset(maps, 0, sizeof(maps));
    memset(tiles, 0, sizeof(tiles));
    memset(squareData, 0, sizeof(squareData));
    memset(squareFirstThings, 0, sizeof(squareFirstThings));
    memset(&things, 0, sizeof(things));
    memset(groups, 0, sizeof(groups));

    dungeon.header.mapCount = 1;
    dungeon.maps = maps;
    dungeon.tiles = tiles;
    dungeon.tilesLoaded = 1;
    maps[0].width = 3;
    maps[0].height = 3;
    maps[0].difficulty = 1;
    tiles[0].squareData = squareData;
    tiles[0].squareCount = 9;
    squareData[(2 * 3) + 1] = DUNGEON_SQUARE_MASK_THING_LIST;
    squareFirstThings[0] = make_thing(THING_TYPE_GROUP, 0);
    state.world.dungeon = &dungeon;
    state.world.party.mapIndex = 0;
    state.world.partyMapIndex = 0;
    state.world.party.mapX = 1;
    state.world.party.mapY = 1;
    state.world.party.direction = 1;
    state.world.party.activeChampionIndex = 0;
    state.world.party.champions[0].direction = 1;

    state.world.lifecycle.champions[0]
        .skills20[DM1_SKILL_IDX_PRIEST].experience = 490;
    state.world.party.champions[0].skillLevels[DM1_SKILL_IDX_PRIEST] = 1;
    state.world.party.champions[0].attributes[CHAMPION_ATTR_STRENGTH] = 100;
    state.world.party.champions[0].attributes[CHAMPION_ATTR_DEXTERITY] = 100;
    state.world.party.champions[0].attributes[CHAMPION_ATTR_VITALITY] = 100;
    state.world.lifecycle.champions[0].maxHealth = 100;
    state.world.lifecycle.champions[0].maxStamina = 100;
    state.world.lifecycle.champions[0].maxMana = 20;

    groups[0].next = THING_ENDOFLIST;
    groups[0].creatureType = 2;
    groups[0].count = 0;
    groups[0].health[0] = 25;
    groups[0].cells = 0xFF;
    groups[0].behavior = DM1_BEHAVIOR_ATTACK;
    things.loaded = 1;
    things.squareFirstThings = squareFirstThings;
    things.squareFirstThingCount = 1;
    things.groups = groups;
    things.groupCount = 1;
    state.world.things = &things;
    state.world.creatureAICount = 1;
    state.world.creatureAI[0].stateKind = AI_STATE_ATTACK;
    state.world.creatureAI[0].groupMapIndex = 0;
    state.world.creatureAI[0].groupMapX = 2;
    state.world.creatureAI[0].groupMapY = 1;
    state.world.creatureAI[0].reserved0 = 0;
    bind_f0401_native_group_fixture(&state, &dungeon, &things, rawFrightGroup);

    ASSERT_EQ(M11_GameView_TriggerNonMeleeActionByIndex(&state, 0, 4), 1,
              "BLOW HORN frightens front group before F0304 XP award");
    ASSERT_EQ(state.world.lifecycle.champions[0]
                  .skills20[DM1_SKILL_IDX_INFLUENCE].experience,
              21,
              "F0401 and F0407 award BLOW HORN XP to hidden Influence skill");
    ASSERT_EQ(state.world.lifecycle.champions[0]
                  .skills20[DM1_SKILL_IDX_INFLUENCE].temporaryExperience,
              3,
              "F0304 adds bounded temporary XP to Influence");
    ASSERT_EQ(state.world.lifecycle.champions[0]
                  .skills20[DM1_SKILL_IDX_PRIEST].experience,
              511,
              "F0304 propagates Influence XP to Priest base skill");
    ASSERT_EQ(state.world.lifecycle.champions[0]
                  .skills20[DM1_SKILL_IDX_PRIEST].temporaryExperience,
              0,
              "F0304 CHAMPION.C:887-895 awards temporary XP only to Influence");
    ASSERT_EQ(state.world.party.champions[0]
                  .skillLevels[DM1_SKILL_IDX_PRIEST],
              2,
              "F0401 F0304 level-up syncs Priest level back to party state");
}

static void test_block_action_spends_source_stamina(void) {
    static M11_GameViewState state;
    seed_state(&state, 20, 1);

    (void)M11_GameView_TriggerNonMeleeActionByIndex(&state, 0, 1); /* BLOCK */

    ASSERT_EQ(state.world.party.champions[0].stamina.current, 16,
              "BLOCK spends source base stamina when jitter is zero");
    ASSERT_EQ(state.world.party.champions[0].hp.current, 100,
              "normal action stamina drain does not damage HP");
}

static void test_flip_action_prints_source_message_and_keeps_common_tail(void) {
    static M11_GameViewState state;
    DM1_ActionXpRoute route;
    const char* message;
    int expectedStaminaCost;
    uint32_t actionTick;

    seed_state(&state, 100, 62);
    state.world.lifecycle.lastCreatureAttackTime = state.world.gameTick;
    actionTick = state.world.gameTick;
    (void)F0730_COMBAT_RngInit_Compat(&state.world.masterRng, 3u);
    expectedStaminaCost =
        dm1_v1_graphic560_action_stamina_get_pc34(DM1_ACTION_FLIP) +
        (int)((state.world.gameTick + (uint32_t)DM1_ACTION_FLIP) & 1u);

    ASSERT_EQ(dm1_v1_action_xp_route(DM1_ACTION_FLIP, &route), 1,
              "FLIP has a source G0496/G0497 route");
    if (!route.valid) return;
    ASSERT_EQ(M11_GameView_TriggerNonMeleeActionByIndex(
                  &state, 0, DM1_ACTION_FLIP),
              1,
              "FLIP performs the ReDMCSB F0407 coin-message branch");
    ASSERT_EQ(M11_GameView_GetProjectileCount(&state), 0,
              "FLIP does not create a projectile");
    ASSERT_EQ(state.world.party.champions[0].stamina.current,
              100 - expectedStaminaCost,
              "FLIP spends the common G0494 stamina tail");
    ASSERT_EQ(state.actionDisabledTicks[0],
              action_disabled_ticks_for_test(DM1_ACTION_FLIP) - 1,
              "accepted FLIP ends once: C11=T+D, public time T+1");
    ASSERT_EQ(state.actionDisabledIndex[0], DM1_ACTION_FLIP,
              "FLIP records the source action index while disabled");
    ASSERT_EQ(state.world.lifecycle.champions[0]
                  .skills20[route.skillIndex].experience,
              route.experienceGain,
              "FLIP awards G0497 action XP to its action skill");
    if (route.baseSkillIndex != route.skillIndex) {
        ASSERT_EQ(state.world.lifecycle.champions[0]
                      .skills20[route.baseSkillIndex].experience,
                  route.experienceGain,
                  "FLIP propagates G0497 XP to the base skill");
    }
    ASSERT_EQ(M11_GameView_GetMessageLogCount(&state) >= 2, 1,
              "FLIP writes the action cue plus source coin message");
    message = M11_GameView_GetMessageLogEntry(&state, 0);
    ASSERT_EQ(message != NULL &&
                  (strstr(message, "IT COMES UP HEADS.") != NULL ||
                   strstr(message, "IT COMES UP TAILS.") != NULL),
              1,
              "FLIP prints the ReDMCSB heads/tails message");
    {
        const DM1_V1_MessageRow* visible = dm1_v1_text_get_row(
            &state.dm1V1TextMessage, DM1_V1_MESSAGE_AREA_ROW_COUNT - 1);
        ASSERT_EQ(visible != NULL &&
                      (strcmp(visible->text, "IT COMES UP HEADS.") == 0 ||
                       strcmp(visible->text, "IT COMES UP TAILS.") == 0),
                  1,
                  "FLIP publishes the exact F0381 result in C015");
        ASSERT_EQ(visible ? visible->color : -1, DM1_V1_COLOR_CYAN,
                  "FLIP publishes the F0381 result in C04 cyan");
        /* F0381 snapshots G0301_l_GameTime when the message is published;
         * the common action tail advances the host tick afterward. */
        ASSERT_EQ(visible ? visible->expirationTime : -1,
                  (long)actionTick +
                      DM1_V1_MESSAGE_ROW_EXPIRATION_TICKS,
                  "FLIP C015 message expires 70 ticks after the action");
    }
}

static void test_throw_action_removes_action_hand_object(void) {
    static M11_GameViewState state;
    struct DungeonThings_Compat things;
    struct DungeonWeapon_Compat weapons[1];
    unsigned char rawWeapon[4];
    unsigned short thrownThing;
    int expectedCommonStaminaCost;

    seed_state(&state, 100, 99);
    memset(&things, 0, sizeof(things));
    memset(weapons, 0, sizeof(weapons));
    memset(rawWeapon, 0, sizeof(rawWeapon));
    weapons[0].type = 8; /* Dagger: weight 5, class 2, kinetic 19. */
    things.loaded = 1;
    things.weapons = weapons;
    things.weaponCount = 1;
    things.rawThingData[THING_TYPE_WEAPON] = rawWeapon;
    things.thingCounts[THING_TYPE_WEAPON] = 1;
    rawWeapon[2] = 8;
    state.world.things = &things;
    state.world.lifecycle.lastCreatureAttackTime = 50;
    state.world.party.direction = 1;
    state.world.party.champions[0].cell = 2;
    state.world.party.champions[0].direction = 3;
    state.world.party.champions[0].attributes[CHAMPION_ATTR_STRENGTH] = 40;
    state.world.party.champions[0].maxLoad = 420;
    state.world.party.champions[0].food = -1;
    state.world.party.champions[0].water = -1;
    (void)F0730_COMBAT_RngInit_Compat(&state.world.masterRng, 1u);
    expectedCommonStaminaCost =
        dm1_v1_graphic560_action_stamina_get_pc34(DM1_ACTION_THROW) +
        (int)((state.world.gameTick + (uint32_t)DM1_ACTION_THROW) & 1u);
    thrownThing = make_thing(THING_TYPE_WEAPON, 0);
    state.world.party.champions[0].inventory[CHAMPION_SLOT_ACTION_HAND] =
        thrownThing;

    ASSERT_EQ(M11_GameView_TriggerNonMeleeActionByIndex(&state, 0, 42), 1,
              "THROW action spawns projectile");
    ASSERT_EQ(M11_GameView_GetProjectileCount(&state), 1,
              "THROW action creates one live projectile");
    ASSERT_EQ(state.world.party.champions[0]
                  .inventory[CHAMPION_SLOT_ACTION_HAND],
              THING_NONE,
              "THROW removes object from action hand after projectile spawn");
    ASSERT_EQ(expectedCommonStaminaCost, 1,
              "THROW fixture forces the G0494 zero-base F0407 jitter tail");
    ASSERT_EQ(state.world.party.champions[0].stamina.current,
              100 - 2 - expectedCommonStaminaCost,
              "THROW spends F0305 object-weight stamina plus F0407 jitter");
    ASSERT_EQ(state.world.party.champions[0].direction, 1,
              "THROW mirrors F0406 champion direction to party direction");
    ASSERT_EQ(state.world.lifecycle.champions[0]
                  .skills20[LIFECYCLE_SKILL_THROW].experience,
              ((8 + 4 + (19 >> 2)) >> 1) + (5 >> 1),
              "THROW F0304 unsigned startup halves F0328 and G0497 independently");
    ASSERT_EQ(state.world.lifecycle.champions[0]
                  .skills20[LIFECYCLE_SKILL_NINJA].experience,
              ((8 + 4 + (19 >> 2)) >> 1) + (5 >> 1),
              "THROW propagates both startup-scaled XP sources to Ninja");
    ASSERT_EQ(state.world.lifecycle.champions[0]
                  .skills20[LIFECYCLE_SKILL_THROW].temporaryExperience,
              1 + 1,
              "THROW adds bounded(1, XP/8, 100) separately for both awards");
    ASSERT_EQ(state.world.projectiles.entries[0].cell, 2,
              "THROW uses F0407 side-derived launch cell");
    ASSERT_EQ(state.world.projectiles.entries[0].direction, 1,
              "THROW keeps projectile direction at party direction");
    /* CHAMPION.C F0328 awards F0304 Throw XP only after the first F0312
     * strength calculation; the authenticated RNG 6/7/20 seed yields 75. */
    ASSERT_EQ(state.world.projectiles.entries[0].kineticEnergy, 75,
              "THROW passes source-ordered F0328 kinetic energy to projectile create");
    ASSERT_EQ(state.world.projectiles.entries[0].attack, 40,
              "THROW passes F0328 bounded attack to projectile create");
    ASSERT_EQ(state.world.projectiles.entries[0].launcherStrength, 40,
              "THROW carries F0328 attack into F0217 kinetic pass-through strength");
    ASSERT_EQ(state.world.projectiles.entries[0].stepEnergy, 10,
              "THROW passes F0328 step energy to projectile create");
    ASSERT_EQ(state.world.projectiles.entries[0].reserved1, thrownThing,
              "THROW preserves removed object Thing identity on projectile");
    ASSERT_EQ(state.world.projectileDisabledMovementTicks, 3,
              "THROW sets source projectile movement-disable ticks before the action tick decrements them");
    ASSERT_EQ(state.world.lastProjectileDisabledMovementDirection, 1,
              "THROW records source projectile movement-disable direction");
    ASSERT_EQ(state.audioState.lastSoundIndex, DM1_SND_COMBAT,
              "THROW requests the F0328 M563 combat sound");
    ASSERT_EQ(state.actionDisabledTicks[0], 3,
              "THROW keeps the inner F0328/F0330 disable after the action tick decrements it");
    ASSERT_EQ(state.actionDisabledIndex[0], 0xFF,
              "THROW has no F0407 disabled-action index when G0491 is zero");
    ASSERT_EQ(state.actionEnableSlotOrdinal[0],
              2, /* M000_INDEX_TO_ORDINAL(C01_SLOT_ACTION_HAND) */
              "THROW stores C01's source 1-based slot ordinal on the enable-action event");
}

static void test_throw_full_projectile_list_still_accepts_f0328(void) {
    static M11_GameViewState state;
    struct DungeonThings_Compat things;
    struct DungeonWeapon_Compat weapons[1];
    unsigned char rawWeapon[4];
    unsigned short thrownThing;
    int expectedCommonStaminaCost;

    seed_state(&state, 100, 99);
    memset(&things, 0, sizeof(things));
    memset(weapons, 0, sizeof(weapons));
    memset(rawWeapon, 0, sizeof(rawWeapon));
    weapons[0].type = 8; /* Dagger: weight 5, class 2, kinetic 19. */
    things.loaded = 1;
    things.weapons = weapons;
    things.weaponCount = 1;
    things.rawThingData[THING_TYPE_WEAPON] = rawWeapon;
    things.thingCounts[THING_TYPE_WEAPON] = 1;
    rawWeapon[2] = 8;
    state.world.things = &things;
    state.world.lifecycle.lastCreatureAttackTime = 50;
    state.world.party.direction = 1;
    state.world.party.champions[0].cell = 2;
    state.world.party.champions[0].direction = 3;
    state.world.party.champions[0].attributes[CHAMPION_ATTR_STRENGTH] = 40;
    state.world.party.champions[0].maxLoad = 420;
    state.world.party.champions[0].food = -1;
    state.world.party.champions[0].water = -1;
    state.world.projectiles.count = PROJECTILE_LIST_CAPACITY;
    (void)F0730_COMBAT_RngInit_Compat(&state.world.masterRng, 1u);
    expectedCommonStaminaCost =
        dm1_v1_graphic560_action_stamina_get_pc34(DM1_ACTION_THROW) +
        (int)((state.world.gameTick + (uint32_t)DM1_ACTION_THROW) & 1u);
    thrownThing = make_thing(THING_TYPE_WEAPON, 0);
    state.world.party.champions[0].inventory[CHAMPION_SLOT_ACTION_HAND] =
        thrownThing;

    {
        uint32_t commandTime = state.world.gameTick;
        ASSERT_EQ(M11_GameView_TriggerNonMeleeActionByIndex(
                      &state, 0, DM1_ACTION_THROW),
                  1,
                  "full-list THROW still returns accepted F0328 result");
        /* F0328 returns TRUE after void F0212: the diagnostic PJE-05
         * capacity drop does not undo the accepted action or inner F0330. */
        assert_public_c11_deadline(&state, commandTime, 4);
    }
    ASSERT_EQ(state.world.projectiles.count, PROJECTILE_LIST_CAPACITY,
              "full-list THROW does not allocate past the PJE-05 cap");
    ASSERT_EQ(state.world.party.champions[0]
                  .inventory[CHAMPION_SLOT_ACTION_HAND],
              THING_NONE,
              "accepted full-list THROW still clears the action hand");
    ASSERT_EQ(expectedCommonStaminaCost, 1,
              "full-list THROW fixture forces the same F0407 jitter tail");
    ASSERT_EQ(state.world.party.champions[0].stamina.current,
              100 - 2 - expectedCommonStaminaCost,
              "full-list THROW spends F0305 stamina plus F0407 jitter");
    ASSERT_EQ(state.world.lifecycle.champions[0]
                  .skills20[LIFECYCLE_SKILL_THROW].experience,
              ((8 + 4 + (19 >> 2)) >> 1) + (5 >> 1),
              "full-list THROW preserves both F0304 unsigned-startup-scaled awards");
    ASSERT_EQ(state.world.lifecycle.champions[0]
                  .skills20[LIFECYCLE_SKILL_NINJA].experience,
              ((8 + 4 + (19 >> 2)) >> 1) + (5 >> 1),
              "full-list THROW propagates both startup-scaled XP sources to Ninja");
    ASSERT_EQ(state.world.projectileDisabledMovementTicks, 0,
              "dropped full-list THROW does not set live-projectile movement lockout");
    ASSERT_EQ(state.audioState.lastSoundIndex, DM1_SND_COMBAT,
              "full-list THROW still requests the F0328 M563 combat sound");
    ASSERT_EQ(state.actionDisabledTicks[0], 3,
              "full-list THROW keeps the inner F0328/F0330 disable");
    ASSERT_EQ(state.actionDisabledIndex[0], 0xFF,
              "full-list THROW has no F0407 disabled-action overwrite");
    ASSERT_EQ(state.actionEnableSlotOrdinal[0],
              2, /* M000_INDEX_TO_ORDINAL(C01_SLOT_ACTION_HAND) */
              "full-list THROW keeps C01's source 1-based enable slot");
}

static void test_throw_uses_post_f0304_throw_level_for_projectile(void) {
    static M11_GameViewState state;
    struct DungeonThings_Compat things;
    struct DungeonJunk_Compat junks[1];
    unsigned char rawJunk[4];
    unsigned short thrownThing;

    seed_state(&state, 100, 70);
    memset(&things, 0, sizeof(things));
    memset(junks, 0, sizeof(junks));
    memset(rawJunk, 0, sizeof(rawJunk));
    junks[0].next = THING_ENDOFLIST;
    junks[0].type = 0; /* ReDMCSB C00_JUNK_COMPASS, weight 1. */
    things.loaded = 1;
    things.junks = junks;
    things.junkCount = 1;
    things.rawThingData[THING_TYPE_JUNK] = rawJunk;
    things.thingCounts[THING_TYPE_JUNK] = 1;
    rawJunk[0] = (unsigned char)(THING_ENDOFLIST & 0xffu);
    rawJunk[1] = (unsigned char)(THING_ENDOFLIST >> 8);
    rawJunk[2] = 0; /* ReDMCSB C00_JUNK_COMPASS. */
    state.world.things = &things;
    state.world.lifecycle.lastCreatureAttackTime =
        state.world.gameTick + 1;
    state.world.party.direction = 1;
    state.world.party.champions[0].cell = 2;
    state.world.party.champions[0].attributes[CHAMPION_ATTR_STRENGTH] = 40;
    state.world.party.champions[0].maxLoad = 420;
    /* F0328 compass award is 8 after startup halve/recent double.
     * Seed 492 so the inner award itself reaches 500, before F0407. */
    state.world.lifecycle.champions[0]
        .skills20[LIFECYCLE_SKILL_NINJA].experience = 492;
    state.world.lifecycle.champions[0]
        .skills20[LIFECYCLE_SKILL_THROW].experience = 492;
    (void)F0730_COMBAT_RngInit_Compat(&state.world.masterRng, 1u);
    thrownThing = make_thing(THING_TYPE_JUNK, 0);
    state.world.party.champions[0].inventory[CHAMPION_SLOT_ACTION_HAND] =
        thrownThing;

    ASSERT_EQ(M11_GameView_TriggerNonMeleeActionByIndex(
                  &state, 0, DM1_ACTION_THROW),
              1,
              "THROW level-up fixture creates a projectile");
    ASSERT_EQ(M11_GameView_GetProjectileCount(&state), 1,
              "THROW level-up fixture has one live projectile");
    ASSERT_EQ(state.world.projectiles.entries[0].stepEnergy, 9,
              "F0328 uses post-F0304 F0303(THROW) level for same-throw step energy");
    ASSERT_EQ(state.world.lifecycle.champions[0]
                  .skills20[LIFECYCLE_SKILL_THROW].experience >= 500,
              1,
              "F0328 Throw XP crosses the first hidden-skill threshold");
}

static void test_direct_throw_empty_action_hand_keeps_f0407_tail(void) {
    static M11_GameViewState state;
    DM1_ActionXpRoute route;
    int expectedActionXp;
    int expectedStaminaCost;
    int expectedDisabledTicks;

    seed_state(&state, 100, 58);
    state.world.lifecycle.lastCreatureAttackTime = state.world.gameTick;
    state.world.party.direction = 1;
    state.world.party.champions[0].cell = 2;
    state.world.party.champions[0].direction = 3;
    state.world.party.champions[0].inventory[CHAMPION_SLOT_ACTION_HAND] =
        THING_NONE;

    ASSERT_EQ(dm1_v1_action_xp_route(DM1_ACTION_THROW, &route), 1,
              "empty-hand THROW has a source G0496/G0497 route");
    if (!route.valid) return;
    /* F0304:866 unsigned startup stale halve, then :883 recent double. */
    expectedActionXp = (route.experienceGain >> 1) * 2;
    expectedStaminaCost =
        dm1_v1_graphic560_action_stamina_get_pc34(DM1_ACTION_THROW);
    expectedDisabledTicks = action_disabled_ticks_for_test(DM1_ACTION_THROW);

    ASSERT_EQ(M11_GameView_TriggerNonMeleeActionByIndex(
                  &state, 0, DM1_ACTION_THROW),
              0,
              "empty action-hand THROW returns F0328/F0407 failure");
    ASSERT_EQ(M11_GameView_GetProjectileCount(&state), 0,
              "empty action-hand THROW creates no projectile");
    ASSERT_EQ(state.world.party.champions[0]
                  .inventory[CHAMPION_SLOT_ACTION_HAND],
              THING_NONE,
              "empty action-hand THROW leaves the action hand empty");
    ASSERT_EQ(state.world.party.champions[0].direction, 1,
              "empty action-hand THROW still mirrors F0406 direction");
    ASSERT_EQ(state.actionDisabledTicks[0],
              expectedDisabledTicks,
              "empty action-hand THROW keeps the common G0491 disabled tail");
    ASSERT_EQ(state.actionDisabledIndex[0],
              expectedDisabledTicks ? DM1_ACTION_THROW : 255,
              "empty action-hand THROW records disabled action only when G0491 is nonzero");
    ASSERT_EQ(state.world.party.champions[0].stamina.current,
              100 - expectedStaminaCost,
              "empty action-hand THROW still spends common G0494 stamina");
    ASSERT_EQ(state.world.lifecycle.champions[0]
                  .skills20[route.skillIndex].experience,
              expectedActionXp,
              "empty action-hand THROW still awards common G0497 XP");
    ASSERT_EQ(state.world.lifecycle.champions[0]
                  .skills20[route.baseSkillIndex].experience,
              expectedActionXp,
              "empty action-hand THROW still propagates common G0497 XP");
    ASSERT_EQ(state.world.projectileDisabledMovementTicks, 0,
              "empty action-hand THROW does not set F0328 movement-disable ticks");
    ASSERT_EQ(state.actionEnableSlotOrdinal[0], 0xFF,
              "empty action-hand THROW does not store an enable-action slot ordinal");
}

static void test_throw_ven_potion_launches_removepotion_projectile(void) {
    static M11_GameViewState state;
    struct DungeonThings_Compat things;
    struct DungeonPotion_Compat potions[1];
    unsigned char rawPotion[4];
    unsigned short thrownThing;

    seed_state(&state, 100, 100);
    memset(&things, 0, sizeof(things));
    memset(potions, 0, sizeof(potions));
    memset(rawPotion, 0, sizeof(rawPotion));
    potions[0].next = THING_ENDOFLIST;
    potions[0].power = 0;
    potions[0].type = 3; /* ReDMCSB C03_POTION_VEN_POTION. */
    things.loaded = 1;
    things.potions = potions;
    things.potionCount = 1;
    things.rawThingData[THING_TYPE_POTION] = rawPotion;
    things.thingCounts[THING_TYPE_POTION] = 1;
    rawPotion[0] = (unsigned char)(THING_ENDOFLIST & 0xffu);
    rawPotion[1] = (unsigned char)(THING_ENDOFLIST >> 8);
    rawPotion[3] = 3; /* ReDMCSB C03_POTION_VEN_POTION. */
    state.world.things = &things;
    state.world.lifecycle.lastCreatureAttackTime = 50;
    state.world.party.direction = 1;
    state.world.party.champions[0].cell = 2;
    state.world.party.champions[0].attributes[CHAMPION_ATTR_STRENGTH] = 40;
    state.world.party.champions[0].maxLoad = 420;
    (void)F0730_COMBAT_RngInit_Compat(&state.world.masterRng, 1u);
    thrownThing = make_thing(THING_TYPE_POTION, 0);
    state.world.party.champions[0].inventory[CHAMPION_SLOT_ACTION_HAND] =
        thrownThing;

    ASSERT_EQ(M11_GameView_TriggerNonMeleeActionByIndex(&state, 0, 42), 1,
              "THROW action accepts Ven potion projectile");
    ASSERT_EQ(M11_GameView_GetProjectileCount(&state), 1,
              "THROW Ven potion creates one live projectile");
    ASSERT_EQ(state.world.party.champions[0]
                  .inventory[CHAMPION_SLOT_ACTION_HAND],
              THING_NONE,
              "THROW Ven potion removes action-hand potion");
    ASSERT_EQ(state.world.projectiles.entries[0].projectileCategory,
              PROJECTILE_CATEGORY_KINETIC,
              "THROW Ven potion keeps thrown-object projectile category");
    ASSERT_EQ(state.world.projectiles.entries[0].projectileSubtype,
              PROJECTILE_SUBTYPE_POISON_CLOUD,
              "THROW Ven potion stores poison-cloud impact subtype");
    ASSERT_EQ(state.world.projectiles.entries[0].kineticEnergy, 36,
              "THROW Ven potion includes F0140 potion weight in F0312 throw strength");
    ASSERT_EQ(state.world.projectiles.entries[0].associatedPotionPower, 0,
              "THROW zero-power Ven potion carries source potion power");
    ASSERT_EQ(state.world.projectiles.entries[0].poisonAttack, 0,
              "THROW zero-power Ven potion carries zero poison payload");
    ASSERT_EQ(state.world.projectiles.entries[0].flags
                  & PROJECTILE_FLAG_REMOVE_POTION_ON_IMPACT,
              PROJECTILE_FLAG_REMOVE_POTION_ON_IMPACT,
              "THROW zero-power Ven potion still sets RemovePotion impact flag");
    ASSERT_EQ(state.world.projectiles.entries[0].reserved1, thrownThing,
              "THROW Ven potion preserves removed potion Thing identity");
}

static void test_throw_ven_potion_advances_to_wall_impact_and_consumes(void) {
    static M11_GameViewState state;
    struct DungeonDatState_Compat dungeon;
    struct DungeonMapDesc_Compat maps[1];
    struct DungeonMapTiles_Compat tiles[1];
    unsigned char squareData[12];
    struct DungeonThings_Compat things;
    struct DungeonPotion_Compat potions[1];
    unsigned char rawPotionData[4];
    unsigned char* rawThingData[DUNGEON_THING_TYPE_COUNT];
    int thingCounts[DUNGEON_THING_TYPE_COUNT];
    unsigned short thrownThing;
    int i;

    seed_state(&state, 100, 100);
    memset(&dungeon, 0, sizeof(dungeon));
    memset(maps, 0, sizeof(maps));
    memset(tiles, 0, sizeof(tiles));
    memset(squareData, 0, sizeof(squareData));
    memset(&things, 0, sizeof(things));
    memset(potions, 0, sizeof(potions));
    memset(rawPotionData, 0, sizeof(rawPotionData));
    memset(rawThingData, 0, sizeof(rawThingData));
    memset(thingCounts, 0, sizeof(thingCounts));
    for (i = 0; i < 12; ++i) {
        squareData[i] = square_for_test(DUNGEON_ELEMENT_CORRIDOR, 0);
    }
    squareData[(3 * 3) + 1] = square_for_test(DUNGEON_ELEMENT_WALL, 0);

    potions[0].next = THING_ENDOFLIST;
    potions[0].power = 77;
    potions[0].type = 3; /* ReDMCSB C03_POTION_VEN_POTION. */
    rawPotionData[0] = (unsigned char)(THING_ENDOFLIST & 0xFFu);
    rawPotionData[1] = (unsigned char)((THING_ENDOFLIST >> 8) & 0xFFu);
    rawPotionData[2] = 77;
    rawPotionData[3] = 3;
    rawThingData[THING_TYPE_POTION] = rawPotionData;
    thingCounts[THING_TYPE_POTION] = 1;

    things.loaded = 1;
    things.potions = potions;
    things.potionCount = 1;
    memcpy(things.rawThingData, rawThingData, sizeof(rawThingData));
    memcpy(things.thingCounts, thingCounts, sizeof(thingCounts));

    state.world.things = &things;
    state.world.party.mapIndex = 0;
    state.world.partyMapIndex = 0;
    state.world.party.mapX = 1;
    state.world.party.mapY = 1;
    state.world.party.direction = 1;
    state.world.lifecycle.lastCreatureAttackTime = 50;
    state.world.party.champions[0].cell = 2;
    state.world.party.champions[0].attributes[CHAMPION_ATTR_STRENGTH] = 40;
    state.world.party.champions[0].maxLoad = 420;
    (void)F0730_COMBAT_RngInit_Compat(&state.world.masterRng, 1u);
    thrownThing = make_thing(THING_TYPE_POTION, 0);
    state.world.party.champions[0].inventory[CHAMPION_SLOT_ACTION_HAND] =
        thrownThing;

    ASSERT_EQ(M11_GameView_TriggerNonMeleeActionByIndex(&state, 0, 42), 1,
              "THROW Ven potion starts end-to-end projectile route");
    ASSERT_EQ(state.world.projectiles.entries[0].firstMoveGraceFlag, 1,
              "THROW Ven potion starts with first-move grace");
    ASSERT_EQ(state.world.projectiles.entries[0].projectileSubtype,
              PROJECTILE_SUBTYPE_POISON_CLOUD,
              "THROW Ven potion starts as poison cloud impact subtype");

    dungeon.header.mapCount = 1;
    dungeon.maps = maps;
    dungeon.tiles = tiles;
    dungeon.tilesLoaded = 1;
    maps[0].width = 4;
    maps[0].height = 3;
    tiles[0].squareData = squareData;
    tiles[0].squareCount = 12;
    state.world.dungeon = &dungeon;

    M11_GameView_AdvanceProjectilesOnce(&state);
    ASSERT_EQ(M11_GameView_GetProjectileCount(&state), 1,
              "THROW Ven potion first advance keeps projectile live");
    ASSERT_EQ(state.world.projectiles.entries[0].mapX, 2,
              "THROW Ven potion first grace advance crosses to east square");
    ASSERT_EQ(state.world.projectiles.entries[0].firstMoveGraceFlag, 0,
              "THROW Ven potion first advance consumes grace flag");

    state.world.gameTick = 102;
    M11_GameView_AdvanceProjectilesOnce(&state);
    ASSERT_EQ(M11_GameView_GetProjectileCount(&state), 1,
              "THROW Ven potion second advance stays live on intra-cell flip");
    ASSERT_EQ(state.world.projectiles.entries[0].mapX, 2,
              "THROW Ven potion second advance stays in current square");
    ASSERT_EQ(state.world.projectiles.entries[0].cell, 2,
              "THROW Ven potion second advance flips cell by parity");

    /* PROJEXPL.C F0219:717-725 calls F0217 with the current source
     * square before crossing; F0217:440/585 passes it to F0213. */
    struct ProjectileInstance_Compat beforeWallImpact = state.world.projectiles.entries[0];
    ASSERT_EQ(beforeWallImpact.mapIndex, 0, "wall impact source map");
    ASSERT_EQ(beforeWallImpact.mapX, 2, "wall impact source x before crossing");
    ASSERT_EQ(beforeWallImpact.mapY, 1, "wall impact source y before crossing");
    ASSERT_EQ(beforeWallImpact.direction, 1, "wall impact eastbound source direction");
    ASSERT_EQ(beforeWallImpact.cell, 2, "wall impact source cell before crossing");
    state.world.gameTick = 103;
    M11_GameView_AdvanceProjectilesOnce(&state);
    ASSERT_EQ(M11_GameView_GetProjectileCount(&state), 0,
              "THROW Ven potion third advance impacts wall and despawns");
    ASSERT_EQ(M11_GameView_CountCellExplosions(&state.world,
                  beforeWallImpact.mapIndex, beforeWallImpact.mapX, beforeWallImpact.mapY), 1,
              "THROW Ven potion wall impact explodes on source square");
    ASSERT_EQ(M11_GameView_CountCellExplosions(&state.world, 0, 3, 1), 0,
              "THROW Ven potion does not create explosion inside blocking wall");
    ASSERT_EQ(state.world.explosions.entries[0].explosionType,
              C007_EXPLOSION_POISON_CLOUD,
              "THROW Ven potion wall impact maps to poison cloud");
    ASSERT_EQ(state.world.explosions.entries[0].attack, 77,
              "THROW Ven potion wall impact uses potion power");
    ASSERT_EQ(state.world.explosions.entries[0].cell,
              EXPLOSION_CELL_CENTERED,
              "THROW Ven potion wall impact creates centered cloud");
    ASSERT_EQ(potions[0].next, THING_NONE,
              "THROW Ven potion wall impact consumes decoded potion thing");
    ASSERT_EQ(rawPotionData[0] | (rawPotionData[1] << 8), THING_NONE,
              "THROW Ven potion wall impact consumes raw potion thing");
}

static void test_m10_owned_projectile_is_not_advanced_by_m11_tick(void) {
    static M11_GameViewState state;
    struct DungeonDatState_Compat dungeon;
    struct DungeonMapDesc_Compat maps[1];
    struct DungeonMapTiles_Compat tiles[1];
    unsigned char squareData[12];
    int i;

    seed_state(&state, 100, 100);
    memset(&dungeon, 0, sizeof(dungeon));
    memset(maps, 0, sizeof(maps));
    memset(tiles, 0, sizeof(tiles));
    for (i = 0; i < 12; ++i) squareData[i] = square_for_test(DUNGEON_ELEMENT_CORRIDOR, 0);
    dungeon.header.mapCount = 1;
    dungeon.maps = maps;
    dungeon.tiles = tiles;
    dungeon.tilesLoaded = 1;
    maps[0].width = 4;
    maps[0].height = 3;
    tiles[0].squareData = squareData;
    tiles[0].squareCount = 12;
    state.world.dungeon = &dungeon;
    state.world.projectiles.entries[0].slotIndex = 0;
    state.world.projectiles.entries[0].reserved3 = 1;
    state.world.projectiles.entries[0].mapIndex = 0;
    state.world.projectiles.entries[0].mapX = 1;
    state.world.projectiles.entries[0].mapY = 1;
    state.world.projectiles.entries[0].direction = 1;
    state.world.projectiles.entries[0].cell = 0;
    state.world.projectiles.entries[0].scheduledAtTick = 100;
    state.world.projectiles.count = 1;
    state.world.timeline.events[0].kind = TIMELINE_EVENT_PROJECTILE_MOVE;
    state.world.timeline.events[0].aux0 = 0;
    state.world.timeline.count = 1;
    state.world.pc34OriginalC3C4ReceiptValid = 1;
    state.world.pc34M10ProjectileDispatchMask = UINT64_C(1);
    state.world.pc34M10ProjectileDispatchTick = state.world.gameTick;

    M11_GameView_ProcessTickEmissions(&state);
    ASSERT_EQ(state.world.projectiles.entries[0].mapX, 1,
              "M11 leaves M10 C48/C49-owned projectile position unchanged");
    ASSERT_EQ(state.world.projectiles.entries[0].cell, 0,
              "M11 leaves M10 C48/C49-owned projectile cell unchanged");
    ASSERT_EQ(state.world.timeline.count, 1,
              "M11 preserves the M10 projectile timeline owner");
}

static void test_throw_ful_bomb_advances_to_wall_impact_and_consumes(void) {
    static M11_GameViewState state;
    struct DungeonDatState_Compat dungeon;
    struct DungeonMapDesc_Compat maps[1];
    struct DungeonMapTiles_Compat tiles[1];
    unsigned char squareData[12];
    struct DungeonThings_Compat things;
    struct DungeonPotion_Compat potions[1];
    unsigned char rawPotionData[4];
    unsigned char* rawThingData[DUNGEON_THING_TYPE_COUNT];
    int thingCounts[DUNGEON_THING_TYPE_COUNT];
    unsigned short thrownThing;
    int i;

    seed_state(&state, 100, 100);
    memset(&dungeon, 0, sizeof(dungeon));
    memset(maps, 0, sizeof(maps));
    memset(tiles, 0, sizeof(tiles));
    memset(squareData, 0, sizeof(squareData));
    memset(&things, 0, sizeof(things));
    memset(potions, 0, sizeof(potions));
    memset(rawPotionData, 0, sizeof(rawPotionData));
    memset(rawThingData, 0, sizeof(rawThingData));
    memset(thingCounts, 0, sizeof(thingCounts));
    for (i = 0; i < 12; ++i) {
        squareData[i] = square_for_test(DUNGEON_ELEMENT_CORRIDOR, 0);
    }
    squareData[(3 * 3) + 1] = square_for_test(DUNGEON_ELEMENT_WALL, 0);

    potions[0].next = THING_ENDOFLIST;
    potions[0].power = 96;
    potions[0].type = 19; /* ReDMCSB C19_POTION_FUL_BOMB. */
    rawPotionData[0] = (unsigned char)(THING_ENDOFLIST & 0xFFu);
    rawPotionData[1] = (unsigned char)((THING_ENDOFLIST >> 8) & 0xFFu);
    rawPotionData[2] = 96;
    rawPotionData[3] = 19;
    rawThingData[THING_TYPE_POTION] = rawPotionData;
    thingCounts[THING_TYPE_POTION] = 1;

    things.loaded = 1;
    things.potions = potions;
    things.potionCount = 1;
    memcpy(things.rawThingData, rawThingData, sizeof(rawThingData));
    memcpy(things.thingCounts, thingCounts, sizeof(thingCounts));

    state.world.things = &things;
    state.world.party.mapIndex = 0;
    state.world.partyMapIndex = 0;
    state.world.party.mapX = 1;
    state.world.party.mapY = 1;
    state.world.party.direction = 1;
    state.world.lifecycle.lastCreatureAttackTime = 50;
    state.world.party.champions[0].cell = 2;
    state.world.party.champions[0].attributes[CHAMPION_ATTR_STRENGTH] = 40;
    state.world.party.champions[0].maxLoad = 420;
    (void)F0730_COMBAT_RngInit_Compat(&state.world.masterRng, 1u);
    thrownThing = make_thing(THING_TYPE_POTION, 0);
    state.world.party.champions[0].inventory[CHAMPION_SLOT_ACTION_HAND] =
        thrownThing;

    ASSERT_EQ(M11_GameView_TriggerNonMeleeActionByIndex(&state, 0, 42), 1,
              "THROW Ful Bomb starts end-to-end projectile route");
    ASSERT_EQ(state.world.projectiles.entries[0].projectileSubtype,
              PROJECTILE_SUBTYPE_FIREBALL,
              "THROW Ful Bomb starts as fireball impact subtype");
    ASSERT_EQ(state.world.projectiles.entries[0].associatedPotionPower, 96,
              "THROW Ful Bomb carries potion power to projectile");
    ASSERT_EQ(state.world.projectiles.entries[0].flags
                  & PROJECTILE_FLAG_REMOVE_POTION_ON_IMPACT,
              PROJECTILE_FLAG_REMOVE_POTION_ON_IMPACT,
              "THROW Ful Bomb sets RemovePotion impact flag");
    ASSERT_EQ(state.world.projectiles.entries[0].reserved1, thrownThing,
              "THROW Ful Bomb preserves removed potion Thing identity");

    dungeon.header.mapCount = 1;
    dungeon.maps = maps;
    dungeon.tiles = tiles;
    dungeon.tilesLoaded = 1;
    maps[0].width = 4;
    maps[0].height = 3;
    tiles[0].squareData = squareData;
    tiles[0].squareCount = 12;
    state.world.dungeon = &dungeon;

    M11_GameView_AdvanceProjectilesOnce(&state);
    ASSERT_EQ(M11_GameView_GetProjectileCount(&state), 1,
              "THROW Ful Bomb first advance keeps projectile live");

    state.world.gameTick = 102;
    M11_GameView_AdvanceProjectilesOnce(&state);
    ASSERT_EQ(M11_GameView_GetProjectileCount(&state), 1,
              "THROW Ful Bomb second advance stays live on intra-cell flip");
    ASSERT_EQ(state.world.projectiles.entries[0].cell, 2,
              "THROW Ful Bomb second advance flips cell by parity");

    /* PROJEXPL.C F0219:717-725 calls F0217 with the current source
     * square before crossing; F0217:440/585 passes it to F0213. */
    struct ProjectileInstance_Compat beforeWallImpact = state.world.projectiles.entries[0];
    ASSERT_EQ(beforeWallImpact.mapIndex, 0, "wall impact source map");
    ASSERT_EQ(beforeWallImpact.mapX, 2, "wall impact source x before crossing");
    ASSERT_EQ(beforeWallImpact.mapY, 1, "wall impact source y before crossing");
    ASSERT_EQ(beforeWallImpact.direction, 1, "wall impact eastbound source direction");
    ASSERT_EQ(beforeWallImpact.cell, 2, "wall impact source cell before crossing");
    state.world.gameTick = 103;
    M11_GameView_AdvanceProjectilesOnce(&state);
    ASSERT_EQ(M11_GameView_GetProjectileCount(&state), 0,
              "THROW Ful Bomb third advance impacts wall and despawns");
    ASSERT_EQ(M11_GameView_CountCellExplosions(&state.world,
                  beforeWallImpact.mapIndex, beforeWallImpact.mapX, beforeWallImpact.mapY), 1,
              "THROW Ful Bomb wall impact explodes on source square");
    ASSERT_EQ(M11_GameView_CountCellExplosions(&state.world, 0, 3, 1), 0,
              "THROW Ful Bomb does not create explosion inside blocking wall");
    ASSERT_EQ(state.world.explosions.entries[0].explosionType,
              C000_EXPLOSION_FIREBALL,
              "THROW Ful Bomb wall impact maps to fireball");
    ASSERT_EQ(state.world.explosions.entries[0].attack, 96,
              "THROW Ful Bomb wall impact uses potion power");
    ASSERT_EQ(state.world.explosions.entries[0].cell, 2,
              "THROW Ful Bomb wall impact keeps projectile impact cell");
    ASSERT_EQ(potions[0].next, THING_NONE,
              "THROW Ful Bomb wall impact consumes decoded potion thing");
    ASSERT_EQ(rawPotionData[0] | (rawPotionData[1] << 8), THING_NONE,
              "THROW Ful Bomb wall impact consumes raw potion thing");
}

static void test_throw_projectile_advances_after_scheduled_tick(void) {
    static M11_GameViewState state;
    struct DungeonDatState_Compat dungeon;
    struct DungeonMapDesc_Compat maps[1];
    struct DungeonMapTiles_Compat tiles[1];
    unsigned char squareData[12];
    struct DungeonThings_Compat things;
    struct DungeonWeapon_Compat weapons[1];
    unsigned char rawWeapon[4];
    unsigned short thrownThing;
    int i;

    seed_state(&state, 100, 100);
    memset(&dungeon, 0, sizeof(dungeon));
    memset(maps, 0, sizeof(maps));
    memset(tiles, 0, sizeof(tiles));
    memset(squareData, 0, sizeof(squareData));
    memset(&things, 0, sizeof(things));
    memset(weapons, 0, sizeof(weapons));
    memset(rawWeapon, 0, sizeof(rawWeapon));
    for (i = 0; i < 12; ++i) {
        squareData[i] = square_for_test(DUNGEON_ELEMENT_CORRIDOR, 0);
    }

    weapons[0].type = 8; /* Dagger: weight 5, class 2, kinetic 19. */
    things.loaded = 1;
    things.weapons = weapons;
    things.weaponCount = 1;
    things.rawThingData[THING_TYPE_WEAPON] = rawWeapon;
    things.thingCounts[THING_TYPE_WEAPON] = 1;
    rawWeapon[2] = 8;
    state.world.things = &things;
    state.world.party.mapIndex = 0;
    state.world.partyMapIndex = 0;
    state.world.party.mapX = 1;
    state.world.party.mapY = 1;
    state.world.party.direction = 1;
    state.world.lifecycle.lastCreatureAttackTime = 50;
    state.world.party.champions[0].cell = 2;
    state.world.party.champions[0].attributes[CHAMPION_ATTR_STRENGTH] = 40;
    state.world.party.champions[0].maxLoad = 420;
    (void)F0730_COMBAT_RngInit_Compat(&state.world.masterRng, 1u);
    thrownThing = make_thing(THING_TYPE_WEAPON, 0);
    state.world.party.champions[0].inventory[CHAMPION_SLOT_ACTION_HAND] =
        thrownThing;

    ASSERT_EQ(M11_GameView_TriggerNonMeleeActionByIndex(&state, 0, 42), 1,
              "THROW action spawns projectile for scheduled F0811 advance");
    ASSERT_EQ(state.world.gameTick, 101,
              "THROW action advances one game tick before manual projectile step");
    ASSERT_EQ(state.world.projectiles.entries[0].firstMoveGraceFlag, 1,
              "THROW projectile keeps first-move grace when no dungeon is loaded");
    ASSERT_EQ(state.world.projectiles.entries[0].scheduledAtTick, 101,
              "THROW projectile is scheduled for the next source tick");
    ASSERT_EQ(state.world.projectiles.entries[0].mapX, 1,
              "THROW projectile starts on party x before manual advance");
    ASSERT_EQ(state.world.projectiles.entries[0].cell, 2,
              "THROW projectile starts on side-derived cell before manual advance");

    dungeon.header.mapCount = 1;
    dungeon.maps = maps;
    dungeon.tiles = tiles;
    dungeon.tilesLoaded = 1;
    maps[0].width = 4;
    maps[0].height = 3;
    tiles[0].squareData = squareData;
    tiles[0].squareCount = 12;
    state.world.dungeon = &dungeon;

    M11_GameView_AdvanceProjectilesOnce(&state);
    ASSERT_EQ(state.world.projectiles.entries[0].firstMoveGraceFlag, 0,
              "first scheduled F0811 advance consumes first-move grace");
    ASSERT_EQ(state.world.projectiles.entries[0].mapX, 2,
              "first scheduled F0811 advance crosses to the east square");
    ASSERT_EQ(state.world.projectiles.entries[0].mapY, 1,
              "first scheduled F0811 advance preserves y");
    ASSERT_EQ(state.world.projectiles.entries[0].cell, 3,
              "first scheduled F0811 advance applies source cell parity");
    ASSERT_EQ(state.world.projectiles.entries[0].kineticEnergy, 75,
              "first grace advance does not decay kinetic energy");
    ASSERT_EQ(state.world.projectiles.entries[0].attack, 40,
              "first grace advance does not decay attack");
    ASSERT_EQ(state.world.projectiles.entries[0].scheduledAtTick, 102,
              "first scheduled F0811 advance reschedules to the next party-map tick");

    state.world.gameTick = 102;
    M11_GameView_AdvanceProjectilesOnce(&state);
    ASSERT_EQ(state.world.projectiles.entries[0].mapX, 2,
              "second scheduled F0811 advance stays in square on intra-cell flip");
    ASSERT_EQ(state.world.projectiles.entries[0].cell, 2,
              "second scheduled F0811 advance flips cell by source parity");
    ASSERT_EQ(state.world.projectiles.entries[0].kineticEnergy, 65,
              "second scheduled F0811 advance decays kinetic energy by step");
    ASSERT_EQ(state.world.projectiles.entries[0].attack, 30,
              "second scheduled F0811 advance decays attack by step");
    ASSERT_EQ(state.world.projectiles.entries[0].reserved1, thrownThing,
              "scheduled F0811 advance preserves thrown Thing identity");
}

static void test_projectile_creature_impact_at_zero_zero_applies_damage(void) {
    static M11_GameViewState state;
    struct DungeonDatState_Compat dungeon;
    struct DungeonMapDesc_Compat maps[1];
    struct DungeonMapTiles_Compat tiles[1];
    unsigned char squareData[6];
    unsigned short squareFirstThings[7];
    unsigned short columnsCumulativeSquareFirstThingCount[3];
    struct DungeonThings_Compat things;
    struct DungeonGroup_Compat groups[1];
    unsigned char rawGroupData[16];
    unsigned char* rawThingData[DUNGEON_THING_TYPE_COUNT];
    int thingCounts[DUNGEON_THING_TYPE_COUNT];
    struct ProjectileInstance_Compat* projectile;
    int i;

    seed_state(&state, 100, 100);
    memset(&dungeon, 0, sizeof(dungeon));
    memset(maps, 0, sizeof(maps));
    memset(tiles, 0, sizeof(tiles));
    memset(squareData, 0, sizeof(squareData));
    memset(squareFirstThings, 0xFF, sizeof(squareFirstThings));
    memset(columnsCumulativeSquareFirstThingCount, 0,
           sizeof(columnsCumulativeSquareFirstThingCount));
    memset(&things, 0, sizeof(things));
    memset(groups, 0, sizeof(groups));
    memset(rawGroupData, 0, sizeof(rawGroupData));
    memset(rawThingData, 0, sizeof(rawThingData));
    memset(thingCounts, 0, sizeof(thingCounts));
    for (i = 0; i < 6; ++i) {
        squareData[i] = square_for_test(DUNGEON_ELEMENT_CORRIDOR, 0);
    }

    dungeon.header.mapCount = 1;
    dungeon.maps = maps;
    dungeon.tiles = tiles;
    dungeon.tilesLoaded = 1;
    dungeon.columnsCumulativeSquareFirstThingCount =
        columnsCumulativeSquareFirstThingCount;
    dungeon.dungeonColumnCount = 3;
    maps[0].width = 3;
    maps[0].height = 2;
    tiles[0].squareData = squareData;
    tiles[0].squareCount = 6;
    squareData[0] = square_for_test(
        DUNGEON_ELEMENT_CORRIDOR, DUNGEON_SQUARE_MASK_THING_LIST);
    squareFirstThings[0] = make_thing(THING_TYPE_GROUP, 0);

    groups[0].next = THING_ENDOFLIST;
    groups[0].creatureType = 0;
    /* GROUP.C F0176:88-103: only FF means a single centered creature.
     * 0F would place slot0 on cell3, missing this westbound cell2 hit. */
    groups[0].cells = 0xFF;
    groups[0].count = 0;
    groups[0].health[0] = 100;
    rawGroupData[0] = (unsigned char)(THING_ENDOFLIST & 0xFFu);
    rawGroupData[1] = (unsigned char)((THING_ENDOFLIST >> 8) & 0xFFu);
    rawGroupData[2] = (unsigned char)(THING_ENDOFLIST & 0xFFu);
    rawGroupData[3] = (unsigned char)((THING_ENDOFLIST >> 8) & 0xFFu);
    rawGroupData[4] = groups[0].creatureType;
    rawGroupData[5] = groups[0].cells;
    rawGroupData[6] = 0xBEu;
    rawGroupData[7] = 0xEFu;
    rawThingData[THING_TYPE_GROUP] = rawGroupData;
    thingCounts[THING_TYPE_GROUP] = 1;
    things.loaded = 1;
    things.squareFirstThings = squareFirstThings;
    things.squareFirstThingCount = 6;
    things.groups = groups;
    things.groupCount = 1;
    memcpy(things.rawThingData, rawThingData, sizeof(rawThingData));
    memcpy(things.thingCounts, thingCounts, sizeof(thingCounts));

    state.world.dungeon = &dungeon;
    state.world.things = &things;
    state.world.party.mapIndex = 0;
    state.world.partyMapIndex = 0;
    state.world.party.mapX = 1;
    state.world.party.mapY = 1;
    state.world.party.direction = 1;
    state.world.creatureAICount = 1;
    state.world.creatureAI[0].stateKind = AI_STATE_ATTACK;
    state.world.creatureAI[0].groupMapIndex = 0;
    state.world.creatureAI[0].groupMapX = 0;
    state.world.creatureAI[0].groupMapY = 0;
    state.world.creatureAI[0].creatureType = groups[0].creatureType;
    state.world.creatureAI[0].lastSeenPartyTick = 99;
    state.world.creatureAI[0].reserved0 = 0;
    state.world.gameTick = 100;
    (void)F0730_COMBAT_RngInit_Compat(&state.world.masterRng, 1u);

    state.world.projectiles.count = 1;
    projectile = &state.world.projectiles.entries[0];
    memset(projectile, 0, sizeof(*projectile));
    projectile->slotIndex = 0;
    projectile->projectileCategory = PROJECTILE_CATEGORY_KINETIC;
    projectile->projectileSubtype = PROJECTILE_SUBTYPE_KINETIC_ARROW;
    projectile->ownerKind = PROJECTILE_OWNER_CHAMPION;
    projectile->ownerIndex = 0;
    projectile->mapIndex = 0;
    projectile->mapX = 1;
    projectile->mapY = 0;
    projectile->cell = 3;
    projectile->direction = 3;
    projectile->kineticEnergy = 80;
    projectile->attack = 40;
    projectile->stepEnergy = 10;
    projectile->poisonAttack = 3;
    projectile->firstMoveGraceFlag = 0;
    projectile->launchedAtTick = 99;
    projectile->scheduledAtTick = 100;
    projectile->reserved1 = make_thing(THING_TYPE_WEAPON, 0);
    projectile->reserved3 = 1;

    M11_GameView_AdvanceProjectilesOnce(&state);

    ASSERT_EQ(M11_GameView_GetProjectileCount(&state), 0,
              "F0811 creature impact at (0,0) despawns projectile");
    /* PROJEXPL.C F0217 uses Attack=40, G0243 C00 Defense=55 and then
     * F0192 poison.  With this seed: (40<<6)/55 + 4 = 50 damage. */
    ASSERT_EQ(groups[0].health[0], 50,
              "M11 applies source defense and poison damage at real zero coordinate");
    ASSERT_EQ(read_u16_le_for_test(rawGroupData + 6), groups[0].health[0],
              "M11 projectile creature damage mirrors decoded HP to raw group record");
    ASSERT_EQ(state.world.timeline.count, 1,
              "projectile creature hit schedules one C30 reaction event");
    ASSERT_EQ(state.world.timeline.events[0].kind, TIMELINE_EVENT_CREATURE_REACTION,
              "projectile creature hit schedules a creature reaction");
    /* GROUP.C F0209: ((MovementTicks+2)>>2)-TicksSinceLastMove, min 1.
     * C00 movement 8 and the fixture's one elapsed tick therefore give 1. */
    ASSERT_EQ((int)state.world.timeline.events[0].fireAtTick, 101,
              "projectile creature hit uses source F0209 CM2 reaction delay");
    ASSERT_EQ(state.world.timeline.events[0].mapIndex, 0,
              "projectile creature hit reaction stores impact map");
    ASSERT_EQ(state.world.timeline.events[0].mapX, 0,
              "projectile creature hit reaction stores impact x");
    ASSERT_EQ(state.world.timeline.events[0].mapY, 0,
              "projectile creature hit reaction stores impact y");
    ASSERT_EQ(state.world.timeline.events[0].aux0, 0,
              "projectile creature hit reaction stores group index");
    ASSERT_EQ(state.world.timeline.events[0].aux1, CREATURE_TYPE_GIANT_SCORPION,
              "projectile creature hit reaction stores creature type");
    ASSERT_EQ(state.world.timeline.events[0].aux2, DM1_EVENT_REACTION_HIT_BY_PROJECTILE,
              "projectile creature hit reaction stores C30 event type");
}

static void test_projectile_creature_kill_spawns_f0190_death_smoke(void) {
    static M11_GameViewState state;
    struct DungeonDatState_Compat dungeon;
    struct DungeonMapDesc_Compat maps[1];
    struct DungeonMapTiles_Compat tiles[1];
    unsigned char squareData[6];
    unsigned short squareFirstThings[7];
    unsigned short columnsCumulativeSquareFirstThingCount[3];
    struct DungeonThings_Compat things;
    struct DungeonGroup_Compat groups[1];
    unsigned char rawGroupData[16];
    struct ProjectileInstance_Compat* projectile;
    int i;

    seed_state(&state, 100, 100);
    memset(&dungeon, 0, sizeof(dungeon));
    memset(maps, 0, sizeof(maps));
    memset(tiles, 0, sizeof(tiles));
    memset(squareData, 0, sizeof(squareData));
    memset(squareFirstThings, 0xFF, sizeof(squareFirstThings));
    memset(columnsCumulativeSquareFirstThingCount, 0,
           sizeof(columnsCumulativeSquareFirstThingCount));
    memset(&things, 0, sizeof(things));
    memset(groups, 0, sizeof(groups));
    memset(rawGroupData, 0, sizeof(rawGroupData));
    for (i = 0; i < 6; ++i) {
        squareData[i] = square_for_test(DUNGEON_ELEMENT_CORRIDOR, 0);
    }

    dungeon.header.mapCount = 1;
    dungeon.maps = maps;
    dungeon.tiles = tiles;
    dungeon.tilesLoaded = 1;
    dungeon.columnsCumulativeSquareFirstThingCount =
        columnsCumulativeSquareFirstThingCount;
    dungeon.dungeonColumnCount = 3;
    maps[0].width = 3;
    maps[0].height = 2;
    tiles[0].squareData = squareData;
    tiles[0].squareCount = 6;
    squareData[0] = square_for_test(
        DUNGEON_ELEMENT_CORRIDOR, DUNGEON_SQUARE_MASK_THING_LIST);
    squareFirstThings[0] = make_thing(THING_TYPE_GROUP, 0);

    groups[0].next = THING_ENDOFLIST;
    groups[0].creatureType = CREATURE_TYPE_GIANT_SCORPION;
    /* GROUP.C F0176:88-103: only FF means a single centered creature.
     * 0F would place slot0 on cell3, missing this westbound cell2 hit. */
    groups[0].cells = 0xFF;
    groups[0].count = 0;
    groups[0].health[0] = 50;
    rawGroupData[0] = (unsigned char)(THING_ENDOFLIST & 0xffu);
    rawGroupData[1] = (unsigned char)(THING_ENDOFLIST >> 8);
    rawGroupData[2] = (unsigned char)(THING_ENDOFLIST & 0xffu);
    rawGroupData[3] = (unsigned char)(THING_ENDOFLIST >> 8);
    rawGroupData[4] = groups[0].creatureType;
    rawGroupData[5] = groups[0].cells;
    rawGroupData[6] = (unsigned char)(groups[0].health[0] & 0xffu);
    rawGroupData[7] = (unsigned char)(groups[0].health[0] >> 8);
    squareFirstThings[6] = THING_NONE;
    columnsCumulativeSquareFirstThingCount[0] = 0;
    columnsCumulativeSquareFirstThingCount[1] = 1;
    columnsCumulativeSquareFirstThingCount[2] = 1;
    things.loaded = 1;
    things.squareFirstThings = squareFirstThings;
    things.squareFirstThingCount = 7;
    things.groups = groups;
    things.groupCount = 1;
    things.rawThingData[THING_TYPE_GROUP] = rawGroupData;
    things.thingCounts[THING_TYPE_GROUP] = 1;

    state.world.dungeon = &dungeon;
    state.world.things = &things;
    state.world.party.mapIndex = 0;
    state.world.partyMapIndex = 0;
    state.world.party.mapX = 1;
    state.world.party.mapY = 1;
    state.world.party.direction = 1;
    state.world.creatureAICount = 1;
    state.world.creatureAI[0].stateKind = AI_STATE_ATTACK;
    state.world.creatureAI[0].groupMapIndex = 0;
    state.world.creatureAI[0].groupMapX = 0;
    state.world.creatureAI[0].groupMapY = 0;
    state.world.creatureAI[0].creatureType = groups[0].creatureType;
    state.world.creatureAI[0].lastSeenPartyTick = 99;
    state.world.creatureAI[0].reserved0 = 0;
    state.world.gameTick = 100;
    (void)F0730_COMBAT_RngInit_Compat(&state.world.masterRng, 1u);

    state.world.projectiles.count = 1;
    projectile = &state.world.projectiles.entries[0];
    memset(projectile, 0, sizeof(*projectile));
    projectile->slotIndex = 0;
    projectile->projectileCategory = PROJECTILE_CATEGORY_KINETIC;
    projectile->projectileSubtype = PROJECTILE_SUBTYPE_KINETIC_ARROW;
    projectile->ownerKind = PROJECTILE_OWNER_CHAMPION;
    projectile->ownerIndex = 0;
    projectile->mapIndex = 0;
    projectile->mapX = 1;
    projectile->mapY = 0;
    projectile->cell = 3;
    projectile->direction = 3;
    projectile->kineticEnergy = 80;
    projectile->attack = 40;
    projectile->stepEnergy = 10;
    projectile->poisonAttack = 3;
    projectile->firstMoveGraceFlag = 0;
    projectile->launchedAtTick = 99;
    projectile->scheduledAtTick = 100;
    projectile->reserved1 = make_thing(THING_TYPE_WEAPON, 0);
    projectile->reserved3 = 1;

    M11_GameView_AdvanceProjectilesOnce(&state);

    ASSERT_EQ(M11_GameView_GetProjectileCount(&state), 0,
              "killing creature projectile despawns projectile");
    ASSERT_EQ(groups[0].health[0], 0,
              "killing creature projectile zeroes group health");
    ASSERT_EQ(squareFirstThings[0] != make_thing(THING_TYPE_GROUP, 0), 1,
              "killing creature projectile removes dead group from square");
    ASSERT_EQ(M11_GameView_CountCellExplosions(&state.world, 0, 0, 0), 1,
              "killing creature projectile creates F0190 death smoke");
    ASSERT_EQ(state.world.explosions.entries[0].explosionType,
              C040_EXPLOSION_SMOKE,
              "killing creature projectile uses C040 death smoke");
    /* Real G0243 attributes 0x0482 classify Giant Scorpion as full-square;
     * F0190 therefore emits centered C040 smoke with attack 255. */
    ASSERT_EQ(state.world.explosions.entries[0].attack, 255,
              "C00 full-square death smoke uses F0190 attack 255");
    /* GROUP.C F0176:88-90 identifies FF as centered; F0190:907-917
     * preserves that centered killed-cell identity in its F0213 smoke. */
    ASSERT_EQ(state.world.explosions.entries[0].cell,
              EXPLOSION_CELL_CENTERED,
              "centered creature death smoke preserves centered killed cell");
    ASSERT_EQ(state.world.explosions.entries[0].cell == 3, 0,
              "centered death smoke is not quarter-cell3");
    ASSERT_EQ(state.world.timeline.count, 1,
              "killing creature projectile schedules only smoke advance");
    ASSERT_EQ(state.world.timeline.events[0].kind,
              TIMELINE_EVENT_EXPLOSION_ADVANCE,
              "killing creature projectile schedules C040 advance event");
}

static void test_projectile_creature_killed_some_drops_fixed_possessions(void) {
    static M11_GameViewState state;
    struct DungeonDatState_Compat dungeon;
    struct DungeonMapDesc_Compat maps[1];
    struct DungeonMapTiles_Compat tiles[1];
    unsigned char squareData[12];
    unsigned short squareFirstThings[12];
    unsigned short columnsCumulativeSquareFirstThingCount[4] = {0, 0, 0, 1};
    struct DungeonThings_Compat things;
    struct DungeonGroup_Compat groups[1];
    unsigned char rawGroupData[16] = {0};
    struct DungeonWeapon_Compat weapons[8];
    struct DungeonArmour_Compat armours[8];
    struct DungeonJunk_Compat junks[4];
    unsigned char weaponRaw[8][4];
    unsigned char armourRaw[8][4];
    unsigned char junkRaw[4][4];
    struct ProjectileInstance_Compat* projectile;
    unsigned short firstDrop;
    struct TimelineEvent_Compat unrelated, expectedAspect, expectedBehavior;
    int sawWeaponDrop = 0;
    int sawArmourDrop = 0;
    int sawShiftedAspect = 0;
    int sawShiftedBehavior = 0;
    int sawProjectileReaction = 0;
    int sawExplosionAdvance = 0;
    int dropCount = 0;
    int i;

    seed_state(&state, 100, 100);
    memset(&dungeon, 0, sizeof(dungeon));
    memset(maps, 0, sizeof(maps));
    memset(tiles, 0, sizeof(tiles));
    memset(squareData, 0, sizeof(squareData));
    memset(squareFirstThings, 0xFF, sizeof(squareFirstThings));
    memset(&things, 0, sizeof(things));
    memset(groups, 0, sizeof(groups));
    memset(weapons, 0, sizeof(weapons));
    memset(armours, 0, sizeof(armours));
    memset(junks, 0, sizeof(junks));
    memset(weaponRaw, 0, sizeof(weaponRaw));
    memset(armourRaw, 0, sizeof(armourRaw));
    memset(junkRaw, 0, sizeof(junkRaw));
    for (i = 0; i < 12; ++i) {
        squareData[i] = square_for_test(DUNGEON_ELEMENT_CORRIDOR, 0);
        squareFirstThings[i] = THING_ENDOFLIST;
    }
    for (i = 0; i < 8; ++i) {
        weapons[i].next = THING_NONE;
        armours[i].next = THING_NONE;
    }
    for (i = 0; i < 4; ++i) {
        junks[i].next = THING_NONE;
    }
    mark_raw_object_slots_unused_for_test(&weaponRaw[0][0], 8);
    mark_raw_object_slots_unused_for_test(&armourRaw[0][0], 8);
    mark_raw_object_slots_unused_for_test(&junkRaw[0][0], 4);

    dungeon.header.mapCount = 1;
    /* DUNGEON.C F0160/F0161 and MOVESENS.C F0267: a source F0186
     * fresh drop needs compact SFT column bases, not a dense tile array.
     * Only column2 contains a chain before the drop. */
    dungeon.columnsCumulativeSquareFirstThingCount = columnsCumulativeSquareFirstThingCount;
    dungeon.dungeonColumnCount = 4;
    dungeon.maps = maps;
    dungeon.tiles = tiles;
    dungeon.tilesLoaded = 1;
    maps[0].width = 4;
    maps[0].height = 3;
    tiles[0].squareData = squareData;
    tiles[0].squareCount = 12;
    squareData[(2 * 3) + 1] = square_for_test(
        DUNGEON_ELEMENT_CORRIDOR, DUNGEON_SQUARE_MASK_THING_LIST);
    squareFirstThings[0] = make_thing(THING_TYPE_GROUP, 0);

    groups[0].next = THING_ENDOFLIST;
    groups[0].slot = THING_ENDOFLIST;
    groups[0].creatureType = DM1_CREATURE_TYPE_ANIMATED_ARMOUR;
    groups[0].cells = 0x09u;
    groups[0].count = 1;
    groups[0].health[0] = 1;
    groups[0].health[1] = 200;
    groups[0].behavior = DM1_BEHAVIOR_ATTACK;

    things.loaded = 1;
    things.squareFirstThings = squareFirstThings;
    things.squareFirstThingCount = 12;
    things.groups = groups;
    things.groupCount = 1;
    /* DUNGEON.C F0163 appends through the source C04 tail's raw Next;
     * the typed-only group is insufficient for a valid ownership link. */
    rawGroupData[0] = rawGroupData[2] = 0xfe;
    rawGroupData[1] = rawGroupData[3] = 0xff;
    rawGroupData[4] = groups[0].creatureType;
    rawGroupData[5] = groups[0].cells;
    rawGroupData[6] = 1;
    rawGroupData[8] = 200;
    rawGroupData[14] = (unsigned char)(groups[0].behavior | (groups[0].count << 5));
    things.rawThingData[THING_TYPE_GROUP] = rawGroupData;
    things.thingCounts[THING_TYPE_GROUP] = 1;
    things.weapons = weapons;
    things.weaponCount = 8;
    things.armours = armours;
    things.armourCount = 8;
    things.junks = junks;
    things.junkCount = 4;
    things.rawThingData[THING_TYPE_WEAPON] = &weaponRaw[0][0];
    things.rawThingData[THING_TYPE_ARMOUR] = &armourRaw[0][0];
    things.rawThingData[THING_TYPE_JUNK] = &junkRaw[0][0];
    things.thingCounts[THING_TYPE_WEAPON] = 8;
    things.thingCounts[THING_TYPE_ARMOUR] = 8;
    things.thingCounts[THING_TYPE_JUNK] = 4;

    state.world.dungeon = &dungeon;
    state.world.things = &things;
    state.world.party.mapIndex = 0;
    state.world.partyMapIndex = 1;
    state.world.party.mapX = 1;
    state.world.party.mapY = 1;
    state.world.party.direction = 1;
    state.world.creatureAICount = 1;
    state.world.creatureAI[0].stateKind = AI_STATE_ATTACK;
    state.world.creatureAI[0].groupMapIndex = 0;
    state.world.creatureAI[0].groupMapX = 2;
    state.world.creatureAI[0].groupMapY = 1;
    state.world.creatureAI[0].creatureType = groups[0].creatureType;
    state.world.creatureAI[0].lastSeenPartyTick = 99;
    state.world.gameTick = 100;
    state.audioState.initialized = 1;
    (void)F0730_COMBAT_RngInit_Compat(&state.world.masterRng, 1u);

    state.world.projectiles.count = 1;
    projectile = &state.world.projectiles.entries[0];
    memset(projectile, 0, sizeof(*projectile));
    projectile->slotIndex = 0;
    projectile->projectileCategory = PROJECTILE_CATEGORY_KINETIC;
    projectile->projectileSubtype = PROJECTILE_SUBTYPE_KINETIC_ARROW;
    projectile->ownerKind = PROJECTILE_OWNER_CHAMPION;
    projectile->ownerIndex = 0;
    projectile->mapIndex = 0;
    projectile->mapX = 3;
    projectile->mapY = 1;
    projectile->cell = 0;
    projectile->direction = 3;
    projectile->kineticEnergy = 80;
    projectile->attack = 80;
    projectile->stepEnergy = 5;
    projectile->firstMoveGraceFlag = 0;
    projectile->launchedAtTick = 99;
    projectile->scheduledAtTick = 100;
    projectile->reserved1 = make_thing(THING_TYPE_WEAPON, 7);
    projectile->reserved3 = 1;

    state.world.timeline.count = 4;
    memset(&state.world.timeline.events[0], 0,
           sizeof(state.world.timeline.events[0]) * 4);
    state.world.timeline.events[0].kind = TIMELINE_EVENT_CREATURE_REACTION;
    state.world.timeline.events[0].fireAtTick = 140;
    state.world.timeline.events[0].mapIndex = 0;
    state.world.timeline.events[0].mapX = 2;
    state.world.timeline.events[0].mapY = 1;
    state.world.timeline.events[0].aux0 = 0;
    state.world.timeline.events[0].aux2 = DM1_EVENT_UPDATE_ASPECT_CREATURE_0;
    state.world.timeline.events[1] = state.world.timeline.events[0];
    state.world.timeline.events[1].aux2 = DM1_EVENT_UPDATE_ASPECT_CREATURE_0 + 1;
    state.world.timeline.events[2] = state.world.timeline.events[0];
    state.world.timeline.events[2].aux2 = DM1_EVENT_UPDATE_BEHAVIOR_CREATURE_0;
    state.world.timeline.events[3] = state.world.timeline.events[0];
    state.world.timeline.events[3].aux2 = DM1_EVENT_UPDATE_BEHAVIOR_CREATURE_0 + 1;

    /* Unrelated payload must survive real projectile partial-death cleanup.
     * This public route also adds C30 and C040 events after deleting two. */
    memset(&unrelated, 0, sizeof(unrelated));
    unrelated.kind = TIMELINE_EVENT_ENABLE_CHAMPION_ACTION;
    unrelated.fireAtTick = 177;
    unrelated.mapIndex = 0;
    unrelated.mapX = 1;
    unrelated.mapY = 2;
    unrelated.aux0 = 11;
    unrelated.aux2 = 11;
    unrelated.aux3 = 0x1234;
    unrelated.aux4 = 0x5678;
    state.world.timeline.events[state.world.timeline.count++] = unrelated;
    expectedAspect = state.world.timeline.events[1];
    --expectedAspect.aux2;
    expectedBehavior = state.world.timeline.events[3];
    --expectedBehavior.aux2;

    M11_GameView_AdvanceProjectilesOnce(&state);

    ASSERT_EQ(state.world.timeline.count, 5,
              "partial cleanup publishes three survivors plus C30 and smoke");
    int unrelatedCount = 0, exactAspect = 0, exactBehavior = 0;
    for (i = 0; i < state.world.timeline.count; ++i) {
        const struct TimelineEvent_Compat* ev = &state.world.timeline.events[i];
        ASSERT_EQ(ev->kind != 0, 1, "no cleared row remains in counted timeline");
        if (!memcmp(ev, &unrelated, sizeof(*ev))) ++unrelatedCount;
        if (!memcmp(ev, &expectedAspect, sizeof(*ev))) ++exactAspect;
        if (!memcmp(ev, &expectedBehavior, sizeof(*ev))) ++exactBehavior;
    }
    ASSERT_EQ(unrelatedCount, 1, "unrelated event survives byte-for-byte");
    ASSERT_EQ(exactAspect, 1, "surviving aspect changes only Type");
    ASSERT_EQ(exactBehavior, 1, "surviving behavior changes only Type");

    ASSERT_EQ(M11_GameView_GetProjectileCount(&state), 0,
              "killed-some projectile despawns projectile");
    ASSERT_EQ(groups[0].count, 0,
              "killed-some projectile compacts group count");
    ASSERT_EQ(groups[0].health[0], 200,
              "killed-some projectile preserves surviving creature health");
    ASSERT_EQ(squareFirstThings[0], make_thing(THING_TYPE_GROUP, 0),
              "killed-some projectile keeps surviving group on square");
    ASSERT_EQ(M11_GameView_CountCellExplosions(&state.world, 0, 2, 1), 1,
              "killed-some projectile still creates F0190 smoke");
    ASSERT_EQ(state.world.explosions.entries[0].explosionType,
              C040_EXPLOSION_SMOKE,
              "killed-some projectile smoke uses C040");
    ASSERT_EQ(state.world.explosions.entries[0].cell, 1,
              "killed-some projectile smoke uses killed cell");

    firstDrop = groups[0].next;
    while (firstDrop != THING_ENDOFLIST && firstDrop != THING_NONE &&
           dropCount < 16) {
        int type = THING_GET_TYPE(firstDrop);
        int index = THING_GET_INDEX(firstDrop);
        if (type == THING_TYPE_ARMOUR) {
            sawArmourDrop = 1;
            ASSERT_EQ(armours[index].cursed, 1,
                      "Animated Armour fixed armour drop is cursed");
        }
        if (type == THING_TYPE_WEAPON) {
            sawWeaponDrop = 1;
            ASSERT_EQ(weapons[index].cursed, 1,
                      "Animated Armour fixed weapon drop is cursed");
        }
        ++dropCount;
        firstDrop = object_next_for_test(&things, firstDrop);
    }
    ASSERT_EQ(dropCount, 6,
              "killed-some projectile materializes six fixed possessions");
    ASSERT_EQ(read_u16_le_for_test(rawGroupData), groups[0].next,
              "fixed drops preserve raw and decoded C04 next ownership");
    ASSERT_EQ(rawGroupData[5], groups[0].cells,
              "compacted surviving group cells remain raw/decoded consistent");
    ASSERT_EQ(sawArmourDrop, 1,
              "killed-some projectile materializes an armour drop");
    ASSERT_EQ(sawWeaponDrop, 1,
              "killed-some projectile materializes a weapon drop");
    ASSERT_EQ(state.audioState.lastSoundIndex, DM1_SND_METALLIC_THUD,
              "killed-some fixed possessions emit source metallic thud");

    for (i = 0; i < state.world.timeline.count; ++i) {
        if (state.world.timeline.events[i].kind == TIMELINE_EVENT_EXPLOSION_ADVANCE) {
            sawExplosionAdvance = 1;
        }
        if (state.world.timeline.events[i].kind == TIMELINE_EVENT_CREATURE_REACTION) {
            if (state.world.timeline.events[i].aux2 ==
                DM1_EVENT_REACTION_HIT_BY_PROJECTILE) {
                sawProjectileReaction = 1;
            }
            if (state.world.timeline.events[i].aux2 ==
                DM1_EVENT_UPDATE_ASPECT_CREATURE_0) {
                ++sawShiftedAspect;
            }
            if (state.world.timeline.events[i].aux2 ==
                DM1_EVENT_UPDATE_BEHAVIOR_CREATURE_0) {
                ++sawShiftedBehavior;
            }
            ASSERT_EQ(state.world.timeline.events[i].aux2 !=
                      DM1_EVENT_UPDATE_ASPECT_CREATURE_0 + 1, 1,
                      "killed-some cleanup deletes old aspect event for killed slot");
            ASSERT_EQ(state.world.timeline.events[i].aux2 !=
                      DM1_EVENT_UPDATE_BEHAVIOR_CREATURE_0 + 1, 1,
                      "killed-some cleanup deletes old behavior event for killed slot");
        }
    }
    ASSERT_EQ(sawShiftedAspect, 1,
              "killed-some cleanup shifts surviving aspect event down");
    ASSERT_EQ(sawShiftedBehavior, 1,
              "killed-some cleanup shifts surviving behavior event down");
    ASSERT_EQ(sawProjectileReaction, 1,
              "killed-some projectile still schedules C30 reaction");
    ASSERT_EQ(sawExplosionAdvance, 1,
              "killed-some projectile schedules smoke advance");
}

static int run_projectile_creature_killed_some_f0190_fear_attempt(
    unsigned int seed,
    int* outFearCounter) {
    static M11_GameViewState state;
    struct DungeonDatState_Compat dungeon;
    struct DungeonMapDesc_Compat maps[1];
    struct DungeonMapTiles_Compat tiles[1];
    unsigned char squareData[12];
    unsigned short squareFirstThings[12];
    struct DungeonThings_Compat things;
    struct DungeonGroup_Compat groups[1];
    struct ProjectileInstance_Compat* projectile;
    int i;

    seed_state(&state, 100, 100);
    memset(&dungeon, 0, sizeof(dungeon));
    memset(maps, 0, sizeof(maps));
    memset(tiles, 0, sizeof(tiles));
    memset(squareData, 0, sizeof(squareData));
    memset(squareFirstThings, 0xFF, sizeof(squareFirstThings));
    memset(&things, 0, sizeof(things));
    memset(groups, 0, sizeof(groups));
    for (i = 0; i < 12; ++i) {
        squareData[i] = square_for_test(DUNGEON_ELEMENT_CORRIDOR, 0);
        squareFirstThings[i] = THING_ENDOFLIST;
    }

    dungeon.header.mapCount = 1;
    dungeon.maps = maps;
    dungeon.tiles = tiles;
    dungeon.tilesLoaded = 1;
    maps[0].width = 4;
    maps[0].height = 3;
    tiles[0].squareData = squareData;
    tiles[0].squareCount = 12;
    squareData[(2 * 3) + 1] = square_for_test(
        DUNGEON_ELEMENT_CORRIDOR, DUNGEON_SQUARE_MASK_THING_LIST);
    squareFirstThings[(2 * 3) + 1] = make_thing(THING_TYPE_GROUP, 0);

    groups[0].next = THING_ENDOFLIST;
    groups[0].creatureType = CREATURE_TYPE_GIANT_SCORPION;
    groups[0].cells = 0x09u;
    groups[0].count = 1;
    groups[0].health[0] = 1;
    groups[0].health[1] = 200;
    groups[0].behavior = DM1_BEHAVIOR_ATTACK;

    things.loaded = 1;
    things.squareFirstThings = squareFirstThings;
    things.squareFirstThingCount = 12;
    things.groups = groups;
    things.groupCount = 1;

    state.world.dungeon = &dungeon;
    state.world.things = &things;
    state.world.party.mapIndex = 0;
    state.world.partyMapIndex = 0;
    state.world.party.mapX = 1;
    state.world.party.mapY = 1;
    state.world.party.direction = 1;
    state.world.creatureAICount = 1;
    state.world.creatureAI[0].stateKind = AI_STATE_ATTACK;
    state.world.creatureAI[0].groupMapIndex = 0;
    state.world.creatureAI[0].groupMapX = 2;
    state.world.creatureAI[0].groupMapY = 1;
    state.world.creatureAI[0].creatureType = groups[0].creatureType;
    state.world.creatureAI[0].lastSeenPartyTick = 99;
    state.world.gameTick = 100;
    (void)F0730_COMBAT_RngInit_Compat(&state.world.masterRng, seed);

    state.world.projectiles.count = 1;
    projectile = &state.world.projectiles.entries[0];
    memset(projectile, 0, sizeof(*projectile));
    projectile->slotIndex = 0;
    projectile->projectileCategory = PROJECTILE_CATEGORY_KINETIC;
    projectile->projectileSubtype = PROJECTILE_SUBTYPE_KINETIC_ARROW;
    projectile->ownerKind = PROJECTILE_OWNER_CHAMPION;
    projectile->ownerIndex = 0;
    projectile->mapIndex = 0;
    projectile->mapX = 3;
    projectile->mapY = 1;
    projectile->cell = 0;
    projectile->direction = 3;
    projectile->kineticEnergy = 80;
    projectile->attack = 80;
    projectile->stepEnergy = 5;
    projectile->firstMoveGraceFlag = 0;
    projectile->launchedAtTick = 99;
    projectile->scheduledAtTick = 100;
    projectile->reserved1 = THING_NONE;
    projectile->reserved3 = 1;

    M11_GameView_AdvanceProjectilesOnce(&state);

    if (groups[0].behavior == DM1_BEHAVIOR_FLEE &&
        state.world.creatureAI[0].stateKind == AI_STATE_FLEE &&
        state.world.creatureAI[0].fearCounter >= 20) {
        if (outFearCounter) {
            *outFearCounter = state.world.creatureAI[0].fearCounter;
        }
        return 1;
    }
    return 0;
}

static void test_projectile_creature_killed_some_can_trigger_f0190_fear(void) {
    unsigned int seed;
    int sawFear = 0;
    int fearCounter = 0;

    for (seed = 1; seed <= 512 && !sawFear; ++seed) {
        sawFear = run_projectile_creature_killed_some_f0190_fear_attempt(
            seed, &fearCounter);
    }

    ASSERT_EQ(sawFear, 1,
              "killed-some projectile can trigger F0190 fear branch");
    ASSERT_EQ(fearCounter >= 20, 1,
              "F0190 fear stores source flee delay on active group");
}

static void test_projectile_creature_zero_scaled_attack_skips_poison_and_reaction(void) {
    static M11_GameViewState state;
    struct DungeonDatState_Compat dungeon;
    struct DungeonMapDesc_Compat maps[1];
    struct DungeonMapTiles_Compat tiles[1];
    unsigned char squareData[6];
    unsigned short squareFirstThings[6];
    struct DungeonThings_Compat things;
    struct DungeonGroup_Compat groups[1];
    struct ProjectileInstance_Compat* projectile;
    int i;

    seed_state(&state, 100, 100);
    memset(&dungeon, 0, sizeof(dungeon));
    memset(maps, 0, sizeof(maps));
    memset(tiles, 0, sizeof(tiles));
    memset(squareData, 0, sizeof(squareData));
    memset(squareFirstThings, 0xFF, sizeof(squareFirstThings));
    memset(&things, 0, sizeof(things));
    memset(groups, 0, sizeof(groups));
    for (i = 0; i < 6; ++i) {
        squareData[i] = square_for_test(DUNGEON_ELEMENT_CORRIDOR, 0);
    }

    dungeon.header.mapCount = 1;
    dungeon.maps = maps;
    dungeon.tiles = tiles;
    dungeon.tilesLoaded = 1;
    maps[0].width = 3;
    maps[0].height = 2;
    tiles[0].squareData = squareData;
    tiles[0].squareCount = 6;
    squareData[0] = square_for_test(
        DUNGEON_ELEMENT_CORRIDOR, DUNGEON_SQUARE_MASK_THING_LIST);
    squareFirstThings[0] = make_thing(THING_TYPE_GROUP, 0);

    groups[0].next = THING_ENDOFLIST;
    groups[0].creatureType = CREATURE_TYPE_LORD_CHAOS;
    groups[0].cells = 0x0F;
    groups[0].count = 0;
    groups[0].health[0] = 100;
    things.loaded = 1;
    things.squareFirstThings = squareFirstThings;
    things.squareFirstThingCount = 6;
    things.groups = groups;
    things.groupCount = 1;

    state.world.dungeon = &dungeon;
    state.world.things = &things;
    state.world.party.mapIndex = 0;
    state.world.partyMapIndex = 0;
    state.world.party.mapX = 1;
    state.world.party.mapY = 1;
    state.world.party.direction = 1;
    state.world.creatureAICount = 1;
    state.world.creatureAI[0].stateKind = AI_STATE_ATTACK;
    state.world.creatureAI[0].groupMapIndex = 0;
    state.world.creatureAI[0].groupMapX = 0;
    state.world.creatureAI[0].groupMapY = 0;
    state.world.creatureAI[0].creatureType = groups[0].creatureType;
    state.world.creatureAI[0].lastSeenPartyTick = 99;
    state.world.creatureAI[0].reserved0 = 0;
    state.world.gameTick = 100;
    (void)F0730_COMBAT_RngInit_Compat(&state.world.masterRng, 1u);

    state.world.projectiles.count = 1;
    projectile = &state.world.projectiles.entries[0];
    memset(projectile, 0, sizeof(*projectile));
    projectile->slotIndex = 0;
    projectile->projectileCategory = PROJECTILE_CATEGORY_KINETIC;
    projectile->projectileSubtype = PROJECTILE_SUBTYPE_KINETIC_ARROW;
    projectile->ownerKind = PROJECTILE_OWNER_CHAMPION;
    projectile->ownerIndex = 0;
    projectile->mapIndex = 0;
    projectile->mapX = 1;
    projectile->mapY = 0;
    projectile->cell = 3;
    projectile->direction = 3;
    projectile->kineticEnergy = 80;
    projectile->attack = 1;
    projectile->stepEnergy = 1;
    projectile->poisonAttack = 50;
    projectile->firstMoveGraceFlag = 0;
    projectile->launchedAtTick = 99;
    projectile->scheduledAtTick = 100;
    projectile->reserved1 = make_thing(THING_TYPE_WEAPON, 0);
    projectile->reserved3 = 1;

    M11_GameView_AdvanceProjectilesOnce(&state);

    ASSERT_EQ(M11_GameView_GetProjectileCount(&state), 0,
              "zero-scaled creature impact still despawns projectile");
    ASSERT_EQ(groups[0].health[0], 100,
              "zero-scaled creature impact skips projectile poison damage");
    ASSERT_EQ(state.world.timeline.count, 0,
              "zero-scaled creature impact skips C30 reaction scheduling");
}

static void test_projectile_creature_impact_uses_target_cell_creature(void) {
    static M11_GameViewState state;
    struct DungeonDatState_Compat dungeon;
    struct DungeonMapDesc_Compat maps[1];
    struct DungeonMapTiles_Compat tiles[1];
    unsigned char squareData[36];
    unsigned short squareFirstThings[36];
    struct DungeonThings_Compat things;
    struct DungeonGroup_Compat groups[1];
    struct ProjectileInstance_Compat* projectile;
    int i;

    seed_state(&state, 100, 100);
    memset(&dungeon, 0, sizeof(dungeon));
    memset(maps, 0, sizeof(maps));
    memset(tiles, 0, sizeof(tiles));
    memset(squareData, 0, sizeof(squareData));
    memset(squareFirstThings, 0xFF, sizeof(squareFirstThings));
    memset(&things, 0, sizeof(things));
    memset(groups, 0, sizeof(groups));
    for (i = 0; i < 36; ++i) {
        squareData[i] = square_for_test(DUNGEON_ELEMENT_CORRIDOR, 0);
        squareFirstThings[i] = THING_ENDOFLIST;
    }

    dungeon.header.mapCount = 1;
    dungeon.maps = maps;
    dungeon.tiles = tiles;
    dungeon.tilesLoaded = 1;
    maps[0].width = 6;
    maps[0].height = 6;
    tiles[0].squareData = squareData;
    tiles[0].squareCount = 36;
    squareData[(5 * 6) + 4] = square_for_test(
        DUNGEON_ELEMENT_CORRIDOR, DUNGEON_SQUARE_MASK_THING_LIST);
    squareFirstThings[(5 * 6) + 4] = make_thing(THING_TYPE_GROUP, 0);

    groups[0].next = THING_ENDOFLIST;
    groups[0].creatureType = 3; /* Wizard Eye. */
    groups[0].cells = (unsigned char)((0 << 0) | (2 << 2));
    groups[0].count = 1;
    groups[0].health[0] = 100;
    groups[0].health[1] = 100;
    things.loaded = 1;
    things.squareFirstThings = squareFirstThings;
    things.squareFirstThingCount = 36;
    things.groups = groups;
    things.groupCount = 1;

    state.world.dungeon = &dungeon;
    state.world.things = &things;
    state.world.party.mapIndex = 0;
    state.world.partyMapIndex = 0;
    state.world.party.mapX = 4;
    state.world.party.mapY = 5;
    state.world.party.direction = 0;
    state.world.creatureAICount = 1;
    state.world.creatureAI[0].stateKind = AI_STATE_ATTACK;
    state.world.creatureAI[0].groupMapIndex = 0;
    state.world.creatureAI[0].groupMapX = 5;
    state.world.creatureAI[0].groupMapY = 4;
    state.world.creatureAI[0].creatureType = groups[0].creatureType;
    state.world.gameTick = 100;

    state.world.projectiles.count = 1;
    projectile = &state.world.projectiles.entries[0];
    memset(projectile, 0, sizeof(*projectile));
    projectile->slotIndex = 0;
    projectile->projectileCategory = PROJECTILE_CATEGORY_KINETIC;
    projectile->projectileSubtype = PROJECTILE_SUBTYPE_KINETIC_ARROW;
    projectile->ownerKind = PROJECTILE_OWNER_CHAMPION;
    projectile->ownerIndex = 0;
    projectile->mapIndex = 0;
    projectile->mapX = 5;
    projectile->mapY = 5;
    projectile->cell = 1;
    projectile->direction = 0;
    projectile->kineticEnergy = 80;
    projectile->attack = 40;
    projectile->stepEnergy = 10;
    projectile->firstMoveGraceFlag = 0;
    projectile->launchedAtTick = 99;
    projectile->scheduledAtTick = 100;
    projectile->reserved1 = THING_NONE;
    projectile->reserved3 = 1;

    M11_GameView_AdvanceProjectilesOnce(&state);

    ASSERT_EQ(M11_GameView_GetProjectileCount(&state), 0,
              "cell-targeted creature impact despawns projectile");
    ASSERT_EQ(groups[0].health[0], 100,
              "cell-targeted creature impact leaves non-target creature untouched");
    ASSERT_EQ(groups[0].health[1] < 100, 1,
              "cell-targeted creature impact damages creature in target cell");
    ASSERT_EQ(groups[0].health[1] > 0, 1,
              "cell-targeted creature impact keeps target creature alive");
}

static void test_projectile_non_material_creature_passes_through_without_impact(void) {
    static M11_GameViewState state;
    struct DungeonDatState_Compat dungeon;
    struct DungeonMapDesc_Compat maps[1];
    struct DungeonMapTiles_Compat tiles[1];
    unsigned char squareData[6];
    unsigned short squareFirstThings[6];
    struct DungeonThings_Compat things;
    struct DungeonGroup_Compat groups[1];
    struct ProjectileInstance_Compat* projectile;
    int i;

    seed_state(&state, 100, 100);
    memset(&dungeon, 0, sizeof(dungeon));
    memset(maps, 0, sizeof(maps));
    memset(tiles, 0, sizeof(tiles));
    memset(squareData, 0, sizeof(squareData));
    memset(squareFirstThings, 0xFF, sizeof(squareFirstThings));
    memset(&things, 0, sizeof(things));
    memset(groups, 0, sizeof(groups));
    for (i = 0; i < 6; ++i) {
        squareData[i] = square_for_test(DUNGEON_ELEMENT_CORRIDOR, 0);
    }

    dungeon.header.mapCount = 1;
    dungeon.maps = maps;
    dungeon.tiles = tiles;
    dungeon.tilesLoaded = 1;
    maps[0].width = 3;
    maps[0].height = 2;
    tiles[0].squareData = squareData;
    tiles[0].squareCount = 6;
    squareData[0] = square_for_test(
        DUNGEON_ELEMENT_CORRIDOR, DUNGEON_SQUARE_MASK_THING_LIST);
    squareFirstThings[0] = make_thing(THING_TYPE_GROUP, 0);

    groups[0].next = THING_ENDOFLIST;
    groups[0].creatureType = CREATURE_TYPE_GHOST;
    groups[0].cells = 0x0F;
    groups[0].count = 0;
    groups[0].health[0] = 100;
    things.loaded = 1;
    things.squareFirstThings = squareFirstThings;
    things.squareFirstThingCount = 6;
    things.groups = groups;
    things.groupCount = 1;

    state.world.dungeon = &dungeon;
    state.world.things = &things;
    state.world.party.mapIndex = 0;
    state.world.partyMapIndex = 0;
    state.world.party.mapX = 1;
    state.world.party.mapY = 1;
    state.world.party.direction = 1;
    state.world.creatureAICount = 1;
    state.world.creatureAI[0].stateKind = AI_STATE_ATTACK;
    state.world.creatureAI[0].groupMapIndex = 0;
    state.world.creatureAI[0].groupMapX = 0;
    state.world.creatureAI[0].groupMapY = 0;
    state.world.creatureAI[0].creatureType = groups[0].creatureType;
    state.world.creatureAI[0].reserved0 = 0;
    state.world.gameTick = 100;

    state.world.projectiles.count = 1;
    projectile = &state.world.projectiles.entries[0];
    memset(projectile, 0, sizeof(*projectile));
    projectile->slotIndex = 0;
    projectile->projectileCategory = PROJECTILE_CATEGORY_KINETIC;
    projectile->projectileSubtype = PROJECTILE_SUBTYPE_KINETIC_ARROW;
    projectile->ownerKind = PROJECTILE_OWNER_CHAMPION;
    projectile->ownerIndex = 0;
    projectile->mapIndex = 0;
    projectile->mapX = 1;
    projectile->mapY = 0;
    projectile->cell = 3;
    projectile->direction = 3;
    projectile->kineticEnergy = 80;
    projectile->attack = 40;
    projectile->stepEnergy = 10;
    projectile->firstMoveGraceFlag = 0;
    projectile->launchedAtTick = 99;
    projectile->scheduledAtTick = 100;
    projectile->reserved1 = make_thing(THING_TYPE_WEAPON, 0);
    projectile->reserved3 = 1;

    M11_GameView_AdvanceProjectilesOnce(&state);

    ASSERT_EQ(M11_GameView_GetProjectileCount(&state), 1,
              "non-material creature hit by normal projectile keeps projectile alive");
    ASSERT_EQ(groups[0].health[0], 100,
              "non-material creature hit by normal projectile takes no damage");
    ASSERT_EQ(state.world.timeline.count, 0,
              "non-material creature pass-through schedules no reaction");
    ASSERT_EQ(state.world.projectiles.entries[0].mapX, 0,
              "non-material creature pass-through commits destination x");
    ASSERT_EQ(state.world.projectiles.entries[0].mapY, 0,
              "non-material creature pass-through commits destination y");
    ASSERT_EQ(state.world.projectiles.entries[0].cell, 2,
              "non-material creature pass-through applies F0811 cell parity");
    ASSERT_EQ(state.world.projectiles.entries[0].kineticEnergy, 70,
              "non-material creature pass-through decays kinetic energy");
    ASSERT_EQ(state.world.projectiles.entries[0].attack, 30,
              "non-material creature pass-through decays attack");
    ASSERT_EQ(state.world.projectiles.entries[0].scheduledAtTick, 101,
              "non-material creature pass-through reschedules next tick");
}

static void test_projectile_harm_non_material_hits_non_material_creature(void) {
    static M11_GameViewState state;
    struct DungeonDatState_Compat dungeon;
    struct DungeonMapDesc_Compat maps[1];
    struct DungeonMapTiles_Compat tiles[1];
    unsigned char squareData[6];
    unsigned short squareFirstThings[6];
    struct DungeonThings_Compat things;
    struct DungeonGroup_Compat groups[1];
    struct ProjectileInstance_Compat* projectile;
    int i;

    seed_state(&state, 100, 100);
    memset(&dungeon, 0, sizeof(dungeon));
    memset(maps, 0, sizeof(maps));
    memset(tiles, 0, sizeof(tiles));
    memset(squareData, 0, sizeof(squareData));
    memset(squareFirstThings, 0xFF, sizeof(squareFirstThings));
    memset(&things, 0, sizeof(things));
    memset(groups, 0, sizeof(groups));
    for (i = 0; i < 6; ++i) {
        squareData[i] = square_for_test(DUNGEON_ELEMENT_CORRIDOR, 0);
    }

    dungeon.header.mapCount = 1;
    dungeon.maps = maps;
    dungeon.tiles = tiles;
    dungeon.tilesLoaded = 1;
    maps[0].width = 3;
    maps[0].height = 2;
    tiles[0].squareData = squareData;
    tiles[0].squareCount = 6;
    squareData[0] = square_for_test(
        DUNGEON_ELEMENT_CORRIDOR, DUNGEON_SQUARE_MASK_THING_LIST);
    squareFirstThings[0] = make_thing(THING_TYPE_GROUP, 0);

    groups[0].next = THING_ENDOFLIST;
    groups[0].creatureType = CREATURE_TYPE_GHOST;
    /* GROUP.C F0176:88-103: only FF means a single centered creature.
     * 0F would place slot0 on cell3, missing this westbound cell2 hit. */
    groups[0].cells = 0xFF;
    groups[0].count = 0;
    groups[0].health[0] = 100;
    things.loaded = 1;
    things.squareFirstThings = squareFirstThings;
    things.squareFirstThingCount = 6;
    things.groups = groups;
    things.groupCount = 1;

    state.world.dungeon = &dungeon;
    state.world.things = &things;
    state.world.party.mapIndex = 0;
    state.world.partyMapIndex = 0;
    state.world.party.mapX = 1;
    state.world.party.mapY = 1;
    state.world.party.direction = 1;
    state.world.creatureAICount = 1;
    state.world.creatureAI[0].stateKind = AI_STATE_ATTACK;
    state.world.creatureAI[0].groupMapIndex = 0;
    state.world.creatureAI[0].groupMapX = 0;
    state.world.creatureAI[0].groupMapY = 0;
    state.world.creatureAI[0].creatureType = groups[0].creatureType;
    state.world.creatureAI[0].lastSeenPartyTick = 99;
    state.world.creatureAI[0].reserved0 = 0;
    state.world.gameTick = 100;

    state.world.projectiles.count = 1;
    projectile = &state.world.projectiles.entries[0];
    memset(projectile, 0, sizeof(*projectile));
    projectile->slotIndex = 0;
    projectile->projectileCategory = PROJECTILE_CATEGORY_MAGICAL;
    projectile->projectileSubtype = PROJECTILE_SUBTYPE_HARM_NON_MATERIAL;
    projectile->ownerKind = PROJECTILE_OWNER_CHAMPION;
    projectile->ownerIndex = 0;
    projectile->mapIndex = 0;
    projectile->mapX = 1;
    projectile->mapY = 0;
    projectile->cell = 3;
    projectile->direction = 3;
    projectile->kineticEnergy = 80;
    projectile->attack = 40;
    projectile->stepEnergy = 10;
    projectile->firstMoveGraceFlag = 0;
    projectile->launchedAtTick = 99;
    projectile->scheduledAtTick = 100;
    projectile->reserved1 = THING_NONE;
    projectile->reserved3 = 1;

    M11_GameView_AdvanceProjectilesOnce(&state);

    ASSERT_EQ(M11_GameView_GetProjectileCount(&state), 0,
              "harm non-material projectile despawns on non-material creature hit");
    /* G0243 C08 Ghost Defense=15, so F0217 damage is (40<<6)/15=170:
     * the 100-HP creature dies. F0190 consequently adds quarter-square
     * C040 smoke to the C003 Harm Non Material impact, and F0209 is skipped
     * for the C2 killed-all outcome (PROJEXPL.C:535-537). */
    ASSERT_EQ(groups[0].health[0], 0,
              "harm non-material projectile kills source-defense ghost");
    ASSERT_EQ(M11_GameView_CountCellExplosions(&state.world, 0, 0, 0), 2,
              "harm non-material kill creates impact plus F0190 smoke");
    ASSERT_EQ(state.world.explosions.entries[0].explosionType,
              C003_EXPLOSION_HARM_NON_MATERIAL,
              "harm non-material kill retains its C003 impact explosion");
    ASSERT_EQ(state.world.explosions.entries[1].explosionType,
              C040_EXPLOSION_SMOKE,
              "harm non-material kill creates F0190 C040 smoke");
    ASSERT_EQ(state.world.timeline.count, 2,
              "harm non-material kill schedules both explosion advances");
    ASSERT_EQ(state.world.timeline.events[0].kind,
              TIMELINE_EVENT_EXPLOSION_ADVANCE,
              "harm non-material impact schedules its C25 advance");
    ASSERT_EQ(state.world.timeline.events[1].kind,
              TIMELINE_EVENT_EXPLOSION_ADVANCE,
              "harm non-material death smoke schedules its C25 advance");
}

static void test_projectile_fireball_heals_black_flame_without_explosion(void) {
    static M11_GameViewState state;
    struct DungeonDatState_Compat dungeon;
    struct DungeonMapDesc_Compat maps[1];
    struct DungeonMapTiles_Compat tiles[1];
    unsigned char squareData[6];
    unsigned short squareFirstThings[6];
    struct DungeonThings_Compat things;
    struct DungeonGroup_Compat groups[1];
    unsigned char rawGroupData[16];
    unsigned char* rawThingData[DUNGEON_THING_TYPE_COUNT];
    int thingCounts[DUNGEON_THING_TYPE_COUNT];
    struct ProjectileInstance_Compat* projectile;
    int i;

    seed_state(&state, 100, 100);
    memset(&dungeon, 0, sizeof(dungeon));
    memset(maps, 0, sizeof(maps));
    memset(tiles, 0, sizeof(tiles));
    memset(squareData, 0, sizeof(squareData));
    memset(squareFirstThings, 0xFF, sizeof(squareFirstThings));
    memset(&things, 0, sizeof(things));
    memset(groups, 0, sizeof(groups));
    memset(rawGroupData, 0, sizeof(rawGroupData));
    memset(rawThingData, 0, sizeof(rawThingData));
    memset(thingCounts, 0, sizeof(thingCounts));
    for (i = 0; i < 6; ++i) {
        squareData[i] = square_for_test(DUNGEON_ELEMENT_CORRIDOR, 0);
    }

    dungeon.header.mapCount = 1;
    dungeon.maps = maps;
    dungeon.tiles = tiles;
    dungeon.tilesLoaded = 1;
    maps[0].width = 3;
    maps[0].height = 2;
    tiles[0].squareData = squareData;
    tiles[0].squareCount = 6;
    squareData[0] = square_for_test(
        DUNGEON_ELEMENT_CORRIDOR, DUNGEON_SQUARE_MASK_THING_LIST);
    squareFirstThings[0] = make_thing(THING_TYPE_GROUP, 0);

    groups[0].next = THING_ENDOFLIST;
    groups[0].creatureType = CREATURE_TYPE_BLACK_FLAME;
    /* GROUP.C F0176:88-103: only FF means a single centered creature.
     * 0F would place slot0 on cell3, missing this westbound cell2 hit. */
    groups[0].cells = 0xFF;
    groups[0].count = 0;
    groups[0].health[0] = 990;
    rawGroupData[0] = (unsigned char)(THING_ENDOFLIST & 0xFFu);
    rawGroupData[1] = (unsigned char)((THING_ENDOFLIST >> 8) & 0xFFu);
    rawGroupData[2] = (unsigned char)(THING_ENDOFLIST & 0xFFu);
    rawGroupData[3] = (unsigned char)((THING_ENDOFLIST >> 8) & 0xFFu);
    rawGroupData[4] = CREATURE_TYPE_BLACK_FLAME;
    rawGroupData[5] = 0x0F;
    rawGroupData[6] = 0xDEu;
    rawGroupData[7] = 0xADu;
    rawThingData[THING_TYPE_GROUP] = rawGroupData;
    thingCounts[THING_TYPE_GROUP] = 1;
    things.loaded = 1;
    things.squareFirstThings = squareFirstThings;
    things.squareFirstThingCount = 6;
    things.groups = groups;
    things.groupCount = 1;
    memcpy(things.rawThingData, rawThingData, sizeof(rawThingData));
    memcpy(things.thingCounts, thingCounts, sizeof(thingCounts));

    state.world.dungeon = &dungeon;
    state.world.things = &things;
    state.world.party.mapIndex = 0;
    state.world.partyMapIndex = 0;
    state.world.party.mapX = 1;
    state.world.party.mapY = 1;
    state.world.party.direction = 1;
    state.world.creatureAICount = 1;
    state.world.creatureAI[0].stateKind = AI_STATE_ATTACK;
    state.world.creatureAI[0].groupMapIndex = 0;
    state.world.creatureAI[0].groupMapX = 0;
    state.world.creatureAI[0].groupMapY = 0;
    state.world.creatureAI[0].creatureType = groups[0].creatureType;
    state.world.creatureAI[0].reserved0 = 0;
    state.world.gameTick = 100;

    state.world.projectiles.count = 1;
    projectile = &state.world.projectiles.entries[0];
    memset(projectile, 0, sizeof(*projectile));
    projectile->slotIndex = 0;
    projectile->projectileCategory = PROJECTILE_CATEGORY_MAGICAL;
    projectile->projectileSubtype = PROJECTILE_SUBTYPE_FIREBALL;
    projectile->ownerKind = PROJECTILE_OWNER_CHAMPION;
    projectile->ownerIndex = 0;
    projectile->mapIndex = 0;
    projectile->mapX = 1;
    projectile->mapY = 0;
    projectile->cell = 3;
    projectile->direction = 3;
    projectile->kineticEnergy = 80;
    projectile->attack = 40;
    projectile->stepEnergy = 10;
    projectile->firstMoveGraceFlag = 0;
    projectile->launchedAtTick = 99;
    projectile->scheduledAtTick = 100;
    projectile->reserved1 = THING_NONE;
    projectile->reserved3 = 1;

    M11_GameView_AdvanceProjectilesOnce(&state);

    ASSERT_EQ(M11_GameView_GetProjectileCount(&state), 0,
              "fireball black-flame impact despawns projectile");
    ASSERT_EQ(groups[0].health[0], 1000,
              "fireball black-flame impact heals up to source cap");
    ASSERT_EQ(read_u16_le_for_test(rawGroupData + 6), groups[0].health[0],
              "fireball black-flame impact mirrors healed HP to raw group record");
    ASSERT_EQ(M11_GameView_CountCellExplosions(&state.world, 0, 0, 0), 0,
              "fireball black-flame impact skips normal explosion spawn");
}

static void test_projectile_creature_impact_keeps_thrown_sharp_weapon(void) {
    static M11_GameViewState state;
    struct DungeonDatState_Compat dungeon;
    struct DungeonMapDesc_Compat maps[1];
    struct DungeonMapTiles_Compat tiles[1];
    unsigned char squareData[6];
    unsigned short squareFirstThings[6];
    struct DungeonThings_Compat things;
    struct DungeonGroup_Compat groups[1];
    struct DungeonWeapon_Compat weapons[2];
    unsigned char rawWeaponData[8];
    unsigned char* rawThingData[DUNGEON_THING_TYPE_COUNT];
    int thingCounts[DUNGEON_THING_TYPE_COUNT];
    struct ProjectileInstance_Compat* projectile;
    unsigned short daggerThing;
    unsigned short existingThing;
    int i;

    seed_state(&state, 100, 100);
    memset(&dungeon, 0, sizeof(dungeon));
    memset(maps, 0, sizeof(maps));
    memset(tiles, 0, sizeof(tiles));
    memset(squareData, 0, sizeof(squareData));
    memset(squareFirstThings, 0xFF, sizeof(squareFirstThings));
    memset(&things, 0, sizeof(things));
    memset(groups, 0, sizeof(groups));
    memset(weapons, 0, sizeof(weapons));
    memset(rawWeaponData, 0xFF, sizeof(rawWeaponData));
    memset(rawThingData, 0, sizeof(rawThingData));
    memset(thingCounts, 0, sizeof(thingCounts));
    for (i = 0; i < 6; ++i) {
        squareData[i] = square_for_test(DUNGEON_ELEMENT_CORRIDOR, 0);
    }

    dungeon.header.mapCount = 1;
    dungeon.maps = maps;
    dungeon.tiles = tiles;
    dungeon.tilesLoaded = 1;
    maps[0].width = 3;
    maps[0].height = 2;
    tiles[0].squareData = squareData;
    tiles[0].squareCount = 6;
    squareData[0] = square_for_test(
        DUNGEON_ELEMENT_CORRIDOR, DUNGEON_SQUARE_MASK_THING_LIST);
    squareFirstThings[0] = make_thing(THING_TYPE_GROUP, 0);

    groups[0].next = THING_ENDOFLIST;
    groups[0].slot = make_thing(THING_TYPE_WEAPON, 1);
    groups[0].creatureType = 3; /* Wizard Eye keeps thrown sharp weapons. */
    /* GROUP.C F0176:88-103: only FF means a single centered creature.
     * 0F would place slot0 on cell3, missing this westbound cell2 hit. */
    groups[0].cells = 0xFF;
    groups[0].count = 0;
    groups[0].health[0] = 100;
    weapons[0].next = THING_ENDOFLIST;
    weapons[0].type = 8; /* Dagger. */
    weapons[1].next = THING_ENDOFLIST;
    weapons[1].type = 27; /* Arrow already kept by the group. */
    rawWeaponData[0] = (unsigned char)(THING_ENDOFLIST & 0xFFu);
    rawWeaponData[1] = (unsigned char)((THING_ENDOFLIST >> 8) & 0xFFu);
    rawWeaponData[2] = 8;
    rawWeaponData[3] = 0;
    rawWeaponData[4] = (unsigned char)(THING_ENDOFLIST & 0xFFu);
    rawWeaponData[5] = (unsigned char)((THING_ENDOFLIST >> 8) & 0xFFu);
    rawWeaponData[6] = 27;
    rawWeaponData[7] = 0;
    rawThingData[THING_TYPE_WEAPON] = rawWeaponData;
    thingCounts[THING_TYPE_WEAPON] = 2;

    things.loaded = 1;
    things.squareFirstThings = squareFirstThings;
    things.squareFirstThingCount = 6;
    things.groups = groups;
    things.groupCount = 1;
    things.weapons = weapons;
    things.weaponCount = 2;
    memcpy(things.rawThingData, rawThingData, sizeof(rawThingData));
    memcpy(things.thingCounts, thingCounts, sizeof(thingCounts));

    state.world.dungeon = &dungeon;
    state.world.things = &things;
    state.world.party.mapIndex = 0;
    state.world.partyMapIndex = 0;
    state.world.party.mapX = 1;
    state.world.party.mapY = 1;
    state.world.party.direction = 1;
    state.world.creatureAICount = 1;
    state.world.creatureAI[0].stateKind = AI_STATE_ATTACK;
    state.world.creatureAI[0].groupMapIndex = 0;
    state.world.creatureAI[0].groupMapX = 0;
    state.world.creatureAI[0].groupMapY = 0;
    state.world.creatureAI[0].creatureType = groups[0].creatureType;
    state.world.creatureAI[0].reserved0 = 0;
    state.world.gameTick = 100;

    daggerThing = make_thing(THING_TYPE_WEAPON, 0);
    existingThing = make_thing(THING_TYPE_WEAPON, 1);
    state.world.projectiles.count = 1;
    projectile = &state.world.projectiles.entries[0];
    memset(projectile, 0, sizeof(*projectile));
    projectile->slotIndex = 0;
    projectile->projectileCategory = PROJECTILE_CATEGORY_KINETIC;
    projectile->projectileSubtype = PROJECTILE_SUBTYPE_KINETIC_ARROW;
    projectile->ownerKind = PROJECTILE_OWNER_CHAMPION;
    projectile->ownerIndex = 0;
    projectile->mapIndex = 0;
    projectile->mapX = 1;
    projectile->mapY = 0;
    projectile->cell = 3;
    projectile->direction = 3;
    projectile->kineticEnergy = 80;
    projectile->attack = 40;
    projectile->stepEnergy = 10;
    projectile->firstMoveGraceFlag = 0;
    projectile->launchedAtTick = 99;
    projectile->scheduledAtTick = 100;
    projectile->reserved1 = daggerThing;
    projectile->reserved3 = 1;

    M11_GameView_AdvanceProjectilesOnce(&state);

    ASSERT_EQ(M11_GameView_GetProjectileCount(&state), 0,
              "kept thrown sharp weapon impact despawns projectile");
    ASSERT_EQ(groups[0].health[0], 15,
              "kept thrown sharp weapon impact applies defense-scaled damage");
    ASSERT_EQ(groups[0].slot, existingThing,
              "surviving keep-sharp creature preserves group slot head");
    ASSERT_EQ(weapons[1].next, daggerThing,
              "surviving keep-sharp creature appends thrown dagger to chain tail");
    ASSERT_EQ(weapons[0].next, THING_ENDOFLIST,
              "kept dagger terminates group possession chain");
    ASSERT_EQ(rawWeaponData[4] | (rawWeaponData[5] << 8), daggerThing,
              "existing possession raw next points to kept dagger");
    ASSERT_EQ(rawWeaponData[0] | (rawWeaponData[1] << 8), THING_ENDOFLIST,
              "kept dagger raw next mirrors decoded possession chain");
}

static void test_projectile_door_hit_schedules_and_dispatches_destruction(void) {
    static M11_GameViewState state;
    struct DungeonDatState_Compat dungeon;
    struct DungeonMapDesc_Compat maps[1];
    struct DungeonMapTiles_Compat tiles[1];
    unsigned char squareData[6];
    struct ProjectileInstance_Compat* projectile;
    struct TickInput_Compat input;
    struct TickResult_Compat tickResult;
    int i;

    seed_state(&state, 100, 100);
    memset(&dungeon, 0, sizeof(dungeon));
    memset(maps, 0, sizeof(maps));
    memset(tiles, 0, sizeof(tiles));
    memset(squareData, 0, sizeof(squareData));
    for (i = 0; i < 6; ++i) {
        squareData[i] = square_for_test(DUNGEON_ELEMENT_CORRIDOR, 0);
    }

    dungeon.header.mapCount = 1;
    dungeon.maps = maps;
    dungeon.tiles = tiles;
    dungeon.tilesLoaded = 1;
    maps[0].width = 3;
    maps[0].height = 2;
    tiles[0].squareData = squareData;
    tiles[0].squareCount = 6;
    squareData[0] = square_for_test(DUNGEON_ELEMENT_DOOR,
                                    PROJECTILE_DOOR_STATE_CLOSED_FULL);

    state.world.dungeon = &dungeon;
    state.world.party.mapIndex = 0;
    state.world.partyMapIndex = 0;
    state.world.party.mapX = 1;
    state.world.party.mapY = 1;
    state.world.party.direction = 1;
    state.world.gameTick = 100;

    state.world.projectiles.count = 1;
    projectile = &state.world.projectiles.entries[0];
    memset(projectile, 0, sizeof(*projectile));
    projectile->slotIndex = 0;
    projectile->projectileCategory = PROJECTILE_CATEGORY_KINETIC;
    projectile->projectileSubtype = PROJECTILE_SUBTYPE_KINETIC_ARROW;
    projectile->ownerKind = PROJECTILE_OWNER_CHAMPION;
    projectile->ownerIndex = 0;
    projectile->mapIndex = 0;
    projectile->mapX = 1;
    projectile->mapY = 0;
    projectile->cell = 3;
    projectile->direction = 3;
    projectile->kineticEnergy = 80;
    projectile->attack = 60;
    projectile->stepEnergy = 10;
    projectile->firstMoveGraceFlag = 0;
    projectile->launchedAtTick = 99;
    projectile->scheduledAtTick = 100;
    projectile->reserved1 = make_thing(THING_TYPE_WEAPON, 0);
    projectile->reserved3 = 1;

    M11_GameView_AdvanceProjectilesOnce(&state);

    ASSERT_EQ(M11_GameView_GetProjectileCount(&state), 0,
              "blocking door projectile impact despawns projectile");
    /* ReDMCSB PROJEXPL.C F0217 lines 587-600 requests the
     * non-explosion impact thud before the projectile is deleted. */
    ASSERT_EQ(state.audioState.lastSoundIndex, DM1_SND_METALLIC_THUD,
              "blocking weapon projectile door impact emits metallic thud");
    /* A DM1 event index owns an authenticated SND3 record. Missing source
     * audio stays silent and must not synthesize a procedural combat cue. */
    ASSERT_EQ(state.audioState.lastMarker, M11_AUDIO_MARKER_NONE,
              "blocking weapon projectile door impact does not synthesize a marker");
    ASSERT_EQ(state.world.timeline.count, 1,
              "M11 schedules projectile door destruction event");
    ASSERT_EQ(state.world.timeline.events[0].kind,
              TIMELINE_EVENT_DOOR_DESTRUCTION,
              "scheduled projectile door event uses destruction kind");
    ASSERT_EQ((int)state.world.timeline.events[0].fireAtTick, 101,
              "projectile door destruction fires one tick later");
    ASSERT_EQ(state.world.timeline.events[0].mapX, 0,
              "projectile door destruction targets impact x");
    ASSERT_EQ(state.world.timeline.events[0].mapY, 0,
              "projectile door destruction targets impact y");

    memset(&input, 0, sizeof(input));
    memset(&tickResult, 0, sizeof(tickResult));
    input.tick = state.world.gameTick;
    input.command = CMD_NONE;
    ASSERT_EQ(F0884_ORCH_AdvanceOneTick_Compat(
                  &state.world, &input, &tickResult) >= 0,
              1,
              "first idle tick before door destruction succeeds");
    ASSERT_EQ(squareData[0] & DUNGEON_SQUARE_MASK_ATTRIBS,
              PROJECTILE_DOOR_STATE_CLOSED_FULL,
              "door remains closed before destruction fire tick");

    memset(&input, 0, sizeof(input));
    memset(&tickResult, 0, sizeof(tickResult));
    input.tick = state.world.gameTick;
    input.command = CMD_NONE;
    ASSERT_EQ(F0884_ORCH_AdvanceOneTick_Compat(
                  &state.world, &input, &tickResult) >= 0,
              1,
              "second idle tick dispatches projectile door destruction");
    ASSERT_EQ(squareData[0] & DUNGEON_SQUARE_MASK_ATTRIBS,
              PROJECTILE_DOOR_STATE_DESTROYED,
              "projectile door destruction dispatch sets door state destroyed");
    ASSERT_EQ(state.world.timeline.count, 0,
              "projectile door destruction event is consumed after dispatch");
}

static void run_projectile_magical_door_zero_adjusted_no_sound_case(
    int projectileSubtype,
    int kineticEnergy,
    const char* label)
{
    static M11_GameViewState state;
    struct DungeonDatState_Compat dungeon;
    struct DungeonMapDesc_Compat maps[1];
    struct DungeonMapTiles_Compat tiles[1];
    unsigned char squareData[12];
    struct ProjectileInstance_Compat* projectile;
    int i;

    seed_state(&state, 100, 100);
    memset(&dungeon, 0, sizeof(dungeon));
    memset(maps, 0, sizeof(maps));
    memset(tiles, 0, sizeof(tiles));
    memset(squareData, 0, sizeof(squareData));
    for (i = 0; i < 12; ++i) {
        squareData[i] = square_for_test(DUNGEON_ELEMENT_CORRIDOR, 0);
    }

    dungeon.header.mapCount = 1;
    dungeon.maps = maps;
    dungeon.tiles = tiles;
    dungeon.tilesLoaded = 1;
    maps[0].width = 4;
    maps[0].height = 3;
    tiles[0].squareData = squareData;
    tiles[0].squareCount = 12;
    squareData[(2 * 3) + 1] =
        square_for_test(DUNGEON_ELEMENT_DOOR,
                        PROJECTILE_DOOR_STATE_CLOSED_FULL);

    state.world.dungeon = &dungeon;
    state.world.party.mapIndex = 0;
    state.world.partyMapIndex = 0;
    state.world.party.mapX = 0;
    state.world.party.mapY = 0;
    state.world.party.direction = 1;
    state.world.gameTick = 100;
    state.audioState.lastSoundIndex = -1;
    state.audioState.lastMarker = M11_AUDIO_MARKER_NONE;

    state.world.projectiles.count = 1;
    projectile = &state.world.projectiles.entries[0];
    memset(projectile, 0, sizeof(*projectile));
    projectile->slotIndex = 0;
    projectile->projectileCategory = PROJECTILE_CATEGORY_MAGICAL;
    projectile->projectileSubtype = projectileSubtype;
    projectile->ownerKind = PROJECTILE_OWNER_CHAMPION;
    projectile->ownerIndex = 0;
    projectile->mapIndex = 0;
    projectile->mapX = 1;
    projectile->mapY = 1;
    projectile->cell = 2;
    projectile->direction = 1;
    projectile->kineticEnergy = kineticEnergy;
    projectile->attack = 40;
    projectile->stepEnergy = 10;
    projectile->firstMoveGraceFlag = 1;
    projectile->launchedAtTick = 99;
    projectile->scheduledAtTick = 100;
    projectile->reserved1 = THING_NONE;
    projectile->reserved3 = 1;

    M11_GameView_AdvanceProjectilesOnce(&state);

    ASSERT_EQ(M11_GameView_GetProjectileCount(&state), 0,
              label);
    ASSERT_EQ(state.world.explosions.count, 0,
              "zero-adjusted magical door impact creates no explosion");
    ASSERT_EQ(state.audioState.lastSoundIndex, -1,
              "zero-adjusted magical door impact skips M11 fallback sound");
    ASSERT_EQ(state.audioState.lastMarker, M11_AUDIO_MARKER_NONE,
              "zero-adjusted magical door impact leaves audio marker clear");
}

static void test_projectile_magical_door_zero_adjusted_skips_sound(void) {
    run_projectile_magical_door_zero_adjusted_no_sound_case(
        PROJECTILE_SUBTYPE_LIGHTNING_BOLT, 1,
        "zero-adjusted Lightning Bolt door impact despawns projectile");
    run_projectile_magical_door_zero_adjusted_no_sound_case(
        PROJECTILE_SUBTYPE_POISON_BOLT, 3,
        "zero-adjusted Poison Bolt door impact despawns projectile");
}

static void test_projectile_champion_hit_applies_poison_dose(void) {
    static M11_GameViewState state;
    struct DungeonDatState_Compat dungeon;
    struct DungeonMapDesc_Compat maps[1];
    struct DungeonMapTiles_Compat tiles[1];
    unsigned char squareData[6];
    struct ProjectileInstance_Compat* projectile;
    struct TickInput_Compat input;
    struct TickResult_Compat tickResult;
    int i;

    /* No raw DungeonThings/C14 owner is bound in this older M11 fixture.
     * It deliberately exercises the legacy scalar poison-dose and audible
     * status-timeout contract, not native F0217/F0322 byte42 transactions.
     * Native raw-C14 poison/count/silent-HUD proof lives in the dedicated
     * F0322 runtime gate; do not infer that contract from this fallback. */
    seed_state(&state, 100, 100);
    memset(&dungeon, 0, sizeof(dungeon));
    memset(maps, 0, sizeof(maps));
    memset(tiles, 0, sizeof(tiles));
    memset(squareData, 0, sizeof(squareData));
    for (i = 0; i < 6; ++i) {
        squareData[i] = square_for_test(DUNGEON_ELEMENT_CORRIDOR, 0);
    }

    dungeon.header.mapCount = 1;
    dungeon.maps = maps;
    dungeon.tiles = tiles;
    dungeon.tilesLoaded = 1;
    maps[0].width = 3;
    maps[0].height = 2;
    tiles[0].squareData = squareData;
    tiles[0].squareCount = 6;

    state.world.dungeon = &dungeon;
    state.world.party.mapIndex = 0;
    state.world.partyMapIndex = 0;
    state.world.party.mapX = 0;
    state.world.party.mapY = 0;
    state.world.party.direction = 1;
    state.world.party.championCount = 2;
    state.world.party.champions[1].present = 1;
    state.world.party.champions[1].hp.current = 100;
    state.world.party.champions[1].hp.maximum = 100;
    state.world.party.champions[1].stamina.current = 100;
    state.world.party.champions[1].stamina.maximum = 100;
    state.world.party.champions[1].cell = 1;
    state.world.party.champions[1].poisonDose = 0;
    state.world.gameTick = 100;
    (void)F0730_COMBAT_RngInit_Compat(&state.world.masterRng, 3u);

    state.world.projectiles.count = 1;
    projectile = &state.world.projectiles.entries[0];
    memset(projectile, 0, sizeof(*projectile));
    projectile->slotIndex = 0;
    projectile->projectileCategory = PROJECTILE_CATEGORY_MAGICAL;
    projectile->projectileSubtype = PROJECTILE_SUBTYPE_POISON_BOLT;
    projectile->ownerKind = PROJECTILE_OWNER_CREATURE;
    projectile->ownerIndex = 0;
    projectile->mapIndex = 0;
    projectile->mapX = 1;
    projectile->mapY = 0;
    projectile->cell = 0;
    projectile->direction = 3;
    projectile->kineticEnergy = 80;
    projectile->attack = 32;
    projectile->stepEnergy = 10;
    projectile->poisonAttack = 12;
    projectile->firstMoveGraceFlag = 0;
    projectile->launchedAtTick = 99;
    projectile->scheduledAtTick = 100;
    projectile->reserved1 = THING_NONE;
    projectile->reserved3 = 1;

    M11_GameView_AdvanceProjectilesOnce(&state);

    ASSERT_EQ(M11_GameView_GetProjectileCount(&state), 0,
              "poison projectile champion impact despawns projectile");
    ASSERT_EQ(state.world.party.champions[1].hp.current, 67,
              "poison projectile champion impact applies projectile and immediate poison damage");
    ASSERT_EQ(M11_GameView_CountCellExplosions(&state.world, 0, 0, 0), 1,
              "poison projectile champion impact spawns source poison-bolt explosion");
    ASSERT_EQ(state.world.explosions.entries[0].explosionType,
              C006_EXPLOSION_POISON_BOLT,
              "poison bolt impact keeps source C006 explosion identity");
    ASSERT_EQ(state.world.explosions.entries[0].attack, 20,
              "poison projectile champion impact uses kinetic/4 explosion attack");
    ASSERT_EQ(state.world.explosions.entries[0].cell,
              1,
              "poison bolt impact preserves the actual struck cell");
    ASSERT_EQ(state.world.explosions.entries[0].centered, 0,
              "poison bolt impact is not a centered cloud");
    ASSERT_EQ(state.world.explosions.entries[0].explosionType == C007_EXPLOSION_POISON_CLOUD, 0,
              "source poison bolt is not silently converted to C007 cloud");
    ASSERT_EQ(state.world.party.champions[1].poisonDose, 12,
              "legacy projectile fallback retains scalar poison dose12");
    /* PROJEXPL.C F0217:563-585 MEDIA720 keeps C006 POISON_BOLT,
     * quarters KE80 to20 and preserves the struck cell (only C007 centers).
     * F0220:817-875 has no C006 damage/repeat case, so C25 merely removes
     * this visual. CHAMPION.C F0322:1948-1959 schedules C75 at +36. */
    ASSERT_EQ(state.world.timeline.count, 2,
              "poison projectile champion impact schedules C25 and C75 events");
    ASSERT_EQ(state.world.timeline.events[0].kind, TIMELINE_EVENT_EXPLOSION_ADVANCE,
              "poison projectile champion impact schedules poison-bolt advance first");
    ASSERT_EQ((int)state.world.timeline.events[0].fireAtTick, 101,
              "poison projectile champion impact schedules poison-bolt advance at +1");
    ASSERT_EQ(state.world.timeline.events[1].kind, TIMELINE_EVENT_STATUS_TIMEOUT,
              "poison projectile champion impact schedules status timeout");
    ASSERT_EQ((int)state.world.timeline.events[1].fireAtTick, 136,
              "poison projectile champion impact schedules C75 after 36 ticks");
    ASSERT_EQ(state.world.timeline.events[1].aux0, LIFECYCLE_STATUS_POISON,
              "poison projectile champion impact stores C75 status kind");
    ASSERT_EQ(state.world.timeline.events[1].aux1, 11,
              "poison projectile champion impact stores remaining poison attack");
    ASSERT_EQ(state.world.timeline.events[1].aux4, 1,
              "poison projectile champion impact stores champion index in priority byte");
    ASSERT_EQ(state.world.lifecycle.champions[1].poisonEventCount, 1,
              "poison projectile champion impact increments lifecycle poison event count");

    memset(&input, 0, sizeof(input));
    memset(&tickResult, 0, sizeof(tickResult));
    /* Drive every intervening tick. C006 disappears on C25 without cloud
     * damage; F0322 applies max(1,11>>6)=1 at C75, then stores attack10.
     * Thus actual impact HP67 stays67 at C25 and becomes66 at tick136. */
    input.command = CMD_NONE;
    for (i = 101; i <= 136; ++i) {
        state.world.gameTick = (unsigned long)i;
        input.tick = state.world.gameTick;
        ASSERT_EQ(F0884_ORCH_AdvanceOneTick_Compat(
                      &state.world, &input, &tickResult) >= 0,
                  1,
                  "poison projectile C25/C75 dispatch succeeds");
        if (i == 101) {
            ASSERT_EQ(state.world.party.champions[1].hp.current, 67,
                      "C006 visual removal adds no cloud damage");
            ASSERT_EQ(M11_GameView_CountCellExplosions(&state.world, 0, 0, 0), 0,
                      "C006 bolt visual retires on first C25");
        }
    }
    ASSERT_EQ(state.world.party.champions[1].hp.current, 66,
              "source C75 subtracts one from HP67 after non-damaging C006 visual");
    ASSERT_EQ(state.world.party.champions[1].poisonDose, 10,
              "legacy status-timeout fallback retains decremented scalar dose10");
    ASSERT_EQ(state.world.timeline.count, 1,
              "poison projectile C75 dispatch reschedules next poison event");
    ASSERT_EQ(state.world.timeline.events[0].kind, TIMELINE_EVENT_STATUS_TIMEOUT,
              "poison projectile C75 dispatch keeps status timeout kind");
    ASSERT_EQ((int)state.world.timeline.events[0].fireAtTick, 172,
              "poison projectile C75 dispatch reschedules 36 ticks later");
    ASSERT_EQ(state.world.timeline.events[0].aux0, LIFECYCLE_STATUS_POISON,
              "poison projectile C75 dispatch keeps poison status kind");
    ASSERT_EQ(state.world.timeline.events[0].aux1, 10,
              "poison projectile C75 dispatch stores decremented attack");
    ASSERT_EQ(state.world.timeline.events[0].aux4, 1,
              "poison projectile C75 dispatch preserves champion index");
    ASSERT_EQ(state.world.lifecycle.champions[1].poisonEventCount, 1,
              "poison projectile C75 dispatch keeps one active poison event");
    {
        int silent=0,audible=0;
        for(int e=0;e<tickResult.emissionCount;e++) {
            const struct TickEmission_Compat *receipt=&tickResult.emissions[e];
            audible+=receipt->kind==EMIT_CHAMPION_DAMAGED;
            silent+=receipt->kind==EMIT_CHAMPION_DAMAGED_SILENT;
            if(receipt->kind!=EMIT_CHAMPION_DAMAGED)continue;
            ASSERT_EQ(receipt->payload[0],1,"legacy poison damage receipt preserves the struck champion");
            ASSERT_EQ(receipt->payload[2],1,"legacy poison damage receipt preserves its exact one HP damage");
            DM1_V1_AudioEmissionPlanPc34 plan;
            ASSERT_EQ(DM1_V1_BuildAudioEmissionPlanPc34(receipt,&plan),1,"legacy poison damage retains its existing audible emission plan");
        }
        ASSERT_EQ(silent,0,"legacy poison fallback does not claim a native silent-HUD transaction");
        ASSERT_EQ(audible,1,"legacy poison fallback retains exactly one audible damage receipt");
    }
}

static void test_poison_timeline_death_preserves_surviving_party_after_map_change(void) {
    static M11_GameViewState state;
    struct TimelineEvent_Compat poison;

    seed_state(&state, 100, 100);
    state.world.party.championCount = 2;
    state.world.party.champions[0].present = 1;
    state.world.party.champions[0].hp.current = 80;
    state.world.party.champions[0].hp.maximum = 80;
    state.world.party.champions[1].present = 1;
    state.world.party.champions[1].hp.current = 1;
    state.world.party.champions[1].hp.maximum = 1;
    state.world.party.champions[1].poisonDose = 1;
    state.world.lifecycle.champions[1].poisonEventCount = 1;
    state.world.party.mapIndex = 0;
    state.world.partyMapIndex = 0;
    state.world.gameTick = 100;
    F0720_TIMELINE_Init_Compat(&state.world.timeline, 100u);
    memset(&poison, 0, sizeof(poison));
    poison.kind = TIMELINE_EVENT_STATUS_TIMEOUT;
    poison.fireAtTick = 101u;
    poison.mapIndex = 3; /* C75 was scheduled before the party changed maps. */
    poison.aux0 = LIFECYCLE_STATUS_POISON;
    poison.aux1 = 64;
    poison.aux2 = DM1_EVENT_POISON_CHAMPION;
    poison.aux4 = 1;
    ASSERT_EQ(F0721_TIMELINE_Schedule_Compat(&state.world.timeline, &poison), 1,
              "C75 source event schedules before the party changes maps");

    ASSERT_EQ(M11_GameView_AdvanceIdleTick(&state), M11_GAME_INPUT_REDRAW,
              "live M11 idle tick advances to the poison event boundary");
    ASSERT_EQ(M11_GameView_AdvanceIdleTick(&state), M11_GAME_INPUT_REDRAW,
              "live M11 idle tick dispatches the due poison event");
    ASSERT_EQ(state.world.party.champions[1].hp.current, 0,
              "C75 poison damage kills its champion on the current map");
    ASSERT_EQ(state.world.party.champions[0].hp.current, 80,
              "C75 leaves the other living champion intact");
    ASSERT_EQ(state.championDeathHandledMask & (1u << 1), 1u << 1,
              "M11 applies the individual F0319 death transition after C75");
    ASSERT_EQ(state.partyDead, 0,
              "a survivor prevents C75 from ending the party");
    ASSERT_EQ(state.world.partyDead, 0,
              "C75 mirrors the surviving-party state into M10");
    ASSERT_EQ(state.world.timeline.count, 0,
              "F0319 removes the dead champion's rescheduled poison chain");
}

/* CHAMPION.C F0322:1948-1961 stages NORMAL damage without waking a
 * sleeping survivor. C75 consumes its own count before repeating F0322;
 * the current frontend candidate remains excluded by G0299 context. */
static void seed_native_poison_view(M11_GameViewState *state)
{
    seed_state(state,100,100);
    state->sourceKind=M11_GAME_SOURCE_DIRECT_DUNGEON;
    strcpy(state->sourceId,"dm1");
    state->world.party.championCount=2;
    for(int h=0;h<2;h++) {
        state->world.party.champions[h].present=1;
        state->world.party.champions[h].hp.current=100;
        state->world.party.champions[h].hp.maximum=100;
        state->world.party.champions[h].stamina.current=100;
        state->world.party.champions[h].stamina.maximum=100;
        state->world.party.champions[h].cell=(unsigned char)h;
        for(int slot=0;slot<CHAMPION_SLOT_COUNT;slot++)state->world.party.champions[h].inventory[slot]=THING_NONE;
    }
    F0720_TIMELINE_Init_Compat(&state->world.timeline,100);
}
static struct TimelineEvent_Compat native_poison_event(int hero,int attack,unsigned due)
{
    struct TimelineEvent_Compat e;memset(&e,0,sizeof(e));
    e.kind=TIMELINE_EVENT_STATUS_TIMEOUT;e.mapIndex=3;e.fireAtTick=due;
    e.aux0=e.aux2=DM1_EVENT_POISON_CHAMPION;e.aux1=attack;e.aux4=hero;
    return e;
}
static void test_native_c75_survivor_normal_damage_and_candidate_context(void)
{
    static M11_GameViewState state;
    for(int candidate=0;candidate<3;candidate++) {
        struct TimelineEvent_Compat poison=native_poison_event(1,128,101);
        seed_native_poison_view(&state);
        state.resting=state.world.partyIsResting=state.world.lifecycle.rest.isResting=1;
        state.candidateMirrorPanelActive=candidate!=0;
        state.candidateMirrorPartyIndex=candidate==2?CHAMPION_MAX_PARTY:1;
        state.world.lifecycle.champions[1].poisonEventCount=1;
        state.world.party.champions[1].poisonDose=1;
        ASSERT_EQ(F0721_TIMELINE_Schedule_Compat(&state.world.timeline,&poison),1,"native C75 survivor event is admitted before actual frontend END");
        struct RngState_Compat rng=state.world.masterRng;
        int audioBefore=state.audioEventCount;
        ASSERT_EQ(state.world.party.champions[1].hp.current,100,"native C75 does not mutate HP before its actual source deadline");
        (void)M11_GameView_AdvanceIdleTick(&state);
        ASSERT_EQ(state.world.party.champions[1].hp.current,100,"END100 does not dispatch the future native C75 due101");
        (void)M11_GameView_AdvanceIdleTick(&state);
        ASSERT_EQ(state.world.party.champions[1].hp.current,candidate==1?100:98,"actual native C75 stages and consumes NORMAL damage unless the displayed bounded party candidate is excluded");
        ASSERT_EQ(state.world.party.champions[0].hp.current,100,"native C75 damage remains owned by its one recipient");
        ASSERT_EQ(state.world.lifecycle.champions[1].poisonEventCount,candidate==1?0:1,"native C75 decrements the dispatched chain and creates only its genuine accepted continuation");
        ASSERT_EQ(state.world.party.champions[1].poisonDose,candidate==1?0:1,"native byte42 equals the actual surviving C75 chain count, never its attack127");
        ASSERT_EQ(state.resting,1,"native NORMAL poison does not wake the frontend sleeping survivor");
        ASSERT_EQ(state.world.partyIsResting,1,"native NORMAL poison does not clear the world REST flag");
        ASSERT_EQ(state.world.lifecycle.rest.isResting,1,"native NORMAL poison preserves the source lifecycle REST state");
        ASSERT_EQ(memcmp(&rng,&state.world.masterRng,sizeof(rng)),0,"native NORMAL poison and candidate rejection consume no attack/wound RNG");
        int silent=0,hurt=0;
        for(int i=0;i<state.lastTickResult.emissionCount;i++) {
            const struct TickEmission_Compat *e=&state.lastTickResult.emissions[i];
            hurt+=e->kind==EMIT_CHAMPION_DAMAGED;
            if(e->kind!=EMIT_CHAMPION_DAMAGED_SILENT)continue;
            ++silent;
            ASSERT_EQ(e->payload[0],1,"native poison silent damage receipt retains its actual champion owner");
            ASSERT_EQ(e->payload[2],2,"native poison silent damage receipt retains the exact NORMAL HP damage");
            DM1_V1_AudioEmissionPlanPc34 plan;
            ASSERT_EQ(DM1_V1_BuildAudioEmissionPlanPc34(e,&plan),0,"source F0322 silent HUD receipt has no invented hurt-sound plan");
        }
        ASSERT_EQ(silent,candidate==1?0:1,"accepted native C75 emits exactly one authoritative silent damage HUD receipt");
        ASSERT_EQ(hurt,0,"native C75 never aliases an ordinary audible body-hit receipt");
        ASSERT_EQ(state.audioEventCount,audioBefore,"native F0322 causes no frontend audio-event increment");
        if(candidate!=1)ASSERT_EQ(state.championDamageAmount[1],2,"frontend consumes silent native poison into the same actual damage overlay");
        if(candidate!=1) {
            int chains=0;
            for(int i=0;i<state.world.timeline.count;i++) {
                const struct TimelineEvent_Compat *e=&state.world.timeline.events[i];
                if(e->kind!=TIMELINE_EVENT_STATUS_TIMEOUT||e->aux0!=DM1_EVENT_POISON_CHAMPION)continue;
                ++chains;ASSERT_EQ(e->fireAtTick,137,"native C75 repeats F0322 at actual dispatch101 plus36");
                ASSERT_EQ(e->aux1,127,"native C75 continuation has the original attack minus one");
                ASSERT_EQ(e->mapIndex,state.world.party.mapIndex,"native C75 continuation uses the party current map, not the event old map");
            }
            ASSERT_EQ(chains,1,"one native poison bite remains one independent native chain");
        }
    }
}
static void test_native_antivenin_mouth_clears_only_recipient_chains(void)
{
    static M11_GameViewState state;
    struct DungeonThings_Compat things;
    struct DungeonPotion_Compat potion;
    struct TickResult_Compat staged;
    struct DM1RuntimeContext_Compat context;
    unsigned char rawPotion[4]={0xfe,0xff,80,10};
    unsigned short flask=make_thing(THING_TYPE_POTION,0);
    seed_native_poison_view(&state);
    memset(&things,0,sizeof(things));memset(&potion,0,sizeof(potion));
    things.loaded=1;things.potions=&potion;things.potionCount=1;
    things.thingCounts[THING_TYPE_POTION]=1;things.rawThingData[THING_TYPE_POTION]=rawPotion;
    potion.next=THING_ENDOFLIST;potion.power=80;potion.type=10;
    state.world.things=&things;state.inventoryPanelActive=1;
    state.dm1InventoryChampionOrdinal=2;state.world.party.activeChampionIndex=0;
    memset(&staged,0,sizeof(staged));memset(&context,0,sizeof(context));
    /* Two real F0322 calls create separate recipient chains and stage
     * 2+1 damage; they do not subtract HP or wake before F0320. */
    ASSERT_EQ(F0322_ORCH_PoisonChampionWithContext_Compat(&state.world,1,128,&staged,&context),1,"first actual native poison admission succeeds");
    ASSERT_EQ(F0322_ORCH_PoisonChampionWithContext_Compat(&state.world,1,64,&staged,&context),1,"second actual native poison admission creates an independent chain");
    ASSERT_EQ(F0322_ORCH_PoisonChampionWithContext_Compat(&state.world,0,32,&staged,&context),1,"other champion native poison admission succeeds independently");
    ASSERT_EQ(state.world.party.champions[1].hp.current,100,"actual native F0322 defers recipient HP until pending damage application");
    ASSERT_EQ(state.world.pendingChampionCombat[1].damageApplied,3,"two native poison bites stage their additive2+1 pending NORMAL damage");
    ASSERT_EQ(state.world.pendingChampionCombat[1].woundMaskAdded,0,"native NORMAL poison adds no wound mask");
    ASSERT_EQ(state.world.pendingChampionCombat[1].wakeFromRest,0,"native NORMAL poison staging has no source wake request");
    ASSERT_EQ(state.world.lifecycle.champions[1].poisonEventCount,2,"two actual native poison bites own two recipient C75 chains");
    ASSERT_EQ(state.world.party.champions[1].poisonDose,2,"native byte42 stores two independent recipient chains, not their summed attacks");
    ASSERT_EQ(state.world.lifecycle.champions[0].poisonEventCount,1,"another recipient retains its independent native poison chain");
    ASSERT_EQ(state.world.party.champions[0].poisonDose,1,"other recipient native byte42 stores its one real poison chain");
    struct TimelineEvent_Compat unrelated;memset(&unrelated,0,sizeof(unrelated));
    unrelated.kind=TIMELINE_EVENT_PLAY_SOUND;unrelated.fireAtTick=155;unrelated.aux0=DM1_SND_SWITCH;unrelated.mapIndex=0;
    ASSERT_EQ(F0721_TIMELINE_Schedule_Compat(&state.world.timeline,&unrelated),1,"unrelated original timeline payload is present before antivenin");
    ASSERT_EQ(DM1_V1_M11Runtime_SetLeaderHandObjectPc34Compat(&state,flask),1,"authentic C08 antivenin enters the real leader-hand controller");
    struct RngState_Compat rng=state.world.masterRng;unsigned tick=state.world.gameTick;
    ASSERT_EQ(M11_GameView_HandlePointer(&state,64,54,1),M11_GAME_INPUT_REDRAW,"actual nonleader inventory mouth consumes the original type10 antivenin");
    ASSERT_EQ(state.world.lifecycle.champions[1].poisonEventCount,0,"F0323 cancels both selected inventory-recipient poison chains");
    ASSERT_EQ(state.world.party.champions[1].poisonDose,0,"actual antivenin clears only its recipient poison projection");
    ASSERT_EQ(state.world.lifecycle.champions[0].poisonEventCount,1,"nonrecipient native poison count is preserved");
    ASSERT_EQ(state.world.pendingChampionCombat[1].damageApplied,3,"F0323 does not erase poison damage already staged by source F0321");
    ASSERT_EQ(state.world.party.champions[1].hp.current,100,"the mouth transaction does not prematurely apply or reverse staged damage");
    ASSERT_EQ(rawPotion[3],20,"actual raw C08 antivenin becomes the retained empty flask");
    ASSERT_EQ(potion.type,20,"decoded source potion matches its committed raw empty-flask type");
    ASSERT_EQ(rawPotion[2],80,"actual antivenin retains the original potion power byte");
    ASSERT_EQ(DM1_V1_M11Runtime_GetLeaderHandThingPc34Compat(&state),flask,"the real empty-flask owner stays in the leader hand");
    ASSERT_EQ(state.world.gameTick,tick,"source antivenin mouth consumes no gameplay tick");
    ASSERT_EQ(memcmp(&rng,&state.world.masterRng,sizeof(rng)),0,"source antivenin mouth consumes no RNG");
    int recipient=0,other=0,retained=0;
    for(int i=0;i<state.world.timeline.count;i++) {
        const struct TimelineEvent_Compat *e=&state.world.timeline.events[i];
        if(e->kind==TIMELINE_EVENT_STATUS_TIMEOUT&&e->aux0==DM1_EVENT_POISON_CHAMPION){recipient+=e->aux4==1;other+=e->aux4==0;}
        retained+=memcmp(e,&unrelated,sizeof(unrelated))==0;
    }
    ASSERT_EQ(recipient,0,"all selected recipient native C75 records are removed");
    ASSERT_EQ(other,1,"the other champion native C75 record remains");
    ASSERT_EQ(retained,1,"unrelated original timeline payload remains byte-exact");
}

static void test_projectile_champion_hit_uses_f0321_defense_scale(int individualShield) {
    static M11_GameViewState state;
    struct DungeonDatState_Compat dungeon;
    struct DungeonMapDesc_Compat maps[1];
    struct DungeonMapTiles_Compat tiles[1];
    unsigned char squareData[6];
    struct ProjectileInstance_Compat* projectile;
    int i;

    seed_state(&state, 100, 100);
    memset(&dungeon, 0, sizeof(dungeon));
    memset(maps, 0, sizeof(maps));
    memset(tiles, 0, sizeof(tiles));
    memset(squareData, 0, sizeof(squareData));
    for (i = 0; i < 6; ++i) {
        squareData[i] = square_for_test(DUNGEON_ELEMENT_CORRIDOR, 0);
    }

    dungeon.header.mapCount = 1;
    dungeon.maps = maps;
    dungeon.tiles = tiles;
    dungeon.tilesLoaded = 1;
    maps[0].width = 3;
    maps[0].height = 2;
    tiles[0].squareData = squareData;
    tiles[0].squareCount = 6;

    state.world.dungeon = &dungeon;
    state.world.party.mapIndex = 0;
    state.world.partyMapIndex = 0;
    state.world.party.mapX = 0;
    state.world.party.mapY = 0;
    state.world.party.direction = 1;
    state.world.party.championCount = 2;
    state.world.party.champions[1].present = 1;
    state.world.party.champions[1].hp.current = 100;
    state.world.party.champions[1].hp.maximum = 100;
    state.world.party.champions[1].stamina.current = 100;
    state.world.party.champions[1].stamina.maximum = 100;
    state.world.party.champions[1].cell = 1;
    /* F0313:1354 adds either party or recipient shield to body defense. */
    state.world.magic.partyShieldDefense = individualShield ? 0 : 200;
    state.world.lifecycle.champions[1].shieldDefense = individualShield ? 200 : 0;
    state.world.gameTick = 100;
    (void)F0730_COMBAT_RngInit_Compat(&state.world.masterRng, 5u);

    state.world.projectiles.count = 1;
    projectile = &state.world.projectiles.entries[0];
    memset(projectile, 0, sizeof(*projectile));
    projectile->slotIndex = 0;
    projectile->projectileCategory = PROJECTILE_CATEGORY_MAGICAL;
    projectile->projectileSubtype = PROJECTILE_SUBTYPE_LIGHTNING_BOLT;
    projectile->attackTypeCode = COMBAT_ATTACK_LIGHTNING;
    projectile->ownerKind = PROJECTILE_OWNER_CREATURE;
    projectile->ownerIndex = 0;
    projectile->mapIndex = 0;
    projectile->mapX = 1;
    projectile->mapY = 0;
    projectile->cell = 0;
    projectile->direction = 3;
    projectile->kineticEnergy = 60;
    projectile->attack = 30;
    projectile->stepEnergy = 5;
    projectile->firstMoveGraceFlag = 0;
    projectile->launchedAtTick = 99;
    projectile->scheduledAtTick = 100;
    projectile->reserved1 = THING_NONE;
    projectile->reserved3 = 1;

    M11_GameView_AdvanceProjectilesOnce(&state);

    ASSERT_EQ(M11_GameView_GetProjectileCount(&state), 0,
              "shielded projectile champion impact despawns projectile");
    ASSERT_EQ(state.world.party.champions[1].hp.current, 86,
              "shielded lightning champion impact uses F0321 defense scaling instead of raw attack");
    ASSERT_EQ(state.world.party.champions[1].wounds, 0,
              "shielded projectile champion impact uses F0321 wound RNG, not the full allowed mask");
    ASSERT_EQ(state.partyDead, 0,
              "shielded projectile champion impact does not trip party-dead gate");
}

static void test_projectile_empty_party_cell_does_not_hit_champion(void) {
    static M11_GameViewState state;
    struct DungeonDatState_Compat dungeon;
    struct DungeonMapDesc_Compat maps[1];
    struct DungeonMapTiles_Compat tiles[1];
    unsigned char squareData[6];
    struct ProjectileInstance_Compat* projectile;
    int i;

    seed_state(&state, 100, 100);
    memset(&dungeon, 0, sizeof(dungeon));
    memset(maps, 0, sizeof(maps));
    memset(tiles, 0, sizeof(tiles));
    memset(squareData, 0, sizeof(squareData));
    for (i = 0; i < 6; ++i) {
        squareData[i] = square_for_test(DUNGEON_ELEMENT_CORRIDOR, 0);
    }

    dungeon.header.mapCount = 1;
    dungeon.maps = maps;
    dungeon.tiles = tiles;
    dungeon.tilesLoaded = 1;
    maps[0].width = 3;
    maps[0].height = 2;
    tiles[0].squareData = squareData;
    tiles[0].squareCount = 6;

    state.world.dungeon = &dungeon;
    state.world.party.mapIndex = 0;
    state.world.partyMapIndex = 0;
    state.world.party.mapX = 0;
    state.world.party.mapY = 0;
    state.world.party.direction = 1;
    state.world.party.championCount = 1;
    state.world.party.champions[0].present = 1;
    state.world.party.champions[0].hp.current = 100;
    state.world.party.champions[0].hp.maximum = 100;
    state.world.party.champions[0].stamina.current = 100;
    state.world.party.champions[0].stamina.maximum = 100;
    state.world.party.champions[0].cell = 2;
    state.world.gameTick = 100;
    (void)F0730_COMBAT_RngInit_Compat(&state.world.masterRng, 7u);

    state.world.projectiles.count = 1;
    projectile = &state.world.projectiles.entries[0];
    memset(projectile, 0, sizeof(*projectile));
    projectile->slotIndex = 0;
    projectile->projectileCategory = PROJECTILE_CATEGORY_KINETIC;
    projectile->projectileSubtype = PROJECTILE_SUBTYPE_KINETIC_ARROW;
    projectile->attackTypeCode = COMBAT_ATTACK_NORMAL;
    projectile->ownerKind = PROJECTILE_OWNER_CREATURE;
    projectile->ownerIndex = 0;
    projectile->mapIndex = 0;
    projectile->mapX = 1;
    projectile->mapY = 0;
    projectile->cell = 0;
    projectile->direction = 3;
    projectile->kineticEnergy = 50;
    projectile->attack = 20;
    projectile->stepEnergy = 5;
    projectile->firstMoveGraceFlag = 0;
    projectile->launchedAtTick = 99;
    projectile->scheduledAtTick = 100;
    projectile->reserved1 = THING_NONE;
    projectile->reserved3 = 1;

    M11_GameView_AdvanceProjectilesOnce(&state);

    ASSERT_EQ(M11_GameView_GetProjectileCount(&state), 1,
              "projectile landing in empty party sub-cell stays live");
    ASSERT_EQ(state.world.projectiles.entries[0].mapX, 0,
              "empty-cell projectile enters party square");
    ASSERT_EQ(state.world.projectiles.entries[0].mapY, 0,
              "empty-cell projectile keeps target row");
    ASSERT_EQ(state.world.projectiles.entries[0].cell, 1,
              "empty-cell projectile commits F0219 parity landing cell");
    ASSERT_EQ(state.world.party.champions[0].hp.current, 100,
              "empty party sub-cell projectile does not damage champion in another cell");
}

static void test_projectile_champion_hit_can_kill_party(void) {
    static M11_GameViewState state;
    struct DungeonDatState_Compat dungeon;
    struct DungeonMapDesc_Compat maps[1];
    struct DungeonMapTiles_Compat tiles[1];
    unsigned char squareData[6];
    unsigned short squareFirstThings[6];
    struct DungeonThings_Compat things;
    struct DungeonWeapon_Compat weapons[1];
    unsigned char rawWeaponData[4];
    unsigned char* rawThingData[DUNGEON_THING_TYPE_COUNT];
    int thingCounts[DUNGEON_THING_TYPE_COUNT];
    struct ProjectileInstance_Compat* projectile;
    unsigned short thrownThing;
    unsigned short materializedThing;
    int i;

    seed_state(&state, 100, 100);
    memset(&dungeon, 0, sizeof(dungeon));
    memset(maps, 0, sizeof(maps));
    memset(tiles, 0, sizeof(tiles));
    memset(squareData, 0, sizeof(squareData));
    memset(squareFirstThings, 0xFF, sizeof(squareFirstThings));
    memset(&things, 0, sizeof(things));
    memset(weapons, 0, sizeof(weapons));
    memset(rawWeaponData, 0, sizeof(rawWeaponData));
    memset(rawThingData, 0, sizeof(rawThingData));
    memset(thingCounts, 0, sizeof(thingCounts));
    for (i = 0; i < 6; ++i) {
        squareData[i] = square_for_test(DUNGEON_ELEMENT_CORRIDOR, 0);
    }

    dungeon.header.mapCount = 1;
    dungeon.maps = maps;
    dungeon.tiles = tiles;
    dungeon.tilesLoaded = 1;
    maps[0].width = 3;
    maps[0].height = 2;
    tiles[0].squareData = squareData;
    tiles[0].squareCount = 6;

    thrownThing = make_thing(THING_TYPE_WEAPON, 0);
    materializedThing = (unsigned short)(((1 & 0x03) << 14) | thrownThing);
    weapons[0].type = 27; /* ReDMCSB C27_WEAPON_ARROW. */
    weapons[0].next = THING_NONE;
    rawWeaponData[0] = (unsigned char)(THING_NONE & 0xFFu);
    rawWeaponData[1] = (unsigned char)((THING_NONE >> 8) & 0xFFu);
    rawWeaponData[2] = 27;
    rawWeaponData[3] = 0;
    rawThingData[THING_TYPE_WEAPON] = rawWeaponData;
    thingCounts[THING_TYPE_WEAPON] = 1;
    things.loaded = 1;
    things.squareFirstThings = squareFirstThings;
    things.squareFirstThingCount = 6;
    things.weapons = weapons;
    things.weaponCount = 1;
    memcpy(things.rawThingData, rawThingData, sizeof(rawThingData));
    memcpy(things.thingCounts, thingCounts, sizeof(thingCounts));

    state.world.dungeon = &dungeon;
    state.world.things = &things;
    state.world.party.mapIndex = 0;
    state.world.partyMapIndex = 0;
    state.world.party.mapX = 0;
    state.world.party.mapY = 0;
    state.world.party.direction = 1;
    state.world.party.championCount = 2;
    state.world.party.champions[0].present = 0;
    state.world.party.champions[0].hp.current = 0;
    state.world.party.champions[1].present = 1;
    state.world.party.champions[1].hp.current = 20;
    state.world.party.champions[1].hp.maximum = 20;
    state.world.party.champions[1].cell = 1;
    state.world.party.champions[1].name[0] = 'S';
    state.world.party.champions[1].name[1] = 'O';
    state.world.party.champions[1].name[2] = 'N';
    state.world.party.champions[1].name[3] = 'J';
    state.world.gameTick = 100;

    state.world.projectiles.count = 1;
    projectile = &state.world.projectiles.entries[0];
    memset(projectile, 0, sizeof(*projectile));
    projectile->slotIndex = 0;
    projectile->projectileCategory = PROJECTILE_CATEGORY_KINETIC;
    projectile->projectileSubtype = PROJECTILE_SUBTYPE_KINETIC_ARROW;
    projectile->ownerKind = PROJECTILE_OWNER_CREATURE;
    projectile->ownerIndex = 0;
    projectile->mapIndex = 0;
    projectile->mapX = 1;
    projectile->mapY = 0;
    projectile->cell = 0;
    projectile->direction = 3;
    projectile->kineticEnergy = 60;
    projectile->attack = 30;
    projectile->stepEnergy = 5;
    projectile->firstMoveGraceFlag = 0;
    projectile->launchedAtTick = 99;
    projectile->scheduledAtTick = 100;
    projectile->reserved1 = thrownThing;
    projectile->reserved3 = 1;

    ASSERT_EQ(weapons[0].next, THING_NONE,
              "test fixture starts with stale decoded thrown weapon next");
    ASSERT_EQ(read_u16_le_for_test(rawWeaponData + 0), THING_NONE,
              "test fixture starts with stale raw thrown weapon next");
    M11_GameView_AdvanceProjectilesOnce(&state);

    ASSERT_EQ(M11_GameView_GetProjectileCount(&state), 0,
              "lethal projectile champion impact despawns projectile");
    ASSERT_EQ(state.world.party.champions[1].hp.current, 0,
              "lethal projectile champion impact clamps champion HP to zero");
    ASSERT_EQ(state.partyDead, 1,
              "lethal projectile champion impact sets M11 party-dead gate");
    ASSERT_EQ(state.world.partyDead, 1,
              "lethal projectile champion impact mirrors M10 party-dead flag");
    ASSERT_EQ(squareFirstThings[0], materializedThing,
              "F0215 materializes cross-cell champion-hit thrown weapon on impact square");
    ASSERT_EQ(THING_GET_TYPE(squareFirstThings[0]), THING_TYPE_WEAPON,
              "F0319 ignores structural zero slots before the F0215 weapon drop");
    ASSERT_EQ(weapons[0].next, THING_ENDOFLIST,
              "F0215 clears decoded thrown weapon next after champion impact");
    ASSERT_EQ(read_u16_le_for_test(rawWeaponData + 0), THING_ENDOFLIST,
              "F0215 clears raw thrown weapon next after champion impact");
}

static void test_thrown_potion_wall_impact_consumes_potion_thing(void) {
    static M11_GameViewState state;
    struct DungeonDatState_Compat dungeon;
    struct DungeonMapDesc_Compat maps[1];
    struct DungeonMapTiles_Compat tiles[1];
    unsigned char squareData[6];
    struct DungeonThings_Compat things;
    struct DungeonPotion_Compat potions[1];
    unsigned char rawPotionData[4];
    unsigned char* rawThingData[DUNGEON_THING_TYPE_COUNT];
    int thingCounts[DUNGEON_THING_TYPE_COUNT];
    struct ProjectileInstance_Compat* projectile;
    unsigned short potionThing;
    int i;

    seed_state(&state, 100, 100);
    memset(&dungeon, 0, sizeof(dungeon));
    memset(maps, 0, sizeof(maps));
    memset(tiles, 0, sizeof(tiles));
    memset(squareData, 0, sizeof(squareData));
    memset(&things, 0, sizeof(things));
    memset(potions, 0, sizeof(potions));
    memset(rawPotionData, 0, sizeof(rawPotionData));
    memset(rawThingData, 0, sizeof(rawThingData));
    memset(thingCounts, 0, sizeof(thingCounts));
    for (i = 0; i < 6; ++i) {
        squareData[i] = square_for_test(DUNGEON_ELEMENT_CORRIDOR, 0);
    }
    squareData[0] = square_for_test(DUNGEON_ELEMENT_WALL, 0);

    dungeon.header.mapCount = 1;
    dungeon.maps = maps;
    dungeon.tiles = tiles;
    dungeon.tilesLoaded = 1;
    maps[0].width = 3;
    maps[0].height = 2;
    tiles[0].squareData = squareData;
    tiles[0].squareCount = 6;

    potions[0].next = THING_ENDOFLIST;
    potions[0].power = 77;
    potions[0].type = 3; /* ReDMCSB C03_POTION_VEN_POTION. */
    potions[0].doNotDiscard = 0;
    rawPotionData[0] = (unsigned char)(THING_ENDOFLIST & 0xFFu);
    rawPotionData[1] = (unsigned char)((THING_ENDOFLIST >> 8) & 0xFFu);
    rawPotionData[2] = 77;
    rawPotionData[3] = 3;
    rawThingData[THING_TYPE_POTION] = rawPotionData;
    thingCounts[THING_TYPE_POTION] = 1;

    things.loaded = 1;
    things.potions = potions;
    things.potionCount = 1;
    memcpy(things.rawThingData, rawThingData, sizeof(rawThingData));
    memcpy(things.thingCounts, thingCounts, sizeof(thingCounts));

    state.world.dungeon = &dungeon;
    state.world.things = &things;
    state.world.party.mapIndex = 0;
    state.world.partyMapIndex = 0;
    state.world.party.mapX = 1;
    state.world.party.mapY = 1;
    state.world.party.direction = 1;
    state.world.gameTick = 100;

    potionThing = make_thing(THING_TYPE_POTION, 0);
    state.world.projectiles.count = 1;
    projectile = &state.world.projectiles.entries[0];
    memset(projectile, 0, sizeof(*projectile));
    projectile->slotIndex = 0;
    projectile->projectileCategory = PROJECTILE_CATEGORY_KINETIC;
    projectile->projectileSubtype = PROJECTILE_SUBTYPE_POISON_CLOUD;
    projectile->ownerKind = PROJECTILE_OWNER_CHAMPION;
    projectile->ownerIndex = 0;
    projectile->mapIndex = 0;
    projectile->mapX = 1;
    projectile->mapY = 0;
    projectile->cell = 3;
    projectile->direction = 3;
    projectile->kineticEnergy = 12;
    projectile->attack = 5;
    projectile->stepEnergy = 10;
    projectile->firstMoveGraceFlag = 0;
    projectile->launchedAtTick = 99;
    projectile->scheduledAtTick = 100;
    projectile->associatedPotionPower = 77;
    projectile->flags = PROJECTILE_FLAG_REMOVE_POTION_ON_IMPACT;
    projectile->reserved1 = potionThing;
    projectile->reserved3 = 1;

    /* PROJEXPL.C F0219:717-725/F0217:440,585: the west wall is
     * tested from this source square, before projectile relinking. */
    struct ProjectileInstance_Compat beforeWallImpact = *projectile;
    ASSERT_EQ(beforeWallImpact.mapIndex, 0, "potion wall impact source map");
    ASSERT_EQ(beforeWallImpact.mapX, 1, "potion wall impact source x");
    ASSERT_EQ(beforeWallImpact.mapY, 0, "potion wall impact source y");
    ASSERT_EQ(beforeWallImpact.direction, 3, "potion wall impact westbound direction");
    ASSERT_EQ(beforeWallImpact.cell, 3, "potion wall impact source cell");
    M11_GameView_AdvanceProjectilesOnce(&state);

    ASSERT_EQ(M11_GameView_GetProjectileCount(&state), 0,
              "thrown potion wall impact despawns projectile");
    ASSERT_EQ(M11_GameView_CountCellExplosions(&state.world,
                  beforeWallImpact.mapIndex, beforeWallImpact.mapX, beforeWallImpact.mapY), 1,
              "thrown potion wall impact spawns explosion on source square");
    ASSERT_EQ(M11_GameView_CountCellExplosions(&state.world, 0, 0, 0), 0,
              "thrown potion impact does not create explosion inside blocking wall");
    ASSERT_EQ(state.world.explosions.entries[0].explosionType,
              C007_EXPLOSION_POISON_CLOUD,
              "thrown Ven potion impact maps to poison cloud");
    ASSERT_EQ(state.world.explosions.entries[0].attack, 77,
              "thrown potion impact explosion uses potion power");
    ASSERT_EQ(state.world.explosions.entries[0].cell,
              EXPLOSION_CELL_CENTERED,
              "thrown Ven potion impact creates centered poison cloud");
    ASSERT_EQ(potions[0].next, THING_NONE,
              "thrown potion impact consumes decoded potion thing");
    ASSERT_EQ(rawPotionData[0] | (rawPotionData[1] << 8), THING_NONE,
              "thrown potion impact consumes raw potion thing");
    ASSERT_EQ(rawPotionData[2], 77,
              "thrown potion impact preserves raw potion power byte");
    ASSERT_EQ(rawPotionData[3], 3,
              "thrown potion impact preserves raw potion type byte");
}

static void test_wall_storage_base_type_pointer_case(int thingType,
                                                    int objectSubtype,
                                                    unsigned short properties,
                                                    int expectedBaseType,
                                                    int expectedIcon,
                                                    const char* caseName) {
    static M11_GameViewState state;
    struct DungeonDatState_Compat dungeon;
    struct DungeonMapDesc_Compat maps[1];
    struct DungeonMapTiles_Compat tiles[1];
    struct DungeonThings_Compat things;
    struct DungeonSensor_Compat sensors[1];
    struct DungeonWeapon_Compat weapons[1];
    struct DungeonJunk_Compat junks[1];
    unsigned char squareData[9];
    unsigned short squareFirstThings[1];
    unsigned short columnsCumulativeSquareFirstThingCount[3] = {0, 0, 0};
    unsigned char rawSensors[8];
    unsigned char rawWeapons[4];
    unsigned char rawJunks[4];
    unsigned char framebuffer[320 * 200 * 4];
    unsigned short sensorThing;
    unsigned short itemThing;
    unsigned short rawProperties;
    int x, y, w, h;
    int input;
    int inventoryOwners = 0;
    int floorOwners = 0;
    int i;

    seed_state(&state, 100, 200);
    memset(&dungeon, 0, sizeof(dungeon));
    memset(maps, 0, sizeof(maps));
    memset(tiles, 0, sizeof(tiles));
    memset(&things, 0, sizeof(things));
    memset(sensors, 0, sizeof(sensors));
    memset(weapons, 0, sizeof(weapons));
    memset(junks, 0, sizeof(junks));
    memset(rawSensors, 0xff, sizeof(rawSensors));
    memset(rawWeapons, 0xff, sizeof(rawWeapons));
    memset(rawJunks, 0xff, sizeof(rawJunks));
    memset(squareData, 0, sizeof(squareData));

    /* A source-format compact SFT with the storage wall at (2,1), east of
     * the party. The clicked face and the sensor/item cell are all 3. */
    for (i = 0; i < 9; ++i)
        squareData[i] = square_for_test(DUNGEON_ELEMENT_CORRIDOR, 0);
    squareData[7] = square_for_test(
        DUNGEON_ELEMENT_WALL, DUNGEON_SQUARE_MASK_THING_LIST);
    dungeon.loaded = 1;
    dungeon.tilesLoaded = 1;
    dungeon.header.mapCount = 1;
    dungeon.header.squareFirstThingCount = 1;
    dungeon.header.thingCounts[THING_TYPE_SENSOR] = 1;
    dungeon.header.thingCounts[THING_TYPE_WEAPON] = 1;
    dungeon.header.thingCounts[THING_TYPE_JUNK] = 1;
    dungeon.maps = maps;
    dungeon.tiles = tiles;
    dungeon.columnsCumulativeSquareFirstThingCount =
        columnsCumulativeSquareFirstThingCount;
    dungeon.dungeonColumnCount = 3;
    maps[0].width = 3;
    maps[0].height = 3;
    tiles[0].squareData = squareData;
    tiles[0].squareCount = 9;

    sensorThing = (unsigned short)((3u << 14) |
                                   make_thing(THING_TYPE_SENSOR, 0));
    itemThing = (unsigned short)((3u << 14) |
        make_thing(thingType, 0));
    squareFirstThings[0] = sensorThing;

    sensors[0].next = itemThing;
    sensors[0].sensorType = DM1_SENSOR_WALL_SINGLE_OBJECT_STORAGE_ROTATE;
    sensors[0].sensorData = (unsigned short)expectedBaseType;
    sensors[0].effect = DM1_EFFECT_TOGGLE;
    sensors[0].value = 1;
    sensors[0].localEffect = 1;
    sensors[0].ornamentOrdinal = 1;
    rawSensors[0] = (unsigned char)(itemThing & 0xffu);
    rawSensors[1] = (unsigned char)(itemThing >> 8);
    {
        unsigned short typeData = (unsigned short)(
            sensors[0].sensorType | (sensors[0].sensorData << 7));
        unsigned short flags = (unsigned short)(
            (sensors[0].effect << 3) | (sensors[0].value << 7) |
            (sensors[0].localEffect << 11) |
            (sensors[0].ornamentOrdinal << 12));
        rawSensors[2] = (unsigned char)(typeData & 0xffu);
        rawSensors[3] = (unsigned char)(typeData >> 8);
        rawSensors[4] = (unsigned char)(flags & 0xffu);
        rawSensors[5] = (unsigned char)(flags >> 8);
        rawSensors[6] = 0;
        rawSensors[7] = 0;
    }

    if (thingType == THING_TYPE_WEAPON) {
        weapons[0].next = THING_ENDOFLIST;
        weapons[0].type = (unsigned char)objectSubtype;
        weapons[0].chargeCount = (unsigned char)((properties >> 10) & 0x0fu);
        weapons[0].doNotDiscard = (unsigned char)((properties >> 7) & 1u);
        weapons[0].cursed = (unsigned char)((properties >> 8) & 1u);
        weapons[0].poisoned = (unsigned char)((properties >> 9) & 1u);
        weapons[0].broken = (unsigned char)((properties >> 14) & 1u);
        weapons[0].lit = (unsigned char)((properties >> 15) & 1u);
        rawWeapons[0] = 0xfeu;
        rawWeapons[1] = 0xffu;
        rawWeapons[2] = (unsigned char)(properties & 0xffu);
        rawWeapons[3] = (unsigned char)(properties >> 8);
        things.weapons = weapons;
        things.weaponCount = things.thingCounts[THING_TYPE_WEAPON] = 1;
        things.rawThingData[THING_TYPE_WEAPON] = rawWeapons;
    } else {
        junks[0].next = THING_ENDOFLIST;
        junks[0].type = (unsigned char)objectSubtype;
        junks[0].chargeCount = (unsigned char)((properties >> 14) & 3u);
        junks[0].doNotDiscard = (unsigned char)((properties >> 7) & 1u);
        junks[0].cursed = (unsigned char)((properties >> 8) & 1u);
        rawJunks[0] = 0xfeu;
        rawJunks[1] = 0xffu;
        rawJunks[2] = (unsigned char)(properties & 0xffu);
        rawJunks[3] = (unsigned char)(properties >> 8);
        things.junks = junks;
        things.junkCount = things.thingCounts[THING_TYPE_JUNK] = 1;
        things.rawThingData[THING_TYPE_JUNK] = rawJunks;
    }
    rawProperties = properties;
    things.loaded = 1;
    things.squareFirstThings = squareFirstThings;
    things.squareFirstThingCount = 1;
    things.sensors = sensors;
    things.sensorCount = things.thingCounts[THING_TYPE_SENSOR] = 1;
    things.rawThingData[THING_TYPE_SENSOR] = rawSensors;

    state.sourceKind = M11_GAME_SOURCE_DIRECT_DUNGEON;
    strcpy(state.sourceId, "dm1");
    state.world.dungeon = &dungeon;
    state.world.things = &things;
    state.world.party.activeChampionIndex = 0;
    state.world.party.mapIndex = state.world.partyMapIndex = 0;
    state.world.party.mapX = 1;
    state.world.party.mapY = 1;
    state.world.party.direction = 1;
    state.world.party.champions[0].direction = 1;

    ASSERT_EQ(dm1_v1_dungeon_get_object_type_pc34(&things, itemThing),
              expectedBaseType,
              "wall-storage regression resolves the F0032 base type");
    ASSERT_EQ(M11_GameView_GetObjectIconIndexForThing(&state, itemThing),
              expectedIcon,
              "wall-storage regression confirms the distinct F0033 display icon");
    M11_GameView_Draw(&state, framebuffer, 320, 200);
    ASSERT_EQ(M11_GameView_GetD1CWallOrnamentZone(&state, &x, &y, &w, &h), 1,
              "wall-storage regression exposes the rendered ornament click zone");
    input = M11_GameView_HandlePointer(&state, x + w / 2,
                                      33 + y + h / 2, 1);
    ASSERT_EQ(input, M11_GAME_INPUT_REDRAW,
              "normal C080 pointer click picks up the matching base-type object");
    ASSERT_EQ(M11_GameView_GetV1LeaderHandThing(&state) & 0x3fffu,
              itemThing & 0x3fffu,
              "C013 pickup transfers the exact matching object into leader cursor");
    ASSERT_EQ(read_u16_le_for_test(
                  thingType == THING_TYPE_WEAPON ? rawWeapons + 2 : rawJunks + 2),
              rawProperties,
              "C013 pickup preserves raw item property bits");
    {
        unsigned short current = F0511_DUNGEON_GetSquareFirstThing_Compat(
            &dungeon, &things, 0, 2, 1);
        int floorOwnersAfterPickup = 0;
        int safety = 0;
        while (current != THING_NONE && current != THING_ENDOFLIST &&
               safety++ < 8) {
            if ((current & 0x3fffu) == (itemThing & 0x3fffu))
                ++floorOwnersAfterPickup;
            current = F0512_DUNGEON_GetThingNext_Compat(&things, current);
        }
        ASSERT_EQ(floorOwnersAfterPickup, 0,
                  "C013 pickup removes the item from the wall list");
    }
    for (i = 0; i < CHAMPION_SLOT_COUNT; ++i) {
        if ((state.world.party.champions[0].inventory[i] & 0x3fffu) ==
            (itemThing & 0x3fffu)) ++inventoryOwners;
    }
    ASSERT_EQ(inventoryOwners, 0,
              "C013 pickup transfers ownership to cursor without inventory duplication");
    inventoryOwners = 0;

    M11_GameView_Draw(&state, framebuffer, 320, 200);
    input = M11_GameView_HandlePointer(&state, x + w / 2,
                                      33 + y + h / 2, 1);
    ASSERT_EQ(input, M11_GAME_INPUT_REDRAW,
              "normal C080 pointer click stores the cursor item by base type");
    ASSERT_EQ(M11_GameView_GetV1LeaderHandThing(&state), THING_NONE,
              "C013 deposit clears the leader cursor");
    ASSERT_EQ(read_u16_le_for_test(
                  thingType == THING_TYPE_WEAPON ? rawWeapons + 2 : rawJunks + 2),
              rawProperties,
              "C013 deposit preserves raw item property bits");
    {
        unsigned short current = F0511_DUNGEON_GetSquareFirstThing_Compat(
            &dungeon, &things, 0, 2, 1);
        int safety = 0;
        while (current != THING_NONE && current != THING_ENDOFLIST &&
               safety++ < 8) {
            if ((current & 0x3fffu) == (itemThing & 0x3fffu)) ++floorOwners;
            current = F0512_DUNGEON_GetThingNext_Compat(&things, current);
        }
    }
    for (i = 0; i < CHAMPION_SLOT_COUNT; ++i) {
        if ((state.world.party.champions[0].inventory[i] & 0x3fffu) ==
            (itemThing & 0x3fffu)) ++inventoryOwners;
    }
    ASSERT_EQ(floorOwners, 1,
              "C013 deposit leaves exactly one copy in the wall SFT chain");
    ASSERT_EQ(inventoryOwners, 0,
              "C013 deposit leaves no duplicate in champion inventory");
    if (caseName) fprintf(stderr, "M11_C013_BASE_TYPE_CASE %s complete\n", caseName);
}

static void test_wall_storage_uses_f0032_with_normal_pointer(void) {
    test_wall_storage_base_type_pointer_case(
        THING_TYPE_JUNK, 0, 0x0000u, 0, 1, "compass-direction");
    test_wall_storage_base_type_pointer_case(
        THING_TYPE_WEAPON, 5, 0x0405u, 23, 24, "charged-weapon");
    test_wall_storage_base_type_pointer_case(
        THING_TYPE_JUNK, 1, 0x4001u, 8, 9, "charged-waterskin");
}

static void test_normal_throw_wall_impact_preserves_weapon_properties(int compact) {
    static M11_GameViewState state;
    struct DungeonDatState_Compat dungeon;
    struct DungeonMapDesc_Compat maps[1];
    struct DungeonMapTiles_Compat tiles[1];
    struct DungeonThings_Compat things;
    struct DungeonWeapon_Compat weapons[1];
    unsigned char squareData[4];
    unsigned short squareFirstThings[4];
    unsigned short columnBases[4] = {0, 0, 0, 0};
    unsigned char rawWeaponData[4];
    unsigned char framebuffer[320 * 200 * 4];
    unsigned short thrownThing = make_thing(THING_TYPE_WEAPON, 0);
    unsigned short propertyWord = 0xcf88u; /* DoNotDiscard, cursed, poisoned,
                                             * three charges, broken, lit. */
    uint32_t tickBefore;
    int tries;

    seed_state(&state, 100, 100);
    memset(&dungeon, 0, sizeof(dungeon));
    memset(maps, 0, sizeof(maps));
    memset(tiles, 0, sizeof(tiles));
    memset(&things, 0, sizeof(things));
    memset(weapons, 0, sizeof(weapons));
    memset(rawWeaponData, 0, sizeof(rawWeaponData));
    squareData[0] = square_for_test(DUNGEON_ELEMENT_WALL, 0);
    for (int i = 1; i < 4; ++i)
        squareData[i] = square_for_test(DUNGEON_ELEMENT_CORRIDOR, 0);
    for (int i = 0; i < 4; ++i)
        squareFirstThings[i] = compact ? THING_NONE : THING_ENDOFLIST;
    dungeon.loaded = 1;
    dungeon.header.squareFirstThingCount = 4;
    dungeon.header.thingCounts[THING_TYPE_WEAPON] = 1;
    if (compact) {
        dungeon.columnsCumulativeSquareFirstThingCount = columnBases;
        dungeon.dungeonColumnCount = 4;
    }
    dungeon.header.mapCount = 1;
    dungeon.maps = maps;
    dungeon.tiles = tiles;
    dungeon.tilesLoaded = 1;
    maps[0].width = 4;
    maps[0].height = 1;
    tiles[0].squareData = squareData;
    tiles[0].squareCount = 4;

    weapons[0].type = 8; /* ReDMCSB C08_WEAPON_DAGGER. */
    weapons[0].next = THING_ENDOFLIST;
    weapons[0].doNotDiscard = 1;
    weapons[0].cursed = 1;
    weapons[0].poisoned = 1;
    weapons[0].chargeCount = 3;
    weapons[0].broken = 1;
    weapons[0].lit = 1;
    rawWeaponData[0] = (unsigned char)(THING_ENDOFLIST & 0xffu);
    rawWeaponData[1] = (unsigned char)(THING_ENDOFLIST >> 8);
    rawWeaponData[2] = (unsigned char)(propertyWord & 0xffu);
    rawWeaponData[3] = (unsigned char)(propertyWord >> 8);
    things.loaded = 1;
    things.squareFirstThings = squareFirstThings;
    things.squareFirstThingCount = 4;
    things.weapons = weapons;
    things.weaponCount = things.thingCounts[THING_TYPE_WEAPON] = 1;
    things.rawThingData[THING_TYPE_WEAPON] = rawWeaponData;

    state.world.dungeon = &dungeon;
    state.world.things = &things;
    state.world.party.mapIndex = state.world.partyMapIndex = 0;
    state.world.party.mapX = 3;
    state.world.party.mapY = 0;
    state.world.party.direction = 3;
    state.world.party.champions[0].cell = 0;
    state.world.party.champions[0].attributes[CHAMPION_ATTR_STRENGTH] = 40;
    state.world.party.champions[0].maxLoad = 420;
    state.world.lifecycle.lastCreatureAttackTime = 50;
    (void)F0730_COMBAT_RngInit_Compat(&state.world.masterRng, 1u);
    ASSERT_EQ(M11_GameView_SetV1LeaderHandObject(&state, thrownThing), 1,
              "normal throw fixture places the flagged original dagger in leader cursor");
    M11_GameView_Draw(&state, framebuffer, 320, 200);
    tickBefore = state.world.gameTick;
    ASSERT_EQ(M11_GameView_HandlePointer(&state, 120, 53, 1),
              M11_GAME_INPUT_REDRAW,
              "normal C080 pointer input launches the flagged dagger");
    ASSERT_EQ(M11_GameView_GetProjectileCount(&state), 1,
              "normal pointer input creates one projectile before impact");
    ASSERT_EQ(M11_GameView_GetV1LeaderHandThing(&state), THING_NONE,
              "normal pointer throw removes the real dagger from leader cursor");
    ASSERT_EQ(state.world.gameTick, tickBefore + 1u,
              "normal pointer throw consumes its source input phase");

    /* Advance the naturally launched projectile at its scheduled ticks. The
     * physical west wall is empty: no creature or champion can be hit, so the
     * original associated weapon should return to the source square unchanged. */
    for (tries = 0; tries < 32 && M11_GameView_GetProjectileCount(&state) > 0;
         ++tries) {
        ++state.world.gameTick;
        M11_GameView_AdvanceProjectilesOnce(&state);
    }
    ASSERT_EQ(M11_GameView_GetProjectileCount(&state), 0,
              "normally thrown dagger impacts the physical wall");
    ASSERT_EQ((compact ? F0511_DUNGEON_GetSquareFirstThing_Compat(
                           &dungeon, &things, 0, 1, 0) : squareFirstThings[1]) &
                  0x3fffu, thrownThing,
              "wall impact materializes the same dagger on its source floor square");
    ASSERT_EQ(read_u16_le_for_test(rawWeaponData + 2), propertyWord,
              "normal wall impact preserves weapon poison, charge, and protection bits");
}

static void test_thrown_weapon_wall_impact_materializes_source_square(void) {
    static M11_GameViewState state;
    struct DungeonDatState_Compat dungeon;
    struct DungeonMapDesc_Compat maps[1];
    struct DungeonMapTiles_Compat tiles[1];
    unsigned char squareData[1];
    unsigned short squareFirstThings[1];
    struct DungeonThings_Compat things;
    struct DungeonWeapon_Compat weapons[1];
    unsigned char rawWeaponData[4];
    unsigned char* rawThingData[DUNGEON_THING_TYPE_COUNT];
    int thingCounts[DUNGEON_THING_TYPE_COUNT];
    struct ProjectileInstance_Compat* projectile;
    unsigned short thrownThing;
    unsigned short materializedThing;

    seed_state(&state, 100, 100);
    memset(&dungeon, 0, sizeof(dungeon));
    memset(maps, 0, sizeof(maps));
    memset(tiles, 0, sizeof(tiles));
    memset(squareData, 0, sizeof(squareData));
    memset(squareFirstThings, 0, sizeof(squareFirstThings));
    memset(&things, 0, sizeof(things));
    memset(weapons, 0, sizeof(weapons));
    memset(rawWeaponData, 0, sizeof(rawWeaponData));
    memset(rawThingData, 0, sizeof(rawThingData));
    memset(thingCounts, 0, sizeof(thingCounts));

    squareData[0] = square_for_test(DUNGEON_ELEMENT_CORRIDOR, 0);
    squareFirstThings[0] = THING_ENDOFLIST;
    dungeon.header.mapCount = 1;
    dungeon.maps = maps;
    dungeon.tiles = tiles;
    dungeon.tilesLoaded = 1;
    maps[0].width = 1;
    maps[0].height = 1;
    tiles[0].squareData = squareData;
    tiles[0].squareCount = 1;

    weapons[0].type = 8; /* ReDMCSB C08_WEAPON_DAGGER. */
    weapons[0].next = THING_NONE;
    rawWeaponData[0] = (unsigned char)(THING_NONE & 0xFFu);
    rawWeaponData[1] = (unsigned char)((THING_NONE >> 8) & 0xFFu);
    rawWeaponData[2] = 8;
    rawWeaponData[3] = 0;
    rawThingData[THING_TYPE_WEAPON] = rawWeaponData;
    thingCounts[THING_TYPE_WEAPON] = 1;

    things.loaded = 1;
    things.squareFirstThings = squareFirstThings;
    things.squareFirstThingCount = 1;
    things.weapons = weapons;
    things.weaponCount = 1;
    memcpy(things.rawThingData, rawThingData, sizeof(rawThingData));
    memcpy(things.thingCounts, thingCounts, sizeof(thingCounts));

    state.world.dungeon = &dungeon;
    state.world.things = &things;
    state.world.party.mapIndex = 0;
    state.world.partyMapIndex = 0;
    state.world.party.mapX = 0;
    state.world.party.mapY = 0;
    state.world.party.direction = 1;

    thrownThing = make_thing(THING_TYPE_WEAPON, 0);
    materializedThing = (unsigned short)(((1 & 0x03) << 14) | thrownThing);
    ASSERT_EQ(squareFirstThings[0], THING_ENDOFLIST,
              "test fixture starts with an empty source square chain");
    state.world.projectiles.count = 1;
    projectile = &state.world.projectiles.entries[0];
    memset(projectile, 0, sizeof(*projectile));
    projectile->slotIndex = 0;
    projectile->projectileCategory = PROJECTILE_CATEGORY_KINETIC;
    projectile->projectileSubtype = PROJECTILE_SUBTYPE_KINETIC_ARROW;
    projectile->ownerKind = PROJECTILE_OWNER_CHAMPION;
    projectile->ownerIndex = 0;
    projectile->mapIndex = 0;
    projectile->mapX = 0;
    projectile->mapY = 0;
    projectile->cell = 1;
    projectile->direction = 1;
    projectile->kineticEnergy = 12;
    projectile->attack = 5;
    projectile->stepEnergy = 10;
    projectile->firstMoveGraceFlag = 0;
    projectile->launchedAtTick = 99;
    projectile->scheduledAtTick = 100;
    projectile->reserved1 = thrownThing;
    projectile->reserved3 = 1;

    M11_GameView_AdvanceProjectilesOnce(&state);

    ASSERT_EQ(M11_GameView_GetProjectileCount(&state), 0,
              "thrown dagger wall impact despawns projectile");
    ASSERT_EQ(squareFirstThings[0], materializedThing,
              "thrown dagger wall impact materializes on projectile source square");
    ASSERT_EQ(THING_GET_CELL(squareFirstThings[0]), 1,
              "materialized thrown dagger preserves projectile source cell");
}

static void test_thrown_weapon_wall_impact_appends_source_square_raw_tail(void) {
    static M11_GameViewState state;
    struct DungeonDatState_Compat dungeon;
    struct DungeonMapDesc_Compat maps[1];
    struct DungeonMapTiles_Compat tiles[1];
    unsigned char squareData[1];
    unsigned short squareFirstThings[1];
    struct DungeonThings_Compat things;
    struct DungeonWeapon_Compat weapons[2];
    unsigned char rawWeaponData[8];
    unsigned char* rawThingData[DUNGEON_THING_TYPE_COUNT];
    int thingCounts[DUNGEON_THING_TYPE_COUNT];
    struct ProjectileInstance_Compat* projectile;
    unsigned short thrownThing;
    unsigned short existingThing;
    unsigned short materializedThing;

    seed_state(&state, 100, 100);
    memset(&dungeon, 0, sizeof(dungeon));
    memset(maps, 0, sizeof(maps));
    memset(tiles, 0, sizeof(tiles));
    memset(squareData, 0, sizeof(squareData));
    memset(squareFirstThings, 0, sizeof(squareFirstThings));
    memset(&things, 0, sizeof(things));
    memset(weapons, 0, sizeof(weapons));
    memset(rawWeaponData, 0, sizeof(rawWeaponData));
    memset(rawThingData, 0, sizeof(rawThingData));
    memset(thingCounts, 0, sizeof(thingCounts));

    squareData[0] = square_for_test(DUNGEON_ELEMENT_CORRIDOR, 0);
    existingThing = make_thing(THING_TYPE_WEAPON, 1);
    thrownThing = make_thing(THING_TYPE_WEAPON, 0);
    materializedThing = (unsigned short)(((1 & 0x03) << 14) | thrownThing);
    squareFirstThings[0] = existingThing;
    dungeon.header.mapCount = 1;
    dungeon.maps = maps;
    dungeon.tiles = tiles;
    dungeon.tilesLoaded = 1;
    maps[0].width = 1;
    maps[0].height = 1;
    tiles[0].squareData = squareData;
    tiles[0].squareCount = 1;

    weapons[0].type = 27; /* ReDMCSB C27_WEAPON_ARROW. */
    weapons[0].next = THING_NONE;
    weapons[1].type = 8;  /* ReDMCSB C08_WEAPON_DAGGER. */
    weapons[1].next = THING_ENDOFLIST;
    rawWeaponData[0] = (unsigned char)(THING_NONE & 0xFFu);
    rawWeaponData[1] = (unsigned char)((THING_NONE >> 8) & 0xFFu);
    rawWeaponData[2] = 27;
    rawWeaponData[4] = (unsigned char)(THING_ENDOFLIST & 0xFFu);
    rawWeaponData[5] = (unsigned char)((THING_ENDOFLIST >> 8) & 0xFFu);
    rawWeaponData[6] = 8;
    rawThingData[THING_TYPE_WEAPON] = rawWeaponData;
    thingCounts[THING_TYPE_WEAPON] = 2;

    things.loaded = 1;
    things.squareFirstThings = squareFirstThings;
    things.squareFirstThingCount = 1;
    things.weapons = weapons;
    things.weaponCount = 2;
    memcpy(things.rawThingData, rawThingData, sizeof(rawThingData));
    memcpy(things.thingCounts, thingCounts, sizeof(thingCounts));

    state.world.dungeon = &dungeon;
    state.world.things = &things;
    state.world.party.mapIndex = 0;
    state.world.partyMapIndex = 0;
    state.world.party.mapX = 0;
    state.world.party.mapY = 0;
    state.world.party.direction = 1;

    state.world.projectiles.count = 1;
    projectile = &state.world.projectiles.entries[0];
    memset(projectile, 0, sizeof(*projectile));
    projectile->slotIndex = 0;
    projectile->projectileCategory = PROJECTILE_CATEGORY_KINETIC;
    projectile->projectileSubtype = PROJECTILE_SUBTYPE_KINETIC_ARROW;
    projectile->ownerKind = PROJECTILE_OWNER_CHAMPION;
    projectile->ownerIndex = 0;
    projectile->mapIndex = 0;
    projectile->mapX = 0;
    projectile->mapY = 0;
    projectile->cell = 1;
    projectile->direction = 1;
    projectile->kineticEnergy = 12;
    projectile->attack = 5;
    projectile->stepEnergy = 10;
    projectile->firstMoveGraceFlag = 0;
    projectile->launchedAtTick = 99;
    projectile->scheduledAtTick = 100;
    projectile->reserved1 = thrownThing;
    projectile->reserved3 = 1;

    M11_GameView_AdvanceProjectilesOnce(&state);

    /* ReDMCSB PROJEXPL.C F0215 lines 248-259 delegates the
     * Projectile.Slot move to F0163 thing-list linking. Existing source-square
     * chains keep their head and append the thrown object at the tail. */
    ASSERT_EQ(M11_GameView_GetProjectileCount(&state), 0,
              "thrown dagger wall impact despawns projectile for tail append");
    ASSERT_EQ(squareFirstThings[0], existingThing,
              "existing source-square chain keeps its head");
    ASSERT_EQ(weapons[1].next, materializedThing,
              "decoded existing source-square tail points at thrown dagger");
    ASSERT_EQ(rawWeaponData[4] | (rawWeaponData[5] << 8), materializedThing,
              "raw existing source-square tail points at thrown dagger");
    ASSERT_EQ(weapons[0].next, THING_ENDOFLIST,
              "decoded thrown dagger next is cleared after materialization");
    ASSERT_EQ(rawWeaponData[0] | (rawWeaponData[1] << 8), THING_ENDOFLIST,
              "raw thrown dagger next is cleared after materialization");
}

static void test_leader_hand_throw_uses_f0328_temporary_action_hand(int difficulty) {
    static M11_GameViewState state;
    struct DungeonDatState_Compat dungeon;
    struct DungeonMapDesc_Compat maps[1];
    struct DungeonThings_Compat things;
    struct DungeonWeapon_Compat weapons[1];
    unsigned char rawWeapon[4];
    unsigned short thrownThing;
    unsigned short actionHandThing;
    uint32_t tickBefore;

    seed_state(&state, 100, 100);
    memset(&dungeon, 0, sizeof(dungeon));
    memset(maps, 0, sizeof(maps));
    if (difficulty > 0) {
        /* CHAMPION.C F0304:870: map zero has nonzero difficulty.
         * Header-only RAM fixture isolates the multiplier from media IO. */
        dungeon.header.mapCount = 1;
        dungeon.maps = maps;
        maps[0].difficulty = difficulty;
        state.world.dungeon = &dungeon;
    }
    memset(&things, 0, sizeof(things));
    memset(weapons, 0, sizeof(weapons));
    memset(rawWeapon, 0, sizeof(rawWeapon));
    weapons[0].type = 8; /* Dagger: weight 5, class 2, kinetic 19. */
    things.loaded = 1;
    things.weapons = weapons;
    things.weaponCount = 1;
    things.rawThingData[THING_TYPE_WEAPON] = rawWeapon;
    things.thingCounts[THING_TYPE_WEAPON] = 1;
    rawWeapon[2] = 8;
    state.world.things = &things;
    state.world.lifecycle.lastCreatureAttackTime = 50;
    state.world.party.direction = 1;
    state.world.party.champions[0].cell = 0;
    state.world.party.champions[0].attributes[CHAMPION_ATTR_STRENGTH] = 40;
    state.world.party.champions[0].maxLoad = 420;
    (void)F0730_COMBAT_RngInit_Compat(&state.world.masterRng, 1u);
    thrownThing = make_thing(THING_TYPE_WEAPON, 0);
    actionHandThing = make_thing(THING_TYPE_JUNK, 0);
    state.world.party.champions[0].inventory[CHAMPION_SLOT_ACTION_HAND] =
        actionHandThing;
    ASSERT_EQ(M11_GameView_SetV1LeaderHandObject(&state, thrownThing), 1,
              "leader hand accepts throw object");
    tickBefore = state.world.gameTick;

    /* ReDMCSB viewport origin is x=0,y=33.  Local x=120 selects the
     * right-side F0329/F0328 throw route; local y=20 is the upper
     * C080 throw zone from CLIKVIEW.C F0375. */
    ASSERT_EQ(M11_GameView_HandlePointer(&state, 120, 53, 1),
              M11_GAME_INPUT_REDRAW,
              "leader-hand C080 click throws through F0329/F0328");
    ASSERT_EQ(M11_GameView_GetProjectileCount(&state), 1,
              "leader-hand throw creates one live projectile");
    ASSERT_EQ(M11_GameView_GetV1LeaderHandThing(&state), THING_NONE,
              "accepted leader-hand throw clears leader hand");
    ASSERT_EQ(state.world.party.champions[0]
                  .inventory[CHAMPION_SLOT_ACTION_HAND],
              actionHandThing,
              "leader-hand throw restores existing action-hand object");
    ASSERT_EQ(state.world.party.champions[0].stamina.current, 98,
              "leader-hand throw spends F0305 object-weight stamina");
    ASSERT_EQ(state.world.lifecycle.champions[0]
                  .skills20[LIFECYCLE_SKILL_THROW].experience,
              ((8 + 4 + (19 >> 2)) >> 1) * (difficulty ? difficulty : 1),
              "leader-hand dagger XP halves before actual map difficulty multiplier");
    ASSERT_EQ(state.world.projectiles.entries[0].cell, 2,
              "leader-hand throw uses explicit right-side launch cell");
    ASSERT_EQ(state.world.projectiles.entries[0].direction, 1,
              "leader-hand throw keeps projectile direction at party direction");
    ASSERT_EQ(state.world.projectiles.entries[0].kineticEnergy, 75,
              "leader-hand throw passes F0328 kinetic energy to projectile create");
    ASSERT_EQ(state.world.projectiles.entries[0].attack, 40,
              "leader-hand throw passes F0328 bounded attack to projectile create");
    ASSERT_EQ(state.world.projectiles.entries[0].stepEnergy, 10,
              "leader-hand throw passes F0328 step energy to projectile create");
    ASSERT_EQ(state.world.projectiles.entries[0].reserved1, thrownThing,
              "leader-hand throw preserves Thing identity on projectile");
    ASSERT_EQ(state.world.gameTick, tickBefore + 1u,
              "leader-hand throw consumes the PC34 stop-wait source tick");
    ASSERT_EQ(state.world.projectileDisabledMovementTicks, 3,
              "leader-hand throw ages F0328 movement-disable ticks on the consumed source tick");
    ASSERT_EQ(state.world.lastProjectileDisabledMovementDirection, 1,
              "leader-hand throw records source movement-disable direction");
    ASSERT_EQ(state.audioState.lastSoundIndex, DM1_SND_COMBAT,
              "leader-hand throw requests the F0328 M563 combat sound");
    ASSERT_EQ(state.actionDisabledTicks[0], 3,
              "leader-hand throw ages the F0328/F0330 action disable on the consumed source tick");
    ASSERT_EQ(state.actionDisabledIndex[0], 0xFF,
              "leader-hand throw has no F0407 action index override");
    ASSERT_EQ(state.actionEnableSlotOrdinal[0], 0,
              "leader-hand throw keeps F0330's zero enable-action slot ordinal");
}

static void test_native_wounded_throw_strength(void) {
    static M11_GameViewState state;
    struct DungeonDatState_Compat dungeon;
    struct DungeonMapDesc_Compat maps[1];
    struct DungeonThings_Compat things;
    struct DungeonWeapon_Compat weapons[1];
    unsigned char rawWeapon[4];
    unsigned short thrownThing;
    unsigned short actionHandThing;
    uint32_t tickBefore;

    seed_state(&state, 100, 100);
    memset(&dungeon, 0, sizeof(dungeon));
    memset(maps, 0, sizeof(maps));
    int difficulty = 0;
    if (difficulty > 0) {
        /* CHAMPION.C F0304:870: map zero has nonzero difficulty.
         * Header-only RAM fixture isolates the multiplier from media IO. */
        dungeon.header.mapCount = 1;
        dungeon.maps = maps;
        maps[0].difficulty = difficulty;
        state.world.dungeon = &dungeon;
    }
    memset(&things, 0, sizeof(things));
    memset(weapons, 0, sizeof(weapons));
    memset(rawWeapon, 0, sizeof(rawWeapon));
    weapons[0].type = 8; /* Dagger: weight 5, class 2, kinetic 19. */
    things.loaded = 1;
    things.weapons = weapons;
    things.weaponCount = 1;
    things.rawThingData[THING_TYPE_WEAPON] = rawWeapon;
    things.thingCounts[THING_TYPE_WEAPON] = 1;
    rawWeapon[2] = 8;
    state.world.things = &things;
    state.world.lifecycle.lastCreatureAttackTime = 50;
    state.world.party.direction = 1;
    state.world.party.champions[0].cell = 0;
    state.world.party.champions[0].attributes[CHAMPION_ATTR_STRENGTH] = 40;
    state.world.party.champions[0].wounds = DM1_WOUND_ACTION_HAND;
    state.world.party.champions[0].maxLoad = 420;
    (void)F0730_COMBAT_RngInit_Compat(&state.world.masterRng, 1u);
    thrownThing = make_thing(THING_TYPE_WEAPON, 0);
    actionHandThing = make_thing(THING_TYPE_JUNK, 0);
    state.world.party.champions[0].inventory[CHAMPION_SLOT_ACTION_HAND] =
        actionHandThing;
    ASSERT_EQ(M11_GameView_SetV1LeaderHandObject(&state, thrownThing), 1,
              "leader hand accepts throw object");
    tickBefore = state.world.gameTick;

    /* ReDMCSB viewport origin is x=0,y=33.  Local x=120 selects the
     * right-side F0329/F0328 throw route; local y=20 is the upper
     * C080 throw zone from CLIKVIEW.C F0375. */
    ASSERT_EQ(M11_GameView_HandlePointer(&state, 120, 53, 1),
              M11_GAME_INPUT_REDRAW,
              "leader-hand C080 click throws through F0329/F0328");
    ASSERT_EQ(M11_GameView_GetProjectileCount(&state), 1,
              "leader-hand throw creates one live projectile");
    ASSERT_EQ(M11_GameView_GetV1LeaderHandThing(&state), THING_NONE,
              "accepted leader-hand throw clears leader hand");
    ASSERT_EQ(state.world.party.champions[0]
                  .inventory[CHAMPION_SLOT_ACTION_HAND],
              actionHandThing,
              "leader-hand throw restores existing action-hand object");
    ASSERT_EQ(state.world.party.champions[0].stamina.current, 98,
              "leader-hand throw spends F0305 object-weight stamina");
    ASSERT_EQ(state.world.lifecycle.champions[0]
                  .skills20[LIFECYCLE_SKILL_THROW].experience,
              ((8 + 4 + (19 >> 2)) >> 1) * (difficulty ? difficulty : 1),
              "leader-hand dagger XP halves before actual map difficulty multiplier");
    ASSERT_EQ(state.world.projectiles.entries[0].cell, 2,
              "leader-hand throw uses explicit right-side launch cell");
    ASSERT_EQ(state.world.projectiles.entries[0].direction, 1,
              "leader-hand throw keeps projectile direction at party direction");
    ASSERT_EQ(state.world.projectiles.entries[0].kineticEnergy, 56,
              "leader-hand throw passes F0328 kinetic energy to projectile create");
    ASSERT_EQ(state.world.projectiles.entries[0].attack, 40,
              "leader-hand throw passes F0328 bounded attack to projectile create");
    ASSERT_EQ(state.world.projectiles.entries[0].stepEnergy, 10,
              "leader-hand throw passes F0328 step energy to projectile create");
    ASSERT_EQ(state.world.projectiles.entries[0].reserved1, thrownThing,
              "leader-hand throw preserves Thing identity on projectile");
    ASSERT_EQ(state.world.gameTick, tickBefore + 1u,
              "leader-hand throw consumes the PC34 stop-wait source tick");
    ASSERT_EQ(state.world.projectileDisabledMovementTicks, 3,
              "leader-hand throw ages F0328 movement-disable ticks on the consumed source tick");
    ASSERT_EQ(state.world.lastProjectileDisabledMovementDirection, 1,
              "leader-hand throw records source movement-disable direction");
    ASSERT_EQ(state.audioState.lastSoundIndex, DM1_SND_COMBAT,
              "leader-hand throw requests the F0328 M563 combat sound");
    ASSERT_EQ(state.actionDisabledTicks[0], 3,
              "leader-hand throw ages the F0328/F0330 action disable on the consumed source tick");
    ASSERT_EQ(state.actionDisabledIndex[0], 0xFF,
              "leader-hand throw has no F0407 action index override");
    ASSERT_EQ(state.actionEnableSlotOrdinal[0], 0,
              "leader-hand throw keeps F0330's zero enable-action slot ordinal");
}

static void test_leader_hand_throw_full_projectile_list_accepts_f0328(void) {
    static M11_GameViewState state;
    struct DungeonThings_Compat things;
    struct DungeonWeapon_Compat weapons[1];
    unsigned char rawWeapon[4];
    unsigned short thrownThing;
    unsigned short actionHandThing;
    uint32_t tickBefore;

    seed_state(&state, 100, 100);
    memset(&things, 0, sizeof(things));
    memset(weapons, 0, sizeof(weapons));
    memset(rawWeapon, 0, sizeof(rawWeapon));
    weapons[0].type = 8; /* Dagger: weight 5, class 2, kinetic 19. */
    things.loaded = 1;
    things.weapons = weapons;
    things.weaponCount = 1;
    things.rawThingData[THING_TYPE_WEAPON] = rawWeapon;
    things.thingCounts[THING_TYPE_WEAPON] = 1;
    rawWeapon[2] = 8;
    state.world.things = &things;
    state.world.lifecycle.lastCreatureAttackTime = 50;
    state.world.party.direction = 1;
    state.world.party.champions[0].cell = 0;
    state.world.party.champions[0].attributes[CHAMPION_ATTR_STRENGTH] = 40;
    state.world.party.champions[0].maxLoad = 420;
    state.world.projectiles.count = PROJECTILE_LIST_CAPACITY;
    (void)F0730_COMBAT_RngInit_Compat(&state.world.masterRng, 1u);
    thrownThing = make_thing(THING_TYPE_WEAPON, 0);
    actionHandThing = make_thing(THING_TYPE_JUNK, 0);
    state.world.party.champions[0].inventory[CHAMPION_SLOT_ACTION_HAND] =
        actionHandThing;
    ASSERT_EQ(M11_GameView_SetV1LeaderHandObject(&state, thrownThing), 1,
              "leader hand accepts full-list throw object");
    tickBefore = state.world.gameTick;

    ASSERT_EQ(M11_GameView_HandlePointer(&state, 120, 53, 1),
              M11_GAME_INPUT_REDRAW,
              "full-list leader-hand C080 click still accepts F0329/F0328");
    ASSERT_EQ(M11_GameView_GetProjectileCount(&state),
              PROJECTILE_LIST_CAPACITY,
              "full-list leader-hand throw does not allocate past PJE-05 cap");
    ASSERT_EQ(M11_GameView_GetV1LeaderHandThing(&state), THING_NONE,
              "accepted full-list leader-hand throw clears leader hand");
    ASSERT_EQ(state.world.party.champions[0]
                  .inventory[CHAMPION_SLOT_ACTION_HAND],
              actionHandThing,
              "full-list leader-hand throw restores existing action hand");
    ASSERT_EQ(state.world.party.champions[0].stamina.current, 98,
              "full-list leader-hand throw spends F0305 object-weight stamina");
    ASSERT_EQ(state.world.lifecycle.champions[0]
                  .skills20[LIFECYCLE_SKILL_THROW].experience,
              (8 + 4 + (19 >> 2)) >> 1,
              "full-list leader-hand dagger XP retains F0304 startup halve");
    ASSERT_EQ(state.world.gameTick, tickBefore + 1u,
              "full-list accepted leader-hand throw still consumes the PC34 stop-wait tick");
    ASSERT_EQ(state.world.projectileDisabledMovementTicks, 0,
              "dropped full-list leader-hand throw creates no movement lockout");
    ASSERT_EQ(state.audioState.lastSoundIndex, DM1_SND_COMBAT,
              "full-list leader-hand throw still requests F0328 M563 sound");
    ASSERT_EQ(state.actionDisabledTicks[0], 3,
              "full-list leader-hand throw ages F0328/F0330 disable on the consumed source tick");
    ASSERT_EQ(state.actionDisabledIndex[0], 0xFF,
              "full-list leader-hand throw has no F0407 action index override");
    ASSERT_EQ(state.actionEnableSlotOrdinal[0], 0,
              "full-list leader-hand throw keeps F0330's zero enable slot");
}

static void test_leader_hand_throw_waterskin_uses_f0140_charge_weight(void) {
    static M11_GameViewState state;
    struct DungeonThings_Compat things;
    struct DungeonJunk_Compat junks[1];
    unsigned char rawJunk[4];
    unsigned short thrownThing;

    seed_state(&state, 100, 100);
    memset(&things, 0, sizeof(things));
    memset(junks, 0, sizeof(junks));
    memset(rawJunk, 0, sizeof(rawJunk));
    junks[0].next = THING_ENDOFLIST;
    junks[0].type = 1; /* ReDMCSB C01_JUNK_WATERSKIN. */
    junks[0].chargeCount = 3;
    things.loaded = 1;
    things.junks = junks;
    things.junkCount = 1;
    things.rawThingData[THING_TYPE_JUNK] = rawJunk;
    things.thingCounts[THING_TYPE_JUNK] = 1;
    rawJunk[0] = (unsigned char)(THING_ENDOFLIST & 0xffu);
    rawJunk[1] = (unsigned char)(THING_ENDOFLIST >> 8);
    rawJunk[2] = 1;
    rawJunk[3] = 0xc0; /* C01 waterskin with raw ChargeCount 3. */
    state.world.things = &things;
    state.world.lifecycle.lastCreatureAttackTime = 50;
    state.world.party.direction = 1;
    state.world.party.champions[0].cell = 0;
    state.world.party.champions[0].attributes[CHAMPION_ATTR_STRENGTH] = 40;
    state.world.party.champions[0].maxLoad = 420;
    (void)F0730_COMBAT_RngInit_Compat(&state.world.masterRng, 1u);
    thrownThing = make_thing(THING_TYPE_JUNK, 0);
    ASSERT_EQ(M11_GameView_SetV1LeaderHandObject(&state, thrownThing), 1,
              "leader hand accepts waterskin throw object");

    ASSERT_EQ(M11_GameView_HandlePointer(&state, 120, 53, 1),
              M11_GAME_INPUT_REDRAW,
              "leader-hand waterskin click throws through F0329/F0328");
    ASSERT_EQ(M11_GameView_GetProjectileCount(&state), 1,
              "leader-hand waterskin throw creates one live projectile");
    ASSERT_EQ(state.world.party.champions[0].stamina.current, 96,
              "leader-hand waterskin throw spends F0305 from F0140 base+charge weight");
    ASSERT_EQ(state.world.projectiles.entries[0].kineticEnergy, 41,
              "leader-hand waterskin throw includes F0140 charge weight in F0312 strength");
    ASSERT_EQ(state.world.projectiles.entries[0].reserved1, thrownThing,
              "leader-hand waterskin throw preserves Thing identity on projectile");
}

static void test_leader_hand_throw_container_uses_f0140_recursive_weight(void) {
    static M11_GameViewState state;
    struct DungeonThings_Compat things;
    struct DungeonContainer_Compat containers[1];
    struct DungeonJunk_Compat junks[1];
    unsigned char rawContainer[8];
    unsigned char rawJunk[4];
    unsigned short chestThing;
    unsigned short waterskinThing;
    int staminaBefore;

    seed_state(&state, 100, 100);
    memset(&things, 0, sizeof(things));
    memset(containers, 0, sizeof(containers));
    memset(junks, 0, sizeof(junks));
    memset(rawContainer, 0, sizeof(rawContainer));
    memset(rawJunk, 0, sizeof(rawJunk));
    waterskinThing = make_thing(THING_TYPE_JUNK, 0);
    chestThing = make_thing(THING_TYPE_CONTAINER, 0);
    junks[0].next = THING_ENDOFLIST;
    junks[0].type = 1; /* ReDMCSB C01_JUNK_WATERSKIN. */
    junks[0].chargeCount = 3;
    containers[0].next = THING_ENDOFLIST;
    containers[0].slot = waterskinThing;
    things.loaded = 1;
    things.containers = containers;
    things.containerCount = 1;
    things.junks = junks;
    things.junkCount = 1;
    things.rawThingData[THING_TYPE_CONTAINER] = rawContainer;
    things.thingCounts[THING_TYPE_CONTAINER] = 1;
    things.rawThingData[THING_TYPE_JUNK] = rawJunk;
    things.thingCounts[THING_TYPE_JUNK] = 1;
    rawContainer[0] = (unsigned char)(THING_ENDOFLIST & 0xffu);
    rawContainer[1] = (unsigned char)(THING_ENDOFLIST >> 8);
    rawContainer[2] = (unsigned char)(waterskinThing & 0xffu);
    rawContainer[3] = (unsigned char)(waterskinThing >> 8);
    rawJunk[0] = (unsigned char)(THING_ENDOFLIST & 0xffu);
    rawJunk[1] = (unsigned char)(THING_ENDOFLIST >> 8);
    rawJunk[2] = 1;
    rawJunk[3] = 0xc0; /* C01 waterskin with raw ChargeCount 3. */
    state.world.things = &things;
    state.world.lifecycle.lastCreatureAttackTime = 50;
    state.world.party.direction = 1;
    state.world.party.champions[0].cell = 0;
    state.world.party.champions[0].attributes[CHAMPION_ATTR_STRENGTH] = 40;
    state.world.party.champions[0].maxLoad = 420;
    (void)F0730_COMBAT_RngInit_Compat(&state.world.masterRng, 1u);
    ASSERT_EQ(M11_GameView_SetV1LeaderHandObject(&state, chestThing), 1,
              "leader hand accepts container throw object");

    ASSERT_EQ(M11_GameView_HandlePointer(&state, 120, 53, 1),
              M11_GAME_INPUT_REDRAW,
              "leader-hand container click throws through F0329/F0328");
    ASSERT_EQ(M11_GameView_GetProjectileCount(&state), 1,
              "leader-hand container throw creates one live projectile");
    ASSERT_EQ(state.world.party.champions[0].stamina.current, 77,
              "leader-hand container throw spends F0305 from recursive F0140 weight");
    ASSERT_EQ(state.world.projectiles.entries[0].kineticEnergy, 9,
              "leader-hand container throw includes recursive F0140 weight in F0312 strength");
    ASSERT_EQ(state.world.projectiles.entries[0].reserved1, chestThing,
              "leader-hand container throw preserves Thing identity on projectile");

    /* F0140 reaches F0159 only through the raw CONTAINER.Slot chain.  Keep
     * the decoded container intact and corrupt only that source chain: M11
     * must not fall back to the decoded Slot or spend action state. */
    ASSERT_EQ(M11_GameView_SetV1LeaderHandObject(&state, chestThing), 1,
              "leader hand accepts a second source container fixture");
    rawContainer[2] = (unsigned char)(chestThing & 0xffu);
    rawContainer[3] = (unsigned char)(chestThing >> 8);
    staminaBefore = state.world.party.champions[0].stamina.current;
    ASSERT_EQ(M11_GameView_HandlePointer(&state, 120, 53, 1),
              M11_GAME_INPUT_IGNORED,
              "leader-hand cyclic source container rejects its action click");
    ASSERT_EQ(M11_GameView_GetProjectileCount(&state), 1,
              "F0140 rejects cyclic raw F0159 chain before F0328 materialization");
    ASSERT_EQ(state.world.party.champions[0].stamina.current, staminaBefore,
              "rejected raw container leaves F0305 stamina untouched");
    ASSERT_EQ(M11_GameView_GetV1LeaderHandThing(&state), chestThing,
              "rejected raw container leaves leader-hand Thing ownership intact");
}

static void test_block_action_disables_champion_for_source_ticks(void) {
    static M11_GameViewState state;
    DM1_ActionXpRoute route;
    int expectedActionXp;
    int expectedStaminaCost;
    int i;
    seed_state(&state, 30, 1);

    ASSERT_EQ(dm1_v1_action_xp_route(DM1_ACTION_BLOCK, &route), 1,
              "BLOCK has a source G0496/G0497 route");
    if (!route.valid) return;
    state.world.lifecycle.lastCreatureAttackTime = state.world.gameTick;
    /* Tick 1: F0304 unsigned stale halve applies; recent bonus does not. */
    expectedActionXp = route.experienceGain >> 1;
    expectedStaminaCost =
        dm1_v1_graphic560_action_stamina_get_pc34(DM1_ACTION_BLOCK);

    ASSERT_EQ(M11_GameView_TriggerNonMeleeActionByIndex(
                  &state, 0, DM1_ACTION_BLOCK),
              1,
              "direct BLOCK returns F0407 ActionPerformed true");
    ASSERT_EQ(state.world.party.champions[0].stamina.current,
              30 - expectedStaminaCost,
              "BLOCK spends source G0494 action stamina before F0325 tail");
    ASSERT_EQ(state.actionDisabledTicks[0], 5,
              "BLOCK C11=T+6; accepted command exposes input T+1");
    ASSERT_EQ(state.actionDisabledIndex[0], 1,
              "BLOCK records disabled action index");
    ASSERT_EQ(state.world.party.champions[0].actionDefense, 36,
              "BLOCK applies G0495 action defense modifier");
    ASSERT_EQ(state.world.party.champions[0].actionIndex, 1,
              "BLOCK stores champion action index while disabled");
    ASSERT_EQ(route.skillIndex, LIFECYCLE_SKILL_PARRY,
              "BLOCK routes source G0496 XP to Parry");
    ASSERT_EQ(route.baseSkillIndex, LIFECYCLE_SKILL_FIGHTER,
              "BLOCK Parry XP propagates to Fighter base skill");
    ASSERT_EQ(state.world.lifecycle.champions[0]
                  .skills20[LIFECYCLE_SKILL_PARRY].experience,
              expectedActionXp,
              "direct BLOCK awards F0407 G0497 XP to Parry through F0304");
    ASSERT_EQ(state.world.lifecycle.champions[0]
                  .skills20[LIFECYCLE_SKILL_FIGHTER].experience,
              expectedActionXp,
              "direct BLOCK propagates F0407 G0497 XP to Fighter through F0304");
    ASSERT_EQ(M11_GameView_SetActingChampion(&state, 0), 0,
              "disabled champion cannot reopen action menu");
    ASSERT_EQ(M11_GameView_TriggerNonMeleeActionByIndex(&state, 0, 1), 0,
              "direct non-melee helper respects action-disabled gate");
    ASSERT_EQ(state.world.party.champions[0].actionDefense, 36,
              "rejected disabled action does not stack action defense");

    for (i = 0; i < 5; ++i) {
        (void)M11_GameView_AdvanceIdleTick(&state);
    }
    ASSERT_EQ(state.actionDisabledTicks[0], 1,
              "action disable counts down on accepted idle ticks");
    ASSERT_EQ(M11_GameView_SetActingChampion(&state, 0), 0,
              "last disabled tick still blocks action menu");

    (void)M11_GameView_AdvanceIdleTick(&state);
    ASSERT_EQ(state.actionDisabledTicks[0], 0,
              "action disable clears after source tick budget");
    ASSERT_EQ(state.actionDisabledIndex[0], 255,
              "cleared action disable resets action index");
    ASSERT_EQ(state.world.party.champions[0].actionDefense, 0,
              "action enable removes G0495 action defense modifier");
    ASSERT_EQ(state.world.party.champions[0].actionIndex, 255,
              "action enable clears champion action index");
    ASSERT_EQ(M11_GameView_SetActingChampion(&state, 0), 1,
              "champion can reopen action menu after disable clears");
}

static void test_direct_parry_empty_front_uses_f0402_failure_tail(void) {
    static M11_GameViewState state;
    DM1_ActionXpRoute route;
    int expectedXp;

    seed_state(&state, 30, 3);
    state.world.lifecycle.lastCreatureAttackTime = state.world.gameTick;

    ASSERT_EQ(dm1_v1_action_xp_route(DM1_ACTION_PARRY, &route), 1,
              "PARRY has a source G0496/G0497 route");
    if (!route.valid) return;
    /* F0407 failed PARRY halves first, then F0304 halves at tick 3. */
    expectedXp = (route.experienceGain >> 1) >> 1;

    ASSERT_EQ(M11_GameView_TriggerNonMeleeActionByIndex(
                  &state, 0, DM1_ACTION_PARRY),
              0,
              "direct PARRY without a melee target returns F0402 failure");
    ASSERT_EQ(state.actionDisabledTicks[0],
              action_disabled_ticks_for_test(DM1_ACTION_PARRY) >> 1,
              "direct PARRY empty-front failure halves disabled ticks");
    ASSERT_EQ(state.actionDisabledIndex[0], DM1_ACTION_PARRY,
              "direct PARRY empty-front failure records PARRY as disabled action");
    ASSERT_EQ(state.world.party.champions[0].stamina.current, 29,
              "direct PARRY still spends F0407 common-tail stamina");
    ASSERT_EQ(state.world.lifecycle.champions[0]
                  .skills20[route.skillIndex].experience,
              expectedXp,
              "direct PARRY empty-front failure halves G0497 Parry XP");
    ASSERT_EQ(state.world.lifecycle.champions[0]
                  .skills20[route.baseSkillIndex].experience,
              expectedXp,
              "direct PARRY empty-front failure propagates halved XP");
}

static void test_freeze_life_common_branch_decrements_charges(void) {
    static M11_GameViewState state;
    struct DungeonThings_Compat things;
    struct DungeonWeapon_Compat weapons[1];

    seed_state(&state, 100, 31);
    memset(&things, 0, sizeof(things));
    memset(weapons, 0, sizeof(weapons));
    things.loaded = 1;
    things.weapons = weapons;
    things.weaponCount = 1;
    weapons[0].type = 1;
    weapons[0].chargeCount = 3;
    state.world.things = &things;
    state.world.party.champions[0].inventory[CHAMPION_SLOT_ACTION_HAND] =
        make_thing(THING_TYPE_WEAPON, 0);

    ASSERT_EQ(M11_GameView_TriggerNonMeleeActionByIndex(
                  &state, 0, DM1_ACTION_FREEZE_LIFE),
              1,
              "FREEZE LIFE common branch performs F0407 effect");
    ASSERT_EQ(weapons[0].chargeCount, 2,
              "FREEZE LIFE common branch decrements charges through F0405");
    ASSERT_EQ(state.world.freezeLifeTicks > 0, 1,
              "FREEZE LIFE leaves a live freeze-life tick budget");
}

static void test_freeze_life_blue_box_consumes_action_hand(void) {
    static M11_GameViewState state;
    struct DungeonThings_Compat things;
    struct DungeonJunk_Compat junks[1];
    unsigned char rawJunkData[4];

    seed_state(&state, 100, 32);
    memset(&things, 0, sizeof(things));
    memset(junks, 0, sizeof(junks));
    memset(rawJunkData, 0, sizeof(rawJunkData));
    things.loaded = 1;
    things.junks = junks;
    things.junkCount = 1;
    things.rawThingData[THING_TYPE_JUNK] = rawJunkData;
    things.thingCounts[THING_TYPE_JUNK] = 1;
    junks[0].type = 42;
    junks[0].chargeCount = 7;
    junks[0].next = THING_ENDOFLIST;
    rawJunkData[0] = 0xFEu;
    rawJunkData[1] = 0xFFu;
    rawJunkData[2] = 42u;
    state.world.things = &things;
    state.world.party.champions[0].inventory[CHAMPION_SLOT_ACTION_HAND] =
        make_thing(THING_TYPE_JUNK, 0);

    ASSERT_EQ(M11_GameView_TriggerNonMeleeActionByIndex(
                  &state, 0, DM1_ACTION_FREEZE_LIFE),
              1,
              "FREEZE LIFE blue magical box performs F0407 effect");
    ASSERT_EQ(state.world.party.champions[0]
                  .inventory[CHAMPION_SLOT_ACTION_HAND],
              THING_NONE,
              "FREEZE LIFE blue magical box removes action-hand object");
    ASSERT_EQ(junks[0].next, THING_NONE,
              "FREEZE LIFE blue magical box unlinks removed Thing");
    ASSERT_EQ(junks[0].chargeCount, 7,
              "FREEZE LIFE blue magical box is consumed without F0405 charges");
    ASSERT_EQ(state.world.freezeLifeTicks, 29,
              "FREEZE LIFE blue magical box adds 30 ticks before CMD_NONE");
    ASSERT_EQ(rawJunkData[0], 0xFFu,
              "FREEZE LIFE blue magical box raw next low byte is none");
    ASSERT_EQ(rawJunkData[1], 0xFFu,
              "FREEZE LIFE blue magical box raw next high byte is none");
}

static void test_freeze_life_green_box_consumes_action_hand_and_caps(void) {
    static M11_GameViewState state;
    struct DungeonThings_Compat things;
    struct DungeonJunk_Compat junks[1];
    unsigned char rawJunkData[4];

    seed_state(&state, 100, 34);
    memset(&things, 0, sizeof(things));
    memset(junks, 0, sizeof(junks));
    memset(rawJunkData, 0, sizeof(rawJunkData));
    things.loaded = 1;
    things.junks = junks;
    things.junkCount = 1;
    things.rawThingData[THING_TYPE_JUNK] = rawJunkData;
    things.thingCounts[THING_TYPE_JUNK] = 1;
    junks[0].type = 43;
    junks[0].chargeCount = 9;
    junks[0].next = THING_ENDOFLIST;
    rawJunkData[0] = 0xFEu;
    rawJunkData[1] = 0xFFu;
    rawJunkData[2] = 43u;
    state.world.things = &things;
    state.world.freezeLifeTicks = 100;
    state.world.magic.freezeLifeTicks = 100;
    state.world.party.champions[0].inventory[CHAMPION_SLOT_ACTION_HAND] =
        make_thing(THING_TYPE_JUNK, 0);

    ASSERT_EQ(M11_GameView_TriggerNonMeleeActionByIndex(
                  &state, 0, DM1_ACTION_FREEZE_LIFE),
              1,
              "FREEZE LIFE green magical box performs F0407 effect");
    ASSERT_EQ(state.world.party.champions[0]
                  .inventory[CHAMPION_SLOT_ACTION_HAND],
              THING_NONE,
              "FREEZE LIFE green magical box removes action-hand object");
    ASSERT_EQ(junks[0].next, THING_NONE,
              "FREEZE LIFE green magical box unlinks removed Thing");
    ASSERT_EQ(junks[0].chargeCount, 9,
              "FREEZE LIFE green magical box is consumed without F0405 charges");
    ASSERT_EQ(state.world.freezeLifeTicks, 199,
              "FREEZE LIFE green magical box caps at 200 before CMD_NONE");
    ASSERT_EQ(rawJunkData[0], 0xFFu,
              "FREEZE LIFE green magical box raw next low byte is none");
    ASSERT_EQ(rawJunkData[1], 0xFFu,
              "FREEZE LIFE green magical box raw next high byte is none");
}

static void test_light_decrements_action_hand_charges(void) {
    static M11_GameViewState state;
    struct DungeonThings_Compat things;
    struct DungeonWeapon_Compat weapons[1];
    unsigned char rawWeaponData[4];
    DM1_ActionXpRoute route;
    int i;
    int guard;
    int lightEventIndex = -1;
    int enableActionEventIndex = -1;

    seed_state(&state, 100, 33);
    memset(&things, 0, sizeof(things));
    memset(weapons, 0, sizeof(weapons));
    memset(rawWeaponData, 0, sizeof(rawWeaponData));
    things.loaded = 1;
    things.weapons = weapons;
    things.weaponCount = 1;
    things.rawThingData[THING_TYPE_WEAPON] = rawWeaponData;
    things.thingCounts[THING_TYPE_WEAPON] = 1;
    weapons[0].next = THING_ENDOFLIST;
    weapons[0].type = 1;
    weapons[0].chargeCount = 3;
    rawWeaponData[0] = (unsigned char)(THING_ENDOFLIST & 0xffu);
    rawWeaponData[1] = (unsigned char)(THING_ENDOFLIST >> 8);
    rawWeaponData[2] = weapons[0].type;
    rawWeaponData[3] = (unsigned char)(weapons[0].chargeCount << 2);
    state.world.things = &things;
    for (i = 0; i < CHAMPION_MAX_PARTY; ++i) {
        state.world.party.champions[i].inventory[CHAMPION_SLOT_ACTION_HAND] =
            THING_NONE;
        state.world.party.champions[i].inventory[CHAMPION_SLOT_HAND_LEFT] =
            THING_NONE;
    }
    state.world.party.champions[0].inventory[CHAMPION_SLOT_ACTION_HAND] =
        make_thing(THING_TYPE_WEAPON, 0);

    ASSERT_EQ(dm1_v1_action_xp_route(DM1_ACTION_LIGHT, &route), 1,
              "LIGHT has a source G0496/G0497 route");
    if (!route.valid) return;
    ASSERT_EQ(M11_GameView_TriggerNonMeleeActionByIndex(
                  &state, 0, DM1_ACTION_LIGHT),
              1,
              "LIGHT performs F0407 magical light effect");
    ASSERT_EQ(state.world.magic.magicalLightAmount, 12,
              "LIGHT adds Graphic562 power-2 light amount");
    ASSERT_EQ(M11_GameView_GetDungeonPaletteIndex(&state), 4,
              "LIGHT refreshes M11 dungeon palette through F0337");
    ASSERT_EQ(weapons[0].chargeCount, 2,
              "LIGHT decrements action-hand charges through F0405");
    for (i = 0; i < state.world.timeline.count; ++i) {
        if (state.world.timeline.events[i].kind ==
            TIMELINE_EVENT_MAGIC_LIGHT_DECAY) {
            lightEventIndex = i;
        } else if (state.world.timeline.events[i].kind ==
                   TIMELINE_EVENT_ENABLE_CHAMPION_ACTION) {
            enableActionEventIndex = i;
        }
    }
    ASSERT_EQ(lightEventIndex >= 0, 1,
              "LIGHT schedules F0404/C70 magical light decay");
    ASSERT_EQ(enableActionEventIndex >= 0, 1,
              "LIGHT retains the source G0491/F0330 action-enable receipt");
    if (lightEventIndex < 0) return;
    ASSERT_EQ(state.world.timeline.events[lightEventIndex].kind,
              TIMELINE_EVENT_MAGIC_LIGHT_DECAY,
              "LIGHT decay uses the M10 F0257 event kind");
    ASSERT_EQ((int)state.world.timeline.events[lightEventIndex].fireAtTick,
              2533,
              "LIGHT schedules first decay at GameTime + 2500");
    ASSERT_EQ(state.world.timeline.events[lightEventIndex].aux0, -2,
              "LIGHT stores negative light power for later removal");
    ASSERT_EQ(state.world.lifecycle.champions[0]
                  .skills20[route.skillIndex].experience,
              route.experienceGain,
              "direct LIGHT awards full F0407 G0497 XP to the action skill");
    ASSERT_EQ(state.world.lifecycle.champions[0]
                  .skills20[route.baseSkillIndex].experience,
              route.experienceGain,
              "direct LIGHT propagates full F0407 G0497 XP to the base skill");

    guard = 0;
    while (state.world.gameTick <= 2533U && guard++ < 2600) {
        (void)M11_GameView_AdvanceIdleTick(&state);
    }
    ASSERT_EQ(state.world.magic.magicalLightAmount, 5,
              "first LIGHT decay removes power-2 to power-1 delta");
    ASSERT_EQ(M11_GameView_GetDungeonPaletteIndex(&state), 4,
              "first LIGHT decay keeps the source F0337 dim palette");
    ASSERT_EQ(state.world.timeline.count, 1,
              "first LIGHT decay schedules weaker follow-up");
    ASSERT_EQ(state.world.timeline.events[0].kind,
              TIMELINE_EVENT_MAGIC_LIGHT_DECAY,
              "weaker LIGHT decay keeps F0257 event kind");
    ASSERT_EQ((int)state.world.timeline.events[0].fireAtTick, 2537,
              "weaker LIGHT decay fires four ticks later");
    ASSERT_EQ(state.world.timeline.events[0].aux0, -1,
              "weaker LIGHT decay stores negative power 1");

    guard = 0;
    while (state.world.gameTick <= 2537U && guard++ < 16) {
        (void)M11_GameView_AdvanceIdleTick(&state);
    }
    ASSERT_EQ(state.world.magic.magicalLightAmount, 0,
              "final LIGHT decay removes remaining power-1 light");
    ASSERT_EQ(M11_GameView_GetDungeonPaletteIndex(&state), 5,
              "final LIGHT decay returns the M11 dungeon palette to darkest");
    for (i = 0; i < state.world.timeline.count; ++i) {
        ASSERT_EQ(state.world.timeline.events[i].kind !=
                      TIMELINE_EVENT_MAGIC_LIGHT_DECAY,
                  1,
                  "final LIGHT decay leaves no light-decay follow-up");
    }
}

/* PANEL.C F0337:373-414. Four selection passes leave the original
 * first remaining charge in the fifth position. M11 must publish the
 * same row as the native runtime when it advances a tick. */
static void test_csb_f0337_partial_torch_order(void) {
    static M11_GameViewState state;
    static CSB_V1_BootProfile profile;
    static CSB_V1_DungeonData dungeon;
    static unsigned char raw[32];
    static const unsigned char charges[8] = {2,5,5,5,3,4,0,3};
    init_fixture_state(&state);
    memset(&profile, 0, sizeof(profile));
    memset(&dungeon, 0, sizeof(dungeon));
    memset(raw, 0, sizeof(raw));
    dungeon.raw_data = raw;
    dungeon.raw_size = sizeof(raw);
    dungeon.level_count = 1;
    dungeon.map_difficulty[0] = 1;
    dungeon.map_experience_multiplier[0] = 1;
    dungeon.thing_type_counts[THING_TYPE_WEAPON] = 8;
    dungeon.thing_data_bases[THING_TYPE_WEAPON] = 0;
    profile.runtime.dungeon_handle = &dungeon;
    profile.runtime.party_state_valid = 1;
    profile.runtime.party_state.ChampionCount = 4;
    for (int i = 0; i < 8; ++i) {
        uint16_t thing = (uint16_t)((THING_TYPE_WEAPON << 10) | i);
        uint16_t word = (uint16_t)(2u | ((unsigned)charges[i] << 10));
        int slot = (i & 1) ? CSB_V1_SLOT_READY_HAND : CSB_V1_SLOT_ACTION_HAND;
        raw[4*i+2] = (unsigned char)word;
        raw[4*i+3] = (unsigned char)(word >> 8);
        profile.runtime.party_state.Champions[i/2].Slots[slot] = thing;
    }
    state.sourceKind = M11_GAME_SOURCE_CSB_BOOT;
    state.csbBootProfile = &profile;
    ASSERT_EQ(M11_GameView_GetDungeonPaletteIndex(&state), 2,
              "F0337 uses first remaining fifth charge after four passes");
    state.csbBootProfile = NULL;
    M11_GameView_Shutdown(&state);
    g_fixture_audio_owner = NULL;
}

static void test_csb_bright_map_uses_source_f0337_palette_zero(void) {
    static M11_GameViewState state;

    init_fixture_state(&state);
    state.sourceKind = M11_GAME_SOURCE_CSB_BOOT;
    state.csbState.current_map_difficulty = 0;
    ASSERT_EQ(M11_GameView_GetDungeonPaletteIndex(&state), 0,
              "CSB MAP.C difficulty zero keeps ReDMCSB F0337 full-bright palette");

    state.csbState.current_map_difficulty = 4;
    ASSERT_EQ(M11_GameView_GetDungeonPaletteIndex(&state), 5,
              "CSB nonzero MAP.C difficulty does not claim the bright-map override");
    M11_GameView_Shutdown(&state);
    g_fixture_audio_owner = NULL;
}

static void test_heal_action_uses_hidden_heal_skill(void) {
    static M11_GameViewState state;

    seed_state(&state, 100, 39);
    state.world.party.champions[0].hp.current = 80;
    state.world.party.champions[0].hp.maximum = 100;
    state.world.party.champions[0].mana.current = 10;
    state.world.party.champions[0].mana.maximum = 20;
    state.world.lifecycle.champions[0]
        .skills20[DM1_SKILL_IDX_PRIEST].experience = 0;
    state.world.lifecycle.champions[0]
        .skills20[DM1_SKILL_IDX_HEAL].experience = 10000;
    state.world.lifecycle.lastCreatureAttackTime = state.world.gameTick;

    ASSERT_EQ(M11_GameView_GetSkillLevel(&state, 0, DM1_SKILL_IDX_PRIEST), 1,
              "fixture keeps base Priest skill low");
    ASSERT_EQ(M11_GameView_GetSkillLevel(&state, 0, DM1_SKILL_IDX_HEAL), 5,
              "fixture gives hidden Heal skill a distinct source level");
    ASSERT_EQ(M11_GameView_TriggerNonMeleeActionByIndex(
                  &state, 0, DM1_ACTION_HEAL),
              1,
              "HEAL action succeeds through F0407");
    ASSERT_EQ(state.world.party.champions[0].hp.current, 100,
              "F0407 HEAL uses hidden Heal skill capacity, not base Priest");
    ASSERT_EQ(state.world.party.champions[0].mana.current, 2,
              "F0407 HEAL spends two mana per source healing cycle");
    ASSERT_EQ(state.world.lifecycle.champions[0]
                  .skills20[DM1_SKILL_IDX_HEAL].experience,
              10000 + 2 * (2 + 2 * 4),
              "F0407 four HEAL cycles then F0304 recent-attack double XP");
    ASSERT_EQ(state.world.lifecycle.champions[0]
                  .skills20[DM1_SKILL_IDX_PRIEST].experience,
              2 * (2 + 2 * 4),
              "F0304 CHAMPION.C:883-894 doubles HEAL XP before Priest propagation");
}

static void test_heal_no_effect_still_runs_f0407_tail(void) {
    static M11_GameViewState state;
    DM1_ActionXpRoute route;

    seed_state(&state, 100, 60);
    state.world.party.champions[0].hp.current = 100;
    state.world.party.champions[0].hp.maximum = 100;
    state.world.party.champions[0].mana.current = 10;
    state.world.party.champions[0].mana.maximum = 20;
    state.world.lifecycle.champions[0]
        .skills20[DM1_SKILL_IDX_HEAL].experience = 10000;
    state.world.lifecycle.lastCreatureAttackTime = state.world.gameTick;

    ASSERT_EQ(dm1_v1_action_xp_route(DM1_ACTION_HEAL, &route), 1,
              "HEAL has a source G0496/G0497 route");
    ASSERT_EQ(route.experienceGain, 5,
              "PC34 EN/I34E G0497 keeps no-effect HEAL table XP");
    ASSERT_EQ(M11_GameView_TriggerNonMeleeActionByIndex(
                  &state, 0, DM1_ACTION_HEAL),
              1,
              "no-effect HEAL still returns F0407 ActionPerformed true");
    ASSERT_EQ(state.world.party.champions[0].hp.current, 100,
              "no-effect HEAL leaves full health unchanged");
    ASSERT_EQ(state.world.party.champions[0].mana.current, 10,
              "no-effect HEAL does not enter the mana-spending heal loop");
    ASSERT_EQ(state.actionDisabledTicks[0],
              action_disabled_ticks_for_test(DM1_ACTION_HEAL) - 1,
              "performed HEAL ends once even at full health: remaining D-1");
    ASSERT_EQ(state.world.lifecycle.champions[0]
                  .skills20[DM1_SKILL_IDX_HEAL].experience,
              10000 + 2 * route.experienceGain,
              "no-effect HEAL receives F0304 recent-attack bonus on G0497 XP");
    ASSERT_EQ(state.world.lifecycle.champions[0]
                  .skills20[DM1_SKILL_IDX_PRIEST].experience,
              2 * route.experienceGain,
              "no-effect HEAL propagates recent-attack-scaled XP to Priest");
}

static void test_window_action_schedules_thieves_eye_and_decrements_charges(void) {
    static M11_GameViewState state;
    struct DungeonThings_Compat things;
    struct DungeonWeapon_Compat weapons[1];
    DM1_ActionXpRoute route;
    uint32_t initialTick;
    uint32_t expiryTick = 0;
    int skillLevel;
    int expiryIndex = -1;
    int i;
    int guard;

    seed_state(&state, 100, 45);
    memset(&things, 0, sizeof(things));
    memset(weapons, 0, sizeof(weapons));
    things.loaded = 1;
    things.weapons = weapons;
    things.weaponCount = 1;
    weapons[0].type = 1;
    weapons[0].chargeCount = 3;
    state.world.things = &things;
    state.world.party.mapIndex = 2;
    state.world.party.mapX = 4;
    state.world.party.mapY = 5;
    state.world.party.champions[0].inventory[CHAMPION_SLOT_ACTION_HAND] =
        make_thing(THING_TYPE_WEAPON, 0);
    state.world.lifecycle.champions[0]
        .skills20[DM1_SKILL_IDX_EARTH].experience = 10000;
    state.world.lifecycle.lastCreatureAttackTime = state.world.gameTick;
    initialTick = state.world.gameTick;
    skillLevel = M11_GameView_GetSkillLevel(&state, 0, DM1_SKILL_IDX_EARTH);

    ASSERT_EQ(skillLevel, 5,
              "fixture gives WINDOW/Earth skill a distinct source level");
    ASSERT_EQ(dm1_v1_action_xp_route(DM1_ACTION_WINDOW, &route), 1,
              "WINDOW has a source G0496/G0497 route");
    if (!route.valid) return;
    ASSERT_EQ(M11_GameView_TriggerNonMeleeActionByIndex(
                  &state, 0, DM1_ACTION_WINDOW),
              1,
              "WINDOW performs F0407 Thieves Eye effect");
    ASSERT_EQ(weapons[0].chargeCount, 2,
              "WINDOW decrements action-hand charges through F0405");
    ASSERT_EQ(state.world.lifecycle.status.thievesEyeCount, 1,
              "WINDOW increments the party C73 Thieves Eye counter");
    ASSERT_EQ(state.world.lifecycle.champions[0]
                  .skills20[route.skillIndex].experience,
              10000 + 2 * route.experienceGain,
              "WINDOW receives F0304 CHAMPION.C:883 recent-attack bonus");
    ASSERT_EQ(state.world.lifecycle.champions[0]
                  .skills20[route.baseSkillIndex].experience,
              2 * route.experienceGain,
              "WINDOW propagates recent-attack-scaled XP to Wizard");
    for (i = 0; i < state.world.timeline.count; ++i) {
        if (state.world.timeline.events[i].kind == TIMELINE_EVENT_STATUS_TIMEOUT &&
            state.world.timeline.events[i].aux0 == LIFECYCLE_STATUS_THIEVES_EYE) {
            expiryIndex = i;
            break;
        }
    }
    ASSERT_EQ(expiryIndex >= 0, 1,
              "WINDOW schedules C73 Thieves Eye expiry event");
    if (expiryIndex >= 0) {
        expiryTick = state.world.timeline.events[expiryIndex].fireAtTick;
        ASSERT_EQ(expiryTick >= initialTick + 5U, 1,
                  "WINDOW expiry has source minimum duration");
        ASSERT_EQ(expiryTick <= initialTick + (uint32_t)(skillLevel + 12), 1,
                  "WINDOW expiry is bounded by random(skill + 8) + 5");
        ASSERT_EQ(state.world.timeline.events[expiryIndex].mapIndex, 2,
                  "WINDOW stores current party map index on C73 event");
        ASSERT_EQ(state.world.timeline.events[expiryIndex].mapX, 4,
                  "WINDOW stores current party X on C73 event");
        ASSERT_EQ(state.world.timeline.events[expiryIndex].mapY, 5,
                  "WINDOW stores current party Y on C73 event");
        ASSERT_EQ(state.world.timeline.events[expiryIndex].cell, -1,
                  "WINDOW C73 event is party-scoped");
    }

    guard = 0;
    while (expiryTick > 0 && state.world.gameTick <= expiryTick && guard++ < 64) {
        (void)M11_GameView_AdvanceIdleTick(&state);
    }
    ASSERT_EQ(state.world.lifecycle.status.thievesEyeCount, 0,
              "C73 expiry decrements the Thieves Eye counter");
    for (i = 0; i < state.world.timeline.count; ++i) {
        ASSERT_EQ(!(state.world.timeline.events[i].kind ==
                        TIMELINE_EVENT_STATUS_TIMEOUT &&
                    state.world.timeline.events[i].aux0 ==
                        LIFECYCLE_STATUS_THIEVES_EYE),
                  1,
                  "C73 expiry leaves no Thieves Eye follow-up");
    }
}

static void test_spit_action_launches_f0327_fireball_and_decrements_charges(void) {
    static M11_GameViewState state;
    struct DungeonThings_Compat things;
    struct DungeonWeapon_Compat weapons[1];
    int i;
    int projectileMoveEventIndex = -1;
    int enableActionEventIndex = -1;

    seed_state(&state, 100, 47);
    memset(&things, 0, sizeof(things));
    memset(weapons, 0, sizeof(weapons));
    things.loaded = 1;
    things.weapons = weapons;
    things.weaponCount = 1;
    weapons[0].type = 1;
    weapons[0].chargeCount = 3;
    state.world.things = &things;
    state.world.party.champions[0].inventory[CHAMPION_SLOT_ACTION_HAND] =
        make_thing(THING_TYPE_WEAPON, 0);
    state.world.party.champions[0].mana.current = 9;
    state.world.party.champions[0].mana.maximum = 64;
    state.world.party.direction = 1;
    state.world.party.champions[0].cell = 2;
    state.world.party.champions[0].direction = 3;
    state.world.lifecycle.champions[0]
        .skills20[DM1_SKILL_IDX_FIRE].experience = 10000;
    state.world.lifecycle.lastCreatureAttackTime = state.world.gameTick;

    ASSERT_EQ(M11_GameView_GetSkillLevel(&state, 0, DM1_SKILL_IDX_FIRE), 5,
              "fixture gives SPIT/Fire skill a distinct source level");
    ASSERT_EQ(M11_GameView_TriggerNonMeleeActionByIndex(
                  &state, 0, DM1_ACTION_SPIT),
              1,
              "SPIT performs F0407/F0327 projectile route");
    ASSERT_EQ(state.world.party.champions[0].mana.current, 7,
              "SPIT spends 7 - min(6, Fire skill) mana");
    ASSERT_EQ(weapons[0].chargeCount, 2,
              "SPIT decrements action-hand charges through F0405");
    ASSERT_EQ(state.world.party.champions[0].direction, 1,
              "SPIT mirrors F0406 champion direction to party direction");
    ASSERT_EQ(state.world.projectiles.count, 1,
              "SPIT creates one projectile");
    ASSERT_EQ(state.world.projectiles.entries[0].projectileCategory,
              PROJECTILE_CATEGORY_MAGICAL,
              "SPIT projectile is magical");
    ASSERT_EQ(state.world.projectiles.entries[0].projectileSubtype,
              PROJECTILE_SUBTYPE_FIREBALL,
              "SPIT projectile uses source fireball explosion thing");
    ASSERT_EQ(state.world.projectiles.entries[0].kineticEnergy, 250,
              "SPIT uses F0407 kinetic energy 250");
    ASSERT_EQ(state.world.projectiles.entries[0].attack, 90,
              "SPIT uses F0327 fixed projectile attack 90");
    ASSERT_EQ(state.world.projectiles.entries[0].stepEnergy, 2,
              "SPIT uses F0327 step energy from maximum mana");
    ASSERT_EQ(state.world.projectiles.entries[0].cell, 2,
              "SPIT launch cell follows F0326 champion Cell formula");
    ASSERT_EQ(state.world.projectiles.entries[0].direction, 1,
              "SPIT launch direction follows party/champion direction");
    ASSERT_EQ(state.world.projectiles.entries[0].firstMoveGraceFlag, 1,
              "SPIT schedules first-move grace like F0212 projectile create");
    for (i = 0; i < state.world.timeline.count; ++i) {
        if (state.world.timeline.events[i].kind ==
            TIMELINE_EVENT_PROJECTILE_MOVE) {
            projectileMoveEventIndex = i;
        } else if (state.world.timeline.events[i].kind ==
                   TIMELINE_EVENT_ENABLE_CHAMPION_ACTION) {
            enableActionEventIndex = i;
        }
    }
    ASSERT_EQ(projectileMoveEventIndex >= 0, 1,
              "SPIT schedules one F0212/C49 projectile movement event");
    ASSERT_EQ(enableActionEventIndex >= 0, 1,
              "SPIT retains its source G0491/F0330 C11 action receipt");
    if (projectileMoveEventIndex < 0) return;
    ASSERT_EQ(state.world.timeline.events[projectileMoveEventIndex].kind,
              TIMELINE_EVENT_PROJECTILE_MOVE,
              "SPIT first event is projectile movement");
}

static void test_spit_low_mana_scales_kinetic_energy_before_f0327(void) {
    static M11_GameViewState state;
    struct DungeonThings_Compat things;
    struct DungeonWeapon_Compat weapons[1];
    int fireSkillLevel;
    int requiredMana;
    int expectedKineticEnergy;

    seed_state(&state, 100, 59);
    memset(&things, 0, sizeof(things));
    memset(weapons, 0, sizeof(weapons));
    things.loaded = 1;
    things.weapons = weapons;
    things.weaponCount = 1;
    weapons[0].type = 1;
    weapons[0].chargeCount = 2;
    state.world.things = &things;
    state.world.party.champions[0].inventory[CHAMPION_SLOT_ACTION_HAND] =
        make_thing(THING_TYPE_WEAPON, 0);
    state.world.party.champions[0].mana.current = 3;
    state.world.party.champions[0].mana.maximum = 64;
    state.world.party.direction = 1;
    state.world.party.champions[0].cell = 2;
    state.world.party.champions[0].direction = 3;
    state.world.lifecycle.lastCreatureAttackTime = state.world.gameTick;
    fireSkillLevel = M11_GameView_GetSkillLevel(&state, 0, DM1_SKILL_IDX_FIRE);
    if (fireSkillLevel < 0) fireSkillLevel = 0;
    requiredMana = 7 - (fireSkillLevel > 6 ? 6 : fireSkillLevel);
    if (requiredMana < 1) requiredMana = 1;
    expectedKineticEnergy = 3 * 250 / requiredMana;
    if (expectedKineticEnergy < 2) expectedKineticEnergy = 2;

    ASSERT_EQ(requiredMana > 3, 1,
              "fixture forces the SPIT CurrentMana < RequiredMana branch");
    ASSERT_EQ(M11_GameView_TriggerNonMeleeActionByIndex(
                  &state, 0, DM1_ACTION_SPIT),
              1,
              "low-mana SPIT still performs F0407/F0327 projectile route");
    ASSERT_EQ(state.world.party.champions[0].mana.current, 0,
              "low-mana SPIT spends all available mana");
    ASSERT_EQ(weapons[0].chargeCount, 1,
              "low-mana SPIT decrements action-hand charges through F0405");
    ASSERT_EQ(state.world.party.champions[0].direction, 1,
              "low-mana SPIT still mirrors F0406 direction");
    ASSERT_EQ(state.world.projectiles.count, 1,
              "low-mana SPIT creates one projectile");
    ASSERT_EQ(state.world.projectiles.entries[0].projectileCategory,
              PROJECTILE_CATEGORY_MAGICAL,
              "low-mana SPIT creates a magical projectile");
    ASSERT_EQ(state.world.projectiles.entries[0].projectileSubtype,
              PROJECTILE_SUBTYPE_FIREBALL,
              "low-mana SPIT keeps source fireball projectile subtype");
    ASSERT_EQ(state.world.projectiles.entries[0].kineticEnergy,
              expectedKineticEnergy,
              "F0407 scales SPIT kinetic energy as currentMana * 250 / requiredMana");
    ASSERT_EQ(state.world.projectiles.entries[0].attack, 90,
              "low-mana SPIT still uses F0327 fixed attack 90");
    ASSERT_EQ(state.world.projectiles.entries[0].stepEnergy, 2,
              "low-mana SPIT still uses F0327 step energy from maximum mana");
    ASSERT_EQ(state.world.projectiles.entries[0].cell, 2,
              "low-mana SPIT launch cell follows champion Cell formula");
    ASSERT_EQ(state.world.projectiles.entries[0].direction, 1,
              "low-mana SPIT launch direction follows party direction");
}

static void test_fireball_action_uses_f0327_and_decrements_charges(void) {
    static M11_GameViewState state;
    struct DungeonThings_Compat things;
    struct DungeonWeapon_Compat weapons[1];

    seed_state(&state, 100, 49);
    memset(&things, 0, sizeof(things));
    memset(weapons, 0, sizeof(weapons));
    things.loaded = 1;
    things.weapons = weapons;
    things.weaponCount = 1;
    weapons[0].type = 1;
    weapons[0].chargeCount = 2;
    state.world.things = &things;
    state.world.party.champions[0].inventory[CHAMPION_SLOT_ACTION_HAND] =
        make_thing(THING_TYPE_WEAPON, 0);
    state.world.party.champions[0].mana.current = 9;
    state.world.party.champions[0].mana.maximum = 64;
    state.world.party.direction = 1;
    state.world.party.champions[0].cell = 2;
    state.world.party.champions[0].direction = 3;
    state.world.lifecycle.champions[0]
        .skills20[DM1_SKILL_IDX_FIRE].experience = 10000;
    state.world.lifecycle.lastCreatureAttackTime = state.world.gameTick;

    ASSERT_EQ(M11_GameView_TriggerNonMeleeActionByIndex(
                  &state, 0, DM1_ACTION_FIREBALL),
              1,
              "FIREBALL action performs F0407/F0327 projectile route");
    ASSERT_EQ(state.world.party.champions[0].mana.current, 7,
              "FIREBALL spends 7 - min(6, Fire skill) mana");
    ASSERT_EQ(weapons[0].chargeCount, 1,
              "FIREBALL decrements action-hand charges through F0405");
    ASSERT_EQ(state.world.party.champions[0].direction, 1,
              "FIREBALL mirrors F0406 champion direction to party direction");
    ASSERT_EQ(state.world.projectiles.count, 1,
              "FIREBALL creates one projectile");
    ASSERT_EQ(state.world.projectiles.entries[0].projectileSubtype,
              PROJECTILE_SUBTYPE_FIREBALL,
              "FIREBALL uses source fireball projectile subtype");
    ASSERT_EQ(state.world.projectiles.entries[0].kineticEnergy, 150,
              "FIREBALL uses F0407 kinetic energy 150");
    ASSERT_EQ(state.world.projectiles.entries[0].attack, 90,
              "FIREBALL uses F0327 fixed projectile attack 90");
    ASSERT_EQ(state.world.projectiles.entries[0].stepEnergy, 2,
              "FIREBALL uses F0327 step energy from maximum mana");
    ASSERT_EQ(state.world.projectiles.entries[0].cell, 2,
              "FIREBALL launch cell follows F0326 champion Cell formula");
    ASSERT_EQ(state.world.projectiles.entries[0].direction, 1,
              "FIREBALL launch direction follows party/champion direction");
}

static void test_fireball_low_mana_scales_kinetic_energy_before_f0327(void) {
    static M11_GameViewState state;
    struct DungeonThings_Compat things;
    struct DungeonWeapon_Compat weapons[1];
    int fireSkillLevel;
    int requiredMana;
    int expectedKineticEnergy;

    seed_state(&state, 100, 55);
    memset(&things, 0, sizeof(things));
    memset(weapons, 0, sizeof(weapons));
    things.loaded = 1;
    things.weapons = weapons;
    things.weaponCount = 1;
    weapons[0].type = 1;
    weapons[0].chargeCount = 2;
    state.world.things = &things;
    state.world.party.champions[0].inventory[CHAMPION_SLOT_ACTION_HAND] =
        make_thing(THING_TYPE_WEAPON, 0);
    state.world.party.champions[0].mana.current = 3;
    state.world.party.champions[0].mana.maximum = 64;
    state.world.party.direction = 1;
    state.world.party.champions[0].cell = 2;
    state.world.party.champions[0].direction = 3;
    state.world.lifecycle.lastCreatureAttackTime = state.world.gameTick;
    fireSkillLevel = M11_GameView_GetSkillLevel(&state, 0, DM1_SKILL_IDX_FIRE);
    if (fireSkillLevel < 0) fireSkillLevel = 0;
    requiredMana = 7 - (fireSkillLevel > 6 ? 6 : fireSkillLevel);
    if (requiredMana < 1) requiredMana = 1;
    expectedKineticEnergy = 3 * 150 / requiredMana;
    if (expectedKineticEnergy < 2) expectedKineticEnergy = 2;

    ASSERT_EQ(requiredMana > 3, 1,
              "fixture forces the F0407 CurrentMana < RequiredMana branch");
    ASSERT_EQ(M11_GameView_TriggerNonMeleeActionByIndex(
                  &state, 0, DM1_ACTION_FIREBALL),
              1,
              "low-mana FIREBALL still performs F0327 projectile route");
    ASSERT_EQ(state.world.party.champions[0].mana.current, 0,
              "low-mana FIREBALL spends all available mana");
    ASSERT_EQ(weapons[0].chargeCount, 1,
              "low-mana FIREBALL decrements action-hand charges through F0405");
    ASSERT_EQ(state.world.party.champions[0].direction, 1,
              "low-mana FIREBALL still mirrors F0406 direction");
    ASSERT_EQ(state.world.projectiles.count, 1,
              "low-mana FIREBALL creates one projectile");
    ASSERT_EQ(state.world.projectiles.entries[0].projectileSubtype,
              PROJECTILE_SUBTYPE_FIREBALL,
              "low-mana FIREBALL keeps source projectile subtype");
    ASSERT_EQ(state.world.projectiles.entries[0].kineticEnergy,
              expectedKineticEnergy,
              "F0407 scales kinetic energy as currentMana * 150 / requiredMana");
    ASSERT_EQ(state.world.projectiles.entries[0].attack, 90,
              "low-mana FIREBALL still uses F0327 fixed attack 90");
    ASSERT_EQ(state.world.projectiles.entries[0].stepEnergy, 2,
              "low-mana FIREBALL still uses F0327 step energy from maximum mana");
    ASSERT_EQ(state.world.projectiles.entries[0].cell, 2,
              "low-mana FIREBALL launch cell follows champion Cell formula");
    ASSERT_EQ(state.world.projectiles.entries[0].direction, 1,
              "low-mana FIREBALL launch direction follows party direction");
}

static void run_air_projectile_action_uses_f0327_and_direction_case(
    int actionIndex,
    int expectedSubtype,
    int expectedKineticEnergy,
    int expectedAttackType,
    const char* actionName)
{
    static M11_GameViewState state;
    struct DungeonThings_Compat things;
    struct DungeonWeapon_Compat weapons[1];

    seed_state(&state, 100, 52);
    memset(&things, 0, sizeof(things));
    memset(weapons, 0, sizeof(weapons));
    things.loaded = 1;
    things.weapons = weapons;
    things.weaponCount = 1;
    weapons[0].type = 1;
    weapons[0].chargeCount = 2;
    state.world.things = &things;
    state.world.party.champions[0].inventory[CHAMPION_SLOT_ACTION_HAND] =
        make_thing(THING_TYPE_WEAPON, 0);
    state.world.party.champions[0].mana.current = 9;
    state.world.party.champions[0].mana.maximum = 64;
    state.world.party.direction = 1;
    state.world.party.champions[0].cell = 2;
    state.world.party.champions[0].direction = 3;
    state.world.lifecycle.champions[0]
        .skills20[DM1_SKILL_IDX_AIR].experience = 10000;
    state.world.lifecycle.lastCreatureAttackTime = state.world.gameTick;

    ASSERT_EQ(M11_GameView_TriggerNonMeleeActionByIndex(
                  &state, 0, actionIndex),
              1,
              actionName);
    ASSERT_EQ(state.world.party.champions[0].mana.current, 7,
              "Air projectile action spends 7 - min(6, Air skill) mana");
    ASSERT_EQ(weapons[0].chargeCount, 1,
              "Air projectile action decrements action-hand charges through F0405");
    ASSERT_EQ(state.world.party.champions[0].direction, 1,
              "Air projectile action mirrors F0406 champion direction");
    ASSERT_EQ(state.world.projectiles.count, 1,
              "Air projectile action creates one projectile");
    ASSERT_EQ(state.world.projectiles.entries[0].projectileCategory,
              PROJECTILE_CATEGORY_MAGICAL,
              "Air projectile action creates a magical projectile");
    ASSERT_EQ(state.world.projectiles.entries[0].projectileSubtype,
              expectedSubtype,
              "Air projectile action uses source projectile subtype");
    ASSERT_EQ(state.world.projectiles.entries[0].kineticEnergy,
              expectedKineticEnergy,
              "Air projectile action uses source kinetic energy");
    ASSERT_EQ(state.world.projectiles.entries[0].attack, 90,
              "Air projectile action uses F0327 fixed projectile attack 90");
    ASSERT_EQ(state.world.projectiles.entries[0].attackTypeCode,
              expectedAttackType,
              "Air projectile action uses source attack type");
    ASSERT_EQ(state.world.projectiles.entries[0].stepEnergy, 2,
              "Air projectile action uses F0327 step energy from maximum mana");
    ASSERT_EQ(state.world.projectiles.entries[0].cell, 2,
              "Air projectile launch cell follows F0326 champion Cell formula");
    ASSERT_EQ(state.world.projectiles.entries[0].direction, 1,
              "Air projectile launch direction follows party/champion direction");
}

static void test_air_projectile_actions_use_f0327_and_f0406_direction(void) {
    run_air_projectile_action_uses_f0327_and_direction_case(
        DM1_ACTION_DISPELL, PROJECTILE_SUBTYPE_HARM_NON_MATERIAL, 150,
        COMBAT_ATTACK_MAGIC,
        "DISPELL action performs F0407/F0327 projectile route");
    run_air_projectile_action_uses_f0327_and_direction_case(
        DM1_ACTION_LIGHTNING, PROJECTILE_SUBTYPE_LIGHTNING_BOLT, 180,
        COMBAT_ATTACK_LIGHTNING,
        "LIGHTNING action performs F0407/F0327 projectile route");
}

static void run_air_projectile_low_mana_scales_kinetic_case(
    int actionIndex,
    int expectedSubtype,
    int baseKineticEnergy,
    int expectedAttackType,
    const char* actionName)
{
    static M11_GameViewState state;
    struct DungeonThings_Compat things;
    struct DungeonWeapon_Compat weapons[1];
    int airSkillLevel;
    int requiredMana;
    int expectedKineticEnergy;

    seed_state(&state, 100, 56);
    memset(&things, 0, sizeof(things));
    memset(weapons, 0, sizeof(weapons));
    things.loaded = 1;
    things.weapons = weapons;
    things.weaponCount = 1;
    weapons[0].type = 1;
    weapons[0].chargeCount = 2;
    state.world.things = &things;
    state.world.party.champions[0].inventory[CHAMPION_SLOT_ACTION_HAND] =
        make_thing(THING_TYPE_WEAPON, 0);
    state.world.party.champions[0].mana.current = 3;
    state.world.party.champions[0].mana.maximum = 64;
    state.world.party.direction = 1;
    state.world.party.champions[0].cell = 2;
    state.world.party.champions[0].direction = 3;
    state.world.lifecycle.lastCreatureAttackTime = state.world.gameTick;
    airSkillLevel = M11_GameView_GetSkillLevel(&state, 0, DM1_SKILL_IDX_AIR);
    if (airSkillLevel < 0) airSkillLevel = 0;
    requiredMana = 7 - (airSkillLevel > 6 ? 6 : airSkillLevel);
    if (requiredMana < 1) requiredMana = 1;
    expectedKineticEnergy = 3 * baseKineticEnergy / requiredMana;
    if (expectedKineticEnergy < 2) expectedKineticEnergy = 2;

    ASSERT_EQ(requiredMana > 3, 1,
              "fixture forces the Air F0407 CurrentMana < RequiredMana branch");
    ASSERT_EQ(M11_GameView_TriggerNonMeleeActionByIndex(
                  &state, 0, actionIndex),
              1,
              actionName);
    ASSERT_EQ(state.world.party.champions[0].mana.current, 0,
              "low-mana Air projectile action spends all available mana");
    ASSERT_EQ(weapons[0].chargeCount, 1,
              "low-mana Air projectile action decrements F0405 charges");
    ASSERT_EQ(state.world.party.champions[0].direction, 1,
              "low-mana Air projectile action still mirrors F0406 direction");
    ASSERT_EQ(state.world.projectiles.count, 1,
              "low-mana Air projectile action creates one projectile");
    ASSERT_EQ(state.world.projectiles.entries[0].projectileCategory,
              PROJECTILE_CATEGORY_MAGICAL,
              "low-mana Air projectile action creates a magical projectile");
    ASSERT_EQ(state.world.projectiles.entries[0].projectileSubtype,
              expectedSubtype,
              "low-mana Air projectile action keeps source projectile subtype");
    ASSERT_EQ(state.world.projectiles.entries[0].kineticEnergy,
              expectedKineticEnergy,
              "F0407 scales Air kinetic energy by current mana over required mana");
    ASSERT_EQ(state.world.projectiles.entries[0].attack, 90,
              "low-mana Air projectile action still uses F0327 attack 90");
    ASSERT_EQ(state.world.projectiles.entries[0].attackTypeCode,
              expectedAttackType,
              "low-mana Air projectile action keeps source attack type");
    ASSERT_EQ(state.world.projectiles.entries[0].stepEnergy, 2,
              "low-mana Air projectile action still uses F0327 step energy");
    ASSERT_EQ(state.world.projectiles.entries[0].cell, 2,
              "low-mana Air projectile launch cell follows champion Cell");
    ASSERT_EQ(state.world.projectiles.entries[0].direction, 1,
              "low-mana Air projectile launch direction follows party direction");
}

static void test_air_projectile_low_mana_scales_kinetic_energy_before_f0327(void) {
    run_air_projectile_low_mana_scales_kinetic_case(
        DM1_ACTION_DISPELL, PROJECTILE_SUBTYPE_HARM_NON_MATERIAL, 150,
        COMBAT_ATTACK_MAGIC,
        "low-mana DISPELL still performs F0407/F0327 projectile route");
    run_air_projectile_low_mana_scales_kinetic_case(
        DM1_ACTION_LIGHTNING, PROJECTILE_SUBTYPE_LIGHTNING_BOLT, 180,
        COMBAT_ATTACK_LIGHTNING,
        "low-mana LIGHTNING still performs F0407/F0327 projectile route");
}

static void test_fireball_projectile_create_failure_halves_action_xp(void) {
    static M11_GameViewState state;
    struct DungeonThings_Compat things;
    struct DungeonWeapon_Compat weapons[1];
    DM1_ActionXpRoute route;
    int expectedXp;

    seed_state(&state, 100, 50);
    memset(&things, 0, sizeof(things));
    memset(weapons, 0, sizeof(weapons));
    things.loaded = 1;
    things.weapons = weapons;
    things.weaponCount = 1;
    weapons[0].type = 1;
    weapons[0].chargeCount = 2;
    state.world.things = &things;
    state.world.party.champions[0].inventory[CHAMPION_SLOT_ACTION_HAND] =
        make_thing(THING_TYPE_WEAPON, 0);
    state.world.party.champions[0].mana.current = 9;
    state.world.party.champions[0].mana.maximum = 64;
    state.world.party.direction = 1;
    state.world.party.champions[0].direction = 3;
    state.world.lifecycle.champions[0]
        .skills20[DM1_SKILL_IDX_FIRE].experience = 10000;
    state.world.lifecycle.lastCreatureAttackTime = state.world.gameTick;
    state.world.projectiles.count = PROJECTILE_LIST_CAPACITY;

    ASSERT_EQ(dm1_v1_action_xp_route(DM1_ACTION_FIREBALL, &route), 1,
              "FIREBALL has a source G0496/G0497 route");
    if (!route.valid) return;
    /* F0407 failure halve precedes F0304 CHAMPION.C:883 recent double. */
    expectedXp = (route.experienceGain >> 1) * 2;

    ASSERT_EQ(M11_GameView_TriggerNonMeleeActionByIndex(
                  &state, 0, DM1_ACTION_FIREBALL),
              0,
              "full projectile list makes F0327 projectile create fail");
    ASSERT_EQ(weapons[0].chargeCount, 1,
              "failed FIREBALL still decrements charges through F0405");
    ASSERT_EQ(state.world.party.champions[0].direction, 1,
              "failed FIREBALL still mirrors F0406 champion direction");
    ASSERT_EQ(state.actionDisabledTicks[0],
              action_disabled_ticks_for_test(DM1_ACTION_FIREBALL),
              "failed FIREBALL keeps full source disabled ticks");
    ASSERT_EQ(state.world.lifecycle.champions[0]
                  .skills20[route.skillIndex].experience,
              10000 + expectedXp,
              "failed FIREBALL halves G0497 action XP on the action skill");
    ASSERT_EQ(state.world.lifecycle.champions[0]
                  .skills20[route.baseSkillIndex].experience,
                  expectedXp,
              "failed FIREBALL propagates halved action XP to base skill");
}

static void test_spit_projectile_create_failure_halves_action_xp(void) {
    static M11_GameViewState state;
    struct DungeonThings_Compat things;
    struct DungeonWeapon_Compat weapons[1];
    DM1_ActionXpRoute route;
    int expectedXp;

    seed_state(&state, 100, 61);
    memset(&things, 0, sizeof(things));
    memset(weapons, 0, sizeof(weapons));
    things.loaded = 1;
    things.weapons = weapons;
    things.weaponCount = 1;
    weapons[0].type = 1;
    weapons[0].chargeCount = 2;
    state.world.things = &things;
    state.world.party.champions[0].inventory[CHAMPION_SLOT_ACTION_HAND] =
        make_thing(THING_TYPE_WEAPON, 0);
    state.world.party.champions[0].mana.current = 9;
    state.world.party.champions[0].mana.maximum = 64;
    state.world.party.direction = 1;
    state.world.party.champions[0].direction = 3;
    state.world.lifecycle.champions[0]
        .skills20[DM1_SKILL_IDX_FIRE].experience = 10000;
    state.world.lifecycle.lastCreatureAttackTime = state.world.gameTick;
    state.world.projectiles.count = PROJECTILE_LIST_CAPACITY;

    ASSERT_EQ(dm1_v1_action_xp_route(DM1_ACTION_SPIT, &route), 1,
              "SPIT has a source G0496/G0497 route");
    ASSERT_EQ(route.skillIndex, DM1_SKILL_IDX_FIRE,
              "SPIT failure route uses G0496 Fire skill");
    if (!route.valid) return;
    /* F0407 failure halve precedes F0304 CHAMPION.C:883 recent double. */
    expectedXp = (route.experienceGain >> 1) * 2;

    ASSERT_EQ(M11_GameView_TriggerNonMeleeActionByIndex(
                  &state, 0, DM1_ACTION_SPIT),
              0,
              "full projectile list makes SPIT F0327 projectile create fail");
    ASSERT_EQ(state.world.party.champions[0].mana.current, 7,
              "failed SPIT still spends G0496 mana");
    ASSERT_EQ(weapons[0].chargeCount, 1,
              "failed SPIT still decrements charges through F0405");
    ASSERT_EQ(state.world.party.champions[0].direction, 1,
              "failed SPIT still mirrors F0406 champion direction");
    ASSERT_EQ(state.actionDisabledTicks[0],
              action_disabled_ticks_for_test(DM1_ACTION_SPIT),
              "failed SPIT keeps full source disabled ticks");
    ASSERT_EQ(state.world.lifecycle.champions[0]
                  .skills20[route.skillIndex].experience,
              10000 + expectedXp,
              "failed SPIT halves G0497 action XP on the action skill");
    if (route.baseSkillIndex != route.skillIndex) {
        ASSERT_EQ(state.world.lifecycle.champions[0]
                      .skills20[route.baseSkillIndex].experience,
                  expectedXp,
                  "failed SPIT propagates halved action XP to base skill");
    }
}

static void run_air_projectile_create_failure_halves_action_xp_case(
    int actionIndex,
    const char* actionName)
{
    static M11_GameViewState state;
    struct DungeonThings_Compat things;
    struct DungeonWeapon_Compat weapons[1];
    DM1_ActionXpRoute route;
    int expectedXp;

    seed_state(&state, 100, 54);
    memset(&things, 0, sizeof(things));
    memset(weapons, 0, sizeof(weapons));
    things.loaded = 1;
    things.weapons = weapons;
    things.weaponCount = 1;
    weapons[0].type = 1;
    weapons[0].chargeCount = 2;
    state.world.things = &things;
    state.world.party.champions[0].inventory[CHAMPION_SLOT_ACTION_HAND] =
        make_thing(THING_TYPE_WEAPON, 0);
    state.world.party.champions[0].mana.current = 9;
    state.world.party.champions[0].mana.maximum = 64;
    state.world.party.direction = 1;
    state.world.party.champions[0].direction = 3;
    state.world.lifecycle.champions[0]
        .skills20[DM1_SKILL_IDX_AIR].experience = 10000;
    state.world.lifecycle.lastCreatureAttackTime = state.world.gameTick;
    state.world.projectiles.count = PROJECTILE_LIST_CAPACITY;

    ASSERT_EQ(dm1_v1_action_xp_route(actionIndex, &route), 1,
              actionName);
    ASSERT_EQ(route.skillIndex, DM1_SKILL_IDX_AIR,
              "Air projectile failure route uses G0496 Air skill");
    if (!route.valid) return;
    /* F0407 failure halve precedes F0304 CHAMPION.C:883 recent double. */
    expectedXp = (route.experienceGain >> 1) * 2;

    ASSERT_EQ(M11_GameView_TriggerNonMeleeActionByIndex(
                  &state, 0, actionIndex),
              0,
              "full projectile list makes Air F0327 projectile create fail");
    ASSERT_EQ(state.world.party.champions[0].mana.current, 7,
              "failed Air projectile action still spends G0496 mana");
    ASSERT_EQ(weapons[0].chargeCount, 1,
              "failed Air projectile action still decrements F0405 charges");
    ASSERT_EQ(state.world.party.champions[0].direction, 1,
              "failed Air projectile action still mirrors F0406 direction");
    ASSERT_EQ(state.actionDisabledTicks[0],
              action_disabled_ticks_for_test((unsigned char)actionIndex),
              "failed Air projectile action keeps full source disabled ticks");
    ASSERT_EQ(state.world.lifecycle.champions[0]
                  .skills20[route.skillIndex].experience,
              10000 + expectedXp,
              "failed Air projectile action halves G0497 XP on action skill");
    if (route.baseSkillIndex != route.skillIndex) {
        ASSERT_EQ(state.world.lifecycle.champions[0]
                      .skills20[route.baseSkillIndex].experience,
                  expectedXp,
                  "failed Air projectile action propagates halved XP to base skill");
    }
}

static void test_air_projectile_create_failure_halves_action_xp(void) {
    run_air_projectile_create_failure_halves_action_xp_case(
        DM1_ACTION_DISPELL,
        "DISPELL has a source G0496/G0497 route");
    run_air_projectile_create_failure_halves_action_xp_case(
        DM1_ACTION_LIGHTNING,
        "LIGHTNING has a source G0496/G0497 route");
}

static void test_invoke_action_uses_f0327_and_decrements_charges(void) {
    static M11_GameViewState state;
    struct DungeonThings_Compat things;
    struct DungeonWeapon_Compat weapons[1];
    DM1_ActionXpRoute route;
    struct RngState_Compat expectedRng;
    int invokeSkillLevel;
    int expectedManaCost;
    int expectedEnergy;
    int expectedRoll;
    int expectedSubtype;

    seed_state(&state, 100, 51);
    memset(&things, 0, sizeof(things));
    memset(weapons, 0, sizeof(weapons));
    things.loaded = 1;
    things.weapons = weapons;
    things.weaponCount = 1;
    weapons[0].type = 1;
    weapons[0].chargeCount = 2;
    state.world.things = &things;
    state.world.party.champions[0].inventory[CHAMPION_SLOT_ACTION_HAND] =
        make_thing(THING_TYPE_WEAPON, 0);
    state.world.party.champions[0].mana.current = 9;
    state.world.party.champions[0].mana.maximum = 64;
    state.world.party.direction = 1;
    state.world.party.champions[0].direction = 3;
    state.world.lifecycle.champions[0]
        .skills20[DM1_SKILL_IDX_WIZARD].experience = 10000;
    state.world.lifecycle.lastCreatureAttackTime = state.world.gameTick;
    (void)F0730_COMBAT_RngInit_Compat(&state.world.masterRng, 7u);
    (void)F0730_COMBAT_RngInit_Compat(&expectedRng, 7u);
    /* ReDMCSB: MENU.C F0407 lines 1480-1482 draws RANDOM(128)+100 before
     * the RANDOM(6) projectile family switch. */
    expectedEnergy = F0732_COMBAT_RngRandom_Compat(&expectedRng, 128) + 100;
    expectedRoll = F0732_COMBAT_RngRandom_Compat(&expectedRng, 6);
    switch (expectedRoll) {
        case 0:
            expectedSubtype = PROJECTILE_SUBTYPE_POISON_BOLT;
            break;
        case 1:
            expectedSubtype = PROJECTILE_SUBTYPE_POISON_CLOUD;
            break;
        case 2:
            expectedSubtype = PROJECTILE_SUBTYPE_HARM_NON_MATERIAL;
            break;
        default:
            expectedSubtype = PROJECTILE_SUBTYPE_FIREBALL;
            break;
    }
    ASSERT_EQ(dm1_v1_action_xp_route(DM1_ACTION_INVOKE, &route), 1,
              "INVOKE has a source G0496/G0497 route");
    ASSERT_EQ(route.skillIndex, DM1_SKILL_IDX_WIZARD,
              "INVOKE required mana uses G0496 Wizard skill");
    invokeSkillLevel = M11_GameView_GetSkillLevel(&state, 0,
                                                  route.skillIndex);
    if (invokeSkillLevel < 0) invokeSkillLevel = 0;
    expectedManaCost = 7 - (invokeSkillLevel > 6 ? 6 : invokeSkillLevel);
    if (expectedManaCost < 1) expectedManaCost = 1;

    ASSERT_EQ(M11_GameView_TriggerNonMeleeActionByIndex(
                  &state, 0, DM1_ACTION_INVOKE),
              1,
              "INVOKE action performs F0407 randomized projectile route");
    ASSERT_EQ(state.world.party.champions[0].mana.current,
              9 - expectedManaCost,
              "INVOKE spends 7 - min(6, G0496 Wizard skill) mana");
    ASSERT_EQ(weapons[0].chargeCount, 1,
              "INVOKE decrements action-hand charges through F0405");
    ASSERT_EQ(state.world.party.champions[0].direction, 1,
              "INVOKE mirrors F0406 champion direction to party direction");
    ASSERT_EQ(state.world.projectiles.count, 1,
              "INVOKE creates one projectile");
    ASSERT_EQ(state.world.projectiles.entries[0].kineticEnergy,
              expectedEnergy,
              "INVOKE draws source RNG energy before projectile family");
    ASSERT_EQ(state.world.projectiles.entries[0].projectileSubtype,
              expectedSubtype,
              "INVOKE draws source RNG family after kinetic energy");
    ASSERT_EQ(state.world.projectiles.entries[0].kineticEnergy >= 100, 1,
              "INVOKE kinetic energy has source lower bound RANDOM(128)+100");
    ASSERT_EQ(state.world.projectiles.entries[0].kineticEnergy <= 227, 1,
              "INVOKE kinetic energy has source upper bound RANDOM(128)+100");
    ASSERT_EQ(state.world.projectiles.entries[0].attack, 90,
              "INVOKE uses F0327 fixed projectile attack 90");
    ASSERT_EQ(state.world.projectiles.entries[0].stepEnergy, 2,
              "INVOKE uses F0327 step energy from maximum mana");
    ASSERT_EQ(state.audioState.lastMarker, M11_AUDIO_MARKER_NONE,
              "INVOKE has no ReDMCSB action-time audio marker");
    ASSERT_EQ(state.audioState.lastSoundIndex, -1,
              "INVOKE has no ReDMCSB action-time source sound");
}

static void test_invoke_low_mana_scales_random_kinetic_before_f0327(void) {
    static M11_GameViewState state;
    struct DungeonThings_Compat things;
    struct DungeonWeapon_Compat weapons[1];
    DM1_ActionXpRoute route;
    struct RngState_Compat expectedRng;
    int wizardSkillLevel;
    int requiredMana;
    int expectedFullEnergy;
    int expectedScaledEnergy;
    int scaledMinimum;
    int scaledMaximum;
    int subtype;

    seed_state(&state, 100, 57);
    memset(&things, 0, sizeof(things));
    memset(weapons, 0, sizeof(weapons));
    things.loaded = 1;
    things.weapons = weapons;
    things.weaponCount = 1;
    weapons[0].type = 1;
    weapons[0].chargeCount = 2;
    state.world.things = &things;
    state.world.party.champions[0].inventory[CHAMPION_SLOT_ACTION_HAND] =
        make_thing(THING_TYPE_WEAPON, 0);
    state.world.party.champions[0].mana.current = 3;
    state.world.party.champions[0].mana.maximum = 64;
    state.world.party.direction = 1;
    state.world.party.champions[0].cell = 2;
    state.world.party.champions[0].direction = 3;
    state.world.lifecycle.lastCreatureAttackTime = state.world.gameTick;
    (void)F0730_COMBAT_RngInit_Compat(&state.world.masterRng, 7u);
    (void)F0730_COMBAT_RngInit_Compat(&expectedRng, 7u);
    expectedFullEnergy =
        F0732_COMBAT_RngRandom_Compat(&expectedRng, 128) + 100;

    ASSERT_EQ(dm1_v1_action_xp_route(DM1_ACTION_INVOKE, &route), 1,
              "INVOKE has a source G0496/G0497 route");
    ASSERT_EQ(route.skillIndex, DM1_SKILL_IDX_WIZARD,
              "INVOKE low-mana route uses G0496 Wizard skill");
    wizardSkillLevel = M11_GameView_GetSkillLevel(&state, 0,
                                                  route.skillIndex);
    if (wizardSkillLevel < 0) wizardSkillLevel = 0;
    requiredMana = 7 - (wizardSkillLevel > 6 ? 6 : wizardSkillLevel);
    if (requiredMana < 1) requiredMana = 1;
    scaledMinimum = 3 * 100 / requiredMana;
    if (scaledMinimum < 2) scaledMinimum = 2;
    scaledMaximum = 3 * 227 / requiredMana;
    if (scaledMaximum < 2) scaledMaximum = 2;
    expectedScaledEnergy = 3 * expectedFullEnergy / requiredMana;
    if (expectedScaledEnergy < 2) expectedScaledEnergy = 2;

    ASSERT_EQ(requiredMana > 3, 1,
              "fixture forces the INVOKE CurrentMana < RequiredMana branch");
    ASSERT_EQ(M11_GameView_TriggerNonMeleeActionByIndex(
                  &state, 0, DM1_ACTION_INVOKE),
              1,
              "low-mana INVOKE still performs F0407/F0327 projectile route");
    ASSERT_EQ(state.world.party.champions[0].mana.current, 0,
              "low-mana INVOKE spends all available mana");
    ASSERT_EQ(weapons[0].chargeCount, 1,
              "low-mana INVOKE decrements action-hand charges through F0405");
    ASSERT_EQ(state.world.party.champions[0].direction, 1,
              "low-mana INVOKE still mirrors F0406 direction");
    ASSERT_EQ(state.world.projectiles.count, 1,
              "low-mana INVOKE creates one projectile");
    ASSERT_EQ(state.world.projectiles.entries[0].projectileCategory,
              PROJECTILE_CATEGORY_MAGICAL,
              "low-mana INVOKE creates a magical projectile");
    subtype = state.world.projectiles.entries[0].projectileSubtype;
    ASSERT_EQ((subtype == PROJECTILE_SUBTYPE_POISON_BOLT) ||
                  (subtype == PROJECTILE_SUBTYPE_POISON_CLOUD) ||
                  (subtype == PROJECTILE_SUBTYPE_HARM_NON_MATERIAL) ||
                  (subtype == PROJECTILE_SUBTYPE_FIREBALL),
              1,
              "low-mana INVOKE keeps the source randomized projectile family");
    ASSERT_EQ(state.world.projectiles.entries[0].kineticEnergy >= scaledMinimum,
              1,
              "low-mana INVOKE kinetic energy stays above scaled source minimum");
    ASSERT_EQ(state.world.projectiles.entries[0].kineticEnergy <= scaledMaximum,
              1,
              "low-mana INVOKE kinetic energy stays below scaled source maximum");
    ASSERT_EQ(state.world.projectiles.entries[0].kineticEnergy,
              expectedScaledEnergy,
              "low-mana INVOKE scales the source RNG energy after drawing it");
    ASSERT_EQ(state.world.projectiles.entries[0].kineticEnergy < expectedFullEnergy,
              1,
              "low-mana INVOKE does not keep full RANDOM(128)+100 kinetic energy");
    ASSERT_EQ(state.world.projectiles.entries[0].attack, 90,
              "low-mana INVOKE still uses F0327 attack 90");
    ASSERT_EQ(state.world.projectiles.entries[0].stepEnergy, 2,
              "low-mana INVOKE still uses F0327 step energy");
    ASSERT_EQ(state.world.projectiles.entries[0].cell, 2,
              "low-mana INVOKE launch cell follows champion Cell");
    ASSERT_EQ(state.world.projectiles.entries[0].direction, 1,
              "low-mana INVOKE launch direction follows party direction");
}

static void test_invoke_projectile_create_failure_halves_action_xp(void) {
    static M11_GameViewState state;
    struct DungeonThings_Compat things;
    struct DungeonWeapon_Compat weapons[1];
    DM1_ActionXpRoute route;
    int expectedXp;

    seed_state(&state, 100, 53);
    memset(&things, 0, sizeof(things));
    memset(weapons, 0, sizeof(weapons));
    things.loaded = 1;
    things.weapons = weapons;
    things.weaponCount = 1;
    weapons[0].type = 1;
    weapons[0].chargeCount = 2;
    state.world.things = &things;
    state.world.party.champions[0].inventory[CHAMPION_SLOT_ACTION_HAND] =
        make_thing(THING_TYPE_WEAPON, 0);
    state.world.party.champions[0].mana.current = 9;
    state.world.party.champions[0].mana.maximum = 64;
    state.world.party.direction = 1;
    state.world.party.champions[0].direction = 3;
    state.world.lifecycle.champions[0]
        .skills20[DM1_SKILL_IDX_WIZARD].experience = 10000;
    state.world.lifecycle.lastCreatureAttackTime = state.world.gameTick;
    state.world.projectiles.count = PROJECTILE_LIST_CAPACITY;
    (void)F0730_COMBAT_RngInit_Compat(&state.world.masterRng, 7u);

    ASSERT_EQ(dm1_v1_action_xp_route(DM1_ACTION_INVOKE, &route), 1,
              "INVOKE has a source G0496/G0497 route");
    if (!route.valid) return;
    expectedXp = route.experienceGain >> 1;

    ASSERT_EQ(M11_GameView_TriggerNonMeleeActionByIndex(
                  &state, 0, DM1_ACTION_INVOKE),
              0,
              "full projectile list makes INVOKE F0327 create fail");
    ASSERT_EQ(weapons[0].chargeCount, 1,
              "failed INVOKE still decrements charges through F0405");
    ASSERT_EQ(state.world.party.champions[0].mana.current, 8,
              "failed INVOKE still spends G0496 Wizard mana through F0327");
    ASSERT_EQ(state.world.party.champions[0].direction, 1,
              "failed INVOKE still mirrors F0406 champion direction");
    ASSERT_EQ(state.actionDisabledTicks[0],
              action_disabled_ticks_for_test(DM1_ACTION_INVOKE),
              "failed INVOKE keeps full source disabled ticks");
    ASSERT_EQ(state.world.lifecycle.champions[0]
                  .skills20[route.skillIndex].experience,
              10000 + expectedXp,
              "failed INVOKE halves G0497 action XP on the action skill");
    if (route.baseSkillIndex != route.skillIndex) {
        ASSERT_EQ(state.world.lifecycle.champions[0]
                      .skills20[route.baseSkillIndex].experience,
                  expectedXp,
                  "failed INVOKE propagates halved action XP to base skill");
    }
}

static void test_cast_potion_spell_mutates_empty_flask(void) {
    static M11_GameViewState state;
    struct DungeonThings_Compat things;
    struct DungeonPotion_Compat potions[1];
    unsigned char rawPotionData[4];
    int sawSpellEffect;
    int fighterXpBefore;
    int swingXpBefore;
    int priestXpBefore;
    int healXpBefore;
    int spellXp;
    struct SpellDefinition_Compat potionSpell;
    uint32_t packedSpell;
    int tableIndex;
    int i;

    seed_state(&state, 100, 41);
    memset(&things, 0, sizeof(things));
    memset(potions, 0, sizeof(potions));
    memset(rawPotionData, 0, sizeof(rawPotionData));

    potions[0].next = THING_ENDOFLIST;
    potions[0].type = 20; /* C20 empty flask / C195 icon. */
    potions[0].power = 3;
    rawPotionData[0] = 0xFEu;
    rawPotionData[1] = 0xFFu;
    rawPotionData[2] = 3u;
    rawPotionData[3] = 20u;
    things.loaded = 1;
    things.potions = potions;
    things.potionCount = 1;
    things.rawThingData[THING_TYPE_POTION] = rawPotionData;
    things.thingCounts[THING_TYPE_POTION] = 1;
    state.world.things = &things;
    state.world.party.champions[0].inventory[CHAMPION_SLOT_ACTION_HAND] =
        make_thing(THING_TYPE_POTION, 0);
    state.world.party.champions[0].mana.current = 100;
    state.world.party.champions[0].mana.maximum = 100;
    state.world.party.champions[0].attributes[CHAMPION_ATTR_WISDOM] = 100;
    state.world.lifecycle.champions[0]
        .skills20[DM1_SKILL_IDX_HEAL].experience = 10000;
    fighterXpBefore = state.world.lifecycle.champions[0]
                          .skills20[DM1_SKILL_IDX_FIGHTER].experience;
    swingXpBefore = state.world.lifecycle.champions[0]
                        .skills20[DM1_SKILL_IDX_SWING].experience;
    priestXpBefore = state.world.lifecycle.champions[0]
                         .skills20[DM1_SKILL_IDX_PRIEST].experience;
    healXpBefore = state.world.lifecycle.champions[0]
                       .skills20[DM1_SKILL_IDX_HEAL].experience;
    spellXp = 0;

    ASSERT_EQ(M11_GameView_OpenSpellPanel(&state), 1,
              "potion spell opens spell panel");
    ASSERT_EQ(M11_GameView_EnterRune(&state, 0), 1,
              "potion spell enters Lo power rune");
    ASSERT_EQ(M11_GameView_EnterRune(&state, 0), 1,
              "potion spell enters Ya potion rune");
    ASSERT_EQ(F0750_MAGIC_EncodeRuneSequence_Compat(
                  &state.spellBuffer, &packedSpell),
              1,
              "potion spell rune sequence encodes before cast");
    ASSERT_EQ(F0752_MAGIC_LookupSpellInTable_Compat(
                  packedSpell, &tableIndex, &potionSpell),
              1,
              "potion spell row resolves before cast");
    {
        uint32_t commandTime = state.world.gameTick;
        ASSERT_EQ(M11_GameView_CastSpell(&state), 1,
                  "potion spell casts with empty flask in hand");
        assert_public_c11_deadline(&state, commandTime, potionSpell.disabledTicks);
    }

    ASSERT_EQ(potions[0].type, 11,
              "potion spell mutates empty flask to Ya stamina potion");
    ASSERT_EQ(potions[0].power >= 40 && potions[0].power <= 55, 1,
              "potion spell writes Lo power range RANDOM(16)+40");
    ASSERT_EQ(rawPotionData[2], potions[0].power,
              "potion spell updates raw potion power byte");
    ASSERT_EQ(rawPotionData[3], 11,
              "potion spell updates raw potion type byte");
    sawSpellEffect = 0;
    for (i = 0; i < state.lastTickResult.emissionCount; ++i) {
        if (state.lastTickResult.emissions[i].kind == EMIT_SPELL_EFFECT &&
            state.lastTickResult.emissions[i].payload[1] ==
                C1_SPELL_KIND_POTION_COMPAT &&
            state.lastTickResult.emissions[i].payload[2] == 11 &&
            EMIT_SPELL_EFFECT_UNPACK_SKILL(
                state.lastTickResult.emissions[i].payload[3]) ==
                DM1_SKILL_IDX_HEAL) {
            spellXp = EMIT_SPELL_EFFECT_UNPACK_XP(
                state.lastTickResult.emissions[i].payload[3]);
            sawSpellEffect = 1;
        }
    }
    ASSERT_EQ(sawSpellEffect, 1,
              "potion spell emits committed potion spell effect");
    ASSERT_EQ(state.world.lifecycle.champions[0]
                  .skills20[DM1_SKILL_IDX_SWING].experience,
              swingXpBefore,
              "potion cast does not award pre-emission Swing XP");
    ASSERT_EQ(state.world.lifecycle.champions[0]
                  .skills20[DM1_SKILL_IDX_FIGHTER].experience,
              fighterXpBefore,
              "potion cast does not propagate pre-emission Fighter XP");
    ASSERT_EQ(state.world.lifecycle.champions[0]
                  .skills20[DM1_SKILL_IDX_HEAL].experience,
              healXpBefore + spellXp,
              "potion cast applies exact F0412 Heal spell XP");
    ASSERT_EQ(state.world.lifecycle.champions[0]
                  .skills20[DM1_SKILL_IDX_PRIEST].experience,
              priestXpBefore + spellXp,
              "potion cast propagates exact F0412 Priest spell XP");
    ASSERT_EQ(state.actionDisabledTicks[0], potionSpell.disabledTicks - 1,
              "F0412 C11=T+duration; post-End T+1 has duration-1 remaining");
    ASSERT_EQ(state.actionDisabledIndex[0], 0xFF,
              "potion cast disabled tail keeps no action index");
    ASSERT_EQ(state.actionEnableSlotOrdinal[0], 0,
              "potion cast disabled tail mirrors F0330 slot ordinal");
}

static void test_cast_zokathra_spell_materializes_ready_hand_junk(void) {
    static M11_GameViewState state;
    struct DungeonThings_Compat things;
    struct DungeonContainer_Compat containers[1];
    struct DungeonJunk_Compat junks[5];
    unsigned char rawContainerData[8];
    unsigned char rawJunkData[20];
    int sawSpellEffect;
    int fighterXpBefore;
    int swingXpBefore;
    int wizardXpBefore;
    int fireXpBefore;
    int spellXp;
    int i;

    seed_state(&state, 100, 43);
    memset(&things, 0, sizeof(things));
    memset(containers, 0, sizeof(containers));
    memset(junks, 0, sizeof(junks));
    memset(rawContainerData, 0, sizeof(rawContainerData));
    memset(rawJunkData, 0, sizeof(rawJunkData));

    for (i = 0; i < CHAMPION_SLOT_COUNT; ++i) {
        state.world.party.champions[0].inventory[i] = THING_NONE;
    }
    /* F0166 must not treat a container child (Next=FFFE) as a free slot.
     * The old local allocator did, because it checked only party/square
     * roots. Junk 1 is the only free ordinary slot in a five-record pool;
     * records 2..4 are the source-reserved bone tail. */
    containers[0].next = THING_ENDOFLIST;
    containers[0].slot = make_thing(THING_TYPE_JUNK, 0);
    junks[0].next = THING_ENDOFLIST;
    junks[0].type = 12;
    junks[1].next = THING_NONE;
    junks[2].next = junks[3].next = junks[4].next = THING_NONE;
    rawContainerData[0] = (unsigned char)(THING_ENDOFLIST & 0xffu);
    rawContainerData[1] = (unsigned char)(THING_ENDOFLIST >> 8);
    rawContainerData[2] = (unsigned char)(containers[0].slot & 0xffu);
    rawContainerData[3] = (unsigned char)(containers[0].slot >> 8);
    rawJunkData[0] = (unsigned char)(THING_ENDOFLIST & 0xffu);
    rawJunkData[1] = (unsigned char)(THING_ENDOFLIST >> 8);
    rawJunkData[2] = 12;
    for (i = 1; i < 5; ++i) {
        rawJunkData[i * 4] = (unsigned char)(THING_NONE & 0xffu);
        rawJunkData[i * 4 + 1] = (unsigned char)(THING_NONE >> 8);
    }
    things.loaded = 1;
    things.containers = containers;
    things.containerCount = 1;
    things.rawThingData[THING_TYPE_CONTAINER] = rawContainerData;
    things.thingCounts[THING_TYPE_CONTAINER] = 1;
    things.junks = junks;
    things.junkCount = 5;
    things.rawThingData[THING_TYPE_JUNK] = rawJunkData;
    things.thingCounts[THING_TYPE_JUNK] = 5;
    state.world.things = &things;
    state.world.party.champions[0].inventory[CHAMPION_SLOT_BACKPACK_1] =
        make_thing(THING_TYPE_CONTAINER, 0);
    state.world.party.champions[0].mana.current = 100;
    state.world.party.champions[0].mana.maximum = 100;
    state.world.party.champions[0].attributes[CHAMPION_ATTR_WISDOM] = 100;
    state.world.lifecycle.champions[0]
        .skills20[DM1_SKILL_IDX_WIZARD].experience = 10000;
    fighterXpBefore = state.world.lifecycle.champions[0]
                          .skills20[DM1_SKILL_IDX_FIGHTER].experience;
    swingXpBefore = state.world.lifecycle.champions[0]
                        .skills20[DM1_SKILL_IDX_SWING].experience;
    wizardXpBefore = state.world.lifecycle.champions[0]
                         .skills20[DM1_SKILL_IDX_WIZARD].experience;
    fireXpBefore = state.world.lifecycle.champions[0]
                       .skills20[DM1_SKILL_IDX_FIRE].experience;
    spellXp = 0;

    ASSERT_EQ(M11_GameView_OpenSpellPanel(&state), 1,
              "Zokathra opens spell panel");
    ASSERT_EQ(M11_GameView_EnterRune(&state, 0), 1,
              "Zokathra enters Lo power rune");
    ASSERT_EQ(M11_GameView_EnterRune(&state, 5), 1,
              "Zokathra enters Zo element rune");
    ASSERT_EQ(M11_GameView_EnterRune(&state, 2), 1,
              "Zokathra enters Kath form rune");
    ASSERT_EQ(M11_GameView_EnterRune(&state, 4), 1,
              "Zokathra enters Ra class rune");
    ASSERT_EQ(M11_GameView_CastSpell(&state), 1,
              "Zokathra spell casts");

    ASSERT_EQ(junks[0].type, 12,
              "F0166 preserves the junk still owned by a container chain");
    ASSERT_EQ(junks[0].next, THING_ENDOFLIST,
              "container child raw/decoded ownership link remains intact");
    ASSERT_EQ(containers[0].slot, make_thing(THING_TYPE_JUNK, 0),
              "F0166 leaves the container contents chain unchanged");
    ASSERT_EQ(rawContainerData[2], (unsigned char)(make_thing(THING_TYPE_JUNK, 0) & 0xffu),
              "F0166 preserves the raw container child reference");
    ASSERT_EQ(rawContainerData[3], (unsigned char)(make_thing(THING_TYPE_JUNK, 0) >> 8),
              "F0166 preserves the raw container child reference high byte");
    ASSERT_EQ(junks[1].type, 51,
              "Zokathra materializes source C51 junk type");
    ASSERT_EQ(junks[1].next, THING_ENDOFLIST,
              "Zokathra materialized junk is unlinked in hand");
    ASSERT_EQ(state.world.party.champions[0]
                  .inventory[CHAMPION_SLOT_HAND_LEFT],
              make_thing(THING_TYPE_JUNK, 1),
              "Zokathra prioritizes ready hand");
    ASSERT_EQ(rawJunkData[0], 0xFE,
              "container-owned raw junk Next remains source end-of-list");
    ASSERT_EQ(rawJunkData[1], 0xFF,
              "container-owned raw junk high Next byte remains unchanged");
    ASSERT_EQ(rawJunkData[4], 0xFE,
              "Zokathra raw junk next low byte is end-of-list");
    ASSERT_EQ(rawJunkData[5], 0xFF,
              "Zokathra raw junk next high byte is end-of-list");
    ASSERT_EQ(rawJunkData[6], 51,
              "Zokathra raw junk type byte is C51");
    ASSERT_EQ(dm1_v1_dungeon_get_object_type_pc34(
                  &things, make_thing(THING_TYPE_JUNK, 1)), 197,
              "F0032 resolves the allocated Zokathra to source object type 197");
    sawSpellEffect = 0;
    for (i = 0; i < state.lastTickResult.emissionCount; ++i) {
        if (state.lastTickResult.emissions[i].kind == EMIT_SPELL_EFFECT &&
            state.lastTickResult.emissions[i].payload[1] ==
                C3_SPELL_KIND_OTHER_COMPAT &&
            state.lastTickResult.emissions[i].payload[2] ==
                C7_SPELL_TYPE_OTHER_ZOKATHRA_COMPAT &&
            EMIT_SPELL_EFFECT_UNPACK_SKILL(
                state.lastTickResult.emissions[i].payload[3]) ==
                DM1_SKILL_IDX_WIZARD) {
            spellXp = EMIT_SPELL_EFFECT_UNPACK_XP(
                state.lastTickResult.emissions[i].payload[3]);
            sawSpellEffect = 1;
        }
    }
    ASSERT_EQ(sawSpellEffect, 1,
              "Zokathra emits committed other-spell effect");
    ASSERT_EQ(state.world.lifecycle.champions[0]
                  .skills20[DM1_SKILL_IDX_SWING].experience,
              swingXpBefore,
              "Zokathra cast does not award pre-emission Swing XP");
    ASSERT_EQ(state.world.lifecycle.champions[0]
                  .skills20[DM1_SKILL_IDX_FIGHTER].experience,
              fighterXpBefore,
              "Zokathra cast does not propagate pre-emission Fighter XP");
    ASSERT_EQ(state.world.lifecycle.champions[0]
                  .skills20[DM1_SKILL_IDX_FIRE].experience,
              fireXpBefore,
              "Zokathra cast does not reroute G0487 Wizard XP to Fire");
    ASSERT_EQ(state.world.lifecycle.champions[0]
                  .skills20[DM1_SKILL_IDX_WIZARD].experience,
              wizardXpBefore + spellXp,
              "Zokathra cast applies exact F0412 Wizard spell XP");
}

static void test_amalgam_c016_exchange_after_c017_unlink_compact_sft(void) {
    static M11_GameViewState state;
    struct DungeonDatState_Compat dungeon;
    struct DungeonMapDesc_Compat maps[1];
    struct DungeonMapTiles_Compat tiles[1];
    struct DungeonThings_Compat things;
    struct DungeonSensor_Compat sensors[536];
    struct DungeonWeapon_Compat weapons[104];
    struct DungeonJunk_Compat junks[2];
    unsigned char squareData[9];
    unsigned short squareFirstThings[1];
    unsigned short columnsCumulativeSquareFirstThingCount[3] = {0, 0, 1};
    unsigned char rawSensors[536 * 8];
    unsigned char rawWeapons[104 * 4];
    unsigned char rawJunks[2 * 4];
    unsigned char framebuffer[320 * 200 * 4];
    const unsigned short c000 = 0x8c93u;
    const unsigned short c016 = 0x8c92u;
    const unsigned short c017 = 0x8e17u;
    const unsigned short completeStaff = 0x9450u;
    const unsigned short baseStaff = 0x1467u;
    const unsigned short plasma = 0xa801u;
    unsigned short reusedSensor;
    int x, y, w, h;
    int wallBaseOwners = 0;
    int wallCompleteOwners = 0;
    int partyBaseOwners = 0;
    int partyCompleteOwners = 0;
    int wallWalk = 0;
    unsigned short wallThing;
    M11_GameInputResult input;
    int i;

    seed_state(&state, 100, 70400);
    memset(&dungeon, 0, sizeof(dungeon));
    memset(maps, 0, sizeof(maps));
    memset(tiles, 0, sizeof(tiles));
    memset(&things, 0, sizeof(things));
    memset(squareData, 0, sizeof(squareData));
    memset(squareFirstThings, 0xff, sizeof(squareFirstThings));
    memset(sensors, 0, sizeof(sensors));
    memset(rawSensors, 0xff, sizeof(rawSensors));
    memset(weapons, 0, sizeof(weapons));
    memset(rawWeapons, 0xff, sizeof(rawWeapons));
    memset(junks, 0, sizeof(junks));
    memset(rawJunks, 0xff, sizeof(rawJunks));

    /* A real PC34-style compact SFT: only the wall square has an entry.
     * The cumulative array is column metadata, not a dense per-square table.
     * Map storage is column-major, so the north wall is square (1*3 + 1). */
    for (i = 0; i < 9; ++i)
        squareData[i] = square_for_test(DUNGEON_ELEMENT_CORRIDOR, 0);
    squareData[4] = square_for_test(
        DUNGEON_ELEMENT_WALL, DUNGEON_SQUARE_MASK_THING_LIST);
    squareFirstThings[0] = c000;
    dungeon.loaded = 1;
    dungeon.tilesLoaded = 1;
    dungeon.header.mapCount = 1;
    dungeon.header.squareFirstThingCount = 1;
    dungeon.header.thingCounts[THING_TYPE_SENSOR] = 536;
    dungeon.header.thingCounts[THING_TYPE_WEAPON] = 104;
    dungeon.header.thingCounts[THING_TYPE_JUNK] = 2;
    dungeon.maps = maps;
    dungeon.tiles = tiles;
    dungeon.columnsCumulativeSquareFirstThingCount =
        columnsCumulativeSquareFirstThingCount;
    dungeon.dungeonColumnCount = 3;
    maps[0].width = 3;
    maps[0].height = 3;
    tiles[0].squareData = squareData;
    tiles[0].squareCount = 9;

    /* Raw and decoded sensor records agree for the complete Amalgam chain:
     * inactive C000, once-only C016/data 27, then C017/data 197. All three
     * are cell 2, the north-facing wall surface seen from party direction 0. */
    for (i = 0; i < 536; ++i)
        sensors[i].next = THING_ENDOFLIST;
    sensors[147].next = c016;
    sensors[147].onceOnly = 1;
    sensors[147].effect = 0;
    sensors[147].value = 1;
    sensors[147].localEffect = 1;
    sensors[147].ornamentOrdinal = 8;
    sensors[146].next = c017;
    sensors[146].sensorType = 16;
    sensors[146].sensorData = 27;
    sensors[146].onceOnly = 1;
    sensors[146].effect = 0; /* Original sensor effect: SET. */
    sensors[146].value = 1;
    sensors[146].localEffect = 1;
    sensors[146].targetCell = 1;
    sensors[146].localMultiple = 1;
    sensors[146].ornamentOrdinal = 9;
    sensors[535].next = completeStaff;
    sensors[535].sensorType = 17;
    sensors[535].sensorData = 197;
    sensors[535].effect = 0; /* Original sensor effect: SET. */
    sensors[535].value = 1;
    sensors[535].localEffect = 1;
    sensors[535].ornamentOrdinal = 10;
    for (i = 0; i < 536; ++i) {
        unsigned char* raw = rawSensors + i * 8;
        unsigned short typeData = (unsigned short)(
            sensors[i].sensorType | (sensors[i].sensorData << 7));
        unsigned short flags = (unsigned short)(
            (sensors[i].onceOnly << 2) |
            (sensors[i].effect << 3) |
            (sensors[i].value << 7) |
            (sensors[i].localEffect << 11) |
            (sensors[i].ornamentOrdinal << 12));
        raw[0] = (unsigned char)(sensors[i].next & 0xffu);
        raw[1] = (unsigned char)(sensors[i].next >> 8);
        raw[2] = (unsigned char)(typeData & 0xffu);
        raw[3] = (unsigned char)(typeData >> 8);
        raw[4] = (unsigned char)(flags & 0xffu);
        raw[5] = (unsigned char)(flags >> 8);
        raw[6] = (unsigned char)(sensors[i].targetCell << 4);
        raw[7] = 0;
    }

    /* Weapon 80 is the original complete Firestaff (subtype 45/icon 28);
     * weapon 103 is the carried base Firestaff (subtype 7/icon 27). */
    for (i = 0; i < 104; ++i)
        weapons[i].next = THING_ENDOFLIST;
    weapons[80].type = 45;
    weapons[103].type = 7;
    for (i = 0; i < 104; ++i) {
        rawWeapons[i * 4] = (unsigned char)(weapons[i].next & 0xffu);
        rawWeapons[i * 4 + 1] = (unsigned char)(weapons[i].next >> 8);
        rawWeapons[i * 4 + 2] = weapons[i].type;
        rawWeapons[i * 4 + 3] = 0;
    }
    junks[0].next = THING_ENDOFLIST;
    junks[1].next = THING_ENDOFLIST;
    junks[1].type = 51;
    rawJunks[0] = rawJunks[4] = 0xfeu;
    rawJunks[1] = rawJunks[5] = 0xffu;
    rawJunks[6] = 51;
    rawJunks[7] = 0;

    things.loaded = 1;
    things.squareFirstThings = squareFirstThings;
    things.squareFirstThingCount = 1;
    things.sensors = sensors;
    things.sensorCount = things.thingCounts[THING_TYPE_SENSOR] = 536;
    things.weapons = weapons;
    things.weaponCount = things.thingCounts[THING_TYPE_WEAPON] = 104;
    things.junks = junks;
    things.junkCount = things.thingCounts[THING_TYPE_JUNK] = 2;
    things.rawThingData[THING_TYPE_SENSOR] = rawSensors;
    things.rawThingData[THING_TYPE_WEAPON] = rawWeapons;
    things.rawThingData[THING_TYPE_JUNK] = rawJunks;

    state.active = 1;
    state.sourceKind = M11_GAME_SOURCE_DIRECT_DUNGEON;
    strcpy(state.sourceId, "dm1");
    state.world.dungeon = &dungeon;
    state.world.things = &things;
    state.world.party.championCount = 1;
    state.world.party.activeChampionIndex = 0;
    state.world.party.mapIndex = state.world.partyMapIndex = 0;
    state.world.party.mapX = 1;
    state.world.party.mapY = 2;
    state.world.party.direction = 0;
    state.world.party.champions[0].direction = 0;
    state.world.party.champions[0].present = 1;
    ASSERT_EQ(M11_GameView_SetV1LeaderHandObject(&state, plasma), 1,
              "synthetic authentic-chain fixture starts with the actual Zokathra icon in leader cursor");

    ASSERT_EQ(F0510_DUNGEON_GetSquareFirstThingIndex_Compat(
                  &dungeon, 0, 1, 1), 0,
              "Amalgam wall resolves through the compact column-prefix SFT path");
    ASSERT_EQ(F0511_DUNGEON_GetSquareFirstThing_Compat(
                  &dungeon, &things, 0, 1, 1), c000,
              "compact wall chain begins at original inactive C000 handle");
    ASSERT_EQ(F0512_DUNGEON_GetThingNext_Compat(&things, c000), c016,
              "C000 links to the original C016 exchanger");
    ASSERT_EQ(F0512_DUNGEON_GetThingNext_Compat(&things, c016), c017,
              "C016 links to the original C017 remover before plasma input");
    ASSERT_EQ(F0512_DUNGEON_GetThingNext_Compat(&things, c017), completeStaff,
              "C017 links to the original complete Firestaff");
    ASSERT_EQ(dm1_v1_dungeon_get_object_type_pc34(&things, baseStaff), 27,
              "base Firestaff resolves to F0032 icon 27");
    ASSERT_EQ(dm1_v1_dungeon_get_object_type_pc34(&things, completeStaff), 28,
              "complete Firestaff resolves to F0032 icon 28");
    ASSERT_EQ(dm1_v1_dungeon_get_object_type_pc34(&things, plasma), 197,
              "Zokathra junk resolves to F0032 icon 197");

    M11_GameView_Draw(&state, framebuffer, 320, 200);
    ASSERT_EQ(M11_GameView_GetD1CWallOrnamentZone(&state, &x, &y, &w, &h), 1,
              "front north wall exposes its rendered D1C ornament zone");
    ASSERT_EQ(w > 0 && h > 0, 1,
              "rendered Amalgam click zone has positive dimensions");
    input = M11_GameView_HandlePointer(&state, x + w / 2,
                                      33 + y + h / 2, 1);
    ASSERT_EQ(input, M11_GAME_INPUT_REDRAW,
              "normal pointer input consumes plasma through C017 on the north wall");
    ASSERT_EQ(M11_GameView_GetV1LeaderHandThing(&state), THING_NONE,
              "C017 consumes the actual cursor-held Zokathra thing");
    ASSERT_EQ(F0511_DUNGEON_GetSquareFirstThing_Compat(
                  &dungeon, &things, 0, 1, 1), c000,
              "C017 unlink preserves the compact wall SFT head");
    ASSERT_EQ(F0512_DUNGEON_GetThingNext_Compat(&things, c000), c016,
              "after C017 removal C000 still links directly to C016");
    ASSERT_EQ(F0512_DUNGEON_GetThingNext_Compat(&things, c016), completeStaff,
              "after C017 removal C016 still links directly to the complete staff");
    /* F0275 unlinks this non-head C017 and retires its raw Next word as FFFF. */
    ASSERT_EQ(sensors[535].next, THING_NONE,
              "ReDMCSB F0275 retires the unlinked C017 record with Next=FFFF");
    ASSERT_EQ(read_u16_le_for_test(rawSensors + 535 * 8), THING_NONE,
              "C017 retirement writes the raw Next word as FFFF");

    ASSERT_EQ(M11_GameView_SetV1LeaderHandObject(&state, baseStaff), 1,
              "fixture supplies the original base Firestaff for the second source click");
    M11_GameView_Draw(&state, framebuffer, 320, 200);
    ASSERT_EQ(M11_GameView_GetD1CWallOrnamentZone(&state, &x, &y, &w, &h), 1,
              "Amalgam wall remains rendered after C017 unlink");
    input = M11_GameView_HandlePointer(&state, x + w / 2,
                                      33 + y + h / 2, 1);
    fprintf(stderr,
            "AMALGAM_C016_POST_C017 input%d cursor%04x C016type%d C016next%04x wallhead%04x tick%u\n",
            input, M11_GameView_GetV1LeaderHandThing(&state),
            sensors[146].sensorType,
            F0512_DUNGEON_GetThingNext_Compat(&things, c016),
            F0511_DUNGEON_GetSquareFirstThing_Compat(
                &dungeon, &things, 0, 1, 1), state.world.gameTick);
    ASSERT_EQ(input, M11_GAME_INPUT_REDRAW,
              "normal pointer input reaches the C016 exchange after C017 unlink");
    ASSERT_EQ(M11_GameView_GetV1LeaderHandThing(&state) & 0x3fffu,
              completeStaff & 0x3fffu,
              "C016 gives the original wall complete Firestaff to the leader");
    /* F0271 applies C016's local CLEAR/rotation after the exchange. The
     * chain rotates from C000->C016 to C016->C000; compare original object
     * identity separately from its wall-cell bits. */
    ASSERT_EQ(F0511_DUNGEON_GetSquareFirstThing_Compat(
                  &dungeon, &things, 0, 1, 1), c016,
              "C016 local CLEAR rotates its disabled sensor to the wall-chain head");
    ASSERT_EQ(F0512_DUNGEON_GetThingNext_Compat(&things, c016), c000,
              "C016 rotation keeps the inactive C000 sensor linked behind it");
    ASSERT_EQ(sensors[146].sensorType, 0,
              "once-only C016 disables after its successful exchange");
    ASSERT_EQ(rawSensors[146 * 8 + 2] & 0x7fu, 0,
              "C016 disabled type is written back to source raw sensor data");
    wallThing = F0512_DUNGEON_GetThingNext_Compat(&things, c000);
    ASSERT_EQ(wallThing & 0x3fffu, baseStaff & 0x3fffu,
              "original base Firestaff is linked after the rotated sensors");
    while (wallThing != THING_ENDOFLIST && wallThing != THING_NONE &&
           wallWalk++ < 8) {
        if ((wallThing & 0x3fffu) == (baseStaff & 0x3fffu)) ++wallBaseOwners;
        if ((wallThing & 0x3fffu) == (completeStaff & 0x3fffu)) ++wallCompleteOwners;
        wallThing = F0512_DUNGEON_GetThingNext_Compat(&things, wallThing);
    }
    partyCompleteOwners = ((M11_GameView_GetV1LeaderHandThing(&state) & 0x3fffu) ==
                           (completeStaff & 0x3fffu));
    partyBaseOwners = ((M11_GameView_GetV1LeaderHandThing(&state) & 0x3fffu) ==
                       (baseStaff & 0x3fffu));
    for (i = 0; i < CHAMPION_SLOT_COUNT; ++i) {
        unsigned short owned = state.world.party.champions[0].inventory[i];
        if ((owned & 0x3fffu) == (completeStaff & 0x3fffu)) ++partyCompleteOwners;
        if ((owned & 0x3fffu) == (baseStaff & 0x3fffu)) ++partyBaseOwners;
    }
    ASSERT_EQ(wallBaseOwners, 1,
              "original base Firestaff has exactly one owner in the wall chain");
    ASSERT_EQ(wallCompleteOwners, 0,
              "complete Firestaff is no longer owned by the wall chain");
    ASSERT_EQ(partyCompleteOwners, 1,
              "complete Firestaff has exactly one party owner in the leader cursor/inventory");
    ASSERT_EQ(partyBaseOwners, 0,
              "original base Firestaff has no duplicate party owner after wall exchange");

    /* DUNGEON.C F0166/F0516 allocates only a record whose raw Next is FFFF.
     * Every other sensor fixture record remains allocated with FFFE, so this
     * verifies that the exact detached C017 slot, rather than an arbitrary
     * unused record, becomes reusable after the source unlink. */
    reusedSensor = F0516_DUNGEON_GetUnusedThing_Compat(
        &things, THING_TYPE_SENSOR, NULL, NULL);
    ASSERT_EQ(reusedSensor & 0x3fffu, c017 & 0x3fffu,
              "F0516 reuses the C017 record retired by the successful wall click");
    ASSERT_EQ(THING_GET_TYPE(reusedSensor), THING_TYPE_SENSOR,
              "F0516 returns the retired slot as a sensor Thing");
    ASSERT_EQ(sensors[535].next, THING_ENDOFLIST,
              "reused C017 slot has a new allocated FFFE Next value");
    ASSERT_EQ(sensors[535].sensorType, 0,
              "F0516 clears the recycled sensor payload before allocation");
    ASSERT_EQ(read_u16_le_for_test(rawSensors + 535 * 8), THING_ENDOFLIST,
              "F0516 raw record now marks the recycled sensor allocated");
}

static void test_failed_practice_spell_awards_shifted_f0412_xp(void) {
    static M11_GameViewState state;
    struct RngState_Compat expectedRng;
    unsigned int seed = 9u;
    int fireXpBefore;
    int wizardXpBefore;
    int manaBefore;
    int liveFireLevel;
    int missingSkillLevels;
    int rng8;
    int expectedXp;

    seed_state(&state, 100, 47);
    (void)F0730_COMBAT_RngInit_Compat(&state.world.masterRng, seed);
    (void)F0730_COMBAT_RngInit_Compat(&expectedRng, seed);
    state.world.party.activeChampionIndex = 0;
    state.world.party.champions[0].mana.current = 100;
    state.world.party.champions[0].mana.maximum = 100;
    state.world.party.champions[0].attributes[CHAMPION_ATTR_WISDOM] = 0;
    state.world.lifecycle.lastCreatureAttackTime = state.world.gameTick;
    fireXpBefore = state.world.lifecycle.champions[0]
                       .skills20[DM1_SKILL_IDX_FIRE].experience;
    wizardXpBefore = state.world.lifecycle.champions[0]
                         .skills20[DM1_SKILL_IDX_WIZARD].experience;
    manaBefore = state.world.party.champions[0].mana.current;
    liveFireLevel =
        M11_GameView_GetSkillLevel(&state, 0, DM1_SKILL_IDX_FIRE);
    missingSkillLevels = 3 + (DM1_POWER_ON + 1) - liveFireLevel;
    rng8 = F0732_COMBAT_RngRandom_Compat(&expectedRng, 8);
    expectedXp = (int)dm1_spell_experience(
                     DM1_POWER_ON + 1, 3, rng8) >> missingSkillLevels;
    /* MENU.C:1839 partial award then CHAMPION.C:883 recent double. */
    expectedXp *= 2;

    ASSERT_EQ(M11_GameView_OpenSpellPanel(&state), 1,
              "failed Fireball opens spell panel");
    ASSERT_EQ(M11_GameView_EnterRune(&state, DM1_POWER_ON), 1,
              "failed Fireball enters On power rune");
    ASSERT_EQ(M11_GameView_EnterRune(&state, DM1_ELEM_FUL), 1,
              "failed Fireball enters Ful element rune");
    ASSERT_EQ(M11_GameView_EnterRune(&state, DM1_CLASS_IR), 1,
              "failed Fireball enters Ir class rune");
    ASSERT_EQ(M11_GameView_CastSpell(&state), 1,
              "failed Fireball handles practice failure");

    ASSERT_STR_EQ(state.inspectTitle, "SPELL FAILED",
                  "practice failure reports spell failure");
    ASSERT_STR_EQ(state.inspectDetail,
                  "HALK NEEDS MORE PRACTICE WITH THIS WIZARD SPELL.",
                  "practice failure retains F0410 champion and base-skill text");
    ASSERT_EQ(dm1_v1_text_get_active_row_count(&state.dm1V1TextMessage), 1,
              "F0410 practice failure reaches one visible C015 row");
    ASSERT_STR_EQ(dm1_v1_text_get_row(
                      &state.dm1V1TextMessage,
                      DM1_V1_MESSAGE_AREA_ROW_COUNT - 1)->text,
                  "HALK NEEDS MORE PRACTICE WITH THIS WIZARD SPELL.",
                  "F0410 practice failure publishes exact visible source text");
    ASSERT_EQ(dm1_v1_text_get_row(
                  &state.dm1V1TextMessage,
                  DM1_V1_MESSAGE_AREA_ROW_COUNT - 1)->color,
              DM1_V1_COLOR_CYAN,
              "F0410 practice failure publishes source C04 cyan");
    ASSERT_EQ(dm1_v1_text_get_row(
                  &state.dm1V1TextMessage,
                  DM1_V1_MESSAGE_AREA_ROW_COUNT - 1)->expirationTime,
              (long)state.world.gameTick +
                  DM1_V1_MESSAGE_ROW_EXPIRATION_TICKS,
              "F0410 visible failure expires 70 ticks after its cast");
    ASSERT_EQ(state.world.party.champions[0].mana.current, manaBefore - 27,
              "F0399 On Ful Ir costs 3+10+14 even when practice fails");
    ASSERT_EQ(state.world.projectiles.count, 0,
              "practice failure does not create a projectile");
    ASSERT_EQ(state.lastTickResult.emissionCount, 0,
              "practice failure does not dispatch CMD_CAST_SPELL");
    ASSERT_EQ(state.spellBuffer.runeCount, 0,
              "practice failure clears spell symbols");
    ASSERT_EQ(state.world.lifecycle.champions[0]
                  .skills20[DM1_SKILL_IDX_FIRE].experience,
              fireXpBefore + expectedXp,
              "practice failure awards shifted F0412 Fire spell XP");
    ASSERT_EQ(state.world.lifecycle.champions[0]
                  .skills20[DM1_SKILL_IDX_WIZARD].experience,
              wizardXpBefore + expectedXp,
              "practice failure propagates shifted Fire spell XP to Wizard");
}

static void test_spellshield_low_mana_halves_disable_and_quarters_xp(void) {
    static M11_GameViewState state;
    DM1_ActionXpRoute route;
    int expectedActionXp;

    seed_state(&state, 100, 11);
    state.world.party.champions[0].mana.current = 2;
    state.world.party.champions[0].mana.maximum = 10;
    state.world.lifecycle.lastCreatureAttackTime = state.world.gameTick;

    ASSERT_EQ(dm1_v1_action_xp_route(DM1_ACTION_SPELLSHIELD, &route), 1,
              "SPELLSHIELD has a source G0496/G0497 route");
    if (!route.valid) return;
    expectedActionXp = route.experienceGain >> 2;

    ASSERT_EQ(M11_GameView_TriggerNonMeleeActionByIndex(
                  &state, 0, DM1_ACTION_SPELLSHIELD),
              0,
              "low-mana SPELLSHIELD returns false through F0403/F0407");
    ASSERT_EQ(state.world.party.champions[0].mana.current, 0,
              "low-mana SPELLSHIELD consumes remaining mana through F0403");
    ASSERT_EQ(state.world.magic.spellShieldDefense, 4,
              "low-mana SPELLSHIELD still adds half-tick F0403 defense");
    ASSERT_EQ(state.world.magic.fireShieldDefense, 0,
              "SPELLSHIELD does not modify fire shield defense");
    ASSERT_EQ(state.actionDisabledTicks[0],
              action_disabled_ticks_for_test(DM1_ACTION_SPELLSHIELD) >> 1,
              "F0407 halves SPELLSHIELD disabled ticks when F0403 fails");
    ASSERT_EQ(state.actionDisabledIndex[0], DM1_ACTION_SPELLSHIELD,
              "failed SPELLSHIELD still records disabled action index");
    ASSERT_EQ(route.skillIndex, 15,
              "SPELLSHIELD routes source G0496 XP to skill 15");
    ASSERT_EQ(state.world.lifecycle.champions[0]
                  .skills20[route.skillIndex].experience,
              expectedActionXp,
              "F0407 quarters SPELLSHIELD G0497 XP when F0403 fails");
    ASSERT_EQ(state.world.lifecycle.champions[0]
                  .skills20[route.baseSkillIndex].experience,
              expectedActionXp,
              "F0304 propagates quartered SPELLSHIELD XP to base skill");
}

static void test_fireshield_low_mana_schedules_c78_failure_tail(void) {
    static M11_GameViewState state;
    struct DungeonThings_Compat things;
    struct DungeonWeapon_Compat weapons[1];
    DM1_ActionXpRoute route;
    unsigned short chargedThing;
    int expectedActionXp;
    int expiryIndex = -1;
    int i;

    seed_state(&state, 100, 12);
    memset(&things, 0, sizeof(things));
    memset(weapons, 0, sizeof(weapons));
    things.loaded = 1;
    things.weapons = weapons;
    things.weaponCount = 1;
    state.world.things = &things;
    chargedThing = make_thing(THING_TYPE_WEAPON, 0);
    weapons[0].chargeCount = 3;
    state.world.party.champions[0].inventory[CHAMPION_SLOT_ACTION_HAND] =
        chargedThing;
    state.world.party.champions[0].mana.current = 2;
    state.world.party.champions[0].mana.maximum = 10;
    state.world.lifecycle.lastCreatureAttackTime = state.world.gameTick;

    ASSERT_EQ(dm1_v1_action_xp_route(DM1_ACTION_FIRESHIELD, &route), 1,
              "FIRESHIELD has a source G0496/G0497 route");
    if (!route.valid) return;
    expectedActionXp = route.experienceGain >> 2;

    ASSERT_EQ(M11_GameView_TriggerNonMeleeActionByIndex(
                  &state, 0, DM1_ACTION_FIRESHIELD),
              0,
              "low-mana FIRESHIELD returns false through F0403/F0407");
    ASSERT_EQ(state.world.party.champions[0].mana.current, 0,
              "low-mana FIRESHIELD consumes remaining mana through F0403");
    ASSERT_EQ(state.world.magic.spellShieldDefense, 0,
              "FIRESHIELD does not modify spell shield defense on failure");
    ASSERT_EQ(state.world.magic.fireShieldDefense, 4,
              "low-mana FIRESHIELD still adds half-tick F0403 defense");
    for (i = 0; i < state.world.timeline.count; ++i) {
        if (state.world.timeline.events[i].kind == TIMELINE_EVENT_STATUS_TIMEOUT &&
            state.world.timeline.events[i].aux0 == LIFECYCLE_STATUS_FIRE_SHIELD) {
            expiryIndex = i;
            break;
        }
    }
    ASSERT_EQ(expiryIndex >= 0, 1,
              "low-mana FIRESHIELD schedules C78 shield expiry event");
    if (expiryIndex >= 0) {
        ASSERT_EQ(state.world.timeline.events[expiryIndex].fireAtTick, 12 + 140,
                  "low-mana C78 expiry uses half of the 280-tick source duration");
        ASSERT_EQ(state.world.timeline.events[expiryIndex].aux1, 4,
                  "low-mana C78 expiry carries half-duration defense");
    }
    ASSERT_EQ(weapons[0].chargeCount, 3,
              "failed FIRESHIELD does not decrement action-hand charges");
    ASSERT_EQ(state.actionDisabledTicks[0],
              action_disabled_ticks_for_test(DM1_ACTION_FIRESHIELD) >> 1,
              "F0407 halves FIRESHIELD disabled ticks when F0403 fails");
    ASSERT_EQ(state.actionDisabledIndex[0], DM1_ACTION_FIRESHIELD,
              "failed FIRESHIELD still records disabled action index");
    ASSERT_EQ(state.world.lifecycle.champions[0]
                  .skills20[route.skillIndex].experience,
              expectedActionXp,
              "F0407 quarters FIRESHIELD G0497 XP when F0403 fails");
    ASSERT_EQ(state.world.lifecycle.champions[0]
                  .skills20[route.baseSkillIndex].experience,
              expectedActionXp,
              "F0304 propagates quartered FIRESHIELD XP to base skill");
}

static void test_spellshield_success_consumes_mana_charges_and_full_xp(void) {
    static M11_GameViewState state;
    struct DungeonThings_Compat things;
    struct DungeonWeapon_Compat weapons[1];
    DM1_ActionXpRoute route;
    unsigned short chargedThing;
    uint32_t expiryTick = 0;
    int expiryIndex = -1;
    int i;
    int guard;

    seed_state(&state, 100, 13);
    memset(&things, 0, sizeof(things));
    memset(weapons, 0, sizeof(weapons));
    things.loaded = 1;
    things.weapons = weapons;
    things.weaponCount = 1;
    state.world.things = &things;
    chargedThing = make_thing(THING_TYPE_WEAPON, 0);
    weapons[0].chargeCount = 3;
    state.world.party.champions[0].inventory[CHAMPION_SLOT_ACTION_HAND] =
        chargedThing;
    state.world.party.champions[0].mana.current = 9;
    state.world.party.champions[0].mana.maximum = 10;
    state.world.lifecycle.lastCreatureAttackTime = state.world.gameTick;

    ASSERT_EQ(dm1_v1_action_xp_route(DM1_ACTION_SPELLSHIELD, &route), 1,
              "SPELLSHIELD has a source G0496/G0497 route for success");
    if (!route.valid) return;

    ASSERT_EQ(M11_GameView_TriggerNonMeleeActionByIndex(
                  &state, 0, DM1_ACTION_SPELLSHIELD),
              1,
              "full-mana SPELLSHIELD succeeds through F0403/F0407");
    ASSERT_EQ(state.world.party.champions[0].mana.current, 5,
              "successful SPELLSHIELD consumes four mana through F0403");
    ASSERT_EQ(state.world.magic.spellShieldDefense, 8,
              "successful SPELLSHIELD adds 280>>5 F0403 defense");
    for (i = 0; i < state.world.timeline.count; ++i) {
        if (state.world.timeline.events[i].kind == TIMELINE_EVENT_STATUS_TIMEOUT &&
            state.world.timeline.events[i].aux0 == LIFECYCLE_STATUS_SPELL_SHIELD) {
            expiryIndex = i;
            break;
        }
    }
    ASSERT_EQ(expiryIndex >= 0, 1,
              "successful SPELLSHIELD schedules C77 shield expiry event");
    if (expiryIndex >= 0) {
        expiryTick = state.world.timeline.events[expiryIndex].fireAtTick;
        ASSERT_EQ(state.world.timeline.events[expiryIndex].aux1, 8,
                  "C77 expiry event carries the applied F0403 defense");
        ASSERT_EQ(expiryTick, 13 + 280,
                  "C77 expiry event fires at source GameTime + ticks");
    }
    ASSERT_EQ(weapons[0].chargeCount, 2,
              "successful SPELLSHIELD decrements action-hand charges through F0405");
    ASSERT_EQ(state.actionDisabledTicks[0],
              action_disabled_ticks_for_test(DM1_ACTION_SPELLSHIELD) - 1,
              "successful SPELLSHIELD C11=T+D, post-End time T+1");
    ASSERT_EQ(state.world.lifecycle.champions[0]
                  .skills20[route.skillIndex].experience,
              route.experienceGain,
              "successful SPELLSHIELD awards full G0497 XP through F0304");
    ASSERT_EQ(state.world.lifecycle.champions[0]
                  .skills20[route.baseSkillIndex].experience,
              route.experienceGain,
              "successful SPELLSHIELD propagates full G0497 XP to base skill");
    guard = 0;
    while (expiryTick > 0 && state.world.gameTick <= expiryTick && guard++ < 400) {
        (void)M11_GameView_AdvanceIdleTick(&state);
    }
    ASSERT_EQ(state.world.gameTick >= expiryTick, 1,
              "idle ticks reach the scheduled SPELLSHIELD expiry");
    ASSERT_EQ(state.world.magic.spellShieldDefense, 0,
              "C77 timeline dispatch subtracts expired spell shield defense");
}

static void test_fireshield_success_schedules_c78_and_expires(void) {
    static M11_GameViewState state;
    struct DungeonThings_Compat things;
    struct DungeonWeapon_Compat weapons[1];
    DM1_ActionXpRoute route;
    unsigned short chargedThing;
    uint32_t expiryTick = 0;
    int expiryIndex = -1;
    int i;
    int guard;

    seed_state(&state, 100, 17);
    memset(&things, 0, sizeof(things));
    memset(weapons, 0, sizeof(weapons));
    things.loaded = 1;
    things.weapons = weapons;
    things.weaponCount = 1;
    state.world.things = &things;
    chargedThing = make_thing(THING_TYPE_WEAPON, 0);
    weapons[0].chargeCount = 4;
    state.world.party.champions[0].inventory[CHAMPION_SLOT_ACTION_HAND] =
        chargedThing;
    state.world.party.champions[0].mana.current = 10;
    state.world.party.champions[0].mana.maximum = 10;
    state.world.lifecycle.lastCreatureAttackTime = state.world.gameTick;

    ASSERT_EQ(dm1_v1_action_xp_route(DM1_ACTION_FIRESHIELD, &route), 1,
              "FIRESHIELD has a source G0496/G0497 route for success");
    if (!route.valid) return;

    ASSERT_EQ(M11_GameView_TriggerNonMeleeActionByIndex(
                  &state, 0, DM1_ACTION_FIRESHIELD),
              1,
              "full-mana FIRESHIELD succeeds through F0403/F0407");
    ASSERT_EQ(state.world.party.champions[0].mana.current, 6,
              "successful FIRESHIELD consumes four mana through F0403");
    ASSERT_EQ(state.world.magic.spellShieldDefense, 0,
              "FIRESHIELD does not modify spell shield defense");
    ASSERT_EQ(state.world.magic.fireShieldDefense, 8,
              "successful FIRESHIELD adds 280>>5 F0403 defense");
    for (i = 0; i < state.world.timeline.count; ++i) {
        if (state.world.timeline.events[i].kind == TIMELINE_EVENT_STATUS_TIMEOUT &&
            state.world.timeline.events[i].aux0 == LIFECYCLE_STATUS_FIRE_SHIELD) {
            expiryIndex = i;
            break;
        }
    }
    ASSERT_EQ(expiryIndex >= 0, 1,
              "successful FIRESHIELD schedules C78 shield expiry event");
    if (expiryIndex >= 0) {
        expiryTick = state.world.timeline.events[expiryIndex].fireAtTick;
        ASSERT_EQ(state.world.timeline.events[expiryIndex].aux1, 8,
                  "C78 expiry event carries the applied F0403 defense");
        ASSERT_EQ(expiryTick, 17 + 280,
                  "C78 expiry event fires at source GameTime + ticks");
    }
    ASSERT_EQ(weapons[0].chargeCount, 3,
              "successful FIRESHIELD decrements action-hand charges through F0405");
    ASSERT_EQ(state.world.lifecycle.champions[0]
                  .skills20[route.skillIndex].experience,
              route.experienceGain,
              "successful FIRESHIELD awards full G0497 XP through F0304");
    guard = 0;
    while (expiryTick > 0 && state.world.gameTick <= expiryTick && guard++ < 400) {
        (void)M11_GameView_AdvanceIdleTick(&state);
    }
    ASSERT_EQ(state.world.gameTick >= expiryTick, 1,
              "idle ticks reach the scheduled FIRESHIELD expiry");
    ASSERT_EQ(state.world.magic.fireShieldDefense, 0,
              "C78 timeline dispatch subtracts expired fire shield defense");
    ASSERT_EQ(state.world.magic.spellShieldDefense, 0,
              "C78 expiry leaves spell shield defense unchanged");
}

static void test_spellshield_high_defense_quarters_new_event_defense(void) {
    static M11_GameViewState state;
    uint32_t expiryTick = 0;
    int expiryIndex = -1;
    int i;
    int guard;

    seed_state(&state, 100, 19);
    state.world.party.champions[0].mana.current = 8;
    state.world.party.champions[0].mana.maximum = 10;
    state.world.magic.spellShieldDefense = 51;
    state.world.lifecycle.lastCreatureAttackTime = state.world.gameTick;

    ASSERT_EQ(M11_GameView_TriggerNonMeleeActionByIndex(
                  &state, 0, DM1_ACTION_SPELLSHIELD),
              1,
              "high-defense SPELLSHIELD still succeeds through F0403");
    ASSERT_EQ(state.world.party.champions[0].mana.current, 4,
              "high-defense SPELLSHIELD consumes four mana through F0403");
    ASSERT_EQ(state.world.magic.spellShieldDefense, 53,
              "F0403 quarters only the new defense when existing spell shield is >50");
    for (i = 0; i < state.world.timeline.count; ++i) {
        if (state.world.timeline.events[i].kind == TIMELINE_EVENT_STATUS_TIMEOUT &&
            state.world.timeline.events[i].aux0 == LIFECYCLE_STATUS_SPELL_SHIELD) {
            expiryIndex = i;
            break;
        }
    }
    ASSERT_EQ(expiryIndex >= 0, 1,
              "high-defense SPELLSHIELD schedules C77 expiry event");
    if (expiryIndex >= 0) {
        expiryTick = state.world.timeline.events[expiryIndex].fireAtTick;
        ASSERT_EQ(state.world.timeline.events[expiryIndex].aux1, 2,
                  "C77 high-defense expiry event carries quartered new defense");
        ASSERT_EQ(expiryTick, 19 + 280,
                  "C77 high-defense expiry event still uses full source ticks");
    }
    guard = 0;
    while (expiryTick > 0 && state.world.gameTick <= expiryTick && guard++ < 400) {
        (void)M11_GameView_AdvanceIdleTick(&state);
    }
    ASSERT_EQ(state.world.magic.spellShieldDefense, 51,
              "C77 expiry subtracts only the quartered high-defense event amount");
}

static void test_shoot_no_ammunition_clears_action_xp_but_keeps_tail(void) {
    static M11_GameViewState state;
    struct DungeonThings_Compat things;
    struct DungeonWeapon_Compat weapons[1];
    unsigned char actions[3];
    DM1_ActionXpRoute route;

    seed_state(&state, 80, 23);
    memset(&things, 0, sizeof(things));
    memset(weapons, 0, sizeof(weapons));
    weapons[0].type = 25; /* Bow: ObjectInfo ActionSet 27 -> SHOOT. */
    things.loaded = 1;
    things.weapons = weapons;
    things.weaponCount = 1;
    state.world.things = &things;
    state.world.lifecycle.lastCreatureAttackTime = state.world.gameTick;
    state.world.party.champions[0].inventory[CHAMPION_SLOT_ACTION_HAND] =
        make_thing(THING_TYPE_WEAPON, 0);
    state.world.party.champions[0].inventory[CHAMPION_SLOT_HAND_LEFT] =
        THING_NONE;

    ASSERT_EQ(M11_GameView_SetActingChampion(&state, 0), 1,
              "bow champion opens SHOOT action menu");
    ASSERT_EQ(M11_GameView_GetActingActionIndices(&state, actions), 1,
              "bow action menu resolves source action set");
    ASSERT_EQ(actions[0], DM1_ACTION_SHOOT,
              "bow action set exposes SHOOT in row 0");
    ASSERT_EQ(dm1_v1_action_xp_route(DM1_ACTION_SHOOT, &route), 1,
              "SHOOT has a source G0496/G0497 route");

    ASSERT_EQ(M11_GameView_TriggerActionRow(&state, 0), 0,
              "SHOOT without ready-hand ammunition returns F0407 failure");
    ASSERT_EQ(M11_GameView_GetProjectileCount(&state), 0,
              "SHOOT without ammunition creates no projectile");
    ASSERT_EQ(state.world.party.champions[0]
                  .inventory[CHAMPION_SLOT_HAND_LEFT],
              THING_NONE,
              "SHOOT failure leaves ready hand empty");
    ASSERT_EQ(state.actionDisabledTicks[0],
              action_disabled_ticks_for_test(DM1_ACTION_SHOOT),
              "SHOOT failure keeps the common full disabled-tick tail");
    ASSERT_EQ(state.actionDisabledIndex[0], DM1_ACTION_SHOOT,
              "SHOOT failure records SHOOT as the disabled action");
    ASSERT_EQ(state.world.lifecycle.champions[0]
                  .skills20[route.skillIndex].experience,
              0,
              "F0407 no-ammunition SHOOT clears G0497 Shoot XP");
    ASSERT_EQ(state.world.lifecycle.champions[0]
                  .skills20[route.baseSkillIndex].experience,
              0,
              "F0407 no-ammunition SHOOT clears propagated Ninja XP");
    ASSERT_EQ(M11_GameView_GetActingChampionOrdinal(&state), 0,
              "F0391 clears acting champion after SHOOT failure");
}

static void test_direct_shoot_no_ammunition_clears_action_xp(void) {
    static M11_GameViewState state;
    struct DungeonThings_Compat things;
    struct DungeonWeapon_Compat weapons[1];
    DM1_ActionXpRoute route;

    seed_state(&state, 80, 24);
    memset(&things, 0, sizeof(things));
    memset(weapons, 0, sizeof(weapons));
    weapons[0].type = 25; /* Bow: ObjectInfo ActionSet 27 -> SHOOT. */
    things.loaded = 1;
    things.weapons = weapons;
    things.weaponCount = 1;
    state.world.things = &things;
    state.world.lifecycle.lastCreatureAttackTime = state.world.gameTick;
    state.world.party.champions[0].inventory[CHAMPION_SLOT_ACTION_HAND] =
        make_thing(THING_TYPE_WEAPON, 0);
    state.world.party.champions[0].inventory[CHAMPION_SLOT_HAND_LEFT] =
        THING_NONE;

    ASSERT_EQ(dm1_v1_action_xp_route(DM1_ACTION_SHOOT, &route), 1,
              "direct SHOOT fixture has a source G0496/G0497 route");

    ASSERT_EQ(M11_GameView_TriggerNonMeleeActionByIndex(
                  &state, 0, DM1_ACTION_SHOOT),
              0,
              "direct SHOOT without ammunition returns F0407 failure");
    ASSERT_EQ(M11_GameView_GetProjectileCount(&state), 0,
              "direct SHOOT without ammunition creates no projectile");
    ASSERT_EQ(state.actionDisabledTicks[0],
              action_disabled_ticks_for_test(DM1_ACTION_SHOOT),
              "direct SHOOT failure keeps the common disabled-tick tail");
    ASSERT_EQ(state.actionDisabledIndex[0], DM1_ACTION_SHOOT,
              "direct SHOOT failure records SHOOT as disabled action");
    ASSERT_EQ(state.world.lifecycle.champions[0]
                  .skills20[route.skillIndex].experience,
              0,
              "direct F0407 no-ammunition SHOOT clears G0497 Shoot XP");
    ASSERT_EQ(state.world.lifecycle.champions[0]
                  .skills20[route.baseSkillIndex].experience,
              0,
              "direct F0407 no-ammunition SHOOT clears propagated Ninja XP");
    ASSERT_EQ(M11_GameView_GetActingChampionOrdinal(&state), 0,
              "direct SHOOT failure clears acting champion");
}

static void test_shoot_action_uses_champion_cell_for_f0326_launch(void) {
    static M11_GameViewState state;
    struct DungeonThings_Compat things;
    struct DungeonWeapon_Compat weapons[3];
    unsigned char rawWeapons[3][4];
    unsigned char actions[3];
    unsigned short bowThing;
    unsigned short arrowThing;
    unsigned short quiverArrowThing;
    int i;

    seed_state(&state, 80, 29);
    memset(&things, 0, sizeof(things));
    memset(weapons, 0, sizeof(weapons));
    memset(rawWeapons, 0, sizeof(rawWeapons));
    weapons[0].type = 25; /* Bow: class 20, kinetic 50, shoot attack 50. */
    weapons[1].type = 27; /* Arrow: class 10, kinetic 10. */
    weapons[2].type = 27; /* Arrow: compatible quiver refill candidate. */
    things.loaded = 1;
    things.weapons = weapons;
    things.weaponCount = 3;
    things.rawThingData[THING_TYPE_WEAPON] = &rawWeapons[0][0];
    things.thingCounts[THING_TYPE_WEAPON] = 3;
    rawWeapons[0][2] = 25; /* F0158 source WEAPON.Type: bow. */
    rawWeapons[1][2] = 27; /* F0158 source WEAPON.Type: arrow. */
    rawWeapons[2][2] = 27; /* F0158 source WEAPON.Type: quiver arrow. */
    state.world.things = &things;
    state.world.party.direction = 1;
    state.world.party.champions[0].cell = 2;
    state.world.party.champions[0].direction = 3;
    state.world.lifecycle.lastCreatureAttackTime = state.world.gameTick;
    bowThing = make_thing(THING_TYPE_WEAPON, 0);
    arrowThing = make_thing(THING_TYPE_WEAPON, 1);
    quiverArrowThing = make_thing(THING_TYPE_WEAPON, 2);
    state.world.party.champions[0].inventory[CHAMPION_SLOT_ACTION_HAND] =
        bowThing;
    state.world.party.champions[0].inventory[CHAMPION_SLOT_HAND_LEFT] =
        arrowThing;
    state.world.party.champions[0].inventory[CHAMPION_SLOT_QUIVER_1] =
        quiverArrowThing;

    ASSERT_EQ(M11_GameView_SetActingChampion(&state, 0), 1,
              "bow champion opens SHOOT action menu");
    ASSERT_EQ(M11_GameView_GetActingActionIndices(&state, actions), 1,
              "bow action menu resolves source action set");
    ASSERT_EQ(actions[0], DM1_ACTION_SHOOT,
              "bow action set exposes SHOOT in row 0");

    ASSERT_EQ(M11_GameView_TriggerActionRow(&state, 0), 1,
              "SHOOT with ready-hand arrow succeeds");
    ASSERT_EQ(M11_GameView_GetProjectileCount(&state), 1,
              "SHOOT creates one projectile");
    ASSERT_EQ(state.world.party.champions[0].direction, 1,
              "SHOOT mirrors F0406 champion direction to party direction");
    ASSERT_EQ(state.world.projectiles.entries[0].cell, 2,
              "SHOOT launch cell follows F0326 champion Cell formula");
    ASSERT_EQ(state.world.projectiles.entries[0].direction, 1,
              "SHOOT keeps projectile direction at party direction");
    ASSERT_EQ(state.world.projectiles.entries[0].reserved1, arrowThing,
              "SHOOT projectile carries the removed ready-hand arrow Thing");
    ASSERT_EQ(state.world.projectiles.entries[0].kineticEnergy, 60,
              "SHOOT combines launcher and ammunition kinetic energy");
    ASSERT_EQ(state.world.projectiles.entries[0].attack, 102,
              "SHOOT uses F0407 shoot attack with source Shoot skill level");
    ASSERT_EQ(state.world.projectiles.entries[0].launcherStrength, 102,
              "SHOOT carries F0407 attack into F0217 kinetic pass-through strength");
    ASSERT_EQ(state.world.projectiles.entries[0].stepEnergy, 4,
              "SHOOT derives F0326 step energy from bow action class");
    ASSERT_EQ(state.world.party.champions[0]
                  .inventory[CHAMPION_SLOT_HAND_LEFT],
              THING_NONE,
              "SHOOT removes ready-hand arrow after projectile spawn");
    ASSERT_EQ(state.world.party.champions[0]
                  .inventory[CHAMPION_SLOT_QUIVER_1],
              quiverArrowThing,
              "SHOOT keeps quiver ammunition until the enable-action event closes");

    for (i = 0; i < action_disabled_ticks_for_test(DM1_ACTION_SHOOT); ++i) {
        (void)M11_GameView_AdvanceIdleTick(&state);
    }
    ASSERT_EQ(state.world.party.champions[0]
                  .inventory[CHAMPION_SLOT_HAND_LEFT],
              quiverArrowThing,
              "SHOOT refills ready hand from quiver when action disable expires");
    ASSERT_EQ(state.world.party.champions[0]
                  .inventory[CHAMPION_SLOT_QUIVER_1],
              THING_NONE,
              "SHOOT consumes the source-priority quiver slot during delayed refill");

    /* F0158, rather than the decoded DungeonWeapon mirror, owns the G0238
     * lookup.  Keep that mirror valid and corrupt only the loaded source
     * Type: F0407 must fail closed without consuming the ready-hand arrow. */
    state.actionDisabledTicks[0] = 0;
    state.pendingShootReadyHandRefill[0] = 0u;
    rawWeapons[0][2] = 0x7f;
    ASSERT_EQ(M11_GameView_TriggerNonMeleeActionByIndex(
                  &state, 0, DM1_ACTION_SHOOT),
              0,
              "SHOOT rejects an unknown raw F0158 WEAPON.Type");
    ASSERT_EQ(M11_GameView_GetProjectileCount(&state), 1,
              "rejected raw SHOOT leaves existing projectile ownership intact");
    ASSERT_EQ(state.world.party.champions[0]
                  .inventory[CHAMPION_SLOT_HAND_LEFT],
              quiverArrowThing,
              "rejected raw SHOOT keeps ready-hand ammunition in place");
}

static void test_climb_down_failure_cancels_disable_but_keeps_xp(void) {
    static M11_GameViewState state;
    struct DungeonDatState_Compat dungeon;
    struct DungeonMapDesc_Compat maps[1];
    struct DungeonMapTiles_Compat tiles[1];
    unsigned char squareData[9];
    struct DungeonThings_Compat things;
    struct DungeonJunk_Compat junks[1];
    unsigned char actions[3];
    DM1_ActionXpRoute route;
    int expectedXp;

    seed_state(&state, 80, 31);
    memset(&dungeon, 0, sizeof(dungeon));
    memset(maps, 0, sizeof(maps));
    memset(tiles, 0, sizeof(tiles));
    memset(squareData, 0, sizeof(squareData));
    memset(&things, 0, sizeof(things));
    memset(junks, 0, sizeof(junks));

    dungeon.header.mapCount = 1;
    dungeon.maps = maps;
    dungeon.tiles = tiles;
    dungeon.tilesLoaded = 1;
    maps[0].width = 3;
    maps[0].height = 3;
    tiles[0].squareData = squareData; /* front square is corridor, not pit. */
    tiles[0].squareCount = 9;
    state.world.dungeon = &dungeon;
    state.world.party.mapIndex = 0;
    state.world.partyMapIndex = 0;
    state.world.party.mapX = 1;
    state.world.party.mapY = 1;
    state.world.party.direction = 1;

    junks[0].type = 45; /* Rope: ObjectInfo ActionSet 39 -> CLIMB DOWN. */
    things.loaded = 1;
    things.junks = junks;
    things.junkCount = 1;
    state.world.things = &things;
    state.world.lifecycle.lastCreatureAttackTime = state.world.gameTick;
    state.world.party.champions[0].inventory[CHAMPION_SLOT_ACTION_HAND] =
        make_thing(THING_TYPE_JUNK, 0);

    ASSERT_EQ(M11_GameView_SetActingChampion(&state, 0), 1,
              "rope champion opens CLIMB DOWN action menu");
    ASSERT_EQ(M11_GameView_GetActingActionIndices(&state, actions), 1,
              "rope action menu resolves source action set");
    ASSERT_EQ(actions[0], DM1_ACTION_CLIMB_DOWN,
              "rope action set exposes CLIMB DOWN in row 0");
    ASSERT_EQ(dm1_v1_action_xp_route(DM1_ACTION_CLIMB_DOWN, &route), 1,
              "CLIMB DOWN has a source G0496/G0497 route");
    /* F0304:866 unsigned startup stale halve, then :883 recent double. */
    expectedXp = (route.experienceGain >> 1) * 2;

    ASSERT_EQ(M11_GameView_TriggerActionRow(&state, 0), 1,
              "failed CLIMB DOWN still returns F0407 performed");
    ASSERT_EQ(state.actionDisabledTicks[0], 0,
              "failed CLIMB DOWN cancels action-disabled ticks");
    ASSERT_EQ(state.actionDisabledIndex[0], 255,
              "failed CLIMB DOWN clears disabled action index");
    ASSERT_EQ(state.world.lifecycle.champions[0]
                  .skills20[route.skillIndex].experience,
              expectedXp,
              "BUG0_79 failed CLIMB DOWN still awards G0497 XP");
    ASSERT_EQ(state.world.lifecycle.champions[0]
                  .skills20[route.baseSkillIndex].experience,
              expectedXp,
              "failed CLIMB DOWN XP propagates through F0304");
    ASSERT_EQ(M11_GameView_GetActingChampionOrdinal(&state), 0,
              "F0391 clears acting champion after CLIMB DOWN failure");
}

static void test_direct_climb_down_failure_cancels_disable_but_keeps_xp(void) {
    static M11_GameViewState state;
    struct DungeonDatState_Compat dungeon;
    struct DungeonMapDesc_Compat maps[1];
    struct DungeonMapTiles_Compat tiles[1];
    unsigned char squareData[9];
    struct DungeonThings_Compat things;
    struct DungeonJunk_Compat junks[1];
    DM1_ActionXpRoute route;
    int expectedXp;

    seed_state(&state, 80, 32);
    memset(&dungeon, 0, sizeof(dungeon));
    memset(maps, 0, sizeof(maps));
    memset(tiles, 0, sizeof(tiles));
    memset(squareData, 0, sizeof(squareData));
    memset(&things, 0, sizeof(things));
    memset(junks, 0, sizeof(junks));

    dungeon.header.mapCount = 1;
    dungeon.maps = maps;
    dungeon.tiles = tiles;
    dungeon.tilesLoaded = 1;
    maps[0].width = 3;
    maps[0].height = 3;
    tiles[0].squareData = squareData; /* front square is corridor, not pit. */
    tiles[0].squareCount = 9;
    state.world.dungeon = &dungeon;
    state.world.party.mapIndex = 0;
    state.world.partyMapIndex = 0;
    state.world.party.mapX = 1;
    state.world.party.mapY = 1;
    state.world.party.direction = 1;

    junks[0].type = 45; /* Rope: ObjectInfo ActionSet 39 -> CLIMB DOWN. */
    things.loaded = 1;
    things.junks = junks;
    things.junkCount = 1;
    state.world.things = &things;
    state.world.lifecycle.lastCreatureAttackTime = state.world.gameTick;
    state.world.party.champions[0].inventory[CHAMPION_SLOT_ACTION_HAND] =
        make_thing(THING_TYPE_JUNK, 0);

    ASSERT_EQ(dm1_v1_action_xp_route(DM1_ACTION_CLIMB_DOWN, &route), 1,
              "direct CLIMB DOWN fixture has a source G0496/G0497 route");
    /* F0304:866 unsigned startup stale halve, then :883 recent double. */
    expectedXp = (route.experienceGain >> 1) * 2;

    ASSERT_EQ(M11_GameView_TriggerNonMeleeActionByIndex(
                  &state, 0, DM1_ACTION_CLIMB_DOWN),
              1,
              "direct failed CLIMB DOWN still returns F0407 performed");
    ASSERT_EQ(state.actionDisabledTicks[0], 0,
              "direct failed CLIMB DOWN cancels action-disabled ticks");
    ASSERT_EQ(state.actionDisabledIndex[0], 255,
              "direct failed CLIMB DOWN clears disabled action index");
    ASSERT_EQ(state.world.lifecycle.champions[0]
                  .skills20[route.skillIndex].experience,
              expectedXp,
              "direct BUG0_79 failed CLIMB DOWN still awards G0497 XP");
    ASSERT_EQ(state.world.lifecycle.champions[0]
                  .skills20[route.baseSkillIndex].experience,
              expectedXp,
              "direct failed CLIMB DOWN XP propagates through F0304");
    ASSERT_EQ(M11_GameView_GetActingChampionOrdinal(&state), 0,
              "direct CLIMB DOWN failure clears acting champion");
}

static void test_climb_down_open_pit_moves_party_and_keeps_tail(void) {
    static M11_GameViewState state;
    struct DungeonDatState_Compat dungeon;
    struct DungeonMapDesc_Compat maps[2];
    struct DungeonMapTiles_Compat tiles[2];
    unsigned char map0[9];
    unsigned char map1[9];
    struct DungeonThings_Compat things;
    struct DungeonJunk_Compat junks[1];
    unsigned char actions[3];
    DM1_ActionXpRoute route;
    int i;
    int expectedXp;
    int expectedStamina;

    seed_state(&state, 100, 37);
    memset(&dungeon, 0, sizeof(dungeon));
    memset(maps, 0, sizeof(maps));
    memset(tiles, 0, sizeof(tiles));
    memset(&things, 0, sizeof(things));
    memset(junks, 0, sizeof(junks));
    for (i = 0; i < 9; ++i) {
        map0[i] = square_for_test(DUNGEON_ELEMENT_CORRIDOR, 0);
        map1[i] = square_for_test(DUNGEON_ELEMENT_CORRIDOR, 0);
    }
    map0[2 * 3 + 1] = square_for_test(DUNGEON_ELEMENT_PIT, 0x08);

    dungeon.header.mapCount = 2;
    dungeon.maps = maps;
    dungeon.tiles = tiles;
    dungeon.tilesLoaded = 1;
    maps[0].width = 3;
    maps[0].height = 3;
    maps[0].level = 0;
    maps[1].width = 3;
    maps[1].height = 3;
    maps[1].level = 1;
    tiles[0].squareData = map0;
    tiles[0].squareCount = 9;
    tiles[1].squareData = map1;
    tiles[1].squareCount = 9;
    state.world.dungeon = &dungeon;
    state.world.party.mapIndex = 0;
    state.world.partyMapIndex = 0;
    state.world.party.mapX = 1;
    state.world.party.mapY = 1;
    state.world.party.direction = 1;

    junks[0].type = 45; /* Rope: ObjectInfo ActionSet 39 -> CLIMB DOWN. */
    things.loaded = 1;
    things.junks = junks;
    things.junkCount = 1;
    state.world.things = &things;
    state.world.lifecycle.lastCreatureAttackTime = state.world.gameTick;
    state.world.party.champions[0].inventory[CHAMPION_SLOT_ACTION_HAND] =
        make_thing(THING_TYPE_JUNK, 0);

    ASSERT_EQ(M11_GameView_SetActingChampion(&state, 0), 1,
              "rope champion opens CLIMB DOWN action menu for open pit");
    ASSERT_EQ(M11_GameView_GetActingActionIndices(&state, actions), 1,
              "rope action menu resolves source action set for open pit");
    ASSERT_EQ(actions[0], DM1_ACTION_CLIMB_DOWN,
              "rope action set exposes CLIMB DOWN before open pit");
    ASSERT_EQ(dm1_v1_action_xp_route(DM1_ACTION_CLIMB_DOWN, &route), 1,
              "CLIMB DOWN open pit has a source G0496/G0497 route");
    /* F0304:866 unsigned startup stale halve, then :883 recent double. */
    expectedXp = (route.experienceGain >> 1) * 2;
    expectedStamina = 100 -
        dm1_v1_graphic560_action_stamina_get_pc34(DM1_ACTION_CLIMB_DOWN) -
        (int)((state.world.gameTick + (uint32_t)DM1_ACTION_CLIMB_DOWN) & 1u) -
        1; /* MOVESENS.C F0267 rope cost at zero load. */

    {
        uint32_t commandTime = state.world.gameTick;
        ASSERT_EQ(M11_GameView_TriggerActionRow(&state, 0), 1,
                  "CLIMB DOWN in front of an open pit returns success");
        assert_public_c11_deadline(&state, commandTime,
            action_disabled_ticks_for_test(DM1_ACTION_CLIMB_DOWN));
    }
    ASSERT_EQ(state.world.party.mapIndex, 1,
              "successful CLIMB DOWN resolves pit fall to lower map");
    ASSERT_EQ(state.world.partyMapIndex, 1,
              "successful CLIMB DOWN keeps world partyMapIndex mirror current");
    ASSERT_EQ(state.world.party.mapX, 2,
              "successful CLIMB DOWN first moves party forward onto pit x");
    ASSERT_EQ(state.world.party.mapY, 1,
              "successful CLIMB DOWN preserves pit y after fall");
    ASSERT_EQ(state.world.party.champions[0].hp.current, 100,
              "successful CLIMB DOWN suppresses generic pit-fall damage");
    ASSERT_EQ(state.world.party.champions[0].stamina.current, expectedStamina,
              "successful CLIMB DOWN applies rope plus common action stamina costs");
    ASSERT_EQ(state.actionDisabledTicks[0],
              action_disabled_ticks_for_test(DM1_ACTION_CLIMB_DOWN) - 1,
              "CLIMB C11=T+duration; post-End T+1 has duration-1 remaining");
    ASSERT_EQ(state.actionDisabledIndex[0], DM1_ACTION_CLIMB_DOWN,
              "successful CLIMB DOWN records disabled action index");
    ASSERT_EQ(state.world.lifecycle.champions[0]
                  .skills20[route.skillIndex].experience,
              expectedXp,
              "successful CLIMB DOWN awards G0497 XP");
    ASSERT_EQ(state.world.lifecycle.champions[0]
                  .skills20[route.baseSkillIndex].experience,
              expectedXp,
              "successful CLIMB DOWN XP propagates through F0304");
    ASSERT_EQ(M11_GameView_GetActingChampionOrdinal(&state), 0,
              "F0391 clears acting champion after successful CLIMB DOWN");
}

static void test_climb_down_uses_current_capacity(void) {
    static M11_GameViewState state;
    struct DungeonDatState_Compat dungeon;
    struct DungeonMapDesc_Compat maps[2];
    struct DungeonMapTiles_Compat tiles[2];
    unsigned char map0[9];
    unsigned char map1[9];
    struct DungeonThings_Compat things;
    struct DungeonJunk_Compat junks[1];
    unsigned char actions[3];
    DM1_ActionXpRoute route;
    int i;
    int expectedXp;
    int expectedStamina;

    seed_state(&state, 100, 37);
    memset(&dungeon, 0, sizeof(dungeon));
    memset(maps, 0, sizeof(maps));
    memset(tiles, 0, sizeof(tiles));
    memset(&things, 0, sizeof(things));
    memset(junks, 0, sizeof(junks));
    for (i = 0; i < 9; ++i) {
        map0[i] = square_for_test(DUNGEON_ELEMENT_CORRIDOR, 0);
        map1[i] = square_for_test(DUNGEON_ELEMENT_CORRIDOR, 0);
    }
    map0[2 * 3 + 1] = square_for_test(DUNGEON_ELEMENT_PIT, 0x08);

    dungeon.header.mapCount = 2;
    dungeon.maps = maps;
    dungeon.tiles = tiles;
    dungeon.tilesLoaded = 1;
    maps[0].width = 3;
    maps[0].height = 3;
    maps[0].level = 0;
    maps[1].width = 3;
    maps[1].height = 3;
    maps[1].level = 1;
    tiles[0].squareData = map0;
    tiles[0].squareCount = 9;
    tiles[1].squareData = map1;
    tiles[1].squareCount = 9;
    state.world.dungeon = &dungeon;
    state.world.party.mapIndex = 0;
    state.world.partyMapIndex = 0;
    state.world.party.mapX = 1;
    state.world.party.mapY = 1;
    state.world.party.direction = 1;

    junks[0].type = 45; /* Rope: ObjectInfo ActionSet 39 -> CLIMB DOWN. */
    things.loaded = 1;
    things.junks = junks;
    things.junkCount = 1;
    state.world.things = &things;
    state.world.lifecycle.lastCreatureAttackTime = state.world.gameTick;
    state.world.party.champions[0].inventory[CHAMPION_SLOT_ACTION_HAND] =
        make_thing(THING_TYPE_JUNK, 0);

    ASSERT_EQ(M11_GameView_SetActingChampion(&state, 0), 1,
              "rope champion opens CLIMB DOWN action menu for open pit");
    ASSERT_EQ(M11_GameView_GetActingActionIndices(&state, actions), 1,
              "rope action menu resolves source action set for open pit");
    ASSERT_EQ(actions[0], DM1_ACTION_CLIMB_DOWN,
              "rope action set exposes CLIMB DOWN before open pit");
    ASSERT_EQ(dm1_v1_action_xp_route(DM1_ACTION_CLIMB_DOWN, &route), 1,
              "CLIMB DOWN open pit has a source G0496/G0497 route");
    /* F0304:866 unsigned startup stale halve, then :883 recent double. */
    expectedXp = (route.experienceGain >> 1) * 2;
    state.sourceKind = M11_GAME_SOURCE_DIRECT_DUNGEON;
    strcpy(state.sourceId, "dm1");
    state.world.party.champions[0].attributes[CHAMPION_ATTR_STRENGTH] = 30;
    state.world.party.champions[0].load = 100;
    state.world.party.champions[0].maxLoad = 1000; /* stale before F0267 */
    expectedStamina = 100 -
        dm1_v1_graphic560_action_stamina_get_pc34(DM1_ACTION_CLIMB_DOWN) -
        8; /* F0309 capacity 340: (100 * 25 / 340) + 1. */

    {
        uint32_t commandTime = state.world.gameTick;
        ASSERT_EQ(M11_GameView_TriggerActionRow(&state, 0), 1,
                  "CLIMB DOWN in front of an open pit returns success");
        assert_public_c11_deadline(&state, commandTime,
            action_disabled_ticks_for_test(DM1_ACTION_CLIMB_DOWN));
    }
    ASSERT_EQ(state.world.party.mapIndex, 1,
              "successful CLIMB DOWN resolves pit fall to lower map");
    ASSERT_EQ(state.world.partyMapIndex, 1,
              "successful CLIMB DOWN keeps world partyMapIndex mirror current");
    ASSERT_EQ(state.world.party.mapX, 2,
              "successful CLIMB DOWN first moves party forward onto pit x");
    ASSERT_EQ(state.world.party.mapY, 1,
              "successful CLIMB DOWN preserves pit y after fall");
    ASSERT_EQ(state.world.party.champions[0].hp.current, 100,
              "successful CLIMB DOWN suppresses generic pit-fall damage");
    ASSERT_EQ(state.world.party.champions[0].stamina.current, expectedStamina,
              "successful CLIMB DOWN applies rope plus common action stamina costs");
    ASSERT_EQ(state.actionDisabledTicks[0],
              action_disabled_ticks_for_test(DM1_ACTION_CLIMB_DOWN) - 1,
              "CLIMB C11=T+duration; post-End T+1 has duration-1 remaining");
    ASSERT_EQ(state.actionDisabledIndex[0], DM1_ACTION_CLIMB_DOWN,
              "successful CLIMB DOWN records disabled action index");
    ASSERT_EQ(state.world.lifecycle.champions[0]
                  .skills20[route.skillIndex].experience,
              expectedXp,
              "successful CLIMB DOWN awards G0497 XP");
    ASSERT_EQ(state.world.lifecycle.champions[0]
                  .skills20[route.baseSkillIndex].experience,
              expectedXp,
              "successful CLIMB DOWN XP propagates through F0304");
    ASSERT_EQ(M11_GameView_GetActingChampionOrdinal(&state), 0,
              "F0391 clears acting champion after successful CLIMB DOWN");
}

static void test_climb_down_closed_pit_moves_forward_without_fall(void) {
    static M11_GameViewState state;
    struct DungeonDatState_Compat dungeon;
    struct DungeonMapDesc_Compat maps[1];
    struct DungeonMapTiles_Compat tiles[1];
    unsigned char squareData[9];
    struct DungeonThings_Compat things;
    struct DungeonJunk_Compat junks[1];
    unsigned char actions[3];
    DM1_ActionXpRoute route;
    int i;
    int expectedXp;

    seed_state(&state, 100, 39);
    memset(&dungeon, 0, sizeof(dungeon));
    memset(maps, 0, sizeof(maps));
    memset(tiles, 0, sizeof(tiles));
    memset(&things, 0, sizeof(things));
    memset(junks, 0, sizeof(junks));
    for (i = 0; i < 9; ++i) {
        squareData[i] = square_for_test(DUNGEON_ELEMENT_CORRIDOR, 0);
    }
    squareData[2 * 3 + 1] = square_for_test(DUNGEON_ELEMENT_PIT, 0);

    dungeon.header.mapCount = 1;
    dungeon.maps = maps;
    dungeon.tiles = tiles;
    dungeon.tilesLoaded = 1;
    maps[0].width = 3;
    maps[0].height = 3;
    tiles[0].squareData = squareData;
    tiles[0].squareCount = 9;
    state.world.dungeon = &dungeon;
    state.world.party.mapIndex = 0;
    state.world.partyMapIndex = 0;
    state.world.party.mapX = 1;
    state.world.party.mapY = 1;
    state.world.party.direction = 1;

    junks[0].type = 45; /* Rope: ObjectInfo ActionSet 39 -> CLIMB DOWN. */
    things.loaded = 1;
    things.junks = junks;
    things.junkCount = 1;
    state.world.things = &things;
    state.world.lifecycle.lastCreatureAttackTime = state.world.gameTick;
    state.world.party.champions[0].inventory[CHAMPION_SLOT_ACTION_HAND] =
        make_thing(THING_TYPE_JUNK, 0);

    ASSERT_EQ(M11_GameView_SetActingChampion(&state, 0), 1,
              "rope champion opens CLIMB DOWN action menu before closed pit");
    ASSERT_EQ(M11_GameView_GetActingActionIndices(&state, actions), 1,
              "rope action menu resolves source action set before closed pit");
    ASSERT_EQ(actions[0], DM1_ACTION_CLIMB_DOWN,
              "rope action set exposes CLIMB DOWN before closed pit");
    ASSERT_EQ(dm1_v1_action_xp_route(DM1_ACTION_CLIMB_DOWN, &route), 1,
              "CLIMB DOWN closed pit has a source G0496/G0497 route");
    /* F0304:866 unsigned startup stale halve, then :883 recent double. */
    expectedXp = (route.experienceGain >> 1) * 2;

    {
        uint32_t commandTime = state.world.gameTick;
        ASSERT_EQ(M11_GameView_TriggerActionRow(&state, 0), 1,
                  "CLIMB DOWN in front of a closed pit returns success");
        assert_public_c11_deadline(&state, commandTime,
            action_disabled_ticks_for_test(DM1_ACTION_CLIMB_DOWN));
    }
    ASSERT_EQ(state.world.party.mapIndex, 0,
              "closed-pit CLIMB DOWN stays on original map");
    ASSERT_EQ(state.world.party.mapX, 2,
              "closed-pit CLIMB DOWN still moves party forward");
    ASSERT_EQ(state.world.party.mapY, 1,
              "closed-pit CLIMB DOWN preserves y");
    ASSERT_EQ(state.world.party.champions[0].hp.current, 100,
              "closed-pit CLIMB DOWN applies no fall damage");
    ASSERT_EQ(state.actionDisabledTicks[0],
              action_disabled_ticks_for_test(DM1_ACTION_CLIMB_DOWN) - 1,
              "closed-pit CLIMB C11=T+duration; post-End T+1 has duration-1 remaining");
    ASSERT_EQ(state.actionDisabledIndex[0], DM1_ACTION_CLIMB_DOWN,
              "closed-pit CLIMB DOWN records disabled action index");
    ASSERT_EQ(state.world.lifecycle.champions[0]
                  .skills20[route.skillIndex].experience,
              expectedXp,
              "closed-pit CLIMB DOWN awards G0497 XP");
    ASSERT_EQ(state.world.lifecycle.champions[0]
                  .skills20[route.baseSkillIndex].experience,
              expectedXp,
              "closed-pit CLIMB DOWN XP propagates through F0304");
    ASSERT_EQ(M11_GameView_GetActingChampionOrdinal(&state), 0,
              "F0391 clears acting champion after closed-pit CLIMB DOWN");
}

static void test_climb_down_group_over_pit_blocks_move_but_keeps_bug79_tail(void) {
    static M11_GameViewState state;
    struct DungeonDatState_Compat dungeon;
    struct DungeonMapDesc_Compat maps[1];
    struct DungeonMapTiles_Compat tiles[1];
    unsigned char squareData[9];
    unsigned short squareFirstThings[1];
    struct DungeonThings_Compat things;
    struct DungeonJunk_Compat junks[1];
    unsigned char actions[3];
    DM1_ActionXpRoute route;
    int i;
    int expectedXp;

    seed_state(&state, 100, 41);
    state.audioState.originalSongAvailable = 1;
    state.audioState.titleMusic.sampleCount = 42;
    memset(&dungeon, 0, sizeof(dungeon));
    memset(maps, 0, sizeof(maps));
    memset(tiles, 0, sizeof(tiles));
    memset(squareFirstThings, 0xFF, sizeof(squareFirstThings));
    memset(&things, 0, sizeof(things));
    memset(junks, 0, sizeof(junks));
    for (i = 0; i < 9; ++i) {
        squareData[i] = square_for_test(DUNGEON_ELEMENT_CORRIDOR, 0);
    }
    squareData[2 * 3 + 1] = square_for_test(
        DUNGEON_ELEMENT_PIT, DUNGEON_SQUARE_MASK_THING_LIST | 0x08);
    squareFirstThings[0] = make_thing(THING_TYPE_GROUP, 0);

    dungeon.header.mapCount = 1;
    dungeon.maps = maps;
    dungeon.tiles = tiles;
    dungeon.tilesLoaded = 1;
    maps[0].width = 3;
    maps[0].height = 3;
    tiles[0].squareData = squareData;
    tiles[0].squareCount = 9;
    state.world.dungeon = &dungeon;
    state.world.party.mapIndex = 0;
    state.world.partyMapIndex = 0;
    state.world.party.mapX = 1;
    state.world.party.mapY = 1;
    state.world.party.direction = 1;

    junks[0].type = 45; /* Rope: ObjectInfo ActionSet 39 -> CLIMB DOWN. */
    things.loaded = 1;
    things.junks = junks;
    things.junkCount = 1;
    things.squareFirstThings = squareFirstThings;
    things.squareFirstThingCount = 1;
    state.world.things = &things;
    state.world.lifecycle.lastCreatureAttackTime = state.world.gameTick;
    state.world.party.champions[0].inventory[CHAMPION_SLOT_ACTION_HAND] =
        make_thing(THING_TYPE_JUNK, 0);

    ASSERT_EQ(M11_GameView_SetActingChampion(&state, 0), 1,
              "rope champion opens CLIMB DOWN action menu before occupied pit");
    ASSERT_EQ(M11_GameView_GetActingActionIndices(&state, actions), 1,
              "rope action menu resolves source action set before occupied pit");
    ASSERT_EQ(actions[0], DM1_ACTION_CLIMB_DOWN,
              "rope action set exposes CLIMB DOWN before occupied pit");
    ASSERT_EQ(dm1_v1_action_xp_route(DM1_ACTION_CLIMB_DOWN, &route), 1,
              "CLIMB DOWN occupied pit has a source G0496/G0497 route");
    /* F0304:866 unsigned startup stale halve, then :883 recent double. */
    expectedXp = (route.experienceGain >> 1) * 2;

    ASSERT_EQ(M11_GameView_TriggerActionRow(&state, 0), 1,
              "group-blocked CLIMB DOWN still returns F0407 performed");
    ASSERT_EQ(state.world.party.mapIndex, 0,
              "blocked CLIMB DOWN keeps party on original map");
    ASSERT_EQ(state.world.party.mapX, 1,
              "blocked CLIMB DOWN keeps original x");
    ASSERT_EQ(state.world.party.mapY, 1,
              "blocked CLIMB DOWN keeps original y");
    ASSERT_EQ(state.world.party.champions[0].hp.current, 100,
              "blocked CLIMB DOWN applies no fall damage");
    ASSERT_EQ(state.actionDisabledTicks[0], 0,
              "blocked CLIMB DOWN cancels action-disabled ticks");
    ASSERT_EQ(state.actionDisabledIndex[0], 255,
              "blocked CLIMB DOWN clears disabled action index");
    ASSERT_EQ(state.world.lifecycle.champions[0]
                  .skills20[route.skillIndex].experience,
              expectedXp,
              "BUG0_79 occupied-pit CLIMB DOWN still awards G0497 XP");
    ASSERT_EQ(state.world.lifecycle.champions[0]
                  .skills20[route.baseSkillIndex].experience,
              expectedXp,
              "occupied-pit CLIMB DOWN XP propagates through F0304");
    ASSERT_EQ(M11_GameView_GetActingChampionOrdinal(&state), 0,
              "F0391 clears acting champion after occupied-pit CLIMB DOWN");
}

static void test_action_defense_serializes_outside_v1_champion_blob(void) {
    struct ChampionState_Compat champion;
    struct ChampionState_Compat restored;
    unsigned char fullBuf[CHAMPION_SERIALIZED_SIZE];
    unsigned char oldPortraitBuf[CHAMPION_SERIALIZED_V2_PORTRAIT_SIZE];
    int rc;

    F0600_CHAMPION_InitEmpty_Compat(&champion);
    champion.present = 1;
    champion.portraitIndex = 3;
    champion.actionIndex = 1;
    champion.actionDefense = 36;
    champion.portraitBitmapValid = 1;
    champion.portraitBitmap[0] = 0xA5;

    rc = F0602_CHAMPION_Serialize_Compat(&champion, fullBuf,
                                         (int)sizeof(fullBuf));
    ASSERT_EQ(rc, CHAMPION_SERIALIZED_SIZE,
              "current champion serialization uses v3 action-defense size");
    rc = F0603_CHAMPION_Deserialize_Compat(&restored, fullBuf,
                                           (int)sizeof(fullBuf));
    ASSERT_EQ(rc, CHAMPION_SERIALIZED_SIZE,
              "current champion deserialization consumes v3 size");
    ASSERT_EQ(restored.actionIndex, 1,
              "current champion deserialization preserves action index");
    ASSERT_EQ(restored.actionDefense, 36,
              "current champion deserialization preserves action defense");
    ASSERT_EQ(restored.portraitBitmapValid, 1,
              "current champion deserialization preserves portrait flag");
    ASSERT_EQ(restored.portraitBitmap[0], 0xA5,
              "current champion deserialization preserves portrait bytes");

    memcpy(oldPortraitBuf, fullBuf, sizeof(oldPortraitBuf));
    oldPortraitBuf[CHAMPION_SERIALIZED_V1_SIZE +
                   CHAMPION_PORTRAIT_BITMAP_BYTE_COUNT + 1] = 0;
    oldPortraitBuf[CHAMPION_SERIALIZED_V1_SIZE +
                   CHAMPION_PORTRAIT_BITMAP_BYTE_COUNT + 2] = 0;
    oldPortraitBuf[CHAMPION_SERIALIZED_V1_SIZE +
                   CHAMPION_PORTRAIT_BITMAP_BYTE_COUNT + 3] = 0;
    rc = F0603_CHAMPION_Deserialize_Compat(&restored, oldPortraitBuf,
                                           (int)sizeof(oldPortraitBuf));
    ASSERT_EQ(rc, CHAMPION_SERIALIZED_V2_PORTRAIT_SIZE,
              "old reserved-zero portrait-v2 champion blob remains readable");
    ASSERT_EQ(restored.actionIndex, 255,
              "old reserved-zero portrait-v2 blob defaults action index to none");
    ASSERT_EQ(restored.actionDefense, 0,
              "old reserved-zero portrait-v2 blob defaults action defense to zero");
    ASSERT_EQ(restored.portraitBitmapValid, 1,
              "portrait-v2 champion blob still preserves portrait flag");
    ASSERT_EQ(restored.portraitBitmap[0], 0xA5,
              "portrait-v2 champion blob still preserves portrait bytes");
}

static void test_action_stamina_underflow_clamps_and_damages(void) {
    static M11_GameViewState state;
    seed_state(&state, 2, 1);

    (void)M11_GameView_TriggerNonMeleeActionByIndex(&state, 0, 1); /* BLOCK */

    ASSERT_EQ(state.world.party.champions[0].stamina.current, 0,
              "underflow action stamina clamps to zero");
    ASSERT_EQ(state.world.party.champions[0].hp.current, 99,
              "underflow action stamina applies F0325-style HP damage");
}

static void test_fluxcage_schedules_f0224_remove_event(void) {
    static M11_GameViewState state;
    struct DungeonDatState_Compat dungeon;
    struct DungeonMapDesc_Compat maps[1];
    struct DungeonMapTiles_Compat tiles[1];
    unsigned char squareData[25];
    unsigned short squareFirstThings[26];
    unsigned short columnsCumulativeSquareFirstThingCount[5];
    struct DungeonThings_Compat things;
    struct DungeonExplosion_Compat sourceExplosions[2];
    unsigned char rawExplosions[8];
    int removeIndex = -1;
    int slot = -1;
    int guard;
    int i;

    seed_state(&state, 100, 41);
    attach_fluxcage_c15_source_fixture(
        &state, &dungeon, maps, tiles, squareData, squareFirstThings,
        columnsCumulativeSquareFirstThingCount, &things,
        sourceExplosions, rawExplosions, 5, 5);
    state.world.party.mapIndex = 0;
    state.world.partyMapIndex = 0;
    state.world.party.mapX = 2;
    state.world.party.mapY = 2;
    state.world.party.direction = 0; /* north: target is (2,1). */
    state.world.party.champions[0].direction = 0;

    ASSERT_EQ(M11_GameView_TriggerNonMeleeActionByIndex(
                  &state, 0, DM1_ACTION_FLUXCAGE),
              1,
              "FLUXCAGE creates the F0224 fluxcage explosion");
    ASSERT_EQ(state.world.party.champions[0].direction, 0,
              "FLUXCAGE mirrors F0406 champion direction to party direction");
    ASSERT_EQ(state.actionDisabledTicks[0],
              action_disabled_ticks_for_test(DM1_ACTION_FLUXCAGE) - 1,
              "FLUXCAGE C11=T+D, post-End time T+1");
    ASSERT_EQ(state.world.explosions.count, 1,
              "FLUXCAGE leaves one live explosion instance");

    for (i = 0; i < state.world.timeline.count; ++i) {
        if (state.world.timeline.events[i].kind ==
            TIMELINE_EVENT_REMOVE_FLUXCAGE) {
            removeIndex = i;
            break;
        }
    }
    ASSERT_EQ(removeIndex >= 0, 1,
              "FLUXCAGE schedules C24 remove-fluxcage event");
    if (removeIndex < 0) return;

    slot = state.world.timeline.events[removeIndex].aux0;
    ASSERT_EQ((int)state.world.timeline.events[removeIndex].fireAtTick, 141,
              "FLUXCAGE remove event fires at GameTime + 100");
    ASSERT_EQ(state.world.timeline.events[removeIndex].mapIndex, 0,
              "FLUXCAGE remove event stores map index");
    ASSERT_EQ(state.world.timeline.events[removeIndex].mapX, 2,
              "FLUXCAGE remove event stores target x");
    ASSERT_EQ(state.world.timeline.events[removeIndex].mapY, 1,
              "FLUXCAGE remove event stores target y");
    ASSERT_EQ(slot >= 0, 1,
              "FLUXCAGE remove event stores explosion slot");
    ASSERT_EQ(state.world.timeline.events[removeIndex].aux2,
              make_thing(THING_TYPE_EXPLOSION, 0),
              "FLUXCAGE C24 stores its raw C15 Thing owner");
    ASSERT_EQ(read_u16_le_for_test(rawExplosions), THING_ENDOFLIST,
              "FLUXCAGE raw C15 Next is source end-of-list");
    /* DUNGEON.C F0166:2135-2137 clears the new C15; PROJEXPL.C
     * F0224:982-984 writes only Type, leaving Centered/Attack zero. */
    ASSERT_EQ(rawExplosions[2], (unsigned char)C050_EXPLOSION_FLUXCAGE,
              "FLUXCAGE raw C15 writes only source type C050");
    ASSERT_EQ(rawExplosions[3], 0,
              "FLUXCAGE raw C15 retains the fresh zero attack");
    ASSERT_EQ(sourceExplosions[0].centered, 0,
              "FLUXCAGE decoded C15 retains the fresh zero Centered flag");
    ASSERT_EQ(sourceExplosions[0].attack, 0,
              "FLUXCAGE decoded C15 retains the fresh zero attack");
    ASSERT_EQ(state.world.explosions.entries[slot].explosionType,
              C050_EXPLOSION_FLUXCAGE,
              "FLUXCAGE explosion uses source explosion type");
    ASSERT_EQ(state.world.explosions.entries[slot].attack, 0,
              "FLUXCAGE runtime projection preserves the source zero attack");
    ASSERT_EQ(state.world.explosions.entries[slot].centered, 0,
              "FLUXCAGE runtime projection preserves the source zero Centered flag");
    ASSERT_EQ(state.world.explosions.entries[slot].cell, 0,
              "FLUXCAGE runtime projection preserves the native Thing cell zero");
    ASSERT_EQ(state.world.explosions.entries[slot].mapX, 2,
              "FLUXCAGE explosion stores target x");
    ASSERT_EQ(state.world.explosions.entries[slot].mapY, 1,
              "FLUXCAGE explosion stores target y");

    guard = 0;
    while (state.world.gameTick <= 141U && guard++ < 128) {
        (void)M11_GameView_AdvanceIdleTick(&state);
    }
    ASSERT_EQ(state.world.explosions.count, 0,
              "C24 remove-fluxcage event despawns the fluxcage");
}

static void test_fluxcage_rejects_missing_c15_source(void) {
    static M11_GameViewState state;
    int i;

    seed_state(&state, 100, 41);
    state.world.party.mapIndex = 0;
    state.world.partyMapIndex = 0;
    state.world.party.mapX = 2;
    state.world.party.mapY = 2;
    state.world.party.direction = 0;
    state.world.party.champions[0].direction = 0;

    ASSERT_EQ(M11_GameView_TriggerNonMeleeActionByIndex(
                  &state, 0, DM1_ACTION_FLUXCAGE),
              1, "FLUXCAGE retains the common action tail without raw C15 owner");
    ASSERT_EQ(state.world.explosions.count, 0,
              "FLUXCAGE rejects host-only explosion creation");
    for (i = 0; i < state.world.timeline.count; ++i) {
        ASSERT_EQ(state.world.timeline.events[i].kind !=
                      TIMELINE_EVENT_REMOVE_FLUXCAGE,
                  1, "FLUXCAGE rejection publishes no host C24 event");
    }
}

static void test_fluxcage_uses_pref0406_champion_target_square(void) {
    static M11_GameViewState state;
    struct DungeonDatState_Compat dungeon;
    struct DungeonMapDesc_Compat maps[1];
    struct DungeonMapTiles_Compat tiles[1];
    unsigned char squareData[25];
    unsigned short squareFirstThings[26];
    unsigned short columnsCumulativeSquareFirstThingCount[5];
    struct DungeonThings_Compat things;
    struct DungeonExplosion_Compat sourceExplosions[2];
    unsigned char rawExplosions[8];
    int removeIndex = -1;
    int slot = -1;
    int i;

    seed_state(&state, 100, 41);
    attach_fluxcage_c15_source_fixture(
        &state, &dungeon, maps, tiles, squareData, squareFirstThings,
        columnsCumulativeSquareFirstThingCount, &things,
        sourceExplosions, rawExplosions, 5, 5);
    state.world.party.mapIndex = 0;
    state.world.partyMapIndex = 0;
    state.world.party.mapX = 2;
    state.world.party.mapY = 2;
    state.world.party.direction = 0; /* party north. */
    state.world.party.champions[0].direction = 3; /* champion west. */

    ASSERT_EQ(M11_GameView_TriggerNonMeleeActionByIndex(
                  &state, 0, DM1_ACTION_FLUXCAGE),
              1,
              "FLUXCAGE performs with a pre-F0406 champion-facing target");
    ASSERT_EQ(state.world.party.champions[0].direction, 0,
              "FLUXCAGE still mirrors F0406 champion direction afterward");
    ASSERT_EQ(state.world.explosions.count, 1,
              "pre-F0406 FLUXCAGE creates one live explosion");

    for (i = 0; i < state.world.timeline.count; ++i) {
        if (state.world.timeline.events[i].kind ==
            TIMELINE_EVENT_REMOVE_FLUXCAGE) {
            removeIndex = i;
            break;
        }
    }
    ASSERT_EQ(removeIndex >= 0, 1,
              "pre-F0406 FLUXCAGE schedules the remove event");
    if (removeIndex < 0) return;

    slot = state.world.timeline.events[removeIndex].aux0;
    ASSERT_EQ(state.world.timeline.events[removeIndex].mapX, 1,
              "pre-F0406 FLUXCAGE remove event uses champion-facing x");
    ASSERT_EQ(state.world.timeline.events[removeIndex].mapY, 2,
              "pre-F0406 FLUXCAGE remove event uses champion-facing y");
    ASSERT_EQ(slot >= 0, 1,
              "pre-F0406 FLUXCAGE remove event stores explosion slot");
    ASSERT_EQ(state.world.explosions.entries[slot].mapX, 1,
              "pre-F0406 FLUXCAGE explosion uses champion-facing x");
    ASSERT_EQ(state.world.explosions.entries[slot].mapY, 2,
              "pre-F0406 FLUXCAGE explosion uses champion-facing y");
}

static void test_fluxcage_wall_target_keeps_f0407_tail_without_cage(void) {
    static M11_GameViewState state;
    struct DungeonDatState_Compat dungeon;
    struct DungeonMapDesc_Compat maps[1];
    struct DungeonMapTiles_Compat tiles[1];
    unsigned char squareData[9];
    DM1_ActionXpRoute route;
    int removeIndex = -1;
    int expectedXp;
    int i;

    seed_state(&state, 100, 43);
    memset(&dungeon, 0, sizeof(dungeon));
    memset(maps, 0, sizeof(maps));
    memset(tiles, 0, sizeof(tiles));
    memset(squareData, 0, sizeof(squareData));
    for (i = 0; i < 9; ++i) {
        squareData[i] = square_for_test(DUNGEON_ELEMENT_CORRIDOR, 0);
    }

    dungeon.header.mapCount = 1;
    dungeon.maps = maps;
    dungeon.tiles = tiles;
    dungeon.tilesLoaded = 1;
    maps[0].width = 3;
    maps[0].height = 3;
    tiles[0].squareData = squareData;
    tiles[0].squareCount = 9;
    squareData[(1 * 3) + 0] = square_for_test(DUNGEON_ELEMENT_WALL, 0);
    state.world.dungeon = &dungeon;
    state.world.party.mapIndex = 0;
    state.world.partyMapIndex = 0;
    state.world.party.mapX = 1;
    state.world.party.mapY = 1;
    state.world.party.direction = 0; /* north: wall target at (1,0). */
    state.world.party.champions[0].direction = 0;

    ASSERT_EQ(dm1_v1_action_xp_route(DM1_ACTION_FLUXCAGE, &route), 1,
              "FLUXCAGE has a source G0496/G0497 route");
    if (!route.valid) return;
    expectedXp = route.experienceGain;

    ASSERT_EQ(M11_GameView_TriggerNonMeleeActionByIndex(
                  &state, 0, DM1_ACTION_FLUXCAGE),
              1,
              "wall-target FLUXCAGE keeps F0407 action-performed state");
    ASSERT_EQ(state.world.party.champions[0].direction, 0,
              "wall-target FLUXCAGE still mirrors F0406 champion direction");
    ASSERT_EQ(state.world.explosions.count, 0,
              "wall-target F0224 creates no fluxcage explosion");
    for (i = 0; i < state.world.timeline.count; ++i) {
        if (state.world.timeline.events[i].kind ==
            TIMELINE_EVENT_REMOVE_FLUXCAGE) {
            removeIndex = i;
            break;
        }
    }
    ASSERT_EQ(removeIndex, -1,
              "wall-target F0224 schedules no remove-fluxcage event");
    ASSERT_EQ(state.actionDisabledTicks[0],
              action_disabled_ticks_for_test(DM1_ACTION_FLUXCAGE) - 1,
              "performed wall-target FLUXCAGE C11=T+D, post-End T+1");
    ASSERT_EQ(state.actionDisabledIndex[0], DM1_ACTION_FLUXCAGE,
              "wall-target FLUXCAGE records the disabled action index");
    ASSERT_EQ(state.world.lifecycle.champions[0]
                  .skills20[route.skillIndex].experience,
              expectedXp,
              "wall-target FLUXCAGE still awards full G0497 action XP");
    if (route.baseSkillIndex != route.skillIndex) {
        ASSERT_EQ(state.world.lifecycle.champions[0]
                      .skills20[route.baseSkillIndex].experience,
                  expectedXp,
                  "wall-target FLUXCAGE propagates full XP to the base skill");
    }
    ASSERT_EQ(M11_GameView_GetActingChampionOrdinal(&state), 0,
              "wall-target FLUXCAGE clears acting champion through F0391");
}

static void test_fluxcage_third_cage_schedules_lord_chaos_danger(void) {
    static M11_GameViewState state;
    struct DungeonDatState_Compat dungeon;
    struct DungeonMapDesc_Compat maps[1];
    struct DungeonMapTiles_Compat tiles[1];
    unsigned char squareData[25];
    unsigned short squareFirstThings[25];
    unsigned short columnsCumulativeSquareFirstThingCount[5];
    struct DungeonThings_Compat things;
    struct DungeonGroup_Compat groups[1];
    struct DungeonExplosion_Compat sourceExplosions[3];
    unsigned char rawExplosions[12];
    int dangerIndex = -1;
    int removeIndex = -1;
    int i;

    seed_state(&state, 100, 41);
    memset(&dungeon, 0, sizeof(dungeon));
    memset(maps, 0, sizeof(maps));
    memset(tiles, 0, sizeof(tiles));
    memset(squareData, 0, sizeof(squareData));
    memset(squareFirstThings, 0xFF, sizeof(squareFirstThings));
    memset(columnsCumulativeSquareFirstThingCount, 0,
           sizeof(columnsCumulativeSquareFirstThingCount));
    memset(&things, 0, sizeof(things));
    memset(groups, 0, sizeof(groups));
    for (i = 0; i < 25; ++i) {
        squareData[i] = square_for_test(DUNGEON_ELEMENT_CORRIDOR, 0);
    }

    dungeon.header.mapCount = 1;
    dungeon.maps = maps;
    dungeon.tiles = tiles;
    dungeon.tilesLoaded = 1;
    dungeon.columnsCumulativeSquareFirstThingCount =
        columnsCumulativeSquareFirstThingCount;
    dungeon.dungeonColumnCount = 5;
    maps[0].width = 5;
    maps[0].height = 5;
    tiles[0].squareData = squareData;
    tiles[0].squareCount = 25;
    /* Compact PC34 SFT: C15 at (1,1), C15 at (2,0), C04 at (2,1),
     * then one unused sentinel so F0514 can link the third cage at (2,2). */
    squareData[(1 * 5) + 1] |= DUNGEON_SQUARE_MASK_THING_LIST;
    squareData[(2 * 5) + 0] |= DUNGEON_SQUARE_MASK_THING_LIST;
    squareData[(2 * 5) + 1] |= DUNGEON_SQUARE_MASK_THING_LIST;
    squareFirstThings[0] = make_thing(THING_TYPE_EXPLOSION, 0);
    squareFirstThings[1] = make_thing(THING_TYPE_EXPLOSION, 1);
    squareFirstThings[2] = make_thing(THING_TYPE_GROUP, 0);
    squareFirstThings[3] = THING_NONE;
    squareFirstThings[4] = THING_NONE;
    columnsCumulativeSquareFirstThingCount[0] = 0;
    columnsCumulativeSquareFirstThingCount[1] = 0;
    columnsCumulativeSquareFirstThingCount[2] = 1;
    columnsCumulativeSquareFirstThingCount[3] = 3;
    columnsCumulativeSquareFirstThingCount[4] = 3;
    state.world.dungeon = &dungeon;
    state.world.party.mapIndex = 0;
    state.world.partyMapIndex = 0;
    state.world.party.mapX = 2;
    state.world.party.mapY = 3;
    state.world.party.direction = 0; /* north: new cage at (2,2). */
    state.world.party.champions[0].direction = 0;

    groups[0].next = THING_ENDOFLIST;
    groups[0].creatureType = DM1_CREATURE_LORD_CHAOS_ID;
    groups[0].count = 0;
    groups[0].health[0] = 10000;
    groups[0].cells = 0xFF;
    things.loaded = 1;
    things.squareFirstThings = squareFirstThings;
    things.squareFirstThingCount = 4;
    things.groups = groups;
    things.groupCount = 1;
    memset(sourceExplosions, 0, sizeof(sourceExplosions));
    memset(rawExplosions, 0xff, sizeof(rawExplosions));
    for (i = 0; i < 2; ++i) {
        sourceExplosions[i].next = THING_ENDOFLIST;
        sourceExplosions[i].type = C050_EXPLOSION_FLUXCAGE;
        sourceExplosions[i].centered = 1;
        sourceExplosions[i].attack = 255;
        rawExplosions[i * 4] = (unsigned char)(THING_ENDOFLIST & 0xffu);
        rawExplosions[i * 4 + 1] = (unsigned char)(THING_ENDOFLIST >> 8);
        rawExplosions[i * 4 + 2] =
            (unsigned char)(C050_EXPLOSION_FLUXCAGE | 0x80u);
        rawExplosions[i * 4 + 3] = 255u;
    }
    sourceExplosions[2].next = THING_NONE;
    things.explosions = sourceExplosions;
    things.explosionCount = 3;
    things.thingCounts[THING_TYPE_EXPLOSION] = 3;
    things.rawThingData[THING_TYPE_EXPLOSION] = rawExplosions;
    state.world.things = &things;
    state.world.creatureAICount = 1;
    state.world.creatureAI[0].stateKind = AI_STATE_ATTACK;
    state.world.creatureAI[0].groupMapIndex = 0;
    state.world.creatureAI[0].groupMapX = 2;
    state.world.creatureAI[0].groupMapY = 1;
    state.world.creatureAI[0].creatureType = DM1_CREATURE_LORD_CHAOS_ID;
    state.world.creatureAI[0].lastSeenPartyTick = 41;
    state.world.creatureAI[0].reserved0 = 0;

    state.world.explosions.count = 2;
    state.world.explosions.entries[0].reserved0 = 1;
    state.world.explosions.entries[0].explosionType = C050_EXPLOSION_FLUXCAGE;
    state.world.explosions.entries[0].mapIndex = 0;
    state.world.explosions.entries[0].mapX = 1;
    state.world.explosions.entries[0].mapY = 1;
    state.world.explosions.entries[0].slotIndex = 0;
    state.world.explosions.entries[0].centered = 1;
    state.world.explosions.entries[0].attack = 255;
    state.world.explosions.entries[0].cell = EXPLOSION_CELL_CENTERED;
    state.world.explosions.entries[0].sourceC15Fingerprint =
        dm1_v1_c15_layout_fingerprint_pc34(rawExplosions, 4u);
    state.world.explosions.entries[1].reserved0 = 1;
    state.world.explosions.entries[1].explosionType = C050_EXPLOSION_FLUXCAGE;
    state.world.explosions.entries[1].mapIndex = 0;
    state.world.explosions.entries[1].mapX = 2;
    state.world.explosions.entries[1].mapY = 0;
    state.world.explosions.entries[1].slotIndex = 1;
    state.world.explosions.entries[1].centered = 1;
    state.world.explosions.entries[1].attack = 255;
    state.world.explosions.entries[1].cell = EXPLOSION_CELL_CENTERED;
    state.world.explosions.entries[1].sourceC15Fingerprint =
        dm1_v1_c15_layout_fingerprint_pc34(rawExplosions + 4, 4u);

    ASSERT_EQ(M11_GameView_TriggerNonMeleeActionByIndex(
                  &state, 0, DM1_ACTION_FLUXCAGE),
              1,
              "third FLUXCAGE near Lord Chaos performs F0224 reaction check");

    for (i = 0; i < state.world.timeline.count; ++i) {
        if (state.world.timeline.events[i].kind ==
            TIMELINE_EVENT_CREATURE_REACTION) {
            dangerIndex = i;
        }
        if (state.world.timeline.events[i].kind ==
            TIMELINE_EVENT_REMOVE_FLUXCAGE) {
            removeIndex = i;
        }
    }
    ASSERT_EQ(dangerIndex >= 0, 1,
              "third FLUXCAGE schedules C29 Lord Chaos danger reaction");
    ASSERT_EQ(removeIndex >= 0, 1,
              "third FLUXCAGE still schedules C24 remove event");
    if (dangerIndex < 0) return;
    ASSERT_EQ((int)state.world.timeline.events[dangerIndex].fireAtTick, 44,
              "C29 danger reaction uses F0209 CM3 movement delay");
    ASSERT_EQ(state.world.timeline.events[dangerIndex].mapIndex, 0,
              "C29 danger reaction stores Lord Chaos map");
    ASSERT_EQ(state.world.timeline.events[dangerIndex].mapX, 2,
              "C29 danger reaction stores Lord Chaos x");
    ASSERT_EQ(state.world.timeline.events[dangerIndex].mapY, 1,
              "C29 danger reaction stores Lord Chaos y");
    ASSERT_EQ(state.world.timeline.events[dangerIndex].aux0, 0,
              "C29 danger reaction stores Lord Chaos group index");
    ASSERT_EQ(state.world.timeline.events[dangerIndex].aux1,
              DM1_CREATURE_LORD_CHAOS_ID,
              "C29 danger reaction stores Lord Chaos creature type");
    ASSERT_EQ(state.world.timeline.events[dangerIndex].aux2,
              DM1_EVENT_REACTION_DANGER_ON_SQUARE,
              "C29 danger reaction stores danger-on-square event type");
    /* GROUP.C:1972-1978 BUG0_68 leaves original reaction C.Ticks
     * undefined. The native producer explicitly preserves Firestaff's
     * defined zero rather than deriving ticks from the absolute deadline. */
    ASSERT_EQ(state.world.timeline.events[dangerIndex].aux3, 0,
              "F0224 C29 preserves defined zero native reaction ticks");
    ASSERT_EQ((state.world.timeline.events[dangerIndex].aux4 & 0x100) != 0, 1,
              "F0224 C29 marks native ticks independently of fireAtTick");
    {
        struct DM1CreatureInfo_Compat sourceInfo;
        ASSERT_EQ(F0890d_ORCH_GetCreatureInfoForWorld_Compat(
                      &state.world, DM1_CREATURE_LORD_CHAOS_ID, &sourceInfo), 1,
                  "F0224 C29 priority has source creature metadata");
        ASSERT_EQ(state.world.timeline.events[dangerIndex].aux4 &
                      TIMELINE_AUX4_SOURCE_PRIORITY_VALID,
                  TIMELINE_AUX4_SOURCE_PRIORITY_VALID,
                  "F0224 C29 carries source event priority");
        ASSERT_EQ(state.world.timeline.events[dangerIndex].aux4 & 0xff,
                  255 - sourceInfo.movementTicks,
                  "F0224 C29 priority is original 255 minus MovementTicks");
    }
}

static void test_fuse_incomplete_fluxcage_moves_lord_chaos_escape(void) {
    static M11_GameViewState state;
    struct DungeonDatState_Compat dungeon;
    struct DungeonMapDesc_Compat maps[1];
    struct DungeonMapTiles_Compat tiles[1];
    unsigned char squareData[25];
    unsigned short squareFirstThings[25];
    struct DungeonThings_Compat things;
    struct DungeonGroup_Compat groups[1];
    unsigned char rawGroupData[16];
    int i;

    seed_state(&state, 100, 41);
    memset(&dungeon, 0, sizeof(dungeon));
    memset(maps, 0, sizeof(maps));
    memset(tiles, 0, sizeof(tiles));
    memset(squareData, 0, sizeof(squareData));
    memset(squareFirstThings, 0xFF, sizeof(squareFirstThings));
    memset(&things, 0, sizeof(things));
    memset(groups, 0, sizeof(groups));
    memset(rawGroupData, 0, sizeof(rawGroupData));
    for (i = 0; i < 25; ++i) {
        squareData[i] = square_for_test(DUNGEON_ELEMENT_CORRIDOR, 0);
        squareFirstThings[i] = THING_ENDOFLIST;
    }

    dungeon.header.mapCount = 1;
    dungeon.maps = maps;
    dungeon.tiles = tiles;
    dungeon.tilesLoaded = 1;
    maps[0].width = 5;
    maps[0].height = 5;
    tiles[0].squareData = squareData;
    tiles[0].squareCount = 25;
    squareFirstThings[(2 * 5) + 1] = make_thing(THING_TYPE_GROUP, 0);
    state.world.dungeon = &dungeon;
    state.world.party.mapIndex = 0;
    state.world.partyMapIndex = 0;
    state.world.party.mapX = 2;
    state.world.party.mapY = 2;
    state.world.party.direction = 0; /* north: target is (2,1). */
    state.world.party.champions[0].direction = 3;

    groups[0].next = THING_ENDOFLIST;
    groups[0].creatureType = DM1_CREATURE_LORD_CHAOS_ID;
    groups[0].count = 0;
    groups[0].health[0] = 10000;
    groups[0].cells = 0xFF;
    rawGroupData[0] = 0xFEu;
    rawGroupData[1] = 0xFFu;
    things.loaded = 1;
    things.squareFirstThings = squareFirstThings;
    things.squareFirstThingCount = 25;
    things.groups = groups;
    things.groupCount = 1;
    things.rawThingData[THING_TYPE_GROUP] = rawGroupData;
    things.thingCounts[THING_TYPE_GROUP] = 1;
    state.world.things = &things;
    state.world.creatureAICount = 1;
    state.world.creatureAI[0].stateKind = AI_STATE_ATTACK;
    state.world.creatureAI[0].groupMapIndex = 0;
    state.world.creatureAI[0].groupMapX = 2;
    state.world.creatureAI[0].groupMapY = 1;
    state.world.creatureAI[0].creatureType = DM1_CREATURE_LORD_CHAOS_ID;
    state.world.creatureAI[0].reserved0 = 0;

    state.world.explosions.count = 3;
    state.world.explosions.entries[0].reserved0 = 1;
    state.world.explosions.entries[0].explosionType = C050_EXPLOSION_FLUXCAGE;
    state.world.explosions.entries[0].mapIndex = 0;
    state.world.explosions.entries[0].mapX = 1;
    state.world.explosions.entries[0].mapY = 1;
    state.world.explosions.entries[1].reserved0 = 1;
    state.world.explosions.entries[1].explosionType = C050_EXPLOSION_FLUXCAGE;
    state.world.explosions.entries[1].mapIndex = 0;
    state.world.explosions.entries[1].mapX = 2;
    state.world.explosions.entries[1].mapY = 0;
    state.world.explosions.entries[2].reserved0 = 1;
    state.world.explosions.entries[2].explosionType = C050_EXPLOSION_FLUXCAGE;
    state.world.explosions.entries[2].mapIndex = 0;
    state.world.explosions.entries[2].mapX = 2;
    state.world.explosions.entries[2].mapY = 2;

    ASSERT_EQ(M11_GameView_TriggerNonMeleeActionByIndex(
                  &state, 0, DM1_ACTION_FUSE),
              1,
              "FUSE with incomplete Fluxcage lets Lord Chaos escape");
    ASSERT_EQ(state.world.party.champions[0].direction, 0,
              "FUSE mirrors F0406 champion direction to party direction");
    ASSERT_EQ(squareFirstThings[(2 * 5) + 1], THING_ENDOFLIST,
              "FUSE escape unlinks Lord Chaos from target square");
    ASSERT_EQ(squareFirstThings[(3 * 5) + 1],
              make_thing(THING_TYPE_GROUP, 0),
              "FUSE escape relinks Lord Chaos to the open east gap");
    ASSERT_EQ(groups[0].next, THING_ENDOFLIST,
              "FUSE escape keeps moved group as single square-list entry");
    ASSERT_EQ(rawGroupData[0], 0xFEu,
              "FUSE escape raw group next low byte stays end-of-list");
    ASSERT_EQ(rawGroupData[1], 0xFFu,
              "FUSE escape raw group next high byte stays end-of-list");
    ASSERT_EQ(state.world.creatureAI[0].groupMapX, 3,
              "FUSE escape updates active Lord Chaos AI x");
    ASSERT_EQ(state.world.creatureAI[0].groupMapY, 1,
              "FUSE escape updates active Lord Chaos AI y");
    ASSERT_EQ(state.world.gameWon, 0,
              "FUSE escape does not trigger the completed fuse ending");
}

static void test_fuse_without_lord_chaos_keeps_action_performed_tail(void) {
    static M11_GameViewState state;
    struct DungeonDatState_Compat dungeon;
    struct DungeonMapDesc_Compat maps[1];
    struct DungeonMapTiles_Compat tiles[1];
    unsigned char squareData[25];
    unsigned short squareFirstThings[25];
    struct DungeonThings_Compat things;
    int i;

    seed_state(&state, 100, 41);
    memset(&dungeon, 0, sizeof(dungeon));
    memset(maps, 0, sizeof(maps));
    memset(tiles, 0, sizeof(tiles));
    memset(squareData, 0, sizeof(squareData));
    memset(squareFirstThings, 0xFF, sizeof(squareFirstThings));
    memset(&things, 0, sizeof(things));
    for (i = 0; i < 25; ++i) {
        squareData[i] = square_for_test(DUNGEON_ELEMENT_CORRIDOR, 0);
        squareFirstThings[i] = THING_ENDOFLIST;
    }

    dungeon.header.mapCount = 1;
    dungeon.maps = maps;
    dungeon.tiles = tiles;
    dungeon.tilesLoaded = 1;
    maps[0].width = 5;
    maps[0].height = 5;
    tiles[0].squareData = squareData;
    tiles[0].squareCount = 25;
    state.world.dungeon = &dungeon;
    state.world.party.mapIndex = 0;
    state.world.partyMapIndex = 0;
    state.world.party.mapX = 2;
    state.world.party.mapY = 2;
    state.world.party.direction = 0; /* north: target is (2,1). */
    state.world.party.champions[0].direction = 3;
    state.world.party.champions[0].food = -1;
    state.world.party.champions[0].water = -1;
    things.loaded = 1;
    things.squareFirstThings = squareFirstThings;
    things.squareFirstThingCount = 25;
    state.world.things = &things;

    ASSERT_EQ(M11_GameView_TriggerNonMeleeActionByIndex(
                  &state, 0, DM1_ACTION_FUSE),
              1,
              "FUSE without Lord Chaos keeps F0407 ActionPerformed true");
    ASSERT_EQ(state.world.party.champions[0].direction, 0,
              "FUSE without Lord Chaos mirrors F0406 champion direction");
    ASSERT_EQ(state.actionDisabledTicks[0],
              action_disabled_ticks_for_test(DM1_ACTION_FUSE) - 1,
              "performed FUSE C11=T+D, post-End T+1");
    ASSERT_EQ(state.world.gameWon, 0,
              "FUSE without Lord Chaos does not trigger the ending");
}

static void test_fuse_out_of_bounds_keeps_action_performed_without_explosion(void) {
    static M11_GameViewState state;
    struct DungeonDatState_Compat dungeon;
    struct DungeonMapDesc_Compat maps[1];
    struct DungeonMapTiles_Compat tiles[1];
    unsigned char squareData[25];
    int i;

    seed_state(&state, 100, 43);
    memset(&dungeon, 0, sizeof(dungeon));
    memset(maps, 0, sizeof(maps));
    memset(tiles, 0, sizeof(tiles));
    memset(squareData, 0, sizeof(squareData));
    for (i = 0; i < 25; ++i) {
        squareData[i] = square_for_test(DUNGEON_ELEMENT_CORRIDOR, 0);
    }

    dungeon.header.mapCount = 1;
    dungeon.maps = maps;
    dungeon.tiles = tiles;
    dungeon.tilesLoaded = 1;
    maps[0].width = 5;
    maps[0].height = 5;
    tiles[0].squareData = squareData;
    tiles[0].squareCount = 25;
    state.world.dungeon = &dungeon;
    state.world.party.mapIndex = 0;
    state.world.partyMapIndex = 0;
    state.world.party.mapX = 0;
    state.world.party.mapY = 0;
    state.world.party.direction = 3; /* west: target is (-1,0). */
    state.world.party.champions[0].direction = 1;
    state.world.party.champions[0].food = -1;
    state.world.party.champions[0].water = -1;

    ASSERT_EQ(M11_GameView_TriggerNonMeleeActionByIndex(
                  &state, 0, DM1_ACTION_FUSE),
              1,
              "out-of-bounds FUSE keeps F0407 ActionPerformed true");
    ASSERT_EQ(state.world.party.champions[0].direction, 3,
              "out-of-bounds FUSE still mirrors F0406 direction");
    ASSERT_EQ(state.world.explosions.count, 0,
              "out-of-bounds FUSE skips the guarded F0225 explosion");
    ASSERT_EQ(state.actionDisabledTicks[0],
              action_disabled_ticks_for_test(DM1_ACTION_FUSE) - 1,
              "performed out-of-bounds FUSE C11=T+D, post-End T+1");
    ASSERT_EQ(state.world.gameWon, 0,
              "out-of-bounds FUSE does not trigger the ending");
}

static void test_fuse_complete_fluxcage_sets_m11_game_won_gate(void) {
    static M11_GameViewState state;
    struct DungeonDatState_Compat dungeon;
    struct DungeonMapDesc_Compat maps[1];
    struct DungeonMapTiles_Compat tiles[1];
    unsigned char squareData[25];
    unsigned short squareFirstThings[25];
    struct DungeonThings_Compat things;
    struct DungeonGroup_Compat groups[2];
    struct DungeonExplosion_Compat sourceExplosions[1];
    struct DungeonTextString_Compat textStrings[2];
    unsigned char rawExplosions[4];
    unsigned char rawTextStringData[8];
    unsigned short textData[6];
    int partyFluxcageCount = -1;
    int chaosFluxcageCount = -1;
    int fireballAttackSeen[6] = {0, 0, 0, 0, 0, 0};
    int harmAttackSeen[6] = {0, 0, 0, 0, 0, 0};
    int fireballBurstCount = 0;
    int harmBurstCount = 0;
    int artifactMapX = -1;
    int artifactMapY = -1;
    int artifactElement = -1;
    int artifactProjectiles = -1;
    int artifactExplosions = -1;
    int artifactProjectileGfx = -1;
    int artifactExplosionType = -1;
    int replayType = 0;
    int replayAttack = 0;
    int replayCreatureType = 0;
    int i;
    uint32_t gameTickAtWin;

    seed_state(&state, 100, 41);
    memset(&dungeon, 0, sizeof(dungeon));
    memset(maps, 0, sizeof(maps));
    memset(tiles, 0, sizeof(tiles));
    memset(squareData, 0, sizeof(squareData));
    memset(squareFirstThings, 0xFF, sizeof(squareFirstThings));
    memset(&things, 0, sizeof(things));
    memset(groups, 0, sizeof(groups));
    memset(sourceExplosions, 0, sizeof(sourceExplosions));
    memset(textStrings, 0, sizeof(textStrings));
    memset(rawExplosions, 0, sizeof(rawExplosions));
    memset(rawTextStringData, 0xFF, sizeof(rawTextStringData));
    memset(textData, 0, sizeof(textData));
    for (i = 0; i < 25; ++i) {
        squareData[i] = square_for_test(DUNGEON_ELEMENT_CORRIDOR, 0);
        squareFirstThings[i] = THING_ENDOFLIST;
    }

    dungeon.header.mapCount = 1;
    dungeon.maps = maps;
    dungeon.tiles = tiles;
    dungeon.tilesLoaded = 1;
    maps[0].width = 5;
    maps[0].height = 5;
    tiles[0].squareData = squareData;
    tiles[0].squareCount = 25;
    squareFirstThings[0] = make_thing(THING_TYPE_TEXTSTRING, 1);
    squareFirstThings[(1 * 5) + 1] = make_thing(THING_TYPE_EXPLOSION, 0);
    squareFirstThings[(2 * 5) + 1] = make_thing(THING_TYPE_GROUP, 0);
    squareFirstThings[(4 * 5) + 4] = make_thing(THING_TYPE_GROUP, 1);
    squareData[(1 * 5) + 1] |= DUNGEON_SQUARE_MASK_THING_LIST;
    state.world.dungeon = &dungeon;
    state.world.party.mapIndex = 0;
    state.world.partyMapIndex = 0;
    state.world.party.mapX = 2;
    state.world.party.mapY = 2;
    state.world.party.direction = 0; /* north: target is (2,1). */

    groups[0].next = THING_ENDOFLIST;
    groups[0].creatureType = DM1_CREATURE_LORD_CHAOS_ID;
    groups[0].count = 0;
    groups[0].health[0] = 10000;
    groups[0].cells = 0x12;
    groups[0].direction = 1;
    groups[1].next = THING_ENDOFLIST;
    groups[1].creatureType = DM1_CREATURE_TYPE_SCREAMER;
    groups[1].count = 0;
    groups[1].health[0] = 37;
    groups[1].cells = 0xFF;
    groups[1].direction = 3;

    textData[0] = pack_text3(0, 5, 8);      /* AFI */
    textData[1] = pack_text3(17, 18, 19);   /* RST */
    textData[2] = pack_text3(31, 31, 31);   /* end */
    textData[3] = pack_text3(1, 18, 4);     /* BSE */
    textData[4] = pack_text3(2, 14, 13);    /* CON */
    textData[5] = pack_text3(3, 31, 31);    /* D + end */
    textStrings[0].next = THING_ENDOFLIST;
    textStrings[0].visible = 0;
    textStrings[0].textDataWordOffset = 0;
    textStrings[1].next = make_thing(THING_TYPE_TEXTSTRING, 0);
    textStrings[1].visible = 0;
    textStrings[1].textDataWordOffset = 3;
    rawTextStringData[0] = 0xFEu;
    rawTextStringData[1] = 0xFFu;
    rawTextStringData[4] = (unsigned char)(make_thing(THING_TYPE_TEXTSTRING, 0) & 0xFFu);
    rawTextStringData[5] = (unsigned char)(make_thing(THING_TYPE_TEXTSTRING, 0) >> 8);

    /* The displayed C50 is a field object, not a generic explosion sprite.
     * Its live record must be backed by the original four-byte C15 owner. */
    sourceExplosions[0].next = THING_ENDOFLIST;
    sourceExplosions[0].type = C050_EXPLOSION_FLUXCAGE;
    sourceExplosions[0].centered = 1;
    sourceExplosions[0].attack = 255;
    rawExplosions[0] = (unsigned char)(THING_ENDOFLIST & 0xffu);
    rawExplosions[1] = (unsigned char)(THING_ENDOFLIST >> 8);
    rawExplosions[2] = (unsigned char)(C050_EXPLOSION_FLUXCAGE | 0x80u);
    rawExplosions[3] = 255u;

    things.loaded = 1;
    things.squareFirstThings = squareFirstThings;
    things.squareFirstThingCount = 25;
    things.groups = groups;
    things.groupCount = 2;
    things.explosions = sourceExplosions;
    things.explosionCount = 1;
    things.textStrings = textStrings;
    things.textStringCount = 2;
    things.textData = textData;
    things.textDataWordCount = 6;
    things.rawThingData[THING_TYPE_TEXTSTRING] = rawTextStringData;
    things.thingCounts[THING_TYPE_TEXTSTRING] = 2;
    things.rawThingData[THING_TYPE_EXPLOSION] = rawExplosions;
    things.thingCounts[THING_TYPE_EXPLOSION] = 1;
    state.world.things = &things;
    state.world.creatureAICount = 2;
    state.world.creatureAI[0].stateKind = AI_STATE_ATTACK;
    state.world.creatureAI[0].groupMapIndex = 0;
    state.world.creatureAI[0].groupMapX = 2;
    state.world.creatureAI[0].groupMapY = 1;
    state.world.creatureAI[0].creatureType = DM1_CREATURE_LORD_CHAOS_ID;
    state.world.creatureAI[0].groupCells = 0x12;
    state.world.creatureAI[0].groupDirection = 1;
    state.world.creatureAI[0].reserved0 = 0;
    state.world.creatureAI[1].stateKind = AI_STATE_WANDER;
    state.world.creatureAI[1].groupMapIndex = 0;
    state.world.creatureAI[1].groupMapX = 4;
    state.world.creatureAI[1].groupMapY = 4;
    state.world.creatureAI[1].creatureType = DM1_CREATURE_TYPE_SCREAMER;
    state.world.creatureAI[1].groupCells = 0xFF;
    state.world.creatureAI[1].groupDirection = 3;
    state.world.creatureAI[1].reserved0 = 1;

    state.world.explosions.count = 5;
    state.world.explosions.entries[0].reserved0 = 1;
    state.world.explosions.entries[0].explosionType = C050_EXPLOSION_FLUXCAGE;
    state.world.explosions.entries[0].mapIndex = 0;
    state.world.explosions.entries[0].mapX = 1;
    state.world.explosions.entries[0].mapY = 1;
    state.world.explosions.entries[0].slotIndex = 0;
    state.world.explosions.entries[0].centered = 1;
    state.world.explosions.entries[0].attack = 255;
    state.world.explosions.entries[0].cell = EXPLOSION_CELL_CENTERED;
    state.world.explosions.entries[0].sourceC15Fingerprint =
        dm1_v1_c15_layout_fingerprint_pc34(rawExplosions, 4u);
    state.world.explosions.entries[0].sourceC25Priority = 0;
    state.world.explosions.entries[1].reserved0 = 1;
    state.world.explosions.entries[1].explosionType = C050_EXPLOSION_FLUXCAGE;
    state.world.explosions.entries[1].mapIndex = 0;
    state.world.explosions.entries[1].mapX = 2;
    state.world.explosions.entries[1].mapY = 0;
    state.world.explosions.entries[2].reserved0 = 1;
    state.world.explosions.entries[2].explosionType = C050_EXPLOSION_FLUXCAGE;
    state.world.explosions.entries[2].mapIndex = 0;
    state.world.explosions.entries[2].mapX = 2;
    state.world.explosions.entries[2].mapY = 2;
    state.world.explosions.entries[3].reserved0 = 1;
    state.world.explosions.entries[3].explosionType = C050_EXPLOSION_FLUXCAGE;
    state.world.explosions.entries[3].mapIndex = 0;
    state.world.explosions.entries[3].mapX = 3;
    state.world.explosions.entries[3].mapY = 1;
    state.world.explosions.entries[4].reserved0 = 1;
    state.world.explosions.entries[4].explosionType = C050_EXPLOSION_FLUXCAGE;
    state.world.explosions.entries[4].mapIndex = 0;
    state.world.explosions.entries[4].mapX = 2;
    state.world.explosions.entries[4].mapY = 1;

    ASSERT_EQ(M11_GameView_ProbeViewportArtifactCounts(
                  &state, 1, -1, &artifactMapX, &artifactMapY,
                  &artifactElement, &artifactProjectiles,
                  &artifactExplosions, &artifactProjectileGfx,
                  &artifactExplosionType),
              1,
              "FUSE complete fixture can sample the left-front fluxcage square");
    ASSERT_EQ(artifactMapX, 1,
              "FUSE complete fixture left-front sample uses fluxcage x");
    ASSERT_EQ(artifactMapY, 1,
              "FUSE complete fixture left-front sample uses fluxcage y");
    ASSERT_EQ(artifactExplosions, 1,
              "FUSE complete fixture sees the live fluxcage before endgame hide gate");
    ASSERT_EQ(artifactExplosionType, C050_EXPLOSION_FLUXCAGE,
              "FUSE complete fixture exposes the fluxcage type before F0446 hide gate");

    /* ENDGAME.C F0446:924-960 intends C2 victory music. This synthetic
     * world has no authenticated SONG.DAT; F0740/F0743 admission must
     * remain closed. Positive original C2 binding lives in the dedicated
     * test_dm1_v1_f0740_f0743_music_source_gate original-media test. */
    const int musicTrackBeforeFuse = state.audioState.lastMusicTrackId;
    ASSERT_EQ(state.dm1MusicSourceBound, 0,
              "unbound FUSE fixture has no authenticated SONG.DAT admission");
    ASSERT_EQ(state.audioState.titleMusicPlayRequestCount, 0,
              "unbound FUSE fixture begins without source music requests");
    ASSERT_EQ(DM1_Endgame_GetEndingParams()->victoryMusicId, 2,
              "source F0446 plan still intends C2 victory music");
    ASSERT_EQ(M11_GameView_TriggerNonMeleeActionByIndex(
                  &state, 0, DM1_ACTION_FUSE),
              1,
              "FUSE with complete Fluxcage triggers the fuse ending");
    ASSERT_EQ(groups[0].creatureType, DM1_CREATURE_GREY_LORD_ID,
              "FUSE complete turns Lord Chaos into the Grey Lord");
    ASSERT_EQ(groups[0].health[0], 10000,
              "FUSE complete heals Grey Lord per F0446");
    ASSERT_EQ(groups[0].cells, 0xFF,
              "FUSE complete centers Grey Lord per F0446");
    ASSERT_EQ(groups[0].direction, 2,
              "FUSE complete faces Grey Lord opposite the party");
    ASSERT_EQ(state.world.creatureAI[0].creatureType, DM1_CREATURE_GREY_LORD_ID,
              "FUSE complete updates active AI creature type mirror");
    ASSERT_EQ(state.world.creatureAI[0].groupCells, 0xFF,
              "FUSE complete updates active AI group-cell mirror");
    ASSERT_EQ(state.world.creatureAI[0].groupDirection, 2,
              "FUSE complete updates active AI group-direction mirror");
    ASSERT_EQ(squareFirstThings[(2 * 5) + 1], make_thing(THING_TYPE_GROUP, 0),
              "FUSE complete keeps the Grey Lord group on its square");
    ASSERT_EQ(squareFirstThings[(4 * 5) + 4], THING_ENDOFLIST,
              "FUSE complete deletes non-Grey-Lord groups from the map");
    ASSERT_EQ(state.world.creatureAICount, 1,
              "FUSE complete removes active AI entries for deleted groups");
    ASSERT_EQ(state.world.magic.magicalLightAmount, 200,
              "FUSE complete applies F0446 magical light amount");
    ASSERT_EQ(state.world.magic.fireShieldDefense, 100,
              "FUSE complete applies F0446 fire shield defense");
    ASSERT_EQ(state.world.magic.spellShieldDefense, 100,
              "FUSE complete applies F0446 spell shield defense");
    ASSERT_EQ(state.world.magic.partyShieldDefense, 100,
              "FUSE complete applies F0446 party shield defense");
    ASSERT_EQ(M11_GameView_GetEndgameDoNotDrawFluxcages(&state), 1,
              "FUSE complete sets F0446 do-not-draw-fluxcages gate");
    artifactMapX = artifactMapY = artifactElement = -1;
    artifactProjectiles = artifactExplosions = -1;
    artifactProjectileGfx = artifactExplosionType = -1;
    ASSERT_EQ(M11_GameView_ProbeViewportArtifactCounts(
                  &state, 1, -1, &artifactMapX, &artifactMapY,
                  &artifactElement, &artifactProjectiles,
                  &artifactExplosions, &artifactProjectileGfx,
                  &artifactExplosionType),
              1,
              "FUSE complete samples the left-front square after F0446 hide gate");
    ASSERT_EQ(artifactMapX, 1,
              "FUSE complete post-hide sample keeps fluxcage square x");
    ASSERT_EQ(artifactMapY, 1,
              "FUSE complete post-hide sample keeps fluxcage square y");
    ASSERT_EQ(artifactExplosions, 0,
              "FUSE complete hides surviving fluxcages from viewport sampling");
    ASSERT_EQ(artifactExplosionType, -1,
              "FUSE complete hides surviving fluxcage explosion type from viewport sampling");
    ASSERT_EQ(F0871_RUNTIME_CountFluxcagesOnSquare_Compat(
                  &state.world.explosions, 0, 2, 2, &partyFluxcageCount),
              1,
              "FUSE complete can count party-square fluxcages");
    ASSERT_EQ(partyFluxcageCount, 0,
              "FUSE complete removes F0446 party-square fluxcages");
    ASSERT_EQ(F0871_RUNTIME_CountFluxcagesOnSquare_Compat(
                  &state.world.explosions, 0, 2, 1, &chaosFluxcageCount),
              1,
              "FUSE complete can count Lord Chaos-square fluxcages");
    ASSERT_EQ(chaosFluxcageCount, 0,
              "FUSE complete removes F0446 Lord Chaos-square fluxcages");
    for (i = 0; i < EXPLOSION_LIST_CAPACITY; ++i) {
        const struct ExplosionInstance_Compat* e =
            &state.world.explosions.entries[i];
        if (e->reserved0 == 0) continue;
        if (e->explosionType != C000_EXPLOSION_FIREBALL) continue;
        if (e->mapIndex != 0 || e->mapX != 2 || e->mapY != 1) continue;
        if (e->cell != EXPLOSION_CELL_CENTERED) continue;
        if (e->attack >= 55 && e->attack <= 255 &&
            ((e->attack - 55) % 40) == 0) {
            fireballAttackSeen[(e->attack - 55) / 40] += 1;
        }
        fireballBurstCount++;
    }
    ASSERT_EQ(fireballBurstCount, 7,
              "FUSE complete creates the F0446 opening fireball burst plus final fireball");
    for (i = 0; i < 6; ++i) {
        int expected = (i == 5) ? 2 : 1;
        ASSERT_EQ(fireballAttackSeen[i], expected,
                  "FUSE complete creates source fireball attacks and final 255");
    }
    fireballBurstCount = 0;
    for (i = 0; i < EXPLOSION_LIST_CAPACITY; ++i) {
        const struct ExplosionInstance_Compat* e =
            &state.world.explosions.entries[i];
        if (e->reserved0 == 0) continue;
        if (e->explosionType != C003_EXPLOSION_HARM_NON_MATERIAL) continue;
        if (e->mapIndex != 0 || e->mapX != 2 || e->mapY != 1) continue;
        if (e->cell != EXPLOSION_CELL_CENTERED) continue;
        if (e->attack >= 55 && e->attack <= 255 &&
            ((e->attack - 55) % 40) == 0) {
            harmAttackSeen[(e->attack - 55) / 40] += 1;
        }
        harmBurstCount++;
    }
    ASSERT_EQ(harmBurstCount, 8,
              "FUSE complete keeps fuse HNM plus F0446 HNM burst and final HNM");
    for (i = 0; i < 6; ++i) {
        int expected = (i == 5) ? 3 : 1;
        ASSERT_EQ(harmAttackSeen[i], expected,
                  "FUSE complete creates source HNM attacks and final 255s");
    }
    ASSERT_EQ(state.audioState.lastSoundIndex, DM1_SND_BUZZ,
              "FUSE complete requests F0446 buzz sound");
    ASSERT_EQ(state.endgameBuzzRequestCount, 13,
              "FUSE complete requests initial plus Chaos/Order buzz sounds");
    ASSERT_EQ(state.endgameChaosOrderSwitchCount, 12,
              "FUSE complete records F0446 nested Chaos/Order switch count");
    ASSERT_EQ(state.endgameFuseSequenceUpdateTicks, 24,
              "FUSE complete records F0446 nested fuse-update cadence");
    ASSERT_EQ(state.endgameFuseSequenceTotalUpdateTicks, 45,
              "FUSE complete records all F0445 update calls plus text messages");
    ASSERT_EQ(state.endgameFuseSequenceFrameReplayTicks, 45,
              "FUSE complete queues every F0445 update for presentation replay");
    ASSERT_EQ(state.endgameFuseSequenceFrameReplayRemainingTicks, 45,
              "FUSE complete starts with all F0445 replay frames pending");
    ASSERT_EQ(M11_GameView_GetEndgameFuseReplayEventCount(&state), 45,
              "FUSE complete records one presentation event per F0445 replay frame");
    ASSERT_EQ(M11_GameView_GetEndgameFuseReplayCursor(&state), 0,
              "FUSE complete has not replayed any F0445 presentation event yet");
    ASSERT_EQ(M11_GameView_GetEndgameFuseReplayCurrentEvent(
                  &state, &replayType, &replayAttack, &replayCreatureType),
              0,
              "FUSE complete has no current presentation event before idle replay");
    ASSERT_EQ(replayType, M11_ENDGAME_F0445_EVENT_NONE,
              "FUSE complete current replay event starts empty");
    ASSERT_EQ(state.endgameTextMessageDelayTicks, 1560,
              "FUSE complete records F0446 780-tick delay per text message");
    ASSERT_EQ(state.dm1MusicSourceBound, 0,
              "FUSE completion does not invent authentic SONG.DAT admission");
    ASSERT_EQ(state.audioState.lastMusicTrackId, musicTrackBeforeFuse,
              "unbound FUSE completion preserves the previous music track");
    ASSERT_EQ(state.audioState.titleMusicPlayRequestCount, 0,
              "unbound FUSE completion does not request unauthenticated music");
    ASSERT_EQ(state.audioState.titleMusicQueuedCount <=
                  state.audioState.titleMusicPlayRequestCount,
              1,
              "F0446 queues source SONG.DAT only through a real audio backend");
    ASSERT_EQ(state.endgameFinalDelayTicks,
              DM1_Endgame_GetEndingParams()->finalDelayTicks,
              "FUSE complete records F0446 final delay ticks");
    ASSERT_EQ(state.endgameFuseSequenceDelayTicks, 2160,
              "FUSE complete records total F0446 text plus final delay ticks");
    ASSERT_EQ(state.endgameFuseSequenceDelayRemainingTicks, 2160,
              "FUSE complete arms non-blocking F0446 delay countdown");
    ASSERT_EQ(state.endgameFinalHandoffReady, 0,
              "FUSE complete waits before marking final endgame handoff ready");
    ASSERT_EQ(M11_GameView_GetEndgameFinalHandoffReady(&state), 0,
              "FUSE complete public handoff query starts false");
    ASSERT_EQ(M11_GameView_GetEndgameFinalPresentationReady(&state), 0,
              "FUSE complete final presentation query starts false");
    ASSERT_EQ(state.endgameRestartAllowed,
              DM1_Endgame_GetEndingParams()->restartAllowedAfterWin,
              "FUSE complete records F0446 restart disallow gate");
    ASSERT_EQ(state.endgameCalledWithTrue,
              DM1_Endgame_GetEndingParams()->endgameCalledWithTrue,
              "FUSE complete records F0444 Endgame(TRUE) handoff");
    ASSERT_EQ(state.world.explosions.count, 18,
              "FUSE complete keeps cages, fuse effect, bursts, and final pair");
    ASSERT_EQ(state.world.gameWon, 1,
              "FUSE complete sets M10 world game-won state");
    ASSERT_EQ(M11_GameView_IsGameWon(&state), 1,
              "FUSE complete sets M11 input/render game-won gate");
    ASSERT_EQ((int)M11_GameView_GetGameWonTick(&state), 41,
              "FUSE complete stores current game tick as game-won tick");
    gameTickAtWin = state.world.gameTick;
    ASSERT_EQ(M11_GameView_AdvanceIdleTick(&state), M11_GAME_INPUT_REDRAW,
              "FUSE complete first F0445 replay frame requests redraw");
    ASSERT_EQ(M11_GameView_GetEndgameFuseReplayCursor(&state), 1,
              "FUSE complete first idle tick advances the presentation cursor");
    ASSERT_EQ(M11_GameView_GetEndgameFuseReplayCurrentEvent(
                  &state, &replayType, &replayAttack, &replayCreatureType),
              1,
              "FUSE complete first idle tick exposes a current presentation event");
    ASSERT_EQ(replayType, M11_ENDGAME_F0445_EVENT_SETUP,
              "FUSE complete first replay event is the source setup redraw");
    ASSERT_EQ(replayAttack, 0,
              "FUSE complete setup replay carries no explosion attack");
    ASSERT_EQ(replayCreatureType, 0,
              "FUSE complete setup replay carries no creature morph");
    ASSERT_EQ(state.endgameFuseSequenceFrameReplayRemainingTicks, 44,
              "FUSE complete first idle tick consumes one F0445 replay frame");
    ASSERT_EQ(state.endgameFuseSequenceDelayRemainingTicks, 2160,
              "FUSE complete waits to start delay countdown until F0445 frames replay");
    ASSERT_EQ(state.endgameFinalHandoffReady, 0,
              "FUSE complete first replay tick does not mark final handoff ready");
    ASSERT_EQ(M11_GameView_GetEndgameFinalHandoffReady(&state), 0,
              "FUSE complete public handoff query stays false while replaying");
    ASSERT_EQ(M11_GameView_GetEndgameFinalPresentationReady(&state), 0,
              "FUSE complete final presentation query stays false while replaying");
    ASSERT_EQ(M11_GameView_HandleInput(&state, M12_MENU_INPUT_BACK),
              M11_GAME_INPUT_IGNORED,
              "FUSE complete ignores BACK before final endgame presentation");
    ASSERT_EQ(state.world.gameTick, gameTickAtWin,
              "FUSE complete F0445 replay does not advance source game time");
    /* ENDGAME.C F0446 performs Delay(780) immediately after each of the two
     * text-message F0445 redraws.  Drain event-local waits in source order;
     * a fixed 44-call loop incorrectly assumes all redraws are contiguous. */
    for (i = 0;
         state.endgameFuseSequenceFrameReplayRemainingTicks > 0 && i < 2000;
         ++i) {
        (void)M11_GameView_AdvanceIdleTick(&state);
    }
    ASSERT_EQ(i < 2000, 1,
              "FUSE complete drains replay frames and first text delay within source bound");
    ASSERT_EQ(M11_GameView_GetEndgameFuseReplayCursor(&state), 45,
              "FUSE complete drains the full presentation event cursor");
    ASSERT_EQ(M11_GameView_GetEndgameFuseReplayCurrentEvent(
                  &state, &replayType, &replayAttack, &replayCreatureType),
              1,
              "FUSE complete keeps the last replay event inspectable after draining frames");
    ASSERT_EQ(replayType, M11_ENDGAME_F0445_EVENT_TEXT_MESSAGE,
              "FUSE complete last replay event is the final source text-message redraw");
    ASSERT_EQ(state.endgameFuseSequenceFrameReplayRemainingTicks, 0,
              "FUSE complete drains all F0445 replay frames before delay");
    ASSERT_EQ(state.endgameFuseSequenceDelayRemainingTicks, 1380,
              "FUSE complete consumed first F0446 text delay before second message redraw");
    for (i = 0; i < 780; ++i) {
        (void)M11_GameView_AdvanceIdleTick(&state);
    }
    ASSERT_EQ(state.endgameFuseSequenceDelayRemainingTicks, 600,
              "FUSE complete consumes second F0446 text delay after its redraw");
    ASSERT_EQ(M11_GameView_AdvanceIdleTick(&state), M11_GAME_INPUT_REDRAW,
              "FUSE complete first final-delay countdown tick requests redraw");
    ASSERT_EQ(state.endgameFuseSequenceDelayRemainingTicks, 599,
              "FUSE complete starts final F0446 Delay(600) after both text waits");
    ASSERT_EQ(state.world.gameTick, gameTickAtWin,
              "FUSE complete delay countdown still does not advance source game time");
    for (i = 0; i < 599; ++i) {
        (void)M11_GameView_AdvanceIdleTick(&state);
    }
    ASSERT_EQ(state.endgameFuseSequenceDelayRemainingTicks, 0,
              "FUSE complete endgame delay countdown drains exactly");
    ASSERT_EQ(state.endgameFinalHandoffReady, 1,
              "FUSE complete marks final handoff ready when delay drains");
    ASSERT_EQ(M11_GameView_GetEndgameFinalHandoffReady(&state), 1,
              "FUSE complete public handoff query flips when delay drains");
    ASSERT_EQ(M11_GameView_GetEndgameFinalPresentationReady(&state), 1,
              "FUSE complete final presentation query flips when delay drains");
    ASSERT_EQ(M11_GameView_AdvanceIdleTick(&state), M11_GAME_INPUT_IGNORED,
              "FUSE complete completed endgame delay blocks idle gameplay ticks");
    ASSERT_EQ(state.world.gameTick, gameTickAtWin,
              "FUSE complete completed endgame still holds source game time");
    ASSERT_EQ(M11_GameView_GetMessageLogCount(&state), 3,
              "FUSE complete keeps status, final log, and source endgame text message");
    ASSERT_STR_EQ(M11_GameView_GetMessageLogEntry(&state, 2), "\nSECOND",
                  "FUSE complete prints F0446 text strings in A/B order without sort key");
    ASSERT_EQ(M11_GameView_HandleInput(&state, M12_MENU_INPUT_BACK),
              M11_GAME_INPUT_IGNORED,
              "FUSE complete fails closed without authentic F0444 presentation material");
}

static void test_endgame_restart_controls_respect_restart_allowed(void) {
    static M11_GameViewState state;
    unsigned char fbBlocked[320 * 200];
    unsigned char fbAllowed[320 * 200];
    int restartX = 0, restartY = 0, restartW = 0, restartH = 0;
    int quitX = 0, quitY = 0, quitW = 0, quitH = 0;

    init_fixture_state(&state);
    state.active = 1;
    state.assetsAvailable = 1;
    state.gameWon = 1;
    state.endgameFinalHandoffReady = 1;
    state.endgameCalledWithTrue = 1;
    state.endgameRestartAllowed = 0;
    memset(fbBlocked, 0, sizeof(fbBlocked));
    M11_GameView_Draw(&state, fbBlocked, 320, 200);

    state.endgameRestartAllowed = 1;
    memset(fbAllowed, 0, sizeof(fbAllowed));
    M11_GameView_Draw(&state, fbAllowed, 320, 200);

    (void)M11_GameView_GetV1EndgameRestartBox(1,
                                              &restartX, &restartY,
                                              &restartW, &restartH);
    (void)M11_GameView_GetV1EndgameQuitBox(1,
                                           &quitX, &quitY,
                                           &quitW, &quitH);
    ASSERT_EQ(fbBlocked[restartY * 320 + restartX] ==
                  fbAllowed[restartY * 320 + restartX],
              1,
              "F0444 does not synthesize restart pixels without source material");
    ASSERT_EQ(fbBlocked[quitY * 320 + quitX] ==
                  fbAllowed[quitY * 320 + quitX],
              1,
              "F0444 does not synthesize quit pixels without source material");

    state.endgameRestartAllowed = 0;
    state.endgameRestartRequested = 0;
    ASSERT_EQ(M11_GameView_HandlePointer(&state,
                                         restartX + restartW / 2,
                                         restartY + restartH / 2,
                                         1),
              M11_GAME_INPUT_IGNORED,
              "F0444 restart click is ignored when restart is disallowed");
    ASSERT_EQ(M11_GameView_GetEndgameRestartRequested(&state), 0,
              "F0444 disallowed restart click does not latch G0523");

    state.endgameRestartAllowed = 1;
    state.endgameFinalHandoffReady = 0;
    state.endgameCalledWithTrue = 1;
    ASSERT_EQ(M11_GameView_HandlePointer(&state,
                                         restartX + restartW / 2,
                                         restartY + restartH / 2,
                                         1),
              M11_GAME_INPUT_IGNORED,
              "F0444 restart click waits for the final presentation gate");
    ASSERT_EQ(M11_GameView_GetEndgameRestartRequested(&state), 0,
              "F0444 pre-final restart click does not latch G0523");

    state.endgameFinalHandoffReady = 1;
    ASSERT_EQ(M11_GameView_HandlePointer(&state,
                                         restartX + restartW / 2,
                                         restartY + restartH / 2,
                                         1),
              M11_GAME_INPUT_IGNORED,
              "F0444 restart click fails closed without authentic presentation material");
    ASSERT_EQ(M11_GameView_GetEndgameRestartRequested(&state), 0,
              "F0444 material rejection does not synthesize G0523 restart state");
    ASSERT_EQ(M11_GameView_HandlePointer(&state,
                                         quitX + quitW / 2,
                                         quitY + quitH / 2,
                                         1),
              M11_GAME_INPUT_IGNORED,
              "F0444 quit click fails closed without authentic presentation material");
}

static void test_dm1_d2_side_walls_sample_and_use_source_rects(void) {
    static M11_GameViewState state;
    struct DungeonDatState_Compat dungeon;
    struct DungeonMapDesc_Compat maps[1];
    struct DungeonMapTiles_Compat tiles[1];
    unsigned char squareData[25];
    int mapX = -1;
    int mapY = -1;
    int element = -1;
    int effective = -1;
    int wallLike = -1;
    int open = -1;
    int legacyLaneClear = -1;
    int draws = -1;
    int gfx = -1;
    int dstX = -1;
    int dstY = -1;
    int width = -1;
    int height = -1;
    int i;

    seed_state(&state, 100, 45);
    memset(&dungeon, 0, sizeof(dungeon));
    memset(maps, 0, sizeof(maps));
    memset(tiles, 0, sizeof(tiles));
    memset(squareData, 0, sizeof(squareData));
    for (i = 0; i < 25; ++i) {
        squareData[i] = square_for_test(DUNGEON_ELEMENT_CORRIDOR, 0);
    }

    dungeon.header.mapCount = 1;
    dungeon.maps = maps;
    dungeon.tiles = tiles;
    dungeon.tilesLoaded = 1;
    maps[0].width = 5;
    maps[0].height = 5;
    tiles[0].squareData = squareData;
    tiles[0].squareCount = 25;
    squareData[(1 * 5) + 1] = square_for_test(DUNGEON_ELEMENT_WALL, 0);
    squareData[(3 * 5) + 1] = square_for_test(DUNGEON_ELEMENT_WALL, 0);
    state.world.dungeon = &dungeon;
    state.world.party.mapIndex = 0;
    state.world.partyMapIndex = 0;
    state.world.party.mapX = 2;
    state.world.party.mapY = 3;
    state.world.party.direction = 0; /* north: D2L=(1,1), D2R=(3,1). */

    ASSERT_EQ(M11_GameView_ProbeDm1PrimarySideWallMaxForward(1), 3,
              "primary side-wall pass keeps D1/D2/D3 when D1C blocks");
    ASSERT_EQ(M11_GameView_ProbeDm1PrimarySideWallMaxForward(2), 3,
              "primary side-wall pass keeps D1/D2/D3 when D2C blocks");
    ASSERT_EQ(M11_GameView_ProbeDm1PrimarySideWallMaxForward(3), 3,
              "primary side-wall pass keeps D1/D2/D3 on open center lane");

    ASSERT_EQ(M11_GameView_ProbeViewportCellClass(
                  &state, 2, -1, &mapX, &mapY, NULL, &element,
                  &effective, &wallLike, &open),
              1,
              "D2L side wall sample resolves");
    ASSERT_EQ(mapX, 1, "D2L side wall x uses ReDMCSB F0150 2,-1");
    ASSERT_EQ(mapY, 1, "D2L side wall y uses ReDMCSB F0150 2,-1");
    ASSERT_EQ(element, DUNGEON_ELEMENT_WALL,
              "D2L side wall raw element is wall");
    ASSERT_EQ(effective, DUNGEON_ELEMENT_WALL,
              "D2L side wall effective element is wall");
    ASSERT_EQ(wallLike, 1, "D2L side wall is wall-like");
    ASSERT_EQ(open, 0, "D2L side wall is not open");
    ASSERT_EQ(M11_GameView_ProbeSideWallDrawEligibility(
                  &state, 2, -1, &legacyLaneClear, &draws),
              1,
              "D2L side wall draw eligibility resolves");
    ASSERT_EQ(draws, 1,
              "D2L source-order side-wall pass draws without waiting for D1");
    ASSERT_EQ(M11_GameView_ProbeSideWallRuntimeBlit(
                  2, -1, &gfx, &dstX, &dstY, &width, &height),
              1,
              "D2L runtime blit resolves");
    ASSERT_EQ(gfx, 101, "D2L runtime blit uses wall-set C08 graphic");
    ASSERT_EQ(dstX, 0, "D2L runtime blit uses C710 x1");
    ASSERT_EQ(dstY, 20, "D2L runtime blit uses G0163 y1");
    ASSERT_EQ(width, 75, "D2L runtime blit uses C710 inclusive width");
    ASSERT_EQ(height, 71, "D2L runtime blit uses G0163 inclusive height");

    ASSERT_EQ(M11_GameView_ProbeViewportCellClass(
                  &state, 2, 1, &mapX, &mapY, NULL, &element,
                  &effective, &wallLike, &open),
              1,
              "D2R side wall sample resolves");
    ASSERT_EQ(mapX, 3, "D2R side wall x uses ReDMCSB F0150 2,+1");
    ASSERT_EQ(mapY, 1, "D2R side wall y uses ReDMCSB F0150 2,+1");
    ASSERT_EQ(wallLike, 1, "D2R side wall is wall-like");
    ASSERT_EQ(M11_GameView_ProbeSideWallDrawEligibility(
                  &state, 2, 1, &legacyLaneClear, &draws),
              1,
              "D2R side wall draw eligibility resolves");
    ASSERT_EQ(draws, 1,
              "D2R source-order side-wall pass draws without waiting for D1");
    ASSERT_EQ(M11_GameView_ProbeSideWallRuntimeBlit(
                  2, 1, &gfx, &dstX, &dstY, &width, &height),
              1,
              "D2R runtime blit resolves");
    ASSERT_EQ(gfx, 100, "D2R runtime blit uses wall-set C07 graphic");
    ASSERT_EQ(dstX, 149, "D2R runtime blit uses C711 x1");
    ASSERT_EQ(dstY, 20, "D2R runtime blit uses G0163 y1");
    ASSERT_EQ(width, 75, "D2R runtime blit uses C711 inclusive width");
    ASSERT_EQ(height, 71, "D2R runtime blit uses G0163 inclusive height");
}

static void test_dm1_d1c_thieves_eye_mask_follows_opening_door_panel(void) {
    int srcX = -1;
    int srcY = -1;
    int dstX = -1;
    int dstY = -1;
    int width = -1;
    int height = -1;

    ASSERT_EQ(M11_GameView_ProbeDm1D1CThievesEyeMaskBlit(
                  0, &srcX, &srcY, &dstX, &dstY, &width, &height),
              0,
              "open D1C door skips thieves-eye mask like F0111 open-state return");

    ASSERT_EQ(M11_GameView_ProbeDm1D1CThievesEyeMaskBlit(
                  4, &srcX, &srcY, &dstX, &dstY, &width, &height),
              1,
              "closed D1C thieves-eye mask resolves");
    ASSERT_EQ(srcX, 0, "closed D1C mask src x");
    ASSERT_EQ(srcY, 0, "closed D1C mask src y");
    ASSERT_EQ(dstX, 64, "closed D1C mask dst x");
    ASSERT_EQ(dstY, 16, "closed D1C mask dst y");
    ASSERT_EQ(width, 96, "closed D1C mask width");
    ASSERT_EQ(height, 86, "closed D1C mask height");

    ASSERT_EQ(M11_GameView_ProbeDm1D1CThievesEyeMaskBlit(
                  2, &srcX, &srcY, &dstX, &dstY, &width, &height),
              1,
              "half-open D1C thieves-eye mask resolves through clipped panel");
    ASSERT_EQ(srcX, 0, "half-open D1C mask src x follows F0111 vertical panel");
    ASSERT_EQ(srcY, 43, "half-open D1C mask src y follows F0111 vertical panel");
    ASSERT_EQ(dstX, 64, "half-open D1C mask dst x");
    ASSERT_EQ(dstY, 15, "half-open D1C mask dst y");
    ASSERT_EQ(width, 96, "half-open D1C mask width");
    ASSERT_EQ(height, 45, "half-open D1C mask height");

    ASSERT_EQ(M11_GameView_ProbeDm1D1CThievesEyeMaskBlit(
                  5, &srcX, &srcY, &dstX, &dstY, &width, &height),
              1,
              "destroyed D1C thieves-eye mask keeps closed/destroyed panel");
    ASSERT_EQ(srcY, 0, "destroyed D1C mask uses closed/destroyed src y");
    ASSERT_EQ(height, 86, "destroyed D1C mask uses closed/destroyed height");

    ASSERT_EQ(M11_GameView_ProbeDm1CenterDoorPanelBlit(
                  0, 2, 1, -1, NULL, NULL, NULL, NULL, NULL, NULL),
              1,
              "vertical half-open D1C uses one vertical panel blit");
    ASSERT_EQ(M11_GameView_ProbeDm1CenterDoorPanelBlit(
                  0, 2, 0, -1, NULL, NULL, NULL, NULL, NULL, NULL),
              2,
              "horizontal half-open D1C uses LeftHorizontal and RightHorizontal");

    ASSERT_EQ(M11_GameView_ProbeDm1CenterDoorPanelBlit(
                  0, 2, 0, 0, &srcX, &srcY, &dstX, &dstY, &width, &height),
              1,
              "horizontal half-open D1C left half resolves");
    ASSERT_EQ(srcX, 23, "horizontal half-open D1C left source x from item 696 (G0186)");
    ASSERT_EQ(srcY, 0, "horizontal half-open D1C left source y from item 696 (G0186)");
    ASSERT_EQ(dstX, 64, "horizontal half-open D1C left dst x from item 696 (G0186)");
    ASSERT_EQ(dstY, 15, "horizontal half-open D1C left dst y from item 696 (G0186)");
    ASSERT_EQ(width, 25, "horizontal half-open D1C left width from item 696 (G0186)");
    ASSERT_EQ(height, 87, "horizontal half-open D1C left height from item 696 (G0186)");

    ASSERT_EQ(M11_GameView_ProbeDm1CenterDoorPanelBlit(
                  0, 2, 0, 1, &srcX, &srcY, &dstX, &dstY, &width, &height),
              1,
              "horizontal half-open D1C right half resolves");
    ASSERT_EQ(srcX, 48, "horizontal half-open D1C right source x from item 696 (G0186)");
    ASSERT_EQ(srcY, 0, "horizontal half-open D1C right source y from item 696 (G0186)");
    ASSERT_EQ(dstX, 136, "horizontal half-open D1C right dst x from item 696 (G0186)");
    ASSERT_EQ(dstY, 15, "horizontal half-open D1C right dst y from item 696 (G0186)");
    ASSERT_EQ(width, 24, "horizontal half-open D1C right width from item 696 (G0186)");
    ASSERT_EQ(height, 87, "horizontal half-open D1C right height from item 696 (G0186)");

    ASSERT_EQ(M11_GameView_ProbeDm1CenterDoorPanelBlit(
                  1, 2, 0, -1, NULL, NULL, NULL, NULL, NULL, NULL),
              2,
              "horizontal half-open D2C also uses two source halves");
    ASSERT_EQ(M11_GameView_ProbeDm1CenterDoorPanelBlit(
                  2, 2, 0, -1, NULL, NULL, NULL, NULL, NULL, NULL),
              2,
              "horizontal half-open D3C also uses two source halves");
}

static void test_dm1_side_doors_use_source_frame_halves(void) {
    int srcX = -1;
    int srcY = -1;
    int dstX = -1;
    int dstY = -1;
    int width = -1;
    int height = -1;

    ASSERT_EQ(M11_GameView_ProbeDm1SideDoorPanelBlit(
                  3, -1, 4, 1, 0, &srcX, &srcY, &dstX, &dstY, &width, &height),
              1,
              "closed D3L side door resolves through G0179");
    ASSERT_EQ(srcX, 1, "closed D3L side door source x from item 696 (G0179)");
    ASSERT_EQ(srcY, 0, "closed D3L side door source y from item 696 (G0179)");
    ASSERT_EQ(dstX, 30, "closed D3L side door dst x from item 696 (G0179)");
    ASSERT_EQ(dstY, 29, "closed D3L side door dst y from item 696 (G0179)");
    ASSERT_EQ(width, 43, "closed D3L side door width from item 696 (G0179)");
    ASSERT_EQ(height, 38, "closed D3L side door height from item 696 (G0179)");

    ASSERT_EQ(M11_GameView_ProbeDm1SideDoorPanelBlit(
                  3, -1, 2, 0, -1, NULL, NULL, NULL, NULL, NULL, NULL),
              2,
              "horizontal half-open D3L side door uses two G0179 halves");
    ASSERT_EQ(M11_GameView_ProbeDm1SideDoorPanelBlit(
                  3, -1, 2, 0, 0, &srcX, &srcY, &dstX, &dstY, &width, &height),
              1,
              "horizontal half-open D3L left half resolves");
    ASSERT_EQ(srcX, 9, "D3L horizontal left source x from item 696 (G0179)");
    ASSERT_EQ(dstX, 30, "D3L horizontal left dst x from item 696 (G0179)");
    ASSERT_EQ(width, 13, "D3L horizontal left width from item 696 (G0179)");
    ASSERT_EQ(height, 38, "D3L horizontal left height from item 696 (G0179)");
    ASSERT_EQ(M11_GameView_ProbeDm1SideDoorPanelBlit(
                  3, -1, 2, 0, 1, &srcX, &srcY, &dstX, &dstY, &width, &height),
              1,
              "horizontal half-open D3L right half resolves");
    ASSERT_EQ(srcX, 22, "D3L horizontal right source x from item 696 (G0179)");
    ASSERT_EQ(dstX, 66, "D3L horizontal right dst x from item 696 (G0179)");
    ASSERT_EQ(width, 8, "D3L horizontal right width from item 696 (G0179)");

    ASSERT_EQ(M11_GameView_ProbeDm1SideDoorPanelBlit(
                  3, 1, 2, 0, -1, NULL, NULL, NULL, NULL, NULL, NULL),
              2,
              "horizontal half-open D3R side door uses two G0181 halves");
    ASSERT_EQ(M11_GameView_ProbeDm1SideDoorPanelBlit(
                  3, 1, 2, 0, 0, &srcX, &srcY, &dstX, &dstY, &width, &height),
              1,
              "horizontal half-open D3R left half resolves");
    ASSERT_EQ(srcX, 9, "D3R horizontal left source x from item 696 (G0181)");
    ASSERT_EQ(dstX, 150, "D3R horizontal left dst x from item 696 (G0181)");
    ASSERT_EQ(width, 13, "D3R horizontal left width from item 696 (G0181)");
    ASSERT_EQ(M11_GameView_ProbeDm1SideDoorPanelBlit(
                  3, 1, 2, 0, 1, &srcX, &srcY, &dstX, &dstY, &width, &height),
              1,
              "horizontal half-open D3R right half resolves");
    ASSERT_EQ(srcX, 22, "D3R horizontal right source x from item 696 (G0181)");
    ASSERT_EQ(dstX, 186, "D3R horizontal right dst x from item 696 (G0181)");
    ASSERT_EQ(width, 8, "D3R horizontal right width from item 696 (G0181)");

    ASSERT_EQ(M11_GameView_ProbeDm1SideDoorPanelBlit(
                  2, -1, 4, 1, 0, &srcX, &srcY, &dstX, &dstY, &width, &height),
              1,
              "closed D2L side door resolves through G0182");
    ASSERT_EQ(srcX, 4, "closed D2L side door source x from item 696 (G0182)");
    ASSERT_EQ(srcY, 0, "closed D2L side door source y from item 696 (G0182)");
    ASSERT_EQ(dstX, 0, "closed D2L side door dst x from item 696 (G0182)");
    ASSERT_EQ(dstY, 24, "closed D2L side door dst y from item 696 (G0182)");
    ASSERT_EQ(width, 60, "closed D2L side door width from item 696 (G0182)");
    ASSERT_EQ(height, 59, "closed D2L side door height from item 696 (G0182)");

    ASSERT_EQ(M11_GameView_ProbeDm1SideDoorPanelBlit(
                  2, -1, 2, 0, -1, NULL, NULL, NULL, NULL, NULL, NULL),
              2,
              "horizontal half-open D2L side door uses two G0182 halves");
    ASSERT_EQ(M11_GameView_ProbeDm1SideDoorPanelBlit(
                  2, -1, 2, 0, 0, &srcX, &srcY, &dstX, &dstY, &width, &height),
              1,
              "horizontal half-open D2L left half resolves");
    ASSERT_EQ(srcX, 19, "D2L horizontal left source x from item 696 (G0182)");
    ASSERT_EQ(dstX, 0, "D2L horizontal left dst x from item 696 (G0182)");
    ASSERT_EQ(width, 13, "D2L horizontal left width from item 696 (G0182)");
    ASSERT_EQ(height, 59, "D2L horizontal left height from item 696 (G0182)");
    ASSERT_EQ(M11_GameView_ProbeDm1SideDoorPanelBlit(
                  2, -1, 2, 0, 1, &srcX, &srcY, &dstX, &dstY, &width, &height),
              1,
              "horizontal half-open D2L right half resolves");
    ASSERT_EQ(srcX, 32, "D2L horizontal right source x from item 696 (G0182)");
    ASSERT_EQ(dstX, 44, "D2L horizontal right dst x from item 696 (G0182)");
    ASSERT_EQ(width, 16, "D2L horizontal right width from item 696 (G0182)");

    ASSERT_EQ(M11_GameView_ProbeDm1SideDoorPanelBlit(
                  2, 1, 2, 0, -1, NULL, NULL, NULL, NULL, NULL, NULL),
              2,
              "horizontal half-open D2R side door uses two G0184 halves");
    ASSERT_EQ(M11_GameView_ProbeDm1SideDoorPanelBlit(
                  2, 1, 2, 0, 0, &srcX, &srcY, &dstX, &dstY, &width, &height),
              1,
              "horizontal half-open D2R left half resolves");
    ASSERT_EQ(srcX, 15, "D2R horizontal left source x from item 696 (G0184)");
    ASSERT_EQ(dstX, 164, "D2R horizontal left dst x from item 696 (G0184)");
    ASSERT_EQ(width, 17, "D2R horizontal left width from item 696 (G0184)");
    ASSERT_EQ(M11_GameView_ProbeDm1SideDoorPanelBlit(
                  2, 1, 2, 0, 1, &srcX, &srcY, &dstX, &dstY, &width, &height),
              1,
              "horizontal half-open D2R right half resolves");
    ASSERT_EQ(srcX, 32, "D2R horizontal right source x from item 696 (G0184)");
    ASSERT_EQ(dstX, 212, "D2R horizontal right dst x from item 696 (G0184)");
    ASSERT_EQ(width, 12, "D2R horizontal right width from item 696 (G0184)");

    ASSERT_EQ(M11_GameView_ProbeDm1SideDoorPanelBlit(
                  1, -1, 2, 0, -1, NULL, NULL, NULL, NULL, NULL, NULL),
              1,
              "horizontal half-open D1L side door draws only visible G0185 half");
    ASSERT_EQ(M11_GameView_ProbeDm1SideDoorPanelBlit(
                  1, -1, 2, 0, 0, &srcX, &srcY, &dstX, &dstY, &width, &height),
              1,
              "horizontal half-open D1L visible half resolves");
    ASSERT_EQ(srcX, 48, "D1L horizontal visible source x from item 696 (G0185)");
    ASSERT_EQ(dstX, 8, "D1L horizontal visible dst x from item 696 (G0185)");
    ASSERT_EQ(width, 24, "D1L horizontal visible width from item 696 (G0185)");
    ASSERT_EQ(height, 87, "D1L horizontal visible height from item 696 (G0185)");

    ASSERT_EQ(M11_GameView_ProbeDm1SideDoorPanelBlit(
                  1, 1, 2, 0, -1, NULL, NULL, NULL, NULL, NULL, NULL),
              1,
              "horizontal half-open D1R side door draws only visible G0187 half");
    ASSERT_EQ(M11_GameView_ProbeDm1SideDoorPanelBlit(
                  1, 1, 2, 0, 0, &srcX, &srcY, &dstX, &dstY, &width, &height),
              1,
              "horizontal half-open D1R visible half resolves");
    ASSERT_EQ(srcX, 23, "D1R horizontal visible source x from item 696 (G0187)");
    ASSERT_EQ(dstX, 192, "D1R horizontal visible dst x from item 696 (G0187)");
    ASSERT_EQ(width, 25, "D1R horizontal visible width from item 696 (G0187)");
    ASSERT_EQ(height, 87, "D1R horizontal visible height from item 696 (G0187)");
}

static void test_dm1_wall_ornament_flip_matches_f0107_pc34(void) {
    ASSERT_EQ(M11_GameView_ProbeDm1WallOrnamentFlip(0), 0,
              "D3L2 wall ornament is not flipped by F0107");
    ASSERT_EQ(M11_GameView_ProbeDm1WallOrnamentFlip(1), 1,
              "D3R2 wall ornament uses right-side horizontal flip");
    ASSERT_EQ(M11_GameView_ProbeDm1WallOrnamentFlip(2), 0,
              "D3L front wall ornament is not flipped");
    ASSERT_EQ(M11_GameView_ProbeDm1WallOrnamentFlip(4), 0,
              "D3R front wall ornament is not flipped");
    ASSERT_EQ(M11_GameView_ProbeDm1WallOrnamentFlip(6), 1,
              "D2R left wall ornament uses right-side horizontal flip");
    ASSERT_EQ(M11_GameView_ProbeDm1WallOrnamentFlip(9), 0,
              "D2R front wall ornament is not flipped");
    ASSERT_EQ(M11_GameView_ProbeDm1WallOrnamentFlip(11), 1,
              "D1R left wall ornament uses right-side horizontal flip");
    ASSERT_EQ(M11_GameView_ProbeDm1WallOrnamentFlip(12), 0,
              "D1C front wall ornament is not flipped");
    ASSERT_EQ(M11_GameView_ProbeDm1WallOrnamentFlip(-1), -1,
              "wall ornament flip probe rejects negative view index");
    ASSERT_EQ(M11_GameView_ProbeDm1WallOrnamentFlip(13), -1,
              "wall ornament flip probe rejects out-of-range view index");
}

static void test_f0231_zero_damage_emission_skips_hit_feedback(void) {
    static M11_GameViewState state;
    int xpBefore;
    int logBefore;

    seed_state(&state, 100, 7);
    state.world.party.activeChampionIndex = 0;
    state.world.lifecycle.champions[0]
        .skills20[DM1_SKILL_IDX_SWING].experience = 500;
    xpBefore = state.world.lifecycle.champions[0]
                   .skills20[DM1_SKILL_IDX_SWING].experience;
    logBefore = M11_GameView_GetMessageLogCount(&state);

    state.lastTickResult.emissionCount = 1;
    state.lastTickResult.emissions[0].kind = EMIT_DAMAGE_DEALT;
    state.lastTickResult.emissions[0].payload[0] = 0; /* champion */
    state.lastTickResult.emissions[0].payload[1] = 0; /* group */
    state.lastTickResult.emissions[0].payload[2] = 0; /* F0231 damage */
    state.lastTickResult.emissions[0].payload[3] = COMBAT_OUTCOME_MISS;

    M11_GameView_ProcessTickEmissions(&state);

    ASSERT_EQ(M11_GameView_GetMessageLogCount(&state), logBefore,
              "zero-damage F0231 emission does not log DAMAGE 0 DEALT");
    ASSERT_EQ(M11_GameView_GetCreatureHitOverlayTimer(&state), 0,
              "zero-damage F0231 emission does not show C014 hit overlay");
    ASSERT_EQ(state.world.lifecycle.champions[0]
                  .skills20[DM1_SKILL_IDX_SWING].experience,
              xpBefore,
              "zero-damage F0231 emission does not award synthetic damage XP");
}

static void test_spell_action_disable_emission_owns_cooldown(void) {
    static M11_GameViewState state;

    seed_state(&state, 100, 7);
    state.actionDisabledTicks[0] = 0;
    state.actionDisabledIndex[0] = 0xFFu;
    state.actionEnableSlotOrdinal[0] = 0xFFu;
    state.lastTickResult.emissionCount = 1;
    state.lastTickResult.emissions[0].kind = EMIT_ACTION_DISABLED;
    state.lastTickResult.emissions[0].payload[0] = 0;
    state.lastTickResult.emissions[0].payload[1] = 42;
    state.lastTickResult.emissions[0].payload[2] = 0xFF;
    state.lastTickResult.emissions[0].payload[3] = 0;

    M11_GameView_ProcessTickEmissions(&state);

    ASSERT_EQ(state.actionDisabledTicks[0], 42,
              "M11 consumes M10 F0412/F0330 action-disable emission");
    ASSERT_EQ(state.actionDisabledIndex[0], 0xFF,
              "spell cooldown keeps no Graphic560 action index");
    ASSERT_EQ(state.actionEnableSlotOrdinal[0], 0,
              "spell cooldown mirrors F0330 enable-action slot ordinal");
}

static void test_f0231_positive_damage_emission_skips_duplicate_xp(void) {
    static M11_GameViewState state;
    int xpBefore;
    int logBefore;

    seed_state(&state, 100, 7);
    state.world.party.activeChampionIndex = 0;
    state.world.lifecycle.champions[0]
        .skills20[DM1_SKILL_IDX_SWING].experience = 500;
    xpBefore = state.world.lifecycle.champions[0]
                   .skills20[DM1_SKILL_IDX_SWING].experience;
    logBefore = M11_GameView_GetMessageLogCount(&state);

    state.lastTickResult.emissionCount = 1;
    state.lastTickResult.emissions[0].kind = EMIT_DAMAGE_DEALT;
    state.lastTickResult.emissions[0].payload[0] = 0;  /* champion */
    state.lastTickResult.emissions[0].payload[1] = 0;  /* group */
    state.lastTickResult.emissions[0].payload[2] = 17; /* F0231 damage */
    state.lastTickResult.emissions[0].payload[3] = COMBAT_OUTCOME_HIT_DAMAGE;

    M11_GameView_ProcessTickEmissions(&state);

    ASSERT_EQ(M11_GameView_GetMessageLogCount(&state), logBefore + 1,
              "positive F0231 emission keeps DAMAGE feedback log");
    ASSERT_EQ(M11_GameView_GetCreatureHitOverlayTimer(&state) > 0, 1,
              "positive F0231 emission keeps C014 hit overlay");
    ASSERT_EQ(state.world.lifecycle.champions[0]
                  .skills20[DM1_SKILL_IDX_SWING].experience,
              xpBefore,
              "positive F0231 emission does not duplicate M10 damage XP");
}

/* IO.C F0070 and F0703: living formation cells, no world-time or RNG cost. */
static void test_dm1_f0070_native_formation_pointer(void) {
    static M11_GameViewState state;
    int d;
    for (d = 0; d < 4; ++d) {
        struct RngState_Compat rng;
        unsigned int hash, actualHash;
        int hand;
        seed_state(&state, 100, 7);
        state.world.party.direction = d;
        state.world.party.championCount = 3;
        state.world.party.champions[0].cell = d;
        state.world.party.champions[0].direction = (d + 1) & 3;
        state.world.party.champions[1] = state.world.party.champions[0];
        state.world.party.champions[1].cell = (d + 1) & 3;
        state.world.party.champions[2] = state.world.party.champions[0];
        state.world.party.champions[2].hp.current = 0; /* dead duplicate source cell */
        rng = state.world.masterRng;
        hand = state.leaderHandObjectPresent;
        F0891_ORCH_WorldHash_Compat(&state.world, &state.lastWorldHash);
        hash = state.lastWorldHash;
        ASSERT_EQ(M11_GameView_HasFormationCursor(&state), 0, "no formation cursor before pickup");
        ASSERT_EQ(M11_GameView_HandlePointerButton(&state, 282, 1, DM1_V1_MOUSE_MASK_LEFT_PC34),
                  M11_GAME_INPUT_REDRAW, "F0070 picks native icon zero");
        ASSERT_EQ(state.dm1HeldChampionIconOrdinal, 1, "formation holds icon separately");
        ASSERT_EQ(M11_GameView_HasFormationCursor(&state), 1, "formation owns source cursor with empty object hand");
        state.assetLoader.atariStDm1 = 1;
        ASSERT_EQ(M11_GameView_HasFormationCursor(&state), 0, "PC cursor excludes Atari layout");
        state.assetLoader.atariStDm1 = 0;
        ASSERT_EQ(state.lastWorldHash, hash, "pickup does not mutate world hash");
        ASSERT_EQ(M11_GameView_HandlePointerButtonRelease(&state, 282, 16, DM1_V1_MOUSE_MASK_RIGHT_PC34),
                  M11_GAME_INPUT_IGNORED, "right release preserves held formation");
        ASSERT_EQ(state.dm1HeldChampionIconOrdinal, 1, "right release does not drop hero");
        M11_GameView_HandlePointerMove(&state, 282, 16);
        ASSERT_EQ(M11_GameView_HandlePointerButtonRelease(&state, 282, 16, DM1_V1_MOUSE_MASK_LEFT_PC34),
                  M11_GAME_INPUT_REDRAW, "left release moves to empty native icon three");
        ASSERT_EQ(state.world.party.champions[0].cell, (d + 3) & 3, "empty destination cell rotation");
        ASSERT_EQ(state.world.party.champions[0].direction, d, "source faces party on release");
        ASSERT_EQ(state.world.party.champions[2].cell, d, "dead duplicate stays untouched");
        F0891_ORCH_WorldHash_Compat(&state.world, &actualHash);
        ASSERT_EQ(state.lastWorldHash, actualHash, "formation refreshes cached hash");
        M11_GameView_HandlePointerButton(&state, 282, 16, DM1_V1_MOUSE_MASK_LEFT_PC34);
        M11_GameView_HandlePointerButtonRelease(&state, 302, 1, DM1_V1_MOUSE_MASK_LEFT_PC34);
        ASSERT_EQ(state.world.party.champions[0].cell, (d + 1) & 3, "occupied destination receives held hero");
        ASSERT_EQ(state.world.party.champions[1].cell, (d + 3) & 3, "occupied destination swaps cells");
        state.world.party.champions[0].direction = (d + 2) & 3;
        M11_GameView_HandlePointerButton(&state, 302, 1, DM1_V1_MOUSE_MASK_LEFT_PC34);
        M11_GameView_HandlePointerButtonRelease(&state, 100, 100, DM1_V1_MOUSE_MASK_LEFT_PC34);
        ASSERT_EQ(state.world.party.champions[0].cell, (d + 1) & 3, "C129 outside restores source cell");
        ASSERT_EQ(state.world.party.champions[0].direction, d, "F0703 same-cell release restores direction");
        ASSERT_EQ(state.dm1HeldChampionIconOrdinal, 0, "C129 clears held icon");
        ASSERT_EQ(M11_GameView_HasFormationCursor(&state), 0, "release returns cursor ownership");
        ASSERT_EQ(state.world.gameTick, 7, "formation transaction costs no game tick");
        ASSERT_EQ(memcmp(&rng, &state.world.masterRng, sizeof(rng)), 0, "formation consumes no RNG");
        ASSERT_EQ(state.leaderHandObjectPresent, hand, "formation preserves object hand");
    }
}

int main(void) {
    if (getenv("FIRESTAFF_M11_NATIVE_POISON_FOCUS")) {
        test_native_c75_survivor_normal_damage_and_candidate_context();
        test_native_antivenin_mouth_clears_only_recipient_chains();
        printf("%d passed, %d failed\n", g_pass, g_fail);
        return g_fail ? 1 : 0;
    }
    if (getenv("FIRESTAFF_M11_POISON_SURVIVOR_FOCUS")) {
        test_poison_timeline_death_preserves_surviving_party_after_map_change();
        printf("%d passed, %d failed\n", g_pass, g_fail);
        return g_fail ? 1 : 0;
    }
    test_dm1_f0070_native_formation_pointer();
    printf("=== M11 Action Stamina Runtime Source-Lock Gate ===\n");
    printf("ReDMCSB: MENU.C G0494/F0407 and CHAMPION.C F0325\n\n");

    test_melee_contact_gate_reads_g0492_with_block_exception();
    test_projectile_action_required_mana_uses_g0496_route();
    test_block_action_spends_source_stamina();
    test_flip_action_prints_source_message_and_keeps_common_tail();
    test_throw_action_removes_action_hand_object();
    test_throw_full_projectile_list_still_accepts_f0328();
    test_throw_uses_post_f0304_throw_level_for_projectile();
    test_direct_throw_empty_action_hand_keeps_f0407_tail();
    test_throw_ven_potion_launches_removepotion_projectile();
    test_throw_ven_potion_advances_to_wall_impact_and_consumes();
    test_m10_owned_projectile_is_not_advanced_by_m11_tick();
    test_throw_ful_bomb_advances_to_wall_impact_and_consumes();
    test_throw_projectile_advances_after_scheduled_tick();
    test_projectile_creature_impact_at_zero_zero_applies_damage();
    test_projectile_creature_kill_spawns_f0190_death_smoke();
    test_projectile_creature_killed_some_drops_fixed_possessions();
    test_projectile_creature_killed_some_can_trigger_f0190_fear();
    test_projectile_creature_zero_scaled_attack_skips_poison_and_reaction();
    test_projectile_creature_impact_uses_target_cell_creature();
    test_projectile_non_material_creature_passes_through_without_impact();
    test_projectile_harm_non_material_hits_non_material_creature();
    test_projectile_fireball_heals_black_flame_without_explosion();
    test_projectile_creature_impact_keeps_thrown_sharp_weapon();
    test_projectile_door_hit_schedules_and_dispatches_destruction();
    test_projectile_magical_door_zero_adjusted_skips_sound();
    test_projectile_champion_hit_applies_poison_dose();
    test_native_c75_survivor_normal_damage_and_candidate_context();
    test_native_antivenin_mouth_clears_only_recipient_chains();
    test_poison_timeline_death_preserves_surviving_party_after_map_change();
    test_projectile_champion_hit_uses_f0321_defense_scale(0);
    test_projectile_champion_hit_uses_f0321_defense_scale(1);
    test_projectile_empty_party_cell_does_not_hit_champion();
    test_projectile_champion_hit_can_kill_party();
    test_thrown_potion_wall_impact_consumes_potion_thing();
    test_wall_storage_uses_f0032_with_normal_pointer();
    test_normal_throw_wall_impact_preserves_weapon_properties(0);
    test_normal_throw_wall_impact_preserves_weapon_properties(1);
    test_thrown_weapon_wall_impact_materializes_source_square();
    test_thrown_weapon_wall_impact_appends_source_square_raw_tail();
    test_native_wounded_throw_strength();
    test_leader_hand_throw_uses_f0328_temporary_action_hand(0);
    test_leader_hand_throw_uses_f0328_temporary_action_hand(3);
    test_leader_hand_throw_full_projectile_list_accepts_f0328();
    test_leader_hand_throw_waterskin_uses_f0140_charge_weight();
    test_leader_hand_throw_container_uses_f0140_recursive_weight();
    test_block_action_disables_champion_for_source_ticks();
    test_direct_parry_empty_front_uses_f0402_failure_tail();
    test_freeze_life_common_branch_decrements_charges();
    test_freeze_life_blue_box_consumes_action_hand();
    test_freeze_life_green_box_consumes_action_hand_and_caps();
    test_light_decrements_action_hand_charges();
    test_csb_f0337_partial_torch_order();
    test_csb_bright_map_uses_source_f0337_palette_zero();
    test_heal_action_uses_hidden_heal_skill();
    test_heal_no_effect_still_runs_f0407_tail();
    test_window_action_schedules_thieves_eye_and_decrements_charges();
    test_spit_action_launches_f0327_fireball_and_decrements_charges();
    test_spit_low_mana_scales_kinetic_energy_before_f0327();
    test_fireball_action_uses_f0327_and_decrements_charges();
    test_fireball_low_mana_scales_kinetic_energy_before_f0327();
    test_air_projectile_actions_use_f0327_and_f0406_direction();
    test_air_projectile_low_mana_scales_kinetic_energy_before_f0327();
    test_fireball_projectile_create_failure_halves_action_xp();
    test_spit_projectile_create_failure_halves_action_xp();
    test_air_projectile_create_failure_halves_action_xp();
    test_invoke_action_uses_f0327_and_decrements_charges();
    test_invoke_low_mana_scales_random_kinetic_before_f0327();
    test_invoke_projectile_create_failure_halves_action_xp();
    test_cast_potion_spell_mutates_empty_flask();
    test_cast_zokathra_spell_materializes_ready_hand_junk();
    test_amalgam_c016_exchange_after_c017_unlink_compact_sft();
    test_failed_practice_spell_awards_shifted_f0412_xp();
    test_spellshield_low_mana_halves_disable_and_quarters_xp();
    test_fireshield_low_mana_schedules_c78_failure_tail();
    test_spellshield_success_consumes_mana_charges_and_full_xp();
    test_fireshield_success_schedules_c78_and_expires();
    test_spellshield_high_defense_quarters_new_event_defense();
    test_spell_action_disable_emission_owns_cooldown();
    test_shoot_no_ammunition_clears_action_xp_but_keeps_tail();
    test_direct_shoot_no_ammunition_clears_action_xp();
    test_shoot_action_uses_champion_cell_for_f0326_launch();
    test_climb_down_failure_cancels_disable_but_keeps_xp();
    test_direct_climb_down_failure_cancels_disable_but_keeps_xp();
    test_climb_down_open_pit_moves_party_and_keeps_tail();
    test_climb_down_uses_current_capacity();
    test_climb_down_closed_pit_moves_forward_without_fall();
    test_climb_down_group_over_pit_blocks_move_but_keeps_bug79_tail();
    test_action_defense_serializes_outside_v1_champion_blob();
    test_action_stamina_underflow_clamps_and_damages();
    test_fluxcage_schedules_f0224_remove_event();
    test_fluxcage_rejects_missing_c15_source();
    test_fluxcage_uses_pref0406_champion_target_square();
    test_fluxcage_wall_target_keeps_f0407_tail_without_cage();
    test_fluxcage_third_cage_schedules_lord_chaos_danger();
    test_fuse_incomplete_fluxcage_moves_lord_chaos_escape();
    test_fuse_without_lord_chaos_keeps_action_performed_tail();
    test_fuse_out_of_bounds_keeps_action_performed_without_explosion();
    test_fuse_complete_fluxcage_sets_m11_game_won_gate();
    test_endgame_restart_controls_respect_restart_allowed();
    test_dm1_d2_side_walls_sample_and_use_source_rects();
    test_dm1_d1c_thieves_eye_mask_follows_opening_door_panel();
    test_dm1_side_doors_use_source_frame_halves();
    test_dm1_wall_ornament_flip_matches_f0107_pc34();
    test_f0231_zero_damage_emission_skips_hit_feedback();
    test_f0231_positive_damage_emission_skips_duplicate_xp();
    test_melee_action_row_uses_auto_target_and_action_index();
    test_melee_action_row_targets_pref0407_champion_direction();
    test_melee_action_row_closed_door_targets_pref0407_champion_direction();
    test_closed_door_receipt_rejects_unrelated_thuds();
    test_parry_action_row_routes_through_f0402_f0231();
    test_melee_action_row_halves_disable_ticks_when_f0402_fails();
    test_melee_action_row_respects_live_candidate_no_action();
    test_disrupt_action_row_rejects_material_creature();
    test_disrupt_action_row_hits_non_material_creature();
    test_candidate_panel_blocks_action_menu_open();
    test_direct_non_melee_respects_candidate_panel_gate();
    test_empty_hand_punch_action_row_uses_live_melee();
    test_empty_hand_war_cry_frightens_front_group();
    test_war_cry_targets_pref0407_champion_direction();
    test_blow_horn_frightens_front_group_with_f0401_values();
    test_calm_frightens_front_group_with_f0401_values();
    test_brandish_frightens_front_group_with_f0401_values();
    test_confuse_decrements_charges_and_frightens_front_group();
    test_war_cry_resistance_halves_xp_without_flee();
    test_blow_horn_immune_halves_xp_without_flee();
    test_blow_horn_uses_f0304_influence_xp_semantics();

    close_fixture_audio();
    printf("\n%d passed, %d failed\n", g_pass, g_fail);
    return g_fail ? 1 : 0;
}
