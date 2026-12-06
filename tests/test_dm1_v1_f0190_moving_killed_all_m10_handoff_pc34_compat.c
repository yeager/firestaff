/* ReDMCSB GROUP.C F0190 -> MOVESENS.C F0267 moving death handoff. */
#include "memory_tick_orchestrator_pc34_compat.h"
#include "dm1_v1_movement_edition_policy_pc34_compat.h"
#include "memory_door_action_pc34_compat.h"
#include "dm1_v1_event_timer_pc34_compat.h"
#include "dm1_v1_creature_ai_behavior_pc34_compat.h"

#include <assert.h>
#include <stdio.h>
#include <string.h>

static unsigned short group_thing(int index)
{
    return (unsigned short)((THING_TYPE_GROUP << 10) | (index & 0x03ff));
}

static void run_case(int freeSmokeRow, int movementPolicy, int independentProjection)
{
    struct GameWorld_Compat world;
    struct DungeonThings_Compat things;
    struct DungeonGroup_Compat groups[1];
    struct DungeonExplosion_Compat explosions[1];
    struct DungeonDatState_Compat dungeon;
    struct DungeonMapDesc_Compat maps[2];
    struct DungeonMapTiles_Compat tiles[2];
    unsigned char squareData0[1];
    unsigned char squareData1[1];
    unsigned short firstThings[2];
    unsigned short columns[2] = { 0, 1 };
    unsigned char rawC15[4];
    unsigned char rawC04[16] = {0};
    struct TimelineEvent_Compat event;
    struct TickResult_Compat result;
    struct ExplosionInstance_Compat retainedEffect;
    struct TimelineEvent_Compat retainedEvent;
    unsigned char retainedRaw[4];

    memset(&world, 0, sizeof(world));
    memset(&things, 0, sizeof(things));
    memset(groups, 0, sizeof(groups));
    memset(explosions, 0, sizeof(explosions));
    memset(&dungeon, 0, sizeof(dungeon));
    memset(maps, 0, sizeof(maps));
    memset(tiles, 0, sizeof(tiles));
    memset(squareData0, 0, sizeof(squareData0));
    memset(squareData1, 0, sizeof(squareData1));
    memset(rawC15, 0xff, sizeof(rawC15));
    memset(&event, 0, sizeof(event));
    memset(&result, 0, sizeof(result));

    /* The C08 event opens this source pit; F0249 then moves its C04 group
     * through F0267.  One low-health creature makes F0191 reach F0190's
     * moving killed-all branch on the real source-square route. */
    squareData0[0] = (unsigned char)((DUNGEON_ELEMENT_PIT << 5) |
                                      DUNGEON_SQUARE_MASK_THING_LIST);
    squareData1[0] = 0;
    firstThings[0] = group_thing(0);
    firstThings[1] = THING_NONE;
    maps[0].width = maps[1].width = 1;
    maps[0].height = maps[1].height = 1;
    maps[0].level = 0;
    maps[1].level = 1;
    tiles[0].squareData = squareData0;
    tiles[0].squareCount = 1;
    tiles[1].squareData = squareData1;
    tiles[1].squareCount = 1;
    dungeon.header.mapCount = 2;
    dungeon.header.squareFirstThingCount = 2;
    dungeon.maps = maps;
    dungeon.tiles = tiles;
    dungeon.dungeonColumnCount = 2;
    dungeon.columnsCumulativeSquareFirstThingCount = columns;
    dungeon.loaded = 1;
    dungeon.dm1MoveExplosionLevitationPolicy = movementPolicy;
    dungeon.tilesLoaded = 1;

    groups[0].next = THING_ENDOFLIST;
    groups[0].slot = THING_ENDOFLIST;
    groups[0].creatureType = DM1_CREATURE_TYPE_SKELETON;
    groups[0].count = 0;
    groups[0].cells = 0xffu;
    groups[0].health[0] = 1;
    /* F0515/F0164 requires an actual allocated C04 backing record. A
     * typed-only group cannot prove native physical retirement. */
    rawC04[0] = 0xfe; rawC04[1] = 0xff;
    rawC04[2] = 0xfe; rawC04[3] = 0xff;
    rawC04[4] = groups[0].creatureType; rawC04[5] = 0xff;
    rawC04[6] = 1;
    explosions[0].next = THING_NONE;
    things.loaded = 1;
    things.groups = groups;
    things.rawThingData[THING_TYPE_GROUP] = rawC04;
    things.groupCount = 1;
    things.thingCounts[THING_TYPE_GROUP] = 1;
    /* Source GROUP.C F0190:907-917 calls F0213 for the moving death.
     * Exercise both a real free C15 row and an actual occupied native pool. */
    things.explosions = explosions;
    things.explosionCount = 1;
    things.thingCounts[THING_TYPE_EXPLOSION] = 1;
    things.rawThingData[THING_TYPE_EXPLOSION] = rawC15;
    things.squareFirstThings = firstThings;
    things.squareFirstThingCount = 2;
    world.dungeon = &dungeon;
    world.things = &things;
    world.gameTick = 40;
    world.partyMapIndex = 0;
    world.party.mapIndex = 0;
    F0730_COMBAT_RngInit_Compat(&world.masterRng, 1u);

    if (!freeSmokeRow) {
        struct ExplosionCreateInput_Compat input;
        memset(&input, 0, sizeof(input));
        input.explosionType = C040_EXPLOSION_SMOKE;
        input.attack = 110; input.centered = 1;
        input.cell = EXPLOSION_CELL_CENTERED;
        input.mapIndex = 1; input.currentTick = 40;
        input.ownerKind = input.ownerIndex = input.creatorProjectileSlot = -1;
        assert(F0887_ORCH_CreateSourceExplosion_Compat(&world, &input, 0));
        retainedEffect = world.explosions.entries[0];
        retainedEvent = world.timeline.events[0];
        memcpy(retainedRaw, rawC15, sizeof(retainedRaw));
    }

    if (independentProjection) {
        struct F0267ThingMoveRequestPc34Compat request = {0};
        struct F0267ThingMoveResultPc34Compat move;
        assert(!freeSmokeRow && movementPolicy == DM1_MOVE_EXPLOSION_LATER_LEVITATES);
        /* Explicit synthetic projection layout: source C15 slot0 is bound
         * to compact runtime slot5. No physical source owner is invented. */
        world.explosions.entries[5] = world.explosions.entries[0];
        world.explosions.entries[5].slotIndex = 5;
        memset(&world.explosions.entries[0], 0, sizeof(world.explosions.entries[0]));
        world.timeline.events[0].aux0 = 5;
        request.thing = THING_TYPE_EXPLOSION << 10;
        request.sourceMapIndex = 1;
        request.destinationMapIndex = 0;
        assert(F0267_MOVE_MoveThingOnLoadedChain_Compat(&world, &request, &move));
        assert(move.moved && move.finalMapIndex == 0 && move.timelineRelocationCount == 1);
        assert(world.explosions.count == 1 && world.timeline.count == 1);
        assert(world.explosions.entries[5].mapIndex == 0 &&
               world.explosions.entries[5].slotIndex == 5 &&
               world.timeline.events[0].mapIndex == 0 && world.timeline.events[0].aux0 == 5);
        assert(groups[0].health[0] == 1 && groups[0].next == request.thing);
        for (int step = 0; step < 3; ++step) {
            ++world.gameTick;
            assert(F0887_ORCH_DispatchTimelineEvents_Compat(&world, &result) >= 1);
        }
        assert(world.explosions.count == 0 && world.timeline.count == 0 &&
               explosions[0].next == THING_NONE && rawC15[0] == 0xff && rawC15[1] == 0xff);
        assert(groups[0].health[0] == 1 && groups[0].next == THING_ENDOFLIST &&
               F0511_DUNGEON_GetSquareFirstThing_Compat(&dungeon,&things,0,0,0) == group_thing(0) &&
               F0511_DUNGEON_GetSquareFirstThing_Compat(&dungeon,&things,1,0,0) == THING_ENDOFLIST);
        return;
    }

    if (movementPolicy == DM1_MOVE_EXPLOSION_UNADMITTED) {
        struct F0267ThingMoveRequestPc34Compat request;
        struct F0267ThingMoveResultPc34Compat move;
        struct RngState_Compat rngBefore = world.masterRng;
        unsigned short headsBefore[2], columnsBefore[2];
        unsigned char squaresBefore[2] = { squareData0[0], squareData1[0] };
        assert(!freeSmokeRow); /* Existing native F0213 owner is the input. */
        memcpy(headsBefore, firstThings, sizeof(headsBefore));
        memcpy(columnsBefore, columns, sizeof(columnsBefore));
        memset(&request, 0, sizeof(request));
        request.thing = THING_TYPE_EXPLOSION << 10;
        request.sourceMapIndex = 1;
        request.destinationMapIndex = 0;
        assert(!F0267_MOVE_MoveThingOnLoadedChain_Compat(&world, &request, &move));
        assert(!move.valid && !move.moved);
        assert(!memcmp(&retainedEffect, &world.explosions.entries[0], sizeof(retainedEffect)));
        assert(!memcmp(&retainedEvent, world.timeline.events, sizeof(retainedEvent)));
        assert(world.timeline.count == 1 && world.explosions.count == 1);
        assert(!memcmp(retainedRaw, rawC15, sizeof(retainedRaw)));
        assert(!memcmp(headsBefore, firstThings, sizeof(headsBefore)));
        assert(!memcmp(columnsBefore, columns, sizeof(columnsBefore)));
        assert(squareData0[0] == squaresBefore[0] && squareData1[0] == squaresBefore[1]);
        assert(!memcmp(&rngBefore, &world.masterRng, sizeof(rngBefore)));
        return;
    }

    event.kind = TIMELINE_EVENT_SQUARE_STATE;
    event.fireAtTick = world.gameTick;
    event.mapIndex = 0;
    event.mapX = 0;
    event.mapY = 0;
    event.aux0 = DM1_EVENT_PIT;
    event.aux1 = DOOR_EFFECT_SET;
    assert(F0721_TIMELINE_Schedule_Compat(&world.timeline, &event));
    assert(F0887_ORCH_DispatchTimelineEvents_Compat(&world, &result) >= 1);

    assert((squareData0[0] & 0x08u) != 0);
    assert(groups[0].health[0] == 0 && groups[0].next == THING_NONE);
    assert(rawC04[0] == 0xff && rawC04[1] == 0xff);
    /* G0243 Skeleton attributes1280 have size0: F0190 requests110.
     * Native centered C040 is payload6ea8 and C25 uses source T+1. */
    assert(explosions[0].next == THING_ENDOFLIST);
    assert(rawC15[0] == 0xfe && rawC15[1] == 0xff);
    assert(rawC15[2] == 0xa8 && rawC15[3] == 110);
    assert(world.explosions.count == 1 && world.timeline.count == 1);
    assert(world.timeline.events[0].fireAtTick == 41u);
    int smokeMap = !freeSmokeRow || movementPolicy == DM1_MOVE_EXPLOSION_EARLY_FALLS ? 1 : 0;
    assert(world.timeline.events[0].mapIndex == smokeMap);
    assert(world.explosions.entries[0].mapIndex == smokeMap);
    assert(F0511_DUNGEON_GetSquareFirstThing_Compat(&dungeon, &things, 0, 0, 0) ==
           (smokeMap == 0 ? (THING_TYPE_EXPLOSION << 10) : THING_ENDOFLIST));
    assert(F0511_DUNGEON_GetSquareFirstThing_Compat(&dungeon, &things, 1, 0, 0) ==
           (smokeMap == 1 ? (THING_TYPE_EXPLOSION << 10) : THING_ENDOFLIST));
    if (!freeSmokeRow) {
        assert(!memcmp(&retainedEffect, &world.explosions.entries[0], sizeof(retainedEffect)));
        assert(!memcmp(&retainedEvent, &world.timeline.events[0], sizeof(retainedEvent)));
        assert(!memcmp(retainedRaw, rawC15, sizeof(retainedRaw)));
        assert(F0511_DUNGEON_GetSquareFirstThing_Compat(&dungeon, &things, 1, 0, 0) ==
               (THING_TYPE_EXPLOSION << 10));
    }
    for (int step = 0; step < 3; ++step) {
        ++world.gameTick;
        assert(F0887_ORCH_DispatchTimelineEvents_Compat(&world, &result) >= 1);
        if (step < 2) {
            assert(explosions[0].attack == (step == 0 ? 70 : 30));
            assert(world.explosions.count == 1);
        }
    }
    assert(F0511_DUNGEON_GetSquareFirstThing_Compat(&dungeon, &things, 0, 0, 0) == THING_ENDOFLIST);
    assert(F0511_DUNGEON_GetSquareFirstThing_Compat(&dungeon, &things, 1, 0, 0) == THING_ENDOFLIST);
    /* Pool exhaustion must not manufacture a runtime-only effect; a real
     * effect must retire its physical/raw/runtime/timer ownership. */
    assert(world.explosions.count == 0);
    assert(explosions[0].next == THING_NONE);
    assert(rawC15[0] == 0xff && rawC15[1] == 0xff);
    assert(world.timeline.count == 0);
}

int main(void)
{
    run_case(0, DM1_MOVE_EXPLOSION_PC34_DEFAULT, 0);
    run_case(1, DM1_MOVE_EXPLOSION_PC34_DEFAULT, 0);
    run_case(1, DM1_MOVE_EXPLOSION_EARLY_FALLS, 0);
    run_case(1, DM1_MOVE_EXPLOSION_LATER_LEVITATES, 0);
    run_case(0, DM1_MOVE_EXPLOSION_UNADMITTED, 0);
    run_case(0, DM1_MOVE_EXPLOSION_LATER_LEVITATES, 1);
    puts("PASS dm1_v1_f0190_moving_killed_all_m10_handoff_pc34_compat");
    return 0;
}
