/* Changing marching places on original DM1 media (COMMAND.C C125..C128 ->
 * F0070): press an icon to lift it, press a position to place it. Atari ST
 * and Amiga 2.x drop it untouched when the pointer leaves the icons
 * (BASE.C F0071); Amiga 3.6 puts it back through F0703. */
#include "m11_game_view.h"
#include "asset_find_by_hash.h"
#include "asset_status_m12.h"
#include "memory_champion_state_pc34_compat.h"
#include "memory_dungeon_dat_pc34_compat.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>

static unsigned char frame[320 * 200];
#define REQUIRE(c, m) do { if (!(c)) { fprintf(stderr, "FAIL %s (line %d)\n", m, __LINE__); goto done; } } while (0)

static int start(M11_GameViewState *s, const char *archive, const char *md5)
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
    return M11_GameView_Start(s, &spec);
}

static void press(M11_GameViewState *s, int x, int y)
{
    M11_GameView_Draw(s, frame, 320, 200);
    (void)M11_GameView_HandlePointerMove(s, x, y);
    (void)M11_GameView_HandlePointerButton(s, x, y, M11_DM1_MOUSE_MASK_LEFT);
    (void)M11_GameView_HandlePointerButtonRelease(s, x, y, M11_DM1_MOUSE_MASK_LEFT);
}

/* Stand in front of the first unused mirror and resurrect its champion. */
static int recruit(M11_GameViewState *s)
{
    static const int dx[4] = {0, 1, 0, -1}, dy[4] = {-1, 0, 1, 0};
    const struct DungeonDatState_Compat *d = s->world.dungeon;
    int before = s->world.party.championCount;
    for (int x = 0; x < d->maps[0].width; ++x)
        for (int y = 0; y < d->maps[0].height; ++y) {
            unsigned short t = F0511_DUNGEON_GetSquareFirstThing_Compat(d, s->world.things, 0, x, y);
            for (int g = 0; g < 64 && t != THING_NONE && t != THING_ENDOFLIST; ++g) {
                if (THING_GET_TYPE(t) == THING_TYPE_SENSOR &&
                    s->world.things->sensors[THING_GET_INDEX(t)].sensorType == 127) {
                    int c = THING_GET_CELL(t);
                    s->world.party.mapIndex = s->world.partyMapIndex = s->world.newPartyMapIndex = 0;
                    s->world.party.mapX = x + dx[c];
                    s->world.party.mapY = y + dy[c];
                    s->world.party.direction = (c + 2) & 3;
                    press(s, 112, 83);
                    press(s, 130, 115);
                    if (s->world.party.championCount > before) return 1;
                }
                t = F0512_DUNGEON_GetThingNext_Compat(s->world.things, t);
            }
        }
    return 0;
}

static int place(const M11_GameViewState *s, int champion)
{
    return (s->world.party.champions[champion].cell + 4 - s->world.party.direction) & 3;
}

static int count(int icon)
{
    static const int xs[4] = {281, 301, 301, 281}, ys[4] = {0, 0, 15, 15};
    int n = 0;
    for (int y = 0; y < 14; ++y)
        for (int x = 0; x < 19; ++x) n += frame[(ys[icon] + y) * 320 + xs[icon] + x] != 0;
    return n;
}

static int ink(M11_GameViewState *s, int icon)
{
    M11_GameView_Draw(s, frame, 320, 200);
    return count(icon);
}

int main(int argc, char **argv)
{
    struct stat st;
    M11_GameViewState s;
    int result = 1, turned;
    if (argc < 4 || stat(argv[1], &st)) { puts("SKIP original archive missing"); return 77; }
    M11_GameView_Init(&s);
    REQUIRE(start(&s, argv[1], argv[2]), "original edition starts");
    REQUIRE(recruit(&s) && recruit(&s) && s.world.party.championCount == 2, "two champions join by the mirrors");
    /* The two mirrors face different ways: give the party one fixed pose. */
    s.world.party.direction = 0;
    for (int i = 0; i < 2; ++i) {
        s.world.party.champions[i].cell = (unsigned char)i;
        s.world.party.champions[i].direction = 0;
    }
    REQUIRE(place(&s, 0) == 0 && place(&s, 1) == 1, "the party starts with its front row filled");
    REQUIRE(ink(&s, 0) > 100 && ink(&s, 1) > 100 && !ink(&s, 2) && !ink(&s, 3), "icons show the front row");

    press(&s, 285, 5);
    REQUIRE(s.dm1HeldChampionIconOrdinal == 1 && M11_GameView_HasFormationCursor(&s), "a press lifts the icon and the release keeps it");
    (void)M11_GameView_HandlePointerMove(&s, 290, 24);
    REQUIRE(!ink(&s, 0) && !ink(&s, 3), "the lifted icon leaves its position empty");
    M11_GameView_DrawLeaderHandCursor(&s, frame, 320, 200);
    REQUIRE(count(3) > 40, "the lifted icon follows the pointer");
    press(&s, 285, 20);
    REQUIRE(!s.dm1HeldChampionIconOrdinal && place(&s, 0) == 3 && place(&s, 1) == 1, "the second press moves the champion to the back row");
    REQUIRE(!ink(&s, 0) && ink(&s, 3) > 100, "the icon is drawn at its new position");

    press(&s, 285, 20);
    press(&s, 305, 5);
    REQUIRE(place(&s, 0) == 1 && place(&s, 1) == 3, "placing on a champion swaps the two");

    (void)M11_GameView_HandlePointerButton(&s, 305, 5, M11_DM1_MOUSE_MASK_LEFT);
    (void)M11_GameView_HandlePointerMove(&s, 305, 20);
    (void)M11_GameView_HandlePointerButtonRelease(&s, 305, 20, M11_DM1_MOUSE_MASK_LEFT);
    REQUIRE(!s.dm1HeldChampionIconOrdinal && place(&s, 0) == 2, "a drag to another position places the icon too");
    press(&s, 305, 20);
    press(&s, 305, 5);

    press(&s, 305, 5);
    turned = (s.world.party.direction + 1) & 3;
    s.world.party.champions[0].direction = turned;
    (void)M11_GameView_HandlePointerMove(&s, 200, 100);
    REQUIRE(!s.dm1HeldChampionIconOrdinal && place(&s, 0) == 1, "leaving the icons puts the champion back");
    REQUIRE(s.world.party.champions[0].direction == (atoi(argv[3]) ? turned : s.world.party.direction),
            "only the fixed-box editions leave the facing untouched");

    press(&s, 276, 20);
    REQUIRE((s.dm1HeldChampionIconOrdinal != 0) == (atoi(argv[3]) != 0), "the fixed boxes start at X 274");
    puts("PASS formation icons");
    result = 0;
done:
    M11_GameView_Shutdown(&s);
    return result;
}
