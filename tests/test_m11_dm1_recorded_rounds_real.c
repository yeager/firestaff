/* Recorded rounds of random play, replayed on original media:
 *   test_m11_dm1_recorded_rounds_real <GRAPHICS.DAT md5> <round file> [save]
 * Each round was played in the original program in an emulator (Dungeon Master
 * 1.2 for Atari ST or 3.6 for Amiga, docs/parity/ORIGINAL_EMULATOR_COMPARISON.md),
 * held between game ticks. Firestaff gets the same clicks in the same ticks and must have
 * the same random number, party place and champion values after every tick.
 * With "save" the game is also saved and loaded again before every long wait.
 *
 * A round file holds, one per line:
 *   click X Y BUTTON TICKS HOLD    X 0, Y 0 and BUTTON 0 is a wait
 *   place MAP X Y DIRECTION        the party is put there, one tick passes
 *   stats HEALTH STAMINA MANA      for every champion
 *   tick N RANDOM X Y DIRECTION HEALTH... STAMINA...      the original's state
 *   early N RANDOM                 the state before a step that began tick N + 1
 *                                  at once, when the picture took numbers then */
#include "asset_find_by_hash.h"
#include "m11_game_view.h"
#include "render_sdl_m11.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

enum { MAX_ROWS = 2000 };

struct Tick { unsigned tick, random; int x, y, direction, health[4], stamina[4]; };

static M11_GameViewState game;
static unsigned char frame[320 * 200];
static struct Tick ticks[MAX_ROWS], early[MAX_ROWS];
static char script[MAX_ROWS][64];
static int tickCount, earlyCount, scriptCount, nextTick;
static int heldButton, heldX, heldY;
static uint64_t holdClock;

static int read_round(const char *path)
{
    char line[256];
    FILE *file = fopen(path, "r");
    if (!file) return 0;
    while (fgets(line, sizeof(line), file)) {
        struct Tick *t = &ticks[tickCount];
        if (tickCount >= MAX_ROWS || earlyCount >= MAX_ROWS || scriptCount >= MAX_ROWS) break;
        if (sscanf(line, "tick %u %u %d %d %d %d %d %d %d %d %d %d %d", &t->tick, &t->random,
                &t->x, &t->y, &t->direction, &t->health[0], &t->health[1], &t->health[2],
                &t->health[3], &t->stamina[0], &t->stamina[1], &t->stamina[2],
                &t->stamina[3]) == 13) ++tickCount;
        else if (sscanf(line, "early %u %u", &early[earlyCount].tick,
                &early[earlyCount].random) == 2) ++earlyCount;
        else if (line[0] != '#')
            snprintf(script[scriptCount++], sizeof(script[0]), "%.63s", line);
    }
    fclose(file);
    return tickCount > 1 && scriptCount > 1;
}

static int held_mouse(void *user, struct M11_Dm1CurrentMouseState *out)
{
    (void)user;
    out->x = heldX; out->y = heldY; out->buttons = heldButton;
    return 1;
}

static int hold_clock(void *user, uint64_t *out)
{
    (void)user;
    *out = holdClock;
    return 1;
}

static void bind_mouse(void)
{
    const struct M11_Dm1CurrentMouseProvider mouse = {held_mouse, &game};
    const struct M11_Dm1SourceHoldClockProvider clock = {hold_clock, &game};
    M11_GameView_BindDm1CurrentMouse(&game, &mouse);
    M11_GameView_BindDm1SourceHoldClock(&game, &clock);
    holdClock += 200;
    M11_GameView_PollDm1SourceHoldClock(&game);
}

/* A swallow holds the original's game for a few screen refreshes. */
static void finish_food(void)
{
    for (int i = 0; i < 400 && game.v1FoodCommandPending && game.v1FoodVblankHzNumerator; ++i) {
        const unsigned random = game.world.masterRng.seed;
        M11_GameView_AdvanceFoodClockMs(&game, 20);
        if (game.v1FoodAwaitingPresentation) {
            M11_GameView_Draw(&game, frame, 320, 200);
            M11_GameView_AcknowledgeFoodPresentation(&game, game.v1FoodPresentationSerial);
        }
        game.world.masterRng.seed = random;
    }
}

static void poll(void)
{
    M11_GameView_PollDm1SourceCommands(&game);
    finish_food();
}

static void advance(void)
{
    finish_food();
    M11_GameView_AdvanceIdleTick(&game);
}

/* The original draws a few random numbers for the picture (flames and clouds
 * are mirrored at random), as often as its screen was drawn. Take as many. */
static void picture_draws(const struct Tick *original)
{
    unsigned random = game.world.masterRng.seed;
    if (original->tick != game.world.gameTick) return;
    for (int i = 0; i <= 30; ++i) {
        /* One number while a step waits is the step's own: the original was
         * read in the middle of it. */
        if (random == original->random && i == 1 && original >= early &&
            original < early + earlyCount && M11_GameView_Dm1EditionQueueReady(&game)) return;
        if (random == original->random) { game.world.masterRng.seed = random; return; }
        random = random * 0xbb40e62du + 11u;
    }
}

static int same(const struct Tick *original)
{
    const struct PartyState_Compat *party = &game.world.party;
    int ok = game.world.gameTick == original->tick &&
        game.world.masterRng.seed == original->random && party->mapX == original->x &&
        party->mapY == original->y && party->direction == original->direction;
    for (int i = 0; i < party->championCount && i < 4; ++i)
        ok = ok && party->champions[i].hp.current == original->health[i] &&
            party->champions[i].stamina.current == original->stamina[i];
    if (!ok) fprintf(stderr, "FAIL the original had tick %u random %u at %d,%d,%d health %d %d %d %d "
        "stamina %d %d %d %d, Firestaff tick %u random %u at %d,%d,%d health %d %d %d %d "
        "stamina %d %d %d %d\n",
        original->tick, original->random, original->x, original->y, original->direction,
        original->health[0], original->health[1], original->health[2], original->health[3],
        original->stamina[0], original->stamina[1], original->stamina[2], original->stamina[3],
        game.world.gameTick, game.world.masterRng.seed, party->mapX, party->mapY,
        party->direction, party->champions[0].hp.current, party->champions[1].hp.current,
        party->champions[2].hp.current, party->champions[3].hp.current,
        party->champions[0].stamina.current, party->champions[1].stamina.current,
        party->champions[2].stamina.current, party->champions[3].stamina.current);
    return ok;
}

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

static void set_stats(int health, int stamina, int mana)
{
    struct GameWorld_Compat *world = &game.world;
    for (int i = 0; i < world->party.championCount; ++i) {
        struct ChampionState_Compat *champion = &world->party.champions[i];
        champion->hp.current = champion->hp.maximum = health;
        champion->stamina.current = champion->stamina.maximum = stamina;
        champion->mana.current = champion->mana.maximum = mana;
        world->lifecycle.champions[i].maxHealth = health;
        world->lifecycle.champions[i].maxStamina = stamina;
        world->lifecycle.champions[i].maxMana = mana;
    }
}

/* CHAMPION.C F0317 as F0267 calls it when the party arrives on a square. */
static void arrival_scent(int map, int x, int y)
{
    DM1_V1_NeedsScentListPc34Compat *scents = &game.championScents;
    DM1_V1_NeedsScentPc34Compat *scent;
    if (!game.world.party.championCount) return;
    if (scents->count >= 24) DM1_V1_Needs_DeleteScentPc34Compat(scents, 0);
    if (scents->count && game.assetLoader.atariStDm1) DM1_V1_Needs_AddScentStrengthToAllPc34Compat(scents,
        (uint16_t)(game.world.gameTick - game.lastPartyMovementTick));
    game.lastPartyMovementTick = game.world.gameTick;
    scent = &scents->entries[scents->count++];
    scent->mapIndex = map; scent->mapX = x; scent->mapY = y; scent->strength = 0;
    if (game.assetLoader.atariStDm1)
        DM1_V1_Needs_AddScentStrengthToAllPc34Compat(scents, 0x8000 | 24u);
    else
        DM1_V1_Needs_AddScentStrengthPc34Compat(scents, (uint16_t)map, (uint16_t)x, (uint16_t)y,
            0x8000 | 24u);
}

static int place_party(int map, int x, int y, int direction)
{
    static struct TickResult_Compat result;
    struct GameWorld_Compat *world = &game.world;
    world->party.mapIndex = world->newPartyMapIndex = map;
    world->party.mapX = x; world->party.mapY = y; world->party.direction = direction;
    if (map == world->partyMapIndex) {
        memset(&result, 0, sizeof(result));
        F0003_WORLD_TransitionPartyMapWithResult_Compat(world, map, &result);
        F0887_ORCH_CommitPartyMapEntryWithContext_Compat(world, &result, NULL);
        arrival_scent(map, x, y);
    }
    bind_mouse();
    advance();
    M11_GameView_TickAnimation(&game);
    bind_mouse();
    picture_draws(&ticks[nextTick]);
    return same(&ticks[nextTick++]);
}

static int play_ticks(int count)
{
    while (count-- > 0 && nextTick < tickCount) {
        const struct Tick *original = &ticks[nextTick++];
        bind_mouse();
        for (int i = 0; i < 12 && game.world.gameTick < original->tick; ++i) {
            if (M11_GameView_Dm1EditionQueueReady(&game)) poll();
            else advance();
            M11_GameView_TickAnimation(&game);
            for (int k = 0; game.world.gameTick < original->tick && k < earlyCount; ++k)
                picture_draws(&early[k]);
        }
        for (int i = 0; i < 2 || (i < 8 && M11_GameView_Dm1EditionQueueReady(&game)); ++i) poll();
        bind_mouse();
        picture_draws(original);
        /* A step at the end of a tick can already show: the original was
         * read before it, and the next tick tells whether it was right. */
        if (nextTick < tickCount && game.world.party.mapX == ticks[nextTick].x &&
            game.world.party.mapY == ticks[nextTick].y &&
            game.world.party.direction == ticks[nextTick].direction) {
            struct Tick shown = *original;
            shown.x = ticks[nextTick].x; shown.y = ticks[nextTick].y;
            shown.direction = ticks[nextTick].direction;
            if (!same(&shown)) return 0;
        } else if (!same(original)) return 0;
    }
    return 1;
}

/* The action list and an open inventory are not part of a saved game. */
static int save_and_load(void)
{
    const unsigned tick = game.world.gameTick, random = game.world.masterRng.seed;
    if (game.actingChampionOrdinal || game.inventoryPanelActive || game.resting ||
        game.partyDead || game.world.party.championCount < 4) return 0;
    if (!M11_GameView_QuickSave(&game) || !M11_GameView_QuickLoad(&game) ||
        game.world.gameTick != tick || game.world.masterRng.seed != random) return -1;
    bind_mouse();
    return 1;
}

int main(int argc, char **argv)
{
    const char *archive = getenv("FIRESTAFF_DM1_PANELS_ARCHIVE");
    const int saving = argc > 3 && strcmp(argv[3], "save") == 0;
    int saves = 0;
    FILE *file;
    if (argc < 3 || !read_round(argv[2])) {
        fprintf(stderr, "FAIL no round file\n");
        return 1;
    }
    if (!archive || !(file = fopen(archive, "rb"))) {
        printf("SKIP no original media\n");
        return 77;
    }
    fclose(file);
    if (M11_Render_Init(640, 400, M11_SCALE_2X) != M11_RENDER_OK || !start(archive, argv[1])) {
        fprintf(stderr, "FAIL the game did not start\n");
        return 1;
    }
    while (game.world.gameTick < ticks[0].tick) advance();
    game.world.masterRng.seed = ticks[0].random;
    nextTick = 1;
    for (int i = 0; i < scriptCount; ++i) {
        int x, y, button, count, hold, mask;
        if (sscanf(script[i], "stats %d %d %d", &x, &y, &count) == 3) {
            set_stats(x, y, count);
            continue;
        }
        if (saving && (script[i][0] == 'p' || (sscanf(script[i], "click 0 0 0 %d", &count) == 1 &&
                count >= 10))) {
            const int saved = save_and_load();
            if (saved < 0) {
                fprintf(stderr, "FAIL save or load at tick %u\n", game.world.gameTick);
                return 1;
            }
            saves += saved;
        }
        if (sscanf(script[i], "place %d %d %d %d", &count, &x, &y, &hold) == 4) {
            if (nextTick < tickCount && !place_party(count, x, y, hold)) return 1;
            continue;
        }
        if (sscanf(script[i], "click %d %d %d %d %d", &x, &y, &button, &count, &hold) != 5) {
            fprintf(stderr, "FAIL line in round file: %s\n", script[i]);
            return 1;
        }
        mask = button == 1 ? M11_DM1_MOUSE_MASK_LEFT : M11_DM1_MOUSE_MASK_RIGHT;
        bind_mouse();
        if (button) {
            const unsigned before = game.world.gameTick;
            heldX = x; heldY = y; heldButton = hold ? mask : 0;
            M11_GameView_HandlePointerButton(&game, x, y, mask);
            if (!hold) M11_GameView_HandlePointerButtonRelease(&game, x, y, mask);
            for (int k = 0; k < 4 && game.world.gameTick == before; ++k) poll();
            for (int k = 0; game.world.gameTick != before && k < earlyCount; ++k)
                picture_draws(&early[k]);
            M11_GameView_HandlePointerMove(&game, 319, 199);
        }
        if (!play_ticks(count)) return 1;
        /* Pictures are taken between clicks and must not disturb the game. */
        {
            const unsigned random = game.world.masterRng.seed;
            M11_GameView_Draw(&game, frame, 320, 200);
            game.world.masterRng.seed = random;
        }
        if (hold) {
            heldButton = 0;
            M11_GameView_HandlePointerButtonRelease(&game, x, y, mask);
            for (int k = 0; k < 4; ++k) M11_GameView_PollDm1SourceCommands(&game);
        }
    }
    if (nextTick < tickCount || (saving && saves < 3)) {
        fprintf(stderr, "FAIL %d of %d ticks, %d saves\n", nextTick, tickCount, saves);
        return 1;
    }
    printf("PASS %d ticks as in the original, %d saves\n", nextTick - 1, saves);
    return 0;
}
