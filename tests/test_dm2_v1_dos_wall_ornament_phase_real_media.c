#include "m11_game_view.h"
#include "dm2_v1_boot.h"
#include "dm2_v1_runtime.h"
#include "render_sdl_m11.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

enum {
    FRAME_WIDTH = 320,
    FRAME_HEIGHT = 200,
    VIEW_WIDTH = 224,
    VIEW_HEIGHT = 136,
    VIEW_TOP = 40,
    PHASE_COUNT = 4
};

static int capture_view_rgb(M11_GameViewState *view,
                            unsigned char out[VIEW_WIDTH * VIEW_HEIGHT * 3])
{
    unsigned char frame[FRAME_WIDTH * FRAME_HEIGHT];
    uint8_t palette[256][3];

    memset(frame, 0, sizeof(frame));
    M11_GameView_Draw(view, frame, FRAME_WIDTH, FRAME_HEIGHT);
    if (!M11_Render_CopyIndexedPaletteRgb8(palette)) return 0;
    for (int y = 0; y < VIEW_HEIGHT; ++y) {
        for (int x = 0; x < VIEW_WIDTH; ++x) {
            unsigned char pixel = frame[(y + VIEW_TOP) * FRAME_WIDTH + x];
            memcpy(out + (y * VIEW_WIDTH + x) * 3,
                   palette[pixel], 3);
        }
    }
    return 1;
}

int main(void)
{
    const char *archive = getenv("FIRESTAFF_DM2_DOS_ARCHIVE");
    M11_GameViewState view;
    M11_GameLaunchSpec spec = {0};
    DM2_V1_StartupMenuPointerLayout menu;
    unsigned char frames[PHASE_COUNT][VIEW_WIDTH * VIEW_HEIGHT * 3];
    unsigned char walked_frames[PHASE_COUNT][VIEW_WIDTH * VIEW_HEIGHT * 3];
    int result = 1;
    int changed_total = 0;
    int walked_changed_total = 0;

    if (!archive || !*archive) return 77;
    spec.gameId = "dm2";
    spec.sourceId = "dm2";
    spec.title = "DUNGEON MASTER II";
    spec.dataDir = archive;
    spec.launcherOptionsBound = 1;
    spec.presentationWidth = FRAME_WIDTH;
    spec.presentationHeight = FRAME_HEIGHT;
    M11_GameView_Init(&view);
    if (!M11_GameView_Start(&view, &spec)) goto done;
    view.bootProbeFastForward = 1;
    {
        unsigned char frame[FRAME_WIDTH * FRAME_HEIGHT];
        for (int i = 0; i < 220 && !view.dm2DosMveIntroComplete; ++i)
            M11_GameView_Draw(&view, frame, FRAME_WIDTH, FRAME_HEIGHT);
        M11_GameView_Draw(&view, frame, FRAME_WIDTH, FRAME_HEIGHT);
    }
    if (!dm2_v1_boot_startup_menu_pointer_layout(
            (DM2_V1_BootProfile *)view.dm2BootProfile, &menu) ||
        M11_GameView_HandlePointerButton(
            &view,
            menu.new_game.x + menu.new_game.w / 2,
            menu.new_game.y + menu.new_game.h / 2,
            DM1_V1_MOUSE_MASK_LEFT_PC34) != M11_GAME_INPUT_REDRAW)
        goto done;

    /* Exercise the player's New Game route before the direct-pose check.
     * A direct set_position bypasses movement and tile-event progression. */
    for (int step = 0; step < 5; ++step) {
        int map = -1, x = -1, y = -1, dir = -1;
        int input_result = M11_GameView_HandleInput(&view, M12_MENU_INPUT_UP);
        /* The step waits half the walk delay (c_move.cpp:264-300). */
        for (int tick = 0; tick < 2; ++tick) dm2_v1_runtime_tick();
        if (input_result != M11_GAME_INPUT_REDRAW ||
            !dm2_v1_runtime_get_party_pose(&map, &x, &y, &dir) ||
            map != 0 || x != 1 || y != 7 - step || dir != 0) {
            fprintf(stderr,
                    "FAIL: New Game walk step %d result %d pose %d,%d,%d,%d\n",
                    step + 1, input_result, map, x, y, dir);
            goto done;
        }
        if (!capture_view_rgb(&view, frames[0]) ||
            !view.dm2LastRuntimeFrameAccepted) {
            fprintf(stderr, "FAIL: New Game walk step %d frame rejected\n",
                    step + 1);
            goto done;
        }
        dm2_v1_runtime_tick();
    }
    for (int phase = 0; phase < PHASE_COUNT; ++phase) {
        if (!capture_view_rgb(&view, walked_frames[phase])) goto done;
        if (phase + 1 < PHASE_COUNT) dm2_v1_runtime_tick();
    }
    for (int phase = 1; phase < PHASE_COUNT; ++phase) {
        int changed = 0;
        for (size_t pixel = 0; pixel < VIEW_WIDTH * VIEW_HEIGHT; ++pixel)
            if (memcmp(walked_frames[0] + pixel * 3,
                       walked_frames[phase] + pixel * 3, 3) != 0)
                ++changed;
        if (changed > 16) {
            fprintf(stderr,
                    "FAIL: walked cave phase %d changed %d viewport pixels\n",
                    phase, changed);
            goto done;
        }
        walked_changed_total += changed;
    }

    /* The user's blinking machine is reproducible at DOS map 0 (1,3,N).
     * The original DOS executable's same-pose idle captures changed only
     * three viewport pixels over 20 seconds. Source
     * SKWINDOS/dm2byf.cpp:3690-3783 groups WALL_GFX images in quartets;
     * selecting the front image for a left wall changed 13,066 pixels. */
    dm2_v1_runtime_set_position(0, 1, 3, 0);
    view.dm2State.party_x = 1;
    view.dm2State.party_y = 3;
    view.dm2State.party_dir = 0;
    for (int phase = 0; phase < PHASE_COUNT; ++phase) {
        if (!capture_view_rgb(&view, frames[phase])) goto done;
        if (phase + 1 < PHASE_COUNT) dm2_v1_runtime_tick();
    }
    for (int phase = 1; phase < PHASE_COUNT; ++phase) {
        int changed = 0;
        for (size_t pixel = 0; pixel < VIEW_WIDTH * VIEW_HEIGHT; ++pixel)
            if (memcmp(frames[0] + pixel * 3,
                       frames[phase] + pixel * 3, 3) != 0)
                ++changed;
        if (changed > 16) {
            fprintf(stderr, "FAIL: phase %d changed %d viewport pixels\n",
                    phase, changed);
            goto done;
        }
        changed_total += changed;
    }
    if (changed_total == 0) {
        fputs("FAIL: wall ornament phases did not advance\n", stderr);
        goto done;
    }
    printf("PASS: DOS cave wall ornament walked/direct phases changed %d/%d pixels total\n",
           walked_changed_total, changed_total);
    result = 0;
done:
    M11_GameView_Shutdown(&view);
    return result;
}
