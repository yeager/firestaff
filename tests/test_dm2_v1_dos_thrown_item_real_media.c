/* DOS SKSAVE0.dat: the party stands in an empty corridor. The sword of the
 * fourth champion is taken from the status bar and thrown with ordinary
 * clicks. It must be seen in the air, and smaller one square further on
 * (SKULLWIN/c_gui_vp.cpp:3458 DM2_DRAW_FLYING_ITEM). */
#include "dm2_v1_runtime.h"
#include "m11_game_view.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

enum { W = 320, H = 200, VIEW_W = 224, VIEW_TOP = 40, VIEW_BOTTOM = 176 };

/* Changed pixels in the 3D view and the width they span. */
static int changed(const uint8_t *a, const uint8_t *b, int *width)
{
    int count = 0, left = VIEW_W, right = -1;
    for (int y = VIEW_TOP; y < VIEW_BOTTOM; ++y)
        for (int x = 0; x < VIEW_W; ++x)
            if (a[y * W + x] != b[y * W + x]) {
                ++count;
                if (x < left) left = x;
                if (x > right) right = x;
            }
    *width = right - left + 1;
    return count;
}

int main(void)
{
    const char *archive = getenv("FIRESTAFF_DM2_DOS_ARCHIVE");
    static uint8_t empty[W * H], near_view[W * H], far_view[W * H];
    M11_GameViewState view;
    M11_GameLaunchSpec spec = {0};
    char save[1024];
    int near_width = 0, far_width = 0, near_count = 0, far_count = 0;
    int ok = 0;

    if (!archive || !*archive) return 77;
    snprintf(save, sizeof(save), "%s::data/sksave0.dat", archive);
    spec.gameId = "dm2";
    spec.sourceId = "dm2";
    spec.title = "DUNGEON MASTER II";
    spec.dataDir = archive;
    spec.savePath = save;
    spec.launcherOptionsBound = 1;
    spec.presentationWidth = W;
    spec.presentationHeight = H;
    M11_GameView_Init(&view);
    if (!M11_GameView_Start(&view, &spec)) {
        fprintf(stderr, "FAIL: SKSAVE0 did not start\n");
        return 1;
    }
    M11_GameView_Draw(&view, empty, W, H);
    if (M11_GameView_HandlePointerButton(&view, 270, 22,
            DM1_V1_MOUSE_MASK_LEFT_PC34) != M11_GAME_INPUT_REDRAW ||
        dm2_v1_runtime_get_leader_hand_object() == 0xffffu)
        goto done;
    M11_GameView_Draw(&view, empty, W, H);
    if (M11_GameView_HandlePointerButton(&view, 85, 75,
            DM1_V1_MOUSE_MASK_LEFT_PC34) != M11_GAME_INPUT_REDRAW ||
        dm2_v1_runtime_get_leader_hand_object() != 0xffffu)
        goto done;
    M11_GameView_Draw(&view, near_view, W, H);
    near_count = changed(empty, near_view, &near_width);
    /* A throw between two ticks is dated with the tick to come, and the first
     * step follows one tick later (startend.cpp DM2_GAME_LOOP,
     * c_item.cpp:1122). */
    dm2_v1_runtime_tick();
    dm2_v1_runtime_tick();
    M11_GameView_Draw(&view, far_view, W, H);
    far_count = changed(empty, far_view, &far_width);
    ok = near_count > 20 && near_width < 80 &&
        far_count > 0 && far_count < near_count && far_width < 80;
done:
    printf("%s: thrown sword in flight (%d pixels over %d, then %d over %d)\n",
           ok ? "PASS" : "FAIL", near_count, near_width, far_count, far_width);
    M11_GameView_Shutdown(&view);
    return ok ? 0 : 1;
}
