#include "m11_game_view.h"
#include "dm2_v1_boot.h"
#include "dm2_v1_runtime.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

int main(void)
{
    const char *archive = getenv("FIRESTAFF_DM2_DOS_ARCHIVE");
    static M11_GameViewState view;
    M11_GameLaunchSpec spec = {0};
    DM2_V1_BootStartupLaunch launch = {0};
    DM2_V1_BootProfile *profile;
    DM2_V1_BootExpandedRectReceipt rect;
    uint16_t owner, slots[8];
    char save[1024];
    int x, y, started = 0, ok = 0, stage = 0;
    if (!archive || !*archive) return 77;
    { FILE *file = fopen(archive, "rb"); if (!file) return 77; fclose(file); }
    if (snprintf(save, sizeof(save), "%s::data/sksave2.bak", archive) >=
        (int)sizeof(save)) return 1;
    spec.gameId = "dm2"; spec.sourceId = "dm2";
    spec.title = "DUNGEON MASTER II"; spec.dataDir = archive;
    spec.launcherOptionsBound = 1;
    spec.presentationWidth = 320; spec.presentationHeight = 200;
    M11_GameView_Init(&view);
    if (!M11_GameView_Start(&view, &spec) || !view.dm2BootProfile) goto done;
    started = 1;
    stage = 1;
    profile = (DM2_V1_BootProfile *)view.dm2BootProfile;
    launch.profile = profile;
    if (!dm2_v1_boot_prepare_sksave_resume_path(&launch, save) ||
        !dm2_v1_boot_commit_sksave_resume_session(profile) ||
        dm2_v1_runtime_set_champion_inventory_object(1, 21, 0xffffu) != 0 ||
        dm2_v1_runtime_set_leader_hand_object(0xffffu) != 0 ||
        dm2_v1_runtime_set_champion_inventory_object(3, 1, 0x2400u) != 0 ||
        !dm2_v1_runtime_activate_action_hand(3, 1)) goto done;
    view.dm2State.startup_menu_active = 0;
    view.dm2State.level_loaded = 1;
    view.inventoryPanelActive = 1;
    stage = 2;
    if (!dm2_v1_runtime_open_active_hand_chest()) goto done;
    memset(&rect, 0, sizeof(rect));
    if (!dm2_v1_runtime_get_open_chest(&owner, slots) ||
        owner != 0x2400u || slots[0] != 0x1400u ||
        !dm2_v1_boot_query_expanded_rect_receipt(profile, 0xe5, &rect) ||
        !rect.valid) goto done;
    x = rect.rect.x / 2 + rect.rect.w / 2;
    y = rect.rect.y / 2 + rect.rect.h / 2;
    stage = 3;
    {
        M11_GameInputResult input = M11_GameView_HandlePointerButton(
            &view, x, y, DM1_V1_MOUSE_MASK_LEFT_PC34);
        if (input != M11_GAME_INPUT_REDRAW ||
            dm2_v1_runtime_get_leader_hand_object() != 0x1400u ||
            !dm2_v1_runtime_get_open_chest(&owner, slots) ||
            slots[0] != 0xffffu) {
            fprintf(stderr,
                    "chest click x=%d y=%d result=%d hand=%04x slot=%04x\n",
                    x, y, input,
                    (unsigned)dm2_v1_runtime_get_leader_hand_object(),
                    (unsigned)slots[0]);
            goto done;
        }
    }
    (void)M11_GameView_HandlePointerButtonRelease(&view, x, y,
        DM1_V1_MOUSE_MASK_LEFT_PC34);
    if (M11_GameView_HandlePointerButton(&view, x, y,
            DM1_V1_MOUSE_MASK_LEFT_PC34) != M11_GAME_INPUT_REDRAW ||
        dm2_v1_runtime_get_leader_hand_object() != 0xffffu ||
        !dm2_v1_runtime_get_open_chest(&owner, slots) ||
        slots[0] != 0x1400u ||
        !dm2_v1_runtime_close_open_chest() ||
        !dm2_v1_runtime_get_active_hand_chest(&owner, slots) ||
        slots[0] != 0x1400u) goto done;
    ok = 1;
done:
    if (started) M11_GameView_Shutdown(&view);
    if (!ok) { fprintf(stderr, "FAIL: DOS chest pointer slot 38 stage=%d hand=%04x\n", stage, (unsigned)dm2_v1_runtime_get_leader_hand_object()); return 1; }
    puts("PASS: original DOS chest pointer slot 38");
    return 0;
}
