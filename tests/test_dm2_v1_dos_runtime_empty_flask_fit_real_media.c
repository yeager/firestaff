#include "m11_game_view.h"
#include "dm2_v1_boot.h"
#include "dm2_v1_dungeon_input_owner.h"
#include "dm2_v1_game_load_world_owner.h"
#include "dm2_v1_runtime.h"
#include "dm2_v1_skproject_core.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static int select_hero_zero(M11_GameViewState *view,
                            const DM2_V1_BootProfile *profile)
{
    DM2_V1_DungeonInputOwner owner;
    if (!dm2_v1_dungeon_input_owner_init(&owner, profile->graphics_md5))
        return 0;
    for (int y = 0; y < 200; ++y)
        for (int x = 0; x < 320; ++x) {
            DM2_V1_DungeonInputReceipt route;
            if (dm2_v1_dungeon_input_owner_route_pc_view(
                    &owner, DM2_TOUCH_CLICK_VIEW_DUNGEON_PC34_COMPAT,
                    (int16_t)x, (int16_t)y, DM1_V1_MOUSE_MASK_LEFT_PC34,
                    NULL, NULL, &route) && route.event_index == 7u)
                return M11_GameView_HandlePointerButton(view, x, y,
                    DM1_V1_MOUSE_MASK_LEFT_PC34) == M11_GAME_INPUT_REDRAW;
        }
    return 0;
}

static int find_body_slot_two(const DM2_V1_BootProfile *profile,
                              int *out_x, int *out_y)
{
    DM2_V1_DungeonInputOwner owner;
    if (!profile || !out_x || !out_y ||
        !dm2_v1_dungeon_input_owner_init(&owner, profile->graphics_md5))
        return 0;
    for (int y = 0; y < 200; ++y)
        for (int x = 0; x < 320; ++x) {
            DM2_V1_DungeonInputReceipt route;
            if (dm2_v1_dungeon_input_owner_route_pc_view(&owner,
                    DM2_TOUCH_CLICK_VIEW_INVENTORY_PC34_COMPAT,
                    (int16_t)x, (int16_t)y, DM1_V1_MOUSE_MASK_LEFT_PC34,
                    NULL, NULL, &route) && route.accepted &&
                route.event_index == 30u) {
                *out_x = x;
                *out_y = y;
                return 1;
            }
        }
    return 0;
}

int main(void)
{
    const char *archive = getenv("FIRESTAFF_DM2_DOS_ARCHIVE");
    static M11_GameViewState view;
    M11_GameLaunchSpec spec = {0};
    DM2_V1_BootStartupLaunch launch = {0};
    DM2_V1_GameLoadRuntimeSessionCandidate *candidate;
    DM2_V1_BootProfile *profile;
    DM2_V1_ItemFitForEquipReceipt fit;
    DM2_V1_RuntimeSourceHeroStateReceipt hero_before, hero_after;
    DM2_V1_SessionState snapshot_before, snapshot_after;
    const DM2_V1_RecordPoolSet *pools;
    const DM2_V1_DungeonData *dungeon;
    const DM2_V1_AssetLoader *loader;
    uint8_t pool_before[16], raw_before[16];
    const uint8_t *pool_record, *raw_record;
    uint32_t slot_before;
    char save[1024];
    int record_size, started = 0, stage = 0, ok = 0;
    int body_x = -1, body_y = -1;

    if (!archive || !*archive) return 77;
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
    launch.profile = profile;
    stage = 1;
    if (!dm2_v1_boot_prepare_sksave_resume_path(&launch, save)) goto done;
    candidate = profile->game_load_runtime_session_candidate;
    if (!candidate || candidate->party.hero[0].item[0] != 0x2000 ||
        candidate->party.hero[0].curHP <= 0) goto done;
    pool_record = dm2_v1_record_pool_address(&candidate->record_pools, 0x2000);
    if (!pool_record || pool_record[2] != 0 || pool_record[3] != 0x14) goto done;
    candidate->party.hero[0].item[0] = -1;
    candidate->leader_hand_record = 0x2000;
    candidate->source_event_hero_index = 0;
    stage = 2;
    if (!dm2_v1_boot_commit_sksave_resume_session(profile) ||
        !dm2_v1_runtime_activate_action_hand(0, 0) ||
        dm2_v1_runtime_get_leader_hand_object() != 0x2000u ||
        !dm2_v1_runtime_get_source_hero_state(0, &hero_before) ||
        !dm2_v1_runtime_get_session_snapshot(&snapshot_before) ||
        !dm2_v1_runtime_live_missile_selector_context(
            &dungeon, &pools, &loader) || !dungeon || !pools || !loader ||
        !dm2_v1_is_item_fit_for_equip_receipt(loader, 19, 20, 2, 0, 0, &fit) ||
        !fit.accepted || fit.result != 0 || fit.equip_flags != 0x20 ||
        !dm2_v1_is_item_fit_for_equip_receipt(loader, 19, 20, 13, 0, 0, &fit) ||
        !fit.accepted || fit.result == 0) goto done;
    slot_before = dm2_v1_runtime_get_champion_inventory_object(0, 2);
    if (slot_before == 0x2000u) goto done;
    pool_record = dm2_v1_record_pool_address(pools, 0x2000);
    raw_record = dm2_v1_dungeon_get_thing_record(dungeon, 0x2000u, NULL, NULL, NULL);
    record_size = dm2_v1_record_pool_record_size(8);
    if (!pool_record || !raw_record || record_size < 4 ||
        record_size > (int)sizeof(pool_before)) goto done;
    memcpy(pool_before, pool_record, (size_t)record_size);
    memcpy(raw_before, raw_record, (size_t)record_size);
    stage = 3;
    view.dm2State.startup_menu_active = 0;
    view.dm2State.level_loaded = 1;
    if (!select_hero_zero(&view, profile) ||
        dm2_v1_runtime_get_inventory_eye_champion_index() != 0) {
        fprintf(stderr, "portrait selection failed eye=%d\n",
                dm2_v1_runtime_get_inventory_eye_champion_index());
        goto done;
    }
    if (!dm2_v1_runtime_get_source_hero_state(0, &hero_before) ||
        !dm2_v1_runtime_get_session_snapshot(&snapshot_before)) goto done;
    stage = 4;
    if (dm2_v1_runtime_click_item_slot(10, NULL) ||
        dm2_v1_runtime_get_leader_hand_object() != 0x2000u ||
        dm2_v1_runtime_get_champion_inventory_object(0, 2) != slot_before ||
        !dm2_v1_runtime_get_source_hero_state(0, &hero_after) ||
        memcmp(&hero_before, &hero_after, sizeof(hero_before)) != 0 ||
        !dm2_v1_runtime_get_session_snapshot(&snapshot_after) ||
        snapshot_after.original_leader_hand_object !=
            snapshot_before.original_leader_hand_object ||
        memcmp(snapshot_after.champion_data[0], snapshot_before.champion_data[0],
               sizeof(DM2_ChampionRecord)) != 0 ||
        memcmp(pool_record, pool_before, (size_t)record_size) != 0 ||
        memcmp(raw_record, raw_before, (size_t)record_size) != 0) goto done;
    /* DOS inventory event 30 selects CHARSHEET slot 2. Its input rectangle
     * is source-owned and can differ from RAW4 image placement. */
    stage = 5;
    if (!view.inventoryPanelActive ||
        !find_body_slot_two(profile, &body_x, &body_y) ||
        M11_GameView_HandlePointerButton(&view, body_x, body_y,
            DM1_V1_MOUSE_MASK_LEFT_PC34) != M11_GAME_INPUT_IGNORED ||
        dm2_v1_runtime_get_leader_hand_object() != 0x2000u ||
        dm2_v1_runtime_get_champion_inventory_object(0, 2) != slot_before ||
        !dm2_v1_runtime_get_source_hero_state(0, &hero_after) ||
        memcmp(&hero_before, &hero_after, sizeof(hero_before)) != 0 ||
        !dm2_v1_runtime_get_session_snapshot(&snapshot_after) ||
        snapshot_after.original_leader_hand_object !=
            snapshot_before.original_leader_hand_object ||
        memcmp(snapshot_after.champion_data[0], snapshot_before.champion_data[0],
               sizeof(DM2_ChampionRecord)) != 0 ||
        memcmp(pool_record, pool_before, (size_t)record_size) != 0 ||
        memcmp(raw_record, raw_before, (size_t)record_size) != 0) goto done;
    stage = 6;
    if (M11_GameView_HandlePointerButton(&view, 209, 44,
            DM1_V1_MOUSE_MASK_LEFT_PC34) != M11_GAME_INPUT_REDRAW ||
        view.inventoryPanelActive ||
        dm2_v1_runtime_get_inventory_eye_champion_index() != -1 ||
        dm2_v1_runtime_get_leader_hand_object() != 0x2000u ||
        dm2_v1_runtime_get_champion_inventory_object(0, 2) != slot_before ||
        memcmp(pool_record, pool_before, (size_t)record_size) != 0 ||
        memcmp(raw_record, raw_before, (size_t)record_size) != 0) goto done;
    ok = 1;
done:
    if (started) M11_GameView_Shutdown(&view);
    if (!ok) fprintf(stderr, "FAIL: DOS runtime empty-flask body fit stage=%d\n", stage);
    else puts("PASS: original DOS empty flask rejected by runtime body-slot fit");
    return ok ? 0 : 1;
}
