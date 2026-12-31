#include "m11_game_view.h"
#include "dm2_v1_boot.h"
#include "dm2_v1_runtime.h"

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

static int capture_view(M11_GameViewState *view,
                        unsigned char out[VIEW_WIDTH * VIEW_HEIGHT])
{
    unsigned char frame[FRAME_WIDTH * FRAME_HEIGHT];
    memset(frame, 0, sizeof(frame));
    M11_GameView_Draw(view, frame, FRAME_WIDTH, FRAME_HEIGHT);
    if (!view->dm2LastRuntimeFrameAccepted) return 0;
    for (int row = 0; row < VIEW_HEIGHT; ++row)
        memcpy(out + (size_t)row * VIEW_WIDTH,
               frame + (size_t)(row + VIEW_TOP) * FRAME_WIDTH,
               VIEW_WIDTH);
    return 1;
}

int main(void)
{
    const char *archive = getenv("FIRESTAFF_DM2_FMTOWNS_ARCHIVE");
    M11_GameViewState view;
    M11_GameLaunchSpec spec = {0};
    DM2_V1_StartupMenuPointerLayout menu;
    unsigned char phases[PHASE_COUNT][VIEW_WIDTH * VIEW_HEIGHT];
    FILE *media;
    int result = 1;
    int max_changed = 0;

    if (!archive || !*archive) return 77;
    media = fopen(archive, "rb");
    if (!media) return 77;
    fclose(media);
    spec.gameId = "dm2";
    spec.sourceId = "dm2";
    spec.title = "DUNGEON MASTER II";
    spec.dataDir = archive;
    spec.languageIndex = 1;
    spec.rendererBackend = M12_RENDERER_BACKEND_SOFTWARE;
    spec.presentationMode = M12_PRESENTATION_V1_ORIGINAL;
    spec.presentationWidth = FRAME_WIDTH;
    spec.presentationHeight = FRAME_HEIGHT;
    M11_GameView_Init(&view);
    if (!M11_GameView_Start(&view, &spec) ||
        !view.dm2BootProfile ||
        ((DM2_V1_BootProfile *)view.dm2BootProfile)->platform !=
            DM2_PLATFORM_FMTOWNS_JA)
        goto done;
    for (int step = 0; step < 20000 && view.dm2FmtownsSwooshActive; ++step)
        (void)M11_GameView_AdvanceIdleTick(&view);
    for (int step = 0; step < 20000 && !view.dm2FmtownsTitleFinished; ++step)
        (void)M11_GameView_AdvanceIdleTick(&view);
    if (!view.dm2FmtownsTitleFinished ||
        !dm2_v1_boot_startup_menu_pointer_layout(
            (DM2_V1_BootProfile *)view.dm2BootProfile, &menu) ||
        !menu.valid ||
        M11_GameView_HandlePointerButton(
            &view, menu.new_game.x + menu.new_game.w / 2,
            menu.new_game.y + menu.new_game.h / 2,
            DM1_V1_MOUSE_MASK_LEFT_PC34) != M11_GAME_INPUT_REDRAW ||
        !view.dm2State.level_loaded)
        goto done;

    /* A bare DM2 launch selects this edition when it is installed. Walk the
     * same early corridor that exposed the DOS WALL_GFX quartet error, so
     * normal movement and repainting are included in the phase check. */
    for (int step = 0; step < 5; ++step) {
        int map = -1, x = -1, y = -1, dir = -1;
        const int input_result =
            M11_GameView_HandleInput(&view, M12_MENU_INPUT_UP);
        /* The step waits half the walk delay (c_move.cpp:264-300). */
        for (int tick = 0; tick < 2; ++tick) dm2_v1_runtime_tick();
        if (input_result != M11_GAME_INPUT_REDRAW ||
            !dm2_v1_runtime_get_party_pose(&map, &x, &y, &dir) ||
            map != 0 || x != 1 || y != 7 - step || dir != 0 ||
            !capture_view(&view, phases[0])) {
            fprintf(stderr, "FAIL: FM Towns New Game walk step %d\n",
                    step + 1);
            goto done;
        }
        dm2_v1_runtime_tick();
    }
    for (int phase = 0; phase < PHASE_COUNT; ++phase) {
        if (!capture_view(&view, phases[phase])) goto done;
        if (phase + 1 < PHASE_COUNT) dm2_v1_runtime_tick();
    }
    for (int phase = 1; phase < PHASE_COUNT; ++phase) {
        int changed = 0;
        for (size_t pixel = 0; pixel < VIEW_WIDTH * VIEW_HEIGHT; ++pixel)
            changed += phases[0][pixel] != phases[phase][pixel];
        if (changed > max_changed) max_changed = changed;
    }
    {
        int visible = 0;
        for (size_t pixel = 0; pixel < VIEW_WIDTH * VIEW_HEIGHT; ++pixel)
            visible += phases[0][pixel] != 0u;
        if (visible < 1000) {
            fputs("FAIL: FM Towns cave viewport is empty\n", stderr);
            goto done;
        }
    }
    if (max_changed > 512) {
        fprintf(stderr,
                "FAIL: FM Towns cave phases changed %d indexed pixels\n",
                max_changed);
        goto done;
    }
    printf("PASS: FM Towns New Game cave phase maximum %d indexed pixels\n",
           max_changed);
    result = 0;
done:
    M11_GameView_Shutdown(&view);
    return result;
}
