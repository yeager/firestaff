/*
 * Data-free regression for the M11 CSB leader-hand handoff.
 *
 * CSBWin GAMEBLOCK2 and ReDMCSB CHAMPION.C F0297/F0298 preserve the
 * transient G4055 leader-hand thing separately from champion equipment.
 * Firestaff imports that raw CSB thing before full CSB object-icon binding
 * exists.  This test pins the important boundary: a missing CSB icon/name
 * binding must stay blank instead of being reinterpreted through DM1's
 * G0237/F0033 object tables.
 */

#include "m11_game_view.h"
#include "csb_v1_boot.h"
#include "csb_v1_runtime_pc34_compat.h"
#include "csb_v1_inscription_presentation.h"
#include "m11_csb_magic_map_presentation.h"
#include "csb_v1_viewport_pc34_compat.h"
#include "dm1_v1_action_xp_graphic560_pc34_compat.h"
#include "memory_dungeon_dat_pc34_compat.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static int g_failures = 0;

static void check(int condition, const char *label)
{
    if (!condition) {
        fprintf(stderr, "FAIL: %s\n", label);
        ++g_failures;
    }
}

static int csb_timeline_contains_event_type(const CSB_V1_RuntimeProfile *runtime,
                                            int event_type)
{
    int i;

    if (!runtime) return 0;
    for (i = 0; i < runtime->timeline_queue.eventCount; ++i) {
        unsigned short event_index = runtime->timeline_queue.timeline[i];
        if (event_index < DM1_EVENT_MAX_COUNT &&
            runtime->timeline_queue.events[event_index].type ==
                (unsigned char)event_type) {
            return 1;
        }
    }
    return 0;
}

static void write_u16(unsigned char *p, unsigned int value)
{
    p[0] = (unsigned char)(value & 0xffu);
    p[1] = (unsigned char)((value >> 8) & 0xffu);
}

static void add_object_pile_shift(int depth_index,
                                  int relative_cell,
                                  int pile_index,
                                  int *x,
                                  int *y)
{
    int front_row = relative_cell >= 2;
    int scale_index;
    int shift_set;
    int shift_x_index = 0;
    int shift_y_index = 0;

    if (!x || !y) return;
    if (depth_index <= 0) {
        scale_index = 0;
    } else {
        scale_index = depth_index * 2 - (front_row ? 1 : 0);
        if (scale_index < 0) scale_index = 0;
        if (scale_index > 4) scale_index = 4;
    }
    shift_set = (scale_index + 1) >> 1;
    if (shift_set > 2) shift_set = 2;
    M11_GameView_GetObjectPileShiftIndices(pile_index,
                                           &shift_x_index,
                                           &shift_y_index);
    *x += M11_GameView_GetObjectShiftValue(shift_set, shift_x_index);
    *y += M11_GameView_GetObjectShiftValue(shift_set, shift_y_index);
}

/* The live M11_GameView_Draw CSB route is intentionally fail-closed without
 * a hash-verified startup session (post-2026-07-13 terminal-session gates):
 * it cannot render this data-free harness.  Draw through the same CSB-owned
 * viewport runtime path M11 binds its drawers into.  Without a verified
 * source raster drawer, the path must preserve the page rather than invent
 * diagnostic markers. */
static void draw_csb_runtime_overlay_frame(CSB_V1_BootProfile *profile,
                                           unsigned char *framebuffer,
                                           CSB_V1_ViewportConfig *cfg)
{
    csb_v1_viewport_init(cfg);
    cfg->viewport_pixels = framebuffer;
    cfg->viewport_stride = 320;
    cfg->runtime_profile = profile ? &profile->runtime : NULL;
    csb_v1_viewport_render_frame(cfg,
                                 profile->runtime.party_dir,
                                 profile->runtime.party_x,
                                 profile->runtime.party_y);
}

static int capture_csb_runtime_overlay_draw_stats(
    const CSB_V1_ViewportConfig *cfg,
    int *out_object_sprite_count,
    int *out_object_icon_count,
    int *out_object_marker_count,
    int *out_group_sprite_count,
    int *out_group_marker_count,
    int *out_projectile_sprite_count,
    int *out_projectile_material_count,
    int *out_projectile_marker_count,
    int *out_explosion_sprite_count,
    int *out_explosion_marker_count)
{
    if (!cfg) return 0;
    if (out_object_sprite_count) {
        *out_object_sprite_count = cfg->runtime_object_sprite_drawn_count;
    }
    if (out_object_icon_count) {
        *out_object_icon_count = cfg->runtime_object_icon_drawn_count;
    }
    if (out_object_marker_count) {
        *out_object_marker_count = cfg->runtime_object_marker_drawn_count;
    }
    if (out_group_sprite_count) {
        *out_group_sprite_count = cfg->runtime_group_sprite_drawn_count;
    }
    if (out_group_marker_count) {
        *out_group_marker_count = cfg->runtime_group_marker_drawn_count;
    }
    if (out_projectile_sprite_count) {
        *out_projectile_sprite_count =
            cfg->runtime_projectile_sprite_drawn_count;
    }
    if (out_projectile_material_count) {
        *out_projectile_material_count =
            cfg->runtime_projectile_material_resolved_count;
    }
    if (out_projectile_marker_count) {
        *out_projectile_marker_count =
            cfg->runtime_projectile_marker_drawn_count;
    }
    if (out_explosion_sprite_count) {
        *out_explosion_sprite_count =
            cfg->runtime_explosion_sprite_drawn_count;
    }
    if (out_explosion_marker_count) {
        *out_explosion_marker_count =
            cfg->runtime_explosion_marker_drawn_count;
    }
    return 1;
}

static void init_csb_dungeon(CSB_V1_DungeonData *dungeon,
                             unsigned char *raw,
                             size_t raw_size)
{
    unsigned short group = (unsigned short)((THING_TYPE_GROUP << 10) | 0);

    memset(dungeon, 0, sizeof(*dungeon));
    memset(raw, 0, raw_size);
    dungeon->level_count = 1;
    dungeon->level_widths[0] = 4;
    dungeon->level_heights[0] = 3;
    dungeon->level_offsets[0] = 66;
    dungeon->square_bytes = 1;
    dungeon->raw_map_data_base = 66;
    dungeon->square_first_thing_base = 80;
    dungeon->square_first_thing_count = 2;
    dungeon->map_door_set0[0] = 1; /* Wooden door defense: 42. */
    dungeon->raw_data = raw;
    dungeon->raw_size = (int)raw_size;
    dungeon->thing_type_counts[THING_TYPE_DOOR] = 1;
    dungeon->thing_type_counts[THING_TYPE_GROUP] = 1;
    dungeon->thing_type_counts[THING_TYPE_WEAPON] = 3;
    dungeon->thing_type_counts[THING_TYPE_POTION] = 1;
    dungeon->thing_type_counts[THING_TYPE_CONTAINER] = 1;
    dungeon->thing_type_counts[THING_TYPE_JUNK] = 1;
    dungeon->thing_type_counts[THING_TYPE_TEXTSTRING] = 1;
    dungeon->thing_data_bases[THING_TYPE_DOOR] = 112;
    dungeon->thing_data_bases[THING_TYPE_GROUP] = 96;
    dungeon->thing_data_bases[THING_TYPE_WEAPON] = 0;
    dungeon->thing_data_bases[THING_TYPE_POTION] = 12;
    dungeon->thing_data_bases[THING_TYPE_CONTAINER] = 16;
    dungeon->thing_data_bases[THING_TYPE_JUNK] = 24;
    dungeon->thing_data_bases[THING_TYPE_TEXTSTRING] = 28;

    write_u16(raw + 60, 0u);
    write_u16(raw + 62, 0u);
    write_u16(raw + 64, 0u);
    raw[69] = (unsigned char)((1u << 5) | 0x10u); /* corridor with thing-list-present, one step east. */
    raw[77] = (unsigned char)(1u << 5); /* D3R2 corridor slot, enabled by the focused draw test. */
    write_u16(raw + 80, group);
    write_u16(raw + 82, THING_ENDOFLIST);
    write_u16(raw + 96, THING_ENDOFLIST);
    write_u16(raw + 98, THING_ENDOFLIST);
    raw[100] = 6u;   /* Screamer. */
    raw[101] = 0xFFu; /* centered group cell encoding. */
    write_u16(raw + 102, 80u);
    write_u16(raw + 110, 0u); /* one creature: (count - 1) << 5. */
    write_u16(raw + 112, THING_ENDOFLIST);
    write_u16(raw + 114, 0x0100u); /* Type 0, melee destructible. */
}

/* ReDMCSB COMMAND.C F0380 gates C003..C006 before F0366, even
 * when F0366 would take its backward-on-stairs early return. The live M11
 * receipt must retain G0311 on stair transitions and clear it on an
 * ordinary successful step. */
static void test_csb_stairs_projectile_movement_gate(void)
{
    M11_GameViewState view;
    CSB_V1_BootProfile boot;
    CSB_V1_DungeonData dungeon;
    CSB_V1_PartyState party;
    unsigned char raw[18];

    memset(&view, 0, sizeof(view));
    memset(&boot, 0, sizeof(boot));
    memset(&dungeon, 0, sizeof(dungeon));
    memset(raw, 1 << 5, sizeof(raw));
    dungeon.level_count = 2;
    dungeon.level_widths[0] = dungeon.level_widths[1] = 3;
    dungeon.level_heights[0] = dungeon.level_heights[1] = 3;
    dungeon.level_offsets[1] = 9;
    dungeon.map_levels[1] = 1;
    dungeon.map_offset_x[0] = dungeon.map_offset_x[1] = 4;
    dungeon.map_offset_y[0] = dungeon.map_offset_y[1] = 4;
    dungeon.square_bytes = 1;
    dungeon.raw_data = raw;
    dungeon.raw_size = sizeof(raw);
    /* Dungeon square storage is column-major. */
    raw[1] = 3 << 5;
    raw[10] = (3 << 5) | 4;

    csb_v1_runtime_init(&boot.runtime, NULL);
    csb_v1_character_init_default(&party);
    party.ChampionCount = 1;
    party.PartyDirection = CSB_V1_DIR_NORTH;
    party.PartyMapX = 0;
    party.PartyMapY = 1;
    party.LeaderIndex = 0;
    party.MagicCasterIndex = -1;
    party.Champions[0].CurrentHealth = 100;
    party.Champions[0].MaximumHealth = 100;
    party.Champions[0].CurrentStamina = 100;
    party.Champions[0].MaximumStamina = 100;
    check(csb_v1_runtime_set_party_state(&boot.runtime, &party) == 0,
          "CSB stair gate fixture imports party");
    boot.runtime.dungeon_handle = &dungeon;
    boot.runtime.current_level = 0;
    boot.runtime.party_x = 0;
    boot.runtime.party_y = 1;
    csb_v1_dungeon_set_current_level(0);
    view.sourceKind = M11_GAME_SOURCE_CSB_BOOT;
    view.csbBootProfile = &boot;
    view.active = 1;
    view.world.projectileDisabledMovementTicks = 3;
    view.world.lastProjectileDisabledMovementDirection = 2;

    check(M11_GameView_HandleInput(&view, M12_MENU_INPUT_DOWN) ==
              M11_GAME_INPUT_REDRAW,
          "CSB backward on stairs reaches the live input gate");
    check(boot.runtime.current_level == 0 &&
              view.world.projectileDisabledMovementTicks == 3 &&
              boot.runtime.party_state.Champions[0].CurrentStamina == 100,
          "G0311 blocks stairs before F0366 without spending stamina");

    /* Remove the blocked queued command to exercise the other direction
     * independently while the source projectile lock is still active. */
    DM1_V1_InputCommandQueue_InitPc34Compat(&boot.runtime.input_command_queue);
    check(M11_GameView_HandleInput(&view, M12_MENU_INPUT_UP) ==
              M11_GAME_INPUT_REDRAW,
          "CSB ordinary move reaches the live input gate");
    check(boot.runtime.current_level == 0 &&
              boot.runtime.party_x == 0 && boot.runtime.party_y == 0 &&
              view.world.projectileDisabledMovementTicks == 0,
          "ordinary accepted movement clears G0311");

    /* Enter stairs from the center with the projectile lock pointing south.
     * The step is allowed, but F0366 returns before setting G0310 or
     * clearing G0311. */
    DM1_V1_InputCommandQueue_InitPc34Compat(&boot.runtime.input_command_queue);
    boot.runtime.party_x = 1;
    boot.runtime.party_y = 1;
    boot.runtime.party_state.PartyMapX = 1;
    boot.runtime.party_state.PartyMapY = 1;
    boot.runtime.party_dir = 3;
    boot.runtime.party_state.PartyDirection = 3;
    view.world.disabledMovementTicks = 0;
    view.world.projectileDisabledMovementTicks = 3;
    view.world.lastProjectileDisabledMovementDirection = 2;
    check(M11_GameView_HandleInput(&view, M12_MENU_INPUT_UP) ==
              M11_GAME_INPUT_REDRAW,
          "CSB entering stairs reaches the live input gate");
    check(boot.runtime.current_level == 1 &&
              view.world.projectileDisabledMovementTicks == 3 &&
              view.world.disabledMovementTicks == 0,
          "F0366 stair entry retains G0311 until the next source tick");
}

static void test_csb_leader_selection_persists(void)
{
    static const int variants[] = {
        CSB_V1_VARIANT_ST20_EN, CSB_V1_VARIANT_ST21_EN,
        CSB_V1_VARIANT_AMIGA31_EN, CSB_V1_VARIANT_AMIGA31_MULTI,
        CSB_V1_VARIANT_AMIGA35_EN, CSB_V1_VARIANT_AMIGA35_MULTI,
        CSB_V1_VARIANT_FMTOWNS_EN, CSB_V1_VARIANT_FMTOWNS_JA
    };
    CSB_V1_BootProfile boot;
    CSB_V1_PartyState party;
    M11_GameViewState view;

    for (size_t i = 0; i < sizeof(variants) / sizeof(variants[0]); ++i) {
        memset(&boot, 0, sizeof(boot));
        memset(&view, 0, sizeof(view));
        csb_v1_runtime_init(&boot.runtime, NULL);
        boot.variant_id = variants[i];
        boot.runtime.variant_id = variants[i];
        csb_v1_character_init_default(&party);
        party.ChampionCount = 2;
        party.LeaderIndex = 0;
        party.MagicCasterIndex = -1;
        party.Champions[0].CurrentHealth = 100;
        party.Champions[1].CurrentHealth = 100;
        party.LeaderHandThing = THING_NONE;
        check(csb_v1_runtime_set_party_state(&boot.runtime, &party) == 0,
              "CSB leader selection fixture imports native party");
        view.sourceKind = M11_GAME_SOURCE_CSB_BOOT;
        view.csbBootProfile = &boot;
        view.active = 1;
        view.world.party.championCount = 2;
        view.world.party.activeChampionIndex = 0;
        view.world.party.champions[0].present = 1;
        view.world.party.champions[1].present = 1;
        view.world.party.champions[0].hp.current = 100;
        view.world.party.champions[1].hp.current = 100;
        /* C159..C162 are the name rows (y=0..6). F31 C213 at
         * (73..88,10..25) is the second champion's ready hand, and
         * F0367 dispatches it to F0302 rather than F0368. */
        if (variants[i] == CSB_V1_VARIANT_FMTOWNS_EN ||
            variants[i] == CSB_V1_VARIANT_FMTOWNS_JA) {
            (void)M11_GameView_HandlePointerButton(&view, 79, 10,
                                                   M11_DM1_MOUSE_MASK_LEFT);
            check(boot.runtime.leader_index == 0 &&
                  boot.runtime.party_state.LeaderIndex == 0,
                  "F31 C213 hand click does not select a leader");
        }
        check(M11_GameView_HandlePointerButton(&view, 79, 6,
                  M11_DM1_MOUSE_MASK_LEFT) == M11_GAME_INPUT_REDRAW,
              "CSB status-name click selects second leader");
        check(boot.runtime.leader_index == 1 &&
              boot.runtime.party_state.LeaderIndex == 1 &&
              view.world.party.activeChampionIndex == 1,
              "CSB leader selection is stored in native party and HUD");
        check(M11_GameView_HandleInput(&view, M12_MENU_INPUT_CYCLE_CHAMPION) ==
                  M11_GAME_INPUT_REDRAW &&
              boot.runtime.leader_index == 0 &&
              boot.runtime.party_state.LeaderIndex == 0,
              "CSB keyboard cycle stores the next native leader");
        csb_v1_runtime_cleanup(&boot.runtime);
    }
}

/* Exercise F0291's native Amiga inventory frame and icon composition. */
int m11_csb_draw_amiga_inventory_slots(M11_GameViewState *,
    const CSB_V1_BootProfile *, unsigned char *, int, int);
static void check_amiga_inventory_slot_frames(void)
{
    M11_GameViewState *view = calloc(1, sizeof(*view));
    CSB_V1_BootProfile *profile = calloc(1, sizeof(*profile));
    CSB_V1_DungeonData dungeon;
    unsigned char raw[128], frame[320 * 200], atlas[256 * 32], box[18 * 18];
    if (!view || !profile) { check(0, "allocate slot-frame fixture"); goto done; }
    init_csb_dungeon(&dungeon, raw, sizeof(raw));
    write_u16(raw, THING_ENDOFLIST);
    write_u16(raw + 2, 8u); /* dagger */
    profile->runtime.dungeon_handle = &dungeon;
    profile->runtime.party_state_valid = 1;
    profile->runtime.party_state.ChampionCount = 1;
    profile->runtime.party_state.Champions[0].CurrentHealth = 100;
    profile->runtime.acting_champion_ordinal = 1;
    profile->runtime.party_state.Champions[0].Wounds = 1u << 2;
    for (int i = 0; i < 30; ++i) {
        profile->runtime.party_state.Champions[0].Slots[i] = THING_NONE;
        view->csbAmigaInventorySlotXY[i][0] = 5 + (i % 10) * 21;
        view->csbAmigaInventorySlotXY[i][1] = 5 + (i / 10) * 21;
    }
    profile->runtime.party_state.Champions[0].Slots[0] = THING_TYPE_WEAPON << 10;
    view->sourceKind = M11_GAME_SOURCE_CSB_BOOT;
    view->csbBootProfile = profile;
    view->inventoryPanelActive = 1;
    view->csbAmigaInventorySlotValid = 1;
    view->world.party.championCount = 1;
    view->world.party.champions[0].present = 1;
    view->dm1InventoryChampionOrdinal = 1;
    view->assetsAvailable = 1;
    view->csbStartupExpectedPackageIdentity = 1;
    view->csbRuntimeSourceGraphicsPackageIdentity = 1;
    view->csbRuntimeSourceGraphicsBound[0] = UINT64_MAX;
    profile->graphics_verified = 1;
    strcpy(profile->graphics_path, "synthetic");
    check(M11_AssetLoader_InitDecodedOnly(&view->assetLoader, "synthetic"),
          "initialize synthetic slot graphics");
    memset(atlas, 5, sizeof(atlas));
    for (unsigned int i = 42; i <= 48; ++i)
        check(M11_AssetLoader_InstallDecodedPixels(&view->assetLoader, i,
                  atlas, 256, 32), "install synthetic icon atlas");
    for (unsigned int i = 33; i <= 35; ++i) {
        memset(box, (int)i - 26, sizeof(box));
        check(M11_AssetLoader_InstallDecodedPixels(&view->assetLoader, i,
                  box, 18, 18), "install synthetic slot frame");
    }
    memset(frame, 0xee, sizeof(frame));
    check(m11_csb_draw_amiga_inventory_slots(view, profile, frame, 320, 200),
          "draw native Amiga inventory slots");
    /* CHAMDRAW.C F0291 gives slots 0..5 their normal box when occupied too. */
    check(frame[(33 + 5 - 1) * 320 + 5 - 1] == 7,
          "occupied normal hand keeps its normal slot frame");
    check(frame[(33 + 5 - 1) * 320 + 26 - 1] == 9,
          "acting hand draws C035 even when empty");
    check(frame[(33 + 5 - 1) * 320 + 47 - 1] == 8,
          "empty wounded head draws C034");
    check(frame[(33 + 5) * 320 + 5] == 5,
          "occupied hand draws the original object icon");
    M11_AssetLoader_Shutdown(&view->assetLoader);
done:
    free(view);
    free(profile);
}

/* Exercise the native F0345 compositor with synthetic C696 and bitmaps. */
int m11_csb_draw_amiga_food_water_panel(M11_GameViewState *,
    const CSB_V1_BootProfile *, uint8_t *, int, int);
static void put_food_be16(uint8_t *p, unsigned value)
{
    p[0] = (uint8_t)(value >> 8);
    p[1] = (uint8_t)value;
}
static void check_amiga_food_water_pixels(void)
{
    M11_GameViewState *view = calloc(1, sizeof(*view));
    CSB_V1_BootProfile *profile = calloc(1, sizeof(*profile));
    uint8_t layout[12 + 9 * 8] = {0}, frame[320 * 200], pixels[144 * 73];
    const unsigned records[9][4] = {
        {9,4,144,73}, {0,100,152,89}, {9,101,95,6},
        {8,102,33,20}, {8,102,33,43}, {0,0,0,0},
        {8,101,32,13}, {8,101,32,36}, {8,101,32,58}
    };
    if (!view || !profile) { check(0, "allocate food panel fixture"); goto done; }
    /* Two record ranges, C100..C105 and C500..C502. */
    put_food_be16(layout, 0xfc0d); put_food_be16(layout + 2, 2);
    put_food_be16(layout + 4, 100); put_food_be16(layout + 6, 105);
    put_food_be16(layout + 8, 500); put_food_be16(layout + 10, 502);
    for (int i = 0; i < 9; ++i)
        for (int j = 0; j < 4; ++j)
            put_food_be16(layout + 12 + i * 8 + j * 2, records[i][j]);
    profile->variant_id = CSB_V1_VARIANT_AMIGA35_EN;
    profile->runtime.party_state_valid = 1;
    profile->runtime.party_state.ChampionCount = 1;
    profile->runtime.party_state.Champions[0].CurrentHealth = 100;
    profile->runtime.party_state.Champions[0].Food = 512;
    profile->runtime.party_state.Champions[0].Water = -700;
    profile->runtime.party_state.Champions[0].PoisonEventCount = 1;
    view->sourceKind = M11_GAME_SOURCE_CSB_BOOT;
    view->world.party.championCount = 1;
    view->world.party.champions[0].present = 1;
    view->dm1InventoryChampionOrdinal = 1;
    view->inventoryPanelActive = 1;
    view->v1FoodWaterPanelActive = 1;
    view->csbAmigaLayout696 = layout;
    view->csbAmigaLayout696Size = sizeof(layout);
    check(M11_AssetLoader_InitDecodedOnly(&view->assetLoader, "synthetic"),
          "initialize synthetic Amiga food graphics");
    memset(pixels, 8, sizeof(pixels)); pixels[0] = 3;
    check(M11_AssetLoader_InstallDecodedPixels(&view->assetLoader, 20,
              pixels, 144, 73), "install C020");
    for (int i = 0; i < 3; ++i) {
        const int widths[3] = {34,46,96}, heights[3] = {9,9,15};
        memset(pixels, 12, sizeof(pixels)); pixels[0] = (uint8_t)(4 + i);
        check(M11_AssetLoader_InstallDecodedPixels(&view->assetLoader, 30 + i,
                  pixels, widths[i], heights[i]), "install food label");
    }
    memset(frame, 0xee, sizeof(frame));
    check(m11_csb_draw_amiga_food_water_panel(view, profile, frame, 320, 200),
          "draw native Amiga food panel");
    check(frame[(33 + 52) * 320 + 80] == 3 &&
          frame[(33 + 52) * 320 + 81] == 0xee, "C020 color 8 is transparent");
    check(frame[(33 + 60) * 320 + 112] == 4 &&
          frame[(33 + 83) * 320 + 112] == 5 &&
          frame[(33 + 102) * 320 + 112] == 6, "C030/C031/C032 native origins");
    check(frame[(33 + 69) * 320 + 113] == 5 &&
          frame[(33 + 71) * 320 + 160] == 0 &&
          frame[(33 + 92) * 320 + 113] == 8,
          "food and water proportional bars with native shadow");
    profile->runtime.party_state.Champions[0].PoisonEventCount = 0;
    memset(frame, 0xee, sizeof(frame));
    check(m11_csb_draw_amiga_food_water_panel(view, profile, frame, 320, 200) &&
          frame[(33 + 102) * 320 + 112] == 0xee, "C032 is omitted without poison");
    M11_AssetLoader_Shutdown(&view->assetLoader);
done:
    free(view); free(profile);
}

/* CHEST.C F0333: C025 is transparent in color 8 and only occupied
 * slots are copied. The native C696 coordinates belong to this edition. */
int m11_csb_draw_amiga_chest_panel(M11_GameViewState *,
    const CSB_V1_BootProfile *, unsigned char *, int, int);
static void chest_be16(unsigned char *p, unsigned value)
{
    p[0] = (unsigned char)(value >> 8); p[1] = (unsigned char)value;
}
static void check_amiga_chest_panel_pixels(void)
{
    M11_GameViewState *view = calloc(1, sizeof(*view));
    CSB_V1_BootProfile *profile = calloc(1, sizeof(*profile));
    CSB_V1_DungeonData dungeon;
    unsigned char raw[128], frame[320 * 200], panel[144 * 73], atlas[256 * 32];
    unsigned char layout[12 + 15 * 8] = {0};
    unsigned short chest = (THING_TYPE_CONTAINER << 10);
    if (!view || !profile) { check(0, "allocate chest panel fixture"); goto done; }
    init_csb_dungeon(&dungeon, raw, sizeof(raw));
    write_u16(raw, THING_ENDOFLIST);
    write_u16(raw + 2, 8u);
    write_u16(raw + 16, THING_ENDOFLIST);
    write_u16(raw + 18, THING_TYPE_WEAPON << 10);
    profile->variant_id = CSB_V1_VARIANT_AMIGA35_EN;
    profile->runtime.dungeon_handle = &dungeon;
    profile->graphics_verified = 1;
    strcpy(profile->graphics_path, "synthetic");
    view->sourceKind = M11_GAME_SOURCE_CSB_BOOT;
    view->csbBootProfile = profile;
    view->inventoryPanelActive = 1;
    view->assetsAvailable = 1;
    view->v1OpenChestThing = chest;
    view->csbStartupExpectedPackageIdentity = 1;
    view->csbRuntimeSourceGraphicsPackageIdentity = 1;
    view->csbRuntimeSourceGraphicsBound[0] = UINT64_MAX;
    /* C100 size, C101 center, C106 parent, C537..544 children. */
    chest_be16(layout, 0xfc0d); chest_be16(layout + 2, 2);
    chest_be16(layout + 4, 100); chest_be16(layout + 6, 106);
    chest_be16(layout + 8, 537); chest_be16(layout + 10, 544);
    {
        const unsigned rec[3][4] = {{9,4,144,73},{0,100,152,89},{9,101,16,16}};
        const int indexes[3] = {0,1,6};
        for (int i=0;i<3;++i) for (int j=0;j<4;++j)
            chest_be16(layout+12+indexes[i]*8+j*2,rec[i][j]);
        for (int i=0;i<8;++i) {
            unsigned rec2[4] = {1,106,(unsigned)(4+(i%4)*20),(unsigned)(5+(i/4)*20)};
            for (int j=0;j<4;++j) chest_be16(layout+12+(7+i)*8+j*2,rec2[j]);
        }
    }
    view->csbAmigaLayout696 = layout;
    view->csbAmigaLayout696Size = sizeof(layout);
    check(M11_AssetLoader_InitDecodedOnly(&view->assetLoader, "synthetic"),
          "initialize chest panel graphics");
    memset(panel, 8, sizeof(panel)); panel[0] = 3;
    check(M11_AssetLoader_InstallDecodedPixels(&view->assetLoader, 25, panel, 144, 73),
          "install native C025");
    memset(atlas, 5, sizeof(atlas));
    for (unsigned i=42;i<=48;++i)
        check(M11_AssetLoader_InstallDecodedPixels(&view->assetLoader, i, atlas, 256, 32),
              "install native icon atlas");
    memset(frame, 0xee, sizeof(frame));
    check(m11_csb_draw_amiga_chest_panel(view, profile, frame, 320, 200),
          "draw native chest panel");
    check(frame[85*320+80] == 3 && frame[85*320+81] == 0xee,
          "C025 uses color 8 transparency");
    check(frame[(85+5)*320+84] == 5 && frame[(85+5)*320+104] == 0xee,
          "only occupied C537..544 slots draw icons");
    M11_AssetLoader_Shutdown(&view->assetLoader);
done:
    free(view); free(profile);
}

/* F0341/F0340: ordinary source scrolls use C023 and C560, with
 * native C695 glyphs centered independently on each line. */
int m11_csb_draw_amiga_scroll_panel(M11_GameViewState *,
    const CSB_V1_BootProfile *, unsigned char *, int, int);
static void scroll_be16(unsigned char *p, unsigned value)
{
    p[0] = (unsigned char)(value >> 8); p[1] = (unsigned char)value;
}
static void check_amiga_scroll_panel(void)
{
    M11_GameViewState *view = calloc(1, sizeof(*view));
    CSB_V1_BootProfile *profile = calloc(1, sizeof(*profile));
    CSB_V1_DungeonData dungeon;
    unsigned char raw[128], frame[320 * 200], panel[144 * 73];
    unsigned char font[M11_FONT_BITMAP_BYTES] = {0};
    unsigned char layout[12 + 3 * 8] = {0};
    unsigned short scroll = THING_TYPE_SCROLL << 10;
    if (!view || !profile) { check(0, "allocate scroll fixture"); goto done; }
    init_csb_dungeon(&dungeon, raw, sizeof(raw));
    dungeon.thing_type_counts[THING_TYPE_SCROLL] = 1;
    dungeon.thing_data_bases[THING_TYPE_SCROLL] = 32;
    dungeon.text_data_base = 40;
    dungeon.text_word_count = 2;
    write_u16(raw + 28, THING_ENDOFLIST);
    write_u16(raw + 30, 0);
    write_u16(raw + 32, THING_ENDOFLIST);
    write_u16(raw + 34, 0);
    /* A, line feed, B, end of text. */
    write_u16(raw + 40, (28u << 5) | 1u);
    write_u16(raw + 42, 31u << 10);
    profile->variant_id = CSB_V1_VARIANT_AMIGA35_EN;
    profile->runtime.dungeon_handle = &dungeon;
    profile->runtime.party_state_valid = 1;
    profile->runtime.party_state.ChampionCount = 1;
    profile->runtime.party_state.Champions[0].CurrentHealth = 100;
    profile->runtime.party_state.Champions[0].Slots[CSB_V1_SLOT_ACTION_HAND] = scroll;
    view->sourceKind = M11_GAME_SOURCE_CSB_BOOT;
    view->csbBootProfile = profile;
    view->inventoryPanelActive = 1;
    view->dm1InventoryChampionOrdinal = 1;
    view->world.party.championCount = 1;
    view->world.party.champions[0].present = 1;
    scroll_be16(layout, 0xfc0d); scroll_be16(layout + 2, 2);
    scroll_be16(layout + 4, 100); scroll_be16(layout + 6, 101);
    scroll_be16(layout + 8, 560); scroll_be16(layout + 10, 560);
    {
        const unsigned rec[3][4] = {{9,4,144,73},{0,100,152,89},{0,101,84,35}};
        for (int i=0;i<3;++i) for (int j=0;j<4;++j)
            scroll_be16(layout + 12 + i*8 + j*2, rec[i][j]);
    }
    view->csbAmigaLayout696 = layout;
    view->csbAmigaLayout696Size = sizeof(layout);
    font[1] = 0x10; /* C695 glyph 1, first pixel */
    font[2] = 0x10; /* glyph 2 */
    font[31] = 0x10; /* F0340 maps the 0x7f escape to glyph 31 */
    font[14] = font[19] = font[23] = 0x10; /* N, S, W */
    check(M11_Font_LoadFromRawBitmap(&view->originalFont, 695, font, sizeof(font)),
          "install synthetic native font");
    view->originalFontAvailable = 1;
    check(M11_AssetLoader_InitDecodedOnly(&view->assetLoader, "synthetic"),
          "initialize scroll panel graphics");
    memset(panel, 8, sizeof(panel)); panel[0] = 3;
    check(M11_AssetLoader_InstallDecodedPixels(&view->assetLoader, 23, panel, 144, 73),
          "install C023");
    memset(frame, 0xee, sizeof(frame));
    check(m11_csb_draw_amiga_scroll_panel(view, profile, frame, 320, 200),
          "draw action-hand scroll");
    check(frame[85*320+80] == 3 && frame[85*320+81] == 0xee,
          "C023 transparent red");
    check(frame[115*320+161] == 0 && frame[115*320+162] == 15 &&
          frame[122*320+161] == 0 && frame[122*320+162] == 15,
          "C560 centered A/B glyphs use black on white, seven-pixel leading");
    check(frame[115*320+166] == 0xee && frame[122*320+166] == 0xee,
          "Amiga scroll preserves the sixth panel column");
    /* F0168 G0255 entry 9 emits 0x7f. F0340 subtracts 96, yielding
     * native font glyph 31. The byte is not a terminator. */
    write_u16(raw + 40, (30u << 10) | (9u << 5) | 28u);
    write_u16(raw + 42, (0u << 10) | (31u << 5));
    memset(frame, 0xee, sizeof(frame));
    check(m11_csb_draw_amiga_scroll_panel(view, profile, frame, 320, 200) &&
          frame[115*320+161] == 0 && frame[115*320+162] == 15 &&
          frame[122*320+161] == 0,
          "F0168 escape 30,9 draws F0340 native glyph 31");
    write_u16(raw + 40, (28u << 5) | 1u);
    write_u16(raw + 42, 31u << 10);
    profile->runtime.party_state.Champions[0].Slots[CSB_V1_SLOT_ACTION_HAND] = THING_NONE;
    profile->runtime.party_state.LeaderHandThing = scroll;
    view->leaderHandThing = scroll;
    view->leaderHandObjectPresent = 1;
    view->v1EyePressActive = 1;
    memset(frame, 0xee, sizeof(frame));
    check(m11_csb_draw_amiga_scroll_panel(view, profile, frame, 320, 200) &&
          frame[115*320+161] == 0, "eye-held scroll uses native panel");
    view->v1EyePressActive = 0;
    profile->runtime.party_state.Champions[0].Slots[CSB_V1_SLOT_ACTION_HAND] = scroll;
    profile->runtime.party_dir = 1;
    profile->runtime.party_x = profile->runtime.party_y = 0;
    profile->runtime.current_level = 0;
    dungeon.text_word_count = 3;
    /* CREANAME, followed by the end-of-text code. */
    write_u16(raw + 40, (2u << 10) | (17u << 5) | 4u);
    write_u16(raw + 42, (13u << 5));
    write_u16(raw + 44, (12u << 10) | (4u << 5) | 31u);
    memset(frame, 0xee, sizeof(frame));
    check(m11_csb_draw_amiga_scroll_panel(view, profile, frame, 320, 200) &&
          frame[119*320+140] == 0,
          "F0805 resolves the adjacent Screamer before centering");
    raw[69] &= (unsigned char)~0x10u;
    memset(frame, 0xee, sizeof(frame));
    check(m11_csb_draw_amiga_scroll_panel(view, profile, frame, 320, 200) &&
          frame[119*320+131] == 0,
          "F0805 substitutes NO CREATURE for an empty square");
    {
        unsigned char language[512];
        size_t used = 0;
        profile->variant_id = CSB_V1_VARIANT_AMIGA35_MULTI;
        for (int i=0;i<136;++i) {
            const char *entry = i == 107 ? "NO WESEN" : i == 114 ? "WESEN" : "X";
            size_t n = strlen(entry) + 1;
            memcpy(language + used, entry, n); used += n;
        }
        check(csb_v1_runtime_load_language_texts_c700(&profile->runtime, language, used),
              "install multilingual C700");
        raw[69] |= 0x10u;
        memset(frame, 0xee, sizeof(frame));
        check(m11_csb_draw_amiga_scroll_panel(view, profile, frame, 320, 200) &&
              frame[119*320+149] == 0,
              "F0805 uses the selected Amiga C700 creature name");
    }
    {
        unsigned char maplayout[12 + 7 * 8] = {0}, icons[112 * 42], map[144 * 73];
        CSB_MagicMapPresentation presentation = {0};
        const unsigned rec[7][4] = {
            {9,4,144,73}, {0,100,152,89}, {1,101,55,8},
            {1,101,45,59}, {1,101,115,8}, {1,101,45,8}, {1,101,115,59}
        };
        scroll_be16(maplayout, 0xfc0d); scroll_be16(maplayout+2, 2);
        scroll_be16(maplayout+4, 100); scroll_be16(maplayout+6, 101);
        scroll_be16(maplayout+8, 614); scroll_be16(maplayout+10, 618);
        for (int i=0;i<7;++i) for (int j=0;j<4;++j)
            scroll_be16(maplayout+12+i*8+j*2, rec[i][j]);
        view->csbAmigaLayout696 = maplayout;
        view->csbAmigaLayout696Size = sizeof(maplayout);
        profile->variant_id = CSB_V1_VARIANT_AMIGA35_EN;
        profile->graphics_verified = 1;
        strcpy(profile->graphics_path, "synthetic");
        profile->runtime.csbwin_random_seed_valid = 1;
        profile->runtime.csbwin_random_seed = 0x12345678u;
        view->assetsAvailable = 1;
        view->csbStartupExpectedPackageIdentity = 1;
        view->csbRuntimeSourceGraphicsPackageIdentity = 1;
        view->csbRuntimeSourceGraphicsBound[0] = UINT64_MAX;
        /* MAGICMAP, followed by end of text. */
        write_u16(raw+40, (12u<<10) | 6u);
        write_u16(raw+42, (8u<<10) | (2u<<5) | 12u);
        write_u16(raw+44, (15u<<5) | 31u);
        memset(icons, 6, sizeof(icons)); memset(map, 8, sizeof(map)); map[0] = 3;
        check(M11_AssetLoader_InstallDecodedPixels(&view->assetLoader, 12, icons, 112, 42),
              "install C012 map icons");
        check(M11_AssetLoader_InstallDecodedPixels(&view->assetLoader, 24, map, 144, 73),
              "install C024 map panel");
        check(M11_GameView_CsbPresentMagicMapEvent(view, &presentation,
                  CSB_MAGIC_MAP_F0347_OPEN_OR_CHANGE),
              "Amiga F0347 publishes MAGICMAP");
        memset(frame, 0xee, sizeof(frame));
        {
            unsigned seed = profile->runtime.csbwin_random_seed;
            check(M11_GameView_CsbRepaintMagicMap(view, &presentation, frame, 320, 200) &&
                  frame[85*320+80] == 3 && frame[85*320+81] == 0xee &&
                  profile->runtime.csbwin_random_seed == seed,
                  "Amiga map repaints at native origin without advancing RNG");
        }
        check(frame[93*320+135] != 0xee && frame[92*320+135] == 0xee,
              "Amiga C614 grid starts at its native top-left");
        view->v1EyePressActive = 1;
        view->leaderHandThing = scroll; view->leaderHandObjectPresent = 1;
        check(M11_GameView_CsbPresentMagicMapEvent(view, &presentation,
                  CSB_MAGIC_MAP_F0342_DIRECT) && presentation.generation == 2,
              "Amiga F0342 publishes the eye-held map");
        profile->runtime.party_state.Champions[0].Attributes |= 0x0800u;
        check(M11_GameView_CsbPresentMagicMapEvent(view, &presentation,
                  CSB_MAGIC_MAP_F0292_REFRESH) && presentation.generation == 3,
              "Amiga F0292 refreshes the map");
    }
    M11_AssetLoader_Shutdown(&view->assetLoader);
done:
    free(view); free(profile);
}

/* F0342/F0335 ordinary non-consumable junk uses C020/C029,
 * C505/C506 and the C556 weight line. */
extern int m11_csb_draw_amiga_object_description(M11_GameViewState *,
    const CSB_V1_BootProfile *, unsigned char *, int, int) __attribute__((weak));
extern int m11_csb_draw_amiga_leader_hand_name(const M11_GameViewState *,
    const CSB_V1_BootProfile *, unsigned char *, int, int) __attribute__((weak));
extern int m11_csb_atari_st_object_name(const M11_GameViewState *,
    const CSB_V1_BootProfile *, uint16_t, int, uint8_t *);

/* DEFS.H ARMOUR.Broken is bit 13; bits 14 and 15 are unreferenced. */
static void check_atari_armour_description_flags(void)
{
    M11_GameViewState *view = calloc(1, sizeof(*view));
    CSB_V1_BootProfile *profile = calloc(1, sizeof(*profile));
    CSB_V1_DungeonData dungeon;
    unsigned char raw[128], frame[320 * 200];
    unsigned char font[M11_FONT_BITMAP_BYTES] = {0};
    uint16_t armour = THING_TYPE_ARMOUR << 10;
    if (!view || !profile) {
        check(0, "allocate Atari armour description fixture");
        free(view); free(profile); return;
    }
    init_csb_dungeon(&dungeon, raw, sizeof(raw));
    dungeon.thing_type_counts[THING_TYPE_ARMOUR] = 1;
    dungeon.thing_data_bases[THING_TYPE_ARMOUR] = 32;
    profile->runtime.dungeon_handle = &dungeon;
    profile->runtime.object_name_table_valid = 1;
    {
        int icon = csb_v1_runtime_object_icon_index(&profile->runtime, armour);
        if (icon < 0 || icon >= CSB_V1_OBJECT_NAME_COUNT) {
            check(0, "resolve Atari armour description icon");
            free(view); free(profile); return;
        }
        strcpy(profile->runtime.object_names[icon], "CAPE");
    }
    view->originalFontAvailable = 1;
    font['('] = 0x10; font['B'] = 0x08; font['C'] = 0x04; font['W'] = 0x04;
    check(M11_Font_LoadFromRawBitmap(&view->originalFont,
              M11_FONT_GRAPHIC_INDEX_LEGACY, font, sizeof(font)),
          "install Atari armour description font");
    for (int variant = 0; variant < 2; ++variant) {
        profile->variant_id = profile->runtime.variant_id = variant ?
            CSB_V1_VARIANT_ST21_EN : CSB_V1_VARIANT_ST20_EN;
        for (unsigned flags = 0; flags < 8; ++flags) {
            int icon = csb_v1_runtime_object_icon_index(&profile->runtime, armour);
            write_u16(raw + 34, ((flags & 1u) ? 0x2000u : 0u) |
                                ((flags & 2u) ? 0x0100u : 0u) |
                                ((flags & 4u) ? 0x4000u : 0u));
            memset(frame, 0xee, sizeof(frame));
            int ok = m11_csb_atari_st_object_name(view, profile, armour, icon, frame);
            check(ok && (flags & 3u ? frame[116 * 320 + 108] == 13 :
                                       frame[116 * 320 + 108] != 13) &&
                  (flags & 1u ? frame[116 * 320 + 115] == 13 :
                                frame[116 * 320 + 115] != 13) &&
                  frame[((flags & 3u) ? 123 : 116) * 320 + 110] == 13,
                  "Atari F0342 armour uses broken bit 13 and ignores bit 14");
        }
    }
    free(view); free(profile);
}
static void check_amiga_object_description(void)
{
    M11_GameViewState *view = calloc(1, sizeof(*view));
    CSB_V1_BootProfile *profile = calloc(1, sizeof(*profile));
    CSB_V1_DungeonData dungeon;
    unsigned char raw[128], frame[320*200], panel[144*73], circle[26*26], eye[16*9];
    unsigned char font[M11_FONT_BITMAP_BYTES] = {0}, layout[16+7*8] = {0};
    unsigned short thing = THING_TYPE_JUNK << 10;
    int icon = -1;
    if (!view || !profile || !m11_csb_draw_amiga_object_description) {
        check(0, "native Amiga object description entry point");
        goto done;
    }
    init_csb_dungeon(&dungeon, raw, sizeof(raw));
    dungeon.thing_type_counts[THING_TYPE_JUNK] = 1;
    dungeon.thing_data_bases[THING_TYPE_JUNK] = 32;
    profile->variant_id = CSB_V1_VARIANT_AMIGA35_EN;
    profile->runtime.dungeon_handle = &dungeon;
    profile->runtime.object_name_table_valid = 1;
    for (unsigned subtype = 0; subtype <= 52; ++subtype) {
        write_u16(raw+34, subtype);
        icon = csb_v1_runtime_object_icon_index(&profile->runtime, thing);
        if (icon >= 14 && icon != 147 &&
            !(csb_v1_runtime_object_allowed_slots(&profile->runtime, thing) & 1u)) break;
        icon = -1;
    }
    if (icon < 0) { check(0, "find ordinary non-consumable junk fixture"); goto done; }
    strcpy(profile->runtime.object_names[icon], "ROPE");
    profile->runtime.party_state.LeaderHandThing = thing;
    view->leaderHandThing = thing;
    view->leaderHandObjectPresent = 1;
    view->sourceKind = M11_GAME_SOURCE_CSB_BOOT;
    view->csbBootProfile = profile;
    view->inventoryPanelActive = view->v1EyePressActive = 1;
    view->v1ObjectDescriptionPanelActive = 1;
    view->v1ObjectDescriptionThing = thing;
    scroll_be16(layout, 0xfc0d); scroll_be16(layout+2, 3);
    scroll_be16(layout+4, 100); scroll_be16(layout+6, 101);
    scroll_be16(layout+8, 503); scroll_be16(layout+10, 506);
    scroll_be16(layout+12, 556); scroll_be16(layout+14, 556);
    {
        const unsigned rec[7][4] = {
            {9,4,144,73},{0,100,152,89},{0,101,11,10},{0,101,39,15},
            {1,101,31,7},{8,101,54,16},{4,101,28,7}};
        for (int i=0;i<7;++i) for (int j=0;j<4;++j)
            scroll_be16(layout+16+i*8+j*2, rec[i][j]);
    }
    view->csbAmigaLayout696 = layout;
    view->csbAmigaLayout696Size = sizeof(layout);
    font['R'] = font['W'] = font['P'] = font['N'] = font['E'] = font['S'] = 0x10;
    font['('] = 0x10; font['A'] = 0x08; font['F'] = 0x04;
    font['G'] = 0x10; font['H'] = 0x08; font['I'] = 0x04; font['J'] = 0x02; font['O'] = 0x04;
    check(M11_Font_LoadFromRawBitmap(&view->originalFont, 695, font, sizeof(font)),
          "install description font");
    view->originalFontAvailable = 1;
    check(M11_AssetLoader_InitDecodedOnly(&view->assetLoader, "synthetic"),
          "initialize description graphics");
    memset(panel, 8, sizeof(panel)); panel[0] = 3;
    memset(circle, 12, sizeof(circle)); circle[0] = 4;
    memset(eye, 8, sizeof(eye)); eye[0] = 7; eye[17] = 9;
    check(M11_AssetLoader_InstallDecodedPixels(&view->assetLoader, 20, panel, 144, 73) &&
          M11_AssetLoader_InstallDecodedPixels(&view->assetLoader, 29, circle, 26, 26) &&
          M11_AssetLoader_InstallDecodedPixels(&view->assetLoader, 19, eye, 16, 9),
          "install C020/C029/C019");
    {
        DM1_V1_ObjectIconSourceZonePc34 zone;
        check(dm1_v1_object_icon_source_zone_pc34(icon, &zone), "resolve icon atlas");
        if (dm1_v1_object_icon_source_zone_pc34(icon, &zone)) {
            int w = zone.x + zone.w, h = zone.y + zone.h;
            unsigned char *atlas = malloc((size_t)w * (size_t)h);
            check(atlas != NULL, "allocate icon atlas");
            if (atlas) {
                memset(atlas, 6, (size_t)w * (size_t)h);
                check(M11_AssetLoader_InstallDecodedPixels(&view->assetLoader,
                    zone.graphic_index, atlas, w, h), "install icon atlas");
                free(atlas);
                view->sourceKind = 0;
                view->assetsAvailable = 1;
            }
        }
    }
    memset(frame, 0xee, sizeof(frame));
    check(m11_csb_draw_amiga_object_description(view, profile, frame, 320, 200) &&
          frame[85*320+80] == 3 && frame[87*320+106] == 4 &&
          frame[94*320+111] == 6 && frame[98*320+134] == 13 && frame[116*320+108] == 13,
          "F0342 native panel, circle, name and F0335 weight");
    check(frame[90*320+83] == 7 && frame[91*320+84] == 9 &&
          frame[90*320+84] == 0xee, "F0339 C019 uses C503 and preserves transparent pixels");
    /* F0033 selects compass icon 0..3 from the party direction.
     * F0342 prints facing before weight, each at the C556 cursor. */
    write_u16(raw+34, 0);
    for (int dir = 0; dir < 4; ++dir) {
        profile->runtime.party_dir = dir;
        strcpy(profile->runtime.object_names[dir], "COMPASS");
        memset(frame, 0xee, sizeof(frame));
        check(m11_csb_draw_amiga_object_description(view, profile, frame, 320, 200) &&
              frame[116*320+108] == 13 && frame[116*320+186] == 13 &&
              frame[123*320+108] == 13,
              "F0342 compass facing and weight rows");
    }
    /* F0342 reads the two-bit waterskin charge for four distinct
     * F0335 status lines, followed by the weight. */
    {
        unsigned subtype;
        for (subtype = 0; subtype <= 52; ++subtype) {
            write_u16(raw+34, subtype);
            if (csb_v1_runtime_object_icon_index(&profile->runtime, thing) == 8) break;
        }
        check(subtype <= 52, "find waterskin fixture");
        strcpy(profile->runtime.object_names[8], "WATER");
        strcpy(profile->runtime.object_names[9], "WATERSKIN");
        for (unsigned charge = 0; charge < 4; ++charge) {
            int second_pixel = charge == 0 ? 0 : charge == 3 ? 2 : 1;
            write_u16(raw+34, subtype | (charge << 14));
            memset(frame, 0xee, sizeof(frame));
            check(m11_csb_draw_amiga_object_description(view, profile, frame, 320, 200) &&
                  frame[116*320+108] == 13 && frame[116*320+114+second_pixel] == 13 &&
                  frame[123*320+108] == 13, "F0342 waterskin fullness and weight");
        }
    }
    /* F0342 selects the champion by the bones' two-bit charge. */
    {
        static const char *const names[4] = {"G", "H", "I", "J"};
        int subtype = -1;
        for (int i = 0; i <= 52; ++i) {
            write_u16(raw+34, (unsigned)i);
            if (csb_v1_runtime_object_icon_index(&profile->runtime, thing) == 147) {
                subtype = i;
                break;
            }
        }
        check(subtype >= 0, "find champion bones");
        if (subtype >= 0) {
            profile->runtime.party_state_valid = 1;
            strcpy(profile->runtime.object_names[147], "BONES");
            for (int i = 0; i < 4; ++i)
                strcpy(profile->runtime.party_state.Champions[i].Name, names[i]);
            for (int i = 0; i < 4; ++i) {
                write_u16(raw+34, (unsigned)subtype | ((unsigned)i << 14));
                memset(frame, 0xee, sizeof(frame));
                check(m11_csb_draw_amiga_object_description(view, profile, frame, 320, 200) &&
                      frame[98*320+134+i] == 13,
                      "F0342 named bones panel");
            }
            {
                unsigned char language[512];
                size_t used = 0;
                profile->variant_id = CSB_V1_VARIANT_AMIGA35_MULTI;
                profile->amiga_language_index = 1;
                strcpy(profile->runtime.object_names[147], "OS");
                for (int i = 0; i < 136; ++i) {
                    const char *entry = i == 37 ? "WEIGHS " : i == 38 ? "." :
                                        i == 39 ? " KG." : "X";
                    size_t n = strlen(entry) + 1;
                    memcpy(language + used, entry, n);
                    used += n;
                }
                check(csb_v1_runtime_load_language_texts_c700(&profile->runtime, language, used),
                      "install bones multilingual labels");
                write_u16(raw+34, (unsigned)subtype);
                memset(frame, 0xee, sizeof(frame));
                check(m11_csb_draw_amiga_object_description(view, profile, frame, 320, 200) &&
                      frame[98*320+136] == 13 && frame[98*320+152] == 13,
                      "F0342 French puts object before champion");
            }
        }
    }
    /* F0342 uses the junk's AllowedSlots consumable bit, including food. */
    {
        int food_icon = -1;
        DM1_V1_ObjectIconSourceZonePc34 zone;
        profile->variant_id = CSB_V1_VARIANT_AMIGA35_EN;
        for (unsigned subtype = 0; subtype <= 52; ++subtype) {
            write_u16(raw + 34, subtype);
            int candidate = csb_v1_runtime_object_icon_index(&profile->runtime, thing);
            if (candidate > 9 && candidate != 147 &&
                (csb_v1_runtime_object_allowed_slots(&profile->runtime, thing) & 1u)) {
                food_icon = candidate;
                break;
            }
        }
        check(food_icon >= 0, "find native consumable junk");
        if (food_icon >= 0 && dm1_v1_object_icon_source_zone_pc34(food_icon, &zone)) {
            int w = zone.x + zone.w, h = zone.y + zone.h;
            unsigned char *atlas = malloc((size_t)w * (size_t)h);
            if (atlas) {
                memset(atlas, 6, (size_t)w * (size_t)h);
                check(M11_AssetLoader_InstallDecodedPixels(&view->assetLoader,
                    zone.graphic_index, atlas, w, h), "install consumable atlas");
                free(atlas);
            }
            strcpy(profile->runtime.object_names[food_icon], "FOOD");
            profile->runtime.party_state.LeaderHandThing = thing;
            view->leaderHandThing = view->v1ObjectDescriptionThing = thing;
            font['C'] = 0x08;
            check(M11_Font_LoadFromRawBitmap(&view->originalFont, 695, font, sizeof(font)),
                  "install consumable label glyph");
            memset(frame, 0xee, sizeof(frame));
            check(m11_csb_draw_amiga_object_description(view, profile, frame, 320, 200) &&
                  frame[116*320+108] == 13 && frame[116*320+115] == 13 &&
                  frame[123*320+108] == 13, "F0342 consumable junk and weight");
        }
    }
    /* F0342/F0336 draw armour attributes in BROKEN, CURSED order. */
    {
        unsigned short armour = THING_TYPE_ARMOUR << 10;
        int armour_icon;
        DM1_V1_ObjectIconSourceZonePc34 zone;
        profile->variant_id = CSB_V1_VARIANT_AMIGA35_EN;
        dungeon.thing_type_counts[THING_TYPE_ARMOUR] = 1;
        dungeon.thing_data_bases[THING_TYPE_ARMOUR] = 32;
        write_u16(raw + 34, 0);
        armour_icon = csb_v1_runtime_object_icon_index(&profile->runtime, armour);
        check(armour_icon >= 0, "resolve native armour icon");
        if (armour_icon >= 0 && dm1_v1_object_icon_source_zone_pc34(armour_icon, &zone)) {
            int w = zone.x + zone.w, h = zone.y + zone.h;
            unsigned char *atlas = malloc((size_t)w * (size_t)h);
            if (atlas) {
                memset(atlas, 6, (size_t)w * (size_t)h);
                check(M11_AssetLoader_InstallDecodedPixels(&view->assetLoader,
                    zone.graphic_index, atlas, w, h), "install armour atlas");
                free(atlas);
            }
            strcpy(profile->runtime.object_names[armour_icon], "ARMOUR");
            profile->runtime.party_state.LeaderHandThing = armour;
            view->leaderHandThing = view->v1ObjectDescriptionThing = armour;
            font['B'] = font['C'] = 0x08;
            check(M11_Font_LoadFromRawBitmap(&view->originalFont, 695, font, sizeof(font)),
                  "install armour attribute glyphs");
            for (unsigned flags = 0; flags < 4; ++flags) {
                write_u16(raw + 34, ((flags & 1u) ? 0x2000u : 0u) |
                                     ((flags & 2u) ? 0x0100u : 0u));
                memset(frame, 0xee, sizeof(frame));
                check(m11_csb_draw_amiga_object_description(view, profile, frame, 320, 200) &&
                      frame[116*320+108] == 13 &&
                      (flags == 0 ? frame[123*320+108] != 13 :
                       frame[116*320+115] == 13 &&
                       frame[123*320+108+(flags == 3 ? 1 : 0)] == 13) &&
                      (flags != 3 || (frame[116*320+115] == 13 &&
                                      frame[123*320+109] == 13 &&
                                      frame[130*320+108] == 13)),
                      "F0342 armour attributes and weight");
            }
        }
    }
    /* F0342 describes weapons too: the burnt-out torch line, then F0336's
     * POISONED, BROKEN and CURSED, wrapped by F0335, then the weight. */
    {
        unsigned short weapon = THING_TYPE_WEAPON << 10;
        static const struct { unsigned flags; int rows; } cases[] = {
            {0x0400u, 1}, {0u, 2}, {0x0600u, 2}, {0x4400u, 2}, {0x0500u, 2},
            {0x4700u, 3}, {0x4300u, 4}
        };
        int torch = -1;
        dungeon.thing_type_counts[THING_TYPE_WEAPON] = 1;
        dungeon.thing_data_bases[THING_TYPE_WEAPON] = 32;
        for (unsigned subtype = 0; subtype < 46 && torch < 0; ++subtype) {
            write_u16(raw + 34, subtype);
            int found = csb_v1_runtime_object_icon_index(&profile->runtime, weapon);
            if (found >= 4 && found <= 7) torch = (int)subtype;
        }
        check(torch >= 0, "find torch");
        for (int i = 4; i < 8; ++i) strcpy(profile->runtime.object_names[i], "TORCH");
        profile->runtime.party_state.LeaderHandThing = weapon;
        view->leaderHandThing = view->v1ObjectDescriptionThing = weapon;
        for (size_t i = 0; i < sizeof(cases) / sizeof(cases[0]); ++i) {
            int rows = 0;
            write_u16(raw + 34, (unsigned)torch | cases[i].flags);
            memset(frame, 0xee, sizeof(frame));
            check(m11_csb_draw_amiga_object_description(view, profile, frame, 320, 200),
                  "F0342 weapon panel");
            for (int row = 0; row < 6; ++row)
                rows += memchr(frame + (116 + row * 7) * 320 + 108, 13, 110) != NULL;
            check(rows == cases[i].rows, "F0342 weapon attribute and weight rows");
        }
    }
    /* F0342 adds the priest power glyph except for C163 and prints
     * F0336's consumable attribute before the F0335 weight. */
    {
        unsigned short potion = THING_TYPE_POTION << 10;
        int potion_icon = -1;
        dungeon.thing_type_counts[THING_TYPE_POTION] = 1;
        dungeon.thing_data_bases[THING_TYPE_POTION] = 32;
        for (unsigned subtype = 0; subtype <= 15; ++subtype) {
            write_u16(raw + 34, 120u | (subtype << 8));
            potion_icon = csb_v1_runtime_object_icon_index(&profile->runtime, potion);
            if (potion_icon >= 148 && potion_icon != 163 &&
                (csb_v1_runtime_object_allowed_slots(&profile->runtime, potion) & 1u)) break;
            potion_icon = -1;
        }
        check(potion_icon >= 0, "find native consumable potion");
        if (potion_icon >= 0) {
            DM1_V1_ObjectIconSourceZonePc34 zone;
            strcpy(profile->runtime.object_names[potion_icon], "ROS POTION");
            profile->runtime.party_state_valid = 1;
            profile->runtime.party_state.ChampionCount = 1;
            profile->runtime.party_state.Champions[0].SkillExperienceValid = 1;
            profile->runtime.party_state.Champions[0].SkillExperience[2] = 500;
            profile->runtime.party_state.Champions[0].Slots[CSB_V1_SLOT_ACTION_HAND] = THING_NONE;
            profile->runtime.party_state.Champions[0].Slots[CSB_V1_SLOT_NECK] = THING_NONE;
            view->sourceKind = M11_GAME_SOURCE_CSB_BOOT;
            view->world.party.championCount = 1;
            view->world.party.champions[0].present = 1;
            view->dm1InventoryChampionOrdinal = 1;
            profile->runtime.party_state.LeaderHandThing = potion;
            view->leaderHandThing = potion;
            view->v1ObjectDescriptionThing = potion;
            font['b'] = 0x10;
            check(M11_Font_LoadFromRawBitmap(&view->originalFont, 695, font, sizeof(font)),
                  "install potion power glyph");
            if (dm1_v1_object_icon_source_zone_pc34(potion_icon, &zone)) {
                int w = zone.x + zone.w, h = zone.y + zone.h;
                unsigned char *atlas = malloc((size_t)w * (size_t)h);
                if (atlas) {
                    memset(atlas, 6, (size_t)w * (size_t)h);
                    check(M11_AssetLoader_InstallDecodedPixels(&view->assetLoader,
                        zone.graphic_index, atlas, w, h), "install potion atlas");
                    free(atlas);
                }
            }
            memset(frame, 0xee, sizeof(frame));
            /* C506 anchors at x=134, y=65. F0648/F0644 draw
             * the power glyph at y=98. F0342 sets the F0335
             * baseline to 87, giving the attribute top y=116. */
            check(m11_csb_draw_amiga_object_description(view, profile, frame, 320, 200) &&
                  frame[98*320+134] == 13 && frame[98*320+134+11*6] == 13 &&
                  frame[116*320+108] == 13 &&
                  frame[123*320+108] == 13,
                  "F0342 potion power, consumable and weight use native rows");
        }
    }
    view->v1EyePressActive = 0;
    memset(frame, 0xee, sizeof(frame));
    check(!m11_csb_draw_amiga_object_description(view, profile, frame, 320, 200) &&
          frame[85*320+80] == 0xee, "description requires the eye");
    /* F0034/F0035 and F0352/F0353 own the independent C017 screen label. */
    {
        unsigned char hand_layout[44] = {0};
        scroll_be16(hand_layout, 0xfc0d); scroll_be16(hand_layout+2, 2);
        scroll_be16(hand_layout+4, 1); scroll_be16(hand_layout+6, 2);
        scroll_be16(hand_layout+8, 16); scroll_be16(hand_layout+10, 17);
        scroll_be16(hand_layout+12, 9); scroll_be16(hand_layout+14, 0);
        scroll_be16(hand_layout+16, 320); scroll_be16(hand_layout+18, 200);
        scroll_be16(hand_layout+20, 1); scroll_be16(hand_layout+22, 1);
        scroll_be16(hand_layout+28, 9); scroll_be16(hand_layout+30, 2);
        scroll_be16(hand_layout+32, 87); scroll_be16(hand_layout+34, 6);
        scroll_be16(hand_layout+36, 1); scroll_be16(hand_layout+38, 16);
        scroll_be16(hand_layout+40, 233); scroll_be16(hand_layout+42, 33);
        view->csbAmigaLayout696 = hand_layout;
        view->csbAmigaLayout696Size = sizeof(hand_layout);
        profile->variant_id = CSB_V1_VARIANT_AMIGA35_EN;
        profile->runtime.party_state.LeaderHandThing = thing;
        view->leaderHandThing = thing;
        for (unsigned subtype = 0; subtype <= 52; ++subtype) {
            write_u16(raw+34, subtype);
            icon = csb_v1_runtime_object_icon_index(&profile->runtime, thing);
            if (icon > 9 && icon != 147) break;
        }
        if (icon > 9 && icon != 147) strcpy(profile->runtime.object_names[icon], "ROPE");
        memset(frame, 0xee, sizeof(frame));
        check(m11_csb_draw_amiga_leader_hand_name && icon > 9 && icon != 147 &&
              m11_csb_draw_amiga_leader_hand_name(view, profile, frame, 320, 200) &&
              frame[33*320+233] == 4 && frame[33*320+241] == 4 &&
              frame[33*320+316] == 0, "F0034 native hand name and trailing spaces");
        view->v1EyePressActive = 1;
        memset(frame, 0xee, sizeof(frame));
        check(m11_csb_draw_amiga_leader_hand_name(view, profile, frame, 320, 200) &&
              frame[33*320+233] == 0 && frame[33*320+319] == 0,
              "F0352 clears hand name while eye is pressed");
        view->v1EyePressActive = 0;
        profile->runtime.party_state.LeaderHandThing = THING_NONE;
        view->leaderHandThing = THING_NONE;
        view->leaderHandObjectPresent = 0;
        memset(frame, 0xee, sizeof(frame));
        check(m11_csb_draw_amiga_leader_hand_name(view, profile, frame, 320, 200) &&
              frame[33*320+233] == 0, "F0035 empty hand clears C017");
    }
    M11_AssetLoader_Shutdown(&view->assetLoader);
done:
    free(view); free(profile);
}

extern void m11_csb_draw_amiga_spell_controls(
    const M11_GameViewState *, const CSB_V1_BootProfile *,
    unsigned char *, int, int);

static void check_amiga_spell_caster_tabs(void)
{
    /* A33 C224..C243, resolved through C222/C223. The wide zone
     * belongs to the selected caster for each of the four sets. */
    static const int left[4][4] = {
        {233, 280, 294, 308}, {233, 247, 294, 308},
        {233, 247, 261, 308}, {233, 247, 261, 275}
    };
    M11_GameViewState *view = calloc(1, sizeof(*view));
    CSB_V1_BootProfile *profile = calloc(1, sizeof(*profile));
    unsigned char frame[320 * 200];
    if (!view || !profile) {
        check(0, "allocate native caster tab fixture");
        free(view); free(profile); return;
    }
    profile->runtime.party_state_valid = 1;
    profile->runtime.party_state.ChampionCount = 4;
    for (int selected = 0; selected < 4; ++selected) {
        profile->runtime.magic_caster_index = selected;
        for (int living = 1; living < 16; ++living) {
            int matches = 1;
            for (int i = 0; i < 4; ++i)
                profile->runtime.party_state.Champions[i].CurrentHealth =
                    (living & (1 << i)) ? 10 : 0;
            memset(frame, 10, sizeof(frame));
            m11_csb_draw_amiga_spell_controls(view, profile, frame, 320, 200);
            for (int y = 41; y <= 50; ++y) {
                for (int x = 232; x < 320; ++x) {
                    int inverted = 0;
                    for (int i = 0; i < 4; ++i) {
                        int w = i == selected ? 45 : 12;
                        int h = i == selected ? 8 : 7;
                        if ((living & (1 << i)) && x >= left[selected][i] &&
                            x < left[selected][i] + w && y >= 42 && y < 42 + h)
                            inverted = 1;
                    }
                    if (frame[y * 320 + x] != (inverted ? 14 : 10)) matches = 0;
                }
            }
            check(matches, "F0393 caster tab zones follow selection and health");
        }
    }
    free(view); free(profile);
}

extern int m11_csb_draw_amiga_active_action_menu(
    const M11_GameViewState *, const CSB_V1_BootProfile *,
    unsigned char *, int, int) __attribute__((weak));
static void check_amiga_active_action_menu(void)
{
    M11_GameViewState *view = calloc(1, sizeof(*view));
    CSB_V1_BootProfile *profile = calloc(1, sizeof(*profile));
    unsigned char frame[320*200], panel[87*45], font[M11_FONT_BITMAP_BYTES] = {0};
    if (!view || !profile || !m11_csb_draw_amiga_active_action_menu) {
        check(0, "F0387 native Amiga action menu");
        free(view); free(profile); return;
    }
    font['N'] = font['A'] = font['B'] = font['C'] = 0x10;
    check(M11_Font_LoadFromRawBitmap(&view->originalFont, 695, font, sizeof(font)),
          "install action menu font");
    view->originalFontAvailable = 1;
    view->actingChampionOrdinal = 1;
    profile->runtime.party_state_valid = 1;
    profile->runtime.party_state.ChampionCount = 1;
    profile->runtime.party_state.Champions[0].CurrentHealth = 1;
    profile->runtime.party_state.Champions[0].Slots[CSB_V1_SLOT_ACTION_HAND] = THING_NONE;
    strcpy(profile->runtime.party_state.Champions[0].Name, "N");
    profile->runtime.action_set_table_valid = 1;
    profile->runtime.action_name_table_valid = 1;
    profile->runtime.action_sets[2][0] = 1;
    profile->runtime.action_sets[2][1] = 2;
    profile->runtime.action_sets[2][2] = 3;
    strcpy(profile->runtime.action_names[1], "A");
    strcpy(profile->runtime.action_names[2], "B");
    strcpy(profile->runtime.action_names[3], "C");
    check(M11_AssetLoader_InitDecodedOnly(&view->assetLoader, "synthetic"),
          "initialize action menu graphics");
    memset(panel, 7, sizeof(panel));
    check(M11_AssetLoader_InstallDecodedPixels(&view->assetLoader, 10, panel, 87, 45),
          "install C010");
    for (int rows = 1; rows <= 3; ++rows) {
        profile->runtime.action_sets[2][1] = rows >= 2 ? 2 : 255;
        profile->runtime.action_sets[2][2] = rows >= 3 ? 3 : 255;
        memset(frame, 0xee, sizeof(frame));
        check(m11_csb_draw_amiga_active_action_menu(view, profile, frame, 320, 200) &&
              frame[79*320+235] == 0 && frame[89*320+241] == 4 &&
              frame[(77+9+12*rows-1)*320+319] == 7 &&
              (rows == 3 || frame[(77+9+12*rows)*320+319] == 0),
              "F0387 clips C010 and paints native labels");
    }
    M11_AssetLoader_Shutdown(&view->assetLoader);
    free(view); free(profile);
}

extern int m11_csb_blit_amiga_inventory_movement_arrows(
    const M11_AssetSlot *, unsigned char *, int, int) __attribute__((weak));

static void check_amiga_inventory_movement_arrows(void)
{
    unsigned char pixels[87 * 45];
    unsigned char framebuffer[320 * 200];
    M11_AssetSlot arrows;
    int x, y;
    memset(pixels, 7, sizeof(pixels));
    memset(framebuffer, 0xee, sizeof(framebuffer));
    memset(&arrows, 0, sizeof(arrows));
    arrows.loaded = 1;
    arrows.width = 87;
    arrows.height = 45;
    arrows.pixels = pixels;
    check(m11_csb_blit_amiga_inventory_movement_arrows != NULL,
          "Amiga inventory has native movement-arrow hatch");
    if (!m11_csb_blit_amiga_inventory_movement_arrows) return;
    check(m11_csb_blit_amiga_inventory_movement_arrows(&arrows, framebuffer, 320, 200),
          "Amiga inventory movement arrows render");
    for (y = 0; y < 200; ++y) {
        for (x = 0; x < 320; ++x) {
            unsigned char expected = x >= 233 && x < 320 && y >= 124 && y < 169
                ? (((x ^ y) & 1) ? 7 : 0) : 0xee;
            if (framebuffer[y * 320 + x] != expected) {
                check(0, "Amiga inventory movement arrows use screen-aligned black hatch");
                return;
            }
        }
    }
}

extern void m11_csb_hatch_atari_st_inventory_movement_arrows(uint8_t *)
    __attribute__((weak));

static void check_atari_inventory_movement_arrows(void)
{
    uint8_t pixels[320 * 200];
    int x, y;
    memset(pixels, 7, sizeof(pixels));
    check(m11_csb_hatch_atari_st_inventory_movement_arrows != NULL,
          "Atari inventory has native movement-arrow hatch");
    if (!m11_csb_hatch_atari_st_inventory_movement_arrows) return;
    m11_csb_hatch_atari_st_inventory_movement_arrows(pixels);
    for (y = 0; y < 200; ++y)
        for (x = 0; x < 320; ++x) {
            uint8_t expected = x >= 224 && y >= 124 && y <= 168 &&
                ((x ^ y) & 1) != 0 ? 0u : 7u;
            if (pixels[y * 320 + x] != expected) {
                check(0, "Atari movement hatch preserves the alternate source pixels");
                return;
            }
        }
}

extern int m11_csb_draw_atari_st_message_area(const M11_FontState *,
    const CSB_V1_RuntimeProfile *, uint8_t *, int) __attribute__((weak));

static void check_atari_message_area(void)
{
    M11_FontState font;
    CSB_V1_RuntimeProfile *runtime = calloc(1, sizeof(*runtime));
    uint8_t pixels[320 * 200];
    check(runtime != NULL, "allocate Atari message runtime");
    if (!runtime) return;
    memset(&font, 0, sizeof(font));
    font.loaded = 1;
    font.graphicIndex = M11_FONT_GRAPHIC_INDEX_LEGACY;
    font.bitmap['A'] = 0x14; /* first glyph bit and an unused spacer bit */
    memset(pixels, 7, sizeof(pixels));
    runtime->game_time = 100;
    runtime->csb_party_text_rows_receipt.valid = 1;
    runtime->csb_party_text_rows_receipt.source_game_time = 100;
    strcpy(runtime->csb_party_text_rows_receipt.rows[3], "A");
    strcpy(runtime->csb_party_text_rows_receipt.rows[2], "A");
    runtime->csb_party_text_row_colors[3] = 15;
    runtime->csb_party_text_row_colors[2] = 9;
    runtime->csb_party_text_row_game_times[3] = 100;
    runtime->csb_party_text_row_game_times[2] = 30;
    check(m11_csb_draw_atari_st_message_area != NULL, "Atari C015 message renderer");
    if (m11_csb_draw_atari_st_message_area) {
        check(m11_csb_draw_atari_st_message_area(&font, runtime, pixels, 320),
              "Atari C015 message admission");
        check(pixels[194 * 320] == 15 && pixels[194 * 320 + 1] == 0 &&
              pixels[194 * 320 + 5] == 0 &&
              pixels[187 * 320] == 0 && pixels[168 * 320] == 7 &&
              pixels[199 * 320 + 319] == 0,
              "Atari F0046 baseline, expired row and C015 bounds");
    }
    free(runtime);
}

extern int m11_csb_draw_amiga_message_area(const M11_FontState *,
    const CSB_V1_RuntimeProfile *, uint8_t *, int, int);

static void check_amiga_message_area(void)
{
    M11_FontState font;
    CSB_V1_RuntimeProfile *runtime = calloc(1, sizeof(*runtime));
    uint8_t pixels[320 * 200];
    check(runtime != NULL, "allocate Amiga message runtime");
    if (!runtime) return;
    memset(&font, 0, sizeof(font));
    font.loaded = 1;
    font.graphicIndex = 695;
    font.bitmap['A'] = 0x10;
    memset(pixels, 7, sizeof(pixels));
    runtime->game_time = 100;
    runtime->csb_party_text_rows_receipt.valid = 1;
    runtime->csb_party_text_rows_receipt.source_game_time = 100;
    strcpy(runtime->csb_party_text_rows_receipt.rows[3], "AA");
    strcpy(runtime->csb_party_text_rows_receipt.rows[2], "A");
    runtime->csb_party_text_row_colors[3] = 15;
    runtime->csb_party_text_row_colors[2] = 9;
    runtime->csb_party_text_row_game_times[3] = 100;
    runtime->csb_party_text_row_game_times[2] = 30;
    check(m11_csb_draw_amiga_message_area(&font, runtime, pixels, 320, 200),
          "Amiga native C015 message admission");
    check(pixels[194 * 320] == 15 && pixels[194 * 320 + 6] == 15 &&
          pixels[194 * 320 + 1] == 0 && pixels[187 * 320] == 0 &&
          pixels[172 * 320] == 7 && pixels[199 * 320 + 319] == 0,
          "Amiga F0046 baselines, independent expiration and C015 bounds");
    runtime->csb_party_text_rows_receipt.amiga_bound = 1;
    csb_amiga_message_init(&runtime->csb_party_text_rows_receipt.amiga_area);
    runtime->csb_party_text_rows_receipt.amiga_area.screen[4][19] = 12;
    memset(pixels, 7, sizeof(pixels));
    check(m11_csb_draw_amiga_message_area(&font, runtime, pixels, 320, 200) &&
          pixels[177 * 320 + 19] == 12 && pixels[172 * 320] == 7,
          "Amiga C015 presents the native raster at its screen origin");
    font.graphicIndex = M11_FONT_GRAPHIC_INDEX_LEGACY;
    check(!m11_csb_draw_amiga_message_area(&font, runtime, pixels, 320, 200),
          "Amiga C015 rejects non-native font");
    free(runtime);
}

/* F0304 calls F0051 and each F0047 fragment separately. Synthetic C700
 * strings exercise a wrap near a fragment boundary without original data. */
static void check_amiga_level_message_fragments(void)
{
    static const char prefix[] = "A A A A A A A A A A A A A A A A A A A A A A A ";
    static const char suffix[] = " LEVEL!";
    CSB_V1_RuntimeProfile *runtime = calloc(1, sizeof(*runtime));
    CSB_AmigaMessageArea expected;
    uint8_t font[768];
    unsigned waited = 0, fragment_wait = 0;
    CSB_V1_Champion *champion;
    int ok;
    check(runtime != NULL, "allocate Amiga level-message runtime");
    if (!runtime) return;
    for (size_t i = 0; i < sizeof(font); ++i) font[i] = (uint8_t)(i * 37u + 19u);
    csb_v1_runtime_init(runtime, NULL);
    runtime->variant_id = CSB_V1_VARIANT_AMIGA31_MULTI;
    runtime->party_state_valid = 1;
    runtime->champion_count = runtime->party_state.ChampionCount = 1;
    runtime->game_time = 200;
    runtime->csbwin_last_monster_attack_time = 190;
    runtime->csbwin_random_seed_valid = 1;
    runtime->csbwin_random_seed = 0x12345678u;
    runtime->language_text_count = 65;
    runtime->language_text_offsets[63] = 0;
    runtime->language_text_offsets[64] = sizeof(prefix);
    memcpy(runtime->language_text_bytes, prefix, sizeof(prefix));
    memcpy(runtime->language_text_bytes + sizeof(prefix), suffix, sizeof(suffix));
    champion = &runtime->party_state.Champions[0];
    champion->SkillExperienceValid = 1;
    strcpy(champion->Name, "A B C D");
    champion->SkillExperience[1] = champion->SkillExperience[10] = 490;
    champion->MaximumHealth = champion->MaximumStamina = 100;
    champion->Statistics[CSB_V1_STAT_STR][CSB_V1_STAT_MAX] = 50;
    champion->Statistics[CSB_V1_STAT_DEX][CSB_V1_STAT_MAX] = 50;
    ok = csb_v1_runtime_bind_amiga_message_font(runtime, font, sizeof(font));
    check(ok, "bind Amiga level-message font");
    csb_amiga_message_init(&expected);
    const char *fragments[] = { "\n", prefix, "A B C D", suffix };
    const uint8_t colors[] = { 0, 7, 7, 7 };
    for (size_t i = 0; i < sizeof(fragments) / sizeof(fragments[0]); ++i) {
        fragment_wait = 0;
        ok = csb_amiga_message_print(&expected, font, sizeof(font), fragments[i],
                                     colors[i], 200, &fragment_wait);
        check(ok, "render source F0304 fragment");
        waited += fragment_wait;
    }
    check(csb_v1_runtime_add_skill_experience_pc34(runtime, 0, 10, 8) == 1,
          "trigger Amiga F0304 level announcement");
    check(runtime->csb_party_text_rows_receipt.amiga_bound &&
          runtime->csb_party_text_rows_receipt.amiga_waited_vblanks == waited &&
          memcmp(&runtime->csb_party_text_rows_receipt.amiga_area,
                 &expected, sizeof(expected)) == 0,
          "Amiga F0304 preserves separate F0051 and F0047 fragments");
    csb_v1_runtime_cleanup(runtime);
    free(runtime);
}

static void check_amiga_message_clock(void)
{
    M11_GameViewState *view = calloc(1, sizeof(*view));
    CSB_V1_BootProfile *profile = calloc(1, sizeof(*profile));
    if (!view || !profile) {
        check(0, "allocate Amiga clock owners");
        free(view); free(profile); return;
    }
    view->active = 1;
    view->sourceKind = M11_GAME_SOURCE_CSB_BOOT;
    view->csbBootProfile = profile;
    profile->variant_id = CSB_V1_VARIANT_AMIGA31_EN;
    CSB_V1_RuntimePartyTextRowsReceipt *messages =
        &profile->runtime.csb_party_text_rows_receipt;
    messages->amiga_bound = 1;
    csb_amiga_message_init(&messages->amiga_area);
    check(csb_amiga_message_new_row(&messages->amiga_area), "start native C015 scroll");
    messages->amiga_area.new_row[1][0] = 9;
    check(!M11_GameView_AdvanceCsbNativeGameplayVBlankMs(view, 19) &&
          messages->amiga_area.scrolling_lines == 6, "no early Amiga VBlank");
    check(M11_GameView_AdvanceCsbNativeGameplayVBlankMs(view, 1) &&
          messages->amiga_area.scrolling_lines == 5, "one PAL edge advances C015");
    messages->amiga_waited_vblanks = 2;
    check(!M11_GameView_AdvanceCsbNativeGameplayVBlankMs(view, 40) &&
          messages->amiga_area.scrolling_lines == 5 && !messages->amiga_waited_vblanks,
          "synchronous source waits are not counted twice");
    check(M11_GameView_AdvanceCsbNativeGameplayVBlankMs(view, 120) &&
          messages->amiga_area.scrolling_lines == -1, "scroll completes on PAL edges");
    free(profile); free(view);
}

extern int csb_v1_runtime_format_atari_message_rows_pc34(
    const char *, char [4][128]) __attribute__((weak));

static void check_atari_message_wrap(void)
{
    char text[120], rows[4][128];
    check(csb_v1_runtime_format_atari_message_rows_pc34 != NULL,
          "Atari C02 word wrapping");
    if (!csb_v1_runtime_format_atari_message_rows_pc34) return;
    memset(text, 'A', sizeof(text));
    text[0] = 'B'; text[1] = ' '; text[52] = ' '; text[53] = 'Z'; text[54] = 0;
    check(csb_v1_runtime_format_atari_message_rows_pc34(text, rows) == 2 &&
          strlen(rows[0]) == 53 && rows[0][52] == ' ' &&
          !strcmp(rows[1], "  Z"), "Atari F0047 wraps whole words with two-column indent");
    memset(text, 'A', sizeof(text));
    text[53] = 0;
    check(csb_v1_runtime_format_atari_message_rows_pc34(text, rows) == 1 &&
          strlen(rows[0]) == 53, "Atari F0047 accepts exactly 53 columns");
    check(csb_v1_runtime_format_atari_message_rows_pc34("ONE\nTWO", rows) == 2 &&
          !strcmp(rows[0], "ONE") && !strcmp(rows[1], "TWO"),
          "Atari explicit newline resets column");
}

extern int m11_csb_draw_message_row(
    const M11_FontState *, unsigned char *, int, int, int, int,
    const char *, unsigned char);

static void check_csb_message_cell_stride(void)
{
    M11_FontState font;
    unsigned char pixels[32 * 16];
    memset(&font, 0, sizeof(font));
    memset(pixels, 0, sizeof(pixels));
    font.loaded = 1;
    font.graphicIndex = M11_FONT_GRAPHIC_INDEX_LEGACY;
    font.bitmap['A'] = 0x10;
    check(m11_csb_draw_message_row(&font, pixels, 32, 16, 2, 3,
          "AAA", 15) == 18, "CSB message measures three six-pixel cells");
    check(pixels[3 * 32 + 2] == 15 && pixels[3 * 32 + 8] == 15 &&
          pixels[3 * 32 + 14] == 15 && pixels[3 * 32 + 10] == 0 &&
          pixels[3 * 32 + 18] == 0,
          "CSB C015 paints at six-pixel intervals");
}

/* Synthetic DMCSB1 item 562, with one visible arrow pixel. This exercises
 * the public pointer and cursor presenters without shipping original media. */
static void check_csb_atari_cursor_move(void)
{
    enum { COUNT = 563, TABLE = 2 + COUNT * 4, ITEM = 1826 };
    unsigned char graphics[TABLE + ITEM] = {0};
    unsigned char frame[320 * 200];
    M11_GameViewState *view = calloc(1, sizeof(*view));
    CSB_V1_BootProfile *profile = calloc(1, sizeof(*profile));
    unsigned char *arrow = graphics + TABLE + 608;
    check(view && profile, "allocate CSB cursor fixture");
    if (!view || !profile) { free(view); free(profile); return; }
    graphics[0] = COUNT >> 8; graphics[1] = COUNT & 255;
    graphics[2 + 562 * 2] = ITEM >> 8;
    graphics[3 + 562 * 2] = ITEM & 255;
    graphics[2 + COUNT * 2 + 562 * 2] = ITEM >> 8;
    graphics[3 + COUNT * 2 + 562 * 2] = ITEM & 255;
    for (int y = 0; y < 16; ++y)
        memset(arrow + y * 8 + 4, 255, 4); /* color 12 is transparent */
    arrow[0] = 128; arrow[4] &= 127; arrow[6] &= 127;
    profile->variant_id = CSB_V1_VARIANT_ST21_EN;
    profile->graphics_verified = 1;
    strcpy(profile->graphics_md5, "ebf6a57af3f27782e358c0490bfd2f2e");
    strcpy(profile->graphics_path, "synthetic-csb-cursor-fixture");
    profile->media_graphics_bytes = graphics;
    profile->media_graphics_size = sizeof(graphics);
    profile->runtime.leader_index = -1;
    view->active = 1;
    view->sourceKind = M11_GAME_SOURCE_CSB_BOOT;
    view->csbBootProfile = profile;
    check(M11_GameView_HandlePointerMove(view, 280, 175) == M11_GAME_INPUT_REDRAW,
          "first Atari pointer position requests redraw");
    memset(frame, 7, sizeof(frame));
    M11_GameView_DrawLeaderHandCursor(view, frame, 320, 200);
    check(frame[175 * 320 + 280] == 1 && frame[175 * 320 + 281] == 7,
          "native arrow pixel and transparency");
    check(M11_GameView_HandlePointerMove(view, 290, 175) == M11_GAME_INPUT_REDRAW,
          "moving Atari pointer requests redraw");
    memset(frame, 7, sizeof(frame)); /* next complete frame restores background */
    M11_GameView_DrawLeaderHandCursor(view, frame, 320, 200);
    check(frame[175 * 320 + 280] == 7 && frame[175 * 320 + 290] == 1,
          "native arrow moves to new position");
    check(M11_GameView_HandlePointerMove(view, 290, 175) == M11_GAME_INPUT_IGNORED,
          "stationary pointer needs no redraw");
    free(profile); free(view);
}

int main(void)
{
    check_csb_atari_cursor_move();
    check_atari_message_wrap();
    check_atari_message_area();
    check_amiga_message_area();
    check_amiga_message_clock();
    check_amiga_level_message_fragments();
    check_csb_message_cell_stride();
    check_atari_inventory_movement_arrows();
    check_amiga_inventory_movement_arrows();
    check_amiga_spell_caster_tabs();
    check_amiga_active_action_menu();
    check_amiga_object_description();
    check_atari_armour_description_flags();
    check_amiga_scroll_panel();
    check_amiga_chest_panel_pixels();
    check_amiga_food_water_pixels();
    check_amiga_inventory_slot_frames();
    test_csb_leader_selection_persists();
    M11_GameViewState state;
    char name[32];
    unsigned short thing = (unsigned short)((THING_TYPE_WEAPON << 10) | 0);

    test_csb_stairs_projectile_movement_gate();
    memset(&state, 0, sizeof(state));
    memset(name, 0, sizeof(name));
    state.sourceKind = M11_GAME_SOURCE_CSB_BOOT;
    state.leaderHandObjectPresent = 1;
    state.leaderHandThing = thing;
    state.leaderHandIconIndex = -1;

    check(M11_GameView_GetV1LeaderHandThing(&state) == thing,
          "CSB raw leader-hand thing is preserved");
    check(M11_GameView_GetV1LeaderHandObjectIconIndex(&state) == -1,
          "CSB missing icon binding does not fall back to DM1 icon tables");
    check(!M11_GameView_GetV1LeaderHandObjectName(&state, name, sizeof(name)),
          "CSB missing name binding does not fall back to DM1 item names");
    check(name[0] == '\0',
          "CSB missing name binding leaves output blank");

    state.leaderHandIconIndex = 77;
    check(M11_GameView_GetV1LeaderHandObjectIconIndex(&state) == 77,
          "CSB explicit icon binding can still surface when present");

    snprintf(state.leaderHandObjectName,
             sizeof(state.leaderHandObjectName),
             "%s",
             "DAGGER");
    memset(name, 0, sizeof(name));
    check(M11_GameView_GetV1LeaderHandObjectName(&state, name, sizeof(name)),
          "CSB explicit runtime name binding can surface when present");
    check(strcmp(name, "DAGGER") == 0,
          "CSB explicit runtime name is returned");

    /* Presentation-buffer regression, not synthetic game-media evidence.
     * APPLE's shipped Swedish catalog spelling begins with a two-byte Ä. */
    snprintf(state.leaderHandObjectName, sizeof(state.leaderHandObjectName),
             "%s", "\xc3\x84" "PPLE");
    memset(name, 0x55, sizeof(name));
    check(!M11_GameView_GetV1LeaderHandObjectName(&state, name, 2),
          "CSB buffer too small for first UTF-8 character returns empty");
    check(name[0] == '\0' && name[2] == 0x55,
          "CSB short UTF-8 output is terminated and bounded");
    check(M11_GameView_GetV1LeaderHandObjectName(&state, name, 3) &&
          strcmp(name, "\xc3\x84") == 0,
          "CSB exact-fit UTF-8 character is preserved");

    memset(name, 0, sizeof(name));
    state.sourceKind = M11_GAME_SOURCE_BUILTIN_CATALOG;
    state.leaderHandIconIndex = 77;
    check(M11_GameView_GetV1LeaderHandObjectIconIndex(&state) == 77,
          "DM1 cached leader-hand icon still surfaces");

    {
        CSB_V1_BootProfile profile;
        CSB_V1_DungeonData dungeon;
        unsigned char actions[3];
        unsigned char raw[128];
        unsigned short dagger =
            (unsigned short)((THING_TYPE_WEAPON << 10) | 0);
        unsigned short bow =
            (unsigned short)((THING_TYPE_WEAPON << 10) | 1);
        unsigned short arrow =
            (unsigned short)((THING_TYPE_WEAPON << 10) | 2);
        unsigned short ven_potion =
            (unsigned short)((THING_TYPE_POTION << 10) | 0);
        unsigned short chest =
            (unsigned short)((THING_TYPE_CONTAINER << 10) | 0);
        int sx = 0, sy = 0, sw = 0, sh = 0;
        int f0115_row = 0;
        int object_marker_x = 112;
        int object_marker_y = 117;
        int object_marker_pile1_x = 112;
        int object_marker_pile1_y = 117;
        int group_marker_x = 112;
        int group_marker_y = 144;
        int group_marker_count2_x = 112;
        int group_marker_count2_y = 144;
        int d3_object_marker_x = 0;
        int d3_object_marker_y = 0;
        int d3_group_marker_x = 0;
        int d3_group_marker_y = 0;
        int object_sprite_count = -1;
        int object_icon_count = -1;
        int object_marker_count = -1;
        int group_sprite_count = -1;
        int group_marker_count = -1;
        int projectile_sprite_count = -1;
        int projectile_material_count = -1;
        int projectile_marker_count = -1;
        int explosion_sprite_count = -1;
        int explosion_marker_count = -1;
        CSB_V1_ViewportConfig overlay_cfg;

        memset(&state, 0, sizeof(state));
        memset(&profile, 0, sizeof(profile));
        csb_v1_runtime_init(&profile.runtime, NULL);
        init_csb_dungeon(&dungeon, raw, sizeof(raw));
        write_u16(raw + 0, THING_ENDOFLIST);
        write_u16(raw + 2, 8u); /* ReDMCSB OBJECT.C F0033 dagger icon C032. */
        write_u16(raw + 4, THING_ENDOFLIST);
        write_u16(raw + 6, 25u); /* BOW: class 20, action set with SHOOT. */
        write_u16(raw + 8, THING_ENDOFLIST);
        write_u16(raw + 10, 27u); /* ARROW: class 10 bow ammunition. */
        write_u16(raw + 12, THING_ENDOFLIST);
        write_u16(raw + 14, (3u << 8) | 80u); /* VEN potion, power 80. */
        write_u16(raw + 16, THING_ENDOFLIST);
        write_u16(raw + 18, THING_ENDOFLIST); /* CONTAINER.Slot. */
        write_u16(raw + 20, 0u); /* Chest subtype 0; ObjectInfo idx 1. */
        write_u16(raw + 22, 0u);
        write_u16(raw + 24, THING_ENDOFLIST);
        write_u16(raw + 26, 1u); /* Empty waterskin: subtype 1, charge 0. */
        write_u16(raw + 28, THING_ENDOFLIST);
        dungeon.text_data_base = 60;
        dungeon.text_word_count = 1;
        write_u16(raw + 60, 31u); /* inscription glyphs A, A, terminator */

        profile.runtime.dungeon_handle = &dungeon;
        profile.runtime.dungeon_seed = 0x1234u;
        profile.runtime.party_state_valid = 1;
        profile.runtime.current_level = 0;
        profile.runtime.party_x = 0;
        profile.runtime.party_y = 0;
        profile.runtime.party_dir = 1;
        profile.runtime.party_state.ChampionCount = 1;
        profile.runtime.party_state.LeaderHandThing = THING_NONE;
        profile.runtime.party_state.Champions[0].CurrentHealth = 10;
        profile.runtime.party_state.Champions[0].CurrentStamina = 100;
        profile.runtime.party_state.Champions[0].MaximumStamina = 100;
        profile.runtime.party_state.Champions[0].CurrentMana = 10;
        profile.runtime.party_state.Champions[0].Statistics[CSB_V1_STAT_STR][CSB_V1_STAT_CUR] =
            40;
        profile.runtime.party_state.Champions[0].Statistics[CSB_V1_STAT_DEX][CSB_V1_STAT_CUR] =
            120;
        /* Model the decoded PC34 M564/C199 object-name row used at runtime.
         * The inspection path must not fall back to M11/DM1 item names. */
        profile.runtime.object_name_table_valid = 1;
        snprintf(profile.runtime.object_names[32],
                 sizeof(profile.runtime.object_names[32]), "%s", "DAGGER");

        {
            unsigned short group_thing =
                (unsigned short)((THING_TYPE_GROUP << 10) | 0);
            CSB_V1_RuntimeGroupOverlayInfo group_info;
            check(csb_v1_runtime_group_overlay_info(&dungeon,
                                                    group_thing,
                                                    &group_info) == 1,
                  "CSB runtime builds GROUP overlay info from thing records");
            check(group_info.creature_type == 6,
                  "CSB runtime GROUP overlay info carries creature type");
            check(group_info.direction == 0,
                  "CSB runtime GROUP overlay info carries direction");
            check(group_info.visible_count == 1,
                  "CSB runtime GROUP overlay info carries visible count");
            check(group_info.cells[0] == 0,
                  "CSB runtime GROUP overlay info carries packed cell");
            check(csb_v1_runtime_group_overlay_info(&dungeon,
                                                    dagger,
                                                    &group_info) == 0,
                  "CSB runtime rejects non-GROUP overlay info requests");
            check(csb_v1_runtime_group_overlay_info(NULL,
                                                    group_thing,
                                                    &group_info) == 0,
                  "CSB runtime rejects missing dungeon for GROUP overlay info");
        }
        check(csb_v1_runtime_next_thing(&dungeon, dagger) == THING_ENDOFLIST,
              "CSB runtime next-thing helper reads compact object records");
        check(csb_v1_runtime_thing_type_is_floor_object(THING_TYPE_WEAPON),
              "CSB runtime classifies weapons as floor objects for overlays");
        check(!csb_v1_runtime_thing_type_is_floor_object(THING_TYPE_GROUP),
              "CSB runtime keeps GROUP records out of floor-object overlays");
        {
            CSB_V1_RuntimeObjectOverlayInfo object_info;
            check(csb_v1_runtime_object_overlay_info(&profile.runtime,
                                                     dagger,
                                                     &object_info) == 1,
                  "CSB runtime builds object overlay info from object things");
            check(object_info.thing_type == THING_TYPE_WEAPON,
                  "CSB runtime object overlay info carries thing type");
            check(object_info.relative_cell == 3,
                  "CSB runtime object overlay info carries party-relative cell");
            check(object_info.subtype_index == 8,
                  "CSB runtime object overlay info carries object subtype");
            check(object_info.icon_index >= 0,
                  "CSB runtime object overlay info carries icon index");
            check(csb_v1_runtime_object_overlay_info(&profile.runtime,
                                                     ven_potion,
                                                     &object_info) == 1 &&
                  object_info.thing_type == THING_TYPE_POTION &&
                  object_info.subtype_index == 3,
                  "CSB runtime object overlay info decodes potion subtypes");
            check(csb_v1_runtime_object_overlay_info(&profile.runtime,
                                                     chest,
                                                     &object_info) == 1 &&
                  object_info.thing_type == THING_TYPE_CONTAINER &&
                  object_info.subtype_index == 0,
                  "CSB runtime object overlay info decodes container Type");
            check(csb_v1_runtime_object_overlay_info(&profile.runtime,
                                                     (unsigned short)((THING_TYPE_GROUP << 10) | 0),
                                                     &object_info) == 0,
                  "CSB runtime rejects non-object overlay info requests");
        }
        check(csb_v1_runtime_group_record_creature_type(raw + 96, 16) == 6,
              "CSB runtime decodes GROUP creature type for overlay sprite routing");
        check(csb_v1_runtime_group_record_creature_type(raw + 96, 4) == -1,
              "CSB runtime rejects short GROUP creature-type records");
        check(csb_v1_runtime_group_record_visible_count(raw + 96, 16) == 1,
              "CSB runtime decodes one-creature GROUP.Count for overlays");
        check(csb_v1_runtime_group_record_direction(raw + 96, 16) == 0,
              "CSB runtime decodes GROUP.Dir for overlay sprite routing");
        check(csb_v1_runtime_group_record_creature_cell(raw + 96, 16, 0) == 0,
              "CSB runtime decodes centered GROUP.Cells for overlays");
        check(csb_v1_runtime_object_subtype_index(&profile.runtime, dagger) == 8,
              "CSB runtime resolves weapon subtype for overlay sprite routing");
        check(csb_v1_runtime_object_subtype_index(&profile.runtime, bow) == 25,
              "CSB runtime resolves bow subtype for overlay sprite routing");
        check(csb_v1_runtime_object_subtype_index(&profile.runtime, ven_potion) == 3,
              "CSB runtime resolves potion subtype high byte for overlay sprite routing");
        {
            const unsigned short potion_word =
                (unsigned short)(raw[14] | ((unsigned short)raw[15] << 8));
            const short water = profile.runtime.party_state.Champions[0].Water;
            profile.runtime.party_state.LeaderHandThing = ven_potion;
            check(!csb_v1_runtime_consume_water_potion_from_leader_hand_pc34(
                      &profile.runtime, 0),
                  "CSB water-potion handler rejects non-water potion types");
            check(profile.runtime.party_state.LeaderHandThing == ven_potion &&
                      profile.runtime.party_state.Champions[0].Water == water &&
                      (unsigned short)(raw[14] |
                          ((unsigned short)raw[15] << 8)) == potion_word,
                  "rejected water-potion helper leaves hand, vitals, and record unchanged");
            profile.runtime.party_state.LeaderHandThing = THING_NONE;
        }
        {
            CSB_V1_RuntimeProfile saved_runtime = profile.runtime;
            unsigned short saved_potion_word =
                (unsigned short)(raw[14] | ((unsigned short)raw[15] << 8));
            CSB_V1_Champion *champion =
                &profile.runtime.party_state.Champions[0];
            int events_before;

            /* ReDMCSB PANEL.C F0349:1871-1910 source-locks potion effects;
             * each case must commit through CSB's own runtime owner. */
            profile.runtime.party_state.LeaderHandThing = ven_potion;
            profile.runtime.leader_index = 0;
            profile.runtime.csbwin_random_seed_valid = 1;
            profile.runtime.csbwin_random_seed = 0x12345678u;
            profile.runtime.party_state.ChampionCount = 1;
            champion->CurrentHealth = 10;
            champion->MaximumHealth = 100;
            champion->CurrentStamina = 10;
            champion->MaximumStamina = 100;
            champion->CurrentMana = 10;
            champion->MaximumMana = 100;
            profile.runtime.party_state.Champions[0].Load = 3;

            write_u16(raw + 14, (6u << 8) | 80u);
            champion->Statistics[CSB_V1_STAT_DEX][CSB_V1_STAT_CUR] = 120;
            check(csb_v1_runtime_consume_potion_from_leader_hand_pc34(
                      &profile.runtime, 0) == 1 &&
                  champion->Statistics[CSB_V1_STAT_DEX][CSB_V1_STAT_CUR] == 131,
                  "CSB ROS potion applies F0348 dexterity gain");
            check(raw[15] == 20u,
                  "CSB ROS potion becomes an empty flask");

            /* ReDMCSB PANEL.C F0348 uses strict >120 and >150 thresholds
             * for CSB's S1.2+ family, then caps the current value at 170.
             * Exercise both sides of each branch through the live mouth
             * consumer rather than testing a detached formula. */
            {
                static const uint16_t starts[] = {121u, 150u, 151u, 169u, 170u};
                static const uint16_t expected[] = {127u, 156u, 154u, 170u, 170u};
                char label[96];
                for (size_t boundary = 0;
                     boundary < sizeof(starts) / sizeof(starts[0]);
                     ++boundary) {
                    profile.runtime.party_state.LeaderHandThing = ven_potion;
                    profile.runtime.party_state.Champions[0].Load = 3;
                    write_u16(raw + 14, (6u << 8) | 80u);
                    champion->Statistics[CSB_V1_STAT_DEX][CSB_V1_STAT_CUR] =
                        starts[boundary];
                    (void)snprintf(label, sizeof(label),
                        "CSB F0348 source threshold/cap case %u",
                        (unsigned)starts[boundary]);
                    check(csb_v1_runtime_consume_potion_from_leader_hand_pc34(
                              &profile.runtime, 0) == 1 &&
                          champion->Statistics[CSB_V1_STAT_DEX]
                              [CSB_V1_STAT_CUR] == expected[boundary], label);
                }
            }

            profile.runtime.party_state.LeaderHandThing = ven_potion;
            profile.runtime.party_state.Champions[0].Load = 3;
            write_u16(raw + 14, (7u << 8) | 80u);
            champion->Statistics[CSB_V1_STAT_STR][CSB_V1_STAT_CUR] = 40;
            check(csb_v1_runtime_consume_potion_from_leader_hand_pc34(
                      &profile.runtime, 0) == 1 &&
                  champion->Statistics[CSB_V1_STAT_STR][CSB_V1_STAT_CUR] == 47,
                  "CSB KU potion applies F0348 strength gain");

            profile.runtime.party_state.LeaderHandThing = ven_potion;
            profile.runtime.party_state.Champions[0].Load = 3;
            write_u16(raw + 14, (8u << 8) | 80u);
            champion->Statistics[CSB_V1_STAT_WIS][CSB_V1_STAT_CUR] = 20;
            check(csb_v1_runtime_consume_potion_from_leader_hand_pc34(
                      &profile.runtime, 0) == 1 &&
                  champion->Statistics[CSB_V1_STAT_WIS][CSB_V1_STAT_CUR] == 31,
                  "CSB DANE potion applies F0348 wisdom gain");

            profile.runtime.party_state.LeaderHandThing = ven_potion;
            profile.runtime.party_state.Champions[0].Load = 3;
            write_u16(raw + 14, (9u << 8) | 80u);
            champion->Statistics[CSB_V1_STAT_VIT][CSB_V1_STAT_CUR] = 20;
            check(csb_v1_runtime_consume_potion_from_leader_hand_pc34(
                      &profile.runtime, 0) == 1 &&
                  champion->Statistics[CSB_V1_STAT_VIT][CSB_V1_STAT_CUR] == 31,
                  "CSB NETA potion applies F0348 vitality gain");

            profile.runtime.party_state.LeaderHandThing = ven_potion;
            profile.runtime.party_state.Champions[0].Load = 3;
            write_u16(raw + 14, (11u << 8) | 80u);
            champion->CurrentStamina = 10;
            check(csb_v1_runtime_consume_potion_from_leader_hand_pc34(
                      &profile.runtime, 0) == 1 &&
                  champion->CurrentStamina == 30,
                  "CSB MON potion restores stamina by F0349 counter");

            profile.runtime.party_state.LeaderHandThing = ven_potion;
            profile.runtime.party_state.Champions[0].Load = 3;
            write_u16(raw + 14, (12u << 8) | 80u);
            events_before = profile.runtime.timeline_queue.eventCount;
            check(csb_v1_runtime_consume_potion_from_leader_hand_pc34(
                      &profile.runtime, 0) == 1 &&
                  champion->ShieldStrength > 0 &&
                  profile.runtime.timeline_queue.eventCount == events_before + 1,
                  "CSB YA potion adds shield and source timer event");

            profile.runtime.party_state.LeaderHandThing = ven_potion;
            profile.runtime.party_state.Champions[0].Load = 3;
            write_u16(raw + 14, (13u << 8) | 80u);
            champion->CurrentMana = 10;
            check(csb_v1_runtime_consume_potion_from_leader_hand_pc34(
                      &profile.runtime, 0) == 1 &&
                  champion->CurrentMana == 24,
                  "CSB EE potion applies F0349 mana formula");

            profile.runtime.party_state.LeaderHandThing = ven_potion;
            profile.runtime.party_state.Champions[0].Load = 3;
            write_u16(raw + 14, (14u << 8) | 80u);
            champion->CurrentHealth = 10;
            champion->Wounds = 0;
            check(csb_v1_runtime_consume_potion_from_leader_hand_pc34(
                      &profile.runtime, 0) == 1 &&
                  champion->CurrentHealth == 30,
                  "CSB VI potion heals by F0349 counter");

            profile.runtime = saved_runtime;
            write_u16(raw + 14, saved_potion_word);
        }
        check(csb_v1_runtime_object_subtype_index(&profile.runtime, chest) == 0,
              "CSB runtime resolves chest subtype from CONTAINER.Type for overlays");
        check(csb_v1_runtime_object_subtype_index(&profile.runtime,
                                                  (unsigned short)((THING_TYPE_GROUP << 10) | 0)) == -1,
              "CSB runtime rejects non-object subtype requests");
        {
            const unsigned short floor_dagger =
                (unsigned short)(dagger | (3u << 14));
            unsigned short grabbed = THING_NONE;

            /* Party faces east, so view cell 2 maps to absolute cell 3 on
             * the front square.  This source-layout C04 chain owns both the
             * group and floor object; only the creature type changes between
             * the two F0264 cases. Authentic positive media admission remains
             * covered separately by the Atari runtime test. */
            profile.runtime.leader_index = 0;
            write_u16(raw + 80,
                      (unsigned short)((THING_TYPE_GROUP << 10) | 0));
            write_u16(raw + 96, floor_dagger);
            write_u16(raw + 0, THING_ENDOFLIST);
            /* On the party map C04 byte 5 is an ACTIVE_GROUP index, not the
             * packed cells. Use slot 2 deliberately: its 0xff effective
             * cells prove F0373 does not reinterpret the raw index 2. */
            raw[101] = 2u;
            profile.runtime.active_group_state[2].valid = 1;
            profile.runtime.active_group_state[2].group_thing =
                (unsigned short)((THING_TYPE_GROUP << 10) | 0);
            profile.runtime.active_group_state[2].map_index = 0;
            profile.runtime.active_group_state[2].map_x = 1;
            profile.runtime.active_group_state[2].map_y = 0;
            profile.runtime.active_group_state[2].cells = 0xffu;
            profile.runtime.active_group_state[2].directions = 0u;
            profile.runtime.active_group_state_count = 1u;
            raw[100] = 6u; /* Screamer: no G0243 levitation attribute. */
            check(!csb_v1_runtime_grab_floor_object_for_view_cell_pc34(
                      &profile.runtime, 2, &grabbed) &&
                      grabbed == THING_NONE &&
                      profile.runtime.party_state.LeaderHandThing == THING_NONE,
                  "CSB F0373 blocks a floor pickup under a non-levitating front-cell creature");

            raw[100] = 3u; /* Wizard Eye: G0243 MASK0x0020_LEVITATION. */
            check(csb_v1_runtime_grab_floor_object_for_view_cell_pc34(
                      &profile.runtime, 2, &grabbed) &&
                      grabbed == floor_dagger &&
                      profile.runtime.party_state.LeaderHandThing == floor_dagger,
                  "CSB F0373 permits the same real-chain pickup under a levitating creature");

            profile.runtime.party_state.LeaderHandThing = THING_NONE;
            memset(&profile.runtime.active_group_state[2], 0,
                   sizeof(profile.runtime.active_group_state[2]));
            profile.runtime.active_group_state_count = 0u;
            raw[101] = 0xffu;
            write_u16(raw + 80,
                      (unsigned short)((THING_TYPE_GROUP << 10) | 0));
            write_u16(raw + 96, THING_ENDOFLIST);
            write_u16(raw + 0, THING_ENDOFLIST);
            raw[100] = 6u;
        }
        {
            const unsigned short inscription =
                (unsigned short)((THING_TYPE_TEXTSTRING << 10) | 0);
            const unsigned short front_inscription =
                (unsigned short)(inscription | (3u << 14));
            char decoded_inscription[16];
            CSB_V1_VisibleInscriptionReceipt receipt;
            profile.runtime.variant_id = CSB_V1_VARIANT_ST20_EN;
            write_u16(raw + 30, 1u); /* Atari/F31: Visible bit 0, offset bits 3..15. */
            decoded_inscription[0] = '\0';
            check(csb_v1_runtime_decode_visible_inscription_text_pc34(
                      &profile.runtime, inscription, decoded_inscription,
                      sizeof(decoded_inscription)) &&
                      strcmp(decoded_inscription, "AA") == 0,
                  "CSB inscription decoder owns Atari/F31 TextString bitfields");
            raw[69] = 0x10u; /* Front wall with native Thing-list entry. */
            write_u16(raw + 80, front_inscription);
            write_u16(raw + 28, THING_ENDOFLIST);
            check(csb_v1_visible_front_inscription_receipt(
                      &profile.runtime, &receipt) && receipt.valid &&
                      receipt.front_wall_has_inscription &&
                      receipt.selected_text_thing == front_inscription &&
                      strcmp(receipt.source_text, "AA") == 0,
                  "CSB F0172 publishes selected native front C02 without DM1 state");
            write_u16(raw + 80,
                      (unsigned short)((THING_TYPE_GROUP << 10) | 0));
            raw[69] = (unsigned char)((1u << 5) | 0x10u);
            profile.runtime.variant_id = CSB_V1_VARIANT_AMIGA31_MULTI;
            write_u16(raw + 30, 1u); /* Native TEXTSTRING: Visible bit 0. */
            check(csb_v1_runtime_decode_visible_inscription_text_pc34(
                      &profile.runtime, inscription, decoded_inscription,
                      sizeof(decoded_inscription)) &&
                      strcmp(decoded_inscription, "AA") == 0,
                  "CSB inscription decoder uses normalized Amiga TextString bits");
            write_u16(raw + 30, 0u);
            check(!csb_v1_runtime_decode_visible_inscription_text_pc34(
                      &profile.runtime, inscription, decoded_inscription,
                      sizeof(decoded_inscription)),
                  "CSB invisible inscription fails closed without DM1 text fallback");
            profile.runtime.variant_id = CSB_V1_VARIANT_ST20_EN;
        }
        {
            const unsigned short empty_waterskin =
                (unsigned short)((THING_TYPE_JUNK << 10) | 0);
            const unsigned short waterskin_word =
                (unsigned short)(raw[26] | ((unsigned short)raw[27] << 8));
            const short water = profile.runtime.party_state.Champions[0].Water;
            profile.runtime.party_state.LeaderHandThing = empty_waterskin;
            check(!csb_v1_runtime_drink_waterskin_from_leader_hand_pc34(
                      &profile.runtime, 0),
                  "CSB F0349 rejects an empty waterskin before mutation");
            check(profile.runtime.party_state.LeaderHandThing == empty_waterskin &&
                      profile.runtime.party_state.Champions[0].Water == water &&
                      (unsigned short)(raw[26] |
                          ((unsigned short)raw[27] << 8)) == waterskin_word,
                  "empty-waterskin rejection preserves hand, water, and C09 record");
            profile.runtime.party_state.LeaderHandThing = THING_NONE;
        }
        check(csb_v1_viewport_runtime_square_allows_thing_overlay(&dungeon, 0, 1, 0),
              "CSB viewport permits corridor thing overlays");
        raw[69] = 0x10u;
        check(!csb_v1_viewport_runtime_square_allows_thing_overlay(&dungeon, 0, 1, 0),
              "CSB viewport blocks wall thing overlays");
        raw[69] = (unsigned char)((1u << 5) | 0x10u);
        profile.runtime.party_state.Champions[0].Statistics[CSB_V1_STAT_LUCK][CSB_V1_STAT_CUR] =
            80;
        profile.runtime.party_state.Champions[0].Statistics[CSB_V1_STAT_LUCK][CSB_V1_STAT_MAX] =
            100;
        profile.runtime.party_state.Champions[0].Skills[10] = 3;
        profile.runtime.party_state.Champions[0].Skills[4] = 8;
        profile.runtime.party_state.Champions[0].Cell = 0;
        profile.runtime.party_state.Champions[0].Slots[CSB_V1_SLOT_ACTION_HAND] =
            dagger;
        state.sourceKind = M11_GAME_SOURCE_CSB_BOOT;
        state.csbBootProfile = &profile;
        state.active = 1;
        state.inventoryPanelActive = 1;
        state.world.party.championCount = 1;
        state.world.party.activeChampionIndex = 0;
        state.world.party.champions[0].present = 1;
        state.world.party.champions[0].hp.current = 10;
        state.world.party.champions[0].hp.maximum = 10;
        state.world.party.champions[0].stamina.current = 100;
        state.world.party.champions[0].stamina.maximum = 100;
        state.world.party.champions[0].mana.current = 10;
        state.world.party.champions[0].mana.maximum = 10;
        state.world.party.champions[0].inventory[CHAMPION_SLOT_ACTION_HAND] =
            dagger;

        /* CSB must not fall through to M11's DM1 G0489 table. A missing
         * CSB runtime receipt therefore disables the action-menu route. */
        check(profile.runtime.action_set_table_valid == 1,
              "CSB runtime initializes its source-owned G0489 action sets");
        profile.runtime.action_set_table_valid = 0;
        check(!M11_GameView_SetActingChampion(&state, 0),
              "CSB action menu fails closed without its G0489 receipt");
        profile.runtime.action_set_table_valid = 1;
        check(M11_GameView_SetActingChampion(&state, 0),
              "CSB action menu resumes from its own G0489 receipt");
        M11_GameView_ClearActingChampion(&state);

        /* CSB shares ReDMCSB COMMAND.C G0447 C007..C015 with the PC34
         * dungeon view. A right-click on the status box owns the C007
         * inventory toggle; left C012 champion selection is a separate path. */
        state.inventoryPanelActive = 0;
        check(M11_GameView_HandlePointerButton(
                  &state, 10, 10, M11_DM1_MOUSE_MASK_RIGHT) ==
                  M11_GAME_INPUT_REDRAW && state.inventoryPanelActive == 1,
              "CSB right-click C007 route opens runtime-backed inventory");
        state.inventoryPanelActive = 1;

        /* F0347 chooses F0345 for every non-scroll, non-container
         * action hand. The Atari renderer consumes this state flag. */
        {
            static const unsigned short hands[] = {
                THING_NONE, (unsigned short)(THING_TYPE_WEAPON << 10),
                (unsigned short)(THING_TYPE_SCROLL << 10),
                (unsigned short)(THING_TYPE_CONTAINER << 10)
            };
            M11_GameViewState *saved_state = malloc(sizeof(state));
            CSB_V1_BootProfile *saved_profile = malloc(sizeof(profile));
            unsigned char saved_raw[sizeof(raw)];
            if (!saved_state || !saved_profile) {
                free(saved_state); free(saved_profile); return 1;
            }
            memcpy(saved_state, &state, sizeof(state));
            memcpy(saved_profile, &profile, sizeof(profile));
            memcpy(saved_raw, raw, sizeof(raw));
            for (int variant = 0; variant < 2; ++variant) {
                for (int i = 0; i < 4; ++i) {
                    memcpy(&state, saved_state, sizeof(state));
                    memcpy(&profile, saved_profile, sizeof(profile));
                    memcpy(raw, saved_raw, sizeof(raw));
                    profile.variant_id = profile.runtime.variant_id =
                        variant ? CSB_V1_VARIANT_ST21_EN : CSB_V1_VARIANT_ST20_EN;
                    state.inventoryPanelActive = 0;
                    state.dm1InventoryChampionOrdinal = 0;
                    state.v1FoodWaterPanelActive = 0;
                    profile.runtime.party_state.Champions[0]
                        .Slots[CSB_V1_SLOT_ACTION_HAND] = hands[i];
                    check(M11_GameView_HandleInput(&state,
                              M12_MENU_INPUT_CHAMPION_1_INVENTORY) ==
                              M11_GAME_INPUT_REDRAW && state.inventoryPanelActive,
                          "Atari C007 opens inventory");
                    check(state.v1FoodWaterPanelActive == (i < 2),
                          "Atari F0347 selects food only for ordinary action hands");
                }
            }
            memcpy(&state, saved_state, sizeof(state));
            memcpy(&profile, saved_profile, sizeof(profile));
            memcpy(raw, saved_raw, sizeof(raw));
            free(saved_state); free(saved_profile);
        }

        /* F0347 and F0353 choose the Amiga F0345 page as well. */
        {
            M11_GameViewState *saved_state = malloc(sizeof(state));
            CSB_V1_BootProfile *saved_profile = malloc(sizeof(profile));
            if (!saved_state || !saved_profile) {
                free(saved_state); free(saved_profile); return 1;
            }
            memcpy(saved_state, &state, sizeof(state));
            memcpy(saved_profile, &profile, sizeof(profile));
            for (int i = 0; i < 2; ++i) {
                memcpy(&state, saved_state, sizeof(state));
                memcpy(&profile, saved_profile, sizeof(profile));
                profile.variant_id = profile.runtime.variant_id =
                    i ? CSB_V1_VARIANT_AMIGA35_EN : CSB_V1_VARIANT_AMIGA31_MULTI;
                state.inventoryPanelActive = 0;
                state.dm1InventoryChampionOrdinal = 0;
                state.v1FoodWaterPanelActive = 0;
                profile.runtime.party_state.Champions[0]
                    .Slots[CSB_V1_SLOT_ACTION_HAND] = dagger;
                check(M11_GameView_HandleInput(&state,
                          M12_MENU_INPUT_CHAMPION_1_INVENTORY) ==
                          M11_GAME_INPUT_REDRAW && state.inventoryPanelActive,
                      "Amiga inventory opens");
                check(state.v1FoodWaterPanelActive,
                      "Amiga F0347 selects FOOD/WATER");
                state.v1EyePressActive = 1;
                state.v1FoodWaterPanelActive = 0;
                check(M11_GameView_HandlePointerButtonRelease(
                          &state, 20, 54, M11_DM1_MOUSE_MASK_LEFT) ==
                          M11_GAME_INPUT_REDRAW && state.v1FoodWaterPanelActive,
                      "Amiga F0353 restores FOOD/WATER");
            }
            memcpy(&state, saved_state, sizeof(state));
            memcpy(&profile, saved_profile, sizeof(profile));
            free(saved_state); free(saved_profile);
        }

        /* F0353 calls F0347 on eye release. The released panel must
         * return to FOOD/WATER unless the action hand owns another panel. */
        {
            M11_GameViewState *saved_state = malloc(sizeof(state));
            CSB_V1_BootProfile *saved_profile = malloc(sizeof(profile));
            if (!saved_state || !saved_profile) {
                free(saved_state); free(saved_profile); return 1;
            }
            memcpy(saved_state, &state, sizeof(state));
            memcpy(saved_profile, &profile, sizeof(profile));
            for (int variant = 0; variant < 2; ++variant) {
                for (int scroll = 0; scroll < 2; ++scroll) {
                    memcpy(&state, saved_state, sizeof(state));
                    memcpy(&profile, saved_profile, sizeof(profile));
                    profile.variant_id = profile.runtime.variant_id =
                        variant ? CSB_V1_VARIANT_ST21_EN : CSB_V1_VARIANT_ST20_EN;
                    profile.runtime.party_state.Champions[0]
                        .Slots[CSB_V1_SLOT_ACTION_HAND] =
                        scroll ? (unsigned short)(THING_TYPE_SCROLL << 10) : dagger;
                    state.world.party.champions[0].inventory[CHAMPION_SLOT_ACTION_HAND] =
                        profile.runtime.party_state.Champions[0].Slots[CSB_V1_SLOT_ACTION_HAND];
                    state.inventoryPanelActive = 1;
                    state.dm1InventoryChampionOrdinal = 1;
                    state.v1EyePressActive = 1;
                    state.v1ChampionStatsPanelActive = 1;
                    state.v1FoodWaterPanelActive = 0;
                    check(M11_GameView_HandlePointerButtonRelease(
                              &state, 20, 54, M11_DM1_MOUSE_MASK_LEFT) ==
                              M11_GAME_INPUT_REDRAW && !state.v1EyePressActive,
                          "Atari eye release restores the normal inventory");
                    check(state.v1FoodWaterPanelActive == !scroll,
                          "Atari F0353 restores F0345 only for ordinary action hands");
                    /* F0297/F0298 leave the panel as it is. */
                    (void)DM1_V1_M11Runtime_SetLeaderHandObjectPc34Compat(
                        &state, (unsigned short)(THING_TYPE_WEAPON << 10));
                    check(state.v1FoodWaterPanelActive == !scroll,
                          "Atari keeps its panel when the mouse takes an object");
                    DM1_V1_M11Runtime_ClearLeaderHandObjectPc34Compat(&state);
                    check(state.v1FoodWaterPanelActive == !scroll,
                          "Atari keeps its panel when the mouse lets go of it");
                }
            }
            memcpy(&state, saved_state, sizeof(state));
            memcpy(&profile, saved_profile, sizeof(profile));
            free(saved_state); free(saved_profile);
        }

        check(M11_GameView_GetObjectIconIndexForThing(&state, dagger) == 32,
              "CSB object icon accessor uses CSB runtime dungeon records without DM1 world.things");
        check(M11_GameView_GetV1InventorySlotIconIndex(
                  &state,
                  CHAMPION_SLOT_ACTION_HAND) == 32,
              "CSB inventory slot icon accessor uses CSB runtime records without DM1 world.things");
        check(M11_GameView_SetV1LeaderHandObject(&state, dagger),
              "CSB leader-hand set accepts runtime-owned object binding");
        check(M11_GameView_GetV1LeaderHandObjectIconIndex(&state) == 32,
              "CSB leader-hand icon resolves through CSB runtime object binding");
        memset(name, 0, sizeof(name));
        check(M11_GameView_GetV1LeaderHandObjectName(&state, name, sizeof(name)),
              "CSB leader-hand name resolves through CSB runtime object binding");
        check(strcmp(name, "DAGGER") == 0,
              "CSB leader-hand name comes from CSB runtime resolver");
        {
            char scroll_text[64];
            memset(scroll_text, 0x7f, sizeof(scroll_text));
            check(!DM1_V1_M11Runtime_DecodeInventoryActionHandScrollTextPc34Compat(
                      &state, scroll_text, (int)sizeof(scroll_text)) &&
                      scroll_text[0] == '\0',
                  "CSB Eye decoder rejects a non-C07 runtime Thing without DM1 fallback");
        }
        check(M11_GameView_HandlePointerButton(
                  &state,
                  12 + 8,
                  33 + 13 + 8,
                  M11_DM1_MOUSE_MASK_LEFT) == M11_GAME_INPUT_REDRAW,
              "CSB inventory eye click inspects leader-hand object through runtime name path");
        check(strstr(state.inspectTitle, "DAGGER") != NULL,
              "CSB eye inspect title uses runtime object name");
        check(state.v1ObjectDescriptionPanelActive == 1 &&
                  strcmp(state.v1ObjectDescriptionName, "DAGGER") == 0,
              "CSB object-description panel stores runtime object name");
        check(state.v1ObjectDescriptionSourceMaterialValid == 1 &&
                  state.v1ObjectDescriptionThing == dagger,
              "CSB eye panel retains the F0141-admitted runtime Thing receipt");
        (void)M11_GameView_DismissDialogOverlay(&state);
        (void)M11_GameView_HandlePointerButtonRelease(&state, 20, 54, M11_DM1_MOUSE_MASK_LEFT);
        /* PANEL.C F0342 uses the native potion Power and F0303 skill of
         * G0423, not the unrelated DM1 world.things / skill mirror. */
        {
            CSB_V1_Champion saved_champion = profile.runtime.party_state.Champions[0];
            CSB_V1_Champion *native = &profile.runtime.party_state.Champions[0];
            int i;
            for (i = 0; i < (int)(sizeof(native->Slots) / sizeof(native->Slots[0])); ++i)
                native->Slots[i] = THING_NONE;
            native->SkillExperienceValid = 1;
            native->SkillExperience[2] = 1000;
            native->SkillTemporaryExperience[2] = 0;
            profile.runtime.object_names[151][0] = 0;
            snprintf(profile.runtime.object_names[151],
                     sizeof(profile.runtime.object_names[151]), "%s", "VEN POTION");
            snprintf(profile.runtime.object_names[163],
                     sizeof(profile.runtime.object_names[163]), "%s", "WATER FLASK");
            check(M11_GameView_SetV1LeaderHandObject(&state, ven_potion),
                  "CSB potion eye admits native potion");
            check(M11_GameView_HandlePointerButton(&state, 20, 54,
                      M11_DM1_MOUSE_MASK_LEFT) == M11_GAME_INPUT_REDRAW &&
                  strcmp(state.v1ObjectDescriptionName, "a VEN POTION") == 0,
                  "CSB skilled priest sees native potion power symbol");
            (void)M11_GameView_DismissDialogOverlay(&state);
            (void)M11_GameView_HandlePointerButtonRelease(&state, 20, 54, M11_DM1_MOUSE_MASK_LEFT);
            native->SkillExperience[2] = 0;
            check(M11_GameView_HandlePointerButton(&state, 20, 54,
                      M11_DM1_MOUSE_MASK_LEFT) == M11_GAME_INPUT_REDRAW &&
                  strcmp(state.v1ObjectDescriptionName, "VEN POTION") == 0,
                  "CSB unskilled priest sees no power symbol");
            (void)M11_GameView_DismissDialogOverlay(&state);
            (void)M11_GameView_HandlePointerButtonRelease(&state, 20, 54, M11_DM1_MOUSE_MASK_LEFT);
            native->SkillExperience[2] = 1000;
            write_u16(raw + 14, (15u << 8) | 80u);
            check(M11_GameView_HandlePointerButton(&state, 20, 54,
                      M11_DM1_MOUSE_MASK_LEFT) == M11_GAME_INPUT_REDRAW &&
                  strcmp(state.v1ObjectDescriptionName, "WATER FLASK") == 0,
                  "CSB water flask never shows a power symbol");
            (void)M11_GameView_DismissDialogOverlay(&state);
            (void)M11_GameView_HandlePointerButtonRelease(&state, 20, 54, M11_DM1_MOUSE_MASK_LEFT);
            snprintf(profile.runtime.object_names[195],
                     sizeof(profile.runtime.object_names[195]), "%s", "EMPTY FLASK");
            write_u16(raw + 14, (20u << 8) | 160u);
            check(M11_GameView_HandlePointerButton(&state, 20, 54,
                      M11_DM1_MOUSE_MASK_LEFT) == M11_GAME_INPUT_REDRAW &&
                  strcmp(state.v1ObjectDescriptionName, "c EMPTY FLASK") == 0,
                  "CSB empty flask retains its previous power symbol");
            (void)M11_GameView_DismissDialogOverlay(&state);
            (void)M11_GameView_HandlePointerButtonRelease(&state, 20, 54, M11_DM1_MOUSE_MASK_LEFT);
            write_u16(raw + 14, (3u << 8) | 80u);
            profile.runtime.party_state.Champions[0] = saved_champion;
            check(M11_GameView_SetV1LeaderHandObject(&state, dagger),
                  "restore CSB leader-hand object after potion eye");
        }
        (void)M11_GameView_DismissDialogOverlay(&state);
        /* ReDMCSB COMMAND.C C116 opens champion 0's action list through
         * F0389; C114 then invokes its second row through F0391. Exercise
         * the real pointer route, not just the public action helper. */
        check(M11_GameView_HandlePointerButton(
                  &state, 234, 86, M11_DM1_MOUSE_MASK_LEFT) ==
                  M11_GAME_INPUT_REDRAW && state.actingChampionOrdinal == 1,
              "CSB C116 action-icon click opens champion action menu");
        check(M11_GameView_GetActingActionIndices(&state, actions),
              "CSB pointer-opened action menu resolves runtime action rows");
        check(actions[0] == 42 && actions[1] == 9 && actions[2] == 28,
              "CSB pointer-opened dagger menu retains THROW/STAB/SLASH rows");
        check(M11_GameView_HandlePointerButton(
                  &state, 234, 98, M11_DM1_MOUSE_MASK_LEFT) ==
                  M11_GAME_INPUT_REDRAW,
              "CSB C114 action-row click dispatches through runtime");
        check(profile.runtime.party_state.Champions[0].ActionIndex == 9,
              "CSB pointer-dispatched STAB writes runtime action index");
        check(state.actingChampionOrdinal == 0,
              "CSB pointer-dispatched action clears source action menu");
        state.actionDisabledTicks[0] = 0;
        state.world.party.champions[0].stamina.current = 100;
        profile.runtime.party_state.Champions[0].CurrentStamina = 100;
        write_u16(raw + 102, 80u);
        check(M11_GameView_SetActingChampion(&state, 0),
              "CSB action menu opens from runtime object action-set without DM1 world.things");
        check(M11_GameView_GetActingActionIndices(&state, actions),
              "CSB action rows resolve through runtime object action-set");
        check(actions[0] == 42 && actions[1] == 9 && actions[2] == 28,
              "CSB dagger exposes THROW/STAB/SLASH action rows");
        {
            unsigned char framebuffer[320 * 200];
            check(M11_GameView_GetViewportRect(&sx, &sy, &sw, &sh),
                  "CSB draw checks can resolve source viewport geometry");
            check(sx == 0 && sy == 33 && sw == 224 && sh == 136,
                  "CSB draw checks use the source 224x136 viewport at y=33");
            f0115_row = M11_GameView_GetF0115C2500C2900Row(1, 0);
            check(f0115_row >= 0 &&
                      M11_GameView_GetC2500ObjectRawZonePoint(
                          f0115_row,
                          3,
                          &object_marker_x,
                          &object_marker_y),
                  "CSB draw checks resolve front-square object marker through C2500");
            object_marker_pile1_x = object_marker_x;
            object_marker_pile1_y = object_marker_y;
            add_object_pile_shift(0, 3, 0,
                                  &object_marker_x,
                                  &object_marker_y);
            add_object_pile_shift(0, 3, 1,
                                  &object_marker_pile1_x,
                                  &object_marker_pile1_y);
            object_marker_y += sy;
            object_marker_pile1_y += sy;
            check(M11_GameView_GetC3200CreatureZonePoint(
                      0,
                      0,
                      1,
                      0,
                      &group_marker_x,
                      &group_marker_y),
                  "CSB draw checks resolve front-square group marker through C3200");
            group_marker_y += sy;
            check(M11_GameView_GetC3200CreatureZonePoint(
                      0,
                      0,
                      2,
                      2,
                      &group_marker_count2_x,
                      &group_marker_count2_y),
                  "CSB draw checks resolve non-sequential second front-square group marker through C3200");
            group_marker_count2_y += sy;
            f0115_row = M11_GameView_GetF0115C2500C2900Row(3, 2);
            check(f0115_row >= 0 &&
                      M11_GameView_GetC2500ObjectRawZonePoint(
                          f0115_row,
                          3,
                          &d3_object_marker_x,
                          &d3_object_marker_y),
                  "CSB draw checks resolve D3R2 object marker through C2500");
            add_object_pile_shift(2, 3, 0,
                                  &d3_object_marker_x,
                                  &d3_object_marker_y);
            d3_object_marker_y += sy;
            check(M11_GameView_GetC3200CreatureSideZonePoint(
                      0,
                      2,
                      1,
                      1,
                      0,
                      &d3_group_marker_x,
                      &d3_group_marker_y),
                  "CSB draw checks resolve D3R2 group marker through C3200");
            d3_group_marker_y += sy;
            write_u16(raw + 96, dagger);
            raw[69] = 0x10u; /* wall with thing-list-present: overlays must stay hidden. */
            memset(framebuffer, 0, sizeof(framebuffer));
            draw_csb_runtime_overlay_frame(&profile, framebuffer,
                                           &overlay_cfg);
            check(capture_csb_runtime_overlay_draw_stats(
                      &overlay_cfg,
                      &object_sprite_count,
                      &object_icon_count,
                      &object_marker_count,
                      &group_sprite_count,
                      &group_marker_count,
                      &projectile_sprite_count,
                      &projectile_material_count,
                      &projectile_marker_count,
                      &explosion_sprite_count,
                      &explosion_marker_count),
                  "CSB runtime overlay draw exposes runtime overlay draw stats");
            check(object_sprite_count == 0 && object_icon_count == 0 &&
                      object_marker_count == 0 && group_sprite_count == 0 &&
                      group_marker_count == 0 &&
                      projectile_sprite_count == 0 &&
                      projectile_material_count == 0 &&
                      projectile_marker_count == 0 &&
                      explosion_sprite_count == 0 &&
                      explosion_marker_count == 0,
                  "CSB runtime overlay draw stats stay empty for blocking wall square");
            check(framebuffer[group_marker_y * 320 + group_marker_x] != 0x0D,
                  "CSB runtime overlay draw hides runtime groups on blocking wall squares");
            check(framebuffer[object_marker_y * 320 + object_marker_x] == 0,
                  "CSB runtime overlay draw hides runtime floor objects on blocking wall squares");
            raw[69] = (unsigned char)((1u << 5) | 0x10u);
            memset(framebuffer, 0, sizeof(framebuffer));
            draw_csb_runtime_overlay_frame(&profile, framebuffer,
                                           &overlay_cfg);
            check(capture_csb_runtime_overlay_draw_stats(
                      &overlay_cfg,
                      &object_sprite_count,
                      &object_icon_count,
                      &object_marker_count,
                      &group_sprite_count,
                      &group_marker_count,
                      &projectile_sprite_count,
                      &projectile_material_count,
                      &projectile_marker_count,
                      &explosion_sprite_count,
                      &explosion_marker_count),
                  "CSB runtime overlay draw exposes fail-closed overlay draw stats");
            check(object_sprite_count == 0 && object_icon_count == 0 &&
                      object_marker_count == 0 && group_sprite_count == 0 &&
                      group_marker_count == 0 &&
                      projectile_sprite_count == 0 &&
                      projectile_material_count == 0 &&
                      projectile_marker_count == 0 &&
                      explosion_sprite_count == 0 &&
                      explosion_marker_count == 0,
                  "CSB runtime overlay draw remains blank without source-owned object and creature rasters");
            check(framebuffer[group_marker_y * 320 + group_marker_x] == 0,
                  "CSB runtime overlay draw does not invent a group marker without a creature raster");
            check(framebuffer[object_marker_y * 320 + object_marker_x] == 0,
                  "CSB runtime overlay draw does not invent a floor-object marker without a raster");
            write_u16(raw + 0, bow);
            memset(framebuffer, 0, sizeof(framebuffer));
            draw_csb_runtime_overlay_frame(&profile, framebuffer,
                                           &overlay_cfg);
            check(capture_csb_runtime_overlay_draw_stats(
                      &overlay_cfg,
                      &object_sprite_count,
                      &object_icon_count,
                      &object_marker_count,
                      &group_sprite_count,
                      &group_marker_count,
                      &projectile_sprite_count,
                      &projectile_material_count,
                      &projectile_marker_count,
                      &explosion_sprite_count,
                      &explosion_marker_count),
                  "CSB runtime overlay draw exposes multi-object runtime overlay draw stats");
            check(object_sprite_count == 0 && object_icon_count == 0 &&
                      object_marker_count == 0 && group_sprite_count == 0 &&
                      group_marker_count == 0,
                  "CSB runtime overlay draw keeps multi-object data blank without source rasters");
            check(framebuffer[object_marker_pile1_y * 320 +
                              object_marker_pile1_x] == 0,
                  "CSB runtime overlay draw leaves the shifted object position unchanged without a source raster");
            raw[101] = 0x08u; /* creature 0 cell 0, creature 1 cell 2. */
            write_u16(raw + 110, (1u << 5));
            memset(framebuffer, 0, sizeof(framebuffer));
            draw_csb_runtime_overlay_frame(&profile, framebuffer,
                                           &overlay_cfg);
            check(capture_csb_runtime_overlay_draw_stats(
                      &overlay_cfg,
                      &object_sprite_count,
                      &object_icon_count,
                      &object_marker_count,
                      &group_sprite_count,
                      &group_marker_count,
                      &projectile_sprite_count,
                      &projectile_material_count,
                      &projectile_marker_count,
                      &explosion_sprite_count,
                      &explosion_marker_count),
                  "CSB runtime overlay draw exposes multi-creature runtime group overlay stats");
            check(group_sprite_count == 0 && group_marker_count == 0,
                  "CSB runtime overlay draw keeps a two-creature group blank without source rasters");
            check(framebuffer[group_marker_count2_y * 320 +
                              group_marker_count2_x] == 0,
                  "CSB runtime overlay draw leaves the second creature position unchanged without a source raster");
            raw[101] = 0xFFu;
            write_u16(raw + 110, 0u);
            write_u16(raw + 0, THING_ENDOFLIST);
            raw[69] = (unsigned char)(1u << 5);
            raw[77] = (unsigned char)((1u << 5) | 0x10u);
            write_u16(raw + 80, (unsigned short)((THING_TYPE_GROUP << 10) | 0));
            write_u16(raw + 82, THING_ENDOFLIST);
            write_u16(raw + 96, bow);
            memset(framebuffer, 0, sizeof(framebuffer));
            draw_csb_runtime_overlay_frame(&profile, framebuffer,
                                           &overlay_cfg);
            check(capture_csb_runtime_overlay_draw_stats(
                      &overlay_cfg,
                      &object_sprite_count,
                      &object_icon_count,
                      &object_marker_count,
                      &group_sprite_count,
                      &group_marker_count,
                      &projectile_sprite_count,
                      &projectile_material_count,
                      &projectile_marker_count,
                      &explosion_sprite_count,
                      &explosion_marker_count),
                  "CSB runtime overlay draw exposes D3R2 runtime overlay draw stats");
            check(object_sprite_count == 0 && object_icon_count == 0 &&
                      object_marker_count == 0 && group_sprite_count == 0 &&
                      group_marker_count == 0,
                  "CSB runtime overlay draw keeps D3R2 group/object data blank without source rasters");
            check(framebuffer[d3_group_marker_y * 320 + d3_group_marker_x] ==
                      0,
                  "CSB runtime overlay draw leaves D3R2 creature geometry blank without a source raster");
            check(framebuffer[d3_object_marker_y * 320 + d3_object_marker_x] ==
                      0,
                  "CSB runtime overlay draw leaves D3R2 object geometry blank without a source raster");
            raw[69] = (unsigned char)((1u << 5) | 0x10u);
            raw[77] = (unsigned char)(1u << 5);
            write_u16(raw + 80, (unsigned short)((THING_TYPE_GROUP << 10) | 0));
            write_u16(raw + 82, THING_ENDOFLIST);
            write_u16(raw + 96, dagger);
        }
        check(M11_GameView_TriggerActionRow(&state, 0) == 1,
              "CSB dagger THROW action dispatches through CSB runtime without DM1 world.things");
        check(state.world.party.champions[0].inventory[CHAMPION_SLOT_ACTION_HAND] ==
                  THING_NONE,
              "CSB THROW clears M11 action-hand mirror");
        check(profile.runtime.party_state.Champions[0].Slots[CSB_V1_SLOT_ACTION_HAND] ==
                  THING_NONE,
              "CSB THROW clears runtime action-hand slot");
        check(profile.runtime.projectiles.count == 1,
              "CSB THROW allocates one runtime projectile");
        check(profile.runtime.projectiles.entries[0].reserved1 == dagger,
              "CSB THROW projectile preserves thrown thing identity");
        check(profile.runtime.projectiles.entries[0].ownerKind ==
                  PROJECTILE_OWNER_CHAMPION,
              "CSB THROW projectile is champion-owned");
        check(profile.runtime.projectiles.entries[0].kineticEnergy != 64,
              "CSB THROW uses source-style strength/weight kinetic energy instead of fixed bridge value");
        check(profile.runtime.projectiles.entries[0].attack >= 40 &&
                  profile.runtime.projectiles.entries[0].attack <= 200,
              "CSB THROW attack is source-bounded");
        check(profile.runtime.projectiles.entries[0].stepEnergy >= 5,
              "CSB THROW step energy is source-bounded");
        check(profile.runtime.timeline_queue.eventCount > 0,
              "CSB THROW schedules first projectile movement event");
        check(csb_timeline_contains_event_type(
                  &profile.runtime,
                  DM1_EVENT_MOVE_PROJECTILE_IGNORE_IMPACTS),
              "CSB F0407 THROW publishes owned C48, not launcher C49");
        state.actionDisabledTicks[0] = 0;
        state.world.party.champions[0].inventory[CHAMPION_SLOT_ACTION_HAND] =
            dagger;
        state.world.party.champions[0].stamina.current = 100;
        profile.runtime.party_state.Champions[0].Slots[CSB_V1_SLOT_ACTION_HAND] =
            dagger;
        profile.runtime.party_state.Champions[0].CurrentStamina = 100;
        profile.runtime.party_state.Champions[0]
            .Statistics[CSB_V1_STAT_STR][CSB_V1_STAT_CUR] = 140;
        /* ReDMCSB DUNGEON.C F0145 reads party-map creature cells from the
         * active group, not directly from C04. Model the live group and fix
         * the source G0349 seed so this single STAB has a deterministic hit. */
        profile.runtime.active_group_state[0].valid = 1;
        profile.runtime.active_group_state[0].group_thing =
            (unsigned short)((THING_TYPE_GROUP << 10) | 0);
        profile.runtime.active_group_state[0].map_index = 0;
        profile.runtime.active_group_state[0].map_x = 1;
        profile.runtime.active_group_state[0].map_y = 0;
        profile.runtime.active_group_state[0].cells = 0xFFu;
        profile.runtime.active_group_state[0].directions = 0u;
        profile.runtime.csbwin_random_seed = 0x12345678u;
        check(M11_GameView_SetActingChampion(&state, 0),
              "CSB action menu reopens for melee action without DM1 world.things");
        check(M11_GameView_TriggerActionRow(&state, 1) == 1,
              "CSB dagger STAB action records through CSB runtime without DM1 attack tick");
        check(profile.runtime.party_state.Champions[0].ActionIndex == actions[1],
              "CSB STAB stores selected action index on runtime champion");
        check(state.world.party.champions[0].inventory[CHAMPION_SLOT_ACTION_HAND] ==
                  dagger,
              "CSB STAB keeps action-hand object in M11 mirror");
        check(profile.runtime.party_state.Champions[0].Slots[CSB_V1_SLOT_ACTION_HAND] ==
                  dagger,
              "CSB STAB keeps action-hand object in runtime slot");
        check(profile.runtime.projectiles.count == 1,
              "CSB STAB does not allocate a projectile");
        check((int)(raw[102] | (raw[103] << 8)) < 80,
              "CSB STAB applies F0402/F0231 damage to runtime C04 group HP");
        check(profile.runtime.party_state.Champions[0].CurrentStamina < 100,
              "CSB STAB writes M11 stamina cost back to runtime");
        state.actionDisabledTicks[0] = 0;
        raw[69] = (unsigned char)((4u << 5) | 0x10u | 4u);
        write_u16(raw + 80, (unsigned short)((THING_TYPE_DOOR << 10) | 0));
        write_u16(raw + 2, 2u); /* Weapon type 2: action set 5 => SWING. */
        state.world.party.champions[0].inventory[CHAMPION_SLOT_ACTION_HAND] =
            dagger;
        state.world.party.champions[0].stamina.current = 100;
        profile.runtime.party_state.Champions[0].Slots[CSB_V1_SLOT_ACTION_HAND] =
            dagger;
        profile.runtime.party_state.Champions[0].CurrentStamina = 100;
        check(M11_GameView_SetActingChampion(&state, 0),
              "CSB door-hit action menu opens from runtime action set");
        check(M11_GameView_GetActingActionIndices(&state, actions),
              "CSB door-hit action rows resolve through runtime");
        check(actions[0] == DM1_ACTION_SWING,
              "CSB weapon exposes SWING door-hit action row");
        {
            int event_count_before = profile.runtime.timeline_queue.eventCount;
            check(M11_GameView_TriggerActionRow(&state, 0) == 1,
                  "CSB SWING closed-door action dispatches through CSB runtime");
            check((raw[69] & 0x07u) == 4u,
                  "CSB SWING leaves closed door unchanged before C02 event");
            {
                int door_events = 0;
                int i;
                /* F0325/F0330 may also schedule C11 in the same action.
                 * Count the C02 owner, not the entire native timeline. */
                for (i = 0; i < profile.runtime.timeline_queue.eventCount; ++i) {
                    unsigned short event_index =
                        profile.runtime.timeline_queue.timeline[i];
                    if (profile.runtime.timeline_queue.events[event_index].type ==
                            DM1_EVENT_DOOR_DESTRUCTION &&
                        profile.runtime.timeline_queue.events[event_index].b_mapX == 1 &&
                        profile.runtime.timeline_queue.events[event_index].b_mapY == 0)
                        ++door_events;
                }
                check(door_events == 1 && profile.runtime.timeline_queue.eventCount >
                          event_count_before,
                      "CSB SWING schedules one C02 door destruction event on the closed door square");
            }
        }
        state.actionDisabledTicks[0] = 0;
        state.world.party.champions[0].mana.current = 20;
        profile.runtime.party_state.Champions[0].CurrentMana = 20;
        check(M11_GameView_TriggerNonMeleeActionByIndex(
                  &state,
                  0,
                  DM1_ACTION_FIREBALL) == 1,
              "CSB FIREBALL action spawns through CSB runtime without DM1 projectile list");
        check(profile.runtime.projectiles.count == 2,
              "CSB FIREBALL allocates one additional runtime projectile");
        check(profile.runtime.projectiles.entries[1].projectileCategory ==
                  PROJECTILE_CATEGORY_MAGICAL,
              "CSB FIREBALL projectile is magical");
        check(profile.runtime.projectiles.entries[1].projectileSubtype ==
                  PROJECTILE_SUBTYPE_FIREBALL,
              "CSB FIREBALL projectile keeps source subtype");
        check(profile.runtime.party_state.Champions[0].ActionIndex ==
                  DM1_ACTION_FIREBALL,
              "CSB FIREBALL stores selected action index on runtime champion");
        check(profile.runtime.party_state.Champions[0].CurrentMana < 20,
              "CSB FIREBALL writes mana cost back to runtime");
        check(state.world.projectiles.count == 0,
              "CSB FIREBALL does not allocate into DM1 M11 projectile list");
        check(csb_timeline_contains_event_type(
                  &profile.runtime,
                  DM1_EVENT_MOVE_PROJECTILE_IGNORE_IMPACTS),
              "CSB F0407 projectile spells retain their owned C48 receipt");
        state.actionDisabledTicks[0] = 0;
        state.world.party.champions[0].inventory[CHAMPION_SLOT_ACTION_HAND] =
            bow;
        state.world.party.champions[0].inventory[CHAMPION_SLOT_HAND_LEFT] =
            arrow;
        state.world.party.champions[0].inventory[CHAMPION_SLOT_BACKPACK_3] =
            arrow;
        profile.runtime.party_state.Champions[0].Slots[CSB_V1_SLOT_ACTION_HAND] =
            bow;
        profile.runtime.party_state.Champions[0].Slots[CSB_V1_SLOT_READY_HAND] =
            arrow;
        profile.runtime.party_state.Champions[0].Slots[12] =
            arrow;
        profile.runtime.party_state.Champions[0].CurrentStamina = 100;
        check(M11_GameView_SetActingChampion(&state, 0),
              "CSB bow action menu opens from runtime action set");
        check(M11_GameView_GetActingActionIndices(&state, actions),
              "CSB bow action rows resolve through runtime");
        if (!(actions[0] == 32 && actions[1] == 255 && actions[2] == 255)) {
            fprintf(stderr,
                    "CSB bow actions: %u,%u,%u\n",
                    (unsigned)actions[0],
                    (unsigned)actions[1],
                    (unsigned)actions[2]);
        }
        check(actions[0] == 32 && actions[1] == 255 && actions[2] == 255,
              "CSB bow exposes source-locked SHOOT action row");
        check(M11_GameView_TriggerActionRow(&state, 0) == 1,
              "CSB SHOOT action dispatches through CSB runtime without DM1 world.things");
        check(profile.runtime.projectiles.count == 3,
              "CSB SHOOT allocates one additional runtime projectile");
        check(profile.runtime.projectiles.entries[2].projectileCategory ==
                  PROJECTILE_CATEGORY_KINETIC,
              "CSB SHOOT projectile is kinetic");
        check(profile.runtime.projectiles.entries[2].reserved1 == arrow,
              "CSB SHOOT projectile preserves ammunition thing identity");
        check(profile.runtime.party_state.Champions[0].ActionIndex ==
                  DM1_ACTION_SHOOT,
              "CSB SHOOT stores selected action index on runtime champion");
        check(state.world.party.champions[0].inventory[CHAMPION_SLOT_HAND_LEFT] ==
                  THING_NONE,
              "CSB SHOOT clears M11 ready-hand mirror");
        check(profile.runtime.party_state.Champions[0].Slots[CSB_V1_SLOT_READY_HAND] ==
                  THING_NONE,
              "CSB SHOOT clears runtime ready-hand slot");
        check(state.world.projectiles.count == 0,
              "CSB SHOOT does not allocate into DM1 M11 projectile list");
        check(csb_timeline_contains_event_type(
                  &profile.runtime,
                  DM1_EVENT_MOVE_PROJECTILE_IGNORE_IMPACTS),
              "CSB F0407 SHOOT retains C48 until its first GAMELOOP tick");
        check(state.pendingShootReadyHandRefill[0] == 1u,
              "CSB SHOOT arms delayed ready-hand refill");
        {
            int tick;
            /* Preserve this shared fixture for subsequent independent action
             * assertions after driving the real source clock. */
            M11_GameViewState *saved_state = malloc(sizeof(state));
            CSB_V1_BootProfile *saved_profile = malloc(sizeof(profile));
            CSB_V1_DungeonData saved_dungeon = dungeon;
            unsigned char saved_raw[sizeof(raw)];
            if (!saved_state || !saved_profile) {
                free(saved_state);
                free(saved_profile);
                return 1;
            }
            memcpy(saved_state, &state, sizeof(state));
            memcpy(saved_profile, &profile, sizeof(profile));
            memcpy(saved_raw, raw, sizeof(raw));
            /* GAMELOOP.C advances G0313 independently of input. The CSB
             * idle tick owns native C11 dispatch and the refill. */
            for (tick = 0;
                 tick < 64 && state.actionDisabledTicks[0] > 0;
                 ++tick) {
                (void)M11_GameView_AdvanceIdleTick(&state);
            }
            check(state.actionDisabledTicks[0] == 0,
                  "CSB source ticks age SHOOT action cooldown");
            check(profile.runtime.party_state.Champions[0].Slots[12] ==
                      THING_NONE,
                  "CSB SHOOT refill clears source C12 quiver slot");
            check(profile.runtime.party_state.Champions[0].Slots[CSB_V1_SLOT_READY_HAND] ==
                      arrow,
                  "CSB SHOOT refill moves compatible ammunition to runtime ready hand");
            check(state.world.party.champions[0].inventory[CHAMPION_SLOT_HAND_LEFT] ==
                      arrow,
                  "CSB SHOOT refill mirrors ammunition to M11 ready hand");
            check(state.pendingShootReadyHandRefill[0] == 0u,
                  "CSB SHOOT refill clears pending flag after cooldown");
            /* The rest of this test uses the pre-tick projectile fixture. */
            memcpy(&state, saved_state, sizeof(state));
            memcpy(&profile, saved_profile, sizeof(profile));
            dungeon = saved_dungeon;
            memcpy(raw, saved_raw, sizeof(raw));
            free(saved_state);
            free(saved_profile);
        }
        state.actionDisabledTicks[0] = 0;
        state.world.party.champions[0].inventory[CHAMPION_SLOT_ACTION_HAND] =
            ven_potion;
        state.world.party.champions[0].stamina.current = 100;
        profile.runtime.party_state.Champions[0].Slots[CSB_V1_SLOT_ACTION_HAND] =
            ven_potion;
        profile.runtime.party_state.Champions[0].CurrentStamina = 100;
        check(M11_GameView_SetActingChampion(&state, 0),
              "CSB Ven potion action menu opens from runtime action set");
        check(M11_GameView_GetActingActionIndices(&state, actions),
              "CSB Ven potion action rows resolve through runtime");
        check(actions[0] == 42 && actions[1] == 255 && actions[2] == 255,
              "CSB Ven potion exposes source-locked THROW action row");
        check(M11_GameView_TriggerActionRow(&state, 0) == 1,
              "CSB Ven potion THROW dispatches through CSB runtime");
        check(profile.runtime.projectiles.count == 4,
              "CSB Ven potion THROW allocates one additional runtime projectile");
        check(profile.runtime.projectiles.entries[3].projectileSubtype ==
                  PROJECTILE_SUBTYPE_POISON_CLOUD,
              "CSB Ven potion THROW creates poison-cloud projectile subtype");
        check(profile.runtime.projectiles.entries[3].associatedPotionPower == 80,
              "CSB Ven potion THROW preserves potion power for impact");
        check(profile.runtime.projectiles.entries[3].reserved1 == ven_potion,
              "CSB Ven potion THROW preserves potion thing identity");
        check(state.world.projectiles.count == 0,
              "CSB Ven potion THROW does not allocate into DM1 M11 projectile list");

        /* C509 is the source HEAD slot, raw C02 in M516.Champion.Slots[].
         * Exercise M11's inverse map through a real inventory pickup: the
         * former simplified belt/pack mapping had no inverse for HEAD and
         * rejected this click before the GAMEBLOCK write. */
        M11_GameView_ClearV1LeaderHandObject(&state);
        state.world.party.champions[0].inventory[CHAMPION_SLOT_HEAD] = chest;
        profile.runtime.party_state.Champions[0].Slots[CSB_V1_SLOT_HEAD] = chest;
        check(M11_GameView_GetV1InventorySourceSlotBoxZone(
                  10, &sx, &sy, &sw, &sh),
              "C509 head slot zone is available for CSB inventory click");
        check(M11_GameView_HandlePointerButton(
                  &state,
                  sx + sw / 2,
                  33 + sy + sh / 2,
                  M11_DM1_MOUSE_MASK_LEFT) == M11_GAME_INPUT_REDRAW,
              "CSB C509 head-slot click picks the source object into leader hand");
        check(state.world.party.champions[0].inventory[CHAMPION_SLOT_HEAD] ==
                  THING_NONE &&
                  profile.runtime.party_state.Champions[0]
                      .Slots[CSB_V1_SLOT_HEAD] == THING_NONE,
              "CSB C509 writes raw C02 head slot rather than a belt/pack slot");
        M11_GameView_ClearV1LeaderHandObject(&state);
        state.world.party.champions[0].inventory[CHAMPION_SLOT_ACTION_HAND] =
            chest;
        profile.runtime.party_state.Champions[0].Slots[CSB_V1_SLOT_ACTION_HAND] =
            chest;
        write_u16(raw + 12, THING_ENDOFLIST);
        write_u16(raw + 18, ven_potion);
        check(M11_GameView_GetV1InventorySlotIconIndex(
                  &state,
                  CHAMPION_SLOT_ACTION_HAND) == 145,
              "CSB F0291 shows a chest in the action hand open, from CONTAINER.Type, not Slot");
        check(M11_GameView_GetV1InventorySourceSlotBoxZone(
                  9, &sx, &sy, &sw, &sh),
              "C508 action-hand slot zone is available for CSB inventory click");
        check(M11_GameView_HandlePointerButton(
                  &state,
                  sx + sw / 2,
                  33 + sy + sh / 2,
                  M11_DM1_MOUSE_MASK_LEFT) == M11_GAME_INPUT_REDRAW,
              "CSB action-hand slot click picks container into leader hand");
        check(state.world.party.champions[0].inventory[CHAMPION_SLOT_ACTION_HAND] ==
                  THING_NONE,
              "CSB action-hand M11 mirror is empty after pickup");
        check(profile.runtime.party_state.Champions[0].Slots[CSB_V1_SLOT_ACTION_HAND] ==
                  THING_NONE,
              "CSB runtime action-hand slot is empty after pickup");
        check(M11_GameView_GetV1LeaderHandThing(&state) == chest,
              "CSB leader hand holds picked-up container");
        check(profile.runtime.party_state.LeaderHandThing == chest,
              "CSB runtime leader hand holds picked-up container");
        check(M11_GameView_HandlePointerButton(
                  &state,
                  sx + sw / 2,
                  33 + sy + sh / 2,
                  M11_DM1_MOUSE_MASK_LEFT) == M11_GAME_INPUT_REDRAW,
              "CSB action-hand slot click places container from leader hand");
        check(state.world.party.champions[0].inventory[CHAMPION_SLOT_ACTION_HAND] ==
                  chest,
              "CSB action-hand M11 mirror stores placed container");
        check(profile.runtime.party_state.Champions[0].Slots[CSB_V1_SLOT_ACTION_HAND] ==
                  chest,
              "CSB runtime action-hand slot stores placed container");
        check(M11_GameView_GetV1LeaderHandThing(&state) == THING_NONE,
              "CSB leader hand is empty after placing container");
        check(profile.runtime.party_state.LeaderHandThing == THING_NONE,
              "CSB runtime leader hand is empty after placing container");
        check(M11_GameView_OpenV1ActionHandChest(&state),
              "CSB action-hand chest opens from runtime container record");
        check(M11_GameView_GetV1OpenChestThing(&state) == chest,
              "CSB open chest state preserves raw container thing");
        {
            M11_GameViewState *saved = malloc(sizeof(state));
            CSB_V1_BootProfile *saved_profile = malloc(sizeof(profile));
            unsigned char saved_raw[sizeof(raw)];
            if (!saved || !saved_profile) { free(saved); free(saved_profile); return 1; }
            memcpy(saved, &state, sizeof(state));
            memcpy(saved_profile, &profile, sizeof(profile));
            memcpy(saved_raw, raw, sizeof(raw));
            profile.variant_id = CSB_V1_VARIANT_AMIGA35_EN;
            profile.runtime.variant_id = CSB_V1_VARIANT_AMIGA35_EN;
            state.inventoryPanelActive = 0;
            state.dm1InventoryChampionOrdinal = 0;
            state.v1OpenChestThing = THING_NONE;
            check(M11_GameView_HandleInput(&state, M12_MENU_INPUT_CHAMPION_1_INVENTORY) ==
                      M11_GAME_INPUT_REDRAW && state.inventoryPanelActive,
                  "Amiga inventory opens");
            check(M11_GameView_GetV1OpenChestThing(&state) == chest,
                  "F0347 opens the action-hand chest on Amiga inventory entry");
            memcpy(&state, saved, sizeof(state));
            memcpy(&profile, saved_profile, sizeof(profile));
            memcpy(raw, saved_raw, sizeof(raw));
            free(saved); free(saved_profile);
        }
        /* F0355 closes the old G0426 before changing G0423, including
         * Atari and Amiga. Keep the surrounding combat fixture unchanged. */
        {
            static const CSB_V1_VariantId variants[] = {
                CSB_V1_VARIANT_ST20_EN, CSB_V1_VARIANT_ST21_EN,
                CSB_V1_VARIANT_AMIGA31_MULTI, CSB_V1_VARIANT_AMIGA35_EN
            };
            M11_GameViewState *saved_state = malloc(sizeof(state));
            CSB_V1_BootProfile *saved_profile = malloc(sizeof(profile));
            unsigned char saved_raw[sizeof(raw)];
            if (!saved_state || !saved_profile) {
                free(saved_state);
                free(saved_profile);
                return 1;
            }
            memcpy(saved_state, &state, sizeof(state));
            memcpy(saved_profile, &profile, sizeof(profile));
            memcpy(saved_raw, raw, sizeof(raw));
            for (size_t i = 0; i < sizeof(variants) / sizeof(variants[0]); ++i) {
                memcpy(&state, saved_state, sizeof(state));
                memcpy(&profile, saved_profile, sizeof(profile));
                memcpy(raw, saved_raw, sizeof(raw));
                profile.variant_id = variants[i];
                profile.runtime.variant_id = variants[i];
                state.inventoryPanelActive = 1;
                state.dm1InventoryChampionOrdinal = 1;
                /* G0425 is authoritative until F0334 commits it. */
                state.v1OpenChestSlots[0] = THING_NONE;
                check(M11_GameView_HandleInput(&state,
                          M12_MENU_INPUT_CHAMPION_1_INVENTORY) ==
                          M11_GAME_INPUT_REDRAW && !state.inventoryPanelActive,
                      "CSB native inventory toggle closes the active panel");
                check(M11_GameView_GetV1OpenChestThing(&state) == THING_NONE,
                      "CSB native inventory toggle closes the previous chest");
                check((unsigned short)(raw[18] | ((unsigned short)raw[19] << 8)) ==
                          THING_ENDOFLIST,
                      "CSB native inventory toggle writes back the chest contents");
            }
            memcpy(&state, saved_state, sizeof(state));
            memcpy(&profile, saved_profile, sizeof(profile));
            memcpy(raw, saved_raw, sizeof(raw));
            free(saved_state);
            free(saved_profile);
        }

        check(M11_GameView_GetV1ChestSlotBoxZone(0, &sx, &sy, &sw, &sh),
              "C537 first chest slot zone is available");
        check(M11_GameView_HandlePointerButton(
                  &state,
                  sx + sw / 2,
                  33 + sy + sh / 2,
                  M11_DM1_MOUSE_MASK_LEFT) == M11_GAME_INPUT_REDRAW,
              "CSB chest slot click picks contained object through runtime container chain");
        check(M11_GameView_GetV1LeaderHandThing(&state) == ven_potion,
              "CSB leader hand holds object picked from chest panel");
        check((unsigned short)(raw[18] | ((unsigned short)raw[19] << 8)) ==
                  THING_ENDOFLIST,
              "CSB container Slot is empty after picking the only visible chest object");
        check((unsigned short)(raw[12] | ((unsigned short)raw[13] << 8)) ==
                  THING_ENDOFLIST,
              "CSB picked chest object is detached from the runtime Next chain");
        check(M11_GameView_HandlePointerButton(
                  &state,
                  sx + sw / 2,
                  33 + sy + sh / 2,
                  M11_DM1_MOUSE_MASK_LEFT) == M11_GAME_INPUT_REDRAW,
              "CSB chest slot click places leader-hand object back into runtime container");
        check(M11_GameView_GetV1LeaderHandThing(&state) == THING_NONE,
              "CSB leader hand is empty after placing object back in chest");
        check((unsigned short)(raw[18] | ((unsigned short)raw[19] << 8)) ==
                  ven_potion,
              "CSB container Slot points at placed object after chest writeback");
        check((unsigned short)(raw[12] | ((unsigned short)raw[13] << 8)) ==
                  THING_ENDOFLIST,
              "CSB returned chest object terminates the compact runtime chain");

        {
            int empty_projectile;
            int full_projectile;
            int empty_energy;
            int full_energy;
            int projectile_count_before_m11;
            int route_space = M11_DM1_MOUSE_SPACE_NONE;
            int route_zone = 0;
            int route_command;

            /* This fixture jumps the clock rather than ticking through the
             * previous action. Retire its expired native C11 as the real
             * F0386 path would before admitting another throw. */
            {
                CSB_V1_Champion *c = &profile.runtime.party_state.Champions[0];
                int index = c->EnableActionEventIndex;
                if (index >= 0) {
                    check(dm1v1_event_delete(&profile.runtime.timeline_queue, index),
                          "CSB fixture retires expired C11 before clock jump");
                    c->EnableActionEventIndex = -1;
                    c->Attributes &= (uint16_t)~0x0008u;
                }
            }
            state.actionDisabledTicks[0] = 0;
            profile.runtime.game_time = 200;
            profile.runtime.party_state.Champions[0].Slots[CSB_V1_SLOT_ACTION_HAND] =
                chest;
            write_u16(raw + 18, THING_ENDOFLIST);
            check(csb_v1_runtime_throw_action_hand(
                      &profile.runtime,
                      0,
                      &empty_projectile) == 1,
                  "CSB runtime can throw an empty chest from action hand");
            empty_energy =
                profile.runtime.projectiles.entries[empty_projectile].kineticEnergy;

            profile.runtime.game_time = 200;
            profile.runtime.party_state.Champions[0].Slots[CSB_V1_SLOT_ACTION_HAND] =
                chest;
            write_u16(raw + 18, ven_potion);
            check(csb_v1_runtime_throw_action_hand(
                      &profile.runtime,
                      0,
                      &full_projectile) == 1,
                  "CSB runtime can throw a filled chest from action hand");
            full_energy =
                profile.runtime.projectiles.entries[full_projectile].kineticEnergy;
            check(full_energy != empty_energy,
                  "CSB filled-chest THROW energy includes CONTAINER.Slot contents");

            projectile_count_before_m11 = profile.runtime.projectiles.count;
            state.inventoryPanelActive = 0;
            state.v1ObjectDescriptionPanelActive = 0;
            state.dialogOverlayActive = 0;
            state.actingChampionOrdinal = 0;
            state.showDebugHUD = 0;
            state.world.party.champions[0].inventory[CHAMPION_SLOT_ACTION_HAND] =
                dagger;
            profile.runtime.party_state.Champions[0].Slots[CSB_V1_SLOT_ACTION_HAND] =
                dagger;
            write_u16(raw + 18, ven_potion);
            state.world.projectileDisabledMovementTicks = 0;
            state.world.lastProjectileDisabledMovementDirection = -1;
            check(M11_GameView_SetV1LeaderHandObject(&state, chest),
                  "CSB leader hand can hold a filled chest before viewport throw");
            route_command = M11_GameView_GetV1MouseCommandForPoint(
                M11_DM1_MOUSE_LIST_MOVEMENT,
                100,
                33 + 20,
                M11_DM1_MOUSE_MASK_LEFT,
                &route_space,
                &route_zone);
            check(route_command == 80 &&
                      route_space == M11_DM1_MOUSE_SPACE_SCREEN &&
                      route_zone == 7,
                  "CSB viewport throw test point resolves to C080/C007");
            check(M11_GameView_HandlePointerButton(
                      &state,
                      100,
                      33 + 20,
                      M11_DM1_MOUSE_MASK_LEFT) == M11_GAME_INPUT_REDRAW,
                  "CSB viewport leader-hand throw routes through CSB runtime");
            check(M11_GameView_GetV1LeaderHandThing(&state) == THING_NONE,
                  "CSB leader hand clears after accepted viewport throw");
            check(profile.runtime.party_state.Champions[0]
                      .Slots[CSB_V1_SLOT_ACTION_HAND] == dagger,
                  "CSB leader-hand throw restores runtime action hand");
            check(state.world.party.champions[0]
                      .inventory[CHAMPION_SLOT_ACTION_HAND] == dagger,
                  "CSB leader-hand throw restores M11 action-hand mirror");
            check(profile.runtime.projectiles.count ==
                      projectile_count_before_m11 + 1,
                  "CSB leader-hand throw creates one runtime projectile");
            check(profile.runtime.projectiles
                      .entries[projectile_count_before_m11]
                      .reserved1 == chest,
                  "CSB leader-hand throw projectile preserves chest identity");
            check(profile.runtime.projectiles
                      .entries[projectile_count_before_m11].cell ==
                      profile.runtime.party_dir,
                  "CSB left viewport throw preserves F0329 side-zero cell");
            check(state.world.projectiles.count == 0,
                  "CSB leader-hand throw does not allocate DM1 projectiles");
            /* CLIKVIEW.C F0375 passes no time itself: G0311 is still four
             * when GAMELOOP.C:150-155 ends the tick of the throw. */
            check(state.world.projectileDisabledMovementTicks == 4 &&
                      state.world.lastProjectileDisabledMovementDirection ==
                          profile.runtime.party_dir,
                  "CSB F0329/F0328 leader throw publishes the source movement gate");

            projectile_count_before_m11 = profile.runtime.projectiles.count;
            check(M11_GameView_SetV1LeaderHandObject(&state, chest),
                  "CSB leader hand can be rebound for right viewport throw");
            check(M11_GameView_HandlePointerButton(
                      &state, 150, 33 + 20, M11_DM1_MOUSE_MASK_LEFT) ==
                      M11_GAME_INPUT_REDRAW,
                  "CSB right viewport leader-hand throw routes through F0329");
            check(profile.runtime.projectiles.count ==
                      projectile_count_before_m11 + 1 &&
                      profile.runtime.projectiles
                        .entries[projectile_count_before_m11].cell ==
                      ((profile.runtime.party_dir + 1) & 3),
                  "CSB right viewport throw preserves F0329 side-one cell");
            check(M11_GameView_GetV1LeaderHandThing(&state) == THING_NONE &&
                      profile.runtime.party_state.LeaderHandThing == THING_NONE,
                  "CSB right throw clears both M11 and runtime leader hand");
            check(profile.runtime.party_state.Champions[0]
                      .Slots[CSB_V1_SLOT_ACTION_HAND] == dagger,
                  "CSB right throw restores the source action-hand Thing");
        }
        {
            struct DM1_Event_V1 first;
            struct DM1_Event_V1 second;
            CSB_V1_Champion *shielded = &profile.runtime.party_state.Champions[0];
            dm1v1_event_queue_init(&profile.runtime.timeline_queue, 0);
            profile.runtime.game_time = 0;
            profile.runtime.state = CSB_STATE_GAME;
            profile.runtime.paused = 0;
            shielded->ShieldStrength = 39;
            memset(&first, 0, sizeof(first));
            first.map_time = DM1_MAP_TIME_MAKE(0, 1);
            first.type = DM1_EVENT_CHAMPION_SHIELD;
            first.priority = 0;
            /* Native Atari B.Defense is a big-endian word. */
            profile.runtime.variant_id = CSB_V1_VARIANT_ST20_EN;
            first.b_mapX = 0;
            first.b_mapY = 12;
            second = first;
            second.map_time = DM1_MAP_TIME_MAKE(0, 2);
            second.b_mapY = 27;
            check(csb_v1_runtime_add_timeline_event(&profile.runtime, &first) >= 0 &&
                      csb_v1_runtime_add_timeline_event(&profile.runtime, &second) >= 0,
                  "stacked YA shield expiries enter the source timeline independently");
            check(csb_v1_runtime_tick_v1(&profile.runtime) == 1 &&
                      shielded->ShieldStrength == 39,
                  "YA shield remains stacked before its first source deadline");
            check(csb_v1_runtime_tick_v1(&profile.runtime) == 1 &&
                      shielded->ShieldStrength == 27,
                  "first YA expiry subtracts only its own B.Defense");
            check(csb_v1_runtime_tick_v1(&profile.runtime) == 1 &&
                      shielded->ShieldStrength == 0,
                  "second YA expiry subtracts the remaining stacked defense");
        }
        {
            CSB_V1_Champion *c = &profile.runtime.party_state.Champions[0];
            int i, found = 0;
            uint32_t start;
            dm1v1_event_queue_init(&profile.runtime.timeline_queue, 0);
            profile.runtime.state = CSB_STATE_GAME;
            profile.runtime.paused = 0;
            profile.runtime.game_time = 0;
            profile.runtime.csbwin_random_seed_valid = 1;
            profile.runtime.csbwin_random_seed = 3;
            c->CurrentHealth = c->MaximumHealth = 100;
            c->CurrentStamina = c->MaximumStamina = 100;
            c->CurrentMana = 3;
            c->EnableActionEventIndex = -1;
            state.actionDisabledTicks[0] = 0;
            state.dm1Pc34F0446Phase = 0;
            state.world.party.champions[0].hp.current = 100;
            state.world.party.champions[0].hp.maximum = 100;
            state.world.party.champions[0].stamina.current = 100;
            state.world.party.champions[0].stamina.maximum = 100;
            state.world.party.champions[0].mana.current = 3;
            start = profile.runtime.game_time;
            check(M11_GameView_TriggerNonMeleeActionByIndex(
                      &state, 0, DM1_ACTION_SPELLSHIELD) == 1,
                  "CSB partial shield still completes the F0407 input phase");
            check(profile.runtime.party_state.SpellShieldDefense == 4 &&
                      c->CurrentMana == 0,
                  "CSB partial shield applies its source defense and spends mana");
            for (i = 0; i < profile.runtime.timeline_queue.eventCount; ++i) {
                unsigned short index = profile.runtime.timeline_queue.timeline[i];
                const struct DM1_Event_V1 *event = &profile.runtime.timeline_queue.events[index];
                if (event->type == DM1_EVENT_ENABLE_CHAMPION_ACTION &&
                    DM1_MAP_TIME_TIME(event->map_time) == start + 15) found = 1;
            }
            check(found, "CSB partial shield schedules half of the source cooldown");
        }
    }

    if (g_failures != 0) {
        return 1;
    }
    printf("PASS: m11_csb_leader_hand_no_dm1_fallback\n");
    return 0;
}
