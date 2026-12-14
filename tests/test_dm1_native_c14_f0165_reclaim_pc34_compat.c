/* DUNGEON.C F0165/F0166 and PROJEXPL.C F0212/F0214/F0215.
 * Source-shaped synthetic pools, not an original-media or campaign claim.
 * Every initial C14/EVENT is born through the unchanged public constructor. */
#define main f0165_retained_birth_controls_main
#include "test_dm1_native_projectile_birth_pc34_compat.c"
#undef main

static struct DungeonMapDesc_Compat reclaimMaps[2];
static struct DungeonMapTiles_Compat reclaimTiles[2];
static unsigned char reclaimOtherSquares[4];
static unsigned short reclaimColumns[4];
static struct DungeonWeapon_Compat reclaimWeapon;
static unsigned char reclaimRawWeapon[4];
static struct DungeonSensor_Compat reclaimSensors[2];
static struct DungeonTeleporter_Compat reclaimTp;
static unsigned char reclaimRawTp[6];
static unsigned char reclaimRawSensors[2][8];
static DM1RuntimeContext_Compat sourceContext;

static void reclaim_u16(unsigned char* raw, unsigned short value)
{
    raw[0] = (unsigned char)value; raw[1] = (unsigned char)(value >> 8);
}

static int reclaim_fixture(int capacity, int partyProtected, int sensorBarrier, int physicalVictim)
{
    CHECK(init_fixture(capacity, 3));
    reclaimMaps[0] = reclaimMaps[1] = f.map;
    reclaimTiles[0] = reclaimTiles[1] = f.tiles;
    memset(reclaimOtherSquares, DUNGEON_ELEMENT_CORRIDOR << 5, sizeof(reclaimOtherSquares));
    reclaimTiles[1].squareData = reclaimOtherSquares;
    memset(reclaimColumns, 0, sizeof(reclaimColumns));
    f.dungeon.maps = reclaimMaps; f.dungeon.tiles = reclaimTiles;
    f.dungeon.header.mapCount = 2;
    f.dungeon.columnsCumulativeSquareFirstThingCount = reclaimColumns;
    f.dungeon.dungeonColumnCount = 4;
    f.things.squareFirstThingCount = f.dungeon.header.squareFirstThingCount = 4;
    memset(&sourceContext, 0, sizeof(sourceContext));
    sourceContext.f0230I34EProgramAdmitted = 1;
    memset(&reclaimWeapon, 0, sizeof(reclaimWeapon));
    memset(reclaimRawWeapon, 0, sizeof(reclaimRawWeapon));
    reclaimWeapon.next = THING_ENDOFLIST;
    reclaim_u16(reclaimRawWeapon, THING_ENDOFLIST);
    f.things.weapons = &reclaimWeapon; f.things.rawThingData[THING_TYPE_WEAPON] = reclaimRawWeapon;
    f.things.weaponCount = f.things.thingCounts[THING_TYPE_WEAPON] =
        f.dungeon.header.thingCounts[THING_TYPE_WEAPON] = 1;
    f.dungeon.dm1SensorEditionPolicyBound = 1;
    f.dungeon.dm1SensorF0268PriorityByEffect = 1;
    if (sensorBarrier) {
        f.things.sensors = reclaimSensors; f.things.rawThingData[THING_TYPE_SENSOR] = reclaimRawSensors[0];
        f.things.sensorCount = f.things.thingCounts[THING_TYPE_SENSOR] =
            f.dungeon.header.thingCounts[THING_TYPE_SENSOR] = sensorBarrier == 4 ? 2 : 1;
        memset(&reclaimSensors[0], 0, sizeof(reclaimSensors[0]));
        memset(reclaimRawSensors[0], 0, sizeof(reclaimRawSensors[0]));
        reclaimSensors[0].next = THING_ENDOFLIST; reclaimSensors[0].sensorType = 1;
        reclaim_u16(reclaimRawSensors[0], THING_ENDOFLIST); reclaim_u16(reclaimRawSensors[0] + 2, 1);
        if (sensorBarrier == 2 || sensorBarrier == 4) {
            /* F0165 victim square has no enabled sensor. Its associated
             * ordinary Slot traverses TP to a sensor-first square; F0212
             * itself adds C14 without moving it through that teleporter. */
            memset(&reclaimTp, 0, sizeof(reclaimTp)); memset(reclaimRawTp, 0, sizeof(reclaimRawTp));
            reclaimTp.next = THING_ENDOFLIST; reclaimTp.scope = 3;
            reclaimTp.targetMapY = reclaimTp.targetMapIndex = 1;
            reclaim_u16(reclaimRawTp, THING_ENDOFLIST);
            reclaim_u16(reclaimRawTp + 2, 0x6020); reclaim_u16(reclaimRawTp + 4, 0x0100);
            f.things.teleporters = &reclaimTp; f.things.rawThingData[1] = reclaimRawTp;
            f.things.teleporterCount = f.things.thingCounts[1] = f.dungeon.header.thingCounts[1] = 1;
            reclaimOtherSquares[0] = (DUNGEON_ELEMENT_TELEPORTER << 5) | 0x08;
            CHECK(F0514_DUNGEON_LinkThingToList_Compat(&f.dungeon, &f.things,
                0x0400, THING_ENDOFLIST, 1, 0, 0));
            if (sensorBarrier == 4) {
                reclaimSensors[0].localEffect = 1; reclaimSensors[0].localMultiple = 10;
                reclaimSensors[0].targetCell = 2; reclaimSensors[0].targetMapX = 2;
                reclaim_u16(reclaimRawSensors[0] + 4, 0x0800); reclaim_u16(reclaimRawSensors[0] + 6, 0x00a0);
                memset(&reclaimSensors[1], 0, sizeof(reclaimSensors[1]));
                memset(reclaimRawSensors[1], 0, sizeof(reclaimRawSensors[1]));
                reclaimSensors[1].next = THING_ENDOFLIST; reclaimSensors[1].sensorType = 1;
                reclaimSensors[1].targetMapX = reclaimSensors[1].targetMapY = 1;
                reclaimSensors[1].localMultiple = 0x84;
                reclaim_u16(reclaimRawSensors[1], THING_ENDOFLIST); reclaim_u16(reclaimRawSensors[1] + 2, 1);
                reclaim_u16(reclaimRawSensors[1] + 6, 0x0840);
                f.things.sensorCount = f.things.thingCounts[3] = f.dungeon.header.thingCounts[3] = 2;
                reclaimMaps[0].difficulty = 1; reclaimMaps[1].difficulty = 3;
                f.world.gameTick = f.world.lifecycle.gameTime = 1000;
                f.world.lifecycle.lastCreatureAttackTime = 1000;
                CHECK(F0730_TIMELINE_InitNativePC34_Compat(&f.world.timeline, 1000, capacity));
                for (int c = 0; c < 3; ++c) {
                    f.world.party.champions[c].hp.current = f.world.party.champions[c].hp.maximum = 100;
                    for (int k = 0; k < 4; ++k) f.world.party.champions[c].skillExperience[k] = 10000;
                }
                CHECK(F0859_LIFECYCLE_Init_Compat(&f.world.lifecycle, &f.world.party));
                f.world.lifecycle.gameTime = 1000;
                f.world.lifecycle.lastCreatureAttackTime = 900; /* neither stale nor recent doubling */
                for (int c = 0; c < 3; ++c) for (int k = 0; k < 20; ++k) {
                    f.world.lifecycle.champions[c].skills20[k].experience = 10000;
                    f.world.lifecycle.champions[c].skills20[k].temporaryExperience = 0;
                }
            } else {
                reclaimSensors[0].onceOnly = reclaimSensors[0].audible = 1;
                reclaimSensors[0].targetMapX = reclaimSensors[0].targetMapY = 1;
                reclaimSensors[0].localMultiple = 0x84;
                reclaim_u16(reclaimRawSensors[0] + 4, 0x44); reclaim_u16(reclaimRawSensors[0] + 6, 0x0840);
            }
            CHECK(F0514_DUNGEON_LinkThingToList_Compat(&f.dungeon, &f.things,
                0x0c00, THING_ENDOFLIST, 1, 0, 1));
            if (sensorBarrier == 4) CHECK(F0514_DUNGEON_LinkThingToList_Compat(&f.dungeon, &f.things,
                0x0c01, THING_ENDOFLIST, 1, 0, 1));
        }
        if (sensorBarrier == 1) CHECK(F0514_DUNGEON_LinkThingToList_Compat(&f.dungeon, &f.things,
            (unsigned short)(THING_TYPE_SENSOR << 10), THING_ENDOFLIST, 1, 0, 0));
    }
    for (int i = 0; i < 3; ++i) {
        struct ProjectileCreateInput_Compat input;
        int slot = -1;
        make_launch(&input, 1, partyProtected == 2 ? (i ? 0 : 1) : (partyProtected ? 0 : 1));
        input.currentTick = (int)f.world.gameTick;
        if (physicalVictim && !i) {
            input.category = PROJECTILE_CATEGORY_KINETIC;
            input.subtype = PROJECTILE_SUBTYPE_KINETIC_ARROW;
            input.associatedThing = 0x1400;
        }
        CHECK(F0212_ORCH_CreateSourceProjectile_Compat(&f.world, &input, &slot) && slot == i);
        if (sensorBarrier == 3 && i == 0) CHECK(F0514_DUNGEON_LinkThingToList_Compat(
            &f.dungeon, &f.things, (unsigned short)(THING_TYPE_SENSOR << 10), THING_ENDOFLIST, 1, 0, 0));
    }
    CHECK(f.world.timeline.count == 3 && f.world.projectiles.count == 3);
    for (int i = 0; i < 3; ++i) CHECK(F0890g_ORCH_ValidateF0218ImpactOwner_Compat(&f.world, i));
    return 0;
}

static int reclaim_floor_count(unsigned short identity, int* outCell)
{
    int count = 0;
    for (int map = 0; map < 2; ++map) for (int x = 0; x < 2; ++x) for (int y = 0; y < 2; ++y) {
        if (!(reclaimTiles[map].squareData[x * 2 + y] & DUNGEON_SQUARE_MASK_THING_LIST)) continue;
        int index = F0510_DUNGEON_GetSquareFirstThingIndex_Compat(&f.dungeon, map, x, y);
        if (index < 0 || index >= f.things.squareFirstThingCount) return -1;
        unsigned short thing = f.sft[index];
        int guard = 0;
        while (thing != THING_ENDOFLIST) {
            if (thing == THING_NONE || ++guard > 0x4000) return -1;
            if ((thing & 0x3fffu) == identity) { ++count; if (outCell) *outCell = THING_GET_CELL(thing); }
            thing = F0512_DUNGEON_GetThingNext_Compat(&f.things, thing);
        }
    }
    return count;
}

static int actual_full_reclaim(int physicalVictim)
{
    struct ProjectileCreateInput_Compat input;
    struct TickResult_Compat result;
    struct DM1_Event_V1 survivors[2];
    struct TimelineEvent_Compat payloads[2];
    int physical[2], slot = -1, cell = -1;
    CHECK(!reclaim_fixture(3, 0, 0, physicalVictim));
    for (int i = 0; i < 2; ++i) {
        physical[i] = f.c14[i + 1].eventIndex;
        CHECK(F0731_TIMELINE_NativeSlotLookup_Compat(&f.world.timeline, physical[i], &survivors[i], &payloads[i]));
    }
    uint32_t rng = f.world.masterRng.seed;
    static Fixture beforeQuery;
    unsigned short beforeColumns[4];
    memcpy(&beforeQuery, &f, sizeof(f)); memcpy(beforeColumns, reclaimColumns, sizeof(beforeColumns));
    CHECK(DM1_PC34_CanCastSourceProjectileWithActionDisableAndContext(&f.world, 0, 0, &sourceContext));
    CHECK(DM1_PC34_CanCastSourceProjectileWithActionDisableAndContext(&f.world, 0, 0, &sourceContext));
    CHECK(!memcmp(&beforeQuery, &f, sizeof(f)) && !memcmp(beforeColumns, reclaimColumns, sizeof(beforeColumns)));
    CHECK(f.world.pc34F0165DiscardState.last_discarded_map[14] == 0);
    make_launch(&input, 1, 1); input.cell = 2; input.direction = 3;
    input.associatedThing = 0xff80; input.kineticEnergy = 73; input.attack = 91;
    memset(&result, 0, sizeof(result));
    CHECK(F0212_ORCH_CreateSourceProjectileWithContext_Compat(&f.world, &input, &slot, &result, &sourceContext));
    CHECK(slot == 0 && f.world.gameTick == 100 && f.world.masterRng.seed == rng &&
        f.world.timeline.count == 3 && f.world.projectiles.count == 3 && !f.world.pc34NativeTimelineFault);
    CHECK(f.world.pc34F0165DiscardState.last_discarded_map[14] == 1 &&
        f.c14[0].slot == 0xff80 && f.c14[0].attack == 91 && f.c14[0].kineticEnergy == 73 &&
        f.c14[0].eventIndex == 0 && read_u16(f.rawC14[0] + 6) == 0);
    CHECK(f.world.pc34CurrentProjectileEvent.phase == DM1_CURRENT_PROJECTILE_EVENT_NONE);
    for (int i = 0; i < 3; ++i) {
        CHECK(f.world.pc34QueuedProjectileImpacts[i].phase == DM1_CURRENT_PROJECTILE_EVENT_NONE);
        CHECK(F0890g_ORCH_ValidateF0218ImpactOwner_Compat(&f.world, i));
        CHECK(reclaim_floor_count((unsigned short)((14 << 10) | i), NULL) == 1);
    }
    for (int i = 0; i < 2; ++i) {
        struct DM1_Event_V1 source; struct TimelineEvent_Compat payload;
        CHECK(F0731_TIMELINE_NativeSlotLookup_Compat(&f.world.timeline, physical[i], &source, &payload));
        CHECK(!memcmp(&source, &survivors[i], sizeof(source)) && !memcmp(&payload, &payloads[i], sizeof(payload)));
    }
    CHECK(reclaim_floor_count(0x1400, &cell) == physicalVictim);
    if (physicalVictim) CHECK(cell == 1 && reclaimWeapon.type == 0 &&
        read_u16(reclaimRawWeapon) == reclaimWeapon.next && reclaimWeapon.next == 0xb800);
    return 0;
}

static int actual_none_and_physical_fallback(int sensorBarrier)
{
    struct ProjectileCreateInput_Compat input;
    struct TickResult_Compat result;
    unsigned char before[sizeof(f.rawC14)];
    int slot = 77, cell = -1;
    CHECK(!reclaim_fixture(sensorBarrier ? 8 : 3, !sensorBarrier, sensorBarrier, 0));
    make_launch(&input, 1, sensorBarrier ? 1 : 0); input.cell = 2;
    memcpy(before, f.rawC14, sizeof(before)); memset(&result, 0, sizeof(result));
    CHECK(F0212_ORCH_CreateSourceProjectileWithContext_Compat(&f.world, &input, &slot, &result, &sourceContext) ==
        DM1_SOURCE_PROJECTILE_CREATE_NO_BIRTH_MAGICAL);
    CHECK(slot == -1 && f.world.timeline.count == 3 && f.world.projectiles.count == 3 &&
        !memcmp(before, f.rawC14, sizeof(before)) && !f.world.pc34NativeTimelineFault);
    CHECK(f.world.pc34F0165DiscardState.last_discarded_map[14] == 0);
    /* The no-eligible table is different from EVENT-full. Physical NONE
     * places the exact incoming object, while magic above made no birth. */
    if (sensorBarrier) return 0;
    input.category = PROJECTILE_CATEGORY_KINETIC; input.subtype = PROJECTILE_SUBTYPE_KINETIC_ARROW;
    input.associatedThing = 0x1400;
    CHECK(F0212_ORCH_CreateSourceProjectileWithContext_Compat(&f.world, &input, &slot, &result, &sourceContext) ==
        DM1_SOURCE_PROJECTILE_CREATE_NO_BIRTH_PHYSICAL_DROP);
    CHECK(slot == -1 && reclaim_floor_count(0x1400, &cell) == 1 && cell == 2 &&
        f.world.timeline.count == 3 && f.world.projectiles.count == 3 && !f.world.pc34NativeTimelineFault);
    for (int i = 0; i < 3; ++i) CHECK(F0890g_ORCH_ValidateF0218ImpactOwner_Compat(&f.world, i));
    return 0;
}

struct ReclaimSoundSpy { int count, bad, reenter; };
static int reclaim_sound(void* user, struct GameWorld_Compat* world,
    const DM1SourceSoundRequest_Compat* request)
{
    struct ReclaimSoundSpy* spy = user;
    struct DM1_Event_V1 source; struct TimelineEvent_Compat payload;
    ++spy->count;
    if (world != &f.world || !request || request->soundIndex != DM1_SND_SWITCH ||
        request->mode != 1 || request->sourceMapIndex != 1 || request->sourceX || request->sourceY != 1 ||
        world->timeline.count != 2 || world->things->projectiles[0].next != THING_ENDOFLIST ||
        world->pc34QueuedProjectileImpacts[0].phase != DM1_QUEUED_PROJECTILE_RECLAIM_UNLINKED ||
        F0731_TIMELINE_NativeSlotLookup_Compat(&world->timeline, 0, &source, &payload) ||
        reclaimSensors[0].sensorType != 1 || (read_u16(reclaimRawSensors[0] + 2) & 127u) != 1 ||
        reclaim_floor_count(0x1400, NULL) != 0) spy->bad = 1;
    if (spy->reenter) {
        static struct GameWorld_Compat before;
        struct ProjectileCreateInput_Compat input;
        struct TickResult_Compat result;
        unsigned char rawBefore[sizeof(f.rawC14)];
        unsigned short headsBefore[4], columnsBefore[4];
        int slot = 77;
        memcpy(&before, world, sizeof(before)); memcpy(rawBefore, f.rawC14, sizeof(rawBefore));
        memcpy(headsBefore, f.sft, sizeof(headsBefore)); memcpy(columnsBefore, reclaimColumns, sizeof(columnsBefore));
        make_launch(&input, 1, 0); memset(&result, 0, sizeof(result));
        if (F0212_ORCH_CreateSourceProjectileWithContext_Compat(world, &input, &slot, &result, &sourceContext) !=
                DM1_SOURCE_PROJECTILE_CREATE_FAILED || slot != -1 ||
            memcmp(&before, world, sizeof(before)) || memcmp(rawBefore, f.rawC14, sizeof(rawBefore)) ||
            memcmp(headsBefore, f.sft, sizeof(headsBefore)) || memcmp(columnsBefore, reclaimColumns, sizeof(columnsBefore)))
            spy->bad = 1;
    }
    return 1;
}

/* A physical Slot moves through an actual active TP to a sensor-first
 * destination. That real addition schedules C06 in the deleted C48 slot
 * before F0166/F0212 publishes the replacement. Capacity3 then has a real
 * F0238 failure prefix; capacity4 completes at physical3. */
static int actual_event_delete_first(int capacity)
{
    struct ProjectileCreateInput_Compat input;
    struct TickResult_Compat result;
    struct DM1_Event_V1 source;
    struct TimelineEvent_Compat payload;
    struct ReclaimSoundSpy spy = {0};
    DM1SourceSoundRuntime_Compat sound = {0};
    int slot = -1, cell = -1;
    CHECK(!reclaim_fixture(capacity, 0, 2, 1));
    spy.reenter = capacity == 4;
    sound.user = &spy; sound.request = reclaim_sound;
    sourceContext.sourceSoundRuntime = &sound;
    make_launch(&input, 1, 1); input.cell = 2; input.associatedThing = 0xff80;
    memset(&result, 0, sizeof(result));
    int rc = F0212_ORCH_CreateSourceProjectileWithContext_Compat(
        &f.world, &input, &slot, &result, &sourceContext);
    CHECK(spy.count == 1 && !spy.bad && reclaimSensors[0].sensorType == 0 &&
        (read_u16(reclaimRawSensors[0] + 2) & 127u) == 0);
    for (int i = 0; i < result.emissionCount; ++i)
        CHECK(result.emissions[i].kind != EMIT_SOUND_REQUEST && result.emissions[i].kind != EMIT_SOUND_REQUEST_IMMEDIATE);
    CHECK(F0731_TIMELINE_NativeSlotLookup_Compat(&f.world.timeline, 0, &source, &payload));
    CHECK(source.type == DM1_EVENT_CORRIDOR && source.priority == 1 &&
        DM1_MAP_TIME_MAP(source.map_time) == 1 && DM1_MAP_TIME_TIME(source.map_time) == 100);
    CHECK(reclaim_floor_count(0x1400, &cell) == 1 && cell == 1 &&
        f.world.pc34F0165DiscardState.last_discarded_map[14] == 1);
    CHECK(f.world.gameTick == 100 && f.world.projectiles.count == 3 &&
        f.world.pc34QueuedProjectileImpacts[0].phase == DM1_CURRENT_PROJECTILE_EVENT_NONE);
    if (capacity == 3) {
        CHECK(!rc && slot == -1 && f.world.pc34NativeTimelineFault == 1 &&
            f.world.timeline.count == 3 && f.c14[0].slot == 0xff80 &&
            f.c14[0].eventIndex == 0 && read_u16(f.rawC14[0] + 6) == 0);
        CHECK(payload.kind != TIMELINE_EVENT_PROJECTILE_MOVE);
    } else {
        CHECK(rc && slot == 0 && !f.world.pc34NativeTimelineFault && f.world.timeline.count == 4 &&
            f.c14[0].eventIndex == 3 && F0890g_ORCH_ValidateF0218ImpactOwner_Compat(&f.world, 0));
    }
    return 0;
}

static int actual_empty_head_reclaim(int physicalVictim)
{
    struct ProjectileCreateInput_Compat input;
    struct TickResult_Compat result;
    int slot = -1;
    CHECK(!reclaim_fixture(3, 2, 0, physicalVictim));
    CHECK(reclaimColumns[0] == 0 && reclaimColumns[1] == 1 &&
        reclaimColumns[2] == 1 && reclaimColumns[3] == 2);
    make_launch(&input, 1, 1); input.mapY = 1; input.cell = 2;
    memset(&result, 0, sizeof(result));
    CHECK(F0212_ORCH_CreateSourceProjectileWithContext_Compat(
        &f.world, &input, &slot, &result, &sourceContext) == DM1_SOURCE_PROJECTILE_CREATE_BORN);
    CHECK(slot == 0 && !f.world.pc34NativeTimelineFault &&
        !!(reclaimOtherSquares[0] & DUNGEON_SQUARE_MASK_THING_LIST) == physicalVictim &&
        (reclaimOtherSquares[1] & DUNGEON_SQUARE_MASK_THING_LIST));
    CHECK(reclaimColumns[0] == 0 && reclaimColumns[1] == 1 && reclaimColumns[2] == 1 &&
        reclaimColumns[3] == (physicalVictim ? 3 : 2));
    for (int i = physicalVictim ? 3 : 2; i < 4; ++i) CHECK(f.sft[i] == THING_NONE);
    for (int i = 0; i < 3; ++i) CHECK(F0890g_ORCH_ValidateF0218ImpactOwner_Compat(&f.world, i));
    CHECK(reclaim_floor_count(0x1400, NULL) == physicalVictim);
    return 0;
}

static int rejected_graph_shape(int corruption)
{
    static Fixture before;
    struct ProjectileCreateInput_Compat input;
    struct TickResult_Compat result;
    unsigned short columnsBefore[4];
    int slot = -1;
    CHECK(!reclaim_fixture(8, 0, 0, 0));
    /* Deliberate malformed inputs before the operation; no production
     * mutation may happen for a tail orphan, cycle, missing owner or bad
     * cumulative base. The ordinary valid spare NONE tail is tested above. */
    if (corruption == 0) f.sft[3] = 0x3800;
    if (corruption == 1) { reclaim_u16(f.rawC14[2], 0x7800); f.c14[2].next = 0x7800; }
    if (corruption == 2) { reclaim_u16(f.rawC14[0], THING_ENDOFLIST); f.c14[0].next = THING_ENDOFLIST; }
    if (corruption == 3) ++reclaimColumns[3];
    memcpy(&before, &f, sizeof(before)); memcpy(columnsBefore, reclaimColumns, sizeof(columnsBefore));
    make_launch(&input, 1, 1); memset(&result, 0, sizeof(result));
    CHECK(!F0212_ORCH_CreateSourceProjectileWithContext_Compat(
        &f.world, &input, &slot, &result, &sourceContext));
    CHECK(!memcmp(&before, &f, sizeof(f)) && !memcmp(columnsBefore, reclaimColumns, sizeof(columnsBefore)));
    return 0;
}

static int actual_long_mixed_chain(void)
{
    static struct DungeonWeapon_Compat weapons[1024];
    static unsigned char rawWeapons[1024][4];
    static struct DungeonArmour_Compat armour;
    static unsigned char rawArmour[4];
    struct ProjectileCreateInput_Compat input;
    struct TickResult_Compat result;
    int slot = -1;
    CHECK(init_fixture(8, 1));
    reclaimMaps[0] = reclaimMaps[1] = f.map;
    reclaimTiles[0] = reclaimTiles[1] = f.tiles;
    memset(reclaimOtherSquares, DUNGEON_ELEMENT_CORRIDOR << 5, sizeof(reclaimOtherSquares));
    reclaimTiles[1].squareData = reclaimOtherSquares;
    memset(reclaimColumns, 0, sizeof(reclaimColumns));
    f.dungeon.maps = reclaimMaps; f.dungeon.tiles = reclaimTiles; f.dungeon.header.mapCount = 2;
    f.dungeon.columnsCumulativeSquareFirstThingCount = reclaimColumns; f.dungeon.dungeonColumnCount = 4;
    memset(&sourceContext, 0, sizeof(sourceContext)); sourceContext.f0230I34EProgramAdmitted = 1;
    memset(weapons, 0, sizeof(weapons)); memset(rawWeapons, 0, sizeof(rawWeapons));
    memset(&armour, 0, sizeof(armour)); memset(rawArmour, 0, sizeof(rawArmour));
    f.things.weapons = weapons; f.things.weaponCount = f.things.thingCounts[5] = f.dungeon.header.thingCounts[5] = 1024;
    f.things.rawThingData[5] = &rawWeapons[0][0];
    f.things.armours = &armour; f.things.armourCount = f.things.thingCounts[6] = f.dungeon.header.thingCounts[6] = 1;
    f.things.rawThingData[6] = rawArmour;
    for (int i = 0; i < 1024; ++i) {
        unsigned short next = i == 1023 ? 0x1800 : (unsigned short)(0x1400 | (i + 1));
        weapons[i].next = next; reclaim_u16(rawWeapons[i], next);
    }
    armour.next = THING_ENDOFLIST; reclaim_u16(rawArmour, THING_ENDOFLIST);
    reclaimOtherSquares[0] |= DUNGEON_SQUARE_MASK_THING_LIST;
    f.sft[0] = 0x1400; reclaimColumns[3] = 1;
    make_launch(&input, 1, 1);
    CHECK(F0212_ORCH_CreateSourceProjectile_Compat(&f.world, &input, &slot) && slot == 0);
    CHECK(armour.next == 0x7800 && read_u16(rawArmour) == 0x7800 &&
        F0890g_ORCH_ValidateF0218ImpactOwner_Compat(&f.world, 0));
    input.mapY = 1; input.cell = 2;
    memset(&result, 0, sizeof(result));
    CHECK(F0212_ORCH_CreateSourceProjectileWithContext_Compat(
        &f.world, &input, &slot, &result, &sourceContext) == DM1_SOURCE_PROJECTILE_CREATE_BORN);
    CHECK(slot == 0 && !f.world.pc34NativeTimelineFault && armour.next == THING_ENDOFLIST &&
        read_u16(rawArmour) == THING_ENDOFLIST && f.world.projectiles.entries[0].mapY == 1 &&
        reclaim_floor_count(0x3800, NULL) == 1 && reclaimColumns[3] == 2 &&
        f.sft[2] == THING_NONE && f.sft[3] == THING_NONE);
    for (int i = 0; i < 1024; ++i) CHECK(read_u16(rawWeapons[i]) == weapons[i].next &&
        weapons[i].next == (i == 1023 ? 0x1800 : (unsigned short)(0x1400 | (i + 1))));
    return 0;
}

static int actual_zero_table_policy(void)
{
    static Fixture before;
    struct ProjectileCreateInput_Compat input;
    struct TickResult_Compat result;
    DM1RuntimeContext_Compat unsupported = {0};
    int slot = -1;
    CHECK(init_fixture(4, 0));
    f.things.projectiles = NULL; f.things.rawThingData[14] = NULL;
    memset(&reclaimWeapon, 0, sizeof(reclaimWeapon)); memset(reclaimRawWeapon, 0, sizeof(reclaimRawWeapon));
    reclaimWeapon.next = THING_ENDOFLIST; reclaim_u16(reclaimRawWeapon, THING_ENDOFLIST);
    f.things.weapons = &reclaimWeapon; f.things.weaponCount = f.things.thingCounts[5] = f.dungeon.header.thingCounts[5] = 1;
    f.things.rawThingData[5] = reclaimRawWeapon;
    make_launch(&input, 1, 0); memset(&result, 0, sizeof(result));
    memcpy(&before, &f, sizeof(before));
    CHECK(!F0212_ORCH_CreateSourceProjectile_Compat(&f.world, &input, &slot));
    CHECK(!F0212_ORCH_CreateSourceProjectileWithContext_Compat(&f.world, &input, &slot, &result, &unsupported));
    CHECK(!memcmp(&before, &f, sizeof(f)) && !DM1_PC34_CanCastSourceProjectileWithActionDisable(&f.world, 0, 0));
    memset(&sourceContext, 0, sizeof(sourceContext)); sourceContext.f0230I34EProgramAdmitted = 1;
    CHECK(F0212_ORCH_CreateSourceProjectileWithContext_Compat(&f.world, &input, &slot, &result, &sourceContext) ==
        DM1_SOURCE_PROJECTILE_CREATE_NO_BIRTH_MAGICAL && slot == -1);
    input.associatedThing = 0x1400; input.category = PROJECTILE_CATEGORY_KINETIC;
    input.subtype = PROJECTILE_SUBTYPE_KINETIC_ARROW;
    CHECK(F0212_ORCH_CreateSourceProjectileWithContext_Compat(&f.world, &input, &slot, &result, &sourceContext) ==
        DM1_SOURCE_PROJECTILE_CREATE_NO_BIRTH_PHYSICAL_DROP && slot == -1);
    CHECK(f.sft[0] == 0x5400 && reclaimWeapon.next == THING_ENDOFLIST &&
        read_u16(reclaimRawWeapon) == THING_ENDOFLIST && f.world.timeline.count == 0 &&
        f.world.projectiles.count == 0 && !f.world.pc34NativeTimelineFault && f.world.gameTick == 100);
    return 0;
}

static int actual_off_party_local_xp(int capacity)
{
    struct ProjectileCreateInput_Compat input;
    struct TickResult_Compat result;
    int slot = -1;
    CHECK(!reclaim_fixture(capacity, 0, 4, 1));
    make_launch(&input, 1, 1); input.currentTick = 1000;
    memset(&result, 0, sizeof(result));
    int rc = F0212_ORCH_CreateSourceProjectileWithContext_Compat(&f.world, &input, &slot, &result, &sourceContext);
    CHECK(f.world.gameTick == 1000 && f.world.masterRng.seed == 1 &&
        reclaimMaps[0].difficulty == 1 && reclaimMaps[1].difficulty == 3);
    /* Original F0269:300/3, then F0304's current destination-map factor3.
     * Base10000 avoids a level threshold. Local XP is retained even when
     * the later F0238 birth fails; party-map factor1 would give10100. */
    for (int c = 0; c < 3; ++c) CHECK(
        f.world.lifecycle.champions[c].skills20[LIFECYCLE_SKILL_STEAL].experience == 10300 &&
        f.world.lifecycle.champions[c].skills20[LIFECYCLE_SKILL_NINJA].experience == 10300);
    CHECK(reclaim_floor_count(0x1400, NULL) == 1);
    CHECK((capacity == 4 && rc == DM1_SOURCE_PROJECTILE_CREATE_BORN && slot == 0 && !f.world.pc34NativeTimelineFault) ||
        (capacity == 3 && rc == DM1_SOURCE_PROJECTILE_CREATE_FAILED && slot == -1 && f.world.pc34NativeTimelineFault));
    return 0;
}

static int rejected_typed_sensor_skip(int corruption)
{
    static Fixture before;
    struct F0267ThingMoveRequestPc34Compat move = {0};
    struct F0267ThingMoveResultPc34Compat moved;
    struct ProjectileCreateInput_Compat input;
    struct TickResult_Compat result;
    unsigned short columnsBefore[4];
    int slot = -1;
    CHECK(!reclaim_fixture(8, 0, 1, 0));
    /* Valid raw graph W -> enabled sensor -> A,C, with another genuinely
     * eligible B on the next column. Deliberate typed corruption happens
     * only after this complete source-shaped cold graph is built. */
    reclaimWeapon.next = 0x0c00; reclaim_u16(reclaimRawWeapon, 0x0c00); f.sft[0] = 0x1400;
    move.thing = 0x7801; move.sourceMapIndex = move.destinationMapIndex = 1;
    move.destinationMapX = 1;
    CHECK(F0267_MOVE_MoveThingOnLoadedChain_Compat(&f.world, &move, &moved) && moved.moved);
    if (corruption == 0) reclaimWeapon.next = 0x7800;
    if (corruption == 1) f.things.weapons = NULL;
    if (corruption == 2) f.things.weaponCount = 0;
    memcpy(&before, &f, sizeof(before)); memcpy(columnsBefore, reclaimColumns, sizeof(columnsBefore));
    make_launch(&input, 1, 1); memset(&result, 0, sizeof(result));
    CHECK(F0212_ORCH_CreateSourceProjectileWithContext_Compat(&f.world, &input, &slot, &result, &sourceContext) ==
        DM1_SOURCE_PROJECTILE_CREATE_FAILED);
    CHECK(slot == -1 && !memcmp(&before, &f, sizeof(f)) &&
        !memcmp(columnsBefore, reclaimColumns, sizeof(columnsBefore)) && !f.world.pc34NativeTimelineFault);
    return 0;
}

static int rejected_without_mutation(void)
{
    static Fixture before;
    struct ProjectileCreateInput_Compat input;
    struct TickResult_Compat result;
    int slot = -1;
    CHECK(!reclaim_fixture(8, 0, 0, 0));
    make_launch(&input, 1, 1); memset(&result, 0, sizeof(result));
    memcpy(&before, &f, sizeof(before));
    /* Old NULL wrapper has no I34E reclamation authority. */
    CHECK(!F0212_ORCH_CreateSourceProjectile_Compat(&f.world, &input, &slot));
    CHECK(!memcmp(&before, &f, sizeof(f)));
    DM1RuntimeContext_Compat unsupported = sourceContext;
    unsupported.f0230I34EProgramAdmitted = 0;
    CHECK(!F0212_ORCH_CreateSourceProjectileWithContext_Compat(
        &f.world, &input, &slot, &result, &unsupported));
    CHECK(!memcmp(&before, &f, sizeof(f)));
    input.mapX = 2;
    CHECK(!F0212_ORCH_CreateSourceProjectileWithContext_Compat(&f.world, &input, &slot, &result, &sourceContext));
    CHECK(!memcmp(&before, &f, sizeof(f)));
    input.mapX = 0;
    f.rawC14[0][4] ^= 1; memcpy(&before, &f, sizeof(before));
    CHECK(!F0212_ORCH_CreateSourceProjectileWithContext_Compat(&f.world, &input, &slot, &result, &sourceContext));
    CHECK(!memcmp(&before, &f, sizeof(f)));
    /* Free C14 plus full EVENT is rejection, not allocation NONE/fallback. */
    CHECK(init_fixture(1, 3)); make_launch(&input, 1, 0);
    CHECK(F0212_ORCH_CreateSourceProjectile_Compat(&f.world, &input, &slot));
    memcpy(&before, &f, sizeof(before));
    CHECK(!F0212_ORCH_CreateSourceProjectileWithContext_Compat(&f.world, &input, &slot, &result, &sourceContext));
    CHECK(!memcmp(&before, &f, sizeof(f)));
    return 0;
}

int main(void)
{
    CHECK(!actual_full_reclaim(0));
    CHECK(!actual_full_reclaim(1));
    CHECK(!actual_none_and_physical_fallback(0));
    CHECK(!actual_none_and_physical_fallback(1));
    CHECK(!actual_event_delete_first(4));
    CHECK(!actual_event_delete_first(3));
    CHECK(!actual_empty_head_reclaim(0));
    CHECK(!actual_empty_head_reclaim(1));
    for (int i = 0; i < 4; ++i) CHECK(!rejected_graph_shape(i));
    CHECK(!actual_off_party_local_xp(4));
    CHECK(!actual_off_party_local_xp(3));
    for (int i = 0; i < 3; ++i) CHECK(!rejected_typed_sensor_skip(i));
    CHECK(!actual_long_mixed_chain());
    CHECK(!actual_zero_table_policy());
    CHECK(!rejected_without_mutation());
    puts("PASS source-shaped native I34E C14 full-pool reclaim/NONE/fallback/reject controls");
    return 0;
}
