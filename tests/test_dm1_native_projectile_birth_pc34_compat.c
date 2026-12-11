/* Native PC34 F0212 birth must bind C14.EventIndex to a physical EVENT slot.
 * Source-shaped synthetic fixture; no original-media claim. */
#include "memory_tick_orchestrator_pc34_compat.h"
#include "dm1_v1_sound_pc34_compat.h"
#include <stdio.h>
#include <string.h>

#define CHECK(x) do { if (!(x)) { \
    fprintf(stderr, "FAIL %d: %s\n", __LINE__, #x); return 1; \
} } while (0)

typedef struct Fixture {
    struct GameWorld_Compat world;
    struct DungeonDatState_Compat dungeon;
    struct DungeonThings_Compat things;
    struct DungeonMapDesc_Compat map;
    struct DungeonMapTiles_Compat tiles;
    struct DungeonProjectile_Compat c14[3];
    unsigned char rawC14[3][8];
    unsigned char squares[4];
    unsigned short sft[4];
    unsigned short columns[2];
} Fixture;

static Fixture f;

static unsigned short read_u16(const unsigned char* p)
{
    return (unsigned short)(p[0] | ((unsigned short)p[1] << 8));
}

static int init_fixture(int timelineCapacity, int c14Count)
{
    memset(&f, 0, sizeof(f));
    if (!F0881_WORLD_InitDefault_Compat(&f.world, 1)) return 0;
    f.world.gameTick = 100;
    f.world.partyMapIndex = f.world.party.mapIndex = 0;
    f.world.party.mapX = f.world.party.mapY = 0;
    f.world.party.championCount = 3;
    f.world.party.activeChampionIndex = 0;
    for (int i = 0; i < 3; ++i) f.world.party.champions[i].present = 1;

    f.world.dungeon = &f.dungeon;
    f.world.things = &f.things;
    f.dungeon.loaded = f.dungeon.tilesLoaded = 1;
    f.dungeon.header.mapCount = 1;
    f.dungeon.maps = &f.map;
    f.dungeon.tiles = &f.tiles;
    f.dungeon.columnsCumulativeSquareFirstThingCount = f.columns;
    f.dungeon.dungeonColumnCount = 2;
    f.dungeon.header.squareFirstThingCount = 4;
    f.map.width = f.map.height = 2;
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
    f.things.projectileCount = c14Count;
    f.things.thingCounts[THING_TYPE_PROJECTILE] = c14Count;
    f.dungeon.header.thingCounts[THING_TYPE_PROJECTILE] = c14Count;
    f.things.rawThingData[THING_TYPE_PROJECTILE] = &f.rawC14[0][0];
    for (int i = 0; i < 3; ++i) {
        memset(f.rawC14[i], 0xff, sizeof(f.rawC14[i]));
        f.c14[i].next = f.c14[i].slot = f.c14[i].eventIndex = THING_NONE;
        f.c14[i].kineticEnergy = f.c14[i].attack = 255;
    }
    return F0730_TIMELINE_InitNativePC34_Compat(
        &f.world.timeline, f.world.gameTick, timelineCapacity);
}

static int schedule_real_c20_fillers(void)
{
    for (int champion = 0; champion < 3; ++champion) {
        struct DM1_Event_V1 source;
        struct TimelineEvent_Compat payload;
        if (!DM1_V1_F0230_ScheduleChampionHurtC20Pc34Compat(
                &f.world, champion) ||
            !F0731_TIMELINE_NativeSlotLookup_Compat(
                &f.world.timeline, champion, &source, &payload) ||
            source.type != DM1_EVENT_PLAY_SOUND ||
            source.b_mapX != f.world.party.mapX ||
            source.b_mapY != f.world.party.mapY ||
            source.c_cell != 9 + champion || source.c_effect != 0 ||
            payload.kind != TIMELINE_EVENT_PLAY_SOUND ||
            payload.aux1 != 9 + champion ||
            payload.aux3 != DM1_ATARI_C20_RECEIPT) return 0;
    }
    return f.world.timeline.count == 3;
}

static void make_launch(struct ProjectileCreateInput_Compat* launch,
                        int grace, int mapIndex)
{
    memset(launch, 0, sizeof(*launch));
    launch->category = PROJECTILE_CATEGORY_MAGICAL;
    launch->subtype = PROJECTILE_SUBTYPE_HARM_NON_MATERIAL;
    launch->ownerKind = PROJECTILE_OWNER_CHAMPION;
    launch->ownerIndex = 0;
    launch->mapIndex = mapIndex;
    launch->mapX = launch->mapY = 0;
    launch->cell = 1;
    launch->direction = 1;
    launch->kineticEnergy = 72;
    launch->attack = 44;
    launch->stepEnergy = 3;
    launch->currentTick = 100;
    launch->associatedThing = 0xff83;
    launch->attackTypeCode = COMBAT_ATTACK_MAGIC;
    launch->firstMoveGraceFlag = grace;
}

static int source_owner_at(int physical, int expectedType, int ordinal,
                           struct DM1_Event_V1* outSource,
                           struct TimelineEvent_Compat* outPayload)
{
    struct DM1_Event_V1 source;
    struct TimelineEvent_Compat payload;
    unsigned short thing;
    unsigned short motion;
    if (!F0731_TIMELINE_NativeSlotLookup_Compat(
            &f.world.timeline, physical, &source, &payload)) return 0;
    thing = (unsigned short)((THING_TYPE_PROJECTILE << 10) | ordinal | (1u << 14));
    motion = (unsigned short)((1u << 10) | (3u << 12));
    if (source.type != expectedType || source.priority != 0 ||
        DM1_MAP_TIME_MAP(source.map_time) != 0 ||
        DM1_MAP_TIME_TIME(source.map_time) != 101 ||
        source.b_mapX != (unsigned char)thing ||
        source.b_mapY != (unsigned char)(thing >> 8) ||
        source.c_cell != (unsigned char)motion ||
        source.c_effect != (unsigned char)(motion >> 8) ||
        payload.kind != TIMELINE_EVENT_PROJECTILE_MOVE ||
        payload.fireAtTick != 101 || payload.mapIndex != 0 ||
        payload.mapX != 0 || payload.mapY != 0 || payload.cell != 1 ||
        payload.aux0 != ordinal || payload.aux1 != thing ||
        payload.aux2 != expectedType ||
        payload.aux3 != PROJECTILE_SUBTYPE_HARM_NON_MATERIAL ||
        payload.aux4 != 0 ||
        f.c14[ordinal].eventIndex != physical ||
        read_u16(f.rawC14[ordinal] + 6) != physical ||
        f.c14[ordinal].slot != 0xff83 ||
        read_u16(f.rawC14[ordinal] + 2) != 0xff83 ||
        f.c14[ordinal].kineticEnergy != 72 || f.c14[ordinal].attack != 44)
        return 0;
    if (outSource) *outSource = source;
    if (outPayload) *outPayload = payload;
    return 1;
}

static int count_square_owner(unsigned short wanted)
{
    unsigned short thing = F0511_DUNGEON_GetSquareFirstThing_Compat(
        &f.dungeon, &f.things, 0, 0, 0);
    int count = 0;
    for (int guard = 0; guard < 8 && thing != THING_NONE &&
         thing != THING_ENDOFLIST; ++guard) {
        if (thing == wanted) ++count;
        thing = F0512_DUNGEON_GetThingNext_Compat(&f.things, thing);
    }
    return thing == THING_ENDOFLIST ? count : -1;
}

static int test_birth_sequence(void)
{
    struct ProjectileCreateInput_Compat launch;
    struct DM1_Event_V1 source, priorSource;
    struct TimelineEvent_Compat payload, priorPayload;
    struct DungeonProjectile_Compat priorTyped;
    struct ProjectileInstance_Compat priorLive;
    unsigned char priorRaw[8];
    int runtimeSlot = -1;

    CHECK(init_fixture(8, 3));
    CHECK(schedule_real_c20_fillers());
    make_launch(&launch, 1, 0);
    CHECK(F0212_ORCH_CreateSourceProjectile_Compat(
        &f.world, &launch, &runtimeSlot));
    CHECK(runtimeSlot == 0 && f.world.timeline.count == 4);
    CHECK(source_owner_at(3, DM1_EVENT_MOVE_PROJECTILE_IGNORE_IMPACTS,
                         0, &source, &payload));
    CHECK(f.world.timeline.nativePool.timeline[0] == 3);
    CHECK(count_square_owner((unsigned short)((THING_TYPE_PROJECTILE << 10) | 0 | (1u << 14))) == 1);

    priorSource = source;
    priorPayload = payload;
    priorTyped = f.c14[0];
    memcpy(priorRaw, f.rawC14[0], sizeof(priorRaw));
    priorLive = f.world.projectiles.entries[0];
    for (int slot = 0; slot < 3; ++slot) {
        CHECK(F0734_TIMELINE_NativeRemove_Compat(
            &f.world.timeline, slot, NULL, NULL));
    }
    CHECK(f.world.timeline.count == 1 && 3 > f.world.timeline.count);
    CHECK(f.c14[0].eventIndex == 3 && read_u16(f.rawC14[0] + 6) == 3);
    CHECK(F0731_TIMELINE_NativeSlotLookup_Compat(
        &f.world.timeline, 3, &source, &payload));
    CHECK(!memcmp(&source, &priorSource, sizeof(source)) &&
          !memcmp(&payload, &priorPayload, sizeof(payload)) &&
          !memcmp(&f.c14[0], &priorTyped, sizeof(priorTyped)) &&
          !memcmp(f.rawC14[0], priorRaw, sizeof(priorRaw)) &&
          !memcmp(&f.world.projectiles.entries[0], &priorLive, sizeof(priorLive)));

    make_launch(&launch, 0, 0);
    CHECK(F0212_ORCH_CreateSourceProjectile_Compat(
        &f.world, &launch, &runtimeSlot));
    CHECK(runtimeSlot == 1 && f.world.timeline.count == 2 &&
          3 > f.world.timeline.count);
    CHECK(source_owner_at(2, DM1_EVENT_MOVE_PROJECTILE,
                         1, &source, &payload));
    CHECK(source_owner_at(3, DM1_EVENT_MOVE_PROJECTILE_IGNORE_IMPACTS,
                         0, NULL, NULL));
    CHECK(count_square_owner((unsigned short)((THING_TYPE_PROJECTILE << 10) | 0 | (1u << 14))) == 1);
    CHECK(count_square_owner((unsigned short)((THING_TYPE_PROJECTILE << 10) | 1 | (1u << 14))) == 1);

    /* A stale existing C14 index is rejected before the free third C14 or
     * its runtime slot is reserved; no owner is repaired implicitly. */
    f.c14[0].eventIndex = 2;
    f.rawC14[0][6] = 2;
    f.rawC14[0][7] = 0;
    {
        Fixture before;
        memcpy(&before, &f, sizeof(before));
        CHECK(!F0212_ORCH_CreateSourceProjectile_Compat(
            &f.world, &launch, &runtimeSlot));
        CHECK(runtimeSlot == -1 && !memcmp(&before, &f, sizeof(f)));
    }
    f.c14[0].eventIndex = 3;
    f.rawC14[0][6] = 3;
    f.rawC14[0][7] = 0;

    make_launch(&launch, 1, 0);
    CHECK(F0212_ORCH_CreateSourceProjectile_Compat(
        &f.world, &launch, &runtimeSlot));
    CHECK(runtimeSlot == 2 && f.world.timeline.count == 3);
    CHECK(source_owner_at(1, DM1_EVENT_MOVE_PROJECTILE_IGNORE_IMPACTS,
                         2, NULL, NULL));
    CHECK(count_square_owner((unsigned short)((THING_TYPE_PROJECTILE << 10) | 2 | (1u << 14))) == 1);

    /* With all three source C14 rows occupied, a new birth fails without
     * changing any floor, raw, typed, runtime or queue bytes. */
    {
        Fixture before;
        memcpy(&before, &f, sizeof(before));
        CHECK(!F0212_ORCH_CreateSourceProjectile_Compat(
            &f.world, &launch, &runtimeSlot));
        CHECK(runtimeSlot == -1 && !memcmp(&before, &f, sizeof(f)));
    }
    return 0;
}

static int test_full_queue_rejects_before_mutation(void)
{
    struct ProjectileCreateInput_Compat launch;
    Fixture before;
    int runtimeSlot = -1;
    CHECK(init_fixture(3, 3));
    CHECK(schedule_real_c20_fillers());
    make_launch(&launch, 1, 0);
    memcpy(&before, &f, sizeof(before));
    CHECK(!F0212_ORCH_CreateSourceProjectile_Compat(
        &f.world, &launch, &runtimeSlot));
    CHECK(runtimeSlot == -1 && !memcmp(&before, &f, sizeof(f)));
    return 0;
}

static int test_invalid_map_rolls_back(void)
{
    struct ProjectileCreateInput_Compat launch;
    Fixture before;
    int runtimeSlot = -1;
    CHECK(init_fixture(8, 3));
    make_launch(&launch, 1, 1); /* Valid byte, absent dungeon map. */
    memcpy(&before, &f, sizeof(before));
    CHECK(!F0212_ORCH_CreateSourceProjectile_Compat(
        &f.world, &launch, &runtimeSlot));
    CHECK(runtimeSlot == -1 && !memcmp(&before, &f, sizeof(f)));
    return 0;
}

/* DEFS.H EVENT.C.Projectile.StepEnergy is a four-bit field even though
 * F0212 receives an unsigned byte. Preserve that source assignment. */
static int test_source_step_energy_width(void)
{
    static const int values[] = {0, 15, 16, 20, 255};
    struct ProjectileCreateInput_Compat launch;
    struct DM1_Event_V1 source;
    struct TimelineEvent_Compat payload;
    int runtimeSlot;
    for (unsigned i = 0; i < sizeof(values) / sizeof(values[0]); ++i) {
        CHECK(init_fixture(8, 3));
        make_launch(&launch, 1, 0);
        launch.stepEnergy = values[i];
        CHECK(F0212_ORCH_CreateSourceProjectile_Compat(
            &f.world, &launch, &runtimeSlot));
        CHECK(runtimeSlot == 0 && f.world.projectiles.entries[0].stepEnergy ==
              (values[i] & 15));
        CHECK(F0731_TIMELINE_NativeSlotLookup_Compat(
            &f.world.timeline, f.c14[0].eventIndex, &source, &payload));
        CHECK(source.type == DM1_EVENT_MOVE_PROJECTILE_IGNORE_IMPACTS &&
              (source.c_effect >> 4) == (values[i] & 15));
    }
    return 0;
}

int main(void)
{
    CHECK(!test_birth_sequence());
    CHECK(!test_source_step_energy_width());
    CHECK(!test_full_queue_rejects_before_mutation());
    CHECK(!test_invalid_map_rolls_back());
    puts("PASS native PC34 F0212 C14/C48/C49 birth transaction");
    return 0;
}
