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
    uint32_t hash = 2166136261u;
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

    /* This authenticated DOS pose contains a front alcove item. SkWinCore.cpp
     * DRAW_ALCOVE_ITEMS -> DRAW_ITEM uses skval1.h's slot 2 displacement
     * twice before QUERY_TEMP_PICST stretches its offsets. This full viewport
     * digest is a Firestaff regression, not original-executable pixel parity. */
    dm2_v1_runtime_set_position(7, 21, 8, 3);
    dm2_v1_runtime_tick();
    M11_GameView_Draw(&view, frame, 320, 200);
    for (int row = 33; row < 169; ++row)
        for (int col = 0; col < 224; ++col) {
            hash ^= frame[row * 320 + col];
            hash *= 16777619u;
        }
    passed = hash == UINT32_C(0xbe143762);
    if (passed) {
        const DM2_V1_DungeonData *dungeon =
            (const DM2_V1_DungeonData *)profile->dungeon_data;
        DM2_V1_RuntimeFrameOwnershipReceipt owner;
        const int first = dm2_v1_dungeon_get_first_thing(dungeon, 0, 6, 4);
        if (first != 0xc863 ||
            dm2_v1_dungeon_get_next_thing(dungeon, (uint16_t)first) !=
                DM2_THING_END_MARKER) {
            fputs("FAIL: DOS map-0 empty alcove source chain changed\n", stderr);
            passed = 0;
        } else {
            /* SUMMARIZE_STONE_ROOM gives the DB2-only wall an end-marker
             * post-actuator root. DRAW_ALCOVE_ITEMS then draws no item. */
            dm2_v1_runtime_set_position(0, 3, 4, 1);
            M11_GameView_Draw(&view, frame, 320, 200);
            if (!dm2_v1_runtime_last_frame_ownership(&owner) ||
                !view.dm2LastRuntimeFrameAccepted ||
                !view.dm2LastRuntimeNoCoreFallbacks ||
                view.dm2LastRuntimeFallbackDrawCount != 0 ||
                owner.blocked_material_draws != 0 ||
                owner.wall_ornament_material_required_mask !=
                    owner.wall_ornament_material_consumed_mask) {
                fputs("FAIL: DOS map-0 empty alcove blocked its wall ornament\n",
                      stderr);
                passed = 0;
            }
        }
    }
done:
    M11_GameView_Shutdown(&view);
    if (!passed) {
        fprintf(stderr, "FAIL: DOS alcove item viewport hash %08x\n", hash);
        return 1;
    }
    puts("PASS: authentic DOS alcove item placement and empty alcove frame are admitted");
    return 0;
}
