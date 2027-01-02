/* The page where a reborn champion gets a new name (CHAMPION.C F0281), drawn
 * from the player's own files: the panel has no block of its transparent
 * color, and the typed name stands on its line and not on the letters. */
#include "asset_find_by_hash.h"
#include "m11_game_view.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static M11_GameViewState game;
static unsigned char inventory[320 * 200], empty[320 * 200], typed[320 * 200];
static int failures;

#define CHECK(c) do { if (!(c)) { \
    fprintf(stderr, "line %d: %s\n", __LINE__, #c); ++failures; } } while (0)

static int count(const unsigned char *page, int x, int y, int w, int h, int color)
{
    int sum = 0;
    for (int j = y; j < y + h; ++j) for (int i = x; i < x + w; ++i)
        sum += (page[j * 320 + i] & 15) == color;
    return sum;
}

static int same(const unsigned char *a, const unsigned char *b, int x, int y, int w, int h)
{
    for (int j = y; j < y + h; ++j)
        if (memcmp(a + j * 320 + x, b + j * 320 + x, (size_t)w)) return 0;
    return 1;
}

/* The next mirror that still shows a champion. */
static int choose(void)
{
    for (int x = 0; x < 32; ++x) for (int y = 0; y < 32; ++y) for (int d = 0; d < 4; ++d) {
        game.world.party.mapX = x;
        game.world.party.mapY = y;
        game.world.party.direction = d;
        if (M11_GameView_GetFrontMirrorOrdinal(&game) >= 0)
            return M11_GameView_SelectFrontMirrorCandidate(&game);
    }
    return 0;
}

int main(int argc, char **argv)
{
    static char graphics[ASSET_PATH_MAX];
    const char *archive = getenv("FIRESTAFF_DM1_PANELS_ARCHIVE");
    const char *md5 = argc > 1 ? argv[1] : "fa6b1aa29e191418713bf2cda93d962e";
    M11_GameLaunchSpec spec;
    if (!archive || !*archive) archive = getenv("FIRESTAFF_DM1_PC34_ARCHIVE");
    if (!archive || !asset_find_by_md5(archive, md5, graphics, sizeof(graphics), 8)) {
        puts("SKIP: original files of Dungeon Master not available");
        return 77;
    }
    for (int modern = 0; modern < 2; ++modern) {
    M11_GameView_Init(&game);
    memset(&spec, 0, sizeof(spec));
    spec.title = "DUNGEON MASTER";
    spec.gameId = spec.sourceId = "dm1";
    spec.dataDir = archive;
    spec.rendererBackend = M12_RENDERER_BACKEND_AUTO;
    spec.sourceKind = M11_GAME_SOURCE_BUILTIN_CATALOG;
    spec.presentationMode = modern ? M12_PRESENTATION_V22_MODERN : M12_PRESENTATION_V1_ORIGINAL;
    spec.verifiedAssetMd5 = md5;
    spec.verifiedAssetPath = graphics;
    if (!M11_GameView_Start(&game, &spec) || !choose()) {
        fputs("no champion to choose\n", stderr);
        return 1;
    }
    M11_GameView_Draw(&game, inventory, 320, 200);
    /* F0280: the first candidate leads the party, and its page is open. The
     * box at the top shows its portrait and bars. */
    CHECK(game.world.party.activeChampionIndex == 0);
    CHECK(game.dm1InventoryChampionOrdinal == 1);
    CHECK(count(inventory, 0, 0, 67, 29, 0) < 67 * 29 / 2);
    CHECK(!count(inventory, 69, 0, 67, 29, 12));
    CHECK(M11_GameView_BeginMirrorCandidateReincarnateRename(&game));
    M11_GameView_Draw(&game, empty, 320, 200);
    /* F0281 erases the old name and leaves the page beside the panel. */
    CHECK(count(inventory, 3, 36, 160, 6, 12) < 160 * 6);
    CHECK(count(empty, 3, 36, 160, 6, 12) == 160 * 6);
    CHECK(!count(empty, 80, 85, 144, 73, 4));
    CHECK(same(inventory, empty, 0, 105, 80, 64));
    /* The cursor and then the letters stand on the line for the name. */
    CHECK(count(empty, 177, 87, 6, 6, 9) > 0);
    CHECK(M11_GameView_ApplyMirrorCandidateRenameAscii(&game, 'H'));
    CHECK(M11_GameView_ApplyMirrorCandidateRenameAscii(&game, 'I'));
    M11_GameView_Draw(&game, typed, 320, 200);
    CHECK(count(typed, 177, 87, 12, 5, 13) > 12);
    CHECK(count(typed, 189, 87, 6, 6, 9) > 0);
    /* The letters to choose from stay whole. */
    CHECK(same(empty, typed, 80, 111, 144, 58));
    CHECK(count(typed, 0, 0, 67, 29, 0) < 67 * 29 / 2);
    /* A second champion has a page and a box of its own. */
    CHECK(M11_GameView_ApplyMirrorCandidateRenameCommand(&game,
        DM1_V1_RESURRECTION_RENAME_UI_COMMAND_OK_PC34_COMPAT));
    CHECK(!game.candidateMirrorPanelActive && game.dm1InventoryChampionOrdinal == 0);
    CHECK(choose());
    M11_GameView_Draw(&game, typed, 320, 200);
    CHECK(game.world.party.championCount == 2);
    CHECK(game.world.party.activeChampionIndex == 0);
    CHECK(game.dm1InventoryChampionOrdinal == 2);
    CHECK(count(typed, 69, 0, 67, 29, 0) < 67 * 29 / 2);
    CHECK(!same(inventory, typed, 0, 36, 224, 130));
    M11_GameView_Shutdown(&game);
    if (failures) fprintf(stderr, "in %s\n", modern ? "Modern" : "Original");
    }
    if (failures) return 1;
    puts("PASS dm1 rename page");
    return 0;
}
