#include "dm1_pc34_c11_native_timeline.h"

#include "memory_tick_orchestrator_pc34_compat.h"
#include "dm1_v1_event_timer_pc34_compat.h"
#include "dm1_v1_projectile_impact_attack_f0216_pc34_compat.h"

#include <stdio.h>
#include <string.h>

#define CHECK(condition) do { \
    if (!(condition)) { \
        fprintf(stderr, "FAIL %d: %s\n", __LINE__, #condition); \
        return 1; \
    } \
} while (0)

typedef struct Fixture {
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
} Fixture;

static Fixture f;

static int schedule_filler(unsigned tick, int *outPhysical)
{
    struct DM1_Event_V1 source;
    struct TimelineEvent_Compat payload;
    memset(&source, 0, sizeof(source));
    memset(&payload, 0, sizeof(payload));
    source.map_time = DM1_MAP_TIME_MAKE(0, tick);
    source.type = DM1_EVENT_PLAY_SOUND;
    payload.kind = TIMELINE_EVENT_PLAY_SOUND;
    payload.fireAtTick = tick;
    payload.mapIndex = 0;
    payload.aux0 = 0;
    payload.aux1 = 0;
    payload.aux2 = DM1_EVENT_PLAY_SOUND;
    payload.aux4 = 0;
    return F0733_TIMELINE_NativeSchedule_Compat(
        &f.world.timeline, &source, &payload, outPhysical);
}

static int schedule_duplicate_c11(unsigned championIndex, uint32_t tick,
                                  int *outPhysical)
{
    struct DM1_Event_V1 source;
    struct TimelineEvent_Compat payload;
    memset(&source, 0, sizeof(source));
    memset(&payload, 0, sizeof(payload));
    source.map_time = DM1_MAP_TIME_MAKE(f.world.party.mapIndex, tick);
    source.type = DM1_EVENT_ENABLE_CHAMPION_ACTION;
    source.priority = (unsigned char)championIndex;
    payload.kind = TIMELINE_EVENT_ENABLE_CHAMPION_ACTION;
    payload.fireAtTick = tick;
    payload.mapIndex = f.world.party.mapIndex;
    payload.aux0 = DM1_EVENT_ENABLE_CHAMPION_ACTION;
    payload.aux2 = DM1_EVENT_ENABLE_CHAMPION_ACTION;
    payload.aux4 = (int)championIndex;
    return F0733_TIMELINE_NativeSchedule_Compat(
        &f.world.timeline, &source, &payload, outPhysical);
}

static int c11_at(int physical, struct DM1_Event_V1 *source,
                  struct TimelineEvent_Compat *payload)
{
    return F0731_TIMELINE_NativeSlotLookup_Compat(
        &f.world.timeline, physical, source, payload) &&
        source->type == DM1_EVENT_ENABLE_CHAMPION_ACTION &&
        payload->kind == TIMELINE_EVENT_ENABLE_CHAMPION_ACTION;
}

static int c14_is_unchanged(int physical, const struct DM1_Event_V1 *expected,
                            const struct DungeonProjectile_Compat *decoded,
                            const unsigned char raw[8])
{
    struct DM1_Event_V1 source;
    struct TimelineEvent_Compat payload;
    if (!F0731_TIMELINE_NativeSlotLookup_Compat(
            &f.world.timeline, physical, &source, &payload)) return 0;
    return source.type == expected->type &&
           source.map_time == expected->map_time &&
           source.priority == expected->priority &&
           source.b_mapX == expected->b_mapX &&
           source.b_mapY == expected->b_mapY &&
           source.c_cell == expected->c_cell &&
           source.c_effect == expected->c_effect &&
           payload.kind == TIMELINE_EVENT_PROJECTILE_MOVE &&
           payload.aux0 == 0 && f.c14[0].eventIndex == physical &&
           memcmp(&f.c14[0], decoded, sizeof(*decoded)) == 0 &&
           memcmp(f.rawC14[0], raw, 8) == 0;
}

static int initialize_fixture(void)
{
    struct ProjectileCreateInput_Compat launch;
    int projectileSlot = -1;

    memset(&f, 0, sizeof(f));
    if (!F0881_WORLD_InitDefault_Compat(&f.world, 1)) return 0;
    f.world.gameTick = 100;
    f.world.partyMapIndex = f.world.party.mapIndex = 0;
    f.world.party.mapX = f.world.party.mapY = 0;
    f.world.party.championCount = 1;
    f.world.party.activeChampionIndex = 0;
    f.world.party.champions[0].present = 1;

    f.world.dungeon = &f.dungeon;
    f.world.things = &f.things;
    f.dungeon.loaded = 1;
    f.dungeon.tilesLoaded = 1;
    f.dungeon.header.mapCount = 1;
    f.dungeon.maps = &f.map;
    f.dungeon.tiles = &f.tiles;
    f.dungeon.columnsCumulativeSquareFirstThingCount = f.columns;
    f.dungeon.dungeonColumnCount = 2;
    f.dungeon.header.squareFirstThingCount = 4;
    f.map.width = 2;
    f.map.height = 2;
    f.tiles.squareData = f.squares;
    f.tiles.squareCount = 4;
    for (int i = 0; i < 4; ++i) {
        f.squares[i] = (unsigned char)(DUNGEON_ELEMENT_CORRIDOR << 5);
        f.sft[i] = THING_NONE;
    }
    f.things.loaded = 1;
    f.things.squareFirstThings = f.sft;
    f.things.squareFirstThingCount = 4;
    f.things.projectiles = f.c14;
    f.things.projectileCount = 2;
    f.things.thingCounts[THING_TYPE_PROJECTILE] = 2;
    f.dungeon.header.thingCounts[THING_TYPE_PROJECTILE] = 2;
    f.things.rawThingData[THING_TYPE_PROJECTILE] = &f.rawC14[0][0];
    for (int i = 0; i < 2; ++i) {
        memset(f.rawC14[i], 0xff, sizeof(f.rawC14[i]));
        f.c14[i].next = THING_NONE;
        f.c14[i].slot = THING_NONE;
        f.c14[i].eventIndex = THING_NONE;
    }

    if (!F0730_TIMELINE_InitNativePC34_Compat(
            &f.world.timeline, f.world.gameTick, 32)) return 0;
    memset(&launch, 0, sizeof(launch));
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
    launch.firstMoveGraceFlag = 0;
    launch.currentTick = 100;
    launch.associatedThing = 0xff83;
    return F0212_ORCH_CreateSourceProjectile_Compat(
               &f.world, &launch, &projectileSlot) && projectileSlot == 0;
}

int main(void)
{
    struct DM1_Event_V1 c14Source, source;
    struct TimelineEvent_Compat payload;
    struct DungeonProjectile_Compat c14Decoded;
    unsigned char c14Raw[8];
    int c14Slot = -1;
    int fillers[5];
    int c11Slot = -1;

    CHECK(initialize_fixture());
    CHECK(f.world.timeline.count == 1 &&
          F0735_TIMELINE_NativePeek_Compat(
              &f.world.timeline, &c14Slot, &c14Source, &payload) &&
          c14Slot == 0 && c14Source.type == DM1_EVENT_MOVE_PROJECTILE);
    c14Decoded = f.c14[0];
    memcpy(c14Raw, f.rawC14[0], sizeof(c14Raw));

    /* Put the C11 owner beyond count with physical holes before it. */
    for (int i = 0; i < 5; ++i) {
        CHECK(schedule_filler((unsigned)(200 + i), &fillers[i]));
        CHECK(fillers[i] == i + 1);
    }
    CHECK(DM1_PC34_C11_Schedule(&f.world, 0, 10));
    CHECK(F0732_TIMELINE_NativeNextSlot_Compat(
              &f.world.timeline, 0, &c11Slot, &source, &payload));
    CHECK(c11Slot == 0); /* first occupied physical source slot is C14 */
    CHECK(c11_at(6, &source, &payload));
    CHECK(source.priority == 0 && source.b_mapX == 0 &&
          DM1_MAP_TIME_TIME(source.map_time) == 110 && payload.aux1 == 0);
    for (int i = 0; i < 5; ++i) {
        struct TimelineQueue_Compat staged = f.world.timeline;
        CHECK(F0734_TIMELINE_NativeRemove_Compat(
                  &staged, fillers[i], NULL, NULL));
        CHECK(F0890j_ORCH_CommitNonProjectileTimeline_Compat(
                  &f.world, &staged));
    }
    CHECK(f.world.timeline.count == 2 && 6 > f.world.timeline.count);
    CHECK(c11_at(6, &source, &payload));

    /* Retain opaque B/C bytes on a pointer update; only B's first byte and
     * the matching decoded SlotOrdinal sidecar are semantic for C11. */
    source.b_mapY = 71;
    source.c_cell = 82;
    source.c_effect = 93;
    payload.mapX = 71;
    payload.mapY = 82;
    payload.cell = 93;
    {
        struct TimelineQueue_Compat staged = f.world.timeline;
        CHECK(F0737_TIMELINE_NativeUpdateSlot_Compat(
            &staged, 6, &source, &payload, 0));
        CHECK(F0890j_ORCH_CommitNonProjectileTimeline_Compat(
            &f.world, &staged));
    }
    CHECK(DM1_PC34_C11_MarkActionHand(&f.world, 0));
    CHECK(c11_at(6, &source, &payload) && source.b_mapX == 2 &&
          source.b_mapY == 71 && source.c_cell == 82 && source.c_effect == 93 &&
          payload.aux1 == 2 && payload.mapX == 71 && payload.mapY == 82 &&
          payload.cell == 93);
    CHECK(c14_is_unchanged(c14Slot, &c14Source, &c14Decoded, c14Raw));

    /* F0330 replacement branch: proposed 120 >= old 110, so target 125. */
    CHECK(DM1_PC34_C11_Schedule(&f.world, 0, 20));
    CHECK(c11_at(6, &source, &payload) && source.b_mapX == 0 &&
          DM1_MAP_TIME_TIME(source.map_time) == 125 &&
          payload.fireAtTick == 125);
    /* Second branch: proposed 110 < old 125, so old + (10 >> 1) = 130. */
    CHECK(DM1_PC34_C11_Schedule(&f.world, 0, 10));
    CHECK(c11_at(6, &source, &payload) &&
          DM1_MAP_TIME_TIME(source.map_time) == 130 &&
          payload.fireAtTick == 130);
    CHECK(c14_is_unchanged(c14Slot, &c14Source, &c14Decoded, c14Raw));

    /* A duplicate C11 owner rejects scheduling and pointer mutation without
     * publishing any part of either transaction. */
    CHECK(schedule_duplicate_c11(0, 140, &c11Slot));
    {
        struct TimelineQueue_Compat before = f.world.timeline;
        CHECK(!DM1_PC34_C11_Schedule(&f.world, 0, 6));
        CHECK(!DM1_PC34_C11_MarkActionHand(&f.world, 0));
        CHECK(memcmp(&before, &f.world.timeline, sizeof(before)) == 0);
    }
    {
        struct TimelineQueue_Compat staged = f.world.timeline;
        CHECK(F0734_TIMELINE_NativeRemove_Compat(
                  &staged, c11Slot, NULL, NULL));
        CHECK(F0890j_ORCH_CommitNonProjectileTimeline_Compat(
                  &f.world, &staged));
    }

    /* A raw/sidecar owner mismatch is rejected atomically. */
    CHECK(c11_at(6, &source, &payload));
    f.world.timeline.events[6].aux4 = 1;
    {
        struct TimelineQueue_Compat before = f.world.timeline;
        CHECK(!DM1_PC34_C11_Schedule(&f.world, 0, 4));
        CHECK(!DM1_PC34_C11_MarkActionHand(&f.world, 0));
        CHECK(memcmp(&before, &f.world.timeline, sizeof(before)) == 0);
    }
    f.world.timeline.events[6].aux4 = 0;

    /* Removed champion cleanup deletes only the stale C11 owner. */
    f.world.party.championCount = 0;
    f.world.party.champions[0].present = 0;
    CHECK(DM1_PC34_C11_ClearRemovedOwner(&f.world, 0));
    CHECK(!F0731_TIMELINE_NativeSlotLookup_Compat(
              &f.world.timeline, 6, &source, &payload));
    CHECK(f.world.timeline.count == 1 &&
          c14_is_unchanged(c14Slot, &c14Source, &c14Decoded, c14Raw));

    puts("PASS native PC34 C11 schedule, pointer, stale-owner and C14 lifecycle");
    return 0;
}
