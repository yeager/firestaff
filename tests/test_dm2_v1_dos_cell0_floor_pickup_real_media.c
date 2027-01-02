#include "m11_game_view.h"
#include "dm2_v1_boot.h"
#include "dm2_v1_dungeon_loader.h"
#include "dm2_v1_runtime.h"
#include "dm2_v1_skproject_core.h"
#include "dm2_v1_wall_ornament.h"

#include <stdio.h>
#include <stdlib.h>

/* A party that comes to a level on a creature's square pushes it away, so this
 * one enters the level elsewhere first. */
static void stand_on(int map, int x, int y, int dir)
{
    dm2_v1_runtime_set_position(map, 0, 0, dir);
    dm2_v1_runtime_set_position(map, x, y, dir);
}

static int square_contains(const DM2_V1_DungeonData *dungeon,
                           int map, int x, int y, uint16_t target)
{
    int link = dm2_v1_dungeon_get_first_thing(dungeon, map, x, y);
    for (int count = 0; link >= 0 && link != 0xfffe && count < 256; ++count) {
        if ((uint16_t)link == target) return 1;
        link = dm2_v1_dungeon_get_next_thing(dungeon, (uint16_t)link);
    }
    return 0;
}

static int frame_draws_item(uint16_t target)
{
    int count = dm2_v1_runtime_last_item_material_trace_count();
    for (int i = 0; i < count; ++i) {
        DM2_V1_ViewportItemMaterialTrace trace;
        if (dm2_v1_runtime_last_item_material_trace(i, &trace) &&
            trace.object_id == target && trace.destination.w > 0 &&
            trace.destination.h > 0) return 1;
    }
    return 0;
}

int main(void)
{
    const char *archive = getenv("FIRESTAFF_DM2_DOS_ARCHIVE");
    M11_GameViewState view;
    M11_GameLaunchSpec spec = {0};
    DM2_V1_StartupMenuPointerLayout menu;
    DM2_V1_BootProfile *profile;
    DM2_V1_DungeonData *dungeon;
    DM2_V1_RuntimeViewportClickReceipt hit;
    DM2_V1_RuntimeFrameOwnershipReceipt ownership;
    uint8_t frame[320 * 200];
    int click_x = -1, click_y = -1, started = 0;

    if (!archive || !*archive) return 77;
    spec.gameId = "dm2";
    spec.sourceId = "dm2";
    spec.title = "DUNGEON MASTER II";
    spec.dataDir = archive;
    spec.launcherOptionsBound = 1;
    spec.presentationWidth = 320;
    spec.presentationHeight = 200;
    M11_GameView_Init(&view);
    if (!M11_GameView_Start(&view, &spec)) goto fail;
    started = 1;
    M11_GameView_SetBootProbeMode(&view, 1);
    for (int i = 0; i < 220 && !view.dm2DosMveIntroComplete; ++i)
        M11_GameView_Draw(&view, frame, 320, 200);
    M11_GameView_Draw(&view, frame, 320, 200);
    profile = (DM2_V1_BootProfile *)view.dm2BootProfile;
    if (!profile || !dm2_v1_boot_startup_menu_pointer_layout(profile, &menu) ||
        M11_GameView_HandlePointerButton(&view,
            menu.new_game.x + menu.new_game.w / 2,
            menu.new_game.y + menu.new_game.h / 2,
            DM1_V1_MOUSE_MASK_LEFT_PC34) != M11_GAME_INPUT_REDRAW)
        goto fail;
    dungeon = (DM2_V1_DungeonData *)profile->dungeon_data;
    {
        uint8_t wall_gfx[16] = {0};
        int count = dm2_v1_dungeon_get_map_wall_gfx_list(
            dungeon, 0, wall_gfx, 16);
        int head = dm2_v1_dungeon_get_first_thing(dungeon, 0, 2, 5);
        int16_t summary[8] = {0}, index = -1, field = -1;
        DM2_V1_SkprojectQuery0cee1a46Receipt receipt;
        int cell = -1, pass = -1;
        /* This unmodified map-0 wall has a side-0 decoration, but the
         * outer-lane DRAW_WALL_TILE calls consume summary slots 4 and 5.
         * Neither call selects this side-0 decoration at this pose. */
        if (count != 1 || head < 0 || head == 0xfffe ||
            dm2_v1_dungeon_get_square_type(dungeon, 0, 2, 5) != 0 ||
            dm2_v1_dungeon_get_square_type(dungeon, 0, 4, 8) != 1 ||
            dm2_v1_skproject_query_0cee_1a46_ext_summary(
                dungeon, (uint16_t)head, 0, 0, 0, wall_gfx, count,
                dm2_v1_boot_asset_loader(profile), summary, &index,
                &field, &receipt) != 1 || !receipt.valid || index != 91 ||
            field != 1 || ((uint16_t)summary[3] & 0x00ffu) != 91u ||
            !dm2_v1_viewport_static_object_cell_for_map(
                2, 5, 0, 4, 8, &cell, &pass) || cell != 14 || pass != 5 ||
            !dm2_v1_viewport_wall_ornament_visible(14, 0))
            goto fail;
        for (int selected_side = 1; selected_side <= 2; ++selected_side) {
            int16_t selected_summary[8] = {0};
            int16_t selected_index = -1, selected_field = -1;
            DM2_V1_SkprojectQuery0cee1a46Receipt selected_receipt;
            (void)dm2_v1_skproject_query_0cee_1a46_ext_summary(
                dungeon, (uint16_t)head, 0, (int16_t)selected_side, 0,
                wall_gfx, count, dm2_v1_boot_asset_loader(profile),
                selected_summary, &selected_index, &selected_field,
                &selected_receipt);
            if (selected_summary[selected_side + 3] != 0 ||
                selected_index != -1 || selected_field != -1)
                goto fail;
        }
    }
    {
        uint8_t wall_gfx[16] = {0};
        int count = dm2_v1_dungeon_get_map_wall_gfx_list(
            dungeon, 0, wall_gfx, 16);
        int head = dm2_v1_dungeon_get_first_thing(dungeon, 0, 6, 6);
        int16_t summary[8] = {0}, index = -1, field = -1;
        DM2_V1_SkprojectQuery0cee1a46Receipt receipt;
        DM2_V1_GdatImageMetadata right_metadata;
        DM2_V1_WallOrnamentReceipt material;
        int cell = -1, pass = -1;
        /* At the same floor pose, cell 10's +2 call selects relative side 3.
         * This is a source-visible outer-lane ornament, unlike cell 14's
         * side-0 decoration above. */
        if (count != 1 || head < 0 || head == 0xfffe ||
            dm2_v1_dungeon_get_square_type(dungeon, 0, 6, 6) != 0 ||
            !dm2_v1_viewport_static_object_cell_for_map(
                6, 6, 0, 4, 8, &cell, &pass) || cell != 10 || pass < 0 ||
            dm2_v1_skproject_query_0cee_1a46_ext_summary(
                dungeon, (uint16_t)head, 0, 3, 0, wall_gfx, count,
                dm2_v1_boot_asset_loader(profile), summary, &index,
                &field, &receipt) != 1 || !receipt.valid || index != 91 ||
            field != 1 || ((uint16_t)summary[6] & 0x00ffu) != 91u ||
            !dm2_v1_viewport_wall_ornament_visible(10, 0))
            goto fail;
        /* DRAW_WALL_ORNATE selects right image 2 when loadable, otherwise
         * mirrors side image 0 (SkWinCore.cpp:23319-23339). */
        int image_field = dm2_v1_asset_load_image_metadata(
            dm2_v1_boot_asset_loader(profile), DM2_GDAT_CATEGORY_WALL_GFX,
            91u, 2u, &right_metadata) ? 2 : 0;
        if (!dm2_v1_wall_ornament_material_receipt(
                dm2_v1_boot_asset_loader(profile), 91u,
                (uint8_t)image_field, &material) || !material.valid)
            goto fail;
    }
    {
        uint8_t wall_gfx[16] = {0};
        int count = dm2_v1_dungeon_get_map_wall_gfx_list(
            dungeon, 0, wall_gfx, 16);
        int head = dm2_v1_dungeon_get_first_thing(dungeon, 0, 6, 2);
        int16_t summary[8] = {0}, index = -1, field = -1;
        DM2_V1_SkprojectQuery0cee1a46Receipt receipt;
        int cell = -1, pass = -1;
        /* This right outer wall is visible from floor pose (4,5,north).
         * DRAW_WALL_TILE cell 15 selects its side-3 ornament. */
        if (count != 1 || head < 0 || head == 0xfffe ||
            dm2_v1_dungeon_get_square_type(dungeon, 0, 4, 5) != 1 ||
            dm2_v1_dungeon_get_square_type(dungeon, 0, 6, 2) != 0 ||
            !dm2_v1_viewport_static_object_cell_for_map(
                6, 2, 0, 4, 5, &cell, &pass) || cell != 15 || pass < 0 ||
            dm2_v1_skproject_query_0cee_1a46_ext_summary(
                dungeon, (uint16_t)head, 0, 3, 0, wall_gfx, count,
                dm2_v1_boot_asset_loader(profile), summary, &index,
                &field, &receipt) != 1 || !receipt.valid || index != 91 ||
            field != 1 || ((uint16_t)summary[6] & 0x00ffu) != 91u)
            goto fail;
    }
    /* SKProject skguivwp.cpp:6932-7163 paints type-0 cells through
     * DRAW_WALL_TILE, without DRAW_STATIC_OBJECT. The original map-0 walls
     * retain DB5..DB10 records, but they must not leak into floor art at
     * the New Game corridor pose. */
    if (!dungeon || dm2_v1_runtime_get_party_x() != 1 ||
        dm2_v1_runtime_get_party_y() != 8 ||
        dm2_v1_runtime_get_party_dir() != 0 ||
        dm2_v1_dungeon_get_square_type(dungeon, 0, 0, 5) != 0 ||
        dm2_v1_dungeon_get_square_type(dungeon, 0, 2, 5) != 0 ||
        dm2_v1_dungeon_get_square_type(dungeon, 0, 3, 5) != 0 ||
        !square_contains(dungeon, 0, 0, 5, 0x5806u) ||
        !square_contains(dungeon, 0, 2, 5, 0x181au) ||
        !square_contains(dungeon, 0, 3, 5, 0x18a7u)) goto fail;
    M11_GameView_Draw(&view, frame, 320, 200);
    if (dm2_v1_runtime_last_item_material_trace_count() != 0) goto fail;
    if (!dungeon || dm2_v1_dungeon_get_square_type(dungeon, 9, 1, 6) != 1 ||
        dm2_v1_dungeon_get_first_thing(dungeon, 9, 1, 6) != 0x2831 ||
        dm2_v1_runtime_set_leader_hand_object(0xffffu) != 0)
        goto fail;
    view.dm2State.startup_menu_active = 0;
    view.dm2State.level_loaded = 1;
    stand_on(9, 1, 6, 0);
    view.dm2State.party_x = 1;
    view.dm2State.party_y = 6;
    view.dm2State.party_dir = 0;
    M11_GameView_Draw(&view, frame, 320, 200);
    if (!dm2_v1_runtime_last_frame_ownership(&ownership)) goto fail;
    if (ownership.item_gdat_blits < 1) goto fail;
    for (int y = 40; y < 176 && click_x < 0; ++y)
        for (int x = 0; x < 224; ++x)
            if (dm2_v1_runtime_route_viewport_click(x, y, &hit) &&
                hit.accepted && hit.target_kind == 1u &&
                hit.map_x == 1 && hit.map_y == 6 &&
                (uint16_t)hit.object_id == 0x2831u) {
                click_x = x;
                click_y = y;
                break;
            }
    if (click_x < 0 ||
        M11_GameView_HandlePointerButton(&view, click_x, click_y,
            DM1_V1_MOUSE_MASK_LEFT_PC34) != M11_GAME_INPUT_REDRAW ||
        dm2_v1_runtime_get_leader_hand_object() != 0x2831u ||
        dm2_v1_dungeon_get_first_thing(dungeon, 9, 1, 6) == 0x2831 ||
        dm2_v1_runtime_route_viewport_click(click_x, click_y, &hit))
        goto fail;
    stand_on(7, 14, 11, 0);
    view.dm2State.party_x = 14;
    view.dm2State.party_y = 11;
    view.dm2State.party_dir = 0;
    M11_GameView_Draw(&view, frame, 320, 200);
    {
        int hits = 0;
        int blocked = 0;
        if (!square_contains(dungeon, 7, 14, 11, 0x2402u) ||
            !dm2_v1_runtime_last_frame_ownership(&ownership) ||
            ownership.item_gdat_blits < 1 || !frame_draws_item(0x2402u) ||
            !dm2_v1_runtime_floor_item_creature_blocks_click(
                7, 14, 11, 0u, &blocked) || !blocked) goto fail;
        for (int y = 40; y < 176; ++y)
            for (int x = 0; x < 224; ++x)
                if (dm2_v1_runtime_route_viewport_click(x, y, &hit) &&
                    hit.accepted && hit.target_kind == 1u &&
                    hit.map_x == 14 && hit.map_y == 11) {
                    ++hits;
                }
        if (hits != 0 || dm2_v1_runtime_get_leader_hand_object() != 0x2831u)
            goto fail;
    }
    /* A second original DB4/DB8 chain keeps the item visible while its
     * grounded creature suppresses the same-square floor click. */
    stand_on(20, 5, 5, 1);
    view.dm2State.party_x = 5;
    view.dm2State.party_y = 5;
    view.dm2State.party_dir = 1;
    M11_GameView_Draw(&view, frame, 320, 200);
    {
        int hits = 0;
        int blocked = 0;
        if (dm2_v1_dungeon_get_first_thing(dungeon, 20, 5, 5) != 0x1126 ||
            !square_contains(dungeon, 20, 5, 5, 0xa050u) ||
            !frame_draws_item(0xa050u) ||
            !dm2_v1_runtime_floor_item_creature_blocks_click(
                20, 5, 5, 0u, &blocked) || !blocked) goto fail;
        for (int y = 40; y < 176; ++y)
            for (int x = 0; x < 224; ++x)
                if (dm2_v1_runtime_route_viewport_click(x, y, &hit) &&
                    hit.accepted && hit.target_kind == 1u &&
                    hit.map_x == 5 && hit.map_y == 5 &&
                    (uint16_t)hit.object_id == 0xa050u) ++hits;
        if (hits != 0 || dm2_v1_runtime_get_leader_hand_object() != 0x2831u)
            goto fail;
    }
    stand_on(20, 16, 4, 1);
    view.dm2State.party_x = 16;
    view.dm2State.party_y = 4;
    view.dm2State.party_dir = 1;
    M11_GameView_Draw(&view, frame, 320, 200);
    {
        int blocked = -1;
        int hits = 0;
        /* A second original mixed square has two visible DB8s behind its
         * grounded DB4. SKProject c_gui_vp.cpp:3943-4002 suppresses the
         * ordinary floor click when the five-position creature query hits. */
        if (dm2_v1_dungeon_get_first_thing(dungeon, 20, 16, 4) != 0x1129 ||
            !square_contains(dungeon, 20, 16, 4, 0xa051u) ||
            !square_contains(dungeon, 20, 16, 4, 0xa052u) ||
            !frame_draws_item(0xa051u) || !frame_draws_item(0xa052u) ||
            !dm2_v1_runtime_floor_item_creature_blocks_click(
                20, 16, 4, 0u, &blocked) || !blocked) goto fail;
        for (int y = 40; y < 176; ++y)
            for (int x = 0; x < 224; ++x)
                if (dm2_v1_runtime_route_viewport_click(x, y, &hit) &&
                    hit.accepted && hit.target_kind == 1u &&
                    hit.map_x == 16 && hit.map_y == 4) ++hits;
        if (hits != 0 || dm2_v1_runtime_get_leader_hand_object() != 0x2831u)
            goto fail;
    }
    stand_on(40, 11, 9, 1);
    view.dm2State.party_x = 11;
    view.dm2State.party_y = 9;
    view.dm2State.party_dir = 1;
    M11_GameView_Draw(&view, frame, 320, 200);
    {
        int blocked = 0, hits = 0;
        if (dm2_v1_dungeon_get_first_thing(dungeon, 40, 11, 9) != 0x1122 ||
            !square_contains(dungeon, 40, 11, 9, 0x54a7u) ||
            !frame_draws_item(0x54a7u) ||
            !dm2_v1_runtime_floor_item_creature_blocks_click(
                40, 11, 9, 0u, &blocked) || !blocked) goto fail;
        for (int y = 40; y < 176; ++y)
            for (int x = 0; x < 224; ++x)
                if (dm2_v1_runtime_route_viewport_click(x, y, &hit) &&
                    hit.accepted && hit.target_kind == 1u &&
                    hit.map_x == 11 && hit.map_y == 9) ++hits;
        if (hits != 0 || dm2_v1_runtime_get_leader_hand_object() != 0x2831u)
            goto fail;
    }
    /* SKProject DRAW_STATIC_OBJECT walks only 15 center-cell slots. These
     * direction-0 records resolve to slot position 16 from facing east,
     * outside that source walk even though the records remain on floors. */
    if (dm2_v1_viewport_object_5x5_pos(0, 1) != 16 ||
        dm2_v1_viewport_static_object_display_index(0, 16) != -1)
        goto fail;
    {
        static const int hidden[][4] = {
            {39, 21, 8, 0x2855}, {42, 12, 3, 0x1884}
        };
        for (size_t i = 0; i < sizeof(hidden) / sizeof(hidden[0]); ++i) {
            int map = hidden[i][0], sx = hidden[i][1], sy = hidden[i][2];
            int blocked = 0;
            stand_on(map, sx, sy, 1);
            view.dm2State.party_x = sx;
            view.dm2State.party_y = sy;
            view.dm2State.party_dir = 1;
            M11_GameView_Draw(&view, frame, 320, 200);
            if (dm2_v1_dungeon_get_square_type(dungeon, map, sx, sy) != 1 ||
                !square_contains(dungeon, map, sx, sy,
                    (uint16_t)hidden[i][3]) ||
                frame_draws_item((uint16_t)hidden[i][3]) ||
                !dm2_v1_runtime_floor_item_creature_blocks_click(
                    map, sx, sy, 0u, &blocked) || !blocked)
                goto fail;
            stand_on(map, sx, sy, 0);
            view.dm2State.party_dir = 0;
            M11_GameView_Draw(&view, frame, 320, 200);
            if (!frame_draws_item((uint16_t)hidden[i][3])) goto fail;
        }
    }
    for (int dir = 0; dir < 4; ++dir) {
        int blocked = 0;
        stand_on(43, 7, 8, dir);
        view.dm2State.party_x = 7;
        view.dm2State.party_y = 8;
        view.dm2State.party_dir = dir;
        M11_GameView_Draw(&view, frame, 320, 200);
        if (dm2_v1_dungeon_get_square_type(dungeon, 43, 7, 8) != 1 ||
            dm2_v1_dungeon_get_first_thing(dungeon, 43, 7, 8) != 0xe80du ||
            !square_contains(dungeon, 43, 7, 8, 0x1030u) ||
            (frame_draws_item(0xe80du) != (dir >= 2)) ||
            (dm2_v1_viewport_static_object_display_index(0,
                dm2_v1_viewport_object_5x5_pos(3, dir)) >= 0) != (dir >= 2) ||
            !dm2_v1_runtime_floor_item_creature_blocks_click(
                43, 7, 8, 0u, &blocked) || !blocked) goto fail;
    }
    stand_on(26, 3, 7, 0);
    view.dm2State.party_x = 3;
    view.dm2State.party_y = 7;
    view.dm2State.party_dir = 0;
    M11_GameView_Draw(&view, frame, 320, 200);
    {
        int hits = 0;
        int blocked = 1;
        if (!square_contains(dungeon, 26, 3, 7, 0x1495u) ||
            !frame_draws_item(0x1495u) ||
            !dm2_v1_runtime_floor_item_creature_blocks_click(
                26, 3, 7, 0u, &blocked) || blocked) goto fail;
        for (int y = 40; y < 176; ++y)
            for (int x = 0; x < 224; ++x)
                if (dm2_v1_runtime_route_viewport_click(x, y, &hit) &&
                    hit.accepted && hit.target_kind == 1u &&
                    hit.map_x == 3 && hit.map_y == 7) {
                    ++hits;
                }
        if (hits == 0) goto fail;
    }
    /* The source-cell-3 direction gate admits both of these orientations;
     * only the grounded/floating creature condition differs. */
    stand_on(7, 14, 10, 2);
    view.dm2State.party_x = 14;
    view.dm2State.party_y = 10;
    view.dm2State.party_dir = 2;
    M11_GameView_Draw(&view, frame, 320, 200);
    if (dm2_v1_dungeon_get_square_type(dungeon, 7, 14, 10) != 1 ||
        !frame_draws_item(0x2402u)) goto fail;
    for (int y = 40; y < 176; ++y)
        for (int x = 0; x < 224; ++x)
            if (dm2_v1_runtime_route_viewport_click(x, y, &hit) &&
                hit.accepted && hit.target_kind == 1u &&
                hit.map_x == 14 && hit.map_y == 11) goto fail;
    M11_GameView_Draw(&view, frame, 320, 200);
    if (!frame_draws_item(0x2402u)) goto fail;
    for (int y = 40; y < 176; ++y)
        for (int x = 0; x < 224; ++x)
            if (dm2_v1_runtime_route_viewport_click(x, y, &hit) &&
                hit.accepted && hit.target_kind == 1u &&
                hit.map_x == 14 && hit.map_y == 11) goto fail;
    stand_on(26, 2, 7, 1);
    view.dm2State.party_x = 2;
    view.dm2State.party_y = 7;
    view.dm2State.party_dir = 1;
    M11_GameView_Draw(&view, frame, 320, 200);
    if (dm2_v1_dungeon_get_square_type(dungeon, 26, 2, 7) != 1 ||
        !frame_draws_item(0x1495u)) goto fail;
    {
        int hits = 0;
        for (int y = 40; y < 176; ++y)
            for (int x = 0; x < 224; ++x)
                if (dm2_v1_runtime_route_viewport_click(x, y, &hit) &&
                    hit.accepted && hit.target_kind == 1u &&
                    hit.map_x == 3 && hit.map_y == 7 &&
                    (uint16_t)hit.object_id == 0x1495u) ++hits;
        if (hits == 0) goto fail;
    }
    M11_GameView_Draw(&view, frame, 320, 200);
    if (!frame_draws_item(0x1495u)) goto fail;
    {
        int hits = 0;
        for (int y = 40; y < 176; ++y)
            for (int x = 0; x < 224; ++x)
                if (dm2_v1_runtime_route_viewport_click(x, y, &hit) &&
                    hit.accepted && hit.target_kind == 1u &&
                    hit.map_x == 3 && hit.map_y == 7 &&
                    (uint16_t)hit.object_id == 0x1495u) ++hits;
        if (hits == 0 || dm2_v1_runtime_get_leader_hand_object() != 0x2831u)
            goto fail;
    }
    stand_on(0, 4, 8, 0);
    view.dm2State.party_x = 4;
    view.dm2State.party_y = 8;
    view.dm2State.party_dir = 0;
    M11_GameView_Draw(&view, frame, 320, 200);
    /* Cell 10 is the second outer call after the twelve normal squares.
     * The source-selected material must reach the accepted viewport. */
    if (!dm2_v1_runtime_last_frame_ownership(&ownership) ||
        (ownership.wall_ornament_material_required_mask & (1u << 13)) == 0u ||
        (ownership.wall_ornament_material_consumed_mask & (1u << 13)) == 0u ||
        ownership.blocked_material_draws != 0)
        goto fail;
    stand_on(0, 4, 5, 0);
    view.dm2State.party_x = 4;
    view.dm2State.party_y = 5;
    view.dm2State.party_dir = 0;
    M11_GameView_Draw(&view, frame, 320, 200);
    if (!dm2_v1_runtime_last_frame_ownership(&ownership) ||
        (ownership.wall_ornament_material_required_mask & (1u << 17)) == 0u ||
        (ownership.wall_ornament_material_consumed_mask & (1u << 17)) == 0u ||
        ownership.blocked_material_draws != 0)
        goto fail;
    {
        uint32_t hash = 2166136261u;
        for (int y = 40; y < 176; ++y)
            for (int x = 0; x < 224; ++x) {
                hash ^= frame[y * 320 + x];
                hash *= 16777619u;
            }
        /* Indexed Firestaff viewport baseline: removing the outer calls
         * changes this authentic-media frame to 0x16a7b9bb. The digest is
         * a visible-pixel regression, not original-executable parity. */
        if (hash != UINT32_C(0x0a1f6f40)) goto fail;
    }
    M11_GameView_Shutdown(&view);
    puts("PASS: original DOS same-square pickup and creature floor-item gate");
    return 0;
fail:
    fprintf(stderr, "FAIL: DOS same-square DB10 pickup at %d,%d\n",
            click_x, click_y);
    if (started) M11_GameView_Shutdown(&view);
    return 1;
}
