#include "m11_game_view.h"
#include "dm2_v1_boot.h"
#include "dm2_v1_runtime.h"
#include "dm2_v1_record_pool_pc34_compat.h"
#include "dm2_v1_game_load_world_owner.h"
#include "dm2_v1_sksave_game_load_owner.h"
#include "dm2_touch_click_zone_matrix_pc34_compat.h"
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
    DM2_V1_SksaveGameLoadOwner *source;
    DM2_V1_GameLoadRuntimeSessionCandidate *candidate;
    uint8_t *record, *container;
    uint16_t box, word, values[10], ids[10];
    uint8_t cls2;
    int16_t order[10], counts[10];
    char save[1024];
    int leader, started = 0, ok = 0, stage = 0, zone_found = 0;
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
    profile = (DM2_V1_BootProfile *)view.dm2BootProfile;
    if (profile->platform != DM2_PLATFORM_PC_EN) goto done;
    launch.profile = profile;
    stage = 1;
    if (!dm2_v1_boot_prepare_sksave_resume_path(&launch, save)) goto done;
    source = profile->sksave_game_load_source;
    candidate = profile->game_load_runtime_session_candidate;
    if (!source || !candidate ||
        !(record = dm2_v1_record_pool_address_mut(&source->record_pools,
                                                   0x2805))) goto done;
    /* SKSAVE2.BAK provides the DB9 moneybox and DB10 child. Isolate a
     * one-coin stack of source denomination slot 5 in memory only. */
    word = (uint16_t)((record[2] | ((uint16_t)record[3] << 8)) & 0xc080u);
    word |= 6u;
    record[2] = (uint8_t)word;
    record[3] = (uint8_t)(word >> 8);
    leader = source->state.leader_index;
    if (leader < 0 || leader >= source->state.champion_count) goto done;
    source->heroes[3].item[1] = (int16_t)0xa401u;
    container = dm2_v1_record_pool_address_mut(&source->record_pools, 0x2401);
    if (!container) goto done;
    container[2] = 0x05u;
    container[3] = 0xa8u;
    source->leader_hand_root = DM2_V1_RECORD_HANDLE_NULL;
    source->heroes[leader].item[0] = DM2_V1_RECORD_HANDLE_NULL;
    dm2_v1_game_load_runtime_session_candidate_free(candidate);
    if (!dm2_v1_game_load_runtime_session_candidate_init_from_sksave(
            candidate, source) ||
        !dm2_v1_boot_commit_sksave_resume_session(profile) ||
        !dm2_v1_runtime_activate_action_hand(3, 1)) goto done;
    view.dm2State.startup_menu_active = 0;
    view.dm2State.level_loaded = 1;
    view.inventoryPanelActive = 0;
    stage = 2;
    if (!dm2_v1_runtime_get_active_moneybox(&box, &cls2) ||
        box != 0xa401u ||
        !dm2_v1_runtime_get_active_moneybox_coins(
            order, counts, values, ids) ||
        order[5] != 0 || ids[0] != 0x106u || counts[0] != 1)
        goto done;
    for (unsigned i = 0; i < DM2_TOUCHCLICK_Compat_GetViewZoneCount(
             DM2_TOUCH_CLICK_VIEW_INVENTORY_PC34_COMPAT); ++i) {
        Dm2TouchClickZonePc34Compat zone;
        if (DM2_TOUCHCLICK_Compat_GetViewZone(
                DM2_TOUCH_CLICK_VIEW_INVENTORY_PC34_COMPAT, i, &zone) &&
            zone.commandId == 233u && zone.x == 291 && zone.y == 92 &&
            zone.w == 27 && zone.h == 32) zone_found = 1;
    }
    if (!zone_found) goto done;
    stage = 3;
    if (M11_GameView_HandlePointerButton(&view, 304, 108,
            DM1_V1_MOUSE_MASK_LEFT_PC34) != M11_GAME_INPUT_REDRAW ||
        dm2_v1_runtime_get_leader_hand_object() != 0xa805u ||
        !dm2_v1_runtime_get_active_moneybox_coins(
            order, counts, values, ids) || counts[0] != 0) goto done;
    (void)M11_GameView_HandlePointerButtonRelease(&view, 304, 108,
        DM1_V1_MOUSE_MASK_LEFT_PC34);
    stage = 4;
    if (M11_GameView_HandlePointerButton(&view, 304, 108,
            DM1_V1_MOUSE_MASK_LEFT_PC34) != M11_GAME_INPUT_REDRAW ||
        dm2_v1_runtime_get_leader_hand_object() != 0xffffu ||
        !dm2_v1_runtime_get_active_moneybox_coins(
            order, counts, values, ids) || counts[0] != 1) goto done;
    ok = 1;
done:
    if (started) M11_GameView_Shutdown(&view);
    if (!ok) {
        fprintf(stderr, "FAIL: DOS M11 moneybox pointer stage=%d hand=%04x\n",
                stage, (unsigned)dm2_v1_runtime_get_leader_hand_object());
        return 1;
    }
    puts("PASS: original DOS M11 moneybox pointer withdrawal and deposit");
    return 0;
}
