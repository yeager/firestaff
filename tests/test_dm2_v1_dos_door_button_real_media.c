#include "m11_game_view.h"
#include "dm2_v1_boot.h"
#include "dm2_v1_dungeon_loader.h"
#include "dm2_v1_runtime.h"
#include "dm2_v1_viewport_renderer.h"

#include <stdio.h>
#include <stdlib.h>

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
    }
done:
    M11_GameView_Shutdown(&view);
    if (!passed) {
        fputs("FAIL: DOS retail door button did not move its door\n", stderr);
        return 1;
    }
    puts("PASS: DOS retail door button schedules and moves its door");
    return 0;
}
