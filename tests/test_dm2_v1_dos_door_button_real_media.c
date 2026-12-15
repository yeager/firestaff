#include "m11_game_view.h"
#include "dm2_v1_boot.h"
#include "dm2_v1_skproject_core.h"
#include "dm2_v1_dungeon_loader.h"
#include "dm2_v1_runtime.h"
#include "dm2_v1_viewport_renderer.h"

#include <stdio.h>
#include <stdlib.h>

static int verify_wall_control(M11_GameViewState *view,
                               DM2_V1_DungeonData *dungeon, uint8_t *frame,
                               unsigned kind)
{
    static const int dx[4] = {0, 1, 0, -1};
    static const int dy[4] = {-1, 0, 1, 0};
    int attempts = 0;
    for (int map = 0; map < dungeon->level_count; ++map) {
        for (int y = 0; y < dungeon->level_heights[map]; ++y) {
            for (int x = 0; x < dungeon->level_widths[map]; ++x) {
                int link, dir, type;
                const uint8_t *record;
                unsigned data, flags;
                if (dm2_v1_dungeon_get_square_type(dungeon, map, x, y) != 0)
                    continue;
                link = dm2_v1_dungeon_get_first_thing(dungeon, map, x, y);
                record = dm2_v1_dungeon_get_thing_record(
                    dungeon, (uint16_t)link, &type, NULL, NULL);
                if (!record || type != 3 ||
                    (dm2_v1_dungeon_read_record_u16(dungeon, record + 2) & 0x7fu) != kind)
                    continue;
                flags = dm2_v1_dungeon_read_record_u16(dungeon, record + 4);
                if (kind == 0x18u && (flags & 1u)) continue;
                data = dm2_v1_dungeon_read_record_u16(dungeon, record + 2) >> 7;
                dir = ((unsigned)link >> 14) & 3;
                if (data > 8u || dm2_v1_dungeon_get_square_type(
                        dungeon, map, x + dx[dir], y + dy[dir]) != 1) continue;
                if (++attempts > 32) return 0;
                dm2_v1_runtime_set_position(map, x + dx[dir], y + dy[dir], (dir + 2) & 3);
                dm2_v1_runtime_tick();
                M11_GameView_Draw(view, frame, 320, 200);
                for (int sy = 0; sy < 200; ++sy) {
                    for (int sx = 0; sx < 320; ++sx) {
                        DM2_V1_RuntimeViewportClickReceipt hit;
                        if (!dm2_v1_runtime_route_viewport_click(sx, sy, &hit) ||
                            hit.target_kind != 4 || hit.view_slot != DM2_SQ_D0C ||
                            (uint16_t)hit.object_id != (uint16_t)link) continue;
                        if (M11_GameView_HandlePointerButton(view, sx, sy,
                                DM1_V1_MOUSE_MASK_LEFT_PC34) != M11_GAME_INPUT_REDRAW)
                            return 0;
                        if (kind == 0x17u)
                            return ((dm2_v1_dungeon_read_record_u16(dungeon, record + 4) ^
                                     flags) & 4u) != 0u;
                        if (!(dm2_v1_dungeon_read_record_u16(dungeon, record + 4) & 1u))
                            return 0;
                        for (unsigned tick = 0; tick < data + 3u; ++tick)
                            dm2_v1_runtime_tick();
                        return !(dm2_v1_dungeon_read_record_u16(dungeon, record + 4) & 1u);
                    }
                }
            }
        }
    }
    return 0;
}

/* Use a retail key and key hole. The test selects a detached-link retail
 * record as the hand fixture; the normal click path owns both transfers. */
static int verify_key_hole(M11_GameViewState *view, DM2_V1_BootProfile *profile,
                           DM2_V1_DungeonData *dungeon, uint8_t *frame)
{
    static const int dx[4] = {0, 1, 0, -1}, dy[4] = {-1, 0, 1, 0};
    const DM2_V1_AssetLoader *loader = dm2_v1_boot_asset_loader(profile);
    for (int map = 0; map < dungeon->level_count; ++map) {
        uint8_t graphics[16];
        int count = dm2_v1_dungeon_get_map_wall_gfx_list(dungeon, map, graphics, 16);
        if (count <= 0) continue;
        for (int y = 1; y < dungeon->level_heights[map] - 1; ++y)
            for (int x = 1; x < dungeon->level_widths[map] - 1; ++x) {
                int type, link, dir, ordinal;
                uint16_t required, key = 0xffffu;
                const uint8_t *record;
                unsigned flags;
                if (dm2_v1_dungeon_get_square_type(dungeon, map, x, y) != 0) continue;
                link = dm2_v1_dungeon_get_first_thing(dungeon, map, x, y);
                record = dm2_v1_dungeon_get_thing_record(dungeon, (uint16_t)link, &type, NULL, NULL);
                if (!record || type != 3 ||
                    (dm2_v1_dungeon_read_record_u16(dungeon, record + 2) & 127u) != 0x1au)
                    continue;
                flags = dm2_v1_dungeon_read_record_u16(dungeon, record + 4);
                ordinal = (flags >> 12) & 15;
                dir = ((unsigned)link >> 14) & 3;
                if ((flags & 4u) || ordinal <= 0 || ordinal > count ||
                    dm2_v1_dungeon_get_square_type(dungeon, map, x + dx[dir], y + dy[dir]) != 1 ||
                    !dm2_v1_query_gdat_entry_data_index(loader, DM2_GDAT_CATEGORY_WALL_GFX,
                        graphics[ordinal - 1], DM2_GDAT_ENTRY_TYPE_WORD_VALUE, 0x0e, &required))
                    continue;
                /* Select a DB5, DB6 or DB10 record with an END link. */
                for (int sy = 0; sy < dungeon->level_heights[map] && key == 0xffffu; ++sy)
                    for (int sx = 0; sx < dungeon->level_widths[map] && key == 0xffffu; ++sx) {
                        uint16_t cursor = (uint16_t)dm2_v1_dungeon_get_first_thing(dungeon, map, sx, sy);
                        for (int n = 0; cursor != 0xfffeu && cursor != 0xffffu && n < 128; ++n) {
                            int db;
                            const uint8_t *item = dm2_v1_dungeon_get_thing_record(dungeon, cursor, &db, NULL, NULL);
                            uint16_t next, distinctive;
                            DM2_V1_SkprojectDistinctiveItemtypeReceipt receipt;
                            if (!item) break;
                            next = dm2_v1_dungeon_read_record_u16(dungeon, item);
                            if ((db == 5 || db == 6 || db == 10) && next == 0xfffeu &&
                                dm2_v1_skproject_get_distinctive_itemtype(cursor,
                                    dm2_v1_dungeon_read_record_u16(dungeon, item + 2) & 127u,
                                    &distinctive, &receipt) && distinctive == required)
                                key = cursor;
                            cursor = next;
                        }
                    }
                if (key == 0xffffu) continue;
                if (dm2_v1_runtime_set_leader_hand_object(key) != 0) return 0;
                dm2_v1_runtime_set_position(map, x + dx[dir], y + dy[dir], (dir + 2) & 3);
                for (int pass = 0; pass < 2; ++pass) {
                    int hit_x = -1, hit_y = -1;
                    dm2_v1_runtime_tick();
                    M11_GameView_Draw(view, frame, 320, 200);
                    for (int py = 0; py < 200 && hit_x < 0; ++py)
                        for (int px = 0; px < 320; ++px) {
                            DM2_V1_RuntimeViewportClickReceipt hit;
                            if (dm2_v1_runtime_route_viewport_click(px, py, &hit) &&
                                hit.target_kind == 4 && (uint16_t)hit.object_id == (uint16_t)link) {
                                hit_x = px;
                                hit_y = py;
                                break;
                            }
                        }
                    if (hit_x < 0 || M11_GameView_HandlePointerButton(view, hit_x, hit_y,
                            DM1_V1_MOUSE_MASK_LEFT_PC34) != M11_GAME_INPUT_REDRAW ||
                        !!(dm2_v1_dungeon_read_record_u16(dungeon, record + 4) & 4u) != !pass ||
                        (pass == 0 ? dm2_v1_runtime_get_leader_hand_object() != 0xffffu :
                         (dm2_v1_runtime_get_leader_hand_object() & 0x3fffu) != (key & 0x3fffu)))
                        return 0;
                }
                return 1;
            }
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
    uint8_t frame[320 * 200];
    int passed = 0;

    if (!archive || !*archive) return 77;
    spec.gameId = "dm2";
    spec.sourceId = "dm2";
    spec.title = "DUNGEON MASTER II";
    spec.dataDir = archive;
    spec.launcherOptionsBound = 1;
    spec.presentationWidth = 320;
    spec.presentationHeight = 200;
    M11_GameView_Init(&view);
    if (!M11_GameView_Start(&view, &spec)) goto done;
    M11_GameView_SetBootProbeMode(&view, 1);
    for (int i = 0; i < 220 && !view.dm2DosMveIntroComplete; ++i)
        M11_GameView_Draw(&view, frame, 320, 200);
    M11_GameView_Draw(&view, frame, 320, 200);
    profile = (DM2_V1_BootProfile *)view.dm2BootProfile;
    if (!profile || !dm2_v1_boot_startup_menu_pointer_layout(profile, &menu) ||
        M11_GameView_HandlePointerButton(&view,
            menu.new_game.x + menu.new_game.w / 2,
            menu.new_game.y + menu.new_game.h / 2,
            DM1_V1_MOUSE_MASK_LEFT_PC34) != M11_GAME_INPUT_REDRAW) goto done;
    dungeon = (DM2_V1_DungeonData *)profile->dungeon_data;
    if (!dungeon) goto done;
    {
        /* Retail map 7 has a closed, button-operated door at (12,4).
         * The test-only pose does not alter its record or timer queue. */
        int raw = dm2_v1_dungeon_get_tile_raw(dungeon, 7, 12, 4);
        int x = -1, y = -1;
        if (raw < 0 || raw >> 5 != 4 || (raw & 7) != 4) goto done;
        dm2_v1_runtime_set_position(7, 12, 5, 0);
        dm2_v1_runtime_tick();
        M11_GameView_Draw(&view, frame, 320, 200);
        for (int sy = 0; sy < 200 && x < 0; ++sy)
            for (int sx = 0; sx < 320; ++sx)
                if (dm2_v1_runtime_route_viewport_click(sx, sy, &hit) &&
                    hit.target_kind == 4 && hit.object_id == -1 &&
                    hit.view_slot == DM2_SQ_D1C) {
                    x = sx;
                    y = sy;
                    break;
                }
        if (x < 0 || M11_GameView_HandlePointerButton(&view, x, y,
                DM1_V1_MOUSE_MASK_LEFT_PC34) != M11_GAME_INPUT_REDRAW) goto done;
        {
            DM2_V1_RuntimeDoorRenderReceipt door = {0};
            M11_GameView_Draw(&view, frame, 320, 200);
            if (!dm2_v1_runtime_last_door_render_receipt(&door) ||
                !door.door_button_state) {
                fprintf(stderr, "button receipt valid=%d state=%d slot=%d\n",
                        door.valid, door.door_button_state, door.view_square);
                goto done;
            }
        }
        dm2_v1_runtime_tick();
        {
            DM2_V1_RuntimeDoorRenderReceipt door = {0};
            M11_GameView_Draw(&view, frame, 320, 200);
            if (!dm2_v1_runtime_last_door_render_receipt(&door) ||
                door.door_button_state) goto done;
        }
        for (int tick = 1; tick < 12; ++tick) dm2_v1_runtime_tick();
        passed = (dm2_v1_dungeon_get_tile_raw(dungeon, 7, 12, 4) & 7) != (raw & 7);
        if (passed && (!verify_wall_control(&view, dungeon, frame, 0x18u) ||
                       !verify_wall_control(&view, dungeon, frame, 0x17u) ||
                       !verify_key_hole(&view, profile, dungeon, frame))) {
            fputs("FAIL: DOS retail wall controls did not change state\n", stderr);
            passed = 0;
        }
    }
done:
    M11_GameView_Shutdown(&view);
    if (!passed) {
        fputs("FAIL: DOS retail door button did not move its door\n", stderr);
        return 1;
    }
    puts("PASS: DOS retail door, wall button, two-state switch and key hole");
    return 0;
}
