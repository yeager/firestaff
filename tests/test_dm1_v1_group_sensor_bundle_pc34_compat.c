#include "dm1_v1_group_state_bundle_pc34_compat.h"
#include "dm1_v1_creature_ai_behavior_pc34_compat.h"

#include <stdio.h>
#include <string.h>

#define CHECK(condition, label) do { \
    if (!(condition)) { fprintf(stderr, "FAIL: %s\\n", label); return 1; } \
} while (0)

static void put_u16(unsigned char *p, unsigned int value)
{
    p[0] = (unsigned char)value;
    p[1] = (unsigned char)(value >> 8);
}

static unsigned int make_thing(int type, int index, int cell)
{
    return ((unsigned int)type << 10) | (unsigned int)index |
           ((unsigned int)cell << 14);
}

static int schedule_native_event(struct TimelineQueue_Compat *queue,
                                 unsigned int map, unsigned int tick,
                                 unsigned int type, unsigned int x,
                                 unsigned int y, unsigned int cell,
                                 unsigned int effect,
                                 struct TimelineEvent_Compat *outPayload,
                                 int *outPhysicalSlot)
{
    struct DM1_Event_V1 source;
    struct TimelineEvent_Compat payload;
    int physicalSlot;
    memset(&source, 0, sizeof(source));
    memset(&payload, 0, sizeof(payload));
    source.map_time = DM1_MAP_TIME_MAKE(map, tick);
    source.type = (uint8_t)type;
    source.b_mapX = (uint8_t)x;
    source.b_mapY = (uint8_t)y;
    /* Preserve the raw C word: C.Ticks is its first byte, while the other
     * byte is opaque. Neither is the host sidecar's semantic cell field. */
    source.c_cell = (uint8_t)(cell + 0x20u);
    source.c_effect = (uint8_t)effect;
    payload.kind = TIMELINE_EVENT_CREATURE_REACTION;
    payload.fireAtTick = tick;
    payload.mapIndex = (int)map;
    payload.mapX = (int)x;
    payload.mapY = (int)y;
    payload.cell = (int)cell;
    payload.aux2 = (int)type;
    payload.aux3 = (int)source.c_cell | ((int)source.c_effect << 8);
    if (!F0733_TIMELINE_NativeSchedule_Compat(
            queue, &source, &payload,
            outPhysicalSlot ? outPhysicalSlot : &physicalSlot)) return 0;
    if (outPayload) *outPayload = payload;
    return 1;
}

static int schedule_native_projectile(struct TimelineQueue_Compat *queue,
                                      unsigned int tick, int projectileIndex,
                                      int *outPhysicalSlot)
{
    struct DM1_Event_V1 source;
    struct TimelineEvent_Compat payload;
    unsigned short projectileThing = (unsigned short)(
        (THING_TYPE_PROJECTILE << 10) | projectileIndex);
    memset(&source, 0, sizeof(source));
    memset(&payload, 0, sizeof(payload));
    source.map_time = DM1_MAP_TIME_MAKE(0, tick);
    source.type = DM1_EVENT_MOVE_PROJECTILE;
    /* C48/C49 B is the C14 THING; C packs X/Y/direction/step energy. */
    source.b_mapX = (uint8_t)projectileThing;
    source.b_mapY = (uint8_t)(projectileThing >> 8);
    source.c_cell = 0x21; /* X=1, Y=1 */
    source.c_effect = 0x14; /* direction=1, step energy=1 */
    payload.kind = TIMELINE_EVENT_PROJECTILE_MOVE;
    payload.fireAtTick = tick;
    payload.mapIndex = 0;
    payload.mapX = 1;
    payload.mapY = 1;
    payload.cell = 0;
    payload.aux0 = projectileIndex;
    payload.aux1 = projectileThing;
    payload.aux2 = DM1_EVENT_MOVE_PROJECTILE;
    payload.aux4 = 0;
    return F0733_TIMELINE_NativeSchedule_Compat(
        queue, &source, &payload, outPhysicalSlot);
}

static int native_source_equal(const struct DM1_Event_V1 *left,
                               const struct DM1_Event_V1 *right)
{
    return left && right && left->map_time == right->map_time &&
           left->type == right->type && left->priority == right->priority &&
           left->b_mapX == right->b_mapX && left->b_mapY == right->b_mapY &&
           left->c_cell == right->c_cell && left->c_effect == right->c_effect;
}

static int verify_native_heap_against_source_order(
    const struct TimelineQueue_Compat *queue)
{
    struct DM1_EventQueue_V1 heap;
    struct DM1_Event_V1 expected[TIMELINE_QUEUE_STORAGE_CAPACITY];
    int expectedCount = 0;
    struct DM1_Event_V1 got;

    heap = queue->nativePool;
    for (int physical = 0; physical < queue->capacity; ++physical) {
        const struct DM1_Event_V1 *event = &queue->nativePool.events[physical];
        int insertion;
        if (event->type == DM1_EVENT_NONE) continue;
        insertion = expectedCount;
        while (insertion > 0 &&
               DM1_MAP_TIME_TIME(expected[insertion - 1].map_time) >
                   DM1_MAP_TIME_TIME(event->map_time)) {
            expected[insertion] = expected[insertion - 1];
            --insertion;
        }
        expected[insertion] = *event;
        ++expectedCount;
    }
    if (expectedCount != queue->count) return 0;
    for (int i = 0; i < expectedCount; ++i) {
        if (!dm1v1_event_extract_first(&heap, &got) ||
            !native_source_equal(&got, &expected[i])) return 0;
    }
    return heap.eventCount == 0;
}

static void make_world(struct GameWorld_Compat *world,
                       struct DungeonDatState_Compat *dungeon,
                       struct DungeonMapDesc_Compat *maps,
                       struct DungeonMapTiles_Compat *tiles,
                       unsigned char *squares,
                       struct DungeonThings_Compat *things,
                       struct DungeonGroup_Compat *groups,
                       unsigned short *firstThings,
                       unsigned char *groupRaw,
                       unsigned char *weaponRaw)
{
    memset(world, 0, sizeof(*world));
    memset(dungeon, 0, sizeof(*dungeon));
    memset(maps, 0, sizeof(*maps));
    memset(tiles, 0, sizeof(*tiles));
    memset(squares, 0, 9u);
    memset(things, 0, sizeof(*things));
    memset(groups, 0, sizeof(*groups));
    memset(firstThings, 0xff, sizeof(unsigned short));
    memset(groupRaw, 0, 16u);
    memset(weaponRaw, 0, 8u);

    dungeon->header.mapCount = 1;
    dungeon->tilesLoaded = 1;
    dungeon->maps = maps;
    dungeon->tiles = tiles;
    maps[0].width = 3;
    maps[0].height = 3;
    tiles[0].squareData = squares;
    tiles[0].squareCount = 9;
    /* Column-major (x=1,y=1) has a real SFT owner. */
    squares[4] = DUNGEON_SQUARE_MASK_THING_LIST;

    groups[0].next = THING_ENDOFLIST;
    put_u16(groupRaw, THING_ENDOFLIST);
    things->loaded = 1;
    things->groups = groups;
    things->groupCount = 1;
    things->rawThingData[THING_TYPE_GROUP] = groupRaw;
    things->thingCounts[THING_TYPE_GROUP] = 1;
    things->rawThingData[THING_TYPE_WEAPON] = weaponRaw;
    things->thingCounts[THING_TYPE_WEAPON] = 2;
    things->squareFirstThings = firstThings;
    things->squareFirstThingCount = 1;

    world->dungeon = dungeon;
    world->things = things;
    world->creatureAICount = 1;
    world->creatureAI[0].reserved0 = 0;
    world->creatureAI[0].aspect[0] = 0x80;
    world->creatureAI[0].aspect[1] = 0x81;
    world->creatureAI[0].aspect[2] = 0x7f;
    world->creatureAI[0].aspect[3] = 0xff;
}

int main(void)
{
    struct GameWorld_Compat world;
    struct DungeonDatState_Compat dungeon;
    struct DungeonMapDesc_Compat maps[1];
    struct DungeonMapTiles_Compat tiles[1];
    unsigned char squares[9];
    struct DungeonThings_Compat things;
    struct DungeonGroup_Compat groups[1];
    unsigned short firstThings[1];
    unsigned char groupRaw[16];
    unsigned char weaponRaw[8];
    DM1_V1_GroupSensorReceiptPc34Compat receipt;
    struct GameWorld_Compat nativeWorld;
    struct DungeonDatState_Compat nativeDungeon;
    struct DungeonMapDesc_Compat nativeMaps[1];
    struct DungeonMapTiles_Compat nativeTiles[1];
    unsigned char nativeSquares[9];
    struct DungeonThings_Compat nativeThings;
    struct DungeonGroup_Compat nativeGroups[1];
    unsigned short nativeFirstThings[1];
    unsigned short nativeColumns[3] = {0, 0, 1};
    unsigned char nativeGroupRaw[16];
    unsigned char nativeWeaponRaw[8];
    struct TimelineQueue_Compat nativeBefore;
    struct TimelineEvent_Compat expectedPayloads[320];
    struct TimelineEvent_Compat payload;
    struct DM1_Event_V1 source;
    struct DM1_Event_V1 expectedSources[320];
    struct DM1CreatureInfo_Compat creatureInfo;
    struct CreatureAIState_Compat neighborBefore;
    struct DungeonProjectile_Compat nativeC14[10], nativeC14Before[10];
    unsigned char nativeRawC14[10][8], nativeRawC14Before[10][8];
    struct ProjectileInstance_Compat nativeLiveBefore[2];
    unsigned char expectedOccupied[320];
    int targetSlots[3], projectileSlots[2], slot;
    int f0195TargetSlot, f0195OtherSlot;

    make_world(&world, &dungeon, maps, tiles, squares, &things, groups,
               firstThings, groupRaw, weaponRaw);
    world.timeline.count = 3;
    memset(world.timeline.events, 0, sizeof(world.timeline.events));
    world.timeline.events[0].kind = TIMELINE_EVENT_CREATURE_REACTION;
    world.timeline.events[0].mapIndex = 0;
    world.timeline.events[0].mapX = 1;
    world.timeline.events[0].mapY = 1;
    world.timeline.events[0].aux2 = DM1_EVENT_REACTION_PARTY_IS_ADJACENT;
    world.timeline.events[1] = world.timeline.events[0];
    world.timeline.events[1].aux2 = DM1_EVENT_UPDATE_BEHAVIOR_CREATURE_3 + 1;
    world.timeline.events[2] = world.timeline.events[0];
    world.timeline.events[2].mapY = 2;

    CHECK(dm1_v1_group_stop_attacking_f0182_pc34(
              &world, 0, 0, 1, 1, &receipt),
          "F0182 accepts active C04 ownership and source square");
    CHECK(receipt.valid && receipt.removedReactionCount == 1 &&
              world.timeline.count == 2 && world.creatureAI[0].aspect[0] == 0 &&
              world.creatureAI[0].aspect[1] == 1 && world.creatureAI[0].aspect[3] == 0x7f,
          "F0182 atomically clears attack bits and exact C29-C41 events");
    world.creatureAI[0].reserved0 = 4;
    CHECK(!dm1_v1_group_stop_attacking_f0182_pc34(&world, 0, 0, 1, 1, &receipt) &&
              world.timeline.count == 2 && world.creatureAI[0].aspect[1] == 1,
          "bad C04 owner fails closed without another mutation");
    world.creatureAI[0].reserved0 = 0;

    /* F0181 native parity: source EVENT records are scanned by physical
     * slot, not heap order or `count`-bounded sidecar ordinal. Remove forty
     * early owners to create holes, leaving matching C29-C41 events above
     * count together with two C49 physical IDs. */
    make_world(&nativeWorld, &nativeDungeon, nativeMaps, nativeTiles,
               nativeSquares, &nativeThings, nativeGroups,
               nativeFirstThings, nativeGroupRaw, nativeWeaponRaw);
    /* One occupied square at (1,1): source F0160 resolves its SFT head
     * through the three column bases, rather than a flat fixture index. */
    nativeDungeon.columnsCumulativeSquareFirstThingCount = nativeColumns;
    nativeDungeon.dungeonColumnCount = 3;
    nativeDungeon.header.squareFirstThingCount = 1;
    CHECK(F0730_TIMELINE_InitNativePC34_Compat(
              &nativeWorld.timeline, 50, 320),
          "native F0182 fixture binds a 320-slot PC34 EVENT pool");
    for (int i = 0; i < 280; ++i) {
        int x = 10 + (i % 200);
        int y = 10 + ((i / 200) % 200);
        CHECK(schedule_native_event(&nativeWorld.timeline, 0,
                  (unsigned int)(100 + i), DM1_EVENT_GROUP_REACTION_DANGER_ON_SQUARE,
                  (unsigned int)x, (unsigned int)y, 0, 0, NULL, NULL),
              "native filler reaction allocates one exact source/sidecar owner");
    }
    CHECK(schedule_native_event(&nativeWorld.timeline, 0, 1000,
              DM1_EVENT_GROUP_REACTION_DANGER_ON_SQUARE, 1, 1, 0, 0,
              &expectedPayloads[0], &targetSlots[0]) && targetSlots[0] == 280,
          "native C29 target occupies physical EVENT slot 280");
    CHECK(schedule_native_event(&nativeWorld.timeline, 0, 1001,
              DM1_EVENT_UPDATE_ASPECT_CREATURE_2, 1, 1, 2, 0x85,
              &expectedPayloads[1], &targetSlots[1]) && targetSlots[1] == 281,
          "native C35 target occupies physical EVENT slot 281");
    CHECK(F0731_TIMELINE_NativeSlotLookup_Compat(
              &nativeWorld.timeline, targetSlots[1], &source, &payload) &&
          source.c_cell == 0x22 && payload.cell == 2 &&
          payload.aux3 == 0x8522,
          "native C35 preserves raw C word (Ticks plus opaque byte) separately from host cell");
    CHECK(schedule_native_event(&nativeWorld.timeline, 0, 1002,
              DM1_EVENT_UPDATE_BEHAVIOR_CREATURE_3, 1, 1, 3, 0x83,
              &expectedPayloads[2], &targetSlots[2]) && targetSlots[2] == 282,
          "native C41 target occupies physical EVENT slot 282");
    CHECK(schedule_native_event(&nativeWorld.timeline, 0, 1003, 42,
              1, 1, 0, 0, NULL, &slot) && slot == 283,
          "native C42 at the same square remains outside F0181's source range");
    CHECK(schedule_native_projectile(&nativeWorld.timeline, 1004, 7,
              &projectileSlots[0]) && projectileSlots[0] == 284 &&
          schedule_native_projectile(&nativeWorld.timeline, 1005, 9,
              &projectileSlots[1]) && projectileSlots[1] == 285,
          "native C49/C14 owners occupy known physical slots");
    memset(nativeC14, 0, sizeof(nativeC14));
    memset(nativeRawC14, 0, sizeof(nativeRawC14));
    nativeThings.projectiles = nativeC14;
    nativeThings.projectileCount = nativeThings.thingCounts[THING_TYPE_PROJECTILE] = 10;
    nativeThings.rawThingData[THING_TYPE_PROJECTILE] = &nativeRawC14[0][0];
    for (int i = 0; i < 10; ++i) {
        nativeC14[i].next = THING_NONE;
        put_u16(nativeRawC14[i], THING_NONE);
    }
    nativeFirstThings[0] = (unsigned short)make_thing(THING_TYPE_GROUP, 0, 0);
    nativeGroups[0].next = (unsigned short)make_thing(THING_TYPE_PROJECTILE, 7, 0);
    put_u16(nativeGroupRaw, nativeGroups[0].next);
    for (int i = 0; i < 2; ++i) {
        int owner = i == 0 ? 7 : 9;
        struct ProjectileInstance_Compat* live = &nativeWorld.projectiles.entries[owner];
        nativeC14[owner].next = i == 0
            ? (unsigned short)make_thing(THING_TYPE_PROJECTILE, 9, 0) : THING_ENDOFLIST;
        nativeC14[owner].slot = 0xff83;
        nativeC14[owner].kineticEnergy = 80;
        nativeC14[owner].attack = 40;
        nativeC14[owner].eventIndex = (unsigned short)projectileSlots[i];
        put_u16(nativeRawC14[owner], nativeC14[owner].next);
        put_u16(nativeRawC14[owner] + 2, nativeC14[owner].slot);
        nativeRawC14[owner][4] = 80;
        nativeRawC14[owner][5] = 40;
        put_u16(nativeRawC14[owner] + 6, nativeC14[owner].eventIndex);
        live->reserved3 = 1;
        live->slotIndex = owner;
        live->reserved1 = nativeC14[owner].slot;
        live->kineticEnergy = 80;
        live->attack = 40;
        live->mapIndex = 0;
        live->mapX = live->mapY = 1;
        live->cell = 0;
        live->direction = 1;
        live->stepEnergy = 1;
        live->scheduledAtTick = 1004 + i;
        nativeLiveBefore[i] = *live;
    }
    memcpy(nativeC14Before, nativeC14, sizeof(nativeC14));
    memcpy(nativeRawC14Before, nativeRawC14, sizeof(nativeRawC14));
    CHECK(F0890j_ORCH_CommitNonProjectileTimeline_Compat(
              &nativeWorld, &nativeWorld.timeline),
          "sparse group fixture has valid raw, typed, live C14 and C49 ownership");
    for (int i = 0; i < 320; ++i) {
        expectedOccupied[i] = (unsigned char)F0731_TIMELINE_NativeSlotLookup_Compat(
            &nativeWorld.timeline, i, &expectedSources[i], &expectedPayloads[i]);
        CHECK(expectedOccupied[i] == (i < 286),
              "fixture snapshots physical occupancy including never-allocated slots");
    }
    for (int i = 0; i < 40; ++i) {
        struct DM1_Event_V1 removedSource;
        struct TimelineEvent_Compat removedPayload;
        CHECK(F0734_TIMELINE_NativeRemove_Compat(
                  &nativeWorld.timeline, i, &removedSource, &removedPayload),
              "native F0734 creates physical holes without compacting source slots");
    }
    CHECK(nativeWorld.timeline.count == 246 &&
          targetSlots[2] > nativeWorld.timeline.count &&
          projectileSlots[1] > nativeWorld.timeline.count,
          "matching reactions and C49 events now lie beyond native count");
    nativeWorld.creatureAI[0].aspect[0] = 0x80;
    nativeWorld.creatureAI[0].aspect[1] = 0x81;
    nativeWorld.creatureAI[0].aspect[2] = 0xff;
    nativeWorld.creatureAI[0].aspect[3] = 0x7f;
    /* Four source bytes must not overwrite the next active-group record. */
    nativeWorld.creatureAI[1].stateKind = 0x180;
    nativeWorld.creatureAI[1].creatureType = 0x181;
    nativeWorld.creatureAI[1].groupMapIndex = 0x182;
    neighborBefore = nativeWorld.creatureAI[1];
    CHECK(dm1_v1_group_stop_attacking_f0182_pc34(
              &nativeWorld, 0, 0, 1, 1, &receipt),
          "F0182 native transaction scans physical EVENT slots and removes matches");
    CHECK(receipt.valid && receipt.removedReactionCount == 3 &&
          nativeWorld.timeline.count == 243 &&
          nativeWorld.timeline.nativePool.eventCount == 243,
          "native F0181 removes only the three physical C29-C41 records");
    CHECK(nativeWorld.creatureAI[0].aspect[0] == 0 &&
          nativeWorld.creatureAI[0].aspect[1] == 1 &&
          nativeWorld.creatureAI[0].aspect[2] == 0x7f &&
          nativeWorld.creatureAI[0].aspect[3] == 0x7f,
          "native F0182 clears exactly each Aspect attacking bit");
    CHECK(memcmp(&neighborBefore, &nativeWorld.creatureAI[1],
                 sizeof(neighborBefore)) == 0,
          "native F0182 preserves the adjacent active-group record");
    for (int i = 0; i < 320; ++i) {
        if (i < 40 || i == targetSlots[0] || i == targetSlots[1] ||
            i == targetSlots[2] || !expectedOccupied[i]) {
            CHECK(!F0731_TIMELINE_NativeSlotLookup_Compat(
                      &nativeWorld.timeline, i, &source, &payload),
                  "retired and never-allocated physical slots remain free");
            continue;
        }
        CHECK(F0731_TIMELINE_NativeSlotLookup_Compat(
                  &nativeWorld.timeline, i, &source, &payload),
              "all non-target native physical records remain at their original IDs");
        CHECK(native_source_equal(&source, &expectedSources[i]) &&
              memcmp(&payload, &expectedPayloads[i], sizeof(payload)) == 0,
              "native F0181 preserves every C14/source event ID and sidecar byte");
    }
    for (int i = 0; i < 3; ++i) {
        struct DM1_Event_V1 removedSource;
        struct TimelineEvent_Compat removedPayload;
        CHECK(!F0731_TIMELINE_NativeSlotLookup_Compat(
                  &nativeWorld.timeline, targetSlots[i],
                  &removedSource, &removedPayload),
              "matched C29-C41 physical source slots alone are retired");
    }
    for (int i = 0; i < 2; ++i) {
        struct DM1_Event_V1 projectileSource;
        struct TimelineEvent_Compat projectilePayload;
        int physical = projectileSlots[i];
        CHECK(F0731_TIMELINE_NativeSlotLookup_Compat(
                  &nativeWorld.timeline, physical, &projectileSource,
                  &projectilePayload) &&
              projectileSource.type == DM1_EVENT_MOVE_PROJECTILE &&
              projectilePayload.kind == TIMELINE_EVENT_PROJECTILE_MOVE &&
              projectilePayload.aux0 == (i == 0 ? 7 : 9) &&
              dm1v1_event_get_timeline_index(
                  &nativeWorld.timeline.nativePool, physical) >= 0,
              "native F0181 leaves both C49 C14 physical IDs and heap owners intact");
    }
    CHECK(memcmp(nativeC14Before, nativeC14, sizeof(nativeC14)) == 0 &&
          memcmp(nativeRawC14Before, nativeRawC14, sizeof(nativeRawC14)) == 0 &&
          memcmp(&nativeLiveBefore[0], &nativeWorld.projectiles.entries[7],
                 sizeof(nativeLiveBefore[0])) == 0 &&
          memcmp(&nativeLiveBefore[1], &nativeWorld.projectiles.entries[9],
                 sizeof(nativeLiveBefore[1])) == 0 &&
          F0890j_ORCH_CommitNonProjectileTimeline_Compat(
              &nativeWorld, &nativeWorld.timeline),
          "F0181 preserves actual raw, typed and live C14 owners at sparse physical IDs");
    CHECK(verify_native_heap_against_source_order(&nativeWorld.timeline),
          "remaining native C4 heap extracts every preserved physical source event in source time order");

    /* F0195 startup uses the same physical F0181 cleanup and then writes its
     * authentic C37 source record through the native producer. The creature
     * profile below supplies the source MovementTicks used for Priority. */
    make_world(&nativeWorld, &nativeDungeon, nativeMaps, nativeTiles,
               nativeSquares, &nativeThings, nativeGroups,
               nativeFirstThings, nativeGroupRaw, nativeWeaponRaw);
    nativeFirstThings[0] = (unsigned short)make_thing(THING_TYPE_GROUP, 0, 0);
    nativeGroups[0].creatureType = CREATURE_TYPE_SKELETON;
    nativeGroups[0].cells = 0xffu;
    nativeGroups[0].direction = 2u;
    nativeGroups[0].count = 0u;
    nativeGroups[0].health[0] = 100;
    nativeWorld.creatureAICount = 0;
    CHECK(F0730_TIMELINE_InitNativePC34_Compat(
              &nativeWorld.timeline, 0, 16) &&
          schedule_native_event(&nativeWorld.timeline, 0, 1000,
              DM1_EVENT_GROUP_REACTION_DANGER_ON_SQUARE, 1, 1, 0, 0,
              NULL, &f0195TargetSlot) &&
          schedule_native_event(&nativeWorld.timeline, 0, 1001,
              DM1_EVENT_GROUP_REACTION_DANGER_ON_SQUARE, 2, 2, 0, 0,
              NULL, &f0195OtherSlot),
          "native F0195 fixture has a real SFT C04 plus two source reactions");
    CHECK(f0195TargetSlot == 0 && f0195OtherSlot == 1 &&
          F0890d_ORCH_GetCreatureInfoForWorld_Compat(
              &nativeWorld, nativeGroups[0].creatureType, &creatureInfo) &&
          creatureInfo.movementTicks >= 0 &&
          creatureInfo.movementTicks <= 255,
          "native F0195 derives comparator priority from the selected creature source profile");
    CHECK(F0195_DM1_GROUP_AddAllActiveGroupsWithResult_Compat(
              &nativeWorld, NULL) == 1 && nativeWorld.creatureAICount == 1,
          "native F0195 admits the current-square SFT group and schedules its C37");
    CHECK(F0731_TIMELINE_NativeSlotLookup_Compat(
              &nativeWorld.timeline, f0195TargetSlot, &source, &payload) &&
          source.type == DM1_EVENT_UPDATE_BEHAVIOR_GROUP &&
          DM1_MAP_TIME_MAP(source.map_time) == 0 &&
          DM1_MAP_TIME_TIME(source.map_time) == nativeWorld.gameTick + 1u &&
          source.b_mapX == 1 && source.b_mapY == 1 &&
          source.c_cell == 0 && source.c_effect == 0 &&
          source.priority == 255 - creatureInfo.movementTicks &&
          payload.kind == TIMELINE_EVENT_CREATURE_REACTION &&
          payload.aux2 == DM1_EVENT_UPDATE_BEHAVIOR_GROUP &&
          payload.aux3 == 0 &&
          (payload.aux4 & TIMELINE_AUX4_SOURCE_PRIORITY_VALID) != 0 &&
          (payload.aux4 & 0xff) == source.priority,
          "native F0195 writes source C37 with B.Location, C.Ticks=0 and authentic Priority");
    CHECK(F0731_TIMELINE_NativeSlotLookup_Compat(
              &nativeWorld.timeline, f0195OtherSlot, &source, &payload) &&
          source.type == DM1_EVENT_GROUP_REACTION_DANGER_ON_SQUARE &&
          source.b_mapX == 2 && source.b_mapY == 2 &&
          verify_native_heap_against_source_order(&nativeWorld.timeline),
          "F0181 retires only the target physical record and preserves the other slot and heap");

    /* A source C29 with a mismatched decoded sidecar is rejected before
     * either Aspect or queue publication. */
    make_world(&nativeWorld, &nativeDungeon, nativeMaps, nativeTiles,
               nativeSquares, &nativeThings, nativeGroups,
               nativeFirstThings, nativeGroupRaw, nativeWeaponRaw);
    CHECK(F0730_TIMELINE_InitNativePC34_Compat(
              &nativeWorld.timeline, 50, 8) &&
          schedule_native_event(&nativeWorld.timeline, 0, 1000,
              DM1_EVENT_GROUP_REACTION_DANGER_ON_SQUARE, 1, 1, 0, 0,
              NULL, &slot),
          "malformed-pair fixture has one authentic native C29");
    nativeWorld.timeline.events[slot].mapY = 2;
    memcpy(&nativeBefore, &nativeWorld.timeline, sizeof(nativeBefore));
    CHECK(!dm1_v1_group_stop_attacking_f0182_pc34(
              &nativeWorld, 0, 0, 1, 1, &receipt) &&
          memcmp(&nativeWorld.timeline, &nativeBefore, sizeof(nativeBefore)) == 0 &&
          nativeWorld.creatureAI[0].aspect[0] == 0x80 &&
          nativeWorld.creatureAI[0].aspect[1] == 0x81,
          "native source/sidecar rejection preserves the whole queue and all attack aspects");

    CHECK(dm1_v1_group_square_distance_f0226_pc34(
              &world, 0, 0, 2, 2, 0, &receipt) && receipt.squareDistance == 4,
          "F0226 computes square distance only on loaded original coordinates");
    CHECK(!dm1_v1_group_square_distance_f0226_pc34(
               &world, 0, -1, 0, 2, 0, &receipt),
          "F0226 rejects synthetic coordinates");

    firstThings[0] = (unsigned short)make_thing(THING_TYPE_WEAPON, 0, 2);
    put_u16(weaponRaw, make_thing(THING_TYPE_WEAPON, 1, 1));
    put_u16(weaponRaw + 2, 27);
    put_u16(weaponRaw + 4, THING_ENDOFLIST);
    put_u16(weaponRaw + 6, 27);
    CHECK(dm1_v1_sensor_get_object_of_type_f0273_pc34(
              &world, 0, 1, 1, 1, 27, &receipt) && receipt.valid &&
              receipt.matchedThing == make_thing(THING_TYPE_WEAPON, 1, 1),
          "F0273 traverses raw SFT ownership and matches type/cell");
    CHECK(dm1_v1_sensor_get_object_of_type_f0273_pc34(
              &world, 0, 1, 1, -1, 27, &receipt) &&
              receipt.matchedThing == make_thing(THING_TYPE_WEAPON, 0, 2),
          "F0273 preserves raw chain order for CELL_ANY");
    put_u16(weaponRaw, make_thing(THING_TYPE_WEAPON, 7, 0));
    put_u16(weaponRaw + 2, 28);
    CHECK(!dm1_v1_sensor_get_object_of_type_f0273_pc34(
              &world, 0, 1, 1, -1, 27, &receipt),
          "F0273 rejects malformed raw Thing links");

    puts("PASS: DM1 F0182/F0226/F0273 source-owned group and sensor bundle");
    return 0;
}
