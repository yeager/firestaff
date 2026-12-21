/* Exercise the public F0128 -> F0108 raster path with synthetic pixels.
 * Native PC34 C696 C1500/C1501 are centered at (-19,69)/(243,69).
 * C379 is 96x9; the left and right clipped strips use its last 29 columns. */
#include "m11_game_view.h"
#include "dm1_v1_floor_ornament_pc34_compat.h"
#include <stdio.h>
#include <string.h>

static M11_GameViewState state;
static struct DungeonDatState_Compat dungeon;
static struct DungeonMapDesc_Compat map;
static struct DungeonMapTiles_Compat tiles;
static unsigned char squares[81], bitmap[96 * 9], frame[320 * 200];

static int check_plan(void)
{
    DM1_FloorOrnamentRenderPlanPc34 p;
    int ok = 1;
    for (int side = -2; side <= 2; side += 4) {
        if (!dm1_v1_floor_ornament_outer_plan_pc34(side, 15, 96, 9, &p) ||
            p.blit.graphicIndex != 379 || p.blit.srcX != (side < 0 ? 67 : 0) ||
            p.blit.dstX != (side < 0 ? 0 : 195) || p.blit.dstY != 64 ||
            p.blit.width != 29 || p.blit.height != 9 ||
            p.flipHorizontal != (side > 0)) ok = 0;
        if (!dm1_v1_floor_ornament_outer_plan_pc34(side, 0, 40, 6, &p) ||
            p.blit.width != 1 || p.blit.dstX != (side < 0 ? 0 : 223) ||
            p.blit.dstY != 66 || p.blit.srcX != (side < 0 ? 39 : 0) ||
            p.blit.graphicIndex != 385) ok = 0;
    }
    if (dm1_v1_floor_ornament_outer_plan_pc34(1, 0, 40, 6, &p) ||
        dm1_v1_floor_ornament_outer_plan_pc34(2, 0, 0, 6, &p) ||
        dm1_v1_floor_ornament_outer_plan_pc34(2, 16, 40, 6, &p)) ok = 0;
    return ok;
}

static int check_raster(const char *label)
{
    memset(frame, 0, sizeof(frame));
    M11_GameView_Draw(&state, frame, 320, 200);
    for (int y = 0; y < 9; ++y) {
        for (int x = 0; x < 29; ++x) {
            unsigned char left = frame[(33 + 64 + y) * 320 + x];
            unsigned char right = frame[(33 + 64 + y) * 320 + 195 + x];
            /* VIDEODRV.C F8161 transfers the viewport into palette bank 1. */
            if (left != 16 + bitmap[y * 96 + 67 + x] ||
                right != 16 + bitmap[y * 96 + 95 - x]) {
                fprintf(stderr, "FAIL: %s x=%d y=%d left=%u right=%u\n",
                        label, x, y, left, right);
                return 0;
            }
        }
    }
    return 1;
}

static int check_native_floor(void)
{
    /* I34E C696 C1502..1510 and authentic C385..390 dimensions.
     * F0635 centers type 0 using (size+1)/2. D1L/R are edge anchored. */
    static const int expected[9][6] = {
        {40,6,32,67,0,385}, {26,6,99,67,0,386}, {40,6,153,67,1,385},
        {60,11,1,77,0,387}, {42,11,91,77,0,388}, {60,11,167,77,1,387},
        {25,21,0,96,0,389}, {62,23,81,94,0,390}, {25,21,199,96,1,389}
    };
    int ok = 1;
    for (int i = 0; i < 9; ++i) {
        DM1_FloorOrnamentRenderPlanPc34 p;
        int forward = 3 - i / 3, side = i % 3 - 1;
        if (!dm1_v1_floor_ornament_native_plan_pc34(forward, side, 0,
                expected[i][0], expected[i][1], 0, &p) ||
            p.blit.dstX != expected[i][2] || p.blit.dstY != expected[i][3] ||
            p.flipHorizontal != expected[i][4] ||
            p.blit.graphicIndex != expected[i][5]) {
            fprintf(stderr, "FAIL: C696 native floor view %d\n", i);
            ok = 0;
        }
    }
    {
        DM1_FloorOrnamentRenderPlanPc34 p;
        if (dm1_v1_floor_ornament_native_plan_pc34(0, 0, 0, 40, 6, 0, &p) ||
            dm1_v1_floor_ornament_native_plan_pc34(1, 0, 0, 0, 6, 0, &p) ||
            !dm1_v1_floor_ornament_native_plan_pc34(2, 0, 15, 80, 15, 1, &p) ||
            !p.flipHorizontal || p.blit.graphicIndex != 382)
            ok = 0;
    }
    return ok;
}

static int check_native_floor_raster(void)
{
    /* Public renderer, authentic dimensions and C696 positions. */
    static const struct { int mapX, mapY, graphic, width, height, x, y; } cases[] = {
        {4,4,386,26,6,99,67}, {3,5,387,60,11,1,77}
    };
    int ok = 1;
    for (unsigned int i = 0; i < sizeof(cases)/sizeof(cases[0]); ++i) {
        memset(squares, 0x20, sizeof(squares));
        squares[cases[i].mapX * 9 + cases[i].mapY] = 0x28;
        for (int y = 0; y < cases[i].height; ++y)
            for (int x = 0; x < cases[i].width; ++x)
                bitmap[y * cases[i].width + x] = (unsigned char)(1 + (x + 2*y) % 9);
        if (!M11_AssetLoader_InstallDecodedPixels(&state.assetLoader,
                cases[i].graphic, bitmap, cases[i].width, cases[i].height))
            return 0;
        memset(frame, 0, sizeof(frame));
        M11_GameView_Draw(&state, frame, 320, 200);
        for (int y = 0; y < cases[i].height; ++y) {
            for (int x = 0; x < cases[i].width; ++x) {
                unsigned char got = frame[(33 + cases[i].y + y)*320 + cases[i].x + x];
                unsigned char want = (unsigned char)(16 + bitmap[y*cases[i].width+x]);
                if (got != want) {
                    fprintf(stderr, "FAIL: native floor case %u at %d,%d got %u want %u\n",
                            i, x, y, got, want);
                    return 0;
                }
            }
        }
    }
    return ok;
}

int main(void)
{
    int ok = check_plan();
    M11_GameView_Init(&state);
    state.active = state.assetsAvailable = 1;
    state.sourceKind = M11_GAME_SOURCE_DIRECT_DUNGEON;
    strcpy(state.sourceId, "dm1");
    strcpy(state.bootAssetMd5, "fa6b1aa29e191418713bf2cda93d962e");
    state.presentationMode = M12_PRESENTATION_V1_ORIGINAL;
    state.assetLoader.initialized = 1;
    state.world.party.mapIndex = 0;
    state.world.party.mapX = 4;
    state.world.party.mapY = 7;
    state.world.party.direction = 0;
    dungeon.loaded = dungeon.tilesLoaded = 1;
    dungeon.header.mapCount = 1;
    dungeon.header.ornamentRandomSeed = 0;
    dungeon.maps = &map;
    dungeon.tiles = &tiles;
    map.width = map.height = 9;
    map.floorOrnamentCount = 1;
    map.randomFloorOrnamentCount = 15;
    tiles.squareData = squares;
    tiles.squareCount = 81;
    memset(squares, 0x20, sizeof(squares));
    squares[2 * 9 + 4] = squares[6 * 9 + 4] = 0x28;
    state.world.dungeon = &dungeon;
    state.ornamentCacheLoaded[0] = 1;
    memset(state.floorOrnamentIndices[0], 0, sizeof(state.floorOrnamentIndices[0]));
    /* A wide synthetic bitmap makes clipping and horizontal parity observable.
     * The ordinary graphic uses the same F0108 path as the native C15 overlay. */
    for (int y = 0; y < 9; ++y)
        for (int x = 0; x < 96; ++x)
            bitmap[y * 96 + x] = (unsigned char)(1 + (x + 2 * y) % 9);
    if (!M11_AssetLoader_InstallDecodedPixels(&state.assetLoader, 385, bitmap, 96, 9))
        return 1;
    ok &= check_raster("ordinary");
    /* F0172 clears the aspect then sets M558's footprint flag. In PC34
     * M552 and M558 both name word 5, so both front-door calls see it.
     * F0676 uses M552 on the left; F0677 uses M558 on the right. */
    if (!M11_AssetLoader_InstallDecodedPixels(&state.assetLoader, 379, bitmap, 96, 9))
        ok = 0;
    state.championScents.count = 2;
    state.championScents.entries[0] = (DM1_V1_NeedsScentPc34Compat){2, 4, 0, 1};
    state.championScents.entries[1] = (DM1_V1_NeedsScentPc34Compat){6, 4, 0, 1};
    state.world.magic.firstScentIndex = 0;
    state.world.magic.lastScentIndex = 2;
    squares[2 * 9 + 4] = squares[6 * 9 + 4] = 0x88;
    ok &= check_raster("door front footprints");
    squares[2 * 9 + 4] = squares[6 * 9 + 4] = 0x80;
    ok &= check_raster("door side footprints");
    ok &= check_native_floor();
    ok &= check_native_floor_raster();
    M11_AssetLoader_Shutdown(&state.assetLoader);
    if (!ok) return 1;
    puts("PASS: PC34 F0108 outer native geometry and public raster");
    return 0;
}
