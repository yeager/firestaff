#include "m11_game_view.h"
#include "dm2_v1_boot.h"
#include "dm2_v1_dungeon_input_owner.h"
#include "dm2_v1_game_load_world_owner.h"
#include "dm2_v1_runtime.h"
#include "dm2_v1_skproject_core.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static int find_mouth(const DM2_V1_DungeonInputOwner *owner, int *out_x,
                      int *out_y)
{
    for (int y = 0; y < 200; ++y)
        for (int x = 0; x < 320; ++x) {
            DM2_V1_DungeonInputReceipt route;
            if (dm2_v1_dungeon_input_owner_route_pc_view(
                    owner, DM2_TOUCH_CLICK_VIEW_INVENTORY_PC34_COMPAT,
                    (int16_t)x, (int16_t)y, DM1_V1_MOUSE_MASK_LEFT_PC34,
                    NULL, NULL, &route) && route.accepted &&
                route.event_index == 70u) {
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
    DM2_V1_DungeonInputOwner owner;
    const DM2_V1_DungeonData *dungeon;
    const DM2_V1_RecordPoolSet *pools;
    const DM2_V1_AssetLoader *loader;
    DM2_V1_BootProfile *profile;
    DM2_V1_RuntimeSourceHeroStateReceipt before;
    DM2_V1_SessionState snapshot;
    uint32_t equipped_before;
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
    profile = (DM2_V1_BootProfile *)view.dm2BootProfile;
    launch.profile = profile;
    stage = 1;
    if (!dm2_v1_boot_prepare_sksave_resume_path(&launch, save)) goto done;
    candidate = (DM2_V1_GameLoadRuntimeSessionCandidate *)
        profile->game_load_runtime_session_candidate;
    if (!candidate || candidate->party.hero[1].item[9] != 0x2000 ||
        candidate->party.hero[0].curHP <= 0) goto done;
    {
        const uint8_t *pool_record = dm2_v1_record_pool_address(
            &candidate->record_pools, 0x2000);
        if (!pool_record || pool_record[2] != 0x00u ||
            pool_record[3] != 0x14u) goto done;
    }
    candidate->party.hero[1].item[9] = -1;
    candidate->leader_hand_record = 0x2000;
    stage = 2;
    if (!dm2_v1_boot_commit_sksave_resume_session(profile) ||
        !dm2_v1_runtime_activate_action_hand(0, 0) ||
        !dm2_v1_runtime_get_source_hero_state(0, &before) ||
        dm2_v1_runtime_get_leader_hand_object() != 0x2000u ||
        !dm2_v1_dungeon_input_owner_init(&owner, profile->graphics_md5) ||
        !find_mouth(&owner, &x, &y)) goto done;
    equipped_before = dm2_v1_runtime_get_champion_inventory_object(0, 0);
    if (equipped_before == 0x2000u ||
        (uint16_t)before.first_item == 0x2000u) goto done;
    view.dm2State.startup_menu_active = 0;
    view.dm2State.level_loaded = 1;
    view.inventoryPanelActive = 1;
    stage = 3;
    if (!dm2_v1_runtime_live_missile_selector_context(
            &dungeon, &pools, &loader) || !pools || !dungeon) goto done;
    {
        const uint8_t *pool_record = dm2_v1_record_pool_address(pools, 0x2000);
        const uint8_t *raw_record = dm2_v1_dungeon_get_thing_record(
            dungeon, 0x2000u, NULL, NULL, NULL);
        uint8_t pool_before[16], raw_before[16];
        int record_size = dm2_v1_record_pool_record_size(8);
        DM2_V1_RuntimeSourceHeroStateReceipt after;
        DM2_V1_SessionState snapshot_before;
        if (!pool_record || !raw_record || record_size < 4 ||
            record_size > (int)sizeof(pool_before) ||
            !dm2_v1_runtime_get_session_snapshot(&snapshot_before)) goto done;
        memcpy(pool_before, pool_record, (size_t)record_size);
        memcpy(raw_before, raw_record, (size_t)record_size);
        if (M11_GameView_HandlePointerButton(&view, x, y,
                DM1_V1_MOUSE_MASK_LEFT_PC34) != M11_GAME_INPUT_IGNORED ||
            dm2_v1_runtime_get_leader_hand_object() != 0x2000u ||
            !dm2_v1_runtime_get_source_hero_state(0, &after) ||
            memcmp(&after, &before, sizeof(before)) != 0 ||
            dm2_v1_runtime_get_champion_inventory_object(0, 0) != equipped_before ||
            !dm2_v1_runtime_get_session_snapshot(&snapshot) ||
            snapshot.original_leader_hand_object !=
                snapshot_before.original_leader_hand_object ||
            memcmp(snapshot.champion_data[0], snapshot_before.champion_data[0],
                   sizeof(DM2_ChampionRecord)) != 0 ||
            memcmp(pool_record, pool_before, (size_t)record_size) != 0 ||
            memcmp(raw_record, raw_before, (size_t)record_size) != 0) goto done;
    }
    ok = 1;
done:
    if (started) M11_GameView_Shutdown(&view);
    if (!ok) {
        fprintf(stderr, "FAIL: DOS M11 original empty-flask mouth rejection stage=%d\n", stage);
        return 1;
    }
    puts("PASS: original DOS empty flask rejected at M11 event 70 without mutation");
    return 0;
}
