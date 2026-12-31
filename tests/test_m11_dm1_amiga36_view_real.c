/* Amiga 3.6 has the same C696 layout, wall graphics and MEDIA720 drawing
 * paths as PC 3.4 (ReDMCSB DUNVIEW.C), so the same square looks the same.
 * Each view below was wrong on Amiga 3.6 before it used that layout. */
#include "asset_find_by_hash.h"
#include "m11_game_view.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

enum { VIEW_X = 0, VIEW_Y = 33, VIEW_W = 224, VIEW_H = 136 };

static const struct { int map, x, y, direction; const char *what; } k_views[] = {
    {12, 15, 2, 1, "far wall"},
    {4, 14, 15, 3, "door frame and wooden door"},
    {3, 9, 9, 0, "floor grate"},
    {3, 17, 30, 2, "small switch"},
    {1, 11, 5, 0, "stairs level"},
};
enum { VIEW_COUNT = (int)(sizeof(k_views) / sizeof(k_views[0])) };

static M11_GameViewState game;
static unsigned char frame[320 * 200];
static unsigned char pictures[2][VIEW_COUNT][VIEW_W * VIEW_H];

/* 1 on success, 0 on failure, 77 without the original archive. */
static int capture(const char *variable, const char *md5, int edition)
{
    static char graphics[ASSET_PATH_MAX];
    const char *archive = getenv(variable);
    M11_GameLaunchSpec spec;
    if (!archive || !archive[0] ||
        !asset_find_by_md5(archive, md5, graphics, sizeof(graphics), 8)) return 77;
    memset(&spec, 0, sizeof(spec));
    spec.title = "Dungeon Master";
    spec.gameId = spec.sourceId = "dm1";
    spec.dataDir = archive;
    spec.rendererBackend = M12_RENDERER_BACKEND_AUTO;
    spec.sourceKind = M11_GAME_SOURCE_BUILTIN_CATALOG;
    spec.presentationMode = M12_PRESENTATION_V1_ORIGINAL;
    spec.verifiedAssetMd5 = md5;
    spec.verifiedAssetPath = graphics;
    M11_GameView_Init(&game);
    if (!M11_GameView_Start(&game, &spec)) return 0;
    game.world.magic.magicalLightAmount = 200;
    for (int view = 0; view < VIEW_COUNT; ++view) {
        game.world.party.mapIndex = k_views[view].map;
        game.world.party.mapX = k_views[view].x;
        game.world.party.mapY = k_views[view].y;
        game.world.party.direction = k_views[view].direction;
        game.world.newPartyMapIndex = -1;
        M11_GameView_Draw(&game, frame, 320, 200);
        for (int y = 0; y < VIEW_H; ++y)
            for (int x = 0; x < VIEW_W; ++x)
                pictures[edition][view][y * VIEW_W + x] =
                    frame[(VIEW_Y + y) * 320 + VIEW_X + x] & 15;
    }
    M11_GameView_Shutdown(&game);
    return 1;
}

int main(void)
{
    int ok = 1;
    int result = capture("FIRESTAFF_DM1_PC34_ARCHIVE",
                         "fa6b1aa29e191418713bf2cda93d962e", 0);
    if (result == 1)
        result = capture("FIRESTAFF_DM1_AMIGA36_ARCHIVE",
                         "7f9458e4a3972d06e649a6fa85a7f34b", 1);
    if (result == 77) {
        puts("SKIP: original archives not found");
        return 77;
    }
    if (result != 1) {
        fputs("FAIL: the game does not start\n", stderr);
        return 1;
    }
    for (int view = 0; view < VIEW_COUNT; ++view) {
        int different = 0;
        for (int i = 0; i < VIEW_W * VIEW_H; ++i)
            different += pictures[0][view][i] != pictures[1][view][i];
        /* A few ornament pixels use another colour in the Amiga file. */
        if (different > 8) {
            fprintf(stderr, "FAIL: %s at map %d %d,%d differs in %d pixels\n",
                    k_views[view].what, k_views[view].map, k_views[view].x,
                    k_views[view].y, different);
            ok = 0;
        }
    }
    if (ok) puts("PASS: Amiga 3.6 view equals PC 3.4");
    return ok ? 0 : 1;
}
