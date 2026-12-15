#include "m11_game_view.h"
#include "dm2_v1_boot.h"
#include "dm2_v1_dungeon_loader.h"
#include "dm2_v1_runtime.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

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
    int x = -1, y = -1;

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
    /* Test-only pose at a real retail floor item, shared with the Mac
     * source census. No record or resource is injected. */
    if (!dungeon || dm2_v1_dungeon_get_first_thing(dungeon, 9, 1, 6) != 0x2831)
        goto fail;
    dm2_v1_runtime_set_position(9, 1, 7, 0);
    M11_GameView_Draw(&view, frame, 320, 200);
    for (int sy = 40; sy < 176 && x < 0; ++sy)
        for (int sx = 0; sx < 224; ++sx)
            if (dm2_v1_runtime_route_viewport_click(sx, sy, &hit) &&
                hit.target_kind == 1 && hit.object_id == 0x2831) {
                x = sx;
                y = sy;
                break;
            }
    if (x < 0 || dm2_v1_runtime_get_leader_hand_object() != 0xffffu ||
        M11_GameView_HandlePointerButton(&view, x, y,
            DM1_V1_MOUSE_MASK_LEFT_PC34) != M11_GAME_INPUT_REDRAW ||
        dm2_v1_runtime_get_leader_hand_object() != 0x2831u ||
        dm2_v1_dungeon_get_first_thing(dungeon, 9, 1, 6) == 0x2831)
        goto fail;
    M11_GameView_Draw(&view, frame, 320, 200);
    {
        DM2_V1_BootExpandedRectReceipt scene, zone;
        int placed = 0;
        if (!dm2_v1_boot_query_expanded_rect_receipt(profile, 7u, &scene))
            goto fail;
        for (int cell = 2; cell < 4 && !placed; ++cell) {
            if (!dm2_v1_boot_query_expanded_rect_receipt(
                    profile, (uint16_t)(0x2f8u + cell), &zone)) goto fail;
            for (int sy = zone.rect.y; sy < zone.rect.y + zone.rect.h && !placed; ++sy)
                for (int sx = zone.rect.x; sx < zone.rect.x + zone.rect.w; ++sx) {
                    int px = sx + scene.rect.x, py = sy + scene.rect.y;
                    if (dm2_v1_runtime_route_viewport_click(px, py, &hit)) continue;
                    if (M11_GameView_HandlePointerButton(&view, px, py,
                            DM1_V1_MOUSE_MASK_LEFT_PC34) != M11_GAME_INPUT_REDRAW)
                        continue;
                    if (dm2_v1_runtime_get_leader_hand_object() != 0xffffu ||
                        dm2_v1_dungeon_get_first_thing(dungeon, 9, 1, 6) !=
                            (uint16_t)(0x2831u | ((unsigned)cell << 14)))
                        goto fail;
                    placed = 1;
                    break;
                }
        }
        if (!placed) {
            fprintf(stderr, "No floor placement scene=%d,%d %dx%d lastZone=%d,%d %dx%d\n",
                    scene.rect.x, scene.rect.y, scene.rect.w, scene.rect.h,
                    zone.rect.x, zone.rect.y, zone.rect.w, zone.rect.h);
            goto fail;
        }
    }
    M11_GameView_Shutdown(&view);
    puts("PASS: DOS retail floor item transfers to the leader hand and back");
    return 0;
fail:
    fprintf(stderr, "FAIL: DOS retail floor pickup at %d,%d hand=%04x\n",
            x, y, (unsigned)dm2_v1_runtime_get_leader_hand_object());
    M11_GameView_Shutdown(&view);
    return 1;
}
