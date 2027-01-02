/* FM Towns and Amiga, a new game from the original disks. The board of the
 * champion's hand shows the dagger in the sixteen colours the programs hold
 * for it, and on FM Towns the note on his page turns the CD music off and on
 * instead of opening the sound settings, which that edition does not have.
 * Escape stands the game still behind a black view with GAME PAUSED. */
#include "asset_status_m12.h"
#include "m11_game_view.h"
#include "dm2_v1_asset_loader.h"
#include "dm2_v1_boot.h"
#include "dm2_v1_runtime.h"
#include "dm1_v1_mouse_routes_pc34_compat.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

enum { W = 320, H = 200 };

static int click(M11_GameViewState *view, int x, int y, int button)
{
    const int result = M11_GameView_HandlePointerButton(view, x, y, button);
    (void)M11_GameView_AdvanceIdleTick(view);
    return result;
}

/* Black and lettered pixels in the view, 224 by 136 from (0,40). */
static void count_view(const unsigned char *page, int *black, int *cyan)
{
    *black = *cyan = 0;
    for (int y = 40; y < 176; ++y)
        for (int x = 0; x < 224; ++x) {
            *black += (page[y * W + x] & 15) == 0;
            *cyan += (page[y * W + x] & 15) == 4;
        }
}

static int pause_game(M11_GameViewState *view, unsigned char *page, const char *version)
{
    int black, cyan;
    unsigned tick;
    (void)M11_GameView_HandleInput(view, M12_MENU_INPUT_FREEZE_TOGGLE);
    tick = (unsigned)view->dm2State.tick_count;
    for (int i = 0; i < 20; ++i) (void)M11_GameView_AdvanceIdleTick(view);
    (void)M11_GameView_HandleInput(view, M12_MENU_INPUT_UP);
    M11_GameView_Draw(view, page, W, H);
    count_view(page, &black, &cyan);
    if (!view->dm2GameFrozen || (unsigned)view->dm2State.tick_count != tick ||
        cyan < 50 || black + cyan != 224 * 136) {
        fprintf(stderr, "%s: the game does not pause, %d and %d\n", version, black, cyan);
        return 1;
    }
    /* Any click ends the pause, and does nothing else. */
    (void)click(view, 100, 100, DM1_V1_MOUSE_MASK_RIGHT_PC34);
    for (int i = 0; i < 20; ++i) (void)M11_GameView_AdvanceIdleTick(view);
    M11_GameView_Draw(view, page, W, H);
    count_view(page, &black, &cyan);
    if (view->dm2GameFrozen || view->inventoryPanelActive ||
        (unsigned)view->dm2State.tick_count == tick || black > 224 * 100) {
        fprintf(stderr, "%s: the game does not go on, %d\n", version, black);
        return 1;
    }
    return 0;
}

static int play(const char *archive, const char *version, int towns)
{
    static M11_GameViewState view;
    static unsigned char page[W * H];
    static M12_AssetStatus assets;
    char runtime[4096];
    M11_GameLaunchSpec spec;
    const uint8_t *colors;
    uint8_t effects = 0, music = 0;
    uint16_t options = 0;
    int dark = 0, brown = 0;
    FILE *file = archive ? fopen(archive, "rb") : NULL;
    if (!file) return 77;
    fclose(file);
    M12_AssetStatus_ScanGame(&assets, archive, "dm2");
    if (M12_AssetStatus_ResolveRuntimeDataDirForVersion(&assets, "dm2", version,
                                                        runtime, sizeof(runtime)) != 1) {
        fprintf(stderr, "%s: no data\n", version);
        return 1;
    }
    memset(&spec, 0, sizeof(spec));
    spec.gameId = spec.sourceId = "dm2";
    spec.title = "DM2";
    spec.dataDir = runtime;
    spec.presentationMode = M12_PRESENTATION_V1_ORIGINAL;
    spec.presentationWidth = W;
    spec.presentationHeight = H;
    M11_GameView_Init(&view);
    if (!M11_GameView_Start(&view, &spec)) {
        fprintf(stderr, "%s: the game did not start\n", version);
        return 1;
    }
    /* The opening runs, then the sign "New" is pressed. */
    for (int i = 0; i < 20000 && !view.dm2State.level_loaded; ++i) {
        (void)M11_GameView_AdvanceIdleTick(&view);
        if (i % 100 == 99) {
            M11_GameView_Draw(&view, page, W, H);
            (void)click(&view, 117, 65, DM1_V1_MOUSE_MASK_LEFT_PC34);
        }
    }
    for (int i = 0; i < 20; ++i) (void)M11_GameView_AdvanceIdleTick(&view);
    if (!dm2_v1_runtime_get_sound_modes(&effects, &music) || effects != 7u || music != 5u) {
        fprintf(stderr, "%s: no new game\n", version);
        return 1;
    }
    colors = dm2_v1_asset_hand_board_colors(dm2_v1_boot_asset_loader(view.dm2BootProfile));
    if (!colors || colors[0] != 2u || colors[12] != 12u || colors[15] != 13u) return 1;
    M11_GameView_Draw(&view, page, W, H);
    for (int y = 43; y < 60; ++y)
        for (int x = 232; x < 250; ++x) {
            dark += (page[y * W + x] & 15) == 0;
            brown += (page[y * W + x] & 15) == 13 || (page[y * W + x] & 15) == 2;
        }
    /* The wood itself holds none of these colours. */
    if (dark < 10 || brown < 10) {
        fprintf(stderr, "%s: no dagger on the board, %d and %d\n", version, dark, brown);
        return 1;
    }
    if (pause_game(&view, page, version)) return 1;
    (void)click(&view, 100, 100, DM1_V1_MOUSE_MASK_RIGHT_PC34);
    {
        /* Time goes on behind the open sheet. */
        const unsigned tick = (unsigned)view.dm2State.tick_count;
        for (int i = 0; i < 20; ++i) (void)M11_GameView_AdvanceIdleTick(&view);
        if (!view.inventoryPanelActive || (unsigned)view.dm2State.tick_count < tick + 15u) {
            fprintf(stderr, "%s: time stands still behind the sheet\n", version);
            return 1;
        }
    }
    /* Only the Amiga program lets the player type a new name. */
    (void)click(&view, 40, 50, DM1_V1_MOUSE_MASK_LEFT_PC34);
    if (M11_GameView_Dm2NameEditActive(&view) != !towns) {
        fprintf(stderr, "%s: a click on the name is answered wrongly\n", version);
        return 1;
    }
    if (!towns) (void)click(&view, 100, 130, DM1_V1_MOUSE_MASK_LEFT_PC34);
    if (M11_GameView_Dm2NameEditActive(&view) || !view.inventoryPanelActive) return 1;
    /* The disk: SAVE, QUIT, RESTART or RESUME on Amiga; no RESTART on FM
     * Towns. */
    const int first = towns ? 0x12 : 0x1b;
    (void)click(&view, 178, 50, DM1_V1_MOUSE_MASK_LEFT_PC34);
    if (!M11_GameView_Dm2SaveMenuActive(&view) ||
        view.dm2SaveMenuPage != first) {
        fprintf(stderr, "%s: wrong first page behind the disk\n", version);
        return 1;
    }
    M11_GameView_HandleInput(&view, M12_MENU_INPUT_ACCEPT); /* SAVE */
    if (view.dm2SaveMenuPage != 0) return 1;
    M11_GameView_HandleInput(&view, M12_MENU_INPUT_BACK);
    if (view.dm2SaveMenuPage != first) return 1;
    view.lastSaveTick = 0;
    view.dm2State.tick_count = 101; /* QUIT asks after a hundred ticks */
    M11_GameView_HandleInput(&view, M12_MENU_INPUT_DOWN);
    if (M11_GameView_HandleInput(&view, M12_MENU_INPUT_ACCEPT) ==
            M11_GAME_INPUT_RETURN_TO_MENU || view.dm2SaveMenuPage != 0x0c)
        return 1;
    M11_GameView_HandleInput(&view, M12_MENU_INPUT_BACK); /* CANCEL */
    if (view.dm2SaveMenuPage != first) return 1;
    view.dm2State.tick_count = 100;
    M11_GameView_HandleInput(&view, M12_MENU_INPUT_DOWN);
    if (M11_GameView_HandleInput(&view, M12_MENU_INPUT_ACCEPT) !=
            M11_GAME_INPUT_RETURN_TO_MENU ||
        (!towns && click(&view, 58, 153, DM1_V1_MOUSE_MASK_LEFT_PC34) !=
                       M11_GAME_INPUT_RESTART_GAME)) {
        fprintf(stderr, "%s: cannot leave the game\n", version);
        return 1;
    }
    M11_GameView_HandleInput(&view, M12_MENU_INPUT_BACK); /* RESUME */
    if (M11_GameView_Dm2SaveMenuActive(&view) || !view.inventoryPanelActive) return 1;
    (void)click(&view, 165, 50, DM1_V1_MOUSE_MASK_LEFT_PC34);
    (void)dm2_v1_runtime_get_sound_modes(&effects, &music);
    (void)dm2_v1_runtime_get_charsheet_option_mode_mask(&options);
    if (towns) {
        if (view.dm2DosSoundDialogActive || music != 0u || effects != 7u || !(options & 0x10u)) {
            fprintf(stderr, "%s: the note does not turn the music off\n", version);
            return 1;
        }
        (void)click(&view, 165, 50, DM1_V1_MOUSE_MASK_LEFT_PC34);
        (void)dm2_v1_runtime_get_sound_modes(&effects, &music);
        (void)dm2_v1_runtime_get_charsheet_option_mode_mask(&options);
        if (music != 5u || (options & 0x10u)) {
            fprintf(stderr, "%s: the note does not turn the music on\n", version);
            return 1;
        }
    } else if (!view.dm2DosSoundDialogActive || music != 5u) {
        fprintf(stderr, "%s: the note does not open the sound settings\n", version);
        return 1;
    }
    M11_GameView_Shutdown(&view);
    printf("%s: %d dark and %d brown pixels\n", version, dark, brown);
    return 0;
}

int main(void)
{
    const int towns = play(getenv("FIRESTAFF_DM2_FMTOWNS_ROOT"), "fmtowns-ja", 1);
    const int amiga = play(getenv("FIRESTAFF_DM2_AMIGA_ROOT"), "amiga-en", 0);
    if (towns == 1 || amiga == 1) return 1;
    return towns == 77 && amiga == 77 ? 77 : 0;
}
