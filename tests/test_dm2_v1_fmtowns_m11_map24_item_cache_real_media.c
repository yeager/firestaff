#include "m11_game_view.h"
#include "dm2_v1_boot.h"
#include "dm2_v1_runtime.h"
#include "dm2_v1_startup_menu.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

int main(void)
{
    const char *archive = getenv("FIRESTAFF_DM2_FMTOWNS_ARCHIVE");
    M11_GameViewState view;
    M11_GameLaunchSpec spec;
    DM2_V1_StartupMenuPointerLayout menu;
    DM2_V1_BootProfile *profile;
    DM2_V1_ViewportM11FrameReceipt receipt;
    DM2_V1_RuntimeFrameOwnershipReceipt ownership;
    uint8_t pixels[320u * 200u];
    int stage = 0, started = 0;

    if (!archive || !archive[0]) return 77;
    memset(&spec, 0, sizeof(spec));
    spec.gameId = "dm2";
    spec.sourceId = "dm2";
    spec.title = "DUNGEON MASTER II";
    spec.dataDir = archive;
    spec.launcherOptionsBound = 1;
    spec.presentationWidth = 320;
    spec.presentationHeight = 200;
    M11_GameView_Init(&view);
    if (!M11_GameView_Start(&view, &spec) || !view.dm2BootProfile) goto fail;
    started = 1;
    M11_GameView_SetBootProbeMode(&view, 1);
    stage = 1;
    for (unsigned tick = 0; tick < 10000u &&
         !view.dm2FmtownsTitleFinished && !view.dm2FmtownsTitleRejected;
         ++tick) (void)M11_GameView_AdvanceIdleTick(&view);
    M11_GameView_Draw(&view, pixels, 320, 200);
    profile = (DM2_V1_BootProfile *)view.dm2BootProfile;
    if (!view.dm2FmtownsTitleFinished || view.dm2FmtownsTitleRejected ||
        !view.dm2State.startup_menu_active ||
        !dm2_v1_boot_startup_menu_pointer_layout(profile, &menu) ||
        !menu.valid || menu.new_game.w <= 0 || menu.new_game.h <= 0)
        goto fail;
    stage = 2;
    if (M11_GameView_HandlePointerButton(&view,
            menu.new_game.x + menu.new_game.w / 2,
            menu.new_game.y + menu.new_game.h / 2,
            DM1_V1_MOUSE_MASK_LEFT_PC34) != M11_GAME_INPUT_REDRAW ||
        !view.dm2State.startup_menu_active || view.dm2State.level_loaded ||
        !dm2_v1_boot_prepared_new_game_world_readonly(profile) ||
        M11_GameView_HandlePointerButton(&view, 100, 60,
            DM1_V1_MOUSE_MASK_LEFT_PC34) != M11_GAME_INPUT_REDRAW ||
        view.dm2State.startup_menu_active || !view.dm2State.level_loaded)
        goto fail;

    /* Original map-41 DB1 admits the party to the map-24 item corridor. */
    dm2_v1_runtime_set_position(41, 6, 21, 2);
    stage = 3;
    if (dm2_v1_runtime_move(2) != 0 ||
        ((DM2_V1_GameState *)profile->dm2_state)->current_level != 24 ||
        dm2_v1_runtime_get_party_x() != 7 ||
        dm2_v1_runtime_get_party_y() != 1 ||
        dm2_v1_runtime_turn(1) != 0 ||
        dm2_v1_runtime_get_party_dir() != 3) goto fail;
    for (int target_x = 6; target_x >= 5; --target_x) {
        int moved = 0;
        for (int retry = 0; retry < 32; ++retry) {
            if (dm2_v1_runtime_move(3) == 0) { moved = 1; break; }
            dm2_v1_runtime_tick();
        }
        stage = 4;
        if (!moved || dm2_v1_runtime_get_party_x() != target_x ||
            dm2_v1_runtime_get_party_y() != 1) goto fail;
        M11_GameView_Draw(&view, pixels, 320, 200);
        memset(&receipt, 0, sizeof(receipt));
        memset(&ownership, 0, sizeof(ownership));
        (void)dm2_v1_runtime_last_m11_frame_receipt(&receipt);
        (void)dm2_v1_runtime_last_frame_ownership(&ownership);
        stage = 5;
        if (!view.dm2LastRuntimeFrameAccepted || !receipt.valid ||
            !ownership.valid || ownership.blocked_material_draws != 0)
            goto fail;
        if (target_x == 6 && (receipt.item_material_plan_required ||
            dm2_v1_runtime_last_item_material_trace_count() != 0)) goto fail;
    }
    stage = 6;
    if (!receipt.item_material_plan_required ||
        !receipt.item_material_plan_consumed ||
        receipt.item_material_plan_command_count != 86 ||
        dm2_v1_runtime_last_item_material_trace_count() != 86)
        goto fail;
    M11_GameView_Shutdown(&view);
    puts("PASS: original FM Towns teleporter reaches map-24 pile and presents 86 item materials");
    return 0;
fail:
    if (started) M11_GameView_Shutdown(&view);
    fprintf(stderr, "FAIL: FM Towns map-24 item cache stage=%d\n", stage);
    return 1;
}
