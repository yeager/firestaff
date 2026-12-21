#include "m11_game_view.h"
#include "dm2_v1_boot.h"
#include "dm2_v1_runtime.h"
#include "dm2_touch_click_zone_matrix_pc34_compat.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static int chest_zone_center(unsigned slot, int *x, int *y)
{
    static const int source_x[8] = {233, 233, 233, 233, 250, 267, 284, 301};
    static const int source_y[8] = {55, 72, 89, 106, 106, 106, 106, 106};
    if (slot >= 8u || !x || !y) return 0;
    for (unsigned i = 0; i < DM2_TOUCHCLICK_Compat_GetViewZoneCount(
             DM2_TOUCH_CLICK_VIEW_INVENTORY_PC34_COMPAT); ++i) {
        Dm2TouchClickZonePc34Compat zone;
        if (DM2_TOUCHCLICK_Compat_GetViewZone(
                DM2_TOUCH_CLICK_VIEW_INVENTORY_PC34_COMPAT, i, &zone) &&
            zone.commandId == 58u + slot &&
            zone.x == source_x[slot] && zone.y == source_y[slot] &&
            zone.w == 16 && zone.h == 16) {
            *x = zone.x + zone.w / 2;
            *y = zone.y + zone.h / 2;
            return 1;
        }
    }
    return 0;
}

int main(void)
{
    const char *archive = getenv("FIRESTAFF_DM2_DOS_ARCHIVE");
    const char *save_archive = getenv("FIRESTAFF_DM2_DOS_SAVE_ARCHIVE");
    static M11_GameViewState view;
    M11_GameLaunchSpec spec = {0};
    DM2_V1_BootStartupLaunch launch = {0};
    DM2_V1_BootStartupLaunch en_launch = {0};
    DM2_V1_BootProfile *profile;
    uint16_t owner, slots[8];
    char save[1024];
    int x, y, started = 0, ok = 0, stage = 0;
    uint32_t hash = 0, bytes = 0;
    if (!archive || !*archive || !save_archive || !*save_archive) return 77;
    { FILE *file = fopen(archive, "rb"); if (!file) return 77; fclose(file); }
    { FILE *file = fopen(save_archive, "rb"); if (!file) return 77; fclose(file); }
    if (snprintf(save, sizeof(save), "%s::data/sksave2.bak", save_archive) >=
        (int)sizeof(save)) return 1;
    if (!dm2_v1_boot_startup_launch_alloc(save_archive, &en_launch) ||
        !en_launch.profile ||
        en_launch.profile->platform != DM2_PLATFORM_PC_EN ||
        !dm2_v1_boot_gdat_typed_raw_asset_proof(
            en_launch.profile, 1, 0, 4, 0, 2166136261u,
            &hash, &bytes) || hash != 0xd12b5b6cu || bytes != 17588u) {
        dm2_v1_boot_startup_launch_cleanup(&en_launch);
        return 1;
    }
    dm2_v1_boot_startup_launch_cleanup(&en_launch);
    hash = bytes = 0;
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
    if (profile->platform != DM2_PLATFORM_PC_FR ||
        !dm2_v1_boot_gdat_typed_raw_asset_proof(
            profile, 1, 0, 4, 0, 2166136261u, &hash, &bytes) ||
        hash != 0xd12b5b6cu || bytes != 17588u) goto done;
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
    if (!dm2_v1_runtime_get_open_chest(&owner, slots) ||
        owner != 0x2400u || slots[0] != 0x1400u ||
        !chest_zone_center(0, &x, &y)) goto done;
    /* The former RAW4-derived point is an inventory pouch, not chest
     * event 58. It must not withdraw the saved chest child. */
    (void)M11_GameView_HandlePointerButton(&view, 6, 120,
        DM1_V1_MOUSE_MASK_LEFT_PC34);
    if (dm2_v1_runtime_get_leader_hand_object() != 0xffffu ||
        !dm2_v1_runtime_get_open_chest(&owner, slots) ||
        slots[0] != 0x1400u) goto done;
    (void)M11_GameView_HandlePointerButtonRelease(&view, 6, 120,
        DM1_V1_MOUSE_MASK_LEFT_PC34);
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
    for (unsigned slot = 1; slot < 8; ++slot) {
        int tx, ty;
        if (!chest_zone_center(slot, &tx, &ty)) goto done;
        stage = 4 + (int)slot;
        if (M11_GameView_HandlePointerButton(&view, tx, ty,
                DM1_V1_MOUSE_MASK_LEFT_PC34) != M11_GAME_INPUT_REDRAW ||
            dm2_v1_runtime_get_leader_hand_object() != 0xffffu ||
            !dm2_v1_runtime_get_open_chest(&owner, slots) ||
            slots[slot] != 0x1400u || slots[0] != 0xffffu) goto done;
        (void)M11_GameView_HandlePointerButtonRelease(&view, tx, ty,
            DM1_V1_MOUSE_MASK_LEFT_PC34);
        if (M11_GameView_HandlePointerButton(&view, tx, ty,
                DM1_V1_MOUSE_MASK_LEFT_PC34) != M11_GAME_INPUT_REDRAW ||
            dm2_v1_runtime_get_leader_hand_object() != 0x1400u ||
            !dm2_v1_runtime_get_open_chest(&owner, slots) ||
            slots[slot] != 0xffffu) goto done;
        (void)M11_GameView_HandlePointerButtonRelease(&view, tx, ty,
            DM1_V1_MOUSE_MASK_LEFT_PC34);
    }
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
    if (!ok) { fprintf(stderr, "FAIL: French DOS chest pointer with English save fixture stage=%d hand=%04x\n", stage, (unsigned)dm2_v1_runtime_get_leader_hand_object()); return 1; }
    puts("PASS: French DOS M11 chest pointer with English save fixture");
    return 0;
}
