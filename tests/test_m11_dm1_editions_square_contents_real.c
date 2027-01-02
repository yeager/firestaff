/* What stands and flies in a square, on the original media of every edition:
 *   test_m11_dm1_editions_square_contents_real <GRAPHICS.DAT md5>
 * DUNVIEW.C F0115 draws the creatures, spells and explosions of any square
 * in view. Atari ST and Amiga 2.x number those pictures 138
 * places lower than PC 3.4 does (DEFS.H M613, M614 and M618). The squares
 * ahead are opened in memory. With FIRESTAFF_SQUARE_DUMP=<folder> every
 * view is also written as a picture. */
#include "asset_find_by_hash.h"
#include "dm1_modern_source_admission.h"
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

/* Atari ST and Amiga 2.x. */
static int early_edition;

static int shrink(int from, int to, int at)
{
    const unsigned step = ((unsigned)(from << 10) / (unsigned)to) << 6;
    return (int)((step / 2u + 0x7fffu + (unsigned)at * step) >> 16);
}

/* DUNVIEW.C F0115 (MEDIA009) for a lone creature seen from the front: the
 * picture at the G0224 place, F0129 at 20/32 and 16/32 of its words, and the
 * changed colors. Colors 9 and 10 depend on the map. */
static int early_creature(int type, int distance)
{
    static const unsigned char native[27] = {0, 4, 6, 10, 12, 16, 19, 21, 23, 25, 29, 33, 35,
        39, 43, 47, 51, 55, 59, 63, 67, 69, 73, 77, 81, 85, 86};
    static const unsigned char set[27] = {1, 0, 0, 2, 1, 1, 0, 0, 0, 1, 0, 1, 0, 1, 0, 1, 0,
        2, 0, 0, 0, 0, 0, 0, 0, 0, 0};
    static const unsigned char clear[27] = {13, 11, 11, 4, 4, 8, 13, 4, 4, 4, 4, 4, 4, 13, 4,
        4, 4, 4, 4, 13, 4, 4, 4, 4, 4, 4, 4};
    static const unsigned char places[3][3][2] = {{{109, 111}, {111, 85}, {111, 72}},
        {{111, 119}, {111, 90}, {111, 75}}, {{111, 81}, {111, 66}, {111, 60}}};
    static const unsigned char colors[2][16] = {
        {0, 1, 2, 3, 4, 3, 6, 7, 5, 9, 10, 11, 12, 13, 14, 15},
        {0, 12, 1, 3, 4, 3, 0, 6, 3, 9, 10, 11, 0, 2, 0, 13}};
    /* GraphicInfo 0x0180: the front is mirrored two squares away. */
    const int mirrored = distance == 2 && (type == 2 || type == 4 || type == 5 ||
        type == 9 || type == 10 || type == 18 || type == 21 || type == 22 || type == 24);
    static unsigned char expected[VIEW_WIDTH * VIEW_HEIGHT];
    const M11_AssetSlot *slot = M11_AssetLoader_Load(&game.assetLoader, 584u + native[type]);
    const int scale = distance == 1 ? 32 : distance == 2 ? 20 : 16;
    int words, half, high, x, y, wrong = 0;
    CHECK(slot && slot->loaded && slot->pixels, "picture of creature %d", type);
    /* These four pictures are padded to whole blocks of 16 pixels. */
    words = type == 2 || type == 5 || type == 17 ? 24 : slot->width / 2;
    half = scale == 32 ? words : (words * scale + scale / 2) >> 5;
    high = scale == 32 ? slot->height : (slot->height * scale + scale / 2) >> 5;
    memset(expected, 255, sizeof(expected));
    for (y = 0; y < high; ++y)
        for (x = 0; x < half * 2; ++x) {
            const int px = places[set[type]][distance - 1][0] - half + 1 +
                (mirrored ? half * 2 - 1 - x : x);
            const int py = places[set[type]][distance - 1][1] - high + 1 + y;
            const int pixel = slot->pixels[shrink(slot->height, high, y) * slot->width +
                                           shrink(words * 2, half * 2, x)] & 15;
            const int seen = distance == 1 ? pixel : colors[distance - 2][pixel];
            const int hole = distance == 1 ? clear[type] : colors[distance - 2][clear[type]];
            if (seen != hole && px >= 0 && px < VIEW_WIDTH && py >= 0 && py < VIEW_HEIGHT)
                expected[py * VIEW_WIDTH + px] = (unsigned char)seen;
        }
    for (y = 0; y < VIEW_HEIGHT; ++y)
        for (x = 0; x < VIEW_WIDTH; ++x) {
            const int want = expected[y * VIEW_WIDTH + x];
            const int at = (VIEW_TOP + y) * WIDTH + x;
            if (want == 9 || want == 10) continue;
            wrong += want == 255 ? frame[at] != empty[at] : (frame[at] & 15) != want;
        }
    SHOWN(!wrong, "creature %d at distance %d: %d pixels are not the original's",
          type, distance, wrong);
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
            if (early_edition && !early_creature(type, distance)) return 0;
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
                /* On Atari ST and Amiga 2.x (G0225) the sparks beside the
                 * nearest square stay outside the view. */
                SHOWN(count > 20 || (early_edition && forward == 1 && side),
                      "explosion %d at %d,%d is missing", kinds[i], forward, side);
                /* The picture is see-through around the blast. */
                SHOWN(!forward || count < 100 * 90, "explosion %d at %d,%d covers %d pixels",
                      kinds[i], forward, side, count);
                ++shown;
            }
    printf("%d explosion views\n", shown);
    return 1;
}

/* DUNVIEW.C F0107 writes "NONE SHALL PASS" from the inscription font, which
 * is graphic 120 or 258, over a patch of the edition's own D1C wall. Modern
 * asks for the same text by wall face. */
static int wall_text(const char *archive, const char *md5)
{
    static unsigned char visible[1024];
    static uint8_t page[VIEW_WIDTH * VIEW_HEIGHT];
    static unsigned char hole[WIDTH * HEIGHT];
    unsigned key;
    int top, bottom, count, i, drawn = 0, uneven = 0, through;
    M11_GameView_Shutdown(&game);
    M11_GameView_Init(&game);
    CHECK(start(archive, md5), "start");
    game.world.party.mapIndex = game.world.partyMapIndex = MAP;
    game.world.party.mapX = 28;
    game.world.party.mapY = 27;
    game.world.party.direction = SOUTH;
    game.world.magic.magicalLightAmount = 300;
    /* The same wall with every text of the dungeon hidden. */
    for (i = 0; i < game.world.things->textStringCount; ++i) {
        CHECK(i < (int)sizeof(visible), "text count");
        visible[i] = (unsigned char)game.world.things->textStrings[i].visible;
        game.world.things->textStrings[i].visible = 0;
    }
    M11_GameView_Draw(&game, empty, WIDTH, HEIGHT);
    for (i = 0; i < game.world.things->textStringCount; ++i)
        game.world.things->textStrings[i].visible = visible[i];
    draw("text", 0, 1, 0);
    count = changed(&top, &bottom);
    CHECK(count > 200 && count < 2500 && top >= 28 && bottom <= 90,
          "wall text: %d pixels, rows %d to %d", count, top, bottom);
    /* F0107 writes the text with its wall, so it grows dark with the view. */
    game.world.magic.magicalLightAmount = 0;
    draw("text", 1, 1, 0);
    for (i = VIEW_TOP * WIDTH; i < (VIEW_TOP + VIEW_HEIGHT) * WIDTH; ++i)
        if (i % WIDTH < VIEW_WIDTH) uneven += frame[i] >> 4 != frame[VIEW_TOP * WIDTH] >> 4;
    SHOWN(!uneven && frame[VIEW_TOP * WIDTH] >> 4, "wall text in the dark: %d pixels of another"
          " light than %d", uneven, frame[VIEW_TOP * WIDTH] >> 4);
    /* F0124 opens the hole of Thieves Eye in the finished wall, text and all. */
    game.world.magic.magicalLightAmount = 300;
    game.world.lifecycle.status.thievesEyeCount = 1;
    draw("text", 2, 1, 0);
    memcpy(hole, frame, sizeof(hole));
    for (i = 0; i < game.world.things->textStringCount; ++i)
        game.world.things->textStrings[i].visible = 0;
    M11_GameView_Draw(&game, empty, WIDTH, HEIGHT);
    for (i = 0; i < game.world.things->textStringCount; ++i)
        game.world.things->textStrings[i].visible = visible[i];
    memcpy(frame, hole, sizeof(hole));
    through = changed(&top, &bottom);
    SHOWN(through < count * 3 / 4,
          "wall text with Thieves Eye: %d of %d pixels", through, count);
    printf("wall text: %d pixels, %d with Thieves Eye\n", count, through);
    game.world.lifecycle.status.thievesEyeCount = 0;
    memset(page, 255, sizeof(page));
    key = M11_GameView_DrawDm1ModernWallFace(&game, 1, 0, 0, page);
    for (i = 0; i < VIEW_WIDTH * VIEW_HEIGHT; ++i) drawn += page[i] != 255;
    CHECK(M11_GameView_Dm1ModernEdition(&game), "Modern shows this edition");
    CHECK(dm1_modern_source_admitted_pc34(md5), "the launcher offers Modern in 3D");
    CHECK(key >= DM1_MODERN_FACE_TEXT && key < DM1_MODERN_FACE_STAIRS && drawn > 200,
          "Modern wall text: key %u, %d pixels", key, drawn);
    return 1;
}

/* DUNVIEW.C F0113. The field is graphic 73 on Atari ST and Amiga 2.x and 76
 * elsewhere, where the older editions keep a ceiling. Only sparks show. */
static int teleporters(const char *archive, const char *md5)
{
    int forward, side, top, bottom, shown = 0;
    for (forward = 0; forward <= 3; ++forward)
        for (side = -1; side <= 1; ++side) {
            const struct DungeonMapDesc_Compat *map;
            int count, other = 0, i;
            if (!forward && !side) continue;
            CHECK(open_field(archive, md5), "start");
            M11_GameView_Draw(&game, empty, WIDTH, HEIGHT);
            map = &game.world.dungeon->maps[MAP];
            game.world.dungeon->tiles[MAP].squareData[(X - side) * map->height + Y + forward] =
                (unsigned char)(5 << 5 | 0x0c);
            draw("teleporter", 0, forward, side);
            count = changed(&top, &bottom);
            for (i = VIEW_TOP * WIDTH; i < (VIEW_TOP + VIEW_HEIGHT) * WIDTH; ++i)
                if (frame[i] != empty[i] && (frame[i] & 15) != 4 && (frame[i] & 15) != 14) ++other;
            SHOWN(count > 100 && !other && bottom - top > 40,
                  "teleporter at %d,%d: %d pixels, %d of another color, rows %d to %d",
                  forward, side, count, other, top, bottom);
            ++shown;
        }
    printf("%d teleporter views\n", shown);
    return 1;
}

/* DUNGEON.C F0172: the Atari ST and Amiga 2.x programs give a closed hidden
 * door on Level 5 a fountain from F0171, the later ones leave it bare. */
static int hidden_door(const char *archive, const char *md5)
{
    unsigned char *square;
    int top, bottom, count;
    M11_GameView_Shutdown(&game);
    M11_GameView_Init(&game);
    CHECK(start(archive, md5), "start");
    game.world.party.mapIndex = game.world.partyMapIndex = 4;
    game.world.party.mapX = game.world.party.mapY = 9;
    game.world.party.direction = SOUTH;
    game.world.newPartyMapIndex = -1;
    game.world.magic.magicalLightAmount = 200;
    square = &game.world.dungeon->tiles[4].squareData[
        9 * game.world.dungeon->maps[4].height + 10];
    CHECK(*square >> 5 == 6 && (*square & 0x0c) == 8, "hidden door is %02x", *square);
    draw("hidden", 0, 1, 0);
    *square &= (unsigned char)~8u;
    M11_GameView_Draw(&game, empty, WIDTH, HEIGHT);
    count = changed(&top, &bottom);
    SHOWN(early_edition ? count > 500 : count == 0, "hidden door: %d pixels", count);
    return 1;
}

/* MENU.C F0407 (MEDIA263): only the Atari ST program lets a champion climb
 * down a pit that a creature floats over. */
static int rope(const char *archive, const char *md5)
{
    const struct DungeonMapDesc_Compat *map;
    int x, y, pass;
    unsigned short *first = NULL;
    for (pass = 0; pass < 2; ++pass) {
        M11_GameView_Shutdown(&game);
        M11_GameView_Init(&game);
        CHECK(start(archive, md5), "start");
        map = &game.world.dungeon->maps[MAP];
        for (x = 0; x < map->width; ++x) {
            for (y = 1; y < map->height; ++y) {
                first = first_thing(MAP, x, y);
                if (first && *first < 0xfffe && ((*first >> 10) & 15) == 4) break;
            }
            if (y < map->height) break;
        }
        CHECK(x < map->width, "a group on level 2");
        game.world.dungeon->tiles[MAP].squareData[x * map->height + y] = 2 << 5 | 0x18;
        game.world.dungeon->tiles[MAP].squareData[x * map->height + y - 1] =
            (unsigned char)(0x20 |
                (game.world.dungeon->tiles[MAP].squareData[x * map->height + y - 1] & 0x10));
        if (!pass) *first = 0xfffe;
        game.world.party.mapIndex = game.world.partyMapIndex = MAP;
        game.world.party.mapX = x;
        game.world.party.mapY = y - 1;
        game.world.party.direction = SOUTH;
        game.world.newPartyMapIndex = -1;
        game.world.party.championCount = 1;
        game.world.party.champions[0].present = 1;
        game.world.party.champions[0].hp.current = game.world.party.champions[0].hp.maximum = 100;
        (void)M11_GameView_TriggerNonMeleeActionByIndex(&game, 0, 10 /* CLIMB DOWN */);
        SHOWN((game.world.party.mapY != y - 1 || game.world.party.mapIndex != MAP) ==
                  (!pass || game.assetLoader.atariStDm1),
              "rope over a pit %s: level %d (%d,%d)",
              pass ? "under a creature" : "without a creature",
              game.world.party.mapIndex + 1, game.world.party.mapX, game.world.party.mapY);
    }
    return 1;
}

/* DUNVIEW.C F0115 gives a small thing on the floor more room than its picture
 * for the click: seven rows above its middle, in every edition. */
static int small_thing(const char *archive, const char *md5)
{
    static const int above[3] = {0, 3, 9};
    int i, pass, x, y, left = VIEW_WIDTH, right = -1, top, bottom;
    for (pass = 0; pass < 3; ++pass) {
        struct DungeonThings_Compat *things;
        const unsigned short coin = (unsigned short)(10 << 10 | 3 << 14);
        CHECK(open_field(archive, md5), "start");
        things = game.world.things;
        things->junks[0].type = 6; /* COPPER COIN */
        things->junks[0].next = 0xfffe;
        things->rawThingData[10][0] = 0xfe;
        things->rawThingData[10][1] = 0xff;
        things->rawThingData[10][2] = 6;
        M11_GameView_Draw(&game, empty, WIDTH, HEIGHT);
        CHECK(F0514_DUNGEON_LinkThingToList_Compat(game.world.dungeon, things, coin,
                  0xfffe, MAP, X, Y), "put a coin at the party's feet");
        draw("coin", pass, 0, 0);
        CHECK(changed(&top, &bottom) > 4 && bottom - top < 10, "coin rows %d to %d", top, bottom);
        for (y = top; y <= bottom; ++y)
            for (x = 0; x < VIEW_WIDTH; ++x)
                if (frame[(VIEW_TOP + y) * WIDTH + x] != empty[(VIEW_TOP + y) * WIDTH + x]) {
                    if (x < left) left = x;
                    if (x > right) right = x;
                }
        game.world.party.championCount = 1;
        game.world.party.activeChampionIndex = 0;
        game.world.party.champions[0].present = 1;
        game.world.party.champions[0].hp.current = game.world.party.champions[0].hp.maximum = 100;
        (void)M11_GameView_HandlePointerButton(&game, (left + right) / 2,
            VIEW_TOP + top - above[pass], M11_DM1_MOUSE_MASK_LEFT);
        for (i = 0; i < 4; ++i) (void)M11_GameView_PollDm1SourceCommands(&game);
        SHOWN((DM1_V1_M11Runtime_GetLeaderHandThingPc34Compat(&game) != 0xffff) == (pass < 2),
              "click %d rows above a coin in rows %d to %d: hand %04x", above[pass], top, bottom,
              DM1_V1_M11Runtime_GetLeaderHandThingPc34Compat(&game));
    }
    return 1;
}

/* CHAMPION.C F0319: a champion dies with the action menu open. PC 3.4 and
 * Amiga 3.6 close it. The earlier editions leave it until it is clicked. In
 * both the others can act afterwards. */
static int dead_champion_menu(const char *archive, const char *md5)
{
    struct PartyState_Compat *party = &game.world.party;
    unsigned char actions[3];
    int i, defense;
    CHECK(open_field(archive, md5), "start");
    party->championCount = 2;
    party->activeChampionIndex = 0;
    for (i = 0; i < 2; ++i) {
        party->champions[i].present = 1;
        party->champions[i].cell = (unsigned char)i;
        party->champions[i].hp.current = party->champions[i].hp.maximum = 100;
        party->champions[i].stamina.current = party->champions[i].stamina.maximum = 500;
    }
    CHECK(M11_GameView_SetActingChampion(&game, 1), "open the menu");
    CHECK(M11_GameView_GetActingActionIndices(&game, actions), "the menu has actions");
    party->champions[1].hp.current = 0;
    for (i = 0; i < 3; ++i) (void)M11_GameView_AdvanceIdleTick(&game);
    defense = party->champions[1].actionDefense;
    CHECK(M11_GameView_GetActingActionIndices(&game, actions) == early_edition,
          "the menu of a dead champion");
    if (early_edition) {
        CHECK(!M11_GameView_TriggerActionRow(&game, 0), "a dead champion does not act");
        /* PUNCH, KICK and WAR CRY all change the defense (G0495). */
        CHECK(party->champions[1].actionIndex == actions[0] &&
              party->champions[1].actionDefense != defense,
              "F0391 notes action %d: %d, defense %d to %d", actions[0],
              party->champions[1].actionIndex, defense, party->champions[1].actionDefense);
    }
    CHECK(!M11_GameView_GetActingChampionOrdinal(&game), "the menu closes");
    for (i = 0; i < 3; ++i) (void)M11_GameView_AdvanceIdleTick(&game);
    (void)M11_GameView_HandlePointerButton(&game, 243, 100, M11_DM1_MOUSE_MASK_LEFT);
    for (i = 0; i < 4; ++i) (void)M11_GameView_PollDm1SourceCommands(&game);
    CHECK(M11_GameView_GetActingChampionOrdinal(&game) == 1, "the other champion can act");
    /* PANEL.C F0355 opens no page for the dead. The right button opens the
     * page in every edition. Atari ST 1.x has no left click on the bars. */
    M11_GameView_ClearActingChampion(&game);
    (void)M11_GameView_HandlePointerButton(&game, 116, 20, M11_DM1_MOUSE_MASK_RIGHT);
    for (i = 0; i < 4; ++i) (void)M11_GameView_PollDm1SourceCommands(&game);
    CHECK(!M11_GameView_IsInventoryPanelActive(&game), "the page of a dead champion");
    (void)M11_GameView_HandlePointerButton(&game, 47, 20, M11_DM1_MOUSE_MASK_RIGHT);
    for (i = 0; i < 4; ++i) (void)M11_GameView_PollDm1SourceCommands(&game);
    CHECK(M11_GameView_IsInventoryPanelActive(&game), "the page of a living champion");
    return 1;
}

/* The doors behind the party at the start hide the painted knight on the wall
 * behind them. Both are black in places, where Modern took them for one. */
static int closed_door_hides_picture(const char *archive, const char *md5)
{
    static uint8_t art[224 * 136 * 4];
    unsigned char *square;
    int seen[2] = {0, 0}, closed, x, y;
    unsigned int count;
    if (!start(archive, md5)) return 0;
    game.presentationMode = M12_PRESENTATION_V22_MODERN;
    game.world.party.mapIndex = 0;
    game.world.party.mapX = 1;
    game.world.party.mapY = 3;
    game.world.party.direction = 0;
    square = &game.world.dungeon->tiles[0].squareData[
        1 * game.world.dungeon->maps[0].height + 2];
    CHECK(*square >> 5 == 4, "a door behind the start");
    for (closed = 0; closed < 2; ++closed) {
        *square = (unsigned char)((*square & 0xf8) | (closed ? 4 : 0));
        M11_GameView_Draw(&game, frame, WIDTH, HEIGHT);
        if (!M11_GameView_CopyDm1ModernWallOrnamentsRgba(
                &game, art, sizeof(art), &count)) memset(art, 0, sizeof(art));
        for (y = 20; y < 95; ++y) for (x = 70; x < 154; ++x)
            seen[closed] += art[(y * 224 + x) * 4 + 3] != 0;
    }
    CHECK(seen[0] > 3000 && !seen[1],
          "the picture shows %d pixels through an open and %d through a closed door",
          seen[0], seen[1]);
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
    early_edition = game.assetLoader.atariStDm1 ||
        (game.assetLoader.legacyDm1 && game.assetLoader.legacyBigEndian);
    ok = wall_text(archive, argv[1]) && small_thing(archive, argv[1]) && teleporters(archive, argv[1]) &&
         spells(archive, argv[1]) && explosions(archive, argv[1]) && creatures() &&
         hidden_door(archive, argv[1]) &&
         closed_door_hides_picture(archive, argv[1]) && rope(archive, argv[1]) &&
         dead_champion_menu(archive, argv[1]) && !missing;
    M11_GameView_Shutdown(&game);
    if (ok) puts("PASS");
    return !ok;
}
