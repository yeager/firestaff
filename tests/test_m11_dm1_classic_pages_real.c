/* Pages of the Atari ST and Amiga editions, on original media:
 *   test_m11_dm1_classic_pages_real <archive> <GRAPHICS.DAT md5>
 * COMMAND.C F0380 and G0449 to G0451, F0379 (sleep) and LOADSAVE.C F0433.
 * The PC edition runs the parts it shares with them. */
#include "asset_find_by_hash.h"
#include "dm1_v1_mouse_routes_pc34_compat.h"
#include "m11_game_view.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static M11_GameViewState game;
static unsigned char frame[320 * 200], other[320 * 200];

#define CHECK(ok, text) do { if (!(ok)) { \
    fprintf(stderr, "FAIL: %s\n", text); return 0; } } while (0)

static int start(const char *archive, const char *md5)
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
    return M11_GameView_Start(&game, &spec);
}

static void click(int x, int y)
{
    int i;
    (void)M11_GameView_HandlePointerButton(&game, x, y, M11_DM1_MOUSE_MASK_LEFT);
    (void)M11_GameView_HandlePointerButtonRelease(&game, x, y,
                                                  M11_DM1_MOUSE_MASK_LEFT);
    for (i = 0; i < 4; ++i) (void)M11_GameView_PollDm1SourceCommands(&game);
}

/* Pixels in the dungeon view that are not black. */
static int view_ink(void)
{
    int i, count = 0;
    M11_GameView_Draw(&game, frame, 320, 200);
    for (i = 33 * 320; i < 169 * 320; ++i)
        count += i % 320 < 224 && (frame[i] & 15) != 0;
    return count;
}

static int check_without_party(void)
{
    CHECK(game.world.party.championCount == 0, "the game starts without champions");
    (void)M11_GameView_ToggleInventoryPanel(&game);
    CHECK(!game.inventoryPanelActive, "an empty party has a champion page");
    (void)M11_GameView_HandleInput(&game, M12_MENU_INPUT_CHAMPION_1_INVENTORY);
    CHECK(!game.inventoryPanelActive, "F1 without champions opens a page");
    return 1;
}

static int check_pages(void)
{
    int i;
    for (i = 0; i < 2; ++i) {
        (void)M11_GameView_HandleInput(&game,
            (M12_MenuInput)(M12_MENU_INPUT_CHAMPION_1_INVENTORY + i));
        CHECK(game.inventoryPanelActive, "F1/F2 do not open the champion page");
    }
    (void)M11_GameView_HandleInput(&game, M12_MENU_INPUT_CHAMPION_2_INVENTORY);
    CHECK(!game.inventoryPanelActive, "F2 again does not close the page");
    (void)M11_GameView_HandleInput(&game, M12_MENU_INPUT_CHAMPION_4_INVENTORY);
    CHECK(!game.inventoryPanelActive, "F4 opens a champion who is not there");
    return 1;
}

static int check_frozen(void)
{
    const int full = view_ink();
    int ink;
    CHECK(full > 5000, "the dungeon is missing");
    (void)M11_GameView_HandleInput(&game, M12_MENU_INPUT_FREEZE_TOGGLE);
    CHECK(M11_GameView_Dm1OriginalFrozen(&game), "Escape does not freeze the game");
    ink = view_ink();
    CHECK(ink > 50 && ink < 600, "the frozen page is not a text on black");
    (void)M11_GameView_HandleInput(&game, M12_MENU_INPUT_UP);
    CHECK(M11_GameView_Dm1OriginalFrozen(&game), "a step ends the pause");
    click(100, 100);
    CHECK(!M11_GameView_Dm1OriginalFrozen(&game), "a click does not end the pause");
    CHECK(view_ink() == full, "the dungeon does not come back");
    return 1;
}

static int check_save_dialog(int right, int y)
{
    int i, changed = 0;
    if (!game.inventoryPanelActive) M11_GameView_ToggleInventoryPanel(&game);
    CHECK(game.inventoryPanelActive, "the champion page does not open");
    M11_GameView_Draw(&game, other, 320, 200);
    /* The disk picture's outermost pixels belong to it. */
    click(right, y);
    CHECK(game.dialogOverlayActive, "the disk does not open the save menu");
    M11_GameView_Draw(&game, frame, 320, 200);
    for (i = 33 * 320; i < 169 * 320; ++i)
        changed += i % 320 < 224 && frame[i] != other[i];
    CHECK(changed > 10000, "the save menu is hidden behind the champion page");
    M11_GameView_DismissDialogOverlay(&game);
    CHECK(!game.dialogOverlayActive, "the save menu does not close");
    return 1;
}

static int check_sleep(int x, int y)
{
    int ink;
    if (!game.inventoryPanelActive) M11_GameView_ToggleInventoryPanel(&game);
    click(x, y);
    CHECK(game.resting, "the sleep picture does not put the party to sleep");
    ink = view_ink();
    CHECK(ink > 50 && ink < 600, "the sleeping page is not a text on black");
    click(100, 100);
    CHECK(!game.resting, "a click does not wake the party");
    CHECK(view_ink() > 5000, "the dungeon is missing after sleep");
    return 1;
}

/* DUNGEON.C G0243 of the older editions, also after a save was loaded. */
/* F0355: an open page replaces the click areas of the dungeon view and of
 * the arrows (G0448), so a click between its boxes keeps the held object. */
static int check_held_object(void)
{
    const unsigned short held = (unsigned short)(THING_TYPE_WEAPON << 10);
    int x, y, px, py, i;
    CHECK(DM1_V1_M11Runtime_SetLeaderHandObjectPc34Compat(&game, held),
          "the hand does not take a weapon");
    if (!game.inventoryPanelActive) (void)M11_GameView_ToggleInventoryPanel(&game);
    CHECK(game.inventoryPanelActive, "the champion page does not open");
    px = game.world.party.mapX;
    py = game.world.party.mapY;
    for (y = 33; y < 169; y += 4)
        for (x = 0; x < 224; x += 4) {
            int space = 0, zone = 0;
            if (DM1_V1_MouseRoutes_CommandForScreenPointPc34Compat(
                    DM1_V1_MOUSE_LIST_INVENTORY_PC34, x, y,
                    DM1_V1_MOUSE_MASK_LEFT_PC34, &space, &zone) ||
                (x > 160 && y < 55) || y > 150) continue;
            click(x, y);
            if (DM1_V1_M11Runtime_GetLeaderHandThingPc34Compat(&game) == held)
                continue;
            fprintf(stderr, "click %d,%d\n", x, y);
            CHECK(0, "a click on the champion page drops the held object");
        }
    for (y = 125; y < 169; y += 10)
        for (x = 235; x < 320; x += 20) {
            click(x, y);
            for (i = 0; i < 6; ++i) (void)M11_GameView_AdvanceIdleTick(&game);
        }
    CHECK(game.world.party.mapX == px && game.world.party.mapY == py,
          "the arrows move the party behind the champion page");
    if (game.inventoryPanelActive) (void)M11_GameView_ToggleInventoryPanel(&game);
    CHECK(!game.inventoryPanelActive, "the champion page does not close");
    DM1_V1_M11Runtime_ClearLeaderHandObjectPc34Compat(&game);
    return 1;
}

static int check_edition(int pc)
{
    const int older = !pc && !game.assetLoader.dm1Amiga36;
    int i;
    for (i = 0; i < 2; ++i) {
        CHECK(game.world.editionCreatureProperties[8] == (older ? 0x4664 : 0) &&
              game.world.editionCreatureRanges[11] == (older ? 0x1314 : 0) &&
              game.world.dm1MeleeEdition == (pc ? DM1_MELEE_EDITION_UNKNOWN
                  : older ? DM1_MELEE_EDITION_ATARI_AMIGA2
                  : DM1_MELEE_EDITION_AMIGA36),
              i ? "loading a save loses the edition's combat rules"
                : "the edition's combat rules are missing");
        if (i) break;
        CHECK(M11_GameView_QuickSave(&game) && M11_GameView_QuickLoad(&game),
              "saving and loading fails");
        (void)M11_GameView_HandleInput(&game, M12_MENU_INPUT_NONE);
        (void)M11_GameView_AdvanceIdleTick(&game);
    }
    return 1;
}

int main(int argc, char **argv)
{
    static char path[1024];
    FILE *media = argc > 2 ? fopen(argv[1], "rb") : NULL;
    int ok, pc;
    if (argc < 3) return 1;
    if (!media) return 77;
    fclose(media);
    pc = !strcmp(argv[2], "fa6b1aa29e191418713bf2cda93d962e");
    M11_GameView_Init(&game);
    ok = start(argv[1], argv[2]);
    if (!ok) fputs("FAIL: the game did not start\n", stderr);
    ok = ok && check_without_party();
    if (ok) {
        const int a36 = game.assetLoader.dm1Amiga36;
        (void)M11_GameView_RecruitChampionByMirrorOrdinal(&game, 0);
        (void)M11_GameView_RecruitChampionByMirrorOrdinal(&game, 1);
        ok = M11_GameView_GetQuickSavePath(&game, path, sizeof(path)) &&
            !pc == (strstr(path, "classic") != NULL);
        if (!ok) fputs("FAIL: PC and Atari ST/Amiga share a save file\n", stderr);
        ok = ok && (pc || check_pages()) && (pc || check_frozen()) &&
            check_held_object() &&
            check_save_dialog(pc ? 184 : a36 ? 173 : 174, pc ? 40 : a36 ? 35 : 36) &&
            check_sleep(pc ? 199 : a36 ? 205 : 204, 40) && check_edition(pc);
    }
    M11_GameView_Shutdown(&game);
    if (ok) puts("PASS: DM1 pages");
    return ok ? 0 : 1;
}
