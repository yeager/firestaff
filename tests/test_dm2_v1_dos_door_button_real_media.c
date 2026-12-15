#include "m11_game_view.h"
#include "dm2_v1_boot.h"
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
                       !verify_wall_control(&view, dungeon, frame, 0x17u))) {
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
    puts("PASS: DOS retail door, wall button and two-state switch");
    return 0;
}
