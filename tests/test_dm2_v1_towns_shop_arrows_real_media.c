/* FM Towns, a new game from the original disc.  In front of the food shop's
 * picture the arrow above shows the next thing for sale and the arrow below the
 * one before (SKWIN/SkWinCore.cpp _32cb_0f82).  Both stand on the board around
 * the glass; clicks there did nothing. */
#include "asset_status_m12.h"
#include "m11_game_view.h"
#include "dm2_v1_dbitem_alloc_pc34_compat.h"
#include "dm2_v1_runtime.h"
#include "dm1_v1_mouse_routes_pc34_compat.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

enum { W = 320, H = 200, MAP = 19 };

/* The thing the shop shows: data of the floor actuator 0x30 at (2,4). */
static int shown(void)
{
    const DM2_V1_DungeonData *dungeon = NULL;
    const DM2_V1_RecordPoolSet *pools = NULL;
    const DM2_V1_AssetLoader *loader = NULL;
    int16_t link;
    if (!dm2_v1_runtime_live_missile_selector_context(&dungeon, &pools, &loader))
        return -1;
    link = (int16_t)dm2_v1_dungeon_get_first_thing(dungeon, MAP, 2, 4);
    for (int n = 0; n < 64 && dm2_v1_record_handle_pool(link) == 3; ++n) {
        const uint8_t *record = dm2_v1_record_pool_address(pools, link);
        if (record && (record[2] & 0x7f) == 0x30)
            return (record[2] | record[3] << 8) >> 7;
        if (!dm2_v1_record_pool_next_link(pools, link, &link)) break;
    }
    return -1;
}

static int click(M11_GameViewState *view, int x, int y)
{
    static unsigned char page[W * H];
    (void)M11_GameView_HandlePointerButton(view, x, y,
                                           DM1_V1_MOUSE_MASK_LEFT_PC34);
    (void)M11_GameView_AdvanceIdleTick(view);
    M11_GameView_Draw(view, page, W, H);
    return shown();
}

int main(void)
{
    static M11_GameViewState view;
    static unsigned char page[W * H];
    static M12_AssetStatus assets;
    const char *archive = getenv("FIRESTAFF_DM2_FMTOWNS_ROOT");
    char runtime[4096];
    M11_GameLaunchSpec spec;
    int first, next, back;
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
    dm2_v1_runtime_set_position(MAP, 4, 5, 3);
    for (int i = 0; i < 4; ++i) (void)M11_GameView_AdvanceIdleTick(&view);
    M11_GameView_Draw(&view, page, W, H);
    first = shown();
    next = click(&view, 148, 57);
    back = click(&view, 76, 131);
    printf("shown %d, arrow above %d, arrow below %d\n", first, next, back);
    M11_GameView_Shutdown(&view);
    return first <= 0 || next <= 0 || next == first || back != first;
}
