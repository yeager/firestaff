/* DOS retail water spring click. The saved hand is cleared only in memory. */
#include "m11_game_view.h"
#include "dm2_v1_runtime.h"
#include "dm2_v1_boot.h"
#include "dm2_v1_dungeon_loader.h"
#include "dm2_v1_asset_loader.h"
#include "dm2_v1_skproject_core.h"
#include "dm2_v1_record_pool_pc34_compat.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* Find a retail charged water container without changing the original media. */
static int find_water_container(const DM2_V1_BootProfile *profile,
    uint16_t *out_item, uint16_t *out_charge)
{
    const DM2_V1_DungeonData *dungeon = NULL;
    const DM2_V1_RecordPoolSet *pools = NULL;
    const DM2_V1_AssetLoader *loader = NULL;
    if (!dm2_v1_runtime_live_missile_selector_context(&dungeon, &pools, &loader) ||
        !dungeon || !pools || !loader || !profile) return 0;
    for (int db = 5; db <= 10; ++db) {
        const DM2_V1_RecordPool *pool = &pools->pools[db];
        for (int n = 0; n < pool->record_count + pool->extension_count; ++n) {
            uint16_t link = (uint16_t)((db << 10) | n);
            const uint8_t *record = dm2_v1_record_pool_address(pools, (int16_t)link);
            uint8_t cls1, cls2;
            uint16_t flags = 0, distinctive = 0;
            DM2_V1_SkprojectQueryCls1Receipt r1;
            DM2_V1_SkprojectQueryCls2Receipt r2;
            DM2_V1_SkprojectDistinctiveItemtypeReceipt type;
            DM2_V1_SkprojectItemChargeReceipt charge;
            if (!record || dm2_v1_dungeon_read_record_u16(dungeon, record) == 0xffffu ||
                !dm2_v1_skproject_query_cls1_from_record_ex(link, pools, &cls1, &r1) ||
                !r1.valid || !dm2_v1_skproject_query_cls2_from_record(link, pools, &cls2, &r2) ||
                !r2.valid) continue;
            uint16_t word = dm2_v1_dungeon_read_record_u16(dungeon, record + 2);
            (void)dm2_v1_query_gdat_entry_data_index(loader, cls1, cls2,
                DM2_GDAT_ENTRY_TYPE_WORD_VALUE, 0, &flags);
            if (flags & 1u) {
                (void)dm2_v1_skproject_add_item_charge(link, &word, 15, &charge);
                if (!charge.valid || charge.new_charge <= charge.previous_charge) continue;
            } else {
                if (!dm2_v1_skproject_get_distinctive_itemtype(link, cls2, &distinctive, &type) ||
                    !type.valid || distinctive != 0x194u || db != 8) continue;
                word = (uint16_t)((word & 0x80ffu) | 0x0f00u);
                if (word == dm2_v1_dungeon_read_record_u16(dungeon, record + 2)) continue;
            }
            *out_item = link;
            *out_charge = word;
            return 1;
        }
    }
    return 0;
}

int main(void)
{
    const char *archive = getenv("FIRESTAFF_DM2_DOS_ARCHIVE");
    char save[1024];
    M11_GameViewState view;
    M11_GameLaunchSpec spec = {0};
    DM2_V1_RuntimeSourceHeroStateReceipt before[DM2_MAX_HEROES];
    uint8_t frame[320 * 200];
    int result = 1, x = -1, y = -1;
    uint16_t link, water = 0;
    if (!archive || !*archive) return 77;
    if (snprintf(save, sizeof(save), "%s::data/sksave1.dat", archive) >=
        (int)sizeof(save)) return 1;
    spec.title = "DM2"; spec.gameId = "dm2"; spec.sourceId = "dos-sksave-real";
    spec.dataDir = archive; spec.savePath = save; spec.launcherOptionsBound = 1;
    spec.presentationWidth = 320; spec.presentationHeight = 200;
    spec.rendererBackend = M12_RENDERER_BACKEND_SOFTWARE;
    spec.presentationMode = M12_PRESENTATION_V1_ORIGINAL;
    M11_GameView_Init(&view);
    if (!M11_GameView_Start(&view, &spec) || !view.dm2BootProfile) goto done;
    {
        DM2_V1_BootProfile *profile = view.dm2BootProfile;
        const DM2_V1_DungeonData *dungeon = profile->dungeon_data;
        const uint8_t *record;
        int type;
        link = (uint16_t)dm2_v1_dungeon_get_first_thing(dungeon, 2, 13, 5);
        record = dm2_v1_dungeon_get_thing_record(dungeon, link, &type, NULL, NULL);
        if (!record || type != 2 || (link >> 14) != 2) goto done;
        unsigned word = dm2_v1_dungeon_read_record_u16(dungeon, record + 2);
        if (((word >> 1) & 3u) != 1u ||
            !dm2_v1_query_gdat_entry_data_index(dm2_v1_boot_asset_loader(profile),
                9, (word >> 3) & 255u, 11, 0x0b, &water) || !water) goto done;
    }
    if (dm2_v1_runtime_set_cursor_hand_object(0xffffu) != 0) goto done;
    dm2_v1_runtime_set_position(2, 13, 6, 0);
    dm2_v1_runtime_tick();
    M11_GameView_Draw(&view, frame, 320, 200);
    for (int h = 0; h < DM2_MAX_HEROES; ++h) {
        memset(&before[h], 0, sizeof(before[h]));
        dm2_v1_runtime_get_source_hero_state((uint8_t)h, &before[h]);
    }
    if (before[0].cur_hp <= 0 || before[0].water >= 0x800) goto done;
    for (int py = 0; py < 200 && x < 0; ++py)
        for (int px = 0; px < 320; ++px) {
            DM2_V1_RuntimeViewportClickReceipt hit;
            if (dm2_v1_runtime_route_viewport_click(px, py, &hit) &&
                hit.target_kind == 4 && (uint16_t)hit.object_id == link) {
                x = px; y = py; break;
            }
        }
    if (x < 0 || M11_GameView_HandlePointerButton(&view, x, y,
            DM1_V1_MOUSE_MASK_LEFT_PC34) != M11_GAME_INPUT_REDRAW) goto done;
    for (int h = 0; h < DM2_MAX_HEROES; ++h) {
        DM2_V1_RuntimeSourceHeroStateReceipt after = {0};
        if (dm2_v1_runtime_get_source_hero_state((uint8_t)h, &after) &&
            before[h].cur_hp > 0 && after.water != 0x800) goto done;
    }
    {
        uint16_t item, charged_word;
        const DM2_V1_DungeonData *dungeon = NULL;
        const DM2_V1_RecordPoolSet *pools = NULL;
        const DM2_V1_AssetLoader *loader = NULL;
        const uint8_t *record, *raw;
        if (!find_water_container(view.dm2BootProfile, &item, &charged_word)) {
            fputs("No partially charged water container in the save\n", stderr);
            goto done;
        }
        if (!dm2_v1_runtime_live_missile_selector_context(&dungeon, &pools, &loader) ||
            dm2_v1_runtime_set_cursor_hand_object(item) != 0) goto done;
        /* The click zones belong to the frame that is on the screen. */
        M11_GameView_Draw(&view, frame, 320, 200);
        if (M11_GameView_HandlePointerButton(&view, x, y,
                DM1_V1_MOUSE_MASK_LEFT_PC34) != M11_GAME_INPUT_REDRAW) {
            fputs("Water container click was rejected\n", stderr);
            goto done;
        }
        if (dm2_v1_runtime_get_leader_hand_object() != item ||
            !(record = dm2_v1_record_pool_address(pools, (int16_t)item)) ||
            !(raw = dm2_v1_dungeon_get_thing_record(dungeon, item, NULL, NULL, NULL)) ||
            dm2_v1_dungeon_read_record_u16(dungeon, record + 2) != charged_word ||
            dm2_v1_dungeon_read_record_u16(dungeon, raw + 2) != charged_word) {
            fputs("Water container charge or mirror differs\n", stderr);
            goto done;
        }
    }
    puts("PASS: DOS retail water spring fills living champions");
    result = 0;
done:
    M11_GameView_Shutdown(&view);
    if (result) fputs("FAIL: DOS water spring interaction\n", stderr);
    return result;
}
