#include "m11_game_view.h"
#include "dm2_v1_boot.h"
#include "dm2_v1_asset_loader.h"
#include "dm2_v1_dungeon_loader.h"
#include "dm2_v1_record_pool_pc34_compat.h"
#include "dm2_v1_runtime.h"
#include "dm2_v1_skproject_core.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* Loading renumbers the records, so the chest is found on its tile. */
static uint16_t g_chest;

static int find_click(int opening, M11_GameViewState *view, DM2_V1_DungeonData *dungeon,
                      uint8_t frame[320 * 200], int *out_x, int *out_y)
{
    DM2_V1_RuntimeViewportClickReceipt hit;
    for (int dy = -2; dy <= 2; ++dy)
        for (int dx = -2; dx <= 2; ++dx) {
            int x = 5 + dx, y = 4 + dy;
            if (x < 0 || y < 0 || x >= dungeon->level_widths[34] ||
                y >= dungeon->level_heights[34] ||
                dm2_v1_dungeon_get_square_type(dungeon, 34, x, y) != 1)
                continue;
            for (int dir = 0; dir < 4; ++dir) {
                dm2_v1_runtime_set_position(34, x, y, dir);
                view->dm2State.party_x = x;
                view->dm2State.party_y = y;
                view->dm2State.party_dir = dir;
                M11_GameView_Draw(view, frame, 320, 200);
                for (int py = 40; py < 176; ++py)
                    for (int px = 0; px < 224; ++px)
                        if (dm2_v1_runtime_route_viewport_click(px, py, &hit) &&
                            hit.accepted && hit.target_kind == 1u &&
                            (((uint16_t)hit.object_id ^ g_chest) & 0x3fffu) == 0u &&
                            dm2_v1_runtime_floor_click_hits_chest_opening() ==
                                opening) {
                            *out_x = px;
                            *out_y = py;
                            return 1;
                        }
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
    DM2_V1_BootProfile *profile;
    DM2_V1_DungeonData *dungeon;
    const DM2_V1_DungeonData *live_dungeon;
    const DM2_V1_RecordPoolSet *pools;
    const DM2_V1_AssetLoader *loader;
    const uint8_t *raw_chest, *pool_chest;
    DM2_V1_SkprojectQueryCls2Receipt cls2_receipt;
    DM2_V1_GdatEntryQueryReceipt image_receipt;
    uint8_t cls2 = 0xffu;
    uint8_t frame[320 * 200];
    uint16_t head, child;
    char save[1024];
    int click_x = -1, click_y = -1, stage = 0, started = 0;

    if (!archive || !*archive) return 77;
    if (snprintf(save, sizeof(save), "%s::data/sksave2.bak", archive) >=
        (int)sizeof(save)) return 1;
    spec.gameId = "dm2"; spec.sourceId = "dm2";
    spec.title = "DUNGEON MASTER II"; spec.dataDir = archive;
    spec.launcherOptionsBound = 1;
    spec.presentationWidth = 320; spec.presentationHeight = 200;
    M11_GameView_Init(&view);
    if (!M11_GameView_Start(&view, &spec) || !view.dm2BootProfile) goto fail;
    started = 1;
    profile = (DM2_V1_BootProfile *)view.dm2BootProfile;
    launch.profile = profile;
    if (!dm2_v1_boot_prepare_sksave_resume_path(&launch, save) ||
        !dm2_v1_boot_commit_sksave_resume_session(profile) ||
        dm2_v1_runtime_set_leader_hand_object(0xffffu) != 0)
        goto fail;
    view.dm2State.startup_menu_active = 0;
    view.dm2State.level_loaded = 1;
    dungeon = (DM2_V1_DungeonData *)profile->dungeon_data;
    if (dungeon)
        for (g_chest = (uint16_t)dm2_v1_dungeon_get_first_thing(
                 dungeon, 34, 5, 4);
             g_chest < 0xfffeu && ((g_chest >> 10) & 15u) != 9u;
             g_chest = (uint16_t)dm2_v1_dungeon_get_next_thing(
                 dungeon, g_chest)) {}
    if (!dungeon || g_chest >= 0xfffeu || !(raw_chest = dm2_v1_dungeon_get_thing_record(
              dungeon, g_chest, NULL, NULL, NULL)) ||
        !dm2_v1_runtime_live_missile_selector_context(
            &live_dungeon, &pools, &loader) || live_dungeon != dungeon ||
        !pools || !loader ||
        !(pool_chest = dm2_v1_record_pool_address(pools, g_chest)) ||
        !dm2_v1_skproject_query_cls2_from_record(
            g_chest, pools, &cls2, &cls2_receipt) || cls2 != 0u ||
        !dm2_v1_query_gdat_entry_if_loadable(loader, 0x14, cls2,
            DM2_GDAT_ENTRY_TYPE_IMAGE, 0x48, &image_receipt) ||
        memcmp(pool_chest, raw_chest, 8u) != 0 ||
        (head = dm2_v1_dungeon_get_first_thing(dungeon, 34, 5, 4)) == 0xfffeu)
        goto fail;
    child = dm2_v1_dungeon_read_record_u16(dungeon, raw_chest + 2);
    if ((raw_chest[4] & 1u) != 0u) goto fail;
    /* A saved click must use the same post-load DB bytes for every handle,
     * including records outside the selected floor tile. */
    for (int db = 0; db < DM2_V1_RECORD_POOL_COUNT; ++db) {
        const DM2_V1_RecordPool *pool = &pools->pools[db];
        for (int index = 0; index < pool->record_count; ++index) {
            uint16_t handle = (uint16_t)((db << 10) | index);
            int raw_size = 0;
            const uint8_t *raw = dm2_v1_dungeon_get_thing_record(
                dungeon, handle, NULL, NULL, &raw_size);
            const uint8_t *pooled = dm2_v1_record_pool_address(pools, handle);
            if (!raw || !pooled || raw_size != pool->record_size ||
                memcmp(raw, pooled, (size_t)raw_size) != 0) goto fail;
        }
    }
    {
        uint16_t cursor = head;
        int found = 0;
        for (int i = 0; i < 128 && cursor != 0xfffeu; ++i) {
            if (cursor == g_chest) found = 1;
            const uint8_t *raw = dm2_v1_dungeon_get_thing_record(
                dungeon, cursor, NULL, NULL, NULL);
            const uint8_t *pool = dm2_v1_record_pool_address(pools, cursor);
            if (!raw || !pool || memcmp(raw, pool, 2u) != 0) goto fail;
            cursor = dm2_v1_dungeon_get_next_thing(dungeon, cursor);
        }
        if (!found || cursor != 0xfffeu) goto fail;
    }
    stage = 1;
    if (!find_click(stage == 1, &view, dungeon, frame, &click_x, &click_y) ||
        M11_GameView_HandlePointerButton(&view, click_x, click_y,
            DM1_V1_MOUSE_MASK_LEFT_PC34) != M11_GAME_INPUT_REDRAW ||
        (raw_chest[4] & 1u) == 0u ||
        dm2_v1_dungeon_read_record_u16(dungeon, raw_chest + 2) != child ||
        dm2_v1_dungeon_get_first_thing(dungeon, 34, 5, 4) != head ||
        dm2_v1_runtime_get_leader_hand_object() != 0xffffu ||
        memcmp(pool_chest, raw_chest, 8u) != 0)
        goto fail;
    stage = 2;
    (void)M11_GameView_HandlePointerButtonRelease(&view, click_x, click_y,
        DM1_V1_MOUSE_MASK_LEFT_PC34);
    M11_GameView_Draw(&view, frame, 320, 200);
    if (!find_click(stage == 1, &view, dungeon, frame, &click_x, &click_y) ||
        M11_GameView_HandlePointerButton(&view, click_x, click_y,
            DM1_V1_MOUSE_MASK_LEFT_PC34) != M11_GAME_INPUT_REDRAW ||
        (raw_chest[4] & 1u) != 0u ||
        dm2_v1_dungeon_read_record_u16(dungeon, raw_chest + 2) != child ||
        dm2_v1_dungeon_get_first_thing(dungeon, 34, 5, 4) != head ||
        dm2_v1_runtime_get_leader_hand_object() != 0xffffu ||
        memcmp(pool_chest, raw_chest, 8u) != 0)
        goto fail;
    M11_GameView_Shutdown(&view);
    puts("PASS: original DOS saved floor chest opens and closes without changing links");
    return 0;
fail:
    fprintf(stderr, "FAIL: DOS saved floor chest stage=%d click=%d,%d\n",
            stage, click_x, click_y);
    if (started) M11_GameView_Shutdown(&view);
    return 1;
}
