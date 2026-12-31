/* What stands and flies in a square, on the original media of every edition:
 *   test_m11_dm1_editions_square_contents_real <GRAPHICS.DAT md5>
 * DUNVIEW.C F0115 draws the creatures, spells and explosions of any square
 * in view. Atari ST and Amiga 2.x number those pictures 138
 * places lower than PC 3.4 does (DEFS.H M613, M614 and M618). The squares
 * ahead are opened in memory. With FIRESTAFF_SQUARE_DUMP=<folder> every
 * view is also written as a picture. */
#include "asset_find_by_hash.h"
#include "m11_game_view.h"
#include "memory_projectile_pc34_compat.h"
#include "memory_tick_orchestrator_pc34_compat.h"
#include "render_sdl_m11.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

enum { WIDTH = 320, HEIGHT = 200, VIEW_WIDTH = 224, VIEW_TOP = 33, VIEW_HEIGHT = 136,
       MAP = 1, X = 12, Y = 28, SOUTH = 2 };

static M11_GameViewState game;
static unsigned char frame[WIDTH * HEIGHT], empty[WIDTH * HEIGHT];

static int missing;
#define SHOWN(condition, ...) do { if (!(condition)) { ++missing; \
    fprintf(stderr, "FAIL line %d: ", __LINE__); fprintf(stderr, __VA_ARGS__); \
    fputc('\n', stderr); } } while (0)
#define CHECK(condition, ...) do { if (!(condition)) { \
    fprintf(stderr, "FAIL line %d: ", __LINE__); fprintf(stderr, __VA_ARGS__); \
    fputc('\n', stderr); return 0; } } while (0)

static int start(const char *archive, const char *md5)
{
    static char graphics[ASSET_PATH_MAX];
    M11_GameLaunchSpec spec;
    if (!asset_find_by_md5(archive, md5, graphics, (int)sizeof(graphics), 8)) return 0;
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

/* The pixels of the view that differ from the empty squares. */
static int changed(int *top, int *bottom)
{
    int x, y, count = 0;
    *top = VIEW_HEIGHT;
    *bottom = -1;
    for (y = 0; y < VIEW_HEIGHT; ++y)
        for (x = 0; x < VIEW_WIDTH; ++x) {
            const int at = (VIEW_TOP + y) * WIDTH + x;
            if (frame[at] == empty[at]) continue;
            ++count;
            if (y < *top) *top = y;
            *bottom = y;
        }
    return count;
}

static void draw(const char *name, int number, int forward, int side)
{
    const char *folder = getenv("FIRESTAFF_SQUARE_DUMP");
    uint8_t rgb[256][3];
    char path[1024];
    FILE *file;
    int i;
    M11_GameView_Draw(&game, frame, WIDTH, HEIGHT);
    if (!folder || !M11_Render_CopyIndexedPaletteRgb8(rgb)) return;
    snprintf(path, sizeof(path), "%s/%s_%02d_%d_%d.ppm", folder, name, number, forward, side + 1);
    file = fopen(path, "wb");
    if (!file) return;
    fprintf(file, "P6 %d %d 255\n", WIDTH, HEIGHT);
    for (i = 0; i < WIDTH * HEIGHT; ++i) fwrite(rgb[frame[i]], 1, 3, file);
    fclose(file);
}

/* A fresh game: party on (X, Y) facing south in an empty open field. */
static int open_field(const char *archive, const char *md5)
{
    const struct DungeonMapDesc_Compat *map;
    int forward, side;
    M11_GameView_Shutdown(&game);
    M11_GameView_Init(&game);
    if (!start(archive, md5)) return 0;
    map = &game.world.dungeon->maps[MAP];
    game.world.party.mapIndex = game.world.partyMapIndex = MAP;
    game.world.party.mapX = X;
    game.world.party.mapY = Y;
    game.world.party.direction = SOUTH;
    game.world.creatureAICount = 0;
    game.world.magic.magicalLightAmount = 300;
    for (forward = 0; forward <= 4; ++forward)
        for (side = -2; side <= 2; ++side)
            if (X - side < map->width && Y + forward < map->height) {
                unsigned short *first = first_thing(MAP, X - side, Y + forward);
                unsigned char *square = &game.world.dungeon->tiles[MAP].squareData[
                    (X - side) * map->height + Y + forward];
                if (first) *first = 0xfffe;
                *square = (unsigned char)(0x20 | (*square & 0x10));
            }
    return 1;
}

static int creatures(void)
{
    struct DungeonThings_Compat *things = game.world.things;
    const struct DungeonMapDesc_Compat *map = &game.world.dungeon->maps[MAP];
    int homeX = -1, homeY = -1, x, y, type, distance, top, bottom, shown = 0;
    unsigned short group = 0xfffe;
    /* Any square of this map that already heads a chain with a group. */
    for (x = 0; x < map->width && homeX < 0; ++x)
        for (y = 4; y < map->height && homeX < 0; ++y) {
            unsigned short *first = first_thing(MAP, x, y);
            if (first && *first != 0xfffe && *first != 0xffff &&
                ((*first >> 10) & 15) == 4) {
                homeX = x; homeY = y; group = *first;
            }
        }
    CHECK(homeX >= 0, "a group on level 2");
    CHECK((group & 1023) < things->groupCount, "its record");
    for (distance = 1; distance <= 3; ++distance) {
        int near;
        for (near = 0; near <= 4; ++near) {
            int side;
            for (side = -1; side <= 1; ++side) {
                const int column = homeX - side;
                if (column < 0 || column >= map->width || homeY - distance + near >= map->height)
                    continue;
                if (column != homeX || homeY - distance + near != homeY) {
                    unsigned short *first = first_thing(MAP, column, homeY - distance + near);
                    if (first) *first = 0xfffe;
                }
                y = column * map->height + homeY - distance + near;
                game.world.dungeon->tiles[MAP].squareData[y] = (unsigned char)
                    (0x20 | (game.world.dungeon->tiles[MAP].squareData[y] & 0x10));
            }
        }
        game.world.party.mapIndex = game.world.partyMapIndex = MAP;
        game.world.party.mapX = homeX;
        game.world.party.mapY = homeY - distance;
        game.world.party.direction = SOUTH;
        game.world.creatureAICount = 0;
        game.world.magic.magicalLightAmount = 300;
        *first_thing(MAP, homeX, homeY) = 0xfffe;
        M11_GameView_Draw(&game, empty, WIDTH, HEIGHT);
        *first_thing(MAP, homeX, homeY) = group;
        for (type = 0; type < 27; ++type) {
            int count;
            things->groups[group & 1023].creatureType = (unsigned char)type;
            things->groups[group & 1023].cells = 0xff;
            things->groups[group & 1023].count = 0;
            things->groups[group & 1023].direction = 0;
            things->groups[group & 1023].next = 0xfffe;
            things->rawThingData[4][(group & 1023) * 16] = 0xfe;
            things->rawThingData[4][(group & 1023) * 16 + 1] = 0xff;
            things->rawThingData[4][(group & 1023) * 16 + 4] = (unsigned char)type;
            things->rawThingData[4][(group & 1023) * 16 + 5] = 0xff;
            draw("creature", type, distance, 0);
            count = changed(&top, &bottom);
            /* The Materializer and the Ghost are the thinnest. */
            SHOWN(count > 20, "creature %d at distance %d: %d pixels", type, distance, count);
            SHOWN(top > 0 && bottom < VIEW_HEIGHT - 1, "creature %d at distance %d: rows %d to %d",
                  type, distance, top, bottom);
            ++shown;
        }
    }
    printf("%d creature views\n", shown);
    return 1;
}

static int spells(const char *archive, const char *md5)
{
    static const int kinds[] = {0x80, 0x81, 0x82, 0x83, 0x84, 0x86, 0x87};
    int i, forward, side, top, bottom, shown = 0;
    for (i = 0; i < 7; ++i)
        for (forward = 0; forward <= 3; ++forward)
            for (side = -1; side <= 1; ++side) {
                struct ProjectileCreateInput_Compat in;
                int slot = -1;
                if (forward < 2 && side) continue;
                CHECK(open_field(archive, md5), "start");
                M11_GameView_Draw(&game, empty, WIDTH, HEIGHT);
                memset(&in, 0, sizeof(in));
                in.category = PROJECTILE_CATEGORY_MAGICAL;
                in.subtype = kinds[i];
                in.ownerKind = PROJECTILE_OWNER_CHAMPION;
                in.mapIndex = MAP;
                in.mapX = X - side;
                in.mapY = Y + forward;
                /* The visible half of the nearest and the farthest square. */
                in.cell = forward == 3 ? 0 : 2;
                in.direction = SOUTH;
                in.kineticEnergy = 200;
                in.attack = 100;
                in.stepEnergy = 5;
                in.associatedThing = (unsigned short)(0xff00 | kinds[i]);
                CHECK(F0212_ORCH_CreateSourceProjectile_Compat(&game.world, &in, &slot) &&
                      slot >= 0, "launch %x", kinds[i]);
                draw("spell", kinds[i] & 15, forward, side);
                SHOWN(changed(&top, &bottom) > 0, "spell %x at %d,%d is missing",
                      kinds[i], forward, side);
                ++shown;
            }
    printf("%d spell views\n", shown);
    return 1;
}

static int explosions(const char *archive, const char *md5)
{
    static const int kinds[] = {0, 1, 2, 3, 4, 6, 7, 40};
    int i, forward, side, top, bottom, shown = 0;
    for (i = 0; i < 8; ++i)
        for (forward = 0; forward <= 3; ++forward)
            for (side = -1; side <= 1; ++side) {
                struct ExplosionCreateInput_Compat in;
                int count;
                if (!forward && side) continue;
                CHECK(open_field(archive, md5), "start");
                M11_GameView_Draw(&game, empty, WIDTH, HEIGHT);
                memset(&in, 0, sizeof(in));
                in.explosionType = kinds[i];
                in.mapIndex = MAP;
                in.mapX = X - side;
                in.mapY = Y + forward;
                in.cell = EXPLOSION_CELL_CENTERED;
                in.centered = 1;
                in.currentTick = (int)game.world.gameTick;
                in.attack = 150;
                CHECK(F0887_ORCH_CreateSourceExplosion_Compat(&game.world, &in, 0),
                      "explosion %d", kinds[i]);
                draw("explosion", kinds[i], forward, side);
                count = changed(&top, &bottom);
                SHOWN(count > 20, "explosion %d at %d,%d is missing", kinds[i], forward, side);
                /* The picture is see-through around the blast. */
                SHOWN(!forward || count < 100 * 90, "explosion %d at %d,%d covers %d pixels",
                      kinds[i], forward, side, count);
                ++shown;
            }
    printf("%d explosion views\n", shown);
    return 1;
}

int main(int argc, char **argv)
{
    const char *archive = getenv("FIRESTAFF_DM1_PANELS_ARCHIVE");
    FILE *file = archive && *archive ? fopen(archive, "rb") : NULL;
    int ok;
    if (!file) { puts("SKIP original archive missing"); return 77; }
    fclose(file);
    if (argc < 2) return 2;
    M11_GameView_Init(&game);
    if (!start(archive, argv[1])) { fprintf(stderr, "FAIL start\n"); return 1; }
    ok = spells(archive, argv[1]) && explosions(archive, argv[1]) && creatures() && !missing;
    M11_GameView_Shutdown(&game);
    if (ok) puts("PASS");
    return !ok;
}
