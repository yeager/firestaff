#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "memory_tick_orchestrator_pc34_compat.h"
#include "dm1_v1_creature_ai_behavior_pc34_compat.h"
#include "dm1_v1_sound_pc34_compat.h"
#include "dm1_v1_teleporter_pit_pc34_compat.h"

static void test_sync_sensor_raw_record(struct DungeonThings_Compat* things,
                                        int sensorIndex);

static int build_world(struct GameWorld_Compat* world) {
    struct DungeonDatState_Compat* dungeon;
    struct DungeonThings_Compat* things;
    int i;

    memset(world, 0, sizeof(*world));
    if (!F0881_WORLD_InitDefault_Compat(world, 0xC006u)) return 0;

    dungeon = (struct DungeonDatState_Compat*)calloc(1, sizeof(*dungeon));
    things = (struct DungeonThings_Compat*)calloc(1, sizeof(*things));
    if (!dungeon || !things) {
        free(dungeon);
        free(things);
        return 0;
    }

    dungeon->loaded = 1;
    dungeon->tilesLoaded = 1;
    dungeon->header.mapCount = 1;
    dungeon->maps = (struct DungeonMapDesc_Compat*)calloc(1, sizeof(*dungeon->maps));
    dungeon->tiles = (struct DungeonMapTiles_Compat*)calloc(1, sizeof(*dungeon->tiles));
    dungeon->columnsCumulativeSquareFirstThingCount =
        (unsigned short*)calloc(3, sizeof(unsigned short));
    dungeon->dungeonColumnCount = 3;
    if (!dungeon->maps || !dungeon->tiles ||
        !dungeon->columnsCumulativeSquareFirstThingCount) goto fail;

    dungeon->maps[0].width = 3;
    dungeon->maps[0].height = 3;
    dungeon->maps[0].creatureTypeCount = 2;
    dungeon->maps[0].allowedCreatureTypes[0] = 0;
    dungeon->maps[0].allowedCreatureTypes[1] = 23;
    dungeon->tiles[0].squareCount = 9;
    dungeon->tiles[0].squareData = (unsigned char*)calloc(9, sizeof(unsigned char));
    if (!dungeon->tiles[0].squareData) goto fail;

    for (i = 0; i < 9; ++i) {
        dungeon->tiles[0].squareData[i] = (unsigned char)(DUNGEON_ELEMENT_CORRIDOR << 5);
    }
    dungeon->tiles[0].squareData[(1 * 3) + 1] |= DUNGEON_SQUARE_MASK_THING_LIST;
    dungeon->tiles[0].squareData[(2 * 3) + 1] |= DUNGEON_SQUARE_MASK_THING_LIST;
    dungeon->columnsCumulativeSquareFirstThingCount[0] = 0;
    dungeon->columnsCumulativeSquareFirstThingCount[1] = 0;
    dungeon->columnsCumulativeSquareFirstThingCount[2] = 1;

    things->loaded = 1;
    things->squareFirstThingCount = 2;
    things->squareFirstThings = (unsigned short*)calloc(2, sizeof(unsigned short));
    things->sensorCount = 3;
    things->thingCounts[THING_TYPE_SENSOR] = 3;
    things->sensors = (struct DungeonSensor_Compat*)calloc(3, sizeof(*things->sensors));
    things->rawThingData[THING_TYPE_SENSOR] = (unsigned char*)calloc(3, 8);
    things->groupCount = 1;
    things->thingCounts[THING_TYPE_GROUP] = 1;
    things->groups = (struct DungeonGroup_Compat*)calloc(1, sizeof(*things->groups));
    things->rawThingData[THING_TYPE_GROUP] = (unsigned char*)calloc(1, 16);
    if (!things->squareFirstThings || !things->sensors || !things->groups ||
        !things->rawThingData[THING_TYPE_SENSOR] ||
        !things->rawThingData[THING_TYPE_GROUP]) goto fail;

    things->squareFirstThings[0] = (unsigned short)((THING_TYPE_SENSOR << 10) | 0);
    things->squareFirstThings[1] = THING_ENDOFLIST;
    things->sensors[0].sensorType = 3;
    things->sensors[0].next = (unsigned short)((THING_TYPE_SENSOR << 10) | 1);
    things->sensors[1].sensorType = RUNTIME_SENSOR_TYPE_DISABLED;
    things->sensors[1].sensorData = 7;
    things->sensors[1].next = (unsigned short)((THING_TYPE_SENSOR << 10) | 2);
    things->sensors[2].sensorType = RUNTIME_SENSOR_TYPE_DISABLED;
    things->sensors[2].sensorData = 9;
    things->sensors[2].next = THING_ENDOFLIST;
    test_sync_sensor_raw_record(things, 0);
    test_sync_sensor_raw_record(things, 1);
    test_sync_sensor_raw_record(things, 2);
    things->groups[0].next = THING_NONE;
    things->rawThingData[THING_TYPE_GROUP][0] = 0xffu;
    things->rawThingData[THING_TYPE_GROUP][1] = 0xffu;
    things->rawThingData[THING_TYPE_GROUP][4] = 0u;

    world->dungeon = dungeon;
    world->things = things;
    world->ownsDungeon = 1;
    world->party.mapIndex = 0;
    world->partyMapIndex = 0;
    return 1;

fail:
    if (dungeon) {
        if (dungeon->tiles) free(dungeon->tiles[0].squareData);
        free(dungeon->columnsCumulativeSquareFirstThingCount);
        free(dungeon->maps);
        free(dungeon->tiles);
    }
    if (things) {
        free(things->squareFirstThings);
        free(things->sensors);
        free(things->rawThingData[THING_TYPE_SENSOR]);
        free(things->groups);
        free(things->rawThingData[THING_TYPE_GROUP]);
    }
    free(dungeon);
    free(things);
    return 0;
}

static int expect(int cond, const char* label) {
    if (!cond) {
        fprintf(stderr, "FAIL: %s\n", label);
        return 0;
    }
    return 1;
}

static void test_sync_group_raw_c04_type(
    struct DungeonThings_Compat* things,
    int groupIndex,
    int creatureType)
{
    unsigned char* raw;

    if (!things || !things->rawThingData[THING_TYPE_GROUP] ||
        groupIndex < 0 || groupIndex >= things->thingCounts[THING_TYPE_GROUP]) {
        return;
    }
    raw = things->rawThingData[THING_TYPE_GROUP] + groupIndex * 16;
    raw[4] = (unsigned char)(creatureType & 0xff);
}

static void test_sync_group_raw_c04_next(
    struct DungeonThings_Compat* things,
    int groupIndex,
    unsigned short next)
{
    unsigned char* raw;

    if (!things || !things->rawThingData[THING_TYPE_GROUP] ||
        groupIndex < 0 || groupIndex >= things->thingCounts[THING_TYPE_GROUP]) {
        return;
    }
    raw = things->rawThingData[THING_TYPE_GROUP] + groupIndex * 16;
    raw[0] = (unsigned char)(next & 0xffu);
    raw[1] = (unsigned char)((next >> 8) & 0xffu);
}

static void test_sync_group_raw_c04_record(
    struct DungeonThings_Compat* things,
    int groupIndex)
{
    struct DungeonGroup_Compat* group;
    unsigned char* raw;
    unsigned short bitfield;
    int i;

    if (!things || !things->groups || !things->rawThingData[THING_TYPE_GROUP] ||
        groupIndex < 0 || groupIndex >= things->groupCount ||
        groupIndex >= things->thingCounts[THING_TYPE_GROUP]) {
        return;
    }
    group = &things->groups[groupIndex];
    raw = things->rawThingData[THING_TYPE_GROUP] + groupIndex * 16;
    raw[0] = (unsigned char)(group->next & 0xffu);
    raw[1] = (unsigned char)((group->next >> 8) & 0xffu);
    raw[2] = (unsigned char)(group->slot & 0xffu);
    raw[3] = (unsigned char)((group->slot >> 8) & 0xffu);
    raw[4] = group->creatureType;
    raw[5] = group->cells;
    for (i = 0; i < 4; ++i) {
        raw[6 + i * 2] = (unsigned char)(group->health[i] & 0xffu);
        raw[7 + i * 2] = (unsigned char)((group->health[i] >> 8) & 0xffu);
    }
    bitfield = (unsigned short)(((unsigned short)(group->behavior & 0x0fu)) |
        ((unsigned short)(group->count & 0x03u) << 5) |
        ((unsigned short)(group->direction & 0x03u) << 8) |
        ((unsigned short)(group->doNotDiscard & 0x01u) << 10));
    raw[14] = (unsigned char)(bitfield & 0xffu);
    raw[15] = (unsigned char)((bitfield >> 8) & 0xffu);
}

static void test_sync_sensor_raw_record(struct DungeonThings_Compat* things,
                                        int sensorIndex)
{
    struct DungeonSensor_Compat* sensor;
    unsigned char* raw;
    unsigned short typeData;
    unsigned short common;

    if (!things || !things->sensors || !things->rawThingData[THING_TYPE_SENSOR] ||
        sensorIndex < 0 || sensorIndex >= things->sensorCount ||
        sensorIndex >= things->thingCounts[THING_TYPE_SENSOR]) {
        return;
    }
    sensor = &things->sensors[sensorIndex];
    raw = things->rawThingData[THING_TYPE_SENSOR] + sensorIndex * 8;
    typeData = (unsigned short)((sensor->sensorType & 0x7fu) |
        ((sensor->sensorData & 0x01ffu) << 7));
    common = (unsigned short)(((sensor->onceOnly & 1u) << 2) |
        ((sensor->effect & 3u) << 3) | ((sensor->revertEffect & 1u) << 5) |
        ((sensor->audible & 1u) << 6) | ((sensor->value & 0x0fu) << 7) |
        ((sensor->localEffect & 1u) << 11) |
        ((sensor->ornamentOrdinal & 0x0fu) << 12));
    raw[0] = (unsigned char)(sensor->next & 0xffu);
    raw[1] = (unsigned char)(sensor->next >> 8);
    raw[2] = (unsigned char)(typeData & 0xffu);
    raw[3] = (unsigned char)(typeData >> 8);
    raw[4] = (unsigned char)(common & 0xffu);
    raw[5] = (unsigned char)(common >> 8);
    /* DEFS.H SENSOR.Local MEDIA016 reserves low4 before Multiple:12. */
    raw[6] = (unsigned char)((sensor->localMultiple & 0x0fffu) << 4);
    raw[7] = (unsigned char)((sensor->localMultiple >> 4) & 0xffu);
}

static unsigned short test_next_thing(
    const struct DungeonThings_Compat* things,
    unsigned short thing)
{
    int type = THING_GET_TYPE(thing);
    int index = THING_GET_INDEX(thing);
    if (!things || thing == THING_NONE || thing == THING_ENDOFLIST) return THING_NONE;
    switch (type) {
    case THING_TYPE_SENSOR:
        return (index < things->sensorCount) ? things->sensors[index].next : THING_NONE;
    case THING_TYPE_GROUP:
        return (index < things->groupCount) ? things->groups[index].next : THING_NONE;
    case THING_TYPE_WEAPON:
        return (index < things->weaponCount) ? things->weapons[index].next : THING_NONE;
    case THING_TYPE_ARMOUR:
        return (index < things->armourCount) ? things->armours[index].next : THING_NONE;
    case THING_TYPE_JUNK:
        return (index < things->junkCount) ? things->junks[index].next : THING_NONE;
    case THING_TYPE_PROJECTILE:
        return (index < things->projectileCount) ? things->projectiles[index].next : THING_NONE;
    default:
        return THING_NONE;
    }
}

static int test_count_chain_type(
    const struct DungeonThings_Compat* things,
    unsigned short first,
    int type)
{
    unsigned short thing = first;
    int count = 0;
    int safety = 0;
    while (thing != THING_NONE && thing != THING_ENDOFLIST && safety++ < 64) {
        if ((int)THING_GET_TYPE(thing) == type) ++count;
        thing = test_next_thing(things, thing);
    }
    return count;
}

static int test_allocate_unused_junk_pool(
    struct GameWorld_Compat* world,
    int count)
{
    int i;
    if (!world || !world->things || count <= 0) return 0;
    world->things->junks =
        (struct DungeonJunk_Compat*)calloc((size_t)count, sizeof(*world->things->junks));
    world->things->rawThingData[THING_TYPE_JUNK] =
        (unsigned char*)calloc((size_t)count, 4);
    if (!world->things->junks || !world->things->rawThingData[THING_TYPE_JUNK]) {
        free(world->things->junks);
        free(world->things->rawThingData[THING_TYPE_JUNK]);
        world->things->junks = NULL;
        world->things->rawThingData[THING_TYPE_JUNK] = NULL;
        return 0;
    }
    world->things->junkCount = count;
    world->things->thingCounts[THING_TYPE_JUNK] = count;
    for (i = 0; i < count; ++i) {
        world->things->junks[i].next = THING_NONE;
        world->things->rawThingData[THING_TYPE_JUNK][i * 4] = 0xffu;
        world->things->rawThingData[THING_TYPE_JUNK][i * 4 + 1] = 0xffu;
    }
    return 1;
}

static int rebuild_as_two_map_remote_reclaim_world(
    struct GameWorld_Compat* world)
{
    struct DungeonMapDesc_Compat* maps;
    struct DungeonMapTiles_Compat* tiles;
    unsigned char* map0;
    unsigned char* map1;
    unsigned short* squareFirstThings;
    unsigned short* columns;
    int i;

    if (!world || !world->dungeon || !world->things) return 0;
    free(world->dungeon->tiles[0].squareData);
    free(world->dungeon->maps);
    free(world->dungeon->tiles);
    free(world->dungeon->columnsCumulativeSquareFirstThingCount);
    free(world->things->squareFirstThings);

    maps = (struct DungeonMapDesc_Compat*)calloc(2, sizeof(*maps));
    tiles = (struct DungeonMapTiles_Compat*)calloc(2, sizeof(*tiles));
    map0 = (unsigned char*)calloc(9, sizeof(unsigned char));
    map1 = (unsigned char*)calloc(9, sizeof(unsigned char));
    squareFirstThings = (unsigned short*)calloc(1, sizeof(unsigned short));
    columns = (unsigned short*)calloc(6, sizeof(unsigned short));
    if (!maps || !tiles || !map0 || !map1 || !squareFirstThings || !columns) {
        free(maps);
        free(tiles);
        free(map0);
        free(map1);
        free(squareFirstThings);
        free(columns);
        return 0;
    }

    for (i = 0; i < 9; ++i) {
        map0[i] = (unsigned char)(DUNGEON_ELEMENT_CORRIDOR << 5);
        map1[i] = (unsigned char)(DUNGEON_ELEMENT_CORRIDOR << 5);
    }
    /* A sensor-free candidate on map 1 is outside the party map, so both
     * I34E F0165 source exclusions admit it. */
    map1[0] |= DUNGEON_SQUARE_MASK_THING_LIST;
    maps[0].width = 3;
    maps[0].height = 3;
    maps[1].width = 3;
    maps[1].height = 3;
    tiles[0].squareCount = 9;
    tiles[0].squareData = map0;
    tiles[1].squareCount = 9;
    tiles[1].squareData = map1;
    columns[0] = 0;
    columns[1] = 0;
    columns[2] = 0;
    columns[3] = 0;
    columns[4] = 1;
    columns[5] = 1;

    world->dungeon->header.mapCount = 2;
    world->dungeon->maps = maps;
    world->dungeon->tiles = tiles;
    world->dungeon->columnsCumulativeSquareFirstThingCount = columns;
    world->dungeon->dungeonColumnCount = 6;
    world->things->squareFirstThingCount = 1;
    world->things->squareFirstThings = squareFirstThings;
    world->things->squareFirstThings[0] = THING_ENDOFLIST;
    world->party.mapIndex = 0;
    world->partyMapIndex = 0;
    world->party.mapX = 0;
    world->party.mapY = 0;
    return 1;
}

static int test_f0186_junk_bones_reserve_and_reclamation_rng(void)
{
    struct GameWorld_Compat world;
    struct RngState_Compat expected;
    unsigned char* raw;
    unsigned short dropped;
    int soundId = -1;
    int i;
    int materialized;
    int expectedDrops = 1;
    int actualNext;
    int expectedNext;
    int ok = 1;

    if (!build_world(&world)) {
        fprintf(stderr, "FAIL: build_world F0186 F0166/F0165 pool case\n");
        return 1;
    }
    ok &= expect(rebuild_as_two_map_remote_reclaim_world(&world),
                 "build remote sensor-free F0165 reclaim fixture");
    ok &= expect(test_allocate_unused_junk_pool(&world, 4),
                 "allocate one ordinary junk slot plus three bones reserves");
    if (!world.things->junks || !world.things->rawThingData[THING_TYPE_JUNK]) {
        F0883_WORLD_Free_Compat(&world);
        return 1;
    }

    /* F0165 finds this live junk when F0166 has only the three reserved bone
     * records left. The fixture keeps F0267's source square free of sensors so
     * the expected RNG sequence isolates allocation and cell draws. */
    world.things->junks[0].next = THING_ENDOFLIST;
    world.things->junks[0].type = 25;
    raw = world.things->rawThingData[THING_TYPE_JUNK];
    raw[0] = 0xfeu;
    raw[1] = 0xffu;
    raw[2] = 25u;
    raw[3] = 0u;
    world.things->squareFirstThings[0] =
        (unsigned short)((THING_TYPE_JUNK << 10) | 0u);

    F0730_COMBAT_RngInit_Compat(&world.masterRng, 0xF0186u);
    expected = world.masterRng;
    /* GROUP.C F0186 has eight mandatory dragon steaks, then two optional
     * entries. One eligible remote junk record is reclaimed for the first
     * drop. That drop lands near the party, so I34E F0165 will not reclaim it
     * for the remaining entries. */
    (void)F0732_COMBAT_RngRandom_Compat(&expected, 4);
    for (i = 0; i < 2; ++i) {
        /* Optional decisions still run, but allocation failures skip cells. */
        (void)F0732_COMBAT_RngRandom_Compat(&expected, 2);
    }

    materialized = F0186_GROUP_MaterializeFixedDropsOnWorld_Compat(
        &world, DM1_CREATURE_TYPE_RED_DRAGON,
        DM1_SINGLE_CENTERED_CREATURE_CELL, 0, 0, 0, &soundId);
    ok &= expect(materialized == expectedDrops,
                 "F0186 reclaims one eligible remote junk record");
    ok &= expect(world.masterRng.seed == expected.seed,
                 "near-party exclusion prevents repeated F0165 reuse and preserves RNG order");
    actualNext = F0732_COMBAT_RngRandom_Compat(&world.masterRng, 4);
    expectedNext = F0732_COMBAT_RngRandom_Compat(&expected, 4);
    ok &= expect(actualNext == expectedNext,
                 "post-drop random decision follows reclaimed F0186 stream");

    dropped = F0511_DUNGEON_GetSquareFirstThing_Compat(
        world.dungeon, world.things, 0, 0, 0);
    ok &= expect(THING_GET_TYPE(dropped) == THING_TYPE_JUNK &&
                 THING_GET_INDEX(dropped) == 0,
                 "reclaimed slot is linked once on the final destination square");
    ok &= expect(test_count_chain_type(world.things, dropped,
                                      THING_TYPE_JUNK) == 1,
                 "F0165 leaves the single reclaimed floor record owned once");
    ok &= expect(world.things->junks[0].type == 36 &&
                 world.things->junks[0].next == THING_ENDOFLIST &&
                 (raw[2] & 0x7fu) == 36u && raw[0] == 0xfeu && raw[1] == 0xffu,
                 "reclaimed junk raw and decoded data match final F0186 item");
    ok &= expect(world.things->junks[1].next == THING_NONE &&
                 world.things->junks[2].next == THING_NONE &&
                 world.things->junks[3].next == THING_NONE &&
                 raw[4] == 0xffu && raw[8] == 0xffu && raw[12] == 0xffu,
                 "F0166 retains the final three junk records for champion bones");
    ok &= expect(F0511_DUNGEON_GetSquareFirstThing_Compat(
                     world.dungeon, world.things, 1, 0, 0) == THING_ENDOFLIST,
                 "F0165 removes the reclaimed object from its old square");
    ok &= expect(soundId == DM1_SND_WOODEN_THUD,
                 "red dragon fixed junk keeps F0186 wooden sound classification");

    F0883_WORLD_Free_Compat(&world);
    return ok ? 0 : 1;
}

static int test_f0186_junk_bones_reserve_exhaustion_rng(void)
{
    struct GameWorld_Compat world;
    struct RngState_Compat expected;
    unsigned char* raw;
    unsigned short oldThing = (unsigned short)((THING_TYPE_JUNK << 10) | 0u);
    int soundId = -1;
    int actualNext;
    int expectedNext;
    int ok = 1;

    if (!build_world(&world)) {
        fprintf(stderr, "FAIL: build_world F0186 exhausted F0166 pool\n");
        return 1;
    }
    ok &= expect(test_allocate_unused_junk_pool(&world, 4),
                 "allocate exhausted junk pool with three bones reserves");
    if (!world.things->junks || !world.things->rawThingData[THING_TYPE_JUNK]) {
        F0883_WORLD_Free_Compat(&world);
        return 1;
    }

    /* The only ordinary slot is explicitly protected, so source F0165 cannot
     * reclaim it. The final three records remain unavailable to ordinary
     * junk requests as champion-bones reserve. */
    world.things->junks[0].next = THING_ENDOFLIST;
    world.things->junks[0].type = 25;
    world.things->junks[0].doNotDiscard = 1;
    raw = world.things->rawThingData[THING_TYPE_JUNK];
    raw[0] = 0xfeu;
    raw[1] = 0xffu;
    raw[2] = (unsigned char)(25u | 0x80u);
    raw[3] = 0u;
    world.things->squareFirstThings[1] = oldThing;

    F0730_COMBAT_RngInit_Compat(&world.masterRng, 0xF0166u);
    expected = world.masterRng;
    (void)F0732_COMBAT_RngRandom_Compat(&expected, 2);
    (void)F0732_COMBAT_RngRandom_Compat(&expected, 2);

    ok &= expect(F0186_GROUP_MaterializeFixedDropsOnWorld_Compat(
                     &world, DM1_CREATURE_TYPE_RED_DRAGON,
                     DM1_SINGLE_CENTERED_CREATURE_CELL, 0, 0, 0,
                     &soundId) == 0,
                 "F0186 leaves protected junk untouched when ordinary pool is exhausted");
    ok &= expect(world.masterRng.seed == expected.seed,
                 "F0166 allocation failures skip all cell RNG draws");
    actualNext = F0732_COMBAT_RngRandom_Compat(&world.masterRng, 4);
    expectedNext = F0732_COMBAT_RngRandom_Compat(&expected, 4);
    ok &= expect(actualNext == expectedNext,
                 "post-exhaustion random decision follows optional-drop stream");
    ok &= expect(F0511_DUNGEON_GetSquareFirstThing_Compat(
                     world.dungeon, world.things, 0, 0, 0) == THING_ENDOFLIST &&
                 F0511_DUNGEON_GetSquareFirstThing_Compat(
                     world.dungeon, world.things, 0, 2, 1) == oldThing,
                 "pool exhaustion publishes no drop and retains protected source");
    ok &= expect(world.things->junks[0].doNotDiscard &&
                 world.things->junks[0].next == THING_ENDOFLIST &&
                 (raw[2] & 0x80u) != 0,
                 "protected junk raw and decoded ownership remains intact");
    ok &= expect(world.things->junks[1].next == THING_NONE &&
                 world.things->junks[2].next == THING_NONE &&
                 world.things->junks[3].next == THING_NONE &&
                 soundId == DM1_SND_WOODEN_THUD,
                 "F0166 preserves bones reserve and F0186 sound on exhaustion");

    F0883_WORLD_Free_Compat(&world);
    return ok ? 0 : 1;
}

static int test_f0209_active_group_aspect_persists_between_c38_c33(void) {
    struct GameWorld_Compat world;
    struct TickInput_Compat input;
    struct TickResult_Compat result;
    struct TimelineEvent_Compat event;
    int ok = 1;

    if (!build_world(&world)) {
        fprintf(stderr, "FAIL: build_world F0209 aspect persistence\n");
        return 1;
    }

    /* ReDMCSB GROUP.C F0179/F0209: C38 marks the attacking creature in
     * ACTIVE_GROUP::Aspect. C33 passes the existing attack bit back to F0179;
     * it remains set while the group is still attacking. */
    world.party.mapX = 1;
    world.party.mapY = 2;
    world.things->groups[0].next = THING_ENDOFLIST;
    world.things->groups[0].creatureType = 0;
    world.things->groups[0].count = 0;
    world.things->groups[0].cells = RUNTIME_GROUP_CELLS_SINGLE_CENTERED;
    world.things->groups[0].behavior = DM1_BEHAVIOR_ATTACK;
    world.things->groups[0].health[0] = 100;
    test_sync_group_raw_c04_record(world.things, 0);
    world.things->squareFirstThings[0] = (unsigned short)((THING_TYPE_GROUP << 10) | 0);

    world.creatureAICount = 1;
    memset(&world.creatureAI[0], 0, sizeof(world.creatureAI[0]));
    world.creatureAI[0].reserved0 = 0;
    world.creatureAI[0].stateKind = AI_STATE_ATTACK;
    world.creatureAI[0].creatureType = 0;
    world.creatureAI[0].groupMapIndex = 0;
    world.creatureAI[0].groupMapX = 1;
    world.creatureAI[0].groupMapY = 1;
    world.creatureAI[0].groupCells = RUNTIME_GROUP_CELLS_SINGLE_CENTERED;
    world.creatureAI[0].lastSeenPartyTick = 0;
    world.pc34ActiveGroupSourceCount = 1;
    world.pc34ActiveGroupDirections[0] = 2;
    F0730_COMBAT_RngInit_Compat(&world.masterRng, 1u);

    memset(&input, 0, sizeof(input));
    memset(&result, 0, sizeof(result));
    memset(&event, 0, sizeof(event));
    event.kind = TIMELINE_EVENT_CREATURE_REACTION;
    event.fireAtTick = world.gameTick;
    event.mapIndex = 0;
    event.mapX = 1;
    event.mapY = 1;
    event.aux0 = 0;
    event.aux1 = 0;
    event.aux2 = DM1_EVENT_UPDATE_BEHAVIOR_CREATURE_0;
    event.aux3 = 0;
    event.aux4 = 0x100;
    ok &= expect(F0721_TIMELINE_Schedule_Compat(&world.timeline, &event) == 1,
                 "schedule F0209 C38 active-group aspect event");
    ok &= expect(F0884_ORCH_AdvanceOneTick_Compat(&world, &input, &result) == ORCH_OK,
                 "dispatch F0209 C38 active-group aspect event");
    ok &= expect((world.creatureAI[0].aspect[0] & 0x80u) != 0u,
                 "F0209 C38 persists ACTIVE_GROUP attack aspect bit");

    memset(&result, 0, sizeof(result));
    memset(&event, 0, sizeof(event));
    event.kind = TIMELINE_EVENT_CREATURE_REACTION;
    event.fireAtTick = world.gameTick;
    event.mapIndex = 0;
    event.mapX = 1;
    event.mapY = 1;
    event.aux0 = 0;
    event.aux1 = 0;
    event.aux2 = DM1_EVENT_UPDATE_ASPECT_CREATURE_0;
    event.aux3 = 4;
    event.aux4 = 0x100;
    ok &= expect(F0721_TIMELINE_Schedule_Compat(&world.timeline, &event) == 1,
                 "schedule F0209 C33 active-group aspect event");
    ok &= expect(F0884_ORCH_AdvanceOneTick_Compat(&world, &input, &result) == ORCH_OK,
                 "dispatch F0209 C33 active-group aspect event");
    ok &= expect((world.creatureAI[0].aspect[0] & 0x80u) != 0u,
                 "F0209 C33 preserves ACTIVE_GROUP attack aspect while attacking");

    /* GROUP.C F0209:2051-2075 hands C32 to F0179 with the group-wide
     * creature index.  Use the existing raw C04 record, now containing two
     * live slots, so this dispatch cannot succeed by clearing only C33's
     * individual creature. */
    world.things->groups[0].count = 1;
    test_sync_group_raw_c04_record(world.things, 0);
    world.creatureAI[0].aspect[0] = 0x80;
    world.creatureAI[0].aspect[1] = 0xc0;
    memset(&result, 0, sizeof(result));
    memset(&event, 0, sizeof(event));
    event.kind = TIMELINE_EVENT_CREATURE_REACTION;
    event.fireAtTick = world.gameTick;
    event.mapIndex = 0;
    event.mapX = 1;
    event.mapY = 1;
    event.aux0 = 0;
    event.aux1 = 0;
    event.aux2 = DM1_EVENT_UPDATE_ASPECT_GROUP;
    ok &= expect(F0721_TIMELINE_Schedule_Compat(&world.timeline, &event) == 1,
                 "schedule F0209 C32 raw active-group aspect event");
    ok &= expect(F0884_ORCH_AdvanceOneTick_Compat(&world, &input, &result) == ORCH_OK,
                 "dispatch F0209 C32 raw active-group aspect event");
    ok &= expect((world.creatureAI[0].aspect[0] & 0x80u) == 0u &&
                 (world.creatureAI[0].aspect[1] & 0x80u) == 0u,
                 "F0209 C32 applies F0179 non-attack aspect update to all live slots");

    F0883_WORLD_Free_Compat(&world);
    return ok ? 0 : 1;
}

static int test_f0209_c33_c36_require_source_timeline_ticks(void) {
    struct GameWorld_Compat world;
    struct TickInput_Compat input;
    struct TickResult_Compat result;
    struct TimelineEvent_Compat event;
    uint32_t rngBefore;
    static const int expectedAspectDelay[4] = { 2, 3, 2, 2 };
    int eventType;
    int ok = 1;

    if (!build_world(&world)) {
        fprintf(stderr, "FAIL: build_world F0209 C33-C36 source ticks\n");
        return 1;
    }

    world.party.mapX = 1;
    world.party.mapY = 2;
    world.things->groups[0].next = THING_ENDOFLIST;
    world.things->groups[0].creatureType = 0;
    world.things->groups[0].count = 3;
    world.things->groups[0].cells = RUNTIME_GROUP_CELLS_SINGLE_CENTERED;
    world.things->groups[0].behavior = DM1_BEHAVIOR_ATTACK;
    world.things->groups[0].health[0] = 100;
    world.things->groups[0].health[1] = 100;
    world.things->groups[0].health[2] = 100;
    world.things->groups[0].health[3] = 100;
    test_sync_group_raw_c04_record(world.things, 0);
    world.things->squareFirstThings[0] =
        (unsigned short)((THING_TYPE_GROUP << 10) | 0);

    world.creatureAICount = 1;
    memset(&world.creatureAI[0], 0, sizeof(world.creatureAI[0]));
    world.creatureAI[0].reserved0 = 0;
    world.creatureAI[0].stateKind = AI_STATE_ATTACK;
    world.creatureAI[0].creatureType = 0;
    world.creatureAI[0].groupMapIndex = 0;
    world.creatureAI[0].groupMapX = 1;
    world.creatureAI[0].groupMapY = 1;
    world.creatureAI[0].groupCells = RUNTIME_GROUP_CELLS_SINGLE_CENTERED;
    world.creatureAI[0].aspect[1] = 0x80;
    world.pc34ActiveGroupSourceCount = 1;
    world.pc34ActiveGroupDirections[0] = 2;
    F0730_COMBAT_RngInit_Compat(&world.masterRng, 7u);
    memset(&input, 0, sizeof(input));

    /* The C04 and ACTIVE_GROUP receipts alone do not admit a hand-built
     * C33-C36 record: GROUP.C F0208 supplies EVENT.C.Ticks first. */
    rngBefore = world.masterRng.seed;
    memset(&event, 0, sizeof(event));
    event.kind = TIMELINE_EVENT_CREATURE_REACTION;
    event.fireAtTick = world.gameTick;
    event.mapIndex = 0;
    event.mapX = 1;
    event.mapY = 1;
    event.aux0 = 0;
    event.aux1 = 0;
    event.aux2 = DM1_EVENT_UPDATE_ASPECT_CREATURE_0 + 1;
    ok &= expect(F0721_TIMELINE_Schedule_Compat(&world.timeline, &event) == 1,
                 "schedule unmarked F0209 C34 record");
    memset(&result, 0, sizeof(result));
    ok &= expect(F0884_ORCH_AdvanceOneTick_Compat(&world, &input, &result) == ORCH_OK,
                 "consume unmarked F0209 C34 record");
    ok &= expect(world.creatureAI[0].aspect[1] == 0x80 &&
                     world.masterRng.seed == rngBefore && world.timeline.count == 0,
                 "unmarked F0209 C34 cannot mutate active group or create a timeline handoff");

    for (eventType = DM1_EVENT_UPDATE_ASPECT_CREATURE_0;
         eventType <= DM1_EVENT_UPDATE_ASPECT_CREATURE_3;
         ++eventType) {
        int creatureIndex = eventType - DM1_EVENT_UPDATE_ASPECT_CREATURE_0;
        int nextIndex = -1;

        world.creatureAI[0].aspect[creatureIndex] = 0x80;
        memset(&event, 0, sizeof(event));
        event.kind = TIMELINE_EVENT_CREATURE_REACTION;
        event.fireAtTick = world.gameTick;
        event.mapIndex = 0;
        event.mapX = 1;
        event.mapY = 1;
        event.aux0 = 0;
        event.aux1 = 0;
        event.aux2 = eventType;
        event.aux3 = 4;
        event.aux4 = 0x100;
        ok &= expect(F0721_TIMELINE_Schedule_Compat(&world.timeline, &event) == 1,
                     "schedule source-marked F0209 C33-C36 record");
        memset(&result, 0, sizeof(result));
        ok &= expect(F0884_ORCH_AdvanceOneTick_Compat(&world, &input, &result) == ORCH_OK,
                     "dispatch source-marked F0209 C33-C36 record");
        for (nextIndex = 0; nextIndex < world.timeline.count; ++nextIndex) {
            if (world.timeline.events[nextIndex].kind ==
                    TIMELINE_EVENT_CREATURE_REACTION &&
                world.timeline.events[nextIndex].aux2 == eventType) {
                break;
            }
        }
        /* GROUP.C F0209:2457-2463 adds incoming C.Ticks to the behavior
         * deadline only. F0208:1827-1833 publishes the earlier F0179 aspect
         * event and retains the remaining delay to the C38-C41 deadline.
         * This seed's exact F0179 delays are 2,3,2,2; behavior is due at +4. */
        ok &= expect(world.timeline.count == 1 && nextIndex < world.timeline.count &&
                         (world.timeline.events[nextIndex].aux4 & 0x100) != 0 &&
                         world.timeline.events[nextIndex].aux2 == eventType &&
                         world.timeline.events[nextIndex].fireAtTick ==
                             event.fireAtTick + (uint32_t)expectedAspectDelay[creatureIndex] &&
                         world.timeline.events[nextIndex].aux3 ==
                             4 - expectedAspectDelay[creatureIndex],
                     "F0209 C33-C36 preserves the earlier F0179 aspect and deferred C38-C41 deadline");
        world.timeline.count = 0;
    }

    F0883_WORLD_Free_Compat(&world);
    return ok ? 0 : 1;
}

static int test_f0207_c38_creature_projectile_has_runtime_receipt(void) {
    int seed;

    /* GROUP.C F0209 C38 reaches F0207, which calls PROJEXPL.C F0212.
     * Search a bounded deterministic seed set because the PC 3.4 attack
     * gate and the adjacent-caster ranged/melee choice both consume RNG. */
    for (seed = 1; seed <= 128; ++seed) {
        struct GameWorld_Compat world;
        struct TickInput_Compat input;
        struct TickResult_Compat result;
        struct TimelineEvent_Compat event;
        int i;
        int sawReceipt = 0;

        if (!build_world(&world)) return 1;
        /* F0212 allocates a genuine C14-layout free record, not only a
         * host projectile-list slot. This bounded RAM fixture supplies it. */
        world.things->projectiles = calloc(1, sizeof(*world.things->projectiles));
        world.things->rawThingData[THING_TYPE_PROJECTILE] = calloc(1, 8);
        if (!world.things->projectiles ||
            !world.things->rawThingData[THING_TYPE_PROJECTILE]) {
            F0883_WORLD_Free_Compat(&world);
            return 1;
        }
        world.things->projectileCount = 1;
        world.things->thingCounts[THING_TYPE_PROJECTILE] = 1;
        world.things->projectiles[0].next = THING_NONE;
        world.things->rawThingData[THING_TYPE_PROJECTILE][0] = 0xff;
        world.things->rawThingData[THING_TYPE_PROJECTILE][1] = 0xff;
        memset(&input, 0, sizeof(input));
        memset(&result, 0, sizeof(result));
        memset(&event, 0, sizeof(event));
        world.party.mapIndex = 0;
        world.partyMapIndex = 0;
        world.party.mapX = 1;
        world.party.mapY = 2;
        world.party.championCount = 1;
        world.party.champions[0].present = 1;
        world.party.champions[0].hp.current = 1000;
        world.party.champions[0].hp.maximum = 1000;
        world.party.champions[0].cell = 0;
        world.things->groups[0].next = THING_ENDOFLIST;
        world.things->groups[0].creatureType = 23; /* Lord Chaos */
        test_sync_group_raw_c04_type(world.things, 0, 23);
        test_sync_group_raw_c04_next(world.things, 0, THING_ENDOFLIST);
        world.things->groups[0].count = 0;
        world.things->groups[0].cells = RUNTIME_GROUP_CELLS_SINGLE_CENTERED;
        world.things->groups[0].behavior = DM1_BEHAVIOR_ATTACK;
        world.things->groups[0].health[0] = 1000;
        /* F0209 requires a complete C04 and ACTIVE_GROUP receipt, not
         * just decoded type/next. Face south toward the party so C38
         * reaches F0207 instead of its two-tick turn/retry branch. */
        test_sync_group_raw_c04_record(world.things, 0);
        world.things->squareFirstThings[0] = (unsigned short)(THING_TYPE_GROUP << 10);
        world.pc34ActiveGroupSourceCount = 1;
        world.pc34ActiveGroupDirections[0] = 2;
        world.creatureAICount = 1;
        world.creatureAI[0].reserved0 = 0; /* C04 owner identity. */
        world.creatureAI[0].stateKind = AI_STATE_ATTACK;
        world.creatureAI[0].creatureType = 23;
        world.creatureAI[0].groupMapIndex = 0;
        world.creatureAI[0].groupMapX = 1;
        world.creatureAI[0].groupMapY = 1;
        world.creatureAI[0].groupCells = RUNTIME_GROUP_CELLS_SINGLE_CENTERED;
        world.gameTick = 300; /* Distinguish an attack write from initial zero. */
        F0730_COMBAT_RngInit_Compat(&world.masterRng, (uint32_t)seed);

        event.kind = TIMELINE_EVENT_CREATURE_REACTION;
        event.fireAtTick = world.gameTick;
        event.mapIndex = 0;
        event.mapX = 1;
        event.mapY = 1;
        event.aux0 = 0;
        event.aux1 = 23;
        event.aux2 = DM1_EVENT_UPDATE_BEHAVIOR_CREATURE_0;
        if (F0721_TIMELINE_Schedule_Compat(&world.timeline, &event) == 1 &&
            F0884_ORCH_AdvanceOneTick_Compat(&world, &input, &result) == ORCH_OK) {
            for (i = 0; i < result.emissionCount; ++i) {
                if (result.emissions[i].kind == EMIT_CREATURE_ATTACK &&
                    result.emissions[i].payload[0] == 0 &&
                    result.emissions[i].payload[1] == 0 &&
                    result.emissions[i].payload[2] >= 0 &&
                    result.emissions[i].payload[3] == 1) {
                    sawReceipt = 1;
                }
            }
            if (sawReceipt && world.projectiles.count == 1 &&
                world.projectiles.entries[0].ownerKind == PROJECTILE_OWNER_CREATURE &&
                world.projectiles.entries[0].ownerIndex == 0 &&
                world.timeline.count >= 1) {
                /* The orchestrator increments gameTick after dispatch. */
                if (world.lifecycle.lastCreatureAttackTime != event.fireAtTick) {
                    fprintf(stderr, "FAIL: F0207 GROUP.C:1691 must publish attack time before projectile creation\n");
                    F0883_WORLD_Free_Compat(&world);
                    return 1;
                }
                F0883_WORLD_Free_Compat(&world);
                return 0;
            }
        }
        F0883_WORLD_Free_Compat(&world);
    }
    fprintf(stderr, "FAIL: F0207 C38 projectile runtime receipt (complete C04/ACTIVE_GROUP/C14 fixture)\n");
    return 1;
}

static int test_lord_chaos_adjacent_random_retry(void) {
    struct GameWorld_Compat world;
    struct TickInput_Compat input;
    struct TickResult_Compat result;
    struct TimelineEvent_Compat event;
    struct DungeonGroup_Compat* group;
    int ok = 1;
    int rc;

    if (!build_world(&world)) {
        fprintf(stderr, "FAIL: build_world Lord Chaos retry\n");
        return 1;
    }

    if (!world.things->groups || world.things->groupCount < 1) {
        world.things->groups = (struct DungeonGroup_Compat*)calloc(1, sizeof(*world.things->groups));
        world.things->groupCount = 1;
        world.things->thingCounts[THING_TYPE_GROUP] = 1;
    }
    if (!world.things->groups) {
        F0883_WORLD_Free_Compat(&world);
        fprintf(stderr, "FAIL: allocate Lord Chaos group\n");
        return 1;
    }
    group = &world.things->groups[0];
    group->next = THING_ENDOFLIST;
    group->slot = THING_ENDOFLIST;
    group->creatureType = 23;
    group->cells = RUNTIME_GROUP_CELLS_SINGLE_CENTERED;
    group->health[0] = 10000;
    {
        unsigned short* expanded = (unsigned short*)realloc(
            world.things->squareFirstThings, 3u * sizeof(unsigned short));
        if (!expanded) { F0883_WORLD_Free_Compat(&world); return 1; }
        world.things->squareFirstThings = expanded;
        expanded[2] = THING_NONE;
        world.things->squareFirstThingCount = 3;
        world.dungeon->header.squareFirstThingCount = 3;
    }

    /* F0163 links a source C04 record, so keep the raw owner in sync with
     * the decoded group used by the deferred-move fixture. */
    if (!world.things->rawThingData[THING_TYPE_GROUP]) {
        world.things->rawThingData[THING_TYPE_GROUP] =
            (unsigned char*)calloc(1, 16u);
    }
    if (!world.things->rawThingData[THING_TYPE_GROUP]) {
        F0883_WORLD_Free_Compat(&world);
        return 1;
    }
    {
        unsigned char* raw = world.things->rawThingData[THING_TYPE_GROUP];
        raw[0] = raw[2] = 0xfe; raw[1] = raw[3] = 0xff;
        raw[4] = 23; raw[5] = RUNTIME_GROUP_CELLS_SINGLE_CENTERED;
        raw[6] = 0x10; raw[7] = 0x27;
    }

    memset(&input, 0, sizeof(input));
    memset(&result, 0, sizeof(result));
    memset(&event, 0, sizeof(event));
    world.party.mapX = 1;
    world.party.mapY = 1;
    F0730_COMBAT_RngInit_Compat(&world.masterRng, 2u);

    event.kind = TIMELINE_EVENT_MOVE_GROUP_SILENT;
    event.fireAtTick = world.gameTick;
    event.mapIndex = 0;
    event.mapX = 1;
    event.mapY = 1;
    event.aux0 = 0;

    ok &= expect(F0721_TIMELINE_Schedule_Compat(&world.timeline, &event) == 1,
                 "schedule Lord Chaos blocked event60 retry");
    rc = F0884_ORCH_AdvanceOneTick_Compat(&world, &input, &result);
    ok &= expect(rc == ORCH_OK, "advance Lord Chaos blocked event60 retry");
    ok &= expect(world.things->squareFirstThings[0] == (unsigned short)((THING_TYPE_SENSOR << 10) | 0),
                 "Lord Chaos retry leaves original blocked square chain untouched");
    ok &= expect(world.things->squareFirstThings[1] == (unsigned short)((THING_TYPE_GROUP << 10) | 0),
                 "Lord Chaos random adjacent retry links group to allowed south square");
    ok &= expect(world.things->groups[0].next == THING_ENDOFLIST,
                 "Lord Chaos random adjacent retry links onto empty adjacent chain");
    /* BASE.C F0029:1765 with seed 2 yields RANDOM(4) values 0,3;
     * TIMELINE.C F0252:1549-1551 maps direction 3 to Y+1, not X+1. */
    ok &= expect(world.creatureAICount == 1 &&
                 world.creatureAI[0].groupMapX == 1 &&
                 world.creatureAI[0].groupMapY == 2,
                 "Lord Chaos random adjacent retry seeds active state at adjacent square");
    ok &= expect(world.timeline.count == 1 &&
                 world.timeline.events[0].kind == TIMELINE_EVENT_CREATURE_REACTION &&
                 world.timeline.events[0].aux2 == DM1_EVENT_UPDATE_BEHAVIOR_GROUP &&
                 world.timeline.events[0].mapX == 1 &&
                 world.timeline.events[0].mapY == 2,
                 "Lord Chaos random adjacent retry schedules source C37 at adjacent square");

    F0883_WORLD_Free_Compat(&world);
    return ok ? 0 : 1;
}

static int prime_generator_sensor(struct GameWorld_Compat* world);
static int schedule_generator_trigger(struct GameWorld_Compat* world);

/* F0160 addresses the compact table through every preceding map column.
 * These positive fixtures replace their maps; rebuild the derived columns
 * from their actual thing-list flags instead of retaining the one-map table.
 * This runs only during fixture construction, never during a simulated move. */
static int test_rebuild_compact_columns(struct GameWorld_Compat* world) {
    unsigned short* columns;
    int count = 0, column = 0, total = 0, map, x, y;
    for (map = 0; map < world->dungeon->header.mapCount; ++map)
        total += world->dungeon->maps[map].width;
    columns = calloc((size_t)total, sizeof(*columns));
    if (!columns) return 0;
    for (map = 0; map < world->dungeon->header.mapCount; ++map) {
        const struct DungeonMapDesc_Compat* desc = &world->dungeon->maps[map];
        for (x = 0; x < desc->width; ++x) {
            columns[column++] = (unsigned short)count;
            for (y = 0; y < desc->height; ++y)
                count += (world->dungeon->tiles[map].squareData[x * desc->height + y] &
                          DUNGEON_SQUARE_MASK_THING_LIST) != 0;
        }
    }
    if (count > world->things->squareFirstThingCount) { free(columns); return 0; }
    free(world->dungeon->columnsCumulativeSquareFirstThingCount);
    world->dungeon->columnsCumulativeSquareFirstThingCount = columns;
    world->dungeon->dungeonColumnCount = total;
    world->dungeon->header.squareFirstThingCount =
        (unsigned short)world->things->squareFirstThingCount;
    return 1;
}

static int rebuild_as_two_map_teleporter_world(struct GameWorld_Compat* world) {
    struct DungeonMapDesc_Compat* maps;
    struct DungeonMapTiles_Compat* tiles;
    unsigned char* map0;
    unsigned char* map1;
    unsigned short* squareFirstThings;
    struct DungeonTeleporter_Compat* teleporters;
    int i;

    if (!world || !world->dungeon || !world->things) return 0;
    free(world->dungeon->tiles[0].squareData);
    free(world->dungeon->maps);
    free(world->dungeon->tiles);
    free(world->things->squareFirstThings);

    maps = (struct DungeonMapDesc_Compat*)calloc(2, sizeof(*maps));
    tiles = (struct DungeonMapTiles_Compat*)calloc(2, sizeof(*tiles));
    map0 = (unsigned char*)calloc(9, sizeof(unsigned char));
    map1 = (unsigned char*)calloc(9, sizeof(unsigned char));
    squareFirstThings = (unsigned short*)calloc(2, sizeof(unsigned short));
    teleporters = (struct DungeonTeleporter_Compat*)calloc(1, sizeof(*teleporters));
    if (!maps || !tiles || !map0 || !map1 || !squareFirstThings || !teleporters) {
        free(maps);
        free(tiles);
        free(map0);
        free(map1);
        free(squareFirstThings);
        free(teleporters);
        return 0;
    }

    for (i = 0; i < 9; ++i) {
        map0[i] = (unsigned char)(DUNGEON_ELEMENT_CORRIDOR << 5);
        map1[i] = (unsigned char)(DUNGEON_ELEMENT_CORRIDOR << 5);
    }
    map0[(1 * 3) + 1] = (unsigned char)((DUNGEON_ELEMENT_TELEPORTER << 5) |
                                        DUNGEON_SQUARE_MASK_THING_LIST | 0x08);
    map1[(2 * 3) + 1] |= DUNGEON_SQUARE_MASK_THING_LIST;

    maps[0].width = 3;
    maps[0].height = 3;
    maps[0].creatureTypeCount = 2;
    maps[0].allowedCreatureTypes[0] = 0;
    maps[0].allowedCreatureTypes[1] = 23;
    maps[1].width = 3;
    maps[1].height = 3;
    maps[1].creatureTypeCount = 2;
    maps[1].allowedCreatureTypes[0] = 0;
    maps[1].allowedCreatureTypes[1] = 23;
    tiles[0].squareCount = 9;
    tiles[0].squareData = map0;
    tiles[1].squareCount = 9;
    tiles[1].squareData = map1;

    squareFirstThings[0] = (unsigned short)((THING_TYPE_TELEPORTER << 10) | 0);
    squareFirstThings[1] = THING_ENDOFLIST;
    teleporters[0].next = (unsigned short)((THING_TYPE_SENSOR << 10) | 0);
    teleporters[0].targetMapX = 2;
    teleporters[0].targetMapY = 1;
    teleporters[0].targetMapIndex = 1;
    teleporters[0].scope = 1;
    teleporters[0].audible = 1;

    world->dungeon->header.mapCount = 2;
    world->dungeon->maps = maps;
    world->dungeon->tiles = tiles;
    world->things->squareFirstThingCount = 2;
    world->things->squareFirstThings = squareFirstThings;
    world->things->teleporterCount = 1;
    world->things->thingCounts[THING_TYPE_TELEPORTER] = 1;
    world->things->teleporters = teleporters;
    /* ReDMCSB DEFS.H TELEPORTER PC bitfields: Next, packed XY/rotation/
     * scope/audible, then target map in the high byte. The runtime requires
     * the C01 source record as well as its decoded view. */
    world->things->rawThingData[THING_TYPE_TELEPORTER] = calloc(1, 6);
    if (!world->things->rawThingData[THING_TYPE_TELEPORTER]) return 0;
    {
        unsigned char* raw = world->things->rawThingData[THING_TYPE_TELEPORTER];
        raw[0] = 0; raw[1] = 0x0c; /* C03 sensor zero. */
        raw[2] = 0x22; raw[3] = 0xa0; /* X=2 Y=1, creatures, audible. */
        raw[4] = 0; raw[5] = 1;
    }
    world->things->sensors[0].next = THING_ENDOFLIST;
    world->partyMapIndex = 0;
    world->party.mapIndex = 0;
    world->party.mapX = 0;
    world->party.mapY = 0;
    return test_rebuild_compact_columns(world);
}

static int test_c006_generated_group_teleports_cross_map_before_link(void) {
    struct GameWorld_Compat world;
    struct TickInput_Compat input;
    struct TickResult_Compat result;
    int ok = 1;

    if (!build_world(&world)) {
        fprintf(stderr, "FAIL: build_world teleporter cross-map\n");
        return 1;
    }

    ok &= expect(rebuild_as_two_map_teleporter_world(&world),
                 "build two-map creature teleporter fixture");
    memset(&input, 0, sizeof(input));
    memset(&result, 0, sizeof(result));
    ok &= expect(prime_generator_sensor(&world), "prime generator sensor on teleporter square");
    ok &= expect(schedule_generator_trigger(&world), "schedule generator on teleporter square");
    ok &= expect(F0884_ORCH_AdvanceOneTick_Compat(&world, &input, &result) == ORCH_OK,
                 "advance generator teleporter side-effect tick");
    ok &= expect(world.things->squareFirstThings[0] == (unsigned short)((THING_TYPE_TELEPORTER << 10) | 0),
                 "C006 F0267 teleporter leaves source teleporter chain untouched");
    ok &= expect(world.things->squareFirstThings[1] == (unsigned short)((THING_TYPE_GROUP << 10) | 0),
                 "C006 F0267 teleporter links generated group at target map square");
    ok &= expect(world.things->groups[0].next == THING_ENDOFLIST,
                 "C006 F0267 teleporter target group links onto empty target chain");
    ok &= expect(world.creatureAICount == 0,
                 "C006 F0267 cross-map group does not seed party-map active state");
    ok &= expect(world.timeline.count == 2 &&
                 world.timeline.events[0].kind == TIMELINE_EVENT_CREATURE_REACTION &&
                 world.timeline.events[0].aux2 == DM1_EVENT_UPDATE_BEHAVIOR_GROUP &&
                 world.timeline.events[0].mapIndex == 1 &&
                 world.timeline.events[0].mapX == 2 &&
                 world.timeline.events[0].mapY == 1 &&
                 world.timeline.events[1].kind == TIMELINE_EVENT_GROUP_GENERATOR,
                 "C006 F0267 teleporter schedules C37 at target map square");
    ok &= expect(result.emissionCount == 3 &&
                 result.emissions[0].payload[0] == DM1_SND_BUZZ &&
                 result.emissions[0].payload[1] == 2 &&
                 result.emissions[0].payload[2] == 1 &&
                 result.emissions[0].payload[3] == 1,
                 "C006 F0267 audible teleporter buzzes at target map square before F0185 buzzes");

    F0883_WORLD_Free_Compat(&world);
    return ok ? 0 : 1;
}

static int test_setup_party_map_teleporter(
    struct GameWorld_Compat* world, int rotationAmount, int absoluteRotation)
{
    unsigned char* sourceSquare;
    unsigned char* raw;
    unsigned int packedFields;
    unsigned short sensorThing = (unsigned short)((THING_TYPE_SENSOR << 10) | 0);
    if (!world || !world->dungeon || !world->things) return 0;
    sourceSquare = &world->dungeon->tiles[0].squareData[1 * 3 + 1];
    *sourceSquare = (unsigned char)((DUNGEON_ELEMENT_TELEPORTER << 5) |
                                    DUNGEON_SQUARE_MASK_THING_LIST | 0x08);
    world->things->teleporters = calloc(1, sizeof(*world->things->teleporters));
    world->things->rawThingData[THING_TYPE_TELEPORTER] = calloc(1, 6);
    if (!world->things->teleporters ||
        !world->things->rawThingData[THING_TYPE_TELEPORTER]) return 0;
    world->things->teleporterCount = 1;
    world->things->thingCounts[THING_TYPE_TELEPORTER] = 1;
    world->things->teleporters[0].next = sensorThing;
    world->things->teleporters[0].targetMapX = 2;
    world->things->teleporters[0].targetMapY = 1;
    world->things->teleporters[0].targetMapIndex = 0;
    world->things->teleporters[0].rotation = (unsigned char)rotationAmount;
    world->things->teleporters[0].absoluteRotation = (unsigned char)absoluteRotation;
    world->things->teleporters[0].scope = 1;
    world->things->teleporters[0].audible = 1;
    raw = world->things->rawThingData[THING_TYPE_TELEPORTER];
    raw[0] = (unsigned char)(sensorThing & 0xffu);
    raw[1] = (unsigned char)(sensorThing >> 8);
    packedFields = 2u | (1u << 5) | ((unsigned int)rotationAmount << 10) |
                   ((unsigned int)absoluteRotation << 12) |
                   (1u << 13) | (1u << 15);
    raw[2] = (unsigned char)(packedFields & 0xffu);
    raw[3] = (unsigned char)(packedFields >> 8);
    raw[4] = 0;
    raw[5] = 0;
    world->things->squareFirstThings[0] =
        (unsigned short)((THING_TYPE_TELEPORTER << 10) | 0);
    world->things->squareFirstThings[1] = THING_ENDOFLIST;
    world->things->sensors[0].next = THING_ENDOFLIST;
    return test_rebuild_compact_columns(world);
}

static int test_c006_fresh_party_map_teleporter_rotates_raw_c04(void) {
    int absoluteRotation;
    for (absoluteRotation = 0; absoluteRotation <= 1; ++absoluteRotation) {
        struct GameWorld_Compat control;
        struct GameWorld_Compat world;
        struct TickInput_Compat input;
        struct TickResult_Compat result;
        const struct CreatureBehaviorProfile_Compat* profile;
        DM1_V1_TeleporterDefPc34 rotation;
        unsigned int directionsByIndex[4] = { 0x00u, 0x55u, 0xaau, 0xffu };
        unsigned int expectedDirections = 0;
        unsigned int expectedCells = 0;
        int rotationAmount = absoluteRotation ? 2 : 1;
        int ok = 1;

        if (!build_world(&control)) return 1;
        memset(&input, 0, sizeof(input));
        memset(&result, 0, sizeof(result));
        ok &= expect(test_setup_party_map_teleporter(&control, 0, 0) &&
                     prime_generator_sensor(&control) &&
                     schedule_generator_trigger(&control) &&
                     F0884_ORCH_AdvanceOneTick_Compat(&control, &input, &result) == ORCH_OK,
                     "generate party-map control C04 through zero-rotation teleporter");
        ok &= expect((control.things->rawThingData[THING_TYPE_GROUP][15] & 0x03u) ==
                         control.things->groups[0].direction &&
                     control.things->rawThingData[THING_TYPE_GROUP][5] ==
                         control.things->groups[0].cells,
                     "zero-rotation control keeps decoded and raw C04 direction/cells aligned");

        if (!build_world(&world)) {
            F0883_WORLD_Free_Compat(&control);
            return 1;
        }
        if (!test_setup_party_map_teleporter(&world, rotationAmount, absoluteRotation)) {
            F0883_WORLD_Free_Compat(&control);
            F0883_WORLD_Free_Compat(&world);
            return 1;
        }
        memset(&input, 0, sizeof(input));
        memset(&result, 0, sizeof(result));
        ok &= expect(prime_generator_sensor(&world) &&
                     schedule_generator_trigger(&world) &&
                     F0884_ORCH_AdvanceOneTick_Compat(&world, &input, &result) == ORCH_OK,
                     "advance freshly generated party-map teleporter group");
        ok &= expect(control.things->groups[0].creatureType ==
                         world.things->groups[0].creatureType &&
                     control.things->groups[0].count ==
                         world.things->groups[0].count,
                     "teleporter branch preserves the deterministic F0185 group source");
        profile = CREATURE_GetProfile_Compat(
            control.things->groups[0].creatureType);
        memset(&rotation, 0, sizeof(rotation));
        rotation.destFacing = rotationAmount;
        rotation.absoluteRotation = absoluteRotation;
        if (!profile || !DM1_V1_ApplyGroupTeleporterRotationF0262Pc34Compat(
                &rotation, (int)control.things->groups[0].count,
                profile->attributes & DM1_ATTR_SIZE_MASK,
                directionsByIndex[control.things->groups[0].direction & 3u],
                control.things->groups[0].cells,
                &expectedDirections, &expectedCells)) {
            ok = 0;
        } else {
            ok &= expect(world.things->groups[0].direction ==
                             (expectedDirections & 3u) &&
                         world.things->groups[0].cells == (expectedCells & 0xffu),
                         absoluteRotation
                             ? "F0262 absolute rotation updates fresh party-map C04"
                             : "F0262 relative rotation updates fresh party-map C04");
            ok &= expect((world.things->rawThingData[THING_TYPE_GROUP][15] & 0x03u) ==
                             world.things->groups[0].direction &&
                         world.things->rawThingData[THING_TYPE_GROUP][5] ==
                             world.things->groups[0].cells,
                         "fresh teleporter rotation persists decoded C04 cells and direction");
        }
        ok &= expect(world.things->squareFirstThings[1] ==
                         (unsigned short)(THING_TYPE_GROUP << 10) &&
                     world.creatureAICount == 1 &&
                     world.creatureAI[0].groupMapIndex == 0,
                     "rotated fresh group links and admits on the party map");
        F0883_WORLD_Free_Compat(&control);
        F0883_WORLD_Free_Compat(&world);
        if (!ok) return 1;
    }
    return 0;
}


static int rebuild_as_three_map_multi_hop_teleporter_world(struct GameWorld_Compat* world) {
    struct DungeonMapDesc_Compat* maps;
    struct DungeonMapTiles_Compat* tiles;
    unsigned char* map0;
    unsigned char* map1;
    unsigned char* map2;
    unsigned short* squareFirstThings;
    struct DungeonTeleporter_Compat* teleporters;
    int i;

    if (!world || !world->dungeon || !world->things) return 0;
    free(world->dungeon->tiles[0].squareData);
    free(world->dungeon->maps);
    free(world->dungeon->tiles);
    free(world->things->squareFirstThings);

    maps = (struct DungeonMapDesc_Compat*)calloc(3, sizeof(*maps));
    tiles = (struct DungeonMapTiles_Compat*)calloc(3, sizeof(*tiles));
    map0 = (unsigned char*)calloc(9, sizeof(unsigned char));
    map1 = (unsigned char*)calloc(9, sizeof(unsigned char));
    map2 = (unsigned char*)calloc(9, sizeof(unsigned char));
    squareFirstThings = (unsigned short*)calloc(3, sizeof(unsigned short));
    teleporters = (struct DungeonTeleporter_Compat*)calloc(2, sizeof(*teleporters));
    if (!maps || !tiles || !map0 || !map1 || !map2 || !squareFirstThings || !teleporters) {
        free(maps);
        free(tiles);
        free(map0);
        free(map1);
        free(map2);
        free(squareFirstThings);
        free(teleporters);
        return 0;
    }

    for (i = 0; i < 9; ++i) {
        map0[i] = (unsigned char)(DUNGEON_ELEMENT_CORRIDOR << 5);
        map1[i] = (unsigned char)(DUNGEON_ELEMENT_CORRIDOR << 5);
        map2[i] = (unsigned char)(DUNGEON_ELEMENT_CORRIDOR << 5);
    }
    map0[(1 * 3) + 1] = (unsigned char)((DUNGEON_ELEMENT_TELEPORTER << 5) |
                                        DUNGEON_SQUARE_MASK_THING_LIST | 0x08);
    map1[(1 * 3) + 1] = (unsigned char)((DUNGEON_ELEMENT_TELEPORTER << 5) |
                                        DUNGEON_SQUARE_MASK_THING_LIST | 0x08);
    map2[(2 * 3) + 1] |= DUNGEON_SQUARE_MASK_THING_LIST;

    for (i = 0; i < 3; ++i) {
        maps[i].width = 3;
        maps[i].height = 3;
        maps[i].creatureTypeCount = 2;
        maps[i].allowedCreatureTypes[0] = 0;
        maps[i].allowedCreatureTypes[1] = 23;
        tiles[i].squareCount = 9;
    }
    tiles[0].squareData = map0;
    tiles[1].squareData = map1;
    tiles[2].squareData = map2;

    squareFirstThings[0] = (unsigned short)((THING_TYPE_TELEPORTER << 10) | 0);
    squareFirstThings[1] = (unsigned short)((THING_TYPE_TELEPORTER << 10) | 1);
    squareFirstThings[2] = THING_ENDOFLIST;
    teleporters[0].next = (unsigned short)((THING_TYPE_SENSOR << 10) | 0);
    teleporters[0].targetMapX = 1;
    teleporters[0].targetMapY = 1;
    teleporters[0].targetMapIndex = 1;
    teleporters[0].scope = 1;
    teleporters[0].audible = 1;
    teleporters[1].next = THING_ENDOFLIST;
    teleporters[1].targetMapX = 2;
    teleporters[1].targetMapY = 1;
    teleporters[1].targetMapIndex = 2;
    teleporters[1].scope = 1;
    teleporters[1].audible = 1;

    world->dungeon->header.mapCount = 3;
    world->dungeon->maps = maps;
    world->dungeon->tiles = tiles;
    world->things->squareFirstThingCount = 3;
    world->things->squareFirstThings = squareFirstThings;
    world->things->teleporterCount = 2;
    world->things->thingCounts[THING_TYPE_TELEPORTER] = 2;
    world->things->teleporters = teleporters;
    free(world->things->rawThingData[THING_TYPE_TELEPORTER]);
    world->things->rawThingData[THING_TYPE_TELEPORTER] = calloc(2, 6);
    if (!world->things->rawThingData[THING_TYPE_TELEPORTER]) return 0;
    {
        unsigned char* raw = world->things->rawThingData[THING_TYPE_TELEPORTER];
        raw[0] = 0; raw[1] = 0x0c; /* C03 sensor zero. */
        raw[2] = 0x21; raw[3] = 0xa0; /* X=1 Y=1, creatures, audible. */
        raw[4] = 0; raw[5] = 1;
        raw[6] = 0xfe; raw[7] = 0xff; /* End of teleporter chain. */
        raw[8] = 0x22; raw[9] = 0xa0; /* X=2 Y=1, creatures, audible. */
        raw[10] = 0; raw[11] = 2;
    }
    world->things->sensors[0].next = THING_ENDOFLIST;
    world->partyMapIndex = 0;
    world->party.mapIndex = 0;
    world->party.mapX = 0;
    world->party.mapY = 0;
    return test_rebuild_compact_columns(world);
}

static int test_c006_generated_group_multi_hop_teleporter_buzzes_each_audible_hop(void) {
    struct GameWorld_Compat world;
    struct TickInput_Compat input;
    struct TickResult_Compat result;
    int ok = 1;

    if (!build_world(&world)) {
        fprintf(stderr, "FAIL: build_world multi-hop teleporter\n");
        return 1;
    }

    ok &= expect(rebuild_as_three_map_multi_hop_teleporter_world(&world),
                 "build three-map multi-hop creature teleporter fixture");
    memset(&input, 0, sizeof(input));
    memset(&result, 0, sizeof(result));
    ok &= expect(prime_generator_sensor(&world), "prime generator sensor on first teleporter square");
    ok &= expect(schedule_generator_trigger(&world), "schedule generator on first teleporter square");
    ok &= expect(F0884_ORCH_AdvanceOneTick_Compat(&world, &input, &result) == ORCH_OK,
                 "advance generator multi-hop teleporter side-effect tick");
    ok &= expect(world.things->squareFirstThings[0] == (unsigned short)((THING_TYPE_TELEPORTER << 10) | 0),
                 "C006 F0267 multi-hop leaves source teleporter chain untouched");
    ok &= expect(world.things->squareFirstThings[1] == (unsigned short)((THING_TYPE_TELEPORTER << 10) | 1),
                 "C006 F0267 multi-hop leaves intermediate teleporter chain untouched");
    ok &= expect(world.things->squareFirstThings[2] == (unsigned short)((THING_TYPE_GROUP << 10) | 0),
                 "C006 F0267 multi-hop links generated group at final target square");
    ok &= expect(result.emissionCount == 4,
                 "C006 F0267 multi-hop emits both teleporter buzzes plus F0185 and sensor buzzes");
    ok &= expect(result.emissions[0].payload[0] == DM1_SND_BUZZ &&
                 result.emissions[0].payload[1] == 1 &&
                 result.emissions[0].payload[2] == 1 &&
                 result.emissions[0].payload[3] == 1,
                 "C006 F0267 first audible teleporter buzzes at intermediate target");
    ok &= expect(result.emissions[1].payload[0] == DM1_SND_BUZZ &&
                 result.emissions[1].payload[1] == 2 &&
                 result.emissions[1].payload[2] == 1 &&
                 result.emissions[1].payload[3] == 2,
                 "C006 F0267 second audible teleporter buzzes at final target");
    ok &= expect(result.emissions[2].payload[0] == DM1_SND_BUZZ &&
                 result.emissions[2].payload[1] == 1 &&
                 result.emissions[2].payload[2] == 1 &&
                 result.emissions[2].payload[3] == 0 &&
                 result.emissions[3].payload[0] == DM1_SND_BUZZ &&
                 result.emissions[3].payload[1] == 1 &&
                 result.emissions[3].payload[2] == 1 &&
                 result.emissions[3].payload[3] == 0,
                 "C006 F0267 multi-hop keeps F0185 and sensor-audible source buzzes after teleporter buzzes");

    F0883_WORLD_Free_Compat(&world);
    return ok ? 0 : 1;
}

static int prime_generator_sensor(struct GameWorld_Compat* world) {
    if (!world || !world->things || !world->things->sensors) return 0;
    world->things->sensors[0].sensorType = RUNTIME_SENSOR_TYPE_FLOOR_GROUP_GENERATOR;
    world->things->sensors[0].sensorData = 0;
    world->things->sensors[0].value = 1;
    world->things->sensors[0].audible = 1;
    world->things->sensors[0].onceOnly = 0;
    world->things->sensors[0].localMultiple = (unsigned short)((2u << 4) | 1u);
    test_sync_sensor_raw_record(world->things, 0);
    return 1;
}

static int schedule_generator_trigger(struct GameWorld_Compat* world) {
    struct TimelineEvent_Compat event;
    memset(&event, 0, sizeof(event));
    event.kind = TIMELINE_EVENT_GROUP_GENERATOR;
    event.fireAtTick = world->gameTick;
    event.mapIndex = 0;
    event.mapX = 1;
    event.mapY = 1;
    event.aux0 = GENERATOR_EVENT_AUX0_TRIGGER;
    return F0721_TIMELINE_Schedule_Compat(&world->timeline, &event) == 1;
}


static int rebuild_as_two_map_pit_world(struct GameWorld_Compat* world) {
    struct DungeonMapDesc_Compat* maps;
    struct DungeonMapTiles_Compat* tiles;
    unsigned char* map0;
    unsigned char* map1;
    unsigned short* squareFirstThings;
    unsigned short* columns;
    int i;

    if (!world || !world->dungeon || !world->things) return 0;
    free(world->dungeon->tiles[0].squareData);
    free(world->dungeon->maps);
    free(world->dungeon->tiles);
    free(world->dungeon->columnsCumulativeSquareFirstThingCount);
    free(world->things->squareFirstThings);

    maps = (struct DungeonMapDesc_Compat*)calloc(2, sizeof(*maps));
    tiles = (struct DungeonMapTiles_Compat*)calloc(2, sizeof(*tiles));
    map0 = (unsigned char*)calloc(9, sizeof(unsigned char));
    map1 = (unsigned char*)calloc(9, sizeof(unsigned char));
    squareFirstThings = (unsigned short*)calloc(2, sizeof(unsigned short));
    columns = (unsigned short*)calloc(6, sizeof(unsigned short));
    if (!maps || !tiles || !map0 || !map1 || !squareFirstThings || !columns) {
        free(maps);
        free(tiles);
        free(map0);
        free(map1);
        free(squareFirstThings);
        free(columns);
        return 0;
    }

    for (i = 0; i < 9; ++i) {
        map0[i] = (unsigned char)(DUNGEON_ELEMENT_CORRIDOR << 5);
        map1[i] = (unsigned char)(DUNGEON_ELEMENT_CORRIDOR << 5);
    }
    map0[(1 * 3) + 1] = (unsigned char)((DUNGEON_ELEMENT_PIT << 5) |
                                        DUNGEON_SQUARE_MASK_THING_LIST | 0x08);
    map1[(1 * 3) + 1] |= DUNGEON_SQUARE_MASK_THING_LIST;

    maps[0].level = 0;
    maps[0].width = 3;
    maps[0].height = 3;
    maps[0].creatureTypeCount = 2;
    maps[0].allowedCreatureTypes[0] = 0;
    maps[0].allowedCreatureTypes[1] = 23;
    maps[1].level = 1;
    maps[1].width = 3;
    maps[1].height = 3;
    maps[1].creatureTypeCount = 2;
    maps[1].allowedCreatureTypes[0] = 0;
    maps[1].allowedCreatureTypes[1] = 23;
    tiles[0].squareCount = 9;
    tiles[0].squareData = map0;
    tiles[1].squareCount = 9;
    tiles[1].squareData = map1;

    squareFirstThings[0] = (unsigned short)((THING_TYPE_SENSOR << 10) | 0);
    squareFirstThings[1] = THING_ENDOFLIST;
    /* Two complete 3-column maps: the source pit and lower landing each own
     * one C13 list in column 1. F0510/F0514 use this global prefix. */
    columns[0] = 0;
    columns[1] = 0;
    columns[2] = 1;
    columns[3] = 1;
    columns[4] = 1;
    columns[5] = 2;

    world->dungeon->header.mapCount = 2;
    world->dungeon->maps = maps;
    world->dungeon->tiles = tiles;
    world->dungeon->columnsCumulativeSquareFirstThingCount = columns;
    world->dungeon->dungeonColumnCount = 6;
    world->things->squareFirstThingCount = 2;
    world->things->squareFirstThings = squareFirstThings;
    world->things->sensors[0].next = THING_ENDOFLIST;
    world->partyMapIndex = 0;
    world->party.mapIndex = 0;
    world->party.mapX = 0;
    world->party.mapY = 0;
    return 1;
}

static int test_c006_generated_group_falls_through_pit_before_link(void) {
    struct GameWorld_Compat world;
    struct TickInput_Compat input;
    struct TickResult_Compat result;
    int ok = 1;

    if (!build_world(&world)) {
        fprintf(stderr, "FAIL: build_world generator pit fall\n");
        return 1;
    }

    ok &= expect(rebuild_as_two_map_pit_world(&world),
                 "build two-map open-pit generator fixture");
    memset(&input, 0, sizeof(input));
    memset(&result, 0, sizeof(result));
    ok &= expect(prime_generator_sensor(&world), "prime generator sensor on open pit square");
    ok &= expect(schedule_generator_trigger(&world), "schedule generator on open pit square");
    ok &= expect(F0884_ORCH_AdvanceOneTick_Compat(&world, &input, &result) == ORCH_OK,
                 "advance generator pit fall side-effect tick");
    ok &= expect(world.things->squareFirstThings[0] == (unsigned short)((THING_TYPE_SENSOR << 10) | 0),
                 "C006 F0267 pit fall leaves source pit sensor chain untouched");
    ok &= expect(world.things->squareFirstThings[1] == (unsigned short)((THING_TYPE_GROUP << 10) | 0),
                 "C006 F0267 pit fall links generated group on lower map square");
    ok &= expect(world.things->groups[0].next == THING_ENDOFLIST,
                 "C006 F0267 pit fall target group links onto empty lower chain");
    ok &= expect(world.things->groups[0].health[0] > 0 &&
                 world.things->groups[0].health[0] < 180,
                 "C006 F0267 pit fall applies source fall damage before insertion");
    ok &= expect(world.creatureAICount == 0,
                 "C006 pit-fallen cross-map group does not seed party-map active state");
    ok &= expect(world.timeline.count == 2 &&
                 world.timeline.events[0].kind == TIMELINE_EVENT_CREATURE_REACTION &&
                 world.timeline.events[0].aux2 == DM1_EVENT_UPDATE_BEHAVIOR_GROUP &&
                 world.timeline.events[0].mapIndex == 1 &&
                 world.timeline.events[0].mapX == 1 &&
                 world.timeline.events[0].mapY == 1 &&
                 world.timeline.events[1].kind == TIMELINE_EVENT_GROUP_GENERATOR,
                 "C006 pit-fallen group schedules C37 at lower map square");

    F0883_WORLD_Free_Compat(&world);
    return ok ? 0 : 1;
}

static int test_event60_group_pit_fall_death_drops_carried_slot(void) {
    struct GameWorld_Compat world;
    struct TickInput_Compat input;
    struct TickResult_Compat result;
    struct TimelineEvent_Compat event;
    struct RngState_Compat expectedRng;
    unsigned char* rawJunk;
    unsigned short oldFloorJunk = (unsigned short)((THING_TYPE_JUNK << 10) | 0u);
    unsigned short dropped;
    int reclaimExhaustedPool = getenv("FIRESTAFF_FOCUS_F0186_DEATH") != NULL;
    int ok = 1;

    if (!build_world(&world)) {
        fprintf(stderr, "FAIL: build_world event60 pit death\n");
        return 1;
    }

    ok &= expect(rebuild_as_two_map_pit_world(&world),
                 "build two-map open-pit event60 fixture");
    ok &= expect(test_allocate_unused_junk_pool(&world,
                    reclaimExhaustedPool ? 4 : 13),
                 "allocate red dragon fixed-drop junk pool");
    rawJunk = world.things->rawThingData[THING_TYPE_JUNK];
    if (reclaimExhaustedPool) {
        /* ReDMCSB DUNGEON.C F0165:1923-2075 scans floor chains; F0166:2077+
         * reaches that scan after reserving the final three junk records. */
        world.things->junks[0].next = THING_ENDOFLIST;
        world.things->junks[0].type = 25;
        rawJunk[0] = 0xfeu;
        rawJunk[1] = 0xffu;
        rawJunk[2] = 25u;
        world.things->sensors[0].next = oldFloorJunk;
        test_sync_sensor_raw_record(world.things, 0);
    } else {
        world.things->weapons = (struct DungeonWeapon_Compat*)calloc(1, sizeof(*world.things->weapons));
        if (!world.things->weapons) {
            F0883_WORLD_Free_Compat(&world);
            fprintf(stderr, "FAIL: allocate carried weapon\n");
            return 1;
        }
        world.things->weaponCount = 1;
        world.things->thingCounts[THING_TYPE_WEAPON] = 1;
        world.things->weapons[0].next = THING_ENDOFLIST;
        world.things->rawThingData[THING_TYPE_WEAPON] =
            (unsigned char*)calloc(1, 4);
        if (!world.things->rawThingData[THING_TYPE_WEAPON]) {
            F0883_WORLD_Free_Compat(&world);
            fprintf(stderr, "FAIL: allocate raw carried weapon\n");
            return 1;
        }
        world.things->rawThingData[THING_TYPE_WEAPON][0] = 0xfeu;
        world.things->rawThingData[THING_TYPE_WEAPON][1] = 0xffu;
    }
    world.things->groups[0].next = THING_ENDOFLIST;
    world.things->groups[0].slot = reclaimExhaustedPool
        ? THING_ENDOFLIST : (unsigned short)((THING_TYPE_WEAPON << 10) | 0);
    world.things->groups[0].creatureType = DM1_CREATURE_TYPE_RED_DRAGON;
    test_sync_group_raw_c04_type(world.things, 0, DM1_CREATURE_TYPE_RED_DRAGON);
    test_sync_group_raw_c04_next(world.things, 0, THING_ENDOFLIST);
    world.things->groups[0].cells = RUNTIME_GROUP_CELLS_SINGLE_CENTERED;
    world.things->groups[0].health[0] = 1;
    world.things->groups[0].count = 0;
    test_sync_group_raw_c04_record(world.things, 0);

    memset(&input, 0, sizeof(input));
    memset(&result, 0, sizeof(result));
    memset(&event, 0, sizeof(event));
    event.kind = TIMELINE_EVENT_MOVE_GROUP_SILENT;
    event.fireAtTick = world.gameTick;
    event.mapIndex = 0;
    event.mapX = 1;
    event.mapY = 1;
    event.aux0 = 0;
    expectedRng = world.masterRng;

    ok &= expect(F0721_TIMELINE_Schedule_Compat(&world.timeline, &event) == 1,
                 "schedule event60 group pit-fall death");
    ok &= expect(F0884_ORCH_AdvanceOneTick_Compat(&world, &input, &result) == ORCH_OK,
                 "advance event60 group pit-fall death");
    if (reclaimExhaustedPool) {
        /* This single-creature moving path draws only for the pit. GROUP.C
         * F0190 calls F0186 only in its multi-creature branch, while
         * MOVESENS.C F0267 calls F0187 only for recorded moving cells. */
        (void)F0732_COMBAT_RngRandom_Compat(&expectedRng, 6);
    }
    ok &= expect(world.things->squareFirstThings[0] == (unsigned short)((THING_TYPE_SENSOR << 10) | 0),
                 "event60 pit death leaves source pit sensor chain untouched");
    dropped = world.things->squareFirstThings[1];
    ok &= expect(reclaimExhaustedPool
                    ? dropped == THING_ENDOFLIST
                    : THING_GET_TYPE(dropped) == THING_TYPE_WEAPON,
                 "event60 destination reflects available F0165 source candidates");
    ok &= expect(test_count_chain_type(world.things, dropped, THING_TYPE_JUNK) ==
                    0,
                 "event60 single-creature pit death adds no moving fixed drops");
    if (!reclaimExhaustedPool) {
        ok &= expect(test_count_chain_type(world.things, dropped, THING_TYPE_WEAPON) == 1,
                     "event60 pit death also drops carried group slot on lower map square");
        ok &= expect(world.things->weapons[0].next == THING_ENDOFLIST,
                     "event60 pit death dropped weapon terminates lower chain");
    }
    ok &= expect(world.things->groups[0].slot == (reclaimExhaustedPool
                    ? THING_ENDOFLIST : (unsigned short)((THING_TYPE_WEAPON << 10) | 0)) &&
                 world.things->groups[0].health[0] == 0,
                 "event60 pit death preserves F0189 source Slot while killing group");
    if (reclaimExhaustedPool) {
        int actualNext, expectedNext;
        ok &= expect(world.masterRng.seed == expectedRng.seed,
                     "event60 pit death preserves pit and reclaimed F0186 RNG order");
        actualNext = F0732_COMBAT_RngRandom_Compat(&world.masterRng, 4);
        expectedNext = F0732_COMBAT_RngRandom_Compat(&expectedRng, 4);
        ok &= expect(actualNext == expectedNext,
                     "event60 pit-death F0186 leaves the following RNG decision aligned");
        ok &= expect(world.things->sensors[0].next == oldFloorJunk &&
                     world.things->junks[0].type == 25 &&
                     world.things->junks[0].next == THING_ENDOFLIST &&
                     rawJunk[0] == 0xfeu && rawJunk[1] == 0xffu &&
                     rawJunk[2] == 25u,
                     "event60 I34E F0165 retains the near-party sensor and junk chain");
        ok &= expect(world.things->junks[1].next == THING_NONE &&
                     world.things->junks[2].next == THING_NONE &&
                     world.things->junks[3].next == THING_NONE,
                     "event60 F0166 keeps the final three junk records reserved for bones");
    }
    ok &= expect(world.creatureAICount == 0 && world.timeline.count == 0,
                 "event60 pit death does not insert group or schedule C37 retry");

    F0883_WORLD_Free_Compat(&world);
    return ok ? 0 : 1;
}

static int test_event60_group_pit_fall_partial_death_drops_fixed_possessions(void) {
    struct GameWorld_Compat world;
    struct TickInput_Compat input;
    struct TickResult_Compat result;
    struct TimelineEvent_Compat event;
    unsigned short head;
    unsigned short firstDrop;
    int ok = 1;

    if (!build_world(&world)) {
        fprintf(stderr, "FAIL: build_world event60 pit partial death\n");
        return 1;
    }

    ok &= expect(rebuild_as_two_map_pit_world(&world),
                 "build two-map open-pit event60 partial-death fixture");
    ok &= expect(test_allocate_unused_junk_pool(&world, 13),
                 "allocate red dragon partial fixed-drop junk pool");
    world.dungeon->maps[1].allowedCreatureTypes[0] = DM1_CREATURE_TYPE_RED_DRAGON;
    world.things->groups[0].next = THING_ENDOFLIST;
    world.things->groups[0].slot = THING_ENDOFLIST;
    world.things->groups[0].creatureType = DM1_CREATURE_TYPE_RED_DRAGON;
    test_sync_group_raw_c04_type(world.things, 0, DM1_CREATURE_TYPE_RED_DRAGON);
    test_sync_group_raw_c04_next(world.things, 0, THING_ENDOFLIST);
    world.things->groups[0].cells = (unsigned char)((1u << 2) | 0u);
    world.things->groups[0].health[0] = 180;
    world.things->groups[0].health[1] = 1;
    world.things->groups[0].count = 1;

    memset(&input, 0, sizeof(input));
    memset(&result, 0, sizeof(result));
    memset(&event, 0, sizeof(event));
    event.kind = TIMELINE_EVENT_MOVE_GROUP_SILENT;
    event.fireAtTick = world.gameTick;
    event.mapIndex = 0;
    event.mapX = 1;
    event.mapY = 1;
    event.aux0 = 0;

    ok &= expect(F0721_TIMELINE_Schedule_Compat(&world.timeline, &event) == 1,
                 "schedule event60 group pit-fall partial death");
    ok &= expect(F0884_ORCH_AdvanceOneTick_Compat(&world, &input, &result) == ORCH_OK,
                 "advance event60 group pit-fall partial death");
    ok &= expect(world.things->squareFirstThings[0] == (unsigned short)((THING_TYPE_SENSOR << 10) | 0),
                 "event60 pit partial death leaves source pit sensor chain untouched");
    head = world.things->squareFirstThings[1];
    ok &= expect(head == (unsigned short)((THING_TYPE_GROUP << 10) | 0),
                 "event60 pit partial death still inserts surviving group");
    firstDrop = world.things->groups[0].next;
    ok &= expect(THING_GET_TYPE(firstDrop) == THING_TYPE_JUNK,
                 "event60 pit partial death links fixed drops behind surviving group");
    ok &= expect(test_count_chain_type(world.things, firstDrop, THING_TYPE_JUNK) >= 8,
                 "event60 pit partial death materializes killed creature fixed possessions");
    ok &= expect(world.things->groups[0].count == 0 &&
                 world.things->groups[0].health[0] > 0 &&
                 world.things->groups[0].health[0] < 180 &&
                 world.things->groups[0].health[1] == 0,
                 "event60 pit partial death compacts survivor health/count");
    ok &= expect(world.creatureAICount == 0 &&
                 world.timeline.count == 1 &&
                 world.timeline.events[0].kind == TIMELINE_EVENT_CREATURE_REACTION &&
                 world.timeline.events[0].aux2 == DM1_EVENT_UPDATE_BEHAVIOR_GROUP &&
                 world.timeline.events[0].mapIndex == 1,
                 "event60 pit partial death schedules lower-map survivor C37 only");

    F0883_WORLD_Free_Compat(&world);
    return ok ? 0 : 1;
}

static int test_c006_reuses_first_unused_group_slot(void) {
    struct GameWorld_Compat world;
    struct TickInput_Compat input;
    struct TickResult_Compat result;
    struct DungeonGroup_Compat* pool;
    int ok = 1;

    if (!build_world(&world)) {
        fprintf(stderr, "FAIL: build_world unused-slot reuse\n");
        return 1;
    }

    free(world.things->groups);
    world.things->groups = NULL;
    free(world.things->rawThingData[THING_TYPE_GROUP]);
    world.things->rawThingData[THING_TYPE_GROUP] = NULL;
    pool = (struct DungeonGroup_Compat*)calloc(2, sizeof(*pool));
    world.things->rawThingData[THING_TYPE_GROUP] = (unsigned char*)calloc(2, 16);
    if (!pool || !world.things->rawThingData[THING_TYPE_GROUP]) {
        free(pool);
        F0883_WORLD_Free_Compat(&world);
        fprintf(stderr, "FAIL: allocate two-slot group pool\n");
        return 1;
    }
    world.things->groups = pool;
    world.things->groupCount = 2;
    world.things->thingCounts[THING_TYPE_GROUP] = 2;
    world.things->groups[0].next = THING_ENDOFLIST;
    world.things->groups[0].slot = THING_ENDOFLIST;
    world.things->groups[0].creatureType = 9;
    world.things->groups[1].next = THING_NONE;
    test_sync_group_raw_c04_type(world.things, 0, 9);
    test_sync_group_raw_c04_next(world.things, 0, THING_ENDOFLIST);
    test_sync_group_raw_c04_next(world.things, 1, THING_NONE);

    memset(&input, 0, sizeof(input));
    memset(&result, 0, sizeof(result));
    ok &= expect(prime_generator_sensor(&world), "prime generator sensor for unused-slot reuse");
    ok &= expect(schedule_generator_trigger(&world), "schedule generator for unused-slot reuse");
    ok &= expect(F0884_ORCH_AdvanceOneTick_Compat(&world, &input, &result) == ORCH_OK,
                 "advance generator unused-slot reuse");
    ok &= expect(world.things->groupCount == 2,
                 "C006 generator keeps fixed source group-slot capacity");
    ok &= expect(world.things->squareFirstThings[0] == (unsigned short)((THING_TYPE_GROUP << 10) | 1),
                 "C006 generator reuses first Next=THING_NONE group slot");
    ok &= expect(world.things->groups[0].next == THING_ENDOFLIST &&
                 world.things->groups[0].creatureType == 9,
                 "C006 generator leaves earlier used group slot untouched");
    ok &= expect(world.things->groups[1].next == (unsigned short)((THING_TYPE_SENSOR << 10) | 0),
                 "C006 reused group slot links previous square chain");
    ok &= expect(world.creatureAICount == 1 && world.creatureAI[0].reserved0 == 1,
                 "C006 reused group slot seeds active state with reused index");
    ok &= expect(world.timeline.count == 2 &&
                 world.timeline.events[0].kind == TIMELINE_EVENT_CREATURE_REACTION &&
                 world.timeline.events[0].aux2 == DM1_EVENT_UPDATE_BEHAVIOR_GROUP &&
                 world.timeline.events[0].aux0 == 1,
                 "C006 reused group schedules C37 for reused index");

    F0883_WORLD_Free_Compat(&world);
    return ok ? 0 : 1;
}

static int test_c006_no_unused_group_slot_does_not_append(void) {
    struct GameWorld_Compat world;
    struct TickInput_Compat input;
    struct TickResult_Compat result;
    int ok = 1;

    if (!build_world(&world)) {
        fprintf(stderr, "FAIL: build_world no-unused-slot\n");
        return 1;
    }

    world.things->groups[0].next = THING_ENDOFLIST;
    world.things->groups[0].slot = THING_ENDOFLIST;
    world.things->groups[0].creatureType = 12;
    test_sync_group_raw_c04_type(world.things, 0, 12);
    test_sync_group_raw_c04_next(world.things, 0, THING_ENDOFLIST);

    memset(&input, 0, sizeof(input));
    memset(&result, 0, sizeof(result));
    ok &= expect(prime_generator_sensor(&world), "prime generator sensor without unused group slot");
    ok &= expect(schedule_generator_trigger(&world), "schedule generator without unused group slot");
    ok &= expect(F0884_ORCH_AdvanceOneTick_Compat(&world, &input, &result) == ORCH_OK,
                 "advance generator without unused group slot");
    ok &= expect(world.things->groupCount == 1,
                 "C006 generator does not append beyond source group-slot capacity");
    ok &= expect(world.things->squareFirstThings[0] == (unsigned short)((THING_TYPE_SENSOR << 10) | 0),
                 "C006 generator leaves square chain unchanged when no group slot exists");
    ok &= expect(world.things->groups[0].next == THING_ENDOFLIST &&
                 world.things->groups[0].creatureType == 12,
                 "C006 generator leaves occupied group slot untouched when no free slot exists");
    ok &= expect(result.emissionCount == 1 &&
                 result.emissions[0].kind == EMIT_SOUND_REQUEST &&
                 result.emissions[0].payload[0] == DM1_SND_BUZZ,
                 "C006 no-slot path still keeps sensor-audible buzz");
    ok &= expect(world.creatureAICount == 0,
                 "C006 no-slot path does not seed active group state");
    ok &= expect(world.timeline.count == 1 &&
                 world.timeline.events[0].kind == TIMELINE_EVENT_GROUP_GENERATOR &&
                 world.timeline.events[0].aux0 == GENERATOR_EVENT_AUX0_REENABLE,
                 "C006 no-slot path keeps only delayed C65 re-enable");

    F0883_WORLD_Free_Compat(&world);
    return ok ? 0 : 1;
}


static unsigned short test_make_thing_ref(int type, int index, int cell) {
    return (unsigned short)(((cell & 3) << 14) | ((type & 15) << 10) | (index & 0x03FF));
}

static int test_add_projectile_on_square(
    struct GameWorld_Compat* world,
    int squareFirstThingIndex,
    unsigned short nextThing)
{
    if (!world || !world->things || squareFirstThingIndex < 0 ||
        squareFirstThingIndex >= world->things->squareFirstThingCount) {
        return 0;
    }
    world->things->projectiles = (struct DungeonProjectile_Compat*)calloc(1, sizeof(*world->things->projectiles));
    if (!world->things->projectiles) return 0;
    world->things->rawThingData[THING_TYPE_PROJECTILE] =
        (unsigned char*)calloc(1, 8);
    if (!world->things->rawThingData[THING_TYPE_PROJECTILE]) return 0;
    world->things->projectileCount = 1;
    world->things->thingCounts[THING_TYPE_PROJECTILE] = 1;
    world->things->projectiles[0].next = nextThing;
    world->things->projectiles[0].slot = THING_ENDOFLIST;
    world->things->projectiles[0].eventIndex = 77;
    world->things->rawThingData[THING_TYPE_PROJECTILE][0] =
        (unsigned char)(nextThing & 0xffu);
    world->things->rawThingData[THING_TYPE_PROJECTILE][1] =
        (unsigned char)(nextThing >> 8);
    world->things->rawThingData[THING_TYPE_PROJECTILE][2] = 0xfeu;
    world->things->rawThingData[THING_TYPE_PROJECTILE][3] = 0xffu;
    world->things->rawThingData[THING_TYPE_PROJECTILE][6] = 77u;
    world->things->squareFirstThings[squareFirstThingIndex] =
        test_make_thing_ref(THING_TYPE_PROJECTILE, 0, 0);
    return 1;
}

static int test_schedule_future_projectile_move(struct GameWorld_Compat* world) {
    struct TimelineEvent_Compat event;
    int i;
    int eventIndex = -1;
    if (!world) return 0;
    memset(&event, 0, sizeof(event));
    event.kind = TIMELINE_EVENT_PROJECTILE_MOVE;
    event.fireAtTick = world->gameTick + 100u;
    event.mapIndex = 0;
    event.mapX = 1;
    event.mapY = 1;
    event.cell = 0;
    event.aux0 = 0;
    if (F0721_TIMELINE_Schedule_Compat(&world->timeline, &event) != 1) return 0;
    for (i = 0; i < world->timeline.count; ++i) {
        if (world->timeline.events[i].kind == TIMELINE_EVENT_PROJECTILE_MOVE &&
            world->timeline.events[i].aux0 == 0) {
            eventIndex = i;
            break;
        }
    }
    if (eventIndex < 0) return 0;
    world->things->projectiles[0].eventIndex = (unsigned short)eventIndex;
    if (world->things->rawThingData[THING_TYPE_PROJECTILE]) {
        world->things->rawThingData[THING_TYPE_PROJECTILE][6] =
            (unsigned char)(eventIndex & 0xff);
        world->things->rawThingData[THING_TYPE_PROJECTILE][7] =
            (unsigned char)(eventIndex >> 8);
    }
    return 1;
}

static int test_timeline_keeps_future_projectile_move(const struct GameWorld_Compat* world) {
    int i;
    if (!world) return 0;
    for (i = 0; i < world->timeline.count; ++i) {
        if (world->timeline.events[i].kind == TIMELINE_EVENT_PROJECTILE_MOVE &&
            world->timeline.events[i].aux0 == 0) {
            return 1;
        }
    }
    return 0;
}

static int test_c006_generated_group_preserves_projectile_without_impact(void) {
    struct GameWorld_Compat world;
    struct TickInput_Compat input;
    struct TickResult_Compat result;
    int ok = 1;

    if (!build_world(&world)) {
        fprintf(stderr, "FAIL: build_world generated projectile preserve\n");
        return 1;
    }

    ok &= expect(test_add_projectile_on_square(
                     &world, 0, (unsigned short)((THING_TYPE_SENSOR << 10) | 0)),
                 "place projectile before C006 generator sensor chain");
    ok &= expect(test_schedule_future_projectile_move(&world),
                 "schedule future projectile move before C006 generation");
    memset(&input, 0, sizeof(input));
    memset(&result, 0, sizeof(result));
    ok &= expect(prime_generator_sensor(&world),
                 "prime generator sensor behind projectile");
    ok &= expect(schedule_generator_trigger(&world),
                 "schedule generator on projectile square");
    ok &= expect(F0884_ORCH_AdvanceOneTick_Compat(&world, &input, &result) == ORCH_OK,
                 "advance generator projectile-preserve tick");
    ok &= expect(world.things->squareFirstThings[0] == (unsigned short)((THING_TYPE_GROUP << 10) | 0),
                 "C006 generated group links ahead of projectile square chain");
    ok &= expect(world.things->groups[0].next == test_make_thing_ref(THING_TYPE_PROJECTILE, 0, 0),
                 "C006 generated group preserves projectile as next thing");
    ok &= expect(world.things->projectiles[0].next == (unsigned short)((THING_TYPE_SENSOR << 10) | 0) &&
                 world.things->projectiles[0].eventIndex != 0xFFFFu &&
                 world.things->rawThingData[THING_TYPE_PROJECTILE][6] ==
                     (unsigned char)(world.things->projectiles[0].eventIndex & 0xffu) &&
                 world.things->rawThingData[THING_TYPE_PROJECTILE][7] ==
                     (unsigned char)(world.things->projectiles[0].eventIndex >> 8),
                 "C006 generated insertion does not remove projectile thing/event index");
    ok &= expect(test_timeline_keeps_future_projectile_move(&world),
                 "C006 generated insertion leaves projectile move event queued");

    F0883_WORLD_Free_Compat(&world);
    return ok ? 0 : 1;
}


static int test_schedule_creature_tick_now(struct GameWorld_Compat* world, int groupIndex) {
    struct TimelineEvent_Compat event;
    if (!world) return 0;
    memset(&event, 0, sizeof(event));
    event.kind = TIMELINE_EVENT_CREATURE_TICK;
    event.fireAtTick = world->gameTick;
    event.mapIndex = 0;
    event.mapX = 1;
    event.mapY = 1;
    event.aux0 = groupIndex;
    event.aux1 = 0;
    event.aux2 = AI_STATE_WANDER;
    return F0721_TIMELINE_Schedule_Compat(&world->timeline, &event) == 1;
}

static int test_timeline_lacks_projectile_move(const struct GameWorld_Compat* world) {
    int i;
    if (!world) return 0;
    for (i = 0; i < world->timeline.count; ++i) {
        if (world->timeline.events[i].kind == TIMELINE_EVENT_PROJECTILE_MOVE &&
            world->timeline.events[i].aux0 == 0) {
            return 0;
        }
    }
    return 1;
}

static int test_timeline_keeps_only_projectile_move_cell(
    const struct GameWorld_Compat* world,
    int projectileIndex,
    int cell)
{
    int i;
    int count = 0;

    if (!world) return 0;
    for (i = 0; i < world->timeline.count; ++i) {
        const struct TimelineEvent_Compat* event = &world->timeline.events[i];
        if (event->kind != TIMELINE_EVENT_PROJECTILE_MOVE ||
            event->aux0 != projectileIndex) {
            continue;
        }
        if (event->cell != cell) return 0;
        ++count;
    }
    return count == 1;
}

static int test_c006_f0267_ordinary_moving_group_source_projectile_is_removed(void) {
    struct GameWorld_Compat world;
    struct TickInput_Compat input;
    struct TickResult_Compat result;
    struct TimelineEvent_Compat duplicateMove;
    struct DungeonGroup_Compat* group;
    int ok = 1;

    if (!build_world(&world)) {
        fprintf(stderr, "FAIL: build_world ordinary group projectile impact\n");
        return 1;
    }

    world.things->projectiles = (struct DungeonProjectile_Compat*)calloc(1, sizeof(*world.things->projectiles));
    if (!world.things->projectiles) {
        F0883_WORLD_Free_Compat(&world);
        return 1;
    }
    world.things->projectileCount = 1;
    world.things->thingCounts[THING_TYPE_PROJECTILE] = 1;
    world.things->weapons = (struct DungeonWeapon_Compat*)calloc(1, sizeof(*world.things->weapons));
    world.things->rawThingData[THING_TYPE_WEAPON] = (unsigned char*)calloc(1, 4);
    if (!world.things->weapons || !world.things->rawThingData[THING_TYPE_WEAPON]) return 1;
    world.things->weaponCount = 1;
    world.things->thingCounts[THING_TYPE_WEAPON] = 1;
    world.things->weapons[0].next = THING_ENDOFLIST;
    world.things->rawThingData[THING_TYPE_WEAPON][0] = 0xfe;
    world.things->rawThingData[THING_TYPE_WEAPON][1] = 0xff;
    world.things->rawThingData[THING_TYPE_WEAPON][2] = 0;

    group = &world.things->groups[0];
    group->next = test_make_thing_ref(THING_TYPE_PROJECTILE, 0, 0);
    group->slot = THING_ENDOFLIST;
    group->creatureType = 0;
    group->cells = 0;
    group->health[0] = 50;
    group->count = 0;
    group->direction = 1;
    world.things->squareFirstThings[0] = test_make_thing_ref(THING_TYPE_GROUP, 0, 0);
    world.things->projectiles[0].next = (unsigned short)((THING_TYPE_SENSOR << 10) | 0);
    world.things->projectiles[0].slot = test_make_thing_ref(THING_TYPE_WEAPON, 0, 0);
    world.things->projectiles[0].attack = 5;
    world.things->projectiles[0].kineticEnergy = 5;
    world.things->projectiles[0].eventIndex = 77;
    world.things->rawThingData[THING_TYPE_PROJECTILE] =
        (unsigned char*)calloc(1, 8);
    if (!world.things->rawThingData[THING_TYPE_PROJECTILE]) return 1;
    world.things->rawThingData[THING_TYPE_PROJECTILE][0] = 0;
    world.things->rawThingData[THING_TYPE_PROJECTILE][1] = 0x0c;
    world.things->rawThingData[THING_TYPE_PROJECTILE][2] = 0x00;
    world.things->rawThingData[THING_TYPE_PROJECTILE][3] = 0x14;
    world.things->rawThingData[THING_TYPE_PROJECTILE][4] = 5;
    world.things->rawThingData[THING_TYPE_PROJECTILE][5] = 5;
    world.things->rawThingData[THING_TYPE_PROJECTILE][6] = 77;
    world.things->rawThingData[THING_TYPE_PROJECTILE][7] = 0;
    test_sync_group_raw_c04_record(world.things, 0);

    memset(&world.creatureAI[0], 0, sizeof(world.creatureAI[0]));
    world.creatureAICount = 1;
    world.creatureAI[0].stateKind = AI_STATE_WANDER;
    world.creatureAI[0].creatureType = 0;
    world.creatureAI[0].groupMapIndex = 0;
    world.creatureAI[0].groupMapX = 1;
    world.creatureAI[0].groupMapY = 1;
    world.creatureAI[0].groupCells = group->cells;
    world.creatureAI[0].groupDirection = 1;
    world.creatureAI[0].reserved0 = 0;

    ok &= expect(test_schedule_future_projectile_move(&world),
                 "MOVESENS.C:297/F0214 queues projectile event before ordinary group impact");
    /* A malformed/imported duplicate must not turn F0214 into a slot-wide
     * deletion: the original routine consumes only C14.EventIndex. */
    memset(&duplicateMove, 0, sizeof(duplicateMove));
    duplicateMove.kind = TIMELINE_EVENT_PROJECTILE_MOVE;
    duplicateMove.fireAtTick = world.gameTick + 101u;
    duplicateMove.mapIndex = 0;
    duplicateMove.mapX = 1;
    duplicateMove.mapY = 1;
    duplicateMove.cell = 1;
    duplicateMove.aux0 = 0;
    ok &= expect(F0721_TIMELINE_Schedule_Compat(&world.timeline, &duplicateMove) == 1,
                 "queue exact C14.EventIndex target after independent C49 owner");
    ok &= expect(test_schedule_creature_tick_now(&world, 0),
                 "GROUP.C:1928/2175 ordinary group tick enters F0267 from real source square");
    /* F0214 consumes C14.EventIndex, not a projectile-slot sweep.  The
     * earlier C37 insertion shifts the selected later C49 from index two. */
    world.things->projectiles[0].eventIndex = 2;
    world.things->rawThingData[THING_TYPE_PROJECTILE][6] = 2;
    world.things->rawThingData[THING_TYPE_PROJECTILE][7] = 0;
    world.projectiles.entries[0].slotIndex = 0;
    world.projectiles.entries[0].reserved3 = 1;
    world.projectiles.entries[0].mapIndex = 0;
    world.projectiles.entries[0].mapX = 1;
    world.projectiles.entries[0].mapY = 1;
    world.projectiles.entries[0].cell = 0;
    world.projectiles.count = 1;
    memset(&input, 0, sizeof(input));
    memset(&result, 0, sizeof(result));
    ok &= expect(F0884_ORCH_AdvanceOneTick_Compat(&world, &input, &result) == ORCH_OK,
                 "advance ordinary C37/F0267 projectile impact tick");
    ok &= expect(world.things->squareFirstThings[0] == (unsigned short)((THING_TYPE_SENSOR << 10) | 0),
                 "MOVESENS.C:289-301 source projectile removed before group leaves source square");
    ok &= expect(world.things->squareFirstThings[1] == test_make_thing_ref(THING_TYPE_GROUP, 0, 0),
                 "MOVESENS.C:432-435 nonlethal ordinary group impact still permits F0267 movement");
    ok &= expect(world.things->groups[0].next == THING_ENDOFLIST &&
                 world.things->groups[0].health[0] == 45 &&
                 world.things->projectiles[0].next == THING_NONE &&
                 world.things->projectiles[0].eventIndex == 0xFFFFu,
                 "PROJEXPL.C:515-608 applies projectile hit and unlinks projectile thing");
    ok &= expect(world.projectiles.entries[0].reserved3 == 0 &&
                 world.projectiles.count == 0,
                 "MOVESENS.C:297 plus PROJEXPL.C:607-608 deletes projectile event and thing");
    ok &= expect(test_timeline_keeps_only_projectile_move_cell(&world, 0, 0),
                 "F0214 removes only C14.EventIndex and preserves earlier same-slot C49");
    ok &= expect(world.creatureAICount == 1 &&
                 world.creatureAI[0].groupMapX == 2 &&
                 world.creatureAI[0].groupMapY == 1,
                 "ordinary moving group active state follows successful F0267 move");

    F0883_WORLD_Free_Compat(&world);
    return ok ? 0 : 1;
}


static int test_c006_f0267_ordinary_moving_group_lethal_projectile_blocks_move(void) {
    struct GameWorld_Compat world;
    struct TickInput_Compat input;
    struct TickResult_Compat result;
    struct DungeonGroup_Compat* group;
    int ok = 1;

    if (!build_world(&world)) {
        fprintf(stderr, "FAIL: build_world ordinary group lethal projectile impact\n");
        return 1;
    }

    world.things->projectiles = (struct DungeonProjectile_Compat*)calloc(1, sizeof(*world.things->projectiles));
    if (!world.things->projectiles) {
        F0883_WORLD_Free_Compat(&world);
        return 1;
    }
    world.things->projectileCount = 1;
    world.things->thingCounts[THING_TYPE_PROJECTILE] = 1;
    world.things->weapons = (struct DungeonWeapon_Compat*)calloc(1, sizeof(*world.things->weapons));
    world.things->rawThingData[THING_TYPE_WEAPON] = (unsigned char*)calloc(1, 4);
    if (!world.things->weapons || !world.things->rawThingData[THING_TYPE_WEAPON]) return 1;
    world.things->weaponCount = 1;
    world.things->thingCounts[THING_TYPE_WEAPON] = 1;
    world.things->weapons[0].next = THING_ENDOFLIST;
    world.things->rawThingData[THING_TYPE_WEAPON][0] = 0xfe;
    world.things->rawThingData[THING_TYPE_WEAPON][1] = 0xff;
    world.things->rawThingData[THING_TYPE_WEAPON][2] = 0;

    group = &world.things->groups[0];
    group->next = test_make_thing_ref(THING_TYPE_PROJECTILE, 0, 0);
    group->slot = THING_ENDOFLIST;
    group->creatureType = 0;
    group->cells = 0;
    group->health[0] = 10;
    group->count = 0;
    group->direction = 1;
    world.things->squareFirstThings[0] = test_make_thing_ref(THING_TYPE_GROUP, 0, 0);
    world.things->projectiles[0].next = (unsigned short)((THING_TYPE_SENSOR << 10) | 0);
    world.things->projectiles[0].slot = test_make_thing_ref(THING_TYPE_WEAPON, 0, 0);
    world.things->projectiles[0].attack = 10;
    world.things->projectiles[0].kineticEnergy = 10;
    world.things->projectiles[0].eventIndex = 77;
    world.things->rawThingData[THING_TYPE_PROJECTILE] =
        (unsigned char*)calloc(1, 8);
    if (!world.things->rawThingData[THING_TYPE_PROJECTILE]) return 1;
    world.things->rawThingData[THING_TYPE_PROJECTILE][0] = 0;
    world.things->rawThingData[THING_TYPE_PROJECTILE][1] = 0x0c;
    world.things->rawThingData[THING_TYPE_PROJECTILE][2] = 0x00;
    world.things->rawThingData[THING_TYPE_PROJECTILE][3] = 0x14;
    world.things->rawThingData[THING_TYPE_PROJECTILE][4] = 10;
    world.things->rawThingData[THING_TYPE_PROJECTILE][5] = 10;
    world.things->rawThingData[THING_TYPE_PROJECTILE][6] = 77;
    world.things->rawThingData[THING_TYPE_PROJECTILE][7] = 0;
    test_sync_group_raw_c04_record(world.things, 0);

    memset(&world.creatureAI[0], 0, sizeof(world.creatureAI[0]));
    world.creatureAICount = 1;
    world.creatureAI[0].stateKind = AI_STATE_WANDER;
    world.creatureAI[0].creatureType = 0;
    world.creatureAI[0].groupMapIndex = 0;
    world.creatureAI[0].groupMapX = 1;
    world.creatureAI[0].groupMapY = 1;
    world.creatureAI[0].groupCells = group->cells;
    world.creatureAI[0].groupDirection = 1;
    world.creatureAI[0].reserved0 = 0;

    ok &= expect(test_schedule_future_projectile_move(&world),
                 "schedule projectile event before lethal ordinary group impact");
    ok &= expect(test_schedule_creature_tick_now(&world, 0),
                 "schedule ordinary group movement tick for lethal projectile impact");
    /* The queued C49 follows the due C37 after sorted insertion. */
    world.things->projectiles[0].eventIndex = 1;
    world.things->rawThingData[THING_TYPE_PROJECTILE][6] = 1;
    world.things->rawThingData[THING_TYPE_PROJECTILE][7] = 0;
    world.projectiles.entries[0].slotIndex = 0;
    world.projectiles.entries[0].reserved3 = 1;
    world.projectiles.entries[0].mapIndex = 0;
    world.projectiles.entries[0].mapX = 1;
    world.projectiles.entries[0].mapY = 1;
    world.projectiles.entries[0].cell = 0;
    world.projectiles.count = 1;
    memset(&input, 0, sizeof(input));
    memset(&result, 0, sizeof(result));
    ok &= expect(F0884_ORCH_AdvanceOneTick_Compat(&world, &input, &result) == ORCH_OK,
                 "advance lethal ordinary C37/F0267 projectile impact tick");
    ok &= expect(world.things->squareFirstThings[0] == (unsigned short)((THING_TYPE_SENSOR << 10) | 0),
                 "lethal ordinary group impact removes group and projectile from source chain");
    ok &= expect(world.things->squareFirstThings[1] == THING_ENDOFLIST,
                 "lethal ordinary group impact blocks successful F0267 movement");
    ok &= expect(world.things->groups[0].next == THING_NONE &&
                 world.things->groups[0].health[0] == 0,
                 "lethal ordinary group impact marks group slot unused/dead");
    ok &= expect(test_timeline_lacks_projectile_move(&world),
                 "lethal ordinary group impact deletes queued projectile move");

    F0883_WORLD_Free_Compat(&world);
    return ok ? 0 : 1;
}

static int test_c006_generated_group_not_allowed_drops_without_insertion(void) {
    struct GameWorld_Compat world;
    struct TickInput_Compat input;
    struct TickResult_Compat result;
    int ok = 1;

    if (!build_world(&world)) {
        fprintf(stderr, "FAIL: build_world generated disallowed group\n");
        return 1;
    }

    world.dungeon->maps[0].allowedCreatureTypes[0] = 1;
    memset(&input, 0, sizeof(input));
    memset(&result, 0, sizeof(result));
    ok &= expect(prime_generator_sensor(&world), "prime disallowed generator sensor");
    ok &= expect(schedule_generator_trigger(&world), "schedule disallowed generator");
    ok &= expect(F0884_ORCH_AdvanceOneTick_Compat(&world, &input, &result) == ORCH_OK,
                 "advance disallowed generator tick");
    ok &= expect(world.things->squareFirstThings[0] == (unsigned short)((THING_TYPE_SENSOR << 10) | 0),
                 "disallowed C006 group is not linked onto target square");
    ok &= expect(world.things->groups[0].next == THING_ENDOFLIST &&
                 world.things->groups[0].creatureType == 0,
                 "disallowed C006 group slot remains unlinked after F0267 rejection");
    ok &= expect(world.creatureAICount == 0,
                 "disallowed C006 group does not seed active state");
    ok &= expect(world.timeline.count == 1 &&
                 world.timeline.events[0].kind == TIMELINE_EVENT_GROUP_GENERATOR &&
                 world.timeline.events[0].aux0 == GENERATOR_EVENT_AUX0_REENABLE,
                 "disallowed C006 keeps only C65 re-enable event");
    ok &= expect(result.emissionCount == 1 &&
                 result.emissions[0].kind == EMIT_SOUND_REQUEST &&
                 result.emissions[0].payload[0] == DM1_SND_BUZZ,
                 "disallowed C006 keeps only sensor-audible buzz");

    F0883_WORLD_Free_Compat(&world);
    return ok ? 0 : 1;
}

static int test_event60_group_not_allowed_drops_carried_slot_without_retry(void) {
    struct GameWorld_Compat world;
    struct TickInput_Compat input;
    struct TickResult_Compat result;
    struct TimelineEvent_Compat event;
    int ok = 1;

    if (!build_world(&world)) {
        fprintf(stderr, "FAIL: build_world event60 disallowed group\n");
        return 1;
    }

    world.dungeon->maps[0].allowedCreatureTypes[0] = 1;
    world.things->weapons = (struct DungeonWeapon_Compat*)calloc(1, sizeof(*world.things->weapons));
    world.things->rawThingData[THING_TYPE_WEAPON] =
        (unsigned char*)calloc(1, 4);
    if (!world.things->weapons || !world.things->rawThingData[THING_TYPE_WEAPON]) {
        F0883_WORLD_Free_Compat(&world);
        fprintf(stderr, "FAIL: allocate disallowed carried weapon\n");
        return 1;
    }
    world.things->weaponCount = 1;
    world.things->thingCounts[THING_TYPE_WEAPON] = 1;
    world.things->weapons[0].next = THING_ENDOFLIST;
    world.things->rawThingData[THING_TYPE_WEAPON][0] = 0xfeu;
    world.things->rawThingData[THING_TYPE_WEAPON][1] = 0xffu;
    world.things->groups[0].next = THING_ENDOFLIST;
    world.things->groups[0].slot = (unsigned short)((THING_TYPE_WEAPON << 10) | 0);
    world.things->groups[0].creatureType = 0;
    test_sync_group_raw_c04_type(world.things, 0, 0);
    test_sync_group_raw_c04_next(world.things, 0, THING_ENDOFLIST);
    world.things->groups[0].cells = RUNTIME_GROUP_CELLS_SINGLE_CENTERED;
    world.things->groups[0].health[0] = 180;
    world.things->groups[0].count = 0;
    test_sync_group_raw_c04_record(world.things, 0);

    memset(&input, 0, sizeof(input));
    memset(&result, 0, sizeof(result));
    memset(&event, 0, sizeof(event));
    event.kind = TIMELINE_EVENT_MOVE_GROUP_SILENT;
    event.fireAtTick = world.gameTick;
    event.mapIndex = 0;
    event.mapX = 1;
    event.mapY = 1;
    event.aux0 = 0;

    ok &= expect(F0721_TIMELINE_Schedule_Compat(&world.timeline, &event) == 1,
                 "schedule event60 disallowed group");
    ok &= expect(F0884_ORCH_AdvanceOneTick_Compat(&world, &input, &result) == ORCH_OK,
                 "advance event60 disallowed group");
    ok &= expect(world.things->squareFirstThings[0] == (unsigned short)((THING_TYPE_SENSOR << 10) | 0) &&
                 test_count_chain_type(world.things, world.things->squareFirstThings[0],
                                       THING_TYPE_WEAPON) == 1,
                 "event60 disallowed group drops carried slot on destination square");
    ok &= expect(world.things->weapons[0].next == THING_ENDOFLIST,
                 "event60 disallowed carried slot terminates destination chain");
    ok &= expect(world.things->groups[0].slot == (unsigned short)((THING_TYPE_WEAPON << 10) | 0) &&
                 world.things->groups[0].next == THING_ENDOFLIST,
                 "event60 disallowed group retains F0189 source Slot unlinked");
    ok &= expect(world.creatureAICount == 0 && world.timeline.count == 0,
                 "event60 disallowed group does not insert or schedule retry");

    F0883_WORLD_Free_Compat(&world);
    return ok ? 0 : 1;
}

static int test_event60_deferred_group_preserves_projectile_without_impact(void) {
    struct GameWorld_Compat world;
    struct TickInput_Compat input;
    struct TickResult_Compat result;
    struct TimelineEvent_Compat event;
    int ok = 1;

    if (!build_world(&world)) {
        fprintf(stderr, "FAIL: build_world event60 projectile preserve\n");
        return 1;
    }

    ok &= expect(test_add_projectile_on_square(&world, 1, THING_ENDOFLIST),
                 "place projectile on event60 target square");
    ok &= expect(test_schedule_future_projectile_move(&world),
                 "schedule future projectile move before event60 insertion");
    world.things->groups[0].next = THING_ENDOFLIST;
    world.things->groups[0].slot = THING_ENDOFLIST;
    world.things->groups[0].creatureType = 0;
    world.things->groups[0].cells = RUNTIME_GROUP_CELLS_SINGLE_CENTERED;
    world.things->groups[0].health[0] = 180;
    world.things->groups[0].count = 0;

    memset(&input, 0, sizeof(input));
    memset(&result, 0, sizeof(result));
    memset(&event, 0, sizeof(event));
    event.kind = TIMELINE_EVENT_MOVE_GROUP_SILENT;
    event.fireAtTick = world.gameTick;
    event.mapIndex = 0;
    event.mapX = 2;
    event.mapY = 1;
    event.aux0 = 0;

    ok &= expect(F0721_TIMELINE_Schedule_Compat(&world.timeline, &event) == 1,
                 "schedule event60 insertion onto projectile square");
    /* Event 60 is inserted ahead of the future C49, so its physical queue
     * owner moves to index 1 before dispatch and back to index 0 afterward. */
    world.things->projectiles[0].eventIndex = 1;
    world.things->rawThingData[THING_TYPE_PROJECTILE][6] = 1;
    world.things->rawThingData[THING_TYPE_PROJECTILE][7] = 0;
    ok &= expect(F0884_ORCH_AdvanceOneTick_Compat(&world, &input, &result) == ORCH_OK,
                 "advance event60 projectile-preserve tick");
    ok &= expect(world.things->squareFirstThings[1] == (unsigned short)((THING_TYPE_GROUP << 10) | 0),
                 "event60 group links ahead of projectile target chain");
    ok &= expect(world.things->groups[0].next == test_make_thing_ref(THING_TYPE_PROJECTILE, 0, 0),
                 "event60 group preserves projectile as next thing");
    ok &= expect(world.things->projectiles[0].next == THING_ENDOFLIST &&
                 world.things->projectiles[0].eventIndex == 0 &&
                 world.things->rawThingData[THING_TYPE_PROJECTILE][6] == 0 &&
                 world.things->rawThingData[THING_TYPE_PROJECTILE][7] == 0,
                 "event60 insertion does not remove projectile thing/event index");
    ok &= expect(test_timeline_keeps_future_projectile_move(&world),
                 "event60 insertion leaves projectile move event queued");

    F0883_WORLD_Free_Compat(&world);
    return ok ? 0 : 1;
}


int main(void) {
    struct GameWorld_Compat world;
    struct TickInput_Compat input;
    struct TickResult_Compat result;
    struct TimelineEvent_Compat event;
    int ok = 1;
    int rc;
    unsigned int generatorTriggerTick;

    if (getenv("FIRESTAFF_FOCUS_F0186") != NULL) {
        if (test_f0186_junk_bones_reserve_and_reclamation_rng() != 0) return 1;
        return test_f0186_junk_bones_reserve_exhaustion_rng();
    }
    if (getenv("FIRESTAFF_FOCUS_F0186_DEATH") != NULL)
        return test_event60_group_pit_fall_death_drops_carried_slot();
    if (getenv("FIRESTAFF_FOCUS_F0267_GENERATED_TELEPORTERS") != NULL) {
        if (test_c006_generated_group_teleports_cross_map_before_link() != 0)
            return 1;
        if (test_c006_fresh_party_map_teleporter_rotates_raw_c04() != 0)
            return 1;
        return test_c006_generated_group_multi_hop_teleporter_buzzes_each_audible_hop();
    }
    if (getenv("FIRESTAFF_FOCUS_F0214") != NULL) {
        return test_c006_f0267_ordinary_moving_group_source_projectile_is_removed();
    }

    if (!build_world(&world)) {
        fprintf(stderr, "FAIL: build_world\n");
        return 1;
    }

    memset(&input, 0, sizeof(input));
    memset(&result, 0, sizeof(result));
    memset(&event, 0, sizeof(event));
    event.kind = TIMELINE_EVENT_GROUP_GENERATOR;
    event.fireAtTick = 0;
    event.mapIndex = 0;
    event.mapX = 1;
    event.mapY = 1;
    event.aux0 = GENERATOR_EVENT_AUX0_REENABLE;

    ok &= expect(F0721_TIMELINE_Schedule_Compat(&world.timeline, &event) == 1,
                 "schedule C65 generator re-enable event");
    rc = F0884_ORCH_AdvanceOneTick_Compat(&world, &input, &result);
    ok &= expect(rc == ORCH_OK, "advance one tick");
    ok &= expect(world.things->sensors[0].sensorType == 3,
                 "armed sensor before disabled sensor is unchanged");
    ok &= expect(world.things->sensors[1].sensorType == RUNTIME_SENSOR_TYPE_FLOOR_GROUP_GENERATOR,
                 "first disabled sensor is re-enabled as C006");
    ok &= expect(world.things->sensors[1].sensorData == 7,
                 "re-enabled sensor preserves payload data");
    ok &= expect(world.things->sensors[2].sensorType == RUNTIME_SENSOR_TYPE_DISABLED,
                 "second disabled sensor remains disabled");
    ok &= expect(world.timeline.count == 0, "re-enable event is consumed");

    memset(&result, 0, sizeof(result));
    memset(&event, 0, sizeof(event));
    world.things->sensors[0].sensorType = RUNTIME_SENSOR_TYPE_FLOOR_GROUP_GENERATOR;
    world.things->sensors[0].sensorData = 0;
    world.things->sensors[0].value = 1;
    world.things->sensors[0].audible = 1;
    world.things->sensors[0].onceOnly = 0;
    world.things->sensors[0].localMultiple = (unsigned short)((2u << 4) | 1u);
    test_sync_sensor_raw_record(world.things, 0);
    event.kind = TIMELINE_EVENT_GROUP_GENERATOR;
    event.fireAtTick = world.gameTick;
    event.mapIndex = 0;
    event.mapX = 1;
    event.mapY = 1;
    event.aux0 = GENERATOR_EVENT_AUX0_TRIGGER;

    ok &= expect(F0721_TIMELINE_Schedule_Compat(&world.timeline, &event) == 1,
                 "schedule C006 generator trigger event");
    generatorTriggerTick = world.gameTick;
    rc = F0884_ORCH_AdvanceOneTick_Compat(&world, &input, &result);
    ok &= expect(rc == ORCH_OK, "advance C006 generator trigger tick");
    ok &= expect(result.emissionCount == 2,
                 "audible C006 generator emits F0185 buzz plus sensor-audible buzz");
    ok &= expect(result.emissions[0].kind == EMIT_SOUND_REQUEST &&
                 result.emissions[1].kind == EMIT_SOUND_REQUEST,
                 "audible C006 generator emits sound request kinds");
    ok &= expect(result.emissions[0].payload[0] == DM1_SND_BUZZ &&
                 result.emissions[1].payload[0] == DM1_SND_BUZZ,
                 "audible C006 generator requests M560_SOUND_BUZZ twice");
    ok &= expect(result.emissions[0].payload[1] == 1 && result.emissions[0].payload[2] == 1 &&
                 result.emissions[1].payload[1] == 1 && result.emissions[1].payload[2] == 1,
                 "audible C006 generator sounds keep source square coordinates");
    ok &= expect(world.things->groupCount == 1,
                 "C006 generator materializes one group slot");
    ok &= expect(world.things->squareFirstThings[0] == (unsigned short)((THING_TYPE_GROUP << 10) | 0),
                 "C006 generator links group at square head");
    ok &= expect(world.things->groups[0].next == (unsigned short)((THING_TYPE_SENSOR << 10) | 0),
                 "C006 generated group preserves prior sensor chain as next thing");
    ok &= expect(world.things->groups[0].creatureType == 0 &&
                 world.things->groups[0].count == 0 &&
                 world.things->groups[0].cells == RUNTIME_GROUP_CELLS_SINGLE_CENTERED,
                 "C006 generated single creature group has source fields");
    ok &= expect(world.things->groups[0].health[0] > 0 &&
                 world.things->groups[0].health[1] == 0 &&
                 world.things->groups[0].health[2] == 0 &&
                 world.things->groups[0].health[3] == 0,
                 "C006 generated group writes HP only for live creature slots");
    ok &= expect(world.creatureAICount == 1 &&
                 world.creatureAI[0].stateKind == AI_STATE_WANDER &&
                 world.creatureAI[0].groupMapX == 1 &&
                 world.creatureAI[0].groupMapY == 1,
                 "C006 generated party-map group seeds active group state");
    ok &= expect(world.things->sensors[0].sensorType == RUNTIME_SENSOR_TYPE_DISABLED,
                 "C006 generator disables sensor while re-enable delay is pending");
    ok &= expect(world.timeline.count == 2,
                 "C006 generator schedules C37 wander and C65 re-enable events");
    ok &= expect(world.timeline.events[0].kind == TIMELINE_EVENT_CREATURE_REACTION &&
                 world.timeline.events[0].fireAtTick == generatorTriggerTick + 1u &&
                 world.timeline.events[0].mapIndex == 0 &&
                 world.timeline.events[0].mapX == 1 &&
                 world.timeline.events[0].mapY == 1 &&
                 world.timeline.events[0].aux0 == 0 &&
                 world.timeline.events[0].aux1 == 0 &&
                 world.timeline.events[0].aux2 == DM1_EVENT_UPDATE_BEHAVIOR_GROUP,
                 "C006 generated group schedules source C37 wander at game time +1");
    ok &= expect(world.timeline.events[1].kind == TIMELINE_EVENT_GROUP_GENERATOR &&
                 world.timeline.events[1].aux0 == GENERATOR_EVENT_AUX0_REENABLE,
                 "C006 generator keeps delayed C65 re-enable event after wander event");

    F0883_WORLD_Free_Compat(&world);

    if (!build_world(&world)) {
        fprintf(stderr, "FAIL: rebuild_world_blocked_defer\n");
        return 1;
    }

    memset(&result, 0, sizeof(result));
    memset(&event, 0, sizeof(event));
    world.party.mapX = 1;
    world.party.mapY = 1;
    world.things->sensors[0].sensorType = RUNTIME_SENSOR_TYPE_FLOOR_GROUP_GENERATOR;
    world.things->sensors[0].sensorData = 0;
    world.things->sensors[0].value = 1;
    world.things->sensors[0].audible = 1;
    world.things->sensors[0].onceOnly = 0;
    world.things->sensors[0].localMultiple = (unsigned short)((2u << 4) | 1u);
    test_sync_sensor_raw_record(world.things, 0);
    event.kind = TIMELINE_EVENT_GROUP_GENERATOR;
    event.fireAtTick = world.gameTick;
    event.mapIndex = 0;
    event.mapX = 1;
    event.mapY = 1;
    event.aux0 = GENERATOR_EVENT_AUX0_TRIGGER;

    ok &= expect(F0721_TIMELINE_Schedule_Compat(&world.timeline, &event) == 1,
                 "schedule blocked C006 generator trigger event");
    generatorTriggerTick = world.gameTick;
    rc = F0884_ORCH_AdvanceOneTick_Compat(&world, &input, &result);
    ok &= expect(rc == ORCH_OK, "advance blocked C006 generator trigger tick");
    ok &= expect(result.emissionCount == 1,
                 "blocked C006 generator emits only sensor-audible buzz before deferred insertion");
    ok &= expect(result.emissions[0].kind == EMIT_SOUND_REQUEST &&
                 result.emissions[0].payload[0] == DM1_SND_BUZZ,
                 "blocked C006 generator keeps audible sensor buzz");
    ok &= expect(world.things->groupCount == 1,
                 "blocked C006 generator keeps initialized group slot for event60");
    ok &= expect(world.things->squareFirstThings[0] == (unsigned short)((THING_TYPE_SENSOR << 10) | 0),
                 "blocked C006 generator does not link group onto occupied square");
    ok &= expect(world.things->groups[0].next == THING_ENDOFLIST,
                 "blocked C006 generator leaves deferred group unlinked");
    ok &= expect(world.creatureAICount == 0,
                 "blocked C006 generator does not seed active group state before insertion");
    ok &= expect(world.timeline.count == 2,
                 "blocked C006 generator schedules C65 re-enable and event60 retry");
    ok &= expect(world.timeline.events[0].kind == TIMELINE_EVENT_GROUP_GENERATOR &&
                 world.timeline.events[0].aux0 == GENERATOR_EVENT_AUX0_REENABLE &&
                 world.timeline.events[0].fireAtTick == generatorTriggerTick + 2u,
                 "blocked C006 generator keeps delayed C65 re-enable first");
    ok &= expect(world.timeline.events[1].kind == TIMELINE_EVENT_MOVE_GROUP_SILENT &&
                 world.timeline.events[1].fireAtTick == generatorTriggerTick + 5u &&
                 world.timeline.events[1].aux0 == 0,
                 "blocked C006 generator schedules silent event60 insertion retry");

    world.party.mapX = 0;
    world.party.mapY = 0;
    while (world.gameTick <= generatorTriggerTick + 5u) {
        memset(&result, 0, sizeof(result));
        rc = F0884_ORCH_AdvanceOneTick_Compat(&world, &input, &result);
        ok &= expect(rc == ORCH_OK, "advance to deferred event60 insertion tick");
    }
    ok &= expect(world.things->squareFirstThings[0] == (unsigned short)((THING_TYPE_GROUP << 10) | 0),
                 "event60 retry links deferred group when destination clears");
    ok &= expect(world.things->groups[0].next == (unsigned short)((THING_TYPE_SENSOR << 10) | 0),
                 "event60 retry preserves target square sensor chain");
    ok &= expect(world.creatureAICount == 1 &&
                 world.creatureAI[0].groupMapX == 1 &&
                 world.creatureAI[0].groupMapY == 1,
                 "event60 retry seeds party-map active group state after insertion");
    ok &= expect(world.timeline.count == 1 &&
                 world.timeline.events[0].kind == TIMELINE_EVENT_CREATURE_REACTION &&
                 world.timeline.events[0].fireAtTick == generatorTriggerTick + 6u,
                 "event60 retry schedules source C37 wander after insertion");

    F0883_WORLD_Free_Compat(&world);
    if (getenv("FIRESTAFF_FOCUS_F0185") != NULL) {
        return ok ? 0 : 1;
    }
    if (!ok) return 1;
    if (test_f0209_active_group_aspect_persists_between_c38_c33() != 0) return 1;
    if (test_f0209_c33_c36_require_source_timeline_ticks() != 0) return 1;
    if (getenv("FIRESTAFF_FOCUS_F0209_ASPECT") != NULL) return 0;
    if (test_f0207_c38_creature_projectile_has_runtime_receipt() != 0) return 1;
    if (test_lord_chaos_adjacent_random_retry() != 0) return 1;
    if (test_c006_generated_group_teleports_cross_map_before_link() != 0) return 1;
    if (test_c006_fresh_party_map_teleporter_rotates_raw_c04() != 0) return 1;
    if (test_c006_generated_group_multi_hop_teleporter_buzzes_each_audible_hop() != 0) return 1;
    if (test_c006_generated_group_falls_through_pit_before_link() != 0) return 1;
    if (test_f0186_junk_bones_reserve_and_reclamation_rng() != 0) return 1;
    if (test_f0186_junk_bones_reserve_exhaustion_rng() != 0) return 1;
    if (test_event60_group_pit_fall_death_drops_carried_slot() != 0) return 1;
    if (test_event60_group_pit_fall_partial_death_drops_fixed_possessions() != 0) return 1;
    if (test_c006_reuses_first_unused_group_slot() != 0) return 1;
    if (test_c006_no_unused_group_slot_does_not_append() != 0) return 1;
    if (test_c006_generated_group_preserves_projectile_without_impact() != 0) return 1;
    if (test_c006_f0267_ordinary_moving_group_source_projectile_is_removed() != 0) return 1;
    if (test_c006_f0267_ordinary_moving_group_lethal_projectile_blocks_move() != 0) return 1;
    if (test_c006_generated_group_not_allowed_drops_without_insertion() != 0) return 1;
    if (test_event60_group_not_allowed_drops_carried_slot_without_retry() != 0) return 1;
    if (test_event60_deferred_group_preserves_projectile_without_impact() != 0) return 1;
    puts("M10_C006_GENERATOR_REENABLE_AND_AUDIO_DISPATCH_OK");
    return 0;
}
