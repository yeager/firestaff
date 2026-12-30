/*
 * Saves a small hand-made world and loads it again, without game media.
 * Also guards the file format: the saved C structs are written as bytes, so
 * an older save stays readable only while they grow at the end.
 */
#include "memory_world_snapshot_pc34_compat.h"

#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static int failures;

#define CHECK(condition) \
    do { \
        if (!(condition)) { \
            printf("FAIL line %d: %s\n", __LINE__, #condition); \
            ++failures; \
        } \
    } while (0)

static void *zeroed(size_t count, size_t size)
{
    void *memory = calloc(count, size);
    if (!memory) {
        printf("FAIL: out of memory\n");
        exit(1);
    }
    return memory;
}

/* One map of 2 by 3 squares with a door, a creature group and a potion. */
static struct GameWorld_Compat *make_world(void)
{
    struct GameWorld_Compat *world =
        (struct GameWorld_Compat *)zeroed(1u, sizeof(*world));
    struct DungeonDatState_Compat *dungeon =
        (struct DungeonDatState_Compat *)zeroed(1u, sizeof(*dungeon));
    struct DungeonThings_Compat *things =
        (struct DungeonThings_Compat *)zeroed(1u, sizeof(*things));
    int i;

    dungeon->header.mapCount = 1;
    dungeon->maps = (struct DungeonMapDesc_Compat *)zeroed(1u, sizeof(*dungeon->maps));
    dungeon->maps[0].width = 2;
    dungeon->maps[0].height = 3;
    dungeon->dungeonColumnCount = 2;
    dungeon->columnsCumulativeSquareFirstThingCount =
        (unsigned short *)zeroed(2u, sizeof(unsigned short));
    dungeon->columnsCumulativeSquareFirstThingCount[1] = 1;
    dungeon->tiles = (struct DungeonMapTiles_Compat *)zeroed(1u, sizeof(*dungeon->tiles));
    dungeon->tiles[0].squareCount = 6;
    dungeon->tiles[0].squareData = (unsigned char *)zeroed(6u, 1u);
    for (i = 0; i < 6; ++i) dungeon->tiles[0].squareData[i] = (unsigned char)(0x20 + i);
    dungeon->loaded = 1;
    dungeon->tilesLoaded = 1;

    things->squareFirstThingCount = 2;
    things->squareFirstThings = (unsigned short *)zeroed(2u, sizeof(unsigned short));
    things->squareFirstThings[1] = 0x1000u;
    things->thingCounts[THING_TYPE_DOOR] = things->doorCount = 1;
    things->thingCounts[THING_TYPE_GROUP] = things->groupCount = 2;
    things->thingCounts[THING_TYPE_POTION] = things->potionCount = 1;
    things->doors = (struct DungeonDoor_Compat *)zeroed(1u, sizeof(*things->doors));
    things->groups = (struct DungeonGroup_Compat *)zeroed(2u, sizeof(*things->groups));
    things->potions = (struct DungeonPotion_Compat *)zeroed(1u, sizeof(*things->potions));
    for (i = 0; i < DUNGEON_THING_TYPE_COUNT; ++i) {
        if (things->thingCounts[i])
            things->rawThingData[i] = (unsigned char *)zeroed(
                (size_t)things->thingCounts[i], s_thingDataByteCount[i]);
    }
    things->groups[1].health[2] = 77;
    things->rawThingData[THING_TYPE_GROUP][20] = 0x5Au;
    things->loaded = 1;

    world->dungeon = dungeon;
    world->things = things;
    world->ownsDungeon = 1;
    world->dungeonFingerprint = 0x12345678u;
    world->gameTick = 4321u;
    world->timeline.nowTick = 4321u;
    world->masterRng.seed = 99u;
    world->party.championCount = 1;
    world->party.mapX = 1;
    world->party.champions[0].present = 1;
    memcpy(world->party.champions[0].name, "HALK    ", 8u);
    world->creatureAICount = 1;
    world->creatureAI[0].groupMapX = 1;
    return world;
}

static void release(struct GameWorld_Compat *world)
{
    F0883_WORLD_Free_Compat(world);
    free(world);
}

static void test_round_trip(void)
{
    struct GameWorld_Compat *world = make_world();
    struct GameWorld_Compat *base = make_world();
    struct GameWorld_Compat *loaded =
        (struct GameWorld_Compat *)zeroed(1u, sizeof(*loaded));
    struct PartyState_Compat party;
    unsigned char *bytes = NULL;
    unsigned char *again = NULL;
    size_t size = 0u;
    size_t againSize = 0u;
    int host = 5;
    int absent = 6;
    WorldSnapshotField field = {"host.value", &host, sizeof(host)};
    WorldSnapshotField other = {"host.absent", &absent, sizeof(absent)};

    /* What the player changed since the game began. */
    world->dungeon->tiles[0].squareData[4] = 0x85u;
    world->things->groups[1].health[2] = 12;
    world->things->rawThingData[THING_TYPE_GROUP][20] = 12u;
    world->gameTick = world->timeline.nowTick = 5000u;

    CHECK(WorldSnapshot_Write(world, &field, 1, &bytes, &size) == WORLD_SNAPSHOT_OK);
    if (!bytes) return;
    CHECK(WorldSnapshot_IsSnapshot(bytes, size));
    host = 0;
    CHECK(WorldSnapshot_Read(bytes, size, base, loaded, &field, 1) == WORLD_SNAPSHOT_OK);
    CHECK(host == 5);
    CHECK(loaded->gameTick == 5000u && loaded->masterRng.seed == 99u);
    CHECK(loaded->dungeon != base->dungeon && loaded->ownsDungeon);
    CHECK(loaded->dungeon->tiles[0].squareData[4] == 0x85u);
    CHECK(base->dungeon->tiles[0].squareData[4] == 0x24u);
    CHECK(loaded->things->groups[1].health[2] == 12);
    CHECK(loaded->things->rawThingData[THING_TYPE_GROUP][20] == 12u);
    CHECK(memcmp(&loaded->party, &world->party, sizeof(world->party)) == 0);
    CHECK(WorldSnapshot_Write(loaded, &field, 1, &again, &againSize) == WORLD_SNAPSHOT_OK);
    CHECK(size == againSize && again && memcmp(bytes, again, size) == 0);
    free(again);
    F0883_WORLD_Free_Compat(loaded);

    /* A field the file does not know keeps the value it had. */
    memset(loaded, 0, sizeof(*loaded));
    CHECK(WorldSnapshot_Read(bytes, size, NULL, loaded, &other, 1) == WORLD_SNAPSHOT_OK);
    CHECK(absent == 6 && loaded->things->groups[1].health[2] == 12);
    F0883_WORLD_Free_Compat(loaded);

    memset(&party, 0, sizeof(party));
    CHECK(WorldSnapshot_ReadParty(bytes, size, &party) == WORLD_SNAPSHOT_OK);
    CHECK(party.championCount == 1 && memcmp(party.champions[0].name, "HALK", 4u) == 0);
    free(bytes);
    free(loaded);
    release(base);
    release(world);
}

static void test_refusals(void)
{
    struct GameWorld_Compat *world = make_world();
    struct GameWorld_Compat *base = make_world();
    struct GameWorld_Compat *loaded =
        (struct GameWorld_Compat *)zeroed(1u, sizeof(*loaded));
    struct PartyState_Compat party;
    unsigned char *bytes = NULL;
    size_t size = 0u;
    size_t i;
    int host = 7;
    WorldSnapshotField field = {"host.value", &host, sizeof(host)};

    world->pc34NativeTimelineFault = 1;
    CHECK(WorldSnapshot_Write(world, NULL, 0, &bytes, &size) == WORLD_SNAPSHOT_ERROR_BUSY);
    world->pc34NativeTimelineFault = 0;
    CHECK(WorldSnapshot_Write(world, &field, 1, &bytes, &size) == WORLD_SNAPSHOT_OK);
    if (!bytes) return;
    host = 8;

    /* One flipped bit anywhere, or a cut file, is refused as a whole. */
    for (i = 0u; i < size; i += size / 61u + 1u) {
        bytes[i] ^= 0x10u;
        CHECK(WorldSnapshot_Read(bytes, size, base, loaded, &field, 1) < 0);
        CHECK(WorldSnapshot_ReadParty(bytes, size, &party) < 0);
        bytes[i] ^= 0x10u;
    }
    for (i = 0u; i < size; i += size / 31u + 1u)
        CHECK(WorldSnapshot_Read(bytes, i, base, loaded, &field, 1) < 0);
    CHECK(host == 8 && loaded->dungeon == NULL);

    bytes[8] = 2u;
    CHECK(WorldSnapshot_Read(bytes, size, base, loaded, NULL, 0) == WORLD_SNAPSHOT_ERROR_NEWER);
    bytes[8] = 1u;
    base->dungeonFingerprint ^= 1u;
    CHECK(WorldSnapshot_Read(bytes, size, base, loaded, NULL, 0) == WORLD_SNAPSHOT_ERROR_DUNGEON);
    CHECK(loaded->dungeon == NULL);
    free(bytes);
    free(loaded);
    release(base);
    release(world);
}

/* These structs are saved as bytes. If a number differs, saves made by an
 * earlier build would be misread: undo the change, or raise
 * WORLD_SNAPSHOT_FORMAT_VERSION and convert the older version on loading. Only
 * a struct that is its own field (PartyState, TimelineQueue) may grow at the
 * very end without that; then update the number here. */
static void test_saved_layout(void)
{
    static const struct {
        const char *name;
        size_t now;
        size_t saved;
    } layout[] = {
        {"ChampionState", sizeof(struct ChampionState_Compat), 744u},
        {"PartyState", sizeof(struct PartyState_Compat), 4440u},
        {"TimelineEvent", sizeof(struct TimelineEvent_Compat), 44u},
        {"TimelineQueue", sizeof(struct TimelineQueue_Compat), 30764u},
        {"CreatureAIState", sizeof(struct CreatureAIState_Compat), 76u},
        {"ProjectileInstance", sizeof(struct ProjectileInstance_Compat), 100u},
        {"ProjectileList", sizeof(struct ProjectileList_Compat), 6008u},
        {"ExplosionInstance", sizeof(struct ExplosionInstance_Compat), 72u},
        {"ExplosionList", sizeof(struct ExplosionList_Compat), 2312u},
        {"ChampionLifecycleState", sizeof(struct ChampionLifecycleState_Compat), 212u},
        {"RngState", sizeof(struct RngState_Compat), 4u},
        {"DungeonMapDesc", sizeof(struct DungeonMapDesc_Compat), 46u},
        {"DungeonDoor", sizeof(struct DungeonDoor_Compat), 8u},
        {"DungeonTextString", sizeof(struct DungeonTextString_Compat), 6u},
        {"DungeonTeleporter", sizeof(struct DungeonTeleporter_Compat), 10u},
        {"DungeonSensor", sizeof(struct DungeonSensor_Compat), 18u},
        {"DungeonGroup", sizeof(struct DungeonGroup_Compat), 18u},
        {"DungeonWeapon", sizeof(struct DungeonWeapon_Compat), 10u},
        {"DungeonArmour", sizeof(struct DungeonArmour_Compat), 8u},
        {"DungeonScroll", sizeof(struct DungeonScroll_Compat), 6u},
        {"DungeonPotion", sizeof(struct DungeonPotion_Compat), 6u},
        {"DungeonContainer", sizeof(struct DungeonContainer_Compat), 6u},
        {"DungeonJunk", sizeof(struct DungeonJunk_Compat), 6u},
        {"DungeonProjectile", sizeof(struct DungeonProjectile_Compat), 8u},
        {"DungeonExplosion", sizeof(struct DungeonExplosion_Compat), 6u},
        {"ChampionState.name", offsetof(struct ChampionState_Compat, name), 4u},
        {"ChampionState.inventory", offsetof(struct ChampionState_Compat, inventory), 186u},
        {"ChampionState.portraitBitmapValid", offsetof(struct ChampionState_Compat, portraitBitmapValid), 736u},
        {"PartyState.championCount", offsetof(struct PartyState_Compat, championCount), 2976u},
        {"PartyState.pc34PartyInfoBytes", offsetof(struct PartyState_Compat, pc34PartyInfoBytes), 4292u},
        {"TimelineQueue.nativePool", offsetof(struct TimelineQueue_Compat, nativePool), 22544u},
        {"TimelineEvent.aux4", offsetof(struct TimelineEvent_Compat, aux4), 40u},
        {"CreatureAIState.aspect", offsetof(struct CreatureAIState_Compat, aspect), 72u},
        {"ProjectileInstance.reserved3", offsetof(struct ProjectileInstance_Compat, reserved3), 96u},
        {"ExplosionInstance.reserved0", offsetof(struct ExplosionInstance_Compat, reserved0), 68u}
    };
    size_t i;
    for (i = 0u; i < sizeof(layout) / sizeof(layout[0]); ++i) {
        if (layout[i].now != layout[i].saved) {
            printf("FAIL layout of %s: %lu, saved games use %lu\n", layout[i].name,
                   (unsigned long)layout[i].now, (unsigned long)layout[i].saved);
            ++failures;
        }
    }
}

int main(void)
{
    test_round_trip();
    test_refusals();
    test_saved_layout();
    printf("%d failed\n", failures);
    return failures ? 1 : 0;
}
