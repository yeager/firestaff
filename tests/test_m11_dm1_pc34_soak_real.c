/* Original PC34 English dungeon: random play on every level.
 *
 * A party of four kept alive walks, turns, fights, casts and clicks at
 * random with the original timeline. Every step must leave that timeline
 * running: a rejected event stops the game for good, which no player can
 * recover from. At intervals the game is saved, loaded into a second view
 * and saved again; both files must be identical.
 *
 * Now and then the test itself marks the timeline as rejected. The host's
 * safety net must then go back a little and play on.
 *
 * The party is placed on each level and healed, so this proves nothing about
 * whether the game can be won. LOADSAVE.C F0433/F0435, TIMELINE.C F0261. */
#include "asset_find_by_hash.h"
#include "fs_portable_compat.h"
#include "m11_game_view.h"
#include "memory_dungeon_dat_pc34_compat.h"
#include "memory_tick_orchestrator_pc34_compat.h"
#include "memory_timeline_pc34_compat.h"
#include "memory_world_snapshot_pc34_compat.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* FIRESTAFF_SOAK_MD5 with that edition's archive plays another one. */
#define PC34_MD5 "fa6b1aa29e191418713bf2cda93d962e"
#define GRAPHICS_MD5 (getenv("FIRESTAFF_SOAK_MD5") ? getenv("FIRESTAFF_SOAK_MD5") : PC34_MD5)

static unsigned char frame[320 * 200];
static M11_GameViewState game;
static M11_GameViewState resumed;
static M11_GameViewState restarted;
static const char *archive;
static uint32_t randomState;
static char trail[64][48];
static unsigned int trailCount;

static uint32_t roll(uint32_t limit)
{
    randomState = randomState * 1664525u + 1013904223u;
    return (randomState >> 8) % limit;
}

static void note(const char *format, int a, int b)
{
    snprintf(trail[trailCount++ % 64u], sizeof(trail[0]), format, a, b);
}

static int boot(M11_GameViewState *view)
{
    static char graphics[ASSET_PATH_MAX];
    M11_GameLaunchSpec spec;
    if (!graphics[0] && !asset_find_by_md5(archive, GRAPHICS_MD5, graphics,
                                           (int)sizeof(graphics), 8)) return 0;
    memset(&spec, 0, sizeof(spec));
    spec.title = "DUNGEON MASTER";
    spec.gameId = "dm1";
    spec.dataDir = archive;
    spec.sourceId = "dm1";
    spec.rendererBackend = M12_RENDERER_BACKEND_AUTO;
    spec.sourceKind = M11_GAME_SOURCE_BUILTIN_CATALOG;
    spec.presentationMode = getenv("FIRESTAFF_SOAK_MODERN")
        ? M12_PRESENTATION_V22_MODERN : M12_PRESENTATION_V1_ORIGINAL;
    spec.verifiedAssetMd5 = GRAPHICS_MD5;
    spec.verifiedAssetPath = graphics;
    M11_GameView_Shutdown(view);
    M11_GameView_Init(view);
    return M11_GameView_Start(view, &spec);
}

static unsigned char *read_file(const char *path, size_t *size)
{
    FILE *file = fopen(path, "rb");
    unsigned char *bytes;
    long length;
    if (!file) return NULL;
    (void)fseek(file, 0L, SEEK_END);
    length = ftell(file);
    (void)fseek(file, 0L, SEEK_SET);
    bytes = (unsigned char *)malloc((size_t)length + 1u);
    if (bytes && fread(bytes, 1u, (size_t)length, file) != (size_t)length) {
        free(bytes);
        bytes = NULL;
    }
    (void)fclose(file);
    *size = (size_t)length;
    return bytes;
}

/* Names the first saved field that differs, to make a failure readable. */
static void report_difference(const unsigned char *a, const unsigned char *b,
                              size_t size)
{
    size_t offset = 20u;
    while (offset < size) {
        const size_t name = a[offset];
        uint32_t element, count;
        size_t length;
        memcpy(&element, a + offset + 1u + name, 4u);
        memcpy(&count, a + offset + 5u + name, 4u);
        length = 9u + name + (size_t)element * count;
        if (memcmp(a + offset, b + offset, length) != 0) {
            size_t at = 9u + name;
            while (at < length && a[offset + at] == b[offset + at]) ++at;
            fprintf(stderr, "  differs: %.*s byte %u\n", (int)name,
                    (const char *)a + offset + 1u, (unsigned)(at - 9u - name));
        }
        offset += length;
    }
}

static int save_and_compare(const char *first, const char *second)
{
    unsigned char *a, *b;
    size_t sizeA = 0u, sizeB = 0u;
    int same;
    /* Loading always returns to the dungeon view. */
    if (game.inventoryPanelActive) (void)M11_GameView_ToggleInventoryPanel(&game);
    FSP_SetEnv("FIRESTAFF_QUICKSAVE_PATH", first, 1);
    if (!M11_GameView_QuickSave(&game)) {
        fprintf(stderr, "  save refused: %s\n", game.lastOutcome);
        return 0;
    }
    if (!M11_GameView_QuickLoad(&resumed)) {
        fprintf(stderr, "  load refused: %s\n", resumed.lastOutcome);
        return 0;
    }
    FSP_SetEnv("FIRESTAFF_QUICKSAVE_PATH", second, 1);
    if (!M11_GameView_QuickSave(&resumed)) {
        fprintf(stderr, "  second save refused: %s\n", resumed.lastOutcome);
        return 0;
    }
    a = read_file(first, &sizeA);
    b = read_file(second, &sizeB);
    same = a && b && sizeA == sizeB && memcmp(a, b, sizeA) == 0;
    if (!same && a && b && sizeA == sizeB) report_difference(a, b, sizeA);
    else if (!same) fprintf(stderr, "  sizes %u and %u\n",
                            (unsigned)sizeA, (unsigned)sizeB);
    free(a);
    free(b);
    return same;
}

/* LOADSAVE.C F0433/F0435: the same game as an original PC 3.4 save. Loading
 * that file and writing it again must give the same file, so nothing that the
 * original saves was lost on the way. `first` holds the game's own save. */
static int export_and_compare(const char *first, const char *second)
{
    char a[540], b[540];
    unsigned char *bytesA = NULL, *bytesB = NULL;
    size_t sizeA = 0u, sizeB = 0u;
    int same = 0;
    snprintf(a, sizeof(a), "%s.dat", first);
    snprintf(b, sizeof(b), "%s.dat", second);
    (void)remove(a);
    (void)remove(b);
    FSP_SetEnv("FIRESTAFF_QUICKSAVE_PATH", second, 1);
    if (!M11_GameView_ExportQuickSaveAsDM1PC34(first, a))
        fputs("  export refused\n", stderr);
    else if (!M11_GameView_LoadDm1SavePath(&resumed, a, NULL))
        fputs("  the exported save was refused\n", stderr);
    else if (!M11_GameView_QuickSave(&resumed) ||
             !M11_GameView_ExportQuickSaveAsDM1PC34(second, b))
        fprintf(stderr, "  second export refused: %s\n", resumed.lastOutcome);
    /* Firestaff's own save of that game must open in a new session too. */
    else if (!boot(&restarted) || !M11_GameView_QuickLoad(&restarted))
        fprintf(stderr, "  refused after a restart: %s\n", restarted.lastOutcome);
    else {
        bytesA = read_file(a, &sizeA);
        bytesB = read_file(b, &sizeB);
        same = bytesA && bytesB && sizeA == sizeB &&
               memcmp(bytesA, bytesB, sizeA) == 0;
        if (!same) fputs("  the exported saves differ\n", stderr);
        /* The loaded game must also play on, until nobody is alive. */
        for (int tick = 0; same && tick < 60; ++tick) {
            const uint32_t before = resumed.world.gameTick;
            (void)M11_GameView_AdvanceIdleTick(&resumed);
            if (resumed.world.partyDead) break;
            same = resumed.world.gameTick == before + 1u &&
                   !resumed.world.pc34NativeTimelineFault;
            if (!same) fprintf(stderr, "  the loaded game stops at tick %u%s\n", before,
                resumed.world.pc34NativeTimelineFault ? " (rejected event)" : "");
        }
    }
    free(bytesA);
    free(bytesB);
    if (same || !getenv("FIRESTAFF_SOAK_KEEP")) {
        (void)remove(a);
        (void)remove(b);
    }
    return same;
}

static void heal(void)
{
    for (int i = 0; i < game.world.party.championCount; ++i) {
        struct ChampionState_Compat *hero = &game.world.party.champions[i];
        hero->hp.current = hero->hp.maximum = 900;
        hero->mana.current = hero->mana.maximum = 900;
        hero->stamina.current = hero->stamina.maximum = 9000;
        hero->food = hero->water = 2000;
        for (int skill = 0; skill < LIFECYCLE_SKILL_COUNT; ++skill)
            if (game.world.lifecycle.champions[i].skills20[skill].experience < 500000)
                game.world.lifecycle.champions[i].skills20[skill].experience = 500000;
    }
}

static int plain_floor(int map, int x, int y)
{
    const struct DungeonMapDesc_Compat *level = &game.world.dungeon->maps[map];
    unsigned char square;
    if (x < 0 || y < 0 || x >= level->width || y >= level->height) return 0;
    square = game.world.dungeon->tiles[map].squareData[x * level->height + y];
    return (square >> 5) == DUNGEON_ELEMENT_CORRIDOR &&
           !(square & DUNGEON_SQUARE_MASK_THING_LIST);
}

static int has_creature(int map, int x, int y)
{
    unsigned short thing = F0511_DUNGEON_GetSquareFirstThing_Compat(
        game.world.dungeon, game.world.things, map, x, y);
    for (int i = 0; i < 64 && thing != THING_NONE && thing != THING_ENDOFLIST; ++i) {
        if (THING_GET_TYPE(thing) == THING_TYPE_GROUP) return 1;
        thing = F0512_DUNGEON_GetThingNext_Compat(game.world.things, thing);
    }
    return 0;
}

/* Mostly in front of a creature, so that there is something to fight. */
static int place(int map)
{
    static const int stepX[4] = {0, 1, 0, -1}, stepY[4] = {-1, 0, 1, 0};
    struct TickResult_Compat result;
    const struct DungeonMapDesc_Compat *level = &game.world.dungeon->maps[map];
    int x = 0, y = 0, direction = (int)roll(4), found = 0;
    if (roll(5)) {
        for (int tries = 0; tries < 4000 && !found; ++tries) {
            const int groupX = (int)roll(level->width);
            const int groupY = (int)roll(level->height);
            const int away = 1 + (int)roll(3);
            if (!has_creature(map, groupX, groupY)) continue;
            direction = (int)roll(4);
            found = 1;
            for (int i = 1; i <= away; ++i)
                found = found && plain_floor(map, groupX - stepX[direction] * i,
                                             groupY - stepY[direction] * i);
            x = groupX - stepX[direction] * away;
            y = groupY - stepY[direction] * away;
        }
    }
    for (int tries = 0; tries < 4000 && !found; ++tries) {
        x = (int)roll(level->width);
        y = (int)roll(level->height);
        found = plain_floor(map, x, y);
    }
    memset(&result, 0, sizeof(result));
    game.world.party.mapX = x;
    game.world.party.mapY = y;
    (void)F0284_CHAMPION_SetPartyDirection_Compat(&game.world.party, direction);
    if (map != game.world.partyMapIndex) {
        game.world.party.mapIndex = map;
        if (!F0003_WORLD_TransitionPartyMapWithResult_Compat(&game.world, map,
                                                             &result)) return 0;
    }
    game.world.newPartyMapIndex = -1;
    note("place %d,%d", x, y);
    return 1;
}

/* What a thing out of a chest looks like: CHEST.C F0333 leaves it pointing at
 * the one that followed it, so a carried thing may name any other. */
static int point_at(unsigned short thing, unsigned short next)
{
    struct DungeonThings_Compat *things = game.world.things;
    const int type = THING_GET_TYPE(thing), index = THING_GET_INDEX(thing);
    static const unsigned char bytes[] = {4, 4, 4, 4, 8, 4};
    unsigned char *raw;
    if (thing == THING_NONE || thing == THING_ENDOFLIST ||
        type < THING_TYPE_WEAPON || type > THING_TYPE_JUNK ||
        index >= things->thingCounts[type] || !things->rawThingData[type]) return 0;
    switch (type) {
        case THING_TYPE_WEAPON: things->weapons[index].next = next; break;
        case THING_TYPE_ARMOUR: things->armours[index].next = next; break;
        case THING_TYPE_SCROLL: things->scrolls[index].next = next; break;
        case THING_TYPE_POTION: things->potions[index].next = next; break;
        case THING_TYPE_CONTAINER: things->containers[index].next = next; break;
        default: things->junks[index].next = next; break;
    }
    raw = things->rawThingData[type] + index * bytes[type - THING_TYPE_WEAPON];
    raw[0] = (unsigned char)next;
    raw[1] = (unsigned char)(next >> 8);
    return 1;
}

static void carry_from_chest(void)
{
    unsigned short last = THING_NONE;
    for (int i = 0; i < game.world.party.championCount; ++i)
        for (int slot = 0; slot < CHAMPION_SLOT_COUNT; ++slot) {
            const unsigned short thing = game.world.party.champions[i].inventory[slot];
            if (thing == THING_NONE || thing == THING_ENDOFLIST) continue;
            if (last != THING_NONE) (void)point_at(thing, last);
            last = thing;
        }
}

static void click(int x, int y, int mask)
{
    note("click %d,%d", x, y);
    (void)M11_GameView_HandlePointerButton(&game, x, y, mask);
    (void)M11_GameView_HandlePointerButtonRelease(&game, x, y, mask);
    for (int i = 0; i < 4; ++i) (void)M11_GameView_PollDm1SourceCommands(&game);
}

static void random_command(void)
{
    static const signed char spells[][3] = {
        {4, -1, -1}, {4, 2, -1}, {4, 1, -1}, {6, -1, -1}, {5, 2, -1},
        {5, 3, -1}, {1, -1, -1}, {2, -1, -1}, {3, -1, -1}, {1, 4, -1},
        {5, 2, 5}, {4, 1, 6}, {1, 5, 6}, {1, 5, 4}, {2, 5, 4}, {2, 5, 6},
        {4, 4, -1}, {4, 4, 1}, {2, 4, 1}, {2, 4, 6}, {1, 2, -1}, {2, 1, -1}
    };
    const uint32_t kind = roll(100);
    if (kind < 40) {
        const M12_MenuInput moves[6] = {
            M12_MENU_INPUT_UP, M12_MENU_INPUT_UP, M12_MENU_INPUT_LEFT,
            M12_MENU_INPUT_RIGHT, M12_MENU_INPUT_STRAFE_LEFT,
            M12_MENU_INPUT_DOWN
        };
        const int which = (int)roll(6);
        note("move %d", which, 0);
        (void)M11_GameView_HandleInput(&game, moves[which]);
    } else if (kind < 58) {
        const int spell = (int)roll(sizeof(spells) / sizeof(spells[0]));
        const int power = (int)roll(6);
        const int tabs[4] = {235, 262, 281, 295};
        M11_GameView_Draw(&game, frame, 320, 200);
        if (!game.spellPanelOpen) click(319, 74, M11_DM1_MOUSE_MASK_LEFT);
        click(tabs[roll(4)], 43, M11_DM1_MOUSE_MASK_LEFT);
        (void)M11_GameView_ClearSpell(&game);
        note("spell %d power %d", spell, power);
        click(236 + 14 * power, 52, M11_DM1_MOUSE_MASK_LEFT);
        for (int i = 0; i < 3 && spells[spell][i] > 0; ++i)
            click(236 + 14 * (spells[spell][i] - 1), 52, M11_DM1_MOUSE_MASK_LEFT);
        click(250, 68, M11_DM1_MOUSE_MASK_LEFT);
    } else if (kind < 75) {
        const int hero = (int)roll(4);
        click(243 + 22 * hero, 100, M11_DM1_MOUSE_MASK_LEFT);
        click(270, 91 + 12 * (int)roll(3), M11_DM1_MOUSE_MASK_LEFT);
    } else if (kind < 92) {
        click((int)roll(224), 33 + (int)roll(136), M11_DM1_MOUSE_MASK_LEFT);
    } else if (kind < 98) {
        click((int)roll(280), (int)roll(29),
              roll(3) ? M11_DM1_MOUSE_MASK_LEFT : M11_DM1_MOUSE_MASK_RIGHT);
    } else {
        note("rest", 0, 0);
        (void)M11_GameView_HandleInput(&game, M12_MENU_INPUT_REST_TOGGLE);
    }
}

/* Living creatures, so a run shows that fights really happened. */
static int creatures(void)
{
    int alive = 0;
    for (int i = 0; i < game.world.things->groupCount; ++i) {
        const struct DungeonGroup_Compat *group = &game.world.things->groups[i];
        if (group->next != THING_NONE) alive += group->count + 1;
    }
    return alive;
}

static int active_missiles(void)
{
    int active = 0;
    for (int i = 0; i < PROJECTILE_LIST_CAPACITY; ++i)
        active += game.world.projectiles.entries[i].reserved3 != 0;
    return active;
}

static int active_blasts(void)
{
    int active = 0;
    for (int i = 0; i < EXPLOSION_LIST_CAPACITY; ++i)
        active += game.world.explosions.entries[i].reserved0 != 0;
    return active;
}

/* The game must resume from an earlier tick, unsaved, with the same party. */
static int step_back(M11_Dm1RecoveryStore *store, unsigned times)
{
    for (unsigned i = 0; i < times; ++i) {
        const uint32_t before = game.world.gameTick;
        const uint32_t point = store->bytes[0] ? store->tick[0] : 0u;
        const int heroes = game.world.party.championCount;
        game.world.pc34NativeTimelineFault = 1;
        if (!M11_GameView_ServiceDm1Recovery(&game, store) ||
            game.world.pc34NativeTimelineFault || !store->bytes[0] ||
            game.world.gameTick > before || game.world.gameTick > point ||
            before - game.world.gameTick > 700u ||
            game.world.party.championCount != heroes) {
            fprintf(stderr, "  no recovery %u at tick %u, newest point %u\n",
                    i, (unsigned)before, (unsigned)point);
            return 0;
        }
    }
    return 1;
}

static int play(int map, uint32_t seed, int ticks, const char *first,
                const char *second)
{
    int moved = 0, projectiles = 0, blasts = 0, atStart;
    uint32_t stillTicks = 0u;
    static M11_Dm1RecoveryStore recovery;
    M11_Dm1RecoveryStore_Clear(&recovery);
    randomState = seed * 7919u + (uint32_t)map * 104729u + 1u;
    trailCount = 0u;
    if (!boot(&game)) return 0;
    for (int i = 0; game.world.party.championCount < 4 && i < 24; ++i)
        (void)M11_GameView_RecruitChampionByMirrorOrdinal(&game, i);
    if (game.world.party.championCount != 4 || !place(map)) {
        fprintf(stderr, "level %d: could not start\n", map);
        return 0;
    }
    heal();
    atStart = creatures();
    for (int tick = 0; tick < ticks; ++tick) {
        const uint32_t before = game.world.gameTick;
        if (tick % 250 == 249 &&
            (game.world.partyMapIndex != map || roll(2)) && !place(map)) return 0;
        if (tick % 5 == 0 && getenv("FIRESTAFF_SOAK_CHEST")) carry_from_chest();
        if (roll(3) == 0) random_command();
        if (roll(8) == 0) M11_GameView_Draw(&game, frame, 320, 200);
        for (int i = 0; i < 4; ++i) (void)M11_GameView_PollDm1SourceCommands(&game);
        if (game.dialogOverlayActive) M11_GameView_DismissDialogOverlay(&game);
        (void)M11_GameView_AdvanceIdleTick(&game);
        heal();
        projectiles += active_missiles() > 0;
        blasts += active_blasts() > 0;
        moved += game.world.gameTick != before;
        stillTicks = game.world.gameTick != before ? 0u : stillTicks + 1u;
        if (game.world.pc34NativeTimelineFault || stillTicks > 60u) {
            fprintf(stderr, "level %d seed %u: game stopped at tick %u%s\n", map,
                    seed, game.world.gameTick,
                    game.world.pc34NativeTimelineFault ? " (rejected event)" : "");
            for (unsigned int i = trailCount > 12u ? trailCount - 12u : 0u;
                 i < trailCount; ++i) fprintf(stderr, "    %s\n", trail[i % 64u]);
            return 0;
        }
        (void)M11_GameView_ServiceDm1Recovery(&game, &recovery);
        if (tick % 190 == 189 && recovery.bytes[0] &&
            !step_back(&recovery, tick % 380 == 189 ? 1u : 3u)) {
            fprintf(stderr, "level %d seed %u: safety net failed\n", map, seed);
            return 0;
        }
        if (tick % 200 == 199 && !save_and_compare(first, second)) {
            fprintf(stderr, "level %d seed %u: save differs at tick %u\n", map,
                    seed, game.world.gameTick);
            return 0;
        }
        if (tick % 200 == 199 && !strcmp(GRAPHICS_MD5, PC34_MD5) &&
            !export_and_compare(first, second)) {
            fprintf(stderr, "level %d seed %u: original save differs at tick %u\n",
                    map, seed, game.world.gameTick);
            return 0;
        }
    }
    printf("level %d seed %u: %d ticks, creatures %d to %d, "
           "missiles in %d ticks, blasts in %d\n", map, seed, moved, atStart,
           creatures(), projectiles, blasts);
    return 1;
}

int main(int argc, char **argv)
{
    setvbuf(stdout, NULL, _IONBF, 0); /* keep results if a run is stopped */
    /* Arguments: seeds, ticks, first level, last level, first seed. */
    const int seeds = argc > 1 ? atoi(argv[1]) : 1;
    const int ticks = argc > 2 ? atoi(argv[2]) : 600;
    const int firstMap = argc > 3 ? atoi(argv[3]) : 0;
    const int lastMap = argc > 4 ? atoi(argv[4]) : 13;
    const uint32_t firstSeed = argc > 5 ? (uint32_t)atoi(argv[5]) : 1u;
    char first[512], second[512];
    const char *folder = getenv("FIRESTAFF_SOAK_DIR");
    int failed = 0;
    archive = getenv("FIRESTAFF_DM1_PC34_ARCHIVE");
    if (!archive || !archive[0]) {
        puts("skip: original PC 3.4 archive not set");
        return 77;
    }
    FILE *original = fopen(archive, "rb");
    if (!original) {
        puts("skip: original PC 3.4 archive missing");
        return 77;
    }
    fclose(original);
    snprintf(first, sizeof(first), "%s/soak-%d%s-a.sav", folder ? folder : ".", firstMap,
             getenv("FIRESTAFF_SOAK_MODERN") ? "m" : "");
    snprintf(second, sizeof(second), "%s/soak-%d%s-b.sav", folder ? folder : ".", firstMap,
             getenv("FIRESTAFF_SOAK_MODERN") ? "m" : "");
    if (!boot(&resumed)) return 1;
    for (int map = firstMap; map <= lastMap; ++map)
        for (int i = 0; i < seeds; ++i)
            failed += !play(map, firstSeed + (uint32_t)i, ticks, first, second);
    (void)remove(first);
    (void)remove(second);
    M11_GameView_Shutdown(&game);
    M11_GameView_Shutdown(&resumed);
    M11_GameView_Shutdown(&restarted);
    printf("%d failed\n", failed);
    return failed != 0;
}
