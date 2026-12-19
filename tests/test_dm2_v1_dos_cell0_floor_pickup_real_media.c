#include "m11_game_view.h"
#include "dm2_v1_boot.h"
#include "dm2_v1_dungeon_loader.h"
#include "dm2_v1_runtime.h"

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
    if (!dungeon || dm2_v1_dungeon_get_square_type(dungeon, 9, 1, 6) != 1 ||
        dm2_v1_dungeon_get_first_thing(dungeon, 9, 1, 6) != 0x2831 ||
        dm2_v1_runtime_set_leader_hand_object(0xffffu) != 0)
        goto fail;
    view.dm2State.startup_menu_active = 0;
    view.dm2State.level_loaded = 1;
    dm2_v1_runtime_set_position(9, 1, 6, 0);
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
    M11_GameView_Shutdown(&view);
    puts("PASS: original DOS same-square DB10 pickup");
    return 0;
fail:
    fprintf(stderr, "FAIL: DOS same-square DB10 pickup at %d,%d\n",
            click_x, click_y);
    if (started) M11_GameView_Shutdown(&view);
    return 1;
}
