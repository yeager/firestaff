/* The screens after the last champion dies, on original media:
 *   test_m11_dm1_loss_screens_real <GRAPHICS.DAT md5> [language index]
 * STARTND2.C F444 on Atari ST, ENDGAME.C F0444 on Amiga. With
 * FIRESTAFF_LOSS_DUMP=<folder> every page is also written as a picture. */
#include "asset_find_by_hash.h"
#include "dm1_v1_mouse_routes_pc34_compat.h"
#include "m11_game_view.h"
#include "render_sdl_m11.h"
#include "../src/engine/m11_csb_loss.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static M11_GameViewState game;
static unsigned char frame[320 * 200];

#define CHECK(condition, text) do { if (!(condition)) { \
    fprintf(stderr, "FAIL line %d: %s\n", __LINE__, text); return 0; } } while (0)

static int start(const char *archive, const char *md5, int language)
{
    static char graphics[ASSET_PATH_MAX];
    M11_GameLaunchSpec spec;
    if (!asset_find_by_md5(archive, md5, graphics, (int)sizeof(graphics), 8))
        return 0;
    memset(&spec, 0, sizeof(spec));
    spec.title = "DUNGEON MASTER";
    spec.gameId = spec.sourceId = "dm1";
    spec.dataDir = archive;
    spec.rendererBackend = M12_RENDERER_BACKEND_AUTO;
    spec.sourceKind = M11_GAME_SOURCE_BUILTIN_CATALOG;
    spec.presentationMode = M12_PRESENTATION_V1_ORIGINAL;
    spec.verifiedAssetMd5 = md5;
    spec.verifiedAssetPath = graphics;
    spec.languageIndex = language;
    return M11_GameView_Start(&game, &spec);
}

static int drawn(int x, int y, int width, int height)
{
    int row, column, count = 0;
    for (row = y; row < y + height; ++row)
        for (column = x; column < x + width; ++column)
            count += (frame[row * 320 + column] & 15) != 0;
    return count;
}

static void draw(const char *name)
{
    const char *folder = getenv("FIRESTAFF_LOSS_DUMP");
    uint8_t rgb[256][3];
    char path[1024];
    FILE *file;
    int i;
    M11_GameView_Draw(&game, frame, 320, 200);
    if (!folder || !M11_Render_CopyIndexedPaletteRgb8(rgb)) return;
    snprintf(path, sizeof(path), "%s/%s.ppm", folder, name);
    file = fopen(path, "wb");
    if (!file) return;
    fprintf(file, "P6 320 200 255\n");
    for (i = 0; i < 320 * 200; ++i) fwrite(rgb[frame[i]], 1, 3, file);
    fclose(file);
}

static void kill_party(void)
{
    int i;
    for (i = 0; i < game.world.party.championCount; ++i)
        game.world.party.champions[i].hp.current = 0;
    for (i = 0; i < 3 && !game.csbLossPhase; ++i)
        (void)M11_GameView_AdvanceIdleTick(&game);
}

/* Runs until the phase changes and returns the VBlanks it took. */
static int run_phase(void)
{
    const int phase = game.csbLossPhase;
    int count = 0;
    while (game.csbLossPhase == phase && count < 2000) {
        (void)M11_GameView_AdvanceIdleTick(&game);
        ++count;
    }
    return count;
}

static int run_to_the_end(int fade)
{
    CHECK(game.csbLossPhase == M11_CSB_LOSS_SCREAM && game.partyDead,
          "the scream starts");
    draw("1-scream");
    CHECK(drawn(0, 33, 224, 136) > 5000, "the dungeon stays during the scream");
    CHECK(run_phase() == 240, "the scream lasts 240 VBlanks");
    CHECK(run_phase() == fade, "the dungeon fades out");
    CHECK(run_phase() == fade, "THE END fades in");
    CHECK(game.csbLossPhase == M11_CSB_LOSS_END, "THE END stays");
    draw("2-end");
    CHECK(drawn(120, 90, 80, 24) > 100 &&
          drawn(0, 0, 320, 200) == drawn(120, 90, 80, 24),
          "only THE END is on the screen");
    CHECK(run_phase() == 300, "THE END lasts 300 VBlanks");
    return 1;
}

static int check_without_save(int fade)
{
    kill_party();
    if (!run_to_the_end(fade)) return 0;
    CHECK(run_phase() == fade && run_phase() == fade &&
          game.csbLossPhase == M11_CSB_LOSS_CREDITS, "the credits follow");
    draw("3-credits");
    CHECK(drawn(0, 0, 320, 200) > 20000, "the credits are drawn");
    CHECK(M11_GameView_HandlePointerButton(&game, 10, 10,
              M11_DM1_MOUSE_MASK_LEFT) == M11_GAME_INPUT_RETURN_TO_MENU,
          "a click leaves the credits");
    return 1;
}

static int check_with_save(int fade, int buttons, int creditsReturn)
{
    unsigned int savedTick;
    int x, y;
    CHECK(M11_GameView_QuickSave(&game), "the game is saved");
    savedTick = game.world.gameTick;
    x = game.world.party.mapX;
    y = game.world.party.mapY;
    (void)M11_GameView_AdvanceIdleTick(&game);
    kill_party();
    if (!run_to_the_end(fade)) return 0;
    CHECK(run_phase() == fade && game.csbLossPhase == M11_CSB_LOSS_BUTTONS,
          "the restart button appears");
    draw("4-restart");
    CHECK(drawn(30, 140, 260, 22) > 560, "the restart button is drawn");
    CHECK(run_phase() == buttons, "the button waits");
    CHECK(run_phase() == fade && run_phase() == fade &&
          game.csbLossPhase == M11_CSB_LOSS_CREDITS, "the credits follow");
    if (!creditsReturn) return 1;
    (void)M11_GameView_HandlePointerButton(&game, 10, 10,
                                           M11_DM1_MOUSE_MASK_LEFT);
    CHECK(run_phase() == fade && run_phase() == fade && run_phase() == 1 &&
          run_phase() == fade && game.csbLossPhase == M11_CSB_LOSS_BUTTONS,
          "a click on the credits returns to the button");
    (void)M11_GameView_HandlePointerButton(&game, 160, 152,
                                           M11_DM1_MOUSE_MASK_LEFT);
    CHECK(run_phase() == fade && !game.csbLossPhase, "the game is loaded");
    CHECK(!game.partyDead && !game.world.partyDead &&
          game.world.gameTick == savedTick && game.world.party.mapX == x &&
          game.world.party.mapY == y &&
          game.world.party.champions[0].hp.current > 0,
          "the saved game continues");
    draw("5-restarted");
    CHECK(drawn(0, 33, 224, 136) > 5000, "the dungeon is back");
    (void)M11_GameView_AdvanceIdleTick(&game);
    CHECK(game.world.gameTick == savedTick + 1u, "time goes on");
    return 1;
}

int main(int argc, char **argv)
{
    const char *archive = getenv("FIRESTAFF_DM1_PANELS_ARCHIVE");
    const int language = argc > 2 ? atoi(argv[2]) : 0;
    int round, ok = 1;
    if (argc < 2 || !archive) return 77;
    for (round = 0; ok && round < 2; ++round) {
        int fade, atari, i;
        M11_GameView_Init(&game);
        if (!start(archive, argv[1], language)) {
            puts("SKIP: original media missing");
            return 77;
        }
        for (i = 0; game.world.party.championCount < 2 && i < 24; ++i)
            (void)M11_GameView_RecruitChampionByMirrorOrdinal(&game, i);
        if (game.inventoryPanelActive) M11_GameView_ToggleInventoryPanel(&game);
        atari = game.assetLoader.atariStDm1;
        fade = game.assetLoader.dm1Amiga36 ? 15 : 8;
        ok = round ? check_with_save(fade, atari ? 599 : 899, !atari)
                   : check_without_save(fade);
        M11_GameView_Shutdown(&game);
    }
    if (ok) puts("PASS: the screens after the party dies");
    return ok ? 0 : 1;
}
