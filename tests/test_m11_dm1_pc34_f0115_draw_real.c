/* Original PC34 English media: what F0115 paints on a square.
 *
 * The test carves an open room around an original door on a copy of the
 * loaded map and puts one group or missile in it. DUNVIEW.C F0115 has no
 * visibility test: a square behind a closed door is painted first and the
 * door panel after it, so a creature shows through the holes of a grille.
 * Every member stands at the point of its own cell, and an image that
 * crosses the edge of the view is cut, not dropped. */
#include "asset_find_by_hash.h"
#include "dm1_v1_viewport_3d_pc34_compat.h"
#include "m11_game_view.h"
#include "memory_dungeon_dat_pc34_compat.h"
#include "memory_projectile_pc34_compat.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define GRAPHICS_MD5 "fa6b1aa29e191418713bf2cda93d962e"
#define VIEW_Y 33
#define MUMMY 10

typedef unsigned char Frame[320 * 200];
static M11_GameViewState game;
static Frame shown;
static int failures;
static int doorX, doorY, doorMap;
static unsigned short doorThing;
static int groupIndex;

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

static unsigned char *square(int x, int y)
{
    return &game.world.dungeon->tiles[doorMap].squareData[
        x * game.world.dungeon->maps[doorMap].height + y];
}

static void set_next(unsigned short thing, unsigned short next)
{
    static const int bytes[16] = {4, 6, 4, 8, 16};
    unsigned char *raw = game.world.things->rawThingData[THING_GET_TYPE(thing)] +
        THING_GET_INDEX(thing) * bytes[THING_GET_TYPE(thing)];
    raw[0] = (unsigned char)next;
    raw[1] = (unsigned char)(next >> 8);
}

/* The party looks north at the door from `distance` squares away, with the
 * door `side` squares to the right of its line. */
static void stand(int distance, int side)
{
    game.world.party.mapIndex = doorMap;
    game.world.partyMapIndex = doorMap;
    game.world.party.mapX = doorX - side;
    game.world.party.mapY = doorY + distance;
    game.world.party.direction = 0;
    game.world.magic.magicalLightAmount = 250;
}

static void door_state(int state, int vertical, int type)
{
    struct DungeonDoor_Compat *door =
        &game.world.things->doors[THING_GET_INDEX(doorThing)];
    door->vertical = (unsigned char)vertical;
    door->type = (unsigned char)type;
    door->ornamentOrdinal = 0;
    door->button = 0;
    *square(doorX, doorY) = (unsigned char)((DUNGEON_ELEMENT_DOOR << 5) | 0x18 | state);
}

/* Cells are given as seen by the party, which looks north. */
static void group_on_door(int present, int type, int count, unsigned cells)
{
    struct DungeonGroup_Compat *group = &game.world.things->groups[groupIndex];
    const unsigned short thing =
        (unsigned short)((THING_TYPE_GROUP << 10) | groupIndex);
    group->creatureType = (unsigned char)type;
    group->count = (unsigned char)count;
    group->cells = (unsigned char)cells;
    group->direction = 2;
    group->next = THING_ENDOFLIST;
    set_next(thing, THING_ENDOFLIST);
    set_next(doorThing, present ? thing : THING_ENDOFLIST);
}

static void draw(Frame frame)
{
    memset(shown, 0, sizeof(shown));
    M11_GameView_Draw(&game, shown, 320, 200);
    memcpy(frame, shown, sizeof(shown));
}

static int differing(const Frame a, const Frame b, int left, int right)
{
    int count = 0, x, y;
    for (y = VIEW_Y; y < VIEW_Y + 136; ++y)
        for (x = left; x < right; ++x)
            count += a[y * 320 + x] != b[y * 320 + x];
    return count;
}

static int creature(unsigned ordinal, M11_Dm1CreatureHostPresentationReceipt *out)
{
    static unsigned char rgba[224 * 136 * 4];
    unsigned w, h;
    memset(out, 0, sizeof(*out));
    return M11_GameView_CopyDm1CreatureDrawProjectedRgba(
        &game, ordinal, out, rgba, sizeof(rgba), &w, &h) && out->valid;
}

static int find_room(void)
{
    const struct DungeonDatState_Compat *dungeon = game.world.dungeon;
    int map, x, y;
    for (map = 1; map < dungeon->header.mapCount; ++map)
        for (x = 5; x + 5 < dungeon->maps[map].width; ++x)
            for (y = 5; y + 6 < dungeon->maps[map].height; ++y) {
                const unsigned char tile = dungeon->tiles[map].squareData[
                    x * dungeon->maps[map].height + y];
                if ((tile >> 5) != DUNGEON_ELEMENT_DOOR || !(tile & 8)) continue;
                doorMap = map;
                doorX = x;
                doorY = y;
                doorThing = F0511_DUNGEON_GetSquareFirstThing_Compat(
                    dungeon, game.world.things, map, x, y);
                if (THING_GET_TYPE(doorThing) == THING_TYPE_DOOR) return 1;
            }
    return 0;
}

int main(void)
{
    static Frame openEmpty, openGroup, closedEmpty, closedGroup, a, b;
    const char *archive = getenv("FIRESTAFF_DM1_PC34_ARCHIVE");
    int x, y, type, throughHoles = 0, hiddenRight = 1;
    M11_Dm1CreatureHostPresentationReceipt first, second;

    if (!archive || !archive[0]) {
        puts("SKIP: FIRESTAFF_DM1_PC34_ARCHIVE is not set");
        return 77;
    }
    if (!boot(archive)) {
        puts("SKIP: original PC34 archive is not available");
        return 77;
    }
    if (!find_room() || game.world.things->groupCount < 1) {
        fputs("FAIL no original door with room around it\n", stderr);
        return 1;
    }
    /* A group that is not on this map: only its GROUP record is used. */
    groupIndex = game.world.things->groupCount - 1;
    game.world.creatureAICount = 0;
    for (x = doorX - 4; x <= doorX + 4; ++x)
        for (y = doorY - 4; y <= doorY + 5; ++y)
            if (x != doorX || y != doorY) {
                /* The thing bit counts squares, so it has to stay. */
                const int list = (*square(x, y) & 0x10) ?
                    F0510_DUNGEON_GetSquareFirstThingIndex_Compat(
                        game.world.dungeon, doorMap, x, y) : -1;
                if (list >= 0)
                    game.world.things->squareFirstThings[list] = THING_ENDOFLIST;
                *square(x, y) = (unsigned char)((DUNGEON_ELEMENT_CORRIDOR << 5) |
                                                (*square(x, y) & 0x10));
            }

    /* 1. A closed door in the centre lane. Members in the far cells. */
    for (type = 0; type < 2; ++type) {
        int i;
        stand(1, 0);
        door_state(0, 1, type);
        group_on_door(0, MUMMY, 1, 0x4);
        draw(openEmpty);
        group_on_door(1, MUMMY, 1, 0x4);
        draw(openGroup);
        expect(differing(openEmpty, openGroup, 0, 224) > 500,
               "a group behind an open door is drawn");
        door_state(4, 1, type);
        draw(closedGroup);
        group_on_door(0, MUMMY, 1, 0x4);
        draw(closedEmpty);
        expect(differing(openEmpty, closedEmpty, 0, 224) > 1000,
               "the closed door is drawn");
        expect(differing(closedEmpty, closedGroup, 0, 224) <
               differing(openEmpty, openGroup, 0, 224) / 2 + 200,
               "the closed door hides most of the creature");
        throughHoles += differing(closedEmpty, closedGroup, 0, 224) > 50;
        for (i = VIEW_Y * 320; i < (VIEW_Y + 136) * 320; ++i)
            if (i % 320 < 224 && closedGroup[i] != closedEmpty[i] &&
                closedGroup[i] != openGroup[i]) hiddenRight = 0;
    }
    expect(throughHoles > 0, "a creature shows through a closed grille");
    expect(hiddenRight, "the door panel is painted over the creature");

    /* 2. Each member stands on its own cell: GRAPHICS.DAT item 696 zones
     * 3243 (76,119) and 3242 (148,119). Member 0 is on the right. */
    stand(1, 0);
    door_state(0, 1, 0);
    group_on_door(1, MUMMY, 1, 2u | 3u << 2);
    draw(a);
    expect(M11_GameView_GetDm1CreatureDrawCount() == 2, "both members are drawn");
    expect(creature(0, &first) && creature(1, &second), "both members have a receipt");
    expect(first.creatureOrdinal == 1 && second.creatureOrdinal == 0,
           "the front left cell is drawn before the front right one");
    expect(first.destinationX + (first.assetWidth + 1) / 2 == 76 &&
           first.destinationY + first.destinationH == VIEW_Y + 120,
           "member 1 stands on the front left cell");
    expect(second.destinationX + (second.assetWidth + 1) / 2 == 148 &&
           second.destinationY + second.destinationH == VIEW_Y + 120,
           "member 0 stands on the front right cell");

    /* 3. One square to the side the near member is cut by the view edge. */
    stand(1, -1);
    group_on_door(1, MUMMY, 0, 1);
    draw(b);
    expect(creature(0, &first), "a creature beside the view is drawn");
    expect(first.destinationX == 0 && first.destinationW > 0 &&
           first.destinationW < first.assetWidth &&
           first.destinationW - (first.assetWidth / 2) == 18,
           "the left edge cuts the image at its own position");
    stand(1, 1);
    group_on_door(1, MUMMY, 0, 0);
    draw(b);
    expect(creature(0, &first), "a creature on the right is drawn");
    expect(first.destinationX + first.destinationW == 224 &&
           first.destinationW < first.assetWidth &&
           first.destinationX + (first.assetWidth + 1) / 2 == 207,
           "the right edge cuts the image at its own position");

    /* 4. A destroyed door still has its frame and broken panel. */
    group_on_door(0, MUMMY, 0, 0);
    stand(2, 1);
    door_state(0, 1, 0);
    draw(a);
    door_state(5, 1, 0);
    draw(b);
    expect(differing(a, b, 0, 224) > 50, "a destroyed side door is drawn");

    /* 5. A real fireball shows in the centre and in both side lanes. Its
     * owner record and event stay in place while the party looks at it
     * from other squares. */
    M11_GameView_Shutdown(&game);
    if (!boot(archive)) {
        fputs("FAIL the second start\n", stderr);
        return 1;
    }
    stand(1, 0);
    y = 0;
    for (x = 0; x < 24 && !game.world.party.championCount; ++x)
        (void)M11_GameView_RecruitChampionByMirrorOrdinal(&game, x);
    game.world.party.champions[0].mana.current = 500;
    game.world.party.champions[0].mana.maximum = 500;
    for (x = 0; x < LIFECYCLE_SKILL_COUNT; ++x)
        game.world.lifecycle.champions[0].skills20[x].experience = 500000;
    game.dm1SpellCasting.magicCasterIndex = 0;
    (void)M11_GameView_OpenSpellPanel(&game);
    (void)M11_GameView_EnterRune(&game, 0); /* Lo */
    (void)M11_GameView_EnterRune(&game, 3); /* Ful */
    (void)M11_GameView_EnterRune(&game, 3); /* Ir */
    (void)M11_GameView_CastSpell(&game);
    for (x = 0; x < PROJECTILE_LIST_CAPACITY; ++x)
        if (game.world.projectiles.entries[x].reserved3) break;
    expect(x < PROJECTILE_LIST_CAPACITY, "the fireball is cast");
    if (x < PROJECTILE_LIST_CAPACITY) {
        struct ProjectileInstance_Compat *shot = &game.world.projectiles.entries[x];
        int distance, side, direction;
        /* Only the squares are opened: lists and events stay whole. */
        for (distance = -4; distance <= 4; ++distance)
            for (side = -4; side <= 4; ++side) {
                unsigned char *tile = square(shot->mapX + distance, shot->mapY + side);
                *tile = (unsigned char)((DUNGEON_ELEMENT_CORRIDOR << 5) | (*tile & 0x10));
            }
        for (direction = 0; direction < 4; ++direction)
            for (distance = 1; distance <= 3; ++distance)
                for (side = -1; side <= 1; ++side) {
                    static const int dx[4] = {0, 1, 0, -1}, dy[4] = {-1, 0, 1, 0};
                    const int right = (direction + 1) & 3;
                    const int cell = (shot->cell - direction) & 3;
                    int row, zx, zy;
                    char what[80];
                    /* F0115:5672-5676 and zones beyond the view. */
                    if (distance == 3 && cell < 2) continue;
                    row = dm1_viewport_3d_f0115_c2500_c2900_row(distance, side);
                    if (!dm1_viewport_3d_c2900_projectile_raw_zone_point(
                            row, cell, &zx, &zy) || zx < 2 || zx > 222) continue;
                    game.world.party.direction = direction;
                    game.world.party.mapX = shot->mapX - distance * dx[direction] -
                        side * dx[right];
                    game.world.party.mapY = shot->mapY - distance * dy[direction] -
                        side * dy[right];
                    draw(b);
                    shot->reserved3 = 0;
                    draw(a);
                    shot->reserved3 = 1;
                    snprintf(what, sizeof(what),
                             "a fireball at distance %d, lane %d, cell %d",
                             distance, side, cell);
                    expect(differing(a, b, 0, 224) > 5, what);
                    ++y;
                }
        expect(y > 12, "enough squares show the fireball");
    }

    M11_GameView_Shutdown(&game);
    if (failures) return 1;
    puts("PASS: DM1 PC 3.4 F0115 squares drawn in source order");
    return 0;
}
