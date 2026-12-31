#include "m11_game_view.h"
#include "dm2_v1_boot.h"
#include "dm2_v1_dungeon_input_owner.h"
#include "dm2_v1_game_load_world_owner.h"
#include "dm2_v1_party.h"
#include "dm2_v1_record_pool_pc34_compat.h"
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
    DM2_V1_SkprojectQueryCls2Receipt cls2_receipt;
    const DM2_V1_DungeonData *dungeon;
    const DM2_V1_RecordPoolSet *pools;
    const DM2_V1_AssetLoader *loader;
    DM2_V1_BootProfile *profile;
    DM2_V1_RuntimeSourceHeroStateReceipt hero;
    DM2_V1_SessionState snapshot;
    DM2_V1_SourceTimer timer;
    DM2_V1_Hero snapshot_hero;
    char save[1024];
    uint8_t cls2 = 0xffu, *record, *raw_record;
    uint32_t flask, equipped_before;
    int x, y, tick, started = 0, ok = 0, stage = 0;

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
    if (!candidate || candidate->party.hero[0].item[0] != 0x2000 ||
        candidate->party.hero[0].curHP <= 0 ||
        !(record = dm2_v1_record_pool_address_mut(
              &candidate->record_pools, 0x2000)) ||
        !(raw_record = (uint8_t *)(uintptr_t)
          dm2_v1_dungeon_get_thing_record(
              (DM2_V1_DungeonData *)profile->dungeon_data,
              0x2000u, NULL, NULL, NULL))) goto done;
    if (candidate->record_pools.source_words_big_endian) {
        if (record[2] != 0x14u || record[3] != 0u) goto done;
        record[2] = raw_record[2] = 0x0cu;
        record[3] = raw_record[3] = 0u;
    } else {
        if (record[2] != 0u || record[3] != 0x14u) goto done;
        record[2] = raw_record[2] = 0u;
        record[3] = raw_record[3] = 0x0cu;
    }
    candidate->party.hero[0].item[0] = -1;
    candidate->leader_hand_record = 0x2000;
    candidate->party.hero[0].ench_aura = 2;
    candidate->party.hero[0].ench_power = 0;
    for (int i = 1; i < DM2_MAX_HEROES; ++i)
        candidate->party.hero[i].ench_power = 0;
    stage = 2;
    if (!dm2_v1_boot_commit_sksave_resume_session(profile) ||
        !dm2_v1_runtime_activate_action_hand(0, 0) ||
        dm2_v1_runtime_get_leader_hand_object() != 0x2000u ||
        !dm2_v1_dungeon_input_owner_init(&owner, profile->graphics_md5) ||
        !find_mouth(&owner, &x, &y)) goto done;
    tick = dm2_v1_runtime_get_tick_count();
    view.dm2State.startup_menu_active = 0;
    view.dm2State.level_loaded = 1;
    view.inventoryPanelActive = 1;
    stage = 3;
    equipped_before = dm2_v1_runtime_get_champion_inventory_object(0, 0);
    if (equipped_before == 0x2000u) goto done;
    if (M11_GameView_HandlePointerButton(&view, x, y,
            DM1_V1_MOUSE_MASK_LEFT_PC34) != M11_GAME_INPUT_REDRAW ||
        !(flask = dm2_v1_runtime_get_leader_hand_object()) ||
        flask == 0xffffu ||
        !dm2_v1_runtime_live_missile_selector_context(
            &dungeon, &pools, &loader) || !pools ||
        !dm2_v1_skproject_query_cls2_from_record(
            (uint16_t)flask, pools, &cls2, &cls2_receipt) ||
        cls2 != 0x14u ||
        !dm2_v1_runtime_get_source_hero_state(0, &hero) ||
        hero.ench_aura != 2 || hero.ench_power != 12 ||
        (hero.heroflag & 0x3800u) != 0x3800u ||
        !dm2_v1_runtime_get_enchant_timer(0, &timer) ||
        timer.type != 0x48u || timer.actor != 1u || timer.value_a != 12 ||
        dm2_v1_source_timer_tick(&timer) !=
            /* Commands of a turn count from its own tick, one ahead. */
            ((uint32_t)(tick + 1 + 144) & DM2_V1_SOURCE_TIMER_TICK_MASK) ||
        !dm2_v1_runtime_get_session_snapshot(&snapshot) ||
        snapshot.original_leader_hand_object != flask) goto done;
    memcpy(&snapshot_hero, snapshot.original_champion_records[0],
           sizeof(snapshot_hero));
    if (snapshot_hero.ench_aura != 2 || snapshot_hero.ench_power != 12)
        goto done;
    if (dm2_v1_runtime_get_champion_inventory_object(0, 0) !=
        equipped_before) goto done;
    ok = 1;
done:
    if (started) M11_GameView_Shutdown(&view);
    if (!ok) {
        fprintf(stderr, "FAIL: DOS M11 kind6 mouth pointer stage=%d\n", stage);
        return 1;
    }
    puts("PASS: in-memory DOS kind6 potion reaches aura timer through M11 event 70");
    return 0;
}
