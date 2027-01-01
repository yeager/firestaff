/* DOS New Game: it rains when the game begins. From the passage at map 18
 * the rain is seen through the mouth of the cave and nowhere else
 * (SKULLWIN/c_gui_vp.cpp:993-1053 and 4735-4767, word 99 of the floor
 * picture). Each drawing takes new random numbers, so two drawings of the same
 * tick differ where rain falls. */

#include "m11_game_view.h"
#include "dm2_v1_boot.h"
#include "dm2_v1_dungeon_loader.h"
#include "dm2_v1_runtime.h"
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>

int main(void)
{
    const char *archive = getenv("FIRESTAFF_DM2_DOS_ARCHIVE");
    M11_GameViewState view;
    M11_GameLaunchSpec spec = {0};
    DM2_V1_BootProfile *profile;
    DM2_V1_StartupMenuPointerLayout menu;
    uint8_t frame[320 * 200];
    uint8_t second[320 * 200];
    int inside = 0, outside = 0;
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
            DM1_V1_MOUSE_MASK_LEFT_PC34) != M11_GAME_INPUT_REDRAW)
        goto done;

    dm2_v1_runtime_set_position(18, 1, 6, 2);
    /* It rains now and then; wait for it. */
    for (int wait = 0; wait < 400 && inside == 0; ++wait) {
        for (int i = 0; i < 20; ++i) M11_GameView_AdvanceIdleTick(&view);
        outside = 0;
        M11_GameView_Draw(&view, frame, 320, 200);
        M11_GameView_Draw(&view, second, 320, 200);
        for (int y = 0; y < 200; ++y)
            for (int x = 0; x < 320; ++x)
                if (frame[y * 320 + x] != second[y * 320 + x]) {
                    if (x >= 41 && x < 181 && y >= 53 && y < 159) ++inside;
                    else ++outside;
                }
        if (inside) printf("after %d ticks\n", (wait + 1) * 20);
    }
    printf("rain points: %d in the cave mouth, %d elsewhere\n", inside, outside);
    passed = inside > 20 && outside == 0;

done:
    M11_GameView_Shutdown(&view);
    if (!passed) {
        fputs("FAIL: rain is seen through the mouth of the cave\n", stderr);
        return 1;
    }
    puts("PASS: rain is seen through the mouth of the cave");
    return 0;
}
