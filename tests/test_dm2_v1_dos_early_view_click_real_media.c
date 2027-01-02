/* PC DOS, a new game from the original media.  A click in the view while a step
 * waits is kept in the same row as early steps (c_input.cpp:285-307 and 908):
 * it is handed over once the view is drawn from the new square, one each tick
 * (c_input.cpp:626-629), four at most (c_eventqueue.cpp:60-90), and not at all
 * when a wall stops a step before it. */
#include "asset_status_m12.h"
#include "m11_game_view.h"
#include "dm2_v1_runtime.h"
#include "dm1_v1_mouse_routes_pc34_compat.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

enum { W = 320, H = 200, MAP = 12, TICKS = 20 };

/* Steps forward from a place in the castle's cave and clicks count times while
 * the first step waits.  Returns the clicks handed over, or -1 on a broken rule. */
static int step_and_click(int x, int y, int facing, int count, int steps,
                          int *walked)
{
    int map, px, py, dir, taken = 0;
    dm2_v1_runtime_set_position(MAP, x, y, facing);
    for (int i = 0; i < 12; ++i) dm2_v1_runtime_tick();
    if (dm2_v1_runtime_hold_view_click(1, 1)) return -1; /* nothing waits */
    for (int i = 0; i < steps; ++i) (void)dm2_v1_runtime_press_step(0);
    *walked = 0;
    for (int i = 0; i < count; ++i)
        if (!dm2_v1_runtime_hold_view_click(100 + i, 50)) return -1;
    for (int tick = 0; tick < TICKS; ++tick) {
        int cx = 0, cy = 0, now = 0;
        const int before = *walked;
        dm2_v1_runtime_tick();
        if (!dm2_v1_runtime_get_party_pose(&map, &px, &py, &dir)) return -1;
        *walked = px != x || py != y;
        while (dm2_v1_runtime_take_held_click(&cx, &cy)) {
            /* Not in the tick of the step itself, and in order. */
            if (!before || cx != 100 + taken || cy != 50) return -1;
            ++taken;
            ++now;
        }
        if (now > 1) return -1;
    }
    return taken;
}

int main(void)
{
    static M11_GameViewState view;
    static unsigned char page[W * H];
    static M12_AssetStatus assets;
    const char *archive = getenv("FIRESTAFF_DM2_DOS_ARCHIVE");
    char runtime[4096];
    M11_GameLaunchSpec spec;
    int walked = 0, got;
    FILE *file = archive ? fopen(archive, "rb") : NULL;
    if (!file) return 77;
    fclose(file);
    M12_AssetStatus_ScanGame(&assets, archive, "dm2");
    if (M12_AssetStatus_ResolveRuntimeDataDirForVersion(
            &assets, "dm2", "pc-en", runtime, sizeof(runtime)) != 1)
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
    got = step_and_click(2, 5, 3, 1, 2, &walked);
    if (got != 0 || !walked) {
        fprintf(stderr, "a click behind a stopped step: %d, walked %d\n", got, walked);
        return 1;
    }
    got = step_and_click(1, 2, 2, 2, 1, &walked);
    if (got != 2 || !walked) {
        fprintf(stderr, "two clicks behind a step: %d, walked %d\n", got, walked);
        return 1;
    }
    got = step_and_click(1, 2, 2, 6, 1, &walked);
    if (got != 4 || !walked) {
        fprintf(stderr, "six clicks behind a step: %d, walked %d\n", got, walked);
        return 1;
    }
    puts("clicks behind a step are kept");
    M11_GameView_Shutdown(&view);
    return 0;
}
