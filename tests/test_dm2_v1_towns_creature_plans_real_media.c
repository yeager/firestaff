/* FM Towns, a new game from the original disc.  The creatures there go by the
 * strategy tables of their own program (SKULL.EXP 0x36a4 and 0x35c4).  The
 * party is set down by the stairs to map 8 and walks in, and the Vexirk there
 * is made a Dark Vexirk (type 32).  He walks about and stays one; by the DOS
 * tables he turned into the other kind within 30 ticks (state machine 43). */
#include "asset_status_m12.h"
#include "m11_game_view.h"
#include "dm2_v1_creature.h"
#include "dm2_v1_dbitem_alloc_pc34_compat.h"
#include "dm2_v1_runtime.h"
#include "dm1_v1_mouse_routes_pc34_compat.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

enum { W = 320, H = 200, MAP = 8, TICKS = 300, RECORDS = 1024 };

int main(void)
{
    static M11_GameViewState view;
    static unsigned char page[W * H];
    static M12_AssetStatus assets;
    static int16_t last[RECORDS];
    static uint8_t shape[RECORDS];
    const char *archive = getenv("FIRESTAFF_DM2_FMTOWNS_ROOT");
    char runtime[4096];
    M11_GameLaunchSpec spec;
    int changed = 0, steps = 0, map = -1, px, py, facing;
    FILE *file = archive ? fopen(archive, "rb") : NULL;
    if (!file) return 77;
    fclose(file);
    M12_AssetStatus_ScanGame(&assets, archive, "dm2");
    if (M12_AssetStatus_ResolveRuntimeDataDirForVersion(
            &assets, "dm2", "fmtowns-ja", runtime, sizeof(runtime)) != 1)
        return 1;
    memset(&spec, 0, sizeof(spec));
    spec.gameId = spec.sourceId = "dm2";
    spec.title = "DM2";
    spec.dataDir = runtime;
    spec.presentationMode = M12_PRESENTATION_V1_ORIGINAL;
    spec.presentationWidth = W;
    spec.presentationHeight = H;
    M11_GameView_Init(&view);
    if (!M11_GameView_Start(&view, &spec)) return 1;
    for (int i = 0; i < 20000 && !view.dm2State.level_loaded; ++i) {
        (void)M11_GameView_AdvanceIdleTick(&view);
        if (i % 100 == 99) {
            M11_GameView_Draw(&view, page, W, H);
            (void)M11_GameView_HandlePointerButton(
                &view, 117, 65, DM1_V1_MOUSE_MASK_LEFT_PC34);
        }
    }
    if (!view.dm2State.level_loaded) {
        fprintf(stderr, "no new game\n");
        return 1;
    }
    dm2_v1_runtime_set_position(11, 14, 2, 0);
    for (int i = 0; i < 30; ++i) (void)M11_GameView_AdvanceIdleTick(&view);
    (void)M11_GameView_HandleInput(&view, M12_MENU_INPUT_UP);
    for (int i = 0; i < 30; ++i) (void)M11_GameView_AdvanceIdleTick(&view);
    if (!dm2_v1_runtime_get_party_pose(&map, &px, &py, &facing) || map != MAP) {
        fprintf(stderr, "the stairs do not lead to map %d\n", MAP);
        return 1;
    }
    for (int tick = 0; tick < TICKS; ++tick) {
        const DM2_V1_DungeonData *dungeon = NULL;
        const DM2_V1_RecordPoolSet *pools = NULL;
        const DM2_V1_AssetLoader *loader = NULL;
        dm2_v1_runtime_tick();
        if (!dm2_v1_runtime_live_missile_selector_context(&dungeon, &pools, &loader))
            return 1;
        for (int x = 0; x < dungeon->level_widths[MAP]; ++x)
            for (int y = 0; y < dungeon->level_heights[MAP]; ++y) {
                const int16_t there = dm2_v1_get_creature_at(pools, dungeon, MAP, x, y);
                uint8_t *record = DM2_V1_RECORD_HANDLE_IS_NONE(there)
                    ? NULL : dm2_v1_record_pool_address_mut(
                        (DM2_V1_RecordPoolSet *)(uintptr_t)pools, there);
                const int index = there & 0x3ff, here = 1 + x * 32 + y;
                if (!record || (record[4] != 31u && record[4] != 32u)) continue;
                if (tick == 0) record[4] = 32u;
                changed += shape[index] != 0u && shape[index] != record[4];
                shape[index] = record[4];
                steps += last[index] != 0 && last[index] != here;
                last[index] = (int16_t)here;
            }
    }
    printf("%d changes of shape, %d steps\n", changed, steps);
    M11_GameView_Shutdown(&view);
    return changed != 0 || steps < 10;
}
