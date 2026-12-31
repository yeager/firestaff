/* Original PC34 English media: the view from inside a doorway and the
 * Thieves Eye.
 *
 * DUNVIEW.C F0127:8023-8047 draws the door frame (graphic 86) edge-on when
 * the party stands in a doorway and looks along the wall. With the Thieves
 * Eye active, that frame and the wall in front of the party get a hole
 * (graphic 41) through which the square behind shows.
 * PANEL.C F0355:2445-2446 takes the movement keys away while an inventory is
 * open. */
#include "asset_find_by_hash.h"
#include "m11_game_view.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define GRAPHICS_MD5 "fa6b1aa29e191418713bf2cda93d962e"
#define VIEW_Y 33
#define CYAN 4

typedef unsigned char Frame[320 * 200];
static M11_GameViewState game;
static int failures;

static void expect(int ok, const char *what)
{
    if (!ok) {
        fprintf(stderr, "FAIL %s\n", what);
        ++failures;
    }
}

static int boot(const char *archive)
{
    static char graphics[ASSET_PATH_MAX];
    M11_GameLaunchSpec spec;
    if (!asset_find_by_md5(archive, GRAPHICS_MD5, graphics,
                           (int)sizeof(graphics), 8)) return 0;
    memset(&spec, 0, sizeof(spec));
    spec.title = "DUNGEON MASTER";
    spec.gameId = "dm1";
    spec.dataDir = archive;
    spec.sourceId = "dm1";
    spec.rendererBackend = M12_RENDERER_BACKEND_AUTO;
    spec.sourceKind = M11_GAME_SOURCE_BUILTIN_CATALOG;
    spec.presentationMode = M12_PRESENTATION_V1_ORIGINAL;
    spec.verifiedAssetMd5 = GRAPHICS_MD5;
    spec.verifiedAssetPath = graphics;
    M11_GameView_Init(&game);
    return M11_GameView_Start(&game, &spec);
}

static void look(int map, int x, int y, int direction, int eye, Frame out)
{
    game.world.partyMapIndex = map;
    game.world.party.mapIndex = map;
    game.world.party.mapX = x;
    game.world.party.mapY = y;
    game.world.party.direction = direction;
    game.world.lifecycle.status.thievesEyeCount = (unsigned char)eye;
    game.world.magic.magicalLightAmount = 200;
    memset(out, 0, sizeof(Frame));
    M11_GameView_Draw(&game, out, 320, 200);
}

/* Pixels of one colour in a box of the viewport. */
static int count(const Frame f, int colour, int x0, int x1, int y0, int y1)
{
    int n = 0;
    for (int y = y0; y <= y1; ++y)
        for (int x = x0; x <= x1; ++x)
            n += (f[(VIEW_Y + y) * 320 + x] & 15) == colour;
    return n;
}

static int differ(const Frame a, const Frame b, int x0, int x1, int y0, int y1)
{
    int n = 0;
    for (int y = y0; y <= y1; ++y)
        for (int x = x0; x <= x1; ++x)
            n += a[(VIEW_Y + y) * 320 + x] != b[(VIEW_Y + y) * 320 + x];
    return n;
}

/* Whether one of the four ways of stepping moves the party. */
static int walks(void)
{
    static const M12_MenuInput steps[4] = {
        M12_MENU_INPUT_UP, M12_MENU_INPUT_DOWN,
        M12_MENU_INPUT_STRAFE_LEFT, M12_MENU_INPUT_STRAFE_RIGHT};
    const int x = game.world.party.mapX, y = game.world.party.mapY;
    for (int i = 0; i < 4; ++i) {
        (void)M11_GameView_HandleInput(&game, steps[i]);
        for (int tick = 0; tick < 6; ++tick)
            M11_GameView_AdvanceIdleTick(&game);
        if (game.world.party.mapX != x || game.world.party.mapY != y)
            return 1;
    }
    return 0;
}

int main(void)
{
    const char *archive = getenv("FIRESTAFF_DM1_PC34_ARCHIVE");
    static Frame plain, eye;
    if (!archive || !archive[0] || !boot(archive)) {
        puts("SKIP: needs the original PC34 media");
        return 77;
    }

    /* Map 5, 18,30 is a doorway between north and south. */
    look(5, 18, 30, 1, 0, plain);
    expect(count(plain, 0, 109, 112, 8, 118) > 400,
           "the slot of the door shows in the frame of the doorway");
    look(5, 18, 30, 1, 1, eye);
    expect(count(plain, CYAN, 60, 165, 15, 115) == 0 &&
           count(eye, CYAN, 60, 165, 15, 115) > 100 &&
           differ(plain, eye, 85, 140, 45, 85) > 1000,
           "the Thieves Eye makes a hole through the doorway wall");
    expect(differ(plain, eye, 0, 55, 0, 135) == 0 &&
           differ(plain, eye, 170, 223, 0, 135) == 0,
           "the hole leaves the rest of the view alone");

    /* A plain wall in front of the party. */
    look(5, 18, 31, 2, 0, plain);
    look(5, 18, 31, 2, 1, eye);
    expect(count(plain, CYAN, 60, 165, 15, 115) == 0 &&
           count(eye, CYAN, 60, 165, 15, 115) > 100 &&
           differ(plain, eye, 85, 140, 45, 85) > 1000,
           "the Thieves Eye makes a hole through a wall");
    expect(differ(plain, eye, 0, 55, 0, 135) == 0,
           "the hole leaves the wall beside it alone");

    M11_GameView_Shutdown(&game);

    /* A new game stands in the entrance with nobody recruited: give it one
     * champion, so that an inventory can open. */
    expect(boot(archive), "the game starts again");
    game.world.party.championCount = 1;
    game.world.party.activeChampionIndex = 0;
    game.world.party.champions[0].present = 1;
    game.world.party.champions[0].hp.current = 50;
    game.world.party.champions[0].hp.maximum = 50;
    game.world.party.champions[0].stamina.current = 500;
    game.world.party.champions[0].stamina.maximum = 500;
    game.world.party.champions[0].food = 1500;
    game.world.party.champions[0].water = 1500;
    expect(M11_GameView_ToggleInventoryPanel(&game) &&
           game.inventoryPanelActive, "the inventory opens");
    expect(!walks(), "the party stands still while an inventory is open");
    if (game.inventoryPanelActive) (void)M11_GameView_ToggleInventoryPanel(&game);
    expect(!game.inventoryPanelActive && walks(),
           "the party walks again when it is closed");

    M11_GameView_Shutdown(&game);
    if (failures) return 1;
    puts("PASS doorway frame and Thieves Eye");
    return 0;
}
