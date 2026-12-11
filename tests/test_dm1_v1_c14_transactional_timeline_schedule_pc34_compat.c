/* Regression for a non-C49 insert before two real, queued C14 owners. */
#include "memory_tick_orchestrator_pc34_compat.h"
#include "dm1_v1_event_timer_pc34_compat.h"
#include "dm1_v1_projectile_impact_attack_f0216_pc34_compat.h"
#include <stdio.h>
#include <string.h>

#define CHECK(x) do { if (!(x)) { \
    fprintf(stderr, "FAIL %d: %s\n", __LINE__, #x); return 1; \
} } while (0)

static struct {
    struct GameWorld_Compat world;
    struct DungeonDatState_Compat dungeon;
    struct DungeonThings_Compat things;
    struct DungeonMapDesc_Compat map;
    struct DungeonMapTiles_Compat tiles;
    struct DungeonProjectile_Compat c14[2];
    unsigned char rawC14[2][8];
    unsigned char squares[4];
    unsigned short sft[4];
    unsigned short columns[2];
} f;

static unsigned short read_u16(const unsigned char* p)
{
    return (unsigned short)(p[0] | ((unsigned short)p[1] << 8));
}

/* Identical empty logical queues can still have different source allocator
 * histories. Hashing only active payloads would conflate these worlds. */
static int test_native_timeline_hash_history(void)
{
    static struct GameWorld_Compat worlds[2];
    struct DM1_Event_V1 source;
    struct TimelineEvent_Compat payload;
    uint32_t firstHash, secondHash;
    int worldIndex, eventIndex, slot;
    memset(&source, 0, sizeof(source));
    memset(&payload, 0, sizeof(payload));
    source.type = DM1_EVENT_PLAY_SOUND;
    payload.kind = TIMELINE_EVENT_PLAY_SOUND;
    for (worldIndex = 0; worldIndex < 2; ++worldIndex) {
        CHECK(F0881_WORLD_InitDefault_Compat(&worlds[worldIndex], 1));
        CHECK(F0730_TIMELINE_InitNativePC34_Compat(
            &worlds[worldIndex].timeline, 0, 4));
        for (eventIndex = 0; eventIndex < 2; ++eventIndex) {
            source.map_time = DM1_MAP_TIME_MAKE(0, 10 + eventIndex);
            payload.fireAtTick = 10 + eventIndex;
            CHECK(F0733_TIMELINE_NativeSchedule_Compat(
                &worlds[worldIndex].timeline, &source, &payload, &slot));
            CHECK(slot == eventIndex);
        }
    }
    CHECK(F0734_TIMELINE_NativeRemove_Compat(&worlds[0].timeline, 0, NULL, NULL));
    CHECK(F0734_TIMELINE_NativeRemove_Compat(&worlds[0].timeline, 1, NULL, NULL));
    CHECK(F0734_TIMELINE_NativeRemove_Compat(&worlds[1].timeline, 1, NULL, NULL));
    CHECK(F0734_TIMELINE_NativeRemove_Compat(&worlds[1].timeline, 0, NULL, NULL));
    CHECK(worlds[0].timeline.count == 0 && worlds[1].timeline.count == 0);
    CHECK(worlds[0].timeline.nativePool.firstUnusedIndex == 1 &&
          worlds[1].timeline.nativePool.firstUnusedIndex == 0);
    CHECK(F0891_ORCH_WorldHash_Compat(&worlds[0], &firstHash));
    CHECK(F0891_ORCH_WorldHash_Compat(&worlds[1], &secondHash));
    CHECK(firstHash != secondHash);
    worlds[1].timeline = worlds[0].timeline;
    CHECK(F0891_ORCH_WorldHash_Compat(&worlds[1], &secondHash));
    CHECK(firstHash == secondHash);
    return 0;
}

int main(void)
{
    struct ProjectileCreateInput_Compat launch;
    struct TimelineEvent_Compat delayedSquare;
    struct TimelineEvent_Compat door;
    struct TimelineEvent_Compat overflow;
    struct TimelineEvent_Compat before[2];
    struct TimelineEvent_Compat queueBefore[4];
    struct TimelineQueue_Compat staged;
    struct DungeonProjectile_Compat typedBefore[2];
    struct ProjectileInstance_Compat runtimeBefore[2];
    unsigned char rawBefore[2][8];
    unsigned char wholeBefore[sizeof(f)];
    int slot0 = -1, slot1 = -1;
    CHECK(!test_native_timeline_hash_history());
    memset(&f, 0, sizeof(f));
    memset(&launch, 0, sizeof(launch));
    memset(&delayedSquare, 0, sizeof(delayedSquare));
    memset(&door, 0, sizeof(door));
    memset(&overflow, 0, sizeof(overflow));
    CHECK(F0881_WORLD_InitDefault_Compat(&f.world, 1));
    f.world.partyMapIndex = f.world.party.mapIndex = 0;
    f.world.gameTick = 100;
    f.world.dungeon = &f.dungeon;
    f.world.things = &f.things;
    f.dungeon.loaded = f.dungeon.tilesLoaded = 1;
    f.dungeon.header.mapCount = 1;
    f.dungeon.maps = &f.map;
    f.dungeon.tiles = &f.tiles;
    f.map.width = 2;
    f.map.height = 2;
    f.tiles.squareData = f.squares;
    f.tiles.squareCount = 4;
    for (int i = 0; i < 4; ++i) {
        f.squares[i] = (unsigned char)(DUNGEON_ELEMENT_CORRIDOR << 5);
        f.sft[i] = THING_NONE;
    }
    f.dungeon.columnsCumulativeSquareFirstThingCount = f.columns;
    f.dungeon.dungeonColumnCount = 2;
    f.dungeon.header.squareFirstThingCount = 4;
    f.things.loaded = 1;
    f.things.squareFirstThings = f.sft;
    f.things.squareFirstThingCount = 4;
    f.things.projectiles = f.c14;
    f.things.projectileCount = f.things.thingCounts[THING_TYPE_PROJECTILE] = 2;
    f.dungeon.header.thingCounts[THING_TYPE_PROJECTILE] = 2;
    f.things.rawThingData[THING_TYPE_PROJECTILE] = &f.rawC14[0][0];
    for (int i = 0; i < 2; ++i) {
        memset(f.rawC14[i], 0xff, sizeof(f.rawC14[i]));
        f.c14[i].next = f.c14[i].slot = f.c14[i].eventIndex = THING_NONE;
        f.c14[i].kineticEnergy = f.c14[i].attack = 255;
    }

    launch.category = PROJECTILE_CATEGORY_MAGICAL;
    launch.subtype = PROJECTILE_SUBTYPE_HARM_NON_MATERIAL;
    launch.ownerKind = PROJECTILE_OWNER_CHAMPION;
    launch.ownerIndex = 0;
    launch.mapIndex = 0;
    launch.mapX = 0;
    launch.mapY = 0;
    launch.direction = 1;
    launch.cell = 1;
    launch.kineticEnergy = 80;
    launch.attack = 40;
    launch.stepEnergy = 10;
    launch.firstMoveGraceFlag = 1;
    launch.currentTick = 100;
    launch.associatedThing = 0xff83;
    CHECK(F0212_ORCH_CreateSourceProjectile_Compat(&f.world, &launch, &slot0));
    CHECK(F0212_ORCH_CreateSourceProjectile_Compat(&f.world, &launch, &slot1));
    CHECK(slot0 == 0 && slot1 == 1);
    CHECK(f.world.timeline.count == 2);
    CHECK(f.world.timeline.events[0].kind == TIMELINE_EVENT_PROJECTILE_MOVE);
    CHECK(f.world.timeline.events[1].kind == TIMELINE_EVENT_PROJECTILE_MOVE);
    CHECK(f.c14[0].eventIndex == 0 && read_u16(f.rawC14[0] + 6) == 0);
    CHECK(f.c14[1].eventIndex == 1 && read_u16(f.rawC14[1] + 6) == 1);
    memcpy(before, f.world.timeline.events, sizeof(before));
    memcpy(typedBefore, f.c14, sizeof(typedBefore));
    memcpy(rawBefore, f.rawC14, sizeof(rawBefore));
    memcpy(runtimeBefore, f.world.projectiles.entries, sizeof(runtimeBefore));

    delayedSquare.kind = TIMELINE_EVENT_SQUARE_STATE;
    delayedSquare.fireAtTick = 100;
    delayedSquare.mapIndex = 0;
    delayedSquare.mapX = delayedSquare.mapY = 1;
    delayedSquare.aux0 = DM1_EVENT_CORRIDOR;
    CHECK(F0890i_ORCH_ScheduleEventWithC14Rebase_Compat(
        &f.world, &delayedSquare));
    CHECK(f.world.timeline.count == 3 &&
          !memcmp(&f.world.timeline.events[1], &before[0], sizeof(before[0])) &&
          !memcmp(&f.world.timeline.events[2], &before[1], sizeof(before[1])));
    CHECK(f.c14[0].eventIndex == 1 && read_u16(f.rawC14[0] + 6) == 1);
    CHECK(f.c14[1].eventIndex == 2 && read_u16(f.rawC14[1] + 6) == 2);
    for (int i = 0; i < 2; ++i) {
        typedBefore[i].eventIndex = (unsigned short)(i + 1);
        rawBefore[i][6] = (unsigned char)(i + 1);
        rawBefore[i][7] = 0;
    }
    CHECK(!memcmp(typedBefore, f.c14, sizeof(typedBefore)));
    CHECK(!memcmp(rawBefore, f.rawC14, sizeof(rawBefore)));
    CHECK(!memcmp(runtimeBefore, f.world.projectiles.entries, sizeof(runtimeBefore)));

    /* A matching door-animation merge remains legal at full capacity and
     * must leave both C49 positions and their original payloads in place. */
    door.kind = TIMELINE_EVENT_DOOR_ANIMATE;
    door.fireAtTick = 100;
    door.mapIndex = 0;
    door.mapX = door.mapY = 1;
    door.aux0 = TIMELINE_EVENT_DOOR_ANIMATE;
    door.aux1 = 1;
    CHECK(F0890i_ORCH_ScheduleEventWithC14Rebase_Compat(&f.world, &door));
    CHECK(f.world.timeline.count == 4 && f.c14[0].eventIndex == 2 &&
          f.c14[1].eventIndex == 3 && read_u16(f.rawC14[0] + 6) == 2 &&
          read_u16(f.rawC14[1] + 6) == 3);
    CHECK(F0720b_TIMELINE_SetCapacity_Compat(&f.world.timeline, 4));
    door.aux1 = 2; /* DOOR_EFFECT_TOGGLE */
    CHECK(F0890i_ORCH_ScheduleEventWithC14Rebase_Compat(&f.world, &door));
    CHECK(f.world.timeline.count == 4 && f.world.timeline.events[1].aux1 == 2 &&
          f.c14[0].eventIndex == 2 && f.c14[1].eventIndex == 3 &&
          read_u16(f.rawC14[0] + 6) == 2 && read_u16(f.rawC14[1] + 6) == 3);

    /* A non-C49 event sorted after both C49s must not rewrite either owner
     * or any existing queue payload. */
    CHECK(F0720b_TIMELINE_SetCapacity_Compat(&f.world.timeline, 5));
    memcpy(queueBefore, f.world.timeline.events, sizeof(queueBefore));
    memcpy(typedBefore, f.c14, sizeof(typedBefore));
    memcpy(rawBefore, f.rawC14, sizeof(rawBefore));
    memcpy(runtimeBefore, f.world.projectiles.entries, sizeof(runtimeBefore));
    overflow.kind = TIMELINE_EVENT_SPELL_TICK;
    overflow.fireAtTick = 200;
    CHECK(F0890i_ORCH_ScheduleEventWithC14Rebase_Compat(&f.world, &overflow));
    CHECK(f.world.timeline.count == 5 &&
          !memcmp(queueBefore, f.world.timeline.events, sizeof(queueBefore)) &&
          !memcmp(typedBefore, f.c14, sizeof(typedBefore)) &&
          !memcmp(rawBefore, f.rawC14, sizeof(rawBefore)) &&
          !memcmp(runtimeBefore, f.world.projectiles.entries, sizeof(runtimeBefore)));

    /* A staged non-C49 removal reuses the same strict planner/commit and
     * rebases only the still-identical C49 records that move left. */
    staged = f.world.timeline;
    memmove(&staged.events[0], &staged.events[1],
            (size_t)(staged.count - 1) * sizeof(staged.events[0]));
    --staged.count;
    memset(&staged.events[staged.count], 0, sizeof(staged.events[0]));
    CHECK(F0890j_ORCH_CommitNonProjectileTimeline_Compat(&f.world, &staged));
    CHECK(f.world.timeline.count == 4 && f.c14[0].eventIndex == 1 &&
          f.c14[1].eventIndex == 2 && read_u16(f.rawC14[0] + 6) == 1 &&
          read_u16(f.rawC14[1] + 6) == 2);

    /* j rejects time/capacity edits without publishing the staged queue. */
    staged = f.world.timeline;
    ++staged.nowTick;
    memcpy(wholeBefore, &f, sizeof(f));
    CHECK(!F0890j_ORCH_CommitNonProjectileTimeline_Compat(&f.world, &staged));
    CHECK(!memcmp(wholeBefore, &f, sizeof(f)));
    staged = f.world.timeline;
    CHECK(F0720b_TIMELINE_SetCapacity_Compat(&staged, 6));
    memcpy(wholeBefore, &f, sizeof(f));
    CHECK(!F0890j_ORCH_CommitNonProjectileTimeline_Compat(&f.world, &staged));
    CHECK(!memcmp(wholeBefore, &f, sizeof(f)));

    /* The staged-commit API cannot smuggle a C49 mutation/removal through. */
    staged = f.world.timeline;
    staged.events[1].aux1 ^= 1;
    memcpy(wholeBefore, &f, sizeof(f));
    CHECK(!F0890j_ORCH_CommitNonProjectileTimeline_Compat(&f.world, &staged));
    CHECK(!memcmp(wholeBefore, &f, sizeof(f)));

    CHECK(F0720b_TIMELINE_SetCapacity_Compat(&f.world.timeline, 4));
    overflow.fireAtTick = 99;
    memcpy(wholeBefore, &f, sizeof(f));
    CHECK(!F0890i_ORCH_ScheduleEventWithC14Rebase_Compat(&f.world, &overflow));
    CHECK(!memcmp(wholeBefore, &f, sizeof(f)));

    /* A displaced stale owner rejects atomically; neither queue nor any
     * raw/typed/runtime owner byte may be changed by a failed transaction. */
    CHECK(F0720b_TIMELINE_SetCapacity_Compat(&f.world.timeline, 256));
    f.c14[1].eventIndex = 0;
    f.rawC14[1][6] = 0;
    f.rawC14[1][7] = 0;
    memcpy(wholeBefore, &f, sizeof(f));
    delayedSquare.fireAtTick = 99;
    CHECK(!F0890i_ORCH_ScheduleEventWithC14Rebase_Compat(
        &f.world, &delayedSquare));
    CHECK(!memcmp(wholeBefore, &f, sizeof(f)));

    delayedSquare.kind = TIMELINE_EVENT_PROJECTILE_MOVE;
    memcpy(wholeBefore, &f, sizeof(f));
    CHECK(!F0890i_ORCH_ScheduleEventWithC14Rebase_Compat(&f.world, &delayedSquare));
    CHECK(!memcmp(wholeBefore, &f, sizeof(f)));
    /* Native fixtures admit source records before any runtime production.
     * Leave holes at slots 0/1 so both C14 owners are beyond activeCount. */
    CHECK(F0730_TIMELINE_InitNativePC34_Compat(&f.world.timeline, 100, 8));
    {
        struct DM1_Event_V1 source;
        struct TimelineEvent_Compat payload;
        int physical;
        memset(&source, 0, sizeof(source));
        memset(&payload, 0, sizeof(payload));
        source.map_time = DM1_MAP_TIME_MAKE(0, 100);
        source.type = DM1_EVENT_PLAY_SOUND;
        payload.kind = TIMELINE_EVENT_PLAY_SOUND;
        payload.fireAtTick = 100;
        for (int i = 0; i < 2; ++i) {
            CHECK(F0733_TIMELINE_NativeSchedule_Compat(
                &f.world.timeline, &source, &payload, &physical));
            CHECK(physical == i);
        }
        for (int i = 0; i < 2; ++i) {
            const struct ProjectileInstance_Compat* live =
                &f.world.projectiles.entries[i];
            unsigned motion = (unsigned)(live->mapX | (live->mapY << 5) |
                (live->direction << 10) | (live->stepEnergy << 12));
            payload = before[i];
            memset(&source, 0, sizeof(source));
            source.map_time = DM1_MAP_TIME_MAKE(payload.mapIndex,
                                               payload.fireAtTick);
            source.type = (unsigned char)payload.aux2;
            source.priority = (unsigned char)payload.aux4;
            source.b_mapX = (unsigned char)payload.aux1;
            source.b_mapY = (unsigned char)(payload.aux1 >> 8);
            source.c_cell = (unsigned char)motion;
            source.c_effect = (unsigned char)(motion >> 8);
            CHECK(F0733_TIMELINE_NativeSchedule_Compat(
                &f.world.timeline, &source, &payload, &physical));
            CHECK(physical == i + 2);
            f.c14[i].eventIndex = (unsigned short)physical;
            f.rawC14[i][6] = (unsigned char)physical;
            f.rawC14[i][7] = 0;
        }
        /* Free 1 then 0 so source LIFO reuse next selects slot 0. */
        CHECK(F0734_TIMELINE_NativeRemove_Compat(
            &f.world.timeline, 1, NULL, NULL));
        CHECK(F0734_TIMELINE_NativeRemove_Compat(
            &f.world.timeline, 0, NULL, NULL));
        CHECK(f.world.timeline.count == 2);
        memcpy(rawBefore, f.rawC14, sizeof(rawBefore));
        memcpy(typedBefore, f.c14, sizeof(typedBefore));
        staged = f.world.timeline;
        memset(&source, 0, sizeof(source));
        memset(&payload, 0, sizeof(payload));
        source.map_time = DM1_MAP_TIME_MAKE(0, 99);
        source.type = DM1_EVENT_PLAY_SOUND;
        payload.kind = TIMELINE_EVENT_PLAY_SOUND;
        payload.fireAtTick = 99;
        CHECK(F0733_TIMELINE_NativeSchedule_Compat(
            &staged, &source, &payload, &physical));
        CHECK(physical == 0);
        CHECK(F0890j_ORCH_CommitNonProjectileTimeline_Compat(&f.world, &staged));
        CHECK(!memcmp(rawBefore, f.rawC14, sizeof(rawBefore)));
        CHECK(!memcmp(typedBefore, f.c14, sizeof(typedBefore)));
        staged = f.world.timeline;
        CHECK(F0734_TIMELINE_NativeRemove_Compat(&staged, 0, NULL, NULL));
        CHECK(F0890j_ORCH_CommitNonProjectileTimeline_Compat(&f.world, &staged));
        CHECK(!memcmp(rawBefore, f.rawC14, sizeof(rawBefore)));
        CHECK(!memcmp(typedBefore, f.c14, sizeof(typedBefore)));

        /* Exercise the actual F0230 producer, not just a staged queue
         * fixture. The C20 source stores native sound 9 in C.SoundIndex. */
        CHECK(DM1_V1_F0230_ScheduleChampionHurtC20Pc34Compat(&f.world, 0));
        CHECK(!memcmp(rawBefore, f.rawC14, sizeof(rawBefore)));
        CHECK(!memcmp(typedBefore, f.c14, sizeof(typedBefore)));
        CHECK(F0731_TIMELINE_NativeSlotLookup_Compat(
            &f.world.timeline, 0, &source, &payload));
        CHECK(source.type == DM1_EVENT_PLAY_SOUND && source.c_cell == 9 &&
              source.c_effect == 0 && source.priority == payload.aux4 &&
              source.b_mapX == f.world.party.mapX &&
              source.b_mapY == f.world.party.mapY && payload.aux1 == 9);
        CHECK(F0734_TIMELINE_NativeRemove_Compat(
            &f.world.timeline, 0, NULL, NULL));

        /* A source-only C49 mutation must fail even with identical sidecar. */
        staged = f.world.timeline;
        CHECK(F0731_TIMELINE_NativeSlotLookup_Compat(
            &staged, 2, &source, &payload));
        source.priority ^= 1;
        CHECK(F0737_TIMELINE_NativeUpdateSlot_Compat(
            &staged, 2, &source, &payload, 1));
        memcpy(wholeBefore, &f, sizeof(f));
        CHECK(!F0890j_ORCH_CommitNonProjectileTimeline_Compat(&f.world, &staged));
        CHECK(!memcmp(wholeBefore, &f, sizeof(f)));

        staged = f.world.timeline;
        CHECK(F0734_TIMELINE_NativeRemove_Compat(&staged, 3, NULL, NULL));
        CHECK(!F0890j_ORCH_CommitNonProjectileTimeline_Compat(&f.world, &staged));
        CHECK(!memcmp(wholeBefore, &f, sizeof(f)));
        /* A host live projectile without a native C14 cannot evade the
         * reverse census through an absent raw row. */
        {
            struct ProjectileInstance_Compat saved = f.world.projectiles.entries[2];
            f.world.projectiles.entries[2].reserved3 = 1;
            f.world.projectiles.entries[2].slotIndex = 2;
            staged = f.world.timeline;
            memcpy(wholeBefore, &f, sizeof(f));
            CHECK(!F0890j_ORCH_CommitNonProjectileTimeline_Compat(
                &f.world, &staged));
            CHECK(!memcmp(wholeBefore, &f, sizeof(f)));
            f.world.projectiles.entries[2] = saved;
        }

        /* A C14 owner missing from BOTH old and staged queues must not
         * evade validation merely because no C49 names it during the scan. */
        {
            struct TimelineQueue_Compat savedQueue = f.world.timeline;
            CHECK(F0734_TIMELINE_NativeRemove_Compat(
                &f.world.timeline, 3, NULL, NULL));
            staged = f.world.timeline;
            memcpy(wholeBefore, &f, sizeof(f));
            CHECK(!F0890j_ORCH_CommitNonProjectileTimeline_Compat(
                &f.world, &staged));
            CHECK(!memcmp(wholeBefore, &f, sizeof(f)));
            f.world.timeline = savedQueue;
        }
        staged = f.world.timeline;
        f.c14[1].eventIndex = 0;
        f.rawC14[1][6] = 0;
        memcpy(wholeBefore, &f, sizeof(f));
        CHECK(!F0890j_ORCH_CommitNonProjectileTimeline_Compat(&f.world, &staged));
        CHECK(!memcmp(wholeBefore, &f, sizeof(f)));
    }
    puts("PASS transactional C14 timeline edits: legacy rebasing and native stable physical slots");
    return 0;
}
