/* The ending after Lord Chaos is fused, on original media:
 *   test_m11_dm1_win_screens_real <GRAPHICS.DAT md5>
 * ENDGAME.C F0446, F0445 and F0444: the bursts, the three lords, the four
 * messages, the last wait and the page with the champions. The party
 * is placed in memory, and the actions are given directly. With FIRESTAFF_WIN_DUMP=<folder>
 * every step is also written as a picture. */
#include "asset_find_by_hash.h"
#include "dm1_v1_mouse_routes_pc34_compat.h"
#include "m11_game_view.h"
#include "memory_projectile_pc34_compat.h"
#include "memory_tick_orchestrator_pc34_compat.h"
#include "render_sdl_m11.h"
#include "../src/engine/m11_csb_loss.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static M11_GameViewState game;
static unsigned char frame[320 * 200];

#define CHECK(condition, text) do { if (!(condition)) { \
    fprintf(stderr, "FAIL line %d: %s\n", __LINE__, text); return 0; } } while (0)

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
    const char *folder = getenv("FIRESTAFF_WIN_DUMP");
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

static unsigned short *first_thing(int map, int x, int y)
{
    int column;
    const struct DungeonDatState_Compat *dungeon = game.world.dungeon;
    struct DungeonThings_Compat *things = game.world.things;
    int index = 0, m;
    for (m = 0; m <= map; ++m)
        for (column = 0; column < dungeon->maps[m].width; ++column) {
            int row;
            for (row = 0; row < dungeon->maps[m].height; ++row) {
                if (!(dungeon->tiles[m].squareData[column * dungeon->maps[m].height + row] & 0x10))
                    continue;
                if (m == map && column == x && row == y)
                    return &things->squareFirstThings[index];
                ++index;
            }
        }
    return NULL;
}

/* The first group of a creature type and its square. */
static unsigned short find_group(int type, int *map, int *x, int *y)
{
    const struct DungeonDatState_Compat *dungeon = game.world.dungeon;
    for (*map = 0; *map < (int)dungeon->header.mapCount; ++*map)
        for (*x = 0; *x < dungeon->maps[*map].width; ++*x)
            for (*y = 0; *y < dungeon->maps[*map].height; ++*y) {
                const unsigned short *first = first_thing(*map, *x, *y);
                if (first && ((*first >> 10) & 15) == 4 &&
                    game.world.things->groups[*first & 1023].creatureType == type)
                    return *first;
            }
    return 0xffff;
}

static const int step_x[4] = {0, 1, 0, -1}, step_y[4] = {-1, 0, 1, 0};

/* PROJEXPL.C F0223: the squares Lord Chaos may slip to. */
static int lets_chaos_in(int map, int x, int y)
{
    const struct DungeonMapDesc_Compat *desc = &game.world.dungeon->maps[map];
    int element;
    if (x < 0 || y < 0 || x >= desc->width || y >= desc->height) return 0;
    element = game.world.dungeon->tiles[map].squareData[x * desc->height + y] >> 5;
    return element == 1 || element == 2 || element == 4 || element == 5;
}

static int caged(int map, int x, int y)
{
    int i;
    for (i = 0; i < EXPLOSION_LIST_CAPACITY; ++i)
        if (game.world.explosions.entries[i].reserved0 &&
            game.world.explosions.entries[i].explosionType == C050_EXPLOSION_FLUXCAGE &&
            game.world.explosions.entries[i].mapIndex == map &&
            game.world.explosions.entries[i].mapX == x &&
            game.world.explosions.entries[i].mapY == y) return 1;
    return 0;
}

/* The first champion acts on (x, y) from the next square in a direction. */
static int act(int action, int x, int y, int from)
{
    game.world.party.mapX = x + step_x[from];
    game.world.party.mapY = y + step_y[from];
    game.world.party.direction = game.world.party.champions[0].direction =
        (unsigned char)((from + 2) & 3);
    memset(game.actionDisabledTicks, 0, sizeof(game.actionDisabledTicks));
    game.world.party.champions[0].hp.current = game.world.party.champions[0].hp.maximum;
    return M11_GameView_TriggerNonMeleeActionByIndex(&game, 0, action);
}

/* He moves on every few ticks, so cage him where he is until he is shut in. */
static int fuse_chaos(unsigned short chaos)
{
    int round, map, x, y, side;
    for (round = 0; round < 400 && !M11_GameView_IsGameWon(&game); ++round) {
        if (find_group(23, &map, &x, &y) != chaos) return 0;
        for (side = 0; side < 4; ++side)
            if (lets_chaos_in(map, x + step_x[side], y + step_y[side]) &&
                !caged(map, x + step_x[side], y + step_y[side])) break;
        if (side < 4) {
            const int cx = x + step_x[side], cy = y + step_y[side];
            int from;
            for (from = 0; from < 4; ++from) {
                const int px = cx + step_x[from], py = cy + step_y[from];
                if ((px != x || py != y) && px >= 0 && py >= 0 &&
                    px < game.world.dungeon->maps[map].width &&
                    py < game.world.dungeon->maps[map].height) break;
            }
            (void)act(35, cx, cy, from & 3);
            continue;
        }
        for (side = 0; side < 4; ++side)
            if (lets_chaos_in(map, x + step_x[side], y + step_y[side])) break;
        if (side == 4) return 0;
        (void)act(43, x, y, side);
    }
    return M11_GameView_IsGameWon(&game);
}

static int check_win(int amiga36)
{
    int map, x, y, i, phase, blanks = 0, texts = 0, textBlanks = 0, burst = 0;
    int lords = 0, open = -1;
    const unsigned short chaos = find_group(23, &map, &x, &y);
    char name[32];
    CHECK(chaos != 0xffff, "Lord Chaos is in the dungeon");
    /* The next tick enters the level and wakes its groups. */
    game.world.party.mapIndex = map;
    game.world.party.mapX = x;
    game.world.party.mapY = y + 1;
    game.world.party.direction = 0;
    game.world.newPartyMapIndex = map;
    game.world.magic.magicalLightAmount = 300;
    (void)M11_GameView_AdvanceIdleTick(&game);
    CHECK(fuse_chaos(chaos), "Lord Chaos is caged and fused");
    CHECK(M11_GameView_IsGameWon(&game) && game.csbLossPhase >= M11_DM1_WIN_STEPS,
          "the ending starts");
    for (phase = -1; game.csbLossPhase != M11_DM1_WIN_PAGE && blanks < 20000; ++blanks) {
        if (game.csbLossPhase == M11_DM1_WIN_TEXT) ++textBlanks;
        if (game.csbLossPhase != phase || game.dm1WinIndex != texts) {
            phase = game.csbLossPhase;
            if (phase == M11_DM1_WIN_TEXT) {
                snprintf(name, sizeof(name), "text-%d", ++open);
                draw(name);
                CHECK(drawn(0, 172, 320, 28) > 200, "the message is on the screen");
            }
            texts = game.dm1WinIndex;
        }
        if (phase == M11_DM1_WIN_STEPS && blanks % 5 == 0) {
            int center;
            M11_GameView_Draw(&game, frame, 320, 200);
            center = drawn(60, 60, 104, 100);
            burst += center > 0;
            if (blanks % 25 == 0) {
                snprintf(name, sizeof(name), "step-%03d", blanks);
                draw(name);
            }
        }
        {
            const int type = game.world.things->groups[chaos & 1023].creatureType;
            lords |= type == 23 ? 1 : type == 25 ? 2 : type == 26 ? 4 : 8;
        }
        (void)M11_GameView_AdvanceIdleTick(&game);
    }
    CHECK(game.csbLossPhase == M11_DM1_WIN_PAGE, "the champion page comes");
    CHECK(open == 3 && textBlanks >= 4 * M11_DM1_WIN_TEXT_VBLANKS &&
          textBlanks <= 4 * (M11_DM1_WIN_TEXT_VBLANKS + 2 * M11_DM1_WIN_FRAME_VBLANKS),
          "four messages of 780 VBlanks");
    CHECK(burst > 20, "the steps are drawn");
    if (lords != 7) fprintf(stderr, "lords %d\n", lords);
    CHECK(lords == 7, "Lord Chaos, Lord Order and the Grey Lord");
    draw("page");
    CHECK(m11_csb_loss_full_page(M11_DM1_WIN_PAGE) && m11_csb_loss_full_page(M11_CSB_LOSS_END) &&
          m11_csb_loss_full_page(M11_CSB_LOSS_CREDITS) &&
          !m11_csb_loss_full_page(M11_CSB_LOSS_FADE_OUT) &&
          !m11_csb_loss_full_page(M11_DM1_WIN_FADE_OUT) &&
          !m11_csb_loss_full_page(M11_DM1_WIN_TEXT),
          "only these pages hide the dungeon in Modern");
    for (i = 0; i < game.world.party.championCount; ++i) {
        CHECK(drawn(24, 8 + 48 * i, 40, 36) > 600, "a portrait");
        CHECK(drawn(84, 6 + 48 * i, 150, 30) > 80, "a name and its titles");
        /* Color 12 is the page itself. */
        for (x = 10; x < 60 && frame[(20 + 48 * i) * 320 + x] == 12; ++x) {}
        CHECK(x > 18 && x < 24, "the portrait sits in the mirror");
    }
    if (!amiga36) {
        CHECK(M11_GameView_HandlePointerButton(&game, 10, 10,
                  M11_DM1_MOUSE_MASK_LEFT) == M11_GAME_INPUT_RETURN_TO_MENU,
              "a click leaves the page");
        return 1;
    }
    (void)M11_GameView_HandlePointerButton(&game, 10, 10, M11_DM1_MOUSE_MASK_LEFT);
    for (i = open = 0; game.csbLossPhase != M11_CSB_LOSS_CREDITS && i < 3000; ++i) {
        if (game.csbLossPhase == M11_CSB_LOSS_END && !open++) draw("the-end");
        (void)M11_GameView_AdvanceIdleTick(&game);
    }
    CHECK(open && game.csbLossPhase == M11_CSB_LOSS_CREDITS, "THE END and the credits follow");
    draw("credits");
    CHECK(M11_GameView_HandlePointerButton(&game, 10, 10,
              M11_DM1_MOUSE_MASK_LEFT) == M11_GAME_INPUT_RETURN_TO_MENU,
          "a click leaves the credits");
    return 1;
}

int main(int argc, char **argv)
{
    const char *archive = getenv("FIRESTAFF_DM1_PANELS_ARCHIVE");
    int i, ok;
    if (argc < 2 || !archive) return 77;
    M11_GameView_Init(&game);
    if (!start(archive, argv[1])) {
        puts("SKIP: original media missing");
        return 77;
    }
    for (i = 0; game.world.party.championCount < 4 && i < 24; ++i)
        (void)M11_GameView_RecruitChampionByMirrorOrdinal(&game, i);
    if (game.inventoryPanelActive) M11_GameView_ToggleInventoryPanel(&game);
    ok = check_win(game.assetLoader.dm1Amiga36);
    M11_GameView_Shutdown(&game);
    if (ok) puts("PASS: the ending after Lord Chaos");
    return ok ? 0 : 1;
}
