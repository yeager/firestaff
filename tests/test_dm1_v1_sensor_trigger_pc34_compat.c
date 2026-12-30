/*
 * CTest gate for DM1 V1 Sensor & Trigger System.
 *
 * Tests are source-locked to ReDMCSB MOVESENS.C / DEFS.H / DATA.C.
 * Each test cites the relevant source function and line.
 */

#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include "dm1_v1_sensor_trigger_pc34_compat.h"
#include "memory_sensor_execution_pc34_compat.h"

static int g_pass = 0, g_fail = 0;

#define CHECK(cond, msg) do { \
    if (cond) { g_pass++; } \
    else { g_fail++; printf("FAIL: %s (line %d)\n", msg, __LINE__); } \
} while(0)

/* ----------------------------------------------------------------
 *  Test F0727: SquareTypeToEventType mapping
 *  Source: DATA.C G0059_auc_Graphic562_SquareTypeToEventType[7]
 * ---------------------------------------------------------------- */
static void test_square_type_to_event_type(void) {
    CHECK(F0727_SENSOR_SquareTypeToEventType_Compat(DM1_SQUARE_WALL) == DM1_EVENT_WALL,
          "Wall -> EVENT_WALL (6)");
    CHECK(F0727_SENSOR_SquareTypeToEventType_Compat(DM1_SQUARE_CORRIDOR) == DM1_EVENT_CORRIDOR,
          "Corridor -> EVENT_CORRIDOR (5)");
    CHECK(F0727_SENSOR_SquareTypeToEventType_Compat(DM1_SQUARE_PIT) == DM1_EVENT_PIT,
          "Pit -> EVENT_PIT (9)");
    CHECK(F0727_SENSOR_SquareTypeToEventType_Compat(DM1_SQUARE_STAIRS) == DM1_EVENT_NONE,
          "Stairs -> EVENT_NONE (0)");
    CHECK(F0727_SENSOR_SquareTypeToEventType_Compat(DM1_SQUARE_DOOR) == DM1_EVENT_DOOR,
          "Door -> EVENT_DOOR (10)");
    CHECK(F0727_SENSOR_SquareTypeToEventType_Compat(DM1_SQUARE_TELEPORTER) == DM1_EVENT_TELEPORTER,
          "Teleporter -> EVENT_TELEPORTER (8)");
    CHECK(F0727_SENSOR_SquareTypeToEventType_Compat(DM1_SQUARE_FAKEWALL) == DM1_EVENT_FAKEWALL,
          "FakeWall -> EVENT_FAKEWALL (7)");
    CHECK(F0727_SENSOR_SquareTypeToEventType_Compat(-1) == -1,
          "Invalid (-1) -> -1");
    CHECK(F0727_SENSOR_SquareTypeToEventType_Compat(7) == -1,
          "Invalid (7) -> -1");
}

/* ----------------------------------------------------------------
 *  Test F0728: HOLD effect resolution
 *  Source: MOVESENS.C multiple sites
 * ---------------------------------------------------------------- */
static void test_hold_effect_resolution(void) {
    CHECK(F0728_SENSOR_ResolveHoldEffect_Compat(DM1_EFFECT_HOLD, 1) == DM1_EFFECT_SET,
          "HOLD + active -> SET");
    CHECK(F0728_SENSOR_ResolveHoldEffect_Compat(DM1_EFFECT_HOLD, 0) == DM1_EFFECT_CLEAR,
          "HOLD + inactive -> CLEAR");
    CHECK(F0728_SENSOR_ResolveHoldEffect_Compat(DM1_EFFECT_SET, 0) == DM1_EFFECT_SET,
          "SET passthrough");
    CHECK(F0728_SENSOR_ResolveHoldEffect_Compat(DM1_EFFECT_TOGGLE, 1) == DM1_EFFECT_TOGGLE,
          "TOGGLE passthrough");
}

/* ----------------------------------------------------------------
 *  Test F0720/F0721: Sensor type classification
 *  Source: DEFS.H lines 1256-1284
 * ---------------------------------------------------------------- */
static void test_sensor_classification(void) {
    int isFloor, isWall;

    F0720_SENSOR_ClassifyFloorType_Compat(0, &isFloor);
    CHECK(isFloor == 1, "Type 0 (DISABLED) is valid floor sensor");

    F0720_SENSOR_ClassifyFloorType_Compat(1, &isFloor);
    CHECK(isFloor == 1, "Type 1 (THERON) is floor sensor");

    F0720_SENSOR_ClassifyFloorType_Compat(9, &isFloor);
    CHECK(isFloor == 1, "Type 9 (VERSION_CHECKER) is floor sensor");

    F0720_SENSOR_ClassifyFloorType_Compat(10, &isFloor);
    CHECK(isFloor == 0, "Type 10 is NOT a floor sensor");

    F0721_SENSOR_ClassifyWallType_Compat(1, &isWall);
    CHECK(isWall == 1, "Type 1 is wall sensor");

    F0721_SENSOR_ClassifyWallType_Compat(18, &isWall);
    CHECK(isWall == 1, "Type 18 (END_GAME) is wall sensor");

    F0721_SENSOR_ClassifyWallType_Compat(127, &isWall);
    CHECK(isWall == 1, "Type 127 (CHAMPION_PORTRAIT) is wall sensor");

    F0721_SENSOR_ClassifyWallType_Compat(19, &isWall);
    CHECK(isWall == 0, "Type 19 is NOT a wall sensor");
}

/* ----------------------------------------------------------------
 *  Helper: build a test sensor
 * ---------------------------------------------------------------- */

static unsigned short make_thing(int type, int index, int cell) {
    return (unsigned short)(((cell & 3) << 14) | ((type & 15) << 10) | (index & 0x03FF));
}

static struct DungeonSensor_Compat make_sensor(
    int type, int data, int effect, int revertEffect,
    int onceOnly, int audible, int value,
    int localEffect, int targetMapX, int targetMapY, int targetCell)
{
    struct DungeonSensor_Compat s;
    memset(&s, 0, sizeof(s));
    s.sensorType = (unsigned char)type;
    s.sensorData = (unsigned short)data;
    s.effect = (unsigned char)effect;
    s.revertEffect = (unsigned char)revertEffect;
    s.onceOnly = (unsigned char)onceOnly;
    s.audible = (unsigned char)audible;
    s.value = (unsigned char)value;
    s.localEffect = (unsigned char)localEffect;
    s.targetMapX = (unsigned char)targetMapX;
    s.targetMapY = (unsigned char)targetMapY;
    s.targetCell = (unsigned char)targetCell;
    s.localMultiple = 0;
    return s;
}

/* ----------------------------------------------------------------
 *  Test F0722: Floor sensor — pressure plate (party step on)
 *  Source: F0276 case C001 (THERON_PARTY_CREATURE_OBJECT)
 * ---------------------------------------------------------------- */
static void test_floor_theron_pressure_plate(void) {
    struct DungeonSensor_Compat sensor;
    struct FloorSensorContext_Compat ctx;
    struct SensorTriggerResult_Compat result;

    /* Sensor: type 1 (any), TOGGLE effect, remote target at (3,5) */
    sensor = make_sensor(1, 0, DM1_EFFECT_TOGGLE, 0, 0, 1, 2,
                         0, 3, 5, 0);

    /* Party steps onto empty square */
    memset(&ctx, 0, sizeof(ctx));
    ctx.thingType = DM1_TRIGGER_SOURCE_PARTY;
    ctx.objectType = -1;
    ctx.partyOnSquare = 0;
    ctx.squareHasObject = 0;
    ctx.squareHasGroup = 0;
    ctx.isAddition = 1;
    ctx.partyChampionCount = 4;

    F0722_SENSOR_EvaluateFloor_Compat(&sensor, &ctx, &result);
    CHECK(result.triggered == 1, "Theron plate: party triggers on empty square");
    CHECK(result.resolvedEffect == DM1_EFFECT_TOGGLE, "Theron plate: TOGGLE effect");
    CHECK(result.audible == 1, "Theron plate: audible");
    CHECK(result.targetMapX == 3, "Theron plate: target X=3");
    CHECK(result.targetMapY == 5, "Theron plate: target Y=5");

    /* Source: F0276 case C001:
     * if (P0591_B_PartySquare || L0772_B_SquareContainsObject || L0773_B_SquareContainsGroup)
     *     goto T0276079; */
    ctx.partyOnSquare = 1;
    F0722_SENSOR_EvaluateFloor_Compat(&sensor, &ctx, &result);
    CHECK(result.triggered == 0, "Theron plate: no re-trigger if party already on square");

    ctx.partyOnSquare = 0;
    ctx.squareHasObject = 1;
    F0722_SENSOR_EvaluateFloor_Compat(&sensor, &ctx, &result);
    CHECK(result.triggered == 0, "Theron plate: no trigger if object already on square");

    ctx.squareHasObject = 0;
    ctx.squareHasGroup = 1;
    F0722_SENSOR_EvaluateFloor_Compat(&sensor, &ctx, &result);
    CHECK(result.triggered == 0, "Theron plate: no trigger if group already on square");
}

/* ----------------------------------------------------------------
 *  Test F0722: Floor sensor — party-only pressure plate
 *  Source: F0276 case C003 (FLOOR_PARTY)
 * ---------------------------------------------------------------- */
static void test_floor_party_only_plate(void) {
    struct DungeonSensor_Compat sensor;
    struct FloorSensorContext_Compat ctx;
    struct SensorTriggerResult_Compat result;

    /* Sensor: type 3, data=0 (any direction), SET effect */
    sensor = make_sensor(3, 0, DM1_EFFECT_SET, 0, 0, 0, 1,
                         0, 7, 8, 0);

    memset(&ctx, 0, sizeof(ctx));
    ctx.thingType = DM1_TRIGGER_SOURCE_PARTY;
    ctx.partyChampionCount = 2;
    ctx.isAddition = 1;

    F0722_SENSOR_EvaluateFloor_Compat(&sensor, &ctx, &result);
    CHECK(result.triggered == 1, "Party plate: triggers for party");
    CHECK(result.resolvedEffect == DM1_EFFECT_SET, "Party plate: SET");

    /* Creature should NOT trigger party-only sensor */
    ctx.thingType = DM1_TRIGGER_SOURCE_CREATURE;
    F0722_SENSOR_EvaluateFloor_Compat(&sensor, &ctx, &result);
    CHECK(result.triggered == 0, "Party plate: creature does NOT trigger");

    /* Object should NOT trigger party-only sensor */
    ctx.thingType = DM1_TRIGGER_SOURCE_OBJECT;
    F0722_SENSOR_EvaluateFloor_Compat(&sensor, &ctx, &result);
    CHECK(result.triggered == 0, "Party plate: object does NOT trigger");

    /* Party with 0 champions should NOT trigger */
    ctx.thingType = DM1_TRIGGER_SOURCE_PARTY;
    ctx.partyChampionCount = 0;
    F0722_SENSOR_EvaluateFloor_Compat(&sensor, &ctx, &result);
    CHECK(result.triggered == 0, "Party plate: 0 champions does NOT trigger");
}

/* ----------------------------------------------------------------
 *  Test F0722: Floor sensor — direction-sensitive party plate
 *  Source: F0276 case C003 with data != 0
 * ---------------------------------------------------------------- */
static void test_floor_direction_sensitive_plate(void) {
    struct DungeonSensor_Compat sensor;
    struct FloorSensorContext_Compat ctx;
    struct SensorTriggerResult_Compat result;

    /* Sensor: type 3, data=2 (expect direction ordinal 2 = direction 1 = east), HOLD effect */
    sensor = make_sensor(3, 2, DM1_EFFECT_HOLD, 0, 0, 0, 0,
                         0, 4, 4, 0);

    memset(&ctx, 0, sizeof(ctx));
    ctx.thingType = DM1_TRIGGER_SOURCE_PARTY;
    ctx.partyChampionCount = 1;
    ctx.isAddition = 1;
    ctx.partyDirection = 1; /* East -> ordinal = 2 */

    F0722_SENSOR_EvaluateFloor_Compat(&sensor, &ctx, &result);
    CHECK(result.triggered == 1, "Dir plate: triggers for matching direction");
    CHECK(result.resolvedEffect == DM1_EFFECT_SET, "Dir plate: HOLD resolved to SET");

    /* Wrong direction */
    ctx.partyDirection = 0; /* North -> ordinal = 1 != data=2 */
    F0722_SENSOR_EvaluateFloor_Compat(&sensor, &ctx, &result);
    /* HOLD + triggerSensor=false -> CLEAR, and still triggers (HOLD always fires) */
    CHECK(result.triggered == 1, "Dir plate: HOLD still fires for wrong direction");
    CHECK(result.resolvedEffect == DM1_EFFECT_CLEAR, "Dir plate: HOLD resolved to CLEAR for wrong dir");
}

/* ----------------------------------------------------------------
 *  Test F0722: Floor sensor — specific object
 *  Source: F0276 case C004 (FLOOR_OBJECT)
 * ---------------------------------------------------------------- */
static void test_floor_specific_object(void) {
    struct DungeonSensor_Compat sensor;
    struct FloorSensorContext_Compat ctx;
    struct SensorTriggerResult_Compat result;

    /* Sensor: type 4, data=8 (water icon type), TOGGLE */
    sensor = make_sensor(4, 8, DM1_EFFECT_TOGGLE, 0, 0, 1, 0,
                         0, 2, 3, 0);

    memset(&ctx, 0, sizeof(ctx));
    ctx.thingType = DM1_TRIGGER_SOURCE_OBJECT;
    ctx.objectType = 8; /* Matching object type */
    ctx.isAddition = 1;
    ctx.squareHasSameTypeObj = 0;

    F0722_SENSOR_EvaluateFloor_Compat(&sensor, &ctx, &result);
    CHECK(result.triggered == 1, "Obj plate: triggers for matching object");

    /* Wrong object type */
    ctx.objectType = 9;
    F0722_SENSOR_EvaluateFloor_Compat(&sensor, &ctx, &result);
    CHECK(result.triggered == 0, "Obj plate: no trigger for wrong object type");

    /* Same type already on square */
    ctx.objectType = 8;
    ctx.squareHasSameTypeObj = 1;
    F0722_SENSOR_EvaluateFloor_Compat(&sensor, &ctx, &result);
    CHECK(result.triggered == 0, "Obj plate: no trigger if same type already on square");
}

/* ----------------------------------------------------------------
 *  Test F0722: Floor sensor — creature only
 *  Source: F0276 case C007 (FLOOR_CREATURE)
 * ---------------------------------------------------------------- */
static void test_floor_creature_only(void) {
    struct DungeonSensor_Compat sensor;
    struct FloorSensorContext_Compat ctx;
    struct SensorTriggerResult_Compat result;

    sensor = make_sensor(7, 0, DM1_EFFECT_TOGGLE, 0, 0, 0, 0,
                         0, 5, 5, 0);

    memset(&ctx, 0, sizeof(ctx));
    ctx.thingType = DM1_TRIGGER_SOURCE_CREATURE;
    ctx.isAddition = 1;
    ctx.squareHasGroup = 0;

    F0722_SENSOR_EvaluateFloor_Compat(&sensor, &ctx, &result);
    CHECK(result.triggered == 1, "Creature plate: triggers for creature");

    /* Party should NOT trigger creature-only sensor */
    ctx.thingType = DM1_TRIGGER_SOURCE_PARTY;
    F0722_SENSOR_EvaluateFloor_Compat(&sensor, &ctx, &result);
    CHECK(result.triggered == 0, "Creature plate: party does NOT trigger");

    /* Already a group on square */
    ctx.thingType = DM1_TRIGGER_SOURCE_CREATURE;
    ctx.squareHasGroup = 1;
    F0722_SENSOR_EvaluateFloor_Compat(&sensor, &ctx, &result);
    CHECK(result.triggered == 0, "Creature plate: no trigger if group already on square");
}

/* ----------------------------------------------------------------
 *  Test F0722: Floor sensor — once-only
 *  Source: F0272 line ~1180: OnceOnly -> SET_TYPE_DISABLED
 * ---------------------------------------------------------------- */
static void test_floor_once_only(void) {
    struct DungeonSensor_Compat sensor;
    struct FloorSensorContext_Compat ctx;
    struct SensorTriggerResult_Compat result;

    sensor = make_sensor(1, 0, DM1_EFFECT_SET, 0, 1, 0, 0,
                         0, 1, 1, 0);

    memset(&ctx, 0, sizeof(ctx));
    ctx.thingType = DM1_TRIGGER_SOURCE_PARTY;
    ctx.isAddition = 1;

    F0722_SENSOR_EvaluateFloor_Compat(&sensor, &ctx, &result);
    CHECK(result.triggered == 1, "Once-only: triggers");
    CHECK(result.sensorDisabled == 1, "Once-only: sensor disabled after trigger");
}

/* ----------------------------------------------------------------
 *  Test F0722: Floor sensor — revert effect
 *  Source: F0276 line ~1668: triggerSensor ^= revertEffect
 * ---------------------------------------------------------------- */
static void test_floor_revert_effect(void) {
    struct DungeonSensor_Compat sensor;
    struct FloorSensorContext_Compat ctx;
    struct SensorTriggerResult_Compat result;

    /* Revert=1: invert trigger. TOGGLE effect means it still needs triggerSensor. */
    sensor = make_sensor(1, 0, DM1_EFFECT_TOGGLE, 1, 0, 0, 0,
                         0, 2, 2, 0);

    memset(&ctx, 0, sizeof(ctx));
    ctx.thingType = DM1_TRIGGER_SOURCE_PARTY;
    ctx.isAddition = 1; /* triggerSensor starts as 1 */

    /* triggerSensor ^= revertEffect(1) -> triggerSensor=0 -> no trigger for non-HOLD */
    F0722_SENSOR_EvaluateFloor_Compat(&sensor, &ctx, &result);
    CHECK(result.triggered == 0, "Revert: addition with revert=1 does NOT trigger TOGGLE");

    /* Removal: triggerSensor starts as 0, XOR with 1 -> 1 -> triggers */
    ctx.isAddition = 0;
    F0722_SENSOR_EvaluateFloor_Compat(&sensor, &ctx, &result);
    CHECK(result.triggered == 1, "Revert: removal with revert=1 DOES trigger TOGGLE");
}

/* ----------------------------------------------------------------
 *  Test F0722: Floor sensor — local effect (rotation)
 *  Source: F0272 line ~1190-1196: localEffect -> TriggerLocalEffect
 * ---------------------------------------------------------------- */
static void test_floor_local_effect(void) {
    struct DungeonSensor_Compat sensor;
    struct FloorSensorContext_Compat ctx;
    struct SensorTriggerResult_Compat result;

    sensor = make_sensor(1, 0, DM1_EFFECT_SET, 0, 0, 0, 0,
                         1, 0, 0, 0); /* localEffect=1 */
    sensor.localMultiple = DM1_EFFECT_TOGGLE;

    memset(&ctx, 0, sizeof(ctx));
    ctx.thingType = DM1_TRIGGER_SOURCE_PARTY;
    ctx.isAddition = 1;

    F0722_SENSOR_EvaluateFloor_Compat(&sensor, &ctx, &result);
    CHECK(result.triggered == 1, "Local: triggers");
    CHECK(result.isLocal == 1, "Local: isLocal=1");
    CHECK(result.effectKind == SENSOR_EFFECT_ROTATION, "Local: rotation effect");
}

/* ----------------------------------------------------------------
 *  Test F0722: Floor sensor -- party possession
 *  Source: MOVESENS.C F0276 C008 at 1710-1714 calls
 *  F0274_SENSOR_IsObjectInPartyPossession; F0274 at 1272-1306 scans
 *  living champion slots, chest contents, then leader hand.
 * ---------------------------------------------------------------- */
static void test_floor_party_possession(void) {
    struct DungeonSensor_Compat sensor;
    struct FloorSensorContext_Compat ctx;
    struct SensorTriggerResult_Compat result;

    sensor = make_sensor(DM1_SENSOR_FLOOR_PARTY_POSSESSION, 8,
                         DM1_EFFECT_TOGGLE, 0, 0, 0, 0,
                         0, 4, 6, 0);

    memset(&ctx, 0, sizeof(ctx));
    ctx.thingType = DM1_TRIGGER_SOURCE_PARTY;
    ctx.isAddition = 1;
    ctx.partyHasObjectType = 1;

    F0722_SENSOR_EvaluateFloor_Compat(&sensor, &ctx, &result);
    CHECK(result.triggered == 1, "Party possession: present object triggers");
    CHECK(result.resolvedEffect == DM1_EFFECT_TOGGLE, "Party possession: keeps TOGGLE effect");

    ctx.partyHasObjectType = 0;
    memset(&result, 0, sizeof(result));
    F0722_SENSOR_EvaluateFloor_Compat(&sensor, &ctx, &result);
    CHECK(result.triggered == 0, "Party possession: absent object does not trigger TOGGLE");

    sensor.effect = DM1_EFFECT_HOLD;
    memset(&result, 0, sizeof(result));
    F0722_SENSOR_EvaluateFloor_Compat(&sensor, &ctx, &result);
    CHECK(result.triggered == 1, "Party possession: HOLD fires with absent object");
    CHECK(result.resolvedEffect == DM1_EFFECT_CLEAR, "Party possession: absent object resolves HOLD to CLEAR");
}

/* ----------------------------------------------------------------
 *  Test F0274: Party possession scan — champion slot types
 *  Source: MOVESENS.C F0274 lines 1234-1306.
 *
 *  The C008 sensor type ("DM1_SENSOR_FLOOR_PARTY_POSSESSION") is the
 *  DM1 "carry-an-item-and-step-on-the-plate" pressure plate.  The
 *  trigger condition is computed by F0274_SENSOR_IsObjectInPartyPossession,
 *  which walks every living champion's inventory slots and scans
 *  the immediate contents of any closed chest.  These tests verify the scan detects a
 *  matching icon type in each slot category.
 *
 *  Each test builds a 4-champion party context, places the matching
 *  icon in exactly one slot, and confirms the scan returns 1 for that
 *  slot and 0 for the same icon type in an empty party.
 * ---------------------------------------------------------------- */

static void init_empty_possession(struct PartyPossessionContext_Compat* ctx,
                                  const struct DungeonThings_Compat* things,
                                  unsigned short leaderHand) {
    int c, s;
    memset(ctx, 0, sizeof(*ctx));
    ctx->championCount = 4;
    for (c = 0; c < 4; ++c) {
        ctx->championAlive[c] = 1;
        for (s = 0; s < DM1_SENSOR_POSSESSION_SLOT_LAST; ++s) {
            ctx->championSlots[c][s] = THING_NONE;
        }
    }
    ctx->things = things;
    ctx->leaderHandThing = leaderHand;
}

/* DUNGEON.C G0237: row31 weapon subtype8 is Dagger/type32;
 * row133 junk subtype6 is Copper Coin/type125; row1 container subtype0
 * is Chest/type144. Raw C05/C10 records are four bytes, C09 eight bytes. */
static void possession_write_word(unsigned char* raw, unsigned short value) {
    raw[0] = (unsigned char)value;
    raw[1] = (unsigned char)(value >> 8);
}

static void test_f0274_possession_scan_inventory_slot(void) {
    struct PartyPossessionContext_Compat ctx;
    struct DungeonThings_Compat things;
    unsigned short dagger = make_thing(THING_TYPE_WEAPON, 0, 0);
    unsigned short falchion = make_thing(THING_TYPE_WEAPON, 1, 0);
    struct DungeonWeapon_Compat weapons[2];
    unsigned char rawWeapons[8] = {0};

    memset(weapons, 0, sizeof(weapons));
    weapons[0].type = rawWeapons[2] = 8; /* G0237[23+8].Type == 32 */
    weapons[1].type = rawWeapons[6] = 9; /* G0237[23+9].Type == 33 */
    weapons[0].next = weapons[1].next = THING_ENDOFLIST;
    possession_write_word(rawWeapons, THING_ENDOFLIST);
    possession_write_word(rawWeapons + 4, THING_ENDOFLIST);
    memset(&things, 0, sizeof(things));
    things.weapons = weapons;
    things.weaponCount = things.thingCounts[THING_TYPE_WEAPON] = 2;
    things.rawThingData[THING_TYPE_WEAPON] = rawWeapons;
    things.loaded = 1;

    init_empty_possession(&ctx, &things, THING_NONE);
    ctx.championSlots[0][CHAMPION_SLOT_POUCH_1] = dagger;
    CHECK(F0274_SENSOR_IsObjectInPartyPossession_Compat(32, &ctx) == 1,
          "F0274: source dagger type in pouch-1 is detected");
    CHECK(F0274_SENSOR_IsObjectInPartyPossession_Compat(8, &ctx) == 0,
          "F0274: weapon subtype is not its F0032 object type");
    CHECK(F0274_SENSOR_IsObjectInPartyPossession_Compat(33, &ctx) == 0,
          "F0274: unowned source falchion does not match");

    init_empty_possession(&ctx, &things, THING_NONE);
    ctx.championSlots[0][CHAMPION_SLOT_HEAD] = dagger;
    CHECK(F0274_SENSOR_IsObjectInPartyPossession_Compat(32, &ctx) == 1,
          "F0274: source object in an equipped slot is detected");
    init_empty_possession(&ctx, &things, THING_NONE);
    ctx.championSlots[0][17] = dagger;
    CHECK(F0274_SENSOR_IsObjectInPartyPossession_Compat(32, &ctx) == 1,
          "F0274: source object deep in backpack is detected");

    /* F0274 inspects each slot's own Thing, not the Next link left in its
     * canonical record. Only a chest's Slot chain is traversed. */
    weapons[0].next = falchion;
    possession_write_word(rawWeapons, falchion);
    CHECK(F0274_SENSOR_IsObjectInPartyPossession_Compat(33, &ctx) == 0,
          "F0274: top-level inventory Next does not confer possession");
    weapons[0].next = THING_ENDOFLIST;
    possession_write_word(rawWeapons, THING_ENDOFLIST);

    init_empty_possession(&ctx, &things, THING_NONE);
    ctx.championSlots[0][CHAMPION_SLOT_POUCH_1] = dagger;
    ctx.championAlive[0] = 0;
    CHECK(F0274_SENSOR_IsObjectInPartyPossession_Compat(32, &ctx) == 0,
          "F0274: dead champion's slots are skipped");
    init_empty_possession(&ctx, &things, dagger);
    ctx.championAlive[0] = 0;
    CHECK(F0274_SENSOR_IsObjectInPartyPossession_Compat(32, &ctx) == 1,
          "F0274: separate G4055 hand is scanned after living champion slots");

    /* All slots below C30_SLOT_CHEST_1 are ordinary inventory, including
     * slot20. None substitutes for the separate G4055 leader hand. */
    init_empty_possession(&ctx, &things, falchion);
    ctx.championSlots[0][20] = dagger;
    CHECK(F0274_SENSOR_IsObjectInPartyPossession_Compat(32, &ctx) == 1,
          "F0274: ordinary inventory slot20 is scanned");
    CHECK(F0274_SENSOR_IsObjectInPartyPossession_Compat(33, &ctx) == 1,
          "F0274: occupied slot20 does not suppress separate G4055 hand");
    weapons[1].next = dagger;
    possession_write_word(rawWeapons + 4, dagger);
    ctx.championSlots[0][20] = THING_NONE;
    CHECK(F0274_SENSOR_IsObjectInPartyPossession_Compat(32, &ctx) == 0,
          "F0274: top-level G4055 Next does not confer possession");

    init_empty_possession(&ctx, &things, dagger);
    things.rawThingData[THING_TYPE_WEAPON] = NULL;
    CHECK(F0274_SENSOR_IsObjectInPartyPossession_Compat(32, &ctx) == 0,
          "F0274: missing raw object record fails closed without decoded fallback");
    things.rawThingData[THING_TYPE_WEAPON] = rawWeapons;

    CHECK(F0274_SENSOR_IsObjectInPartyPossession_Compat(-1, &ctx) == 0,
          "F0274: invalid negative object type returns 0");
    CHECK(F0274_SENSOR_IsObjectInPartyPossession_Compat(32, NULL) == 0,
          "F0274: null ctx returns 0");
}

static void test_f0274_possession_scan_closed_chest(void) {
    struct PartyPossessionContext_Compat ctx;
    struct DungeonThings_Compat things;
    unsigned short chest = make_thing(THING_TYPE_CONTAINER, 0, 0);
    unsigned short innerChest = make_thing(THING_TYPE_CONTAINER, 1, 0);
    unsigned short copper = make_thing(THING_TYPE_JUNK, 0, 0);
    unsigned short silver = make_thing(THING_TYPE_JUNK, 1, 0);
    struct DungeonContainer_Compat containers[2];
    struct DungeonJunk_Compat junks[2];
    unsigned char rawContainers[16] = {0}, rawJunks[8] = {0};

    memset(containers, 0, sizeof(containers));
    containers[0].slot = copper;
    containers[1].slot = copper;
    containers[0].next = containers[1].next = THING_ENDOFLIST;
    possession_write_word(rawContainers, THING_ENDOFLIST);
    possession_write_word(rawContainers + 2, copper);
    possession_write_word(rawContainers + 8, THING_ENDOFLIST);
    possession_write_word(rawContainers + 10, copper);
    memset(junks, 0, sizeof(junks));
    junks[0].type = rawJunks[2] = 6; /* G0237[127+6].Type == 125 */
    junks[1].type = rawJunks[6] = 7; /* G0237[127+7].Type == 126 */
    junks[0].next = silver;
    junks[1].next = THING_ENDOFLIST;
    possession_write_word(rawJunks, silver);
    possession_write_word(rawJunks + 4, THING_ENDOFLIST);
    memset(&things, 0, sizeof(things));
    things.containers = containers;
    things.containerCount = things.thingCounts[THING_TYPE_CONTAINER] = 2;
    things.rawThingData[THING_TYPE_CONTAINER] = rawContainers;
    things.junks = junks;
    things.junkCount = things.thingCounts[THING_TYPE_JUNK] = 2;
    things.rawThingData[THING_TYPE_JUNK] = rawJunks;
    things.loaded = 1;

    init_empty_possession(&ctx, &things, THING_NONE);
    ctx.championSlots[0][CHAMPION_SLOT_BACKPACK_1] = chest;
    CHECK(F0274_SENSOR_IsObjectInPartyPossession_Compat(144, &ctx) == 1,
          "F0274: owned chest itself matches source F0032 type144");
    CHECK(F0274_SENSOR_IsObjectInPartyPossession_Compat(125, &ctx) == 1,
          "F0274: source copper coin in chest is detected");
    CHECK(F0274_SENSOR_IsObjectInPartyPossession_Compat(126, &ctx) == 1,
          "F0274: one-level chest scans the complete contents Next chain");
    CHECK(F0274_SENSOR_IsObjectInPartyPossession_Compat(127, &ctx) == 0,
          "F0274: absent gold coin does not match chest contents");

    /* F0274:1280-1288 checks each immediate content's F0032 type;
     * it does not recurse into a chest found inside that chain. */
    containers[0].slot = innerChest;
    possession_write_word(rawContainers + 2, innerChest);
    CHECK(F0274_SENSOR_IsObjectInPartyPossession_Compat(125, &ctx) == 0,
          "F0274: nested chest contents are not recursively possessed");
    init_empty_possession(&ctx, &things, chest);
    CHECK(F0274_SENSOR_IsObjectInPartyPossession_Compat(125, &ctx) == 0,
          "F0274: G4055 chest also scans only one contents level");
    containers[0].slot = copper;
    possession_write_word(rawContainers + 2, copper);
    CHECK(F0274_SENSOR_IsObjectInPartyPossession_Compat(125, &ctx) == 1,
          "F0274: separate G4055 chest scans its immediate contents");
}

static void test_f0274_possession_scan_mixed_categories(void) {
    struct PartyPossessionContext_Compat ctx;
    struct DungeonThings_Compat things;
    struct DungeonArmour_Compat armours[1];
    struct DungeonPotion_Compat potions[1];
    struct DungeonScroll_Compat scrolls[1];
    unsigned char rawArmour[4] = {0xfe, 0xff, 0, 0};
    unsigned char rawPotion[4] = {0xfe, 0xff, 75, 12};
    unsigned char rawScroll[4] = {0xfe, 0xff, 7, 0};
    unsigned short cape = make_thing(THING_TYPE_ARMOUR, 0, 0);
    unsigned short flask = make_thing(THING_TYPE_POTION, 0, 0);
    unsigned short paper = make_thing(THING_TYPE_SCROLL, 0, 0);

    memset(armours, 0, sizeof(armours));
    armours[0].type = 0; /* DUNGEON.C:150 G0237[69].Type == 80, Cape */
    armours[0].next = THING_ENDOFLIST;
    memset(potions, 0, sizeof(potions));
    potions[0].type = 12; /* G0237[2+12].Type == 160, Ya Potion */
    potions[0].power = 75;
    potions[0].next = THING_ENDOFLIST;
    memset(scrolls, 0, sizeof(scrolls));
    scrolls[0].textStringThingIndex = 7; /* F0032 always uses G0237[0].Type30 */
    scrolls[0].next = THING_ENDOFLIST;
    memset(&things, 0, sizeof(things));
    things.armours = armours;
    things.armourCount = things.thingCounts[THING_TYPE_ARMOUR] = 1;
    things.rawThingData[THING_TYPE_ARMOUR] = rawArmour;
    things.potions = potions;
    things.potionCount = things.thingCounts[THING_TYPE_POTION] = 1;
    things.rawThingData[THING_TYPE_POTION] = rawPotion;
    things.scrolls = scrolls;
    things.scrollCount = things.thingCounts[THING_TYPE_SCROLL] = 1;
    things.rawThingData[THING_TYPE_SCROLL] = rawScroll;
    things.loaded = 1;

    init_empty_possession(&ctx, &things, THING_NONE);
    ctx.championSlots[0][CHAMPION_SLOT_TORSO] = cape;
    ctx.championSlots[1][CHAMPION_SLOT_POUCH_2] = flask;
    ctx.championSlots[2][CHAMPION_SLOT_BACKPACK_3] = paper;
    CHECK(F0274_SENSOR_IsObjectInPartyPossession_Compat(80, &ctx) == 1,
          "F0274: source armour F0032 type detected");
    CHECK(F0274_SENSOR_IsObjectInPartyPossession_Compat(160, &ctx) == 1,
          "F0274: source potion F0032 type detected");
    CHECK(F0274_SENSOR_IsObjectInPartyPossession_Compat(30, &ctx) == 1,
          "F0274: scroll is type30 independent of text index");
    CHECK(F0274_SENSOR_IsObjectInPartyPossession_Compat(7, &ctx) == 0,
          "F0274: scroll text index is not its object type");
    CHECK(F0274_SENSOR_IsObjectInPartyPossession_Compat(99, &ctx) == 0,
          "F0274: missing source type returns 0 across mixed categories");
}

static void test_pressure_plate_actuator_dispatch_per_square_type(void) {
    struct DungeonSensor_Compat sensor;
    struct SensorTriggerResult_Compat result;
    struct SensorActuatorDispatch_Compat dispatch;

    sensor = make_sensor(DM1_SENSOR_FLOOR_PARTY_POSSESSION, 18,
                         DM1_EFFECT_TOGGLE, 0, 0, 1, 7,
                         0, 3, 4, 2);
    memset(&result, 0, sizeof(result));
    result.triggered = 1;
    result.resolvedEffect = DM1_EFFECT_TOGGLE;

    F0732_SENSOR_ResolvePressurePlateActuatorDispatch_Compat(
        &sensor, &result, DM1_SQUARE_DOOR, &dispatch);
    CHECK(dispatch.valid == 1, "Dispatch: door target is valid");
    CHECK(dispatch.targetEventType == DM1_EVENT_DOOR,
          "Dispatch: door target maps to EVENT_DOOR");
    CHECK(dispatch.action == DM1_ACTUATOR_ACTION_TOGGLE,
          "Dispatch: TOGGLE resolves to TOGGLE action on door");
    CHECK((dispatch.actuatorKindMask & DM1_ACTUATOR_KIND_DOOR) != 0,
          "Dispatch: door target sets door bit in actuator mask");

    F0732_SENSOR_ResolvePressurePlateActuatorDispatch_Compat(
        &sensor, &result, DM1_SQUARE_PIT, &dispatch);
    CHECK(dispatch.targetEventType == DM1_EVENT_PIT,
          "Dispatch: pit target maps to EVENT_PIT");
    CHECK((dispatch.actuatorKindMask & DM1_ACTUATOR_KIND_PIT) != 0,
          "Dispatch: pit target sets pit bit in actuator mask");

    F0732_SENSOR_ResolvePressurePlateActuatorDispatch_Compat(
        &sensor, &result, DM1_SQUARE_FAKEWALL, &dispatch);
    CHECK(dispatch.targetEventType == DM1_EVENT_FAKEWALL,
          "Dispatch: fakewall target maps to EVENT_FAKEWALL");
    CHECK((dispatch.actuatorKindMask & DM1_ACTUATOR_KIND_FAKEWALL) != 0,
          "Dispatch: fakewall target sets fakewall bit in actuator mask");

    F0732_SENSOR_ResolvePressurePlateActuatorDispatch_Compat(
        &sensor, &result, DM1_SQUARE_WALL, &dispatch);
    CHECK(dispatch.targetEventType == DM1_EVENT_WALL,
          "Dispatch: wall target maps to EVENT_WALL");
    CHECK((dispatch.actuatorKindMask & DM1_ACTUATOR_KIND_WALL) != 0,
          "Dispatch: wall target sets wall bit in actuator mask");

    F0732_SENSOR_ResolvePressurePlateActuatorDispatch_Compat(
        &sensor, &result, DM1_SQUARE_TELEPORTER, &dispatch);
    CHECK(dispatch.targetEventType == DM1_EVENT_TELEPORTER,
          "Dispatch: teleporter target maps to EVENT_TELEPORTER");
    CHECK((dispatch.actuatorKindMask & DM1_ACTUATOR_KIND_TELEPORTER) != 0,
          "Dispatch: teleporter target sets teleporter bit in actuator mask");

    /* SET effect -> OPEN action; CLEAR effect -> CLOSE action. */
    result.resolvedEffect = DM1_EFFECT_SET;
    F0732_SENSOR_ResolvePressurePlateActuatorDispatch_Compat(
        &sensor, &result, DM1_SQUARE_DOOR, &dispatch);
    CHECK(dispatch.action == DM1_ACTUATOR_ACTION_OPEN,
          "Dispatch: SET effect maps to OPEN action");

    result.resolvedEffect = DM1_EFFECT_CLEAR;
    F0732_SENSOR_ResolvePressurePlateActuatorDispatch_Compat(
        &sensor, &result, DM1_SQUARE_DOOR, &dispatch);
    CHECK(dispatch.action == DM1_ACTUATOR_ACTION_CLOSE,
          "Dispatch: CLEAR effect maps to CLOSE action");

    /* Untriggered result -> invalid dispatch. */
    result.triggered = 0;
    F0732_SENSOR_ResolvePressurePlateActuatorDispatch_Compat(
        &sensor, &result, DM1_SQUARE_DOOR, &dispatch);
    CHECK(dispatch.valid == 0,
          "Dispatch: untriggered result is invalid");
}

/* ----------------------------------------------------------------
 *  Test F0722: Floor sensor -- party on stairs
 *  Source: MOVESENS.C F0276 case C005 at lines 1695-1702.
 * ---------------------------------------------------------------- */
static void test_floor_party_on_stairs(void) {
    struct DungeonSensor_Compat sensor;
    struct FloorSensorContext_Compat ctx;
    struct SensorTriggerResult_Compat result;

    sensor = make_sensor(DM1_SENSOR_FLOOR_PARTY_ON_STAIRS, 0,
                         DM1_EFFECT_TOGGLE, 0, 0, 0, 0,
                         0, 9, 10, 1);

    memset(&ctx, 0, sizeof(ctx));
    ctx.thingType = DM1_TRIGGER_SOURCE_PARTY;
    ctx.isAddition = 1;
    ctx.squareType = DM1_SQUARE_STAIRS;

    F0722_SENSOR_EvaluateFloor_Compat(&sensor, &ctx, &result);
    CHECK(result.triggered == 1, "Party-on-stairs: party triggers on stairs square");
    CHECK(result.resolvedEffect == DM1_EFFECT_TOGGLE, "Party-on-stairs: keeps TOGGLE effect");
    CHECK(result.targetMapX == 9, "Party-on-stairs: target X preserved");
    CHECK(result.targetMapY == 10, "Party-on-stairs: target Y preserved");

    ctx.squareType = DM1_SQUARE_CORRIDOR;
    memset(&result, 0, sizeof(result));
    F0722_SENSOR_EvaluateFloor_Compat(&sensor, &ctx, &result);
    CHECK(result.triggered == 0, "Party-on-stairs: party on corridor does not trigger");

    ctx.squareType = DM1_SQUARE_STAIRS;
    ctx.thingType = DM1_TRIGGER_SOURCE_CREATURE;
    memset(&result, 0, sizeof(result));
    F0722_SENSOR_EvaluateFloor_Compat(&sensor, &ctx, &result);
    CHECK(result.triggered == 0, "Party-on-stairs: creature on stairs does not trigger");
}

/* ----------------------------------------------------------------
 *  Test F0718: Runtime floor C005 gate -- party on stairs only
 *  Source: MOVESENS.C F0276 case C005 at lines 1695-1702.
 * ---------------------------------------------------------------- */
static void test_floor_party_on_stairs_runtime_gate(void) {
    struct DungeonDatState_Compat dungeon;
    struct DungeonMapDesc_Compat map;
    struct DungeonMapTiles_Compat tiles;
    struct DungeonThings_Compat things;
    unsigned char squares[4];
    unsigned short squareFirstThings[4];
    struct DungeonSensor_Compat sensors[1];
    struct SensorEffectList_Compat effects;
    int i;

    memset(&dungeon, 0, sizeof(dungeon));
    memset(&map, 0, sizeof(map));
    memset(&tiles, 0, sizeof(tiles));
    memset(&things, 0, sizeof(things));
    memset(sensors, 0, sizeof(sensors));
    for (i = 0; i < 4; ++i) {
        squares[i] = (unsigned char)(DUNGEON_ELEMENT_CORRIDOR << 5);
        squareFirstThings[i] = THING_ENDOFLIST;
    }

    map.width = 2;
    map.height = 2;
    tiles.squareData = squares;
    tiles.squareCount = 4;
    dungeon.header.mapCount = 1;
    dungeon.maps = &map;
    dungeon.tiles = &tiles;
    dungeon.loaded = 1;
    dungeon.tilesLoaded = 1;

    squares[2] = (unsigned char)((DUNGEON_ELEMENT_CORRIDOR << 5) | DUNGEON_SQUARE_MASK_THING_LIST);
    squareFirstThings[0] = make_thing(THING_TYPE_SENSOR, 0, 0);
    sensors[0].sensorType = DM1_SENSOR_FLOOR_PARTY_ON_STAIRS;
    sensors[0].targetMapX = 1;
    sensors[0].targetMapY = 1;
    sensors[0].targetCell = 2;
    sensors[0].next = THING_ENDOFLIST;
    things.squareFirstThings = squareFirstThings;
    things.squareFirstThingCount = 4;
    things.sensors = sensors;
    things.sensorCount = 1;
    things.loaded = 1;

    F0718_SENSOR_ProcessPartyEnterLeave_Compat(&dungeon, &things, 0, 1, 0,
                                               SENSOR_EVENT_WALK_ON, &effects);
    CHECK(effects.count == 0, "Runtime C005: corridor square is skipped");

    squares[2] = (unsigned char)((DUNGEON_ELEMENT_STAIRS << 5) | DUNGEON_SQUARE_MASK_THING_LIST);
    F0718_SENSOR_ProcessPartyEnterLeave_Compat(&dungeon, &things, 0, 1, 0,
                                               SENSOR_EVENT_WALK_ON, &effects);
    CHECK(effects.count == 1, "Runtime C005: stairs square triggers");
    CHECK(effects.effects[0].kind == SENSOR_EFFECT_TOGGLE_REMOTE,
          "Runtime C005: stairs effect is remote toggle");
    CHECK(effects.effects[0].sensorType == DM1_SENSOR_FLOOR_PARTY_ON_STAIRS,
          "Runtime C005: effect carries sensor type");

    /* ReDMCSB MOVESENS.C carries the common-word effect through F0272.
     * HOLD resolves to SET on an addition; it is not a host TOGGLE default. */
    sensors[0].effect = DM1_EFFECT_SET;
    F0718_SENSOR_ProcessPartyEnterLeave_Compat(&dungeon, &things, 0, 1, 0,
                                               SENSOR_EVENT_WALK_ON, &effects);
    CHECK(effects.effects[0].textIndex == DM1_EFFECT_SET,
          "Runtime C005: SET comes from sensor record");
    sensors[0].effect = DM1_EFFECT_CLEAR;
    F0718_SENSOR_ProcessPartyEnterLeave_Compat(&dungeon, &things, 0, 1, 0,
                                               SENSOR_EVENT_WALK_ON, &effects);
    CHECK(effects.effects[0].textIndex == DM1_EFFECT_CLEAR,
          "Runtime C005: CLEAR comes from sensor record");
    sensors[0].effect = DM1_EFFECT_TOGGLE;
    F0718_SENSOR_ProcessPartyEnterLeave_Compat(&dungeon, &things, 0, 1, 0,
                                               SENSOR_EVENT_WALK_ON, &effects);
    CHECK(effects.effects[0].textIndex == DM1_EFFECT_TOGGLE,
          "Runtime C005: TOGGLE comes from sensor record");
    sensors[0].effect = DM1_EFFECT_HOLD;
    F0718_SENSOR_ProcessPartyEnterLeave_Compat(&dungeon, &things, 0, 1, 0,
                                               SENSOR_EVENT_WALK_ON, &effects);
    CHECK(effects.effects[0].textIndex == DM1_EFFECT_SET,
          "Runtime C005: HOLD resolves to SET on walk-on");
}

/* ----------------------------------------------------------------
 * Test F0718: Runtime floor C007 gate -- creature-only sensors ignore party.
 * Source: MOVESENS.C F0276 C007 at lines 1703-1705.
 * ---------------------------------------------------------------- */
static void test_floor_creature_sensor_skips_party_runtime(void) {
    struct DungeonDatState_Compat dungeon;
    struct DungeonMapDesc_Compat map;
    struct DungeonMapTiles_Compat tiles;
    struct DungeonThings_Compat things;
    unsigned char squares[4];
    unsigned short squareFirstThings[4];
    struct DungeonSensor_Compat sensors[1];
    struct SensorEffectList_Compat effects;
    int i;

    memset(&dungeon, 0, sizeof(dungeon));
    memset(&map, 0, sizeof(map));
    memset(&tiles, 0, sizeof(tiles));
    memset(&things, 0, sizeof(things));
    memset(sensors, 0, sizeof(sensors));
    for (i = 0; i < 4; ++i) {
        squares[i] = (unsigned char)(DUNGEON_ELEMENT_CORRIDOR << 5);
        squareFirstThings[i] = THING_ENDOFLIST;
    }

    map.width = 2;
    map.height = 2;
    tiles.squareData = squares;
    tiles.squareCount = 4;
    dungeon.header.mapCount = 1;
    dungeon.maps = &map;
    dungeon.tiles = &tiles;
    dungeon.loaded = 1;
    dungeon.tilesLoaded = 1;

    squares[2] = (unsigned char)((DUNGEON_ELEMENT_CORRIDOR << 5) |
                                  DUNGEON_SQUARE_MASK_THING_LIST);
    squareFirstThings[0] = make_thing(THING_TYPE_SENSOR, 0, 0);
    sensors[0] = make_sensor(DM1_SENSOR_FLOOR_CREATURE, 0,
                             DM1_EFFECT_TOGGLE, 0, 0, 0, 0,
                             0, 1, 1, 0);
    sensors[0].next = THING_ENDOFLIST;
    things.squareFirstThings = squareFirstThings;
    things.squareFirstThingCount = 4;
    things.sensors = sensors;
    things.sensorCount = 1;
    things.loaded = 1;

    CHECK(F0718_SENSOR_ProcessPartyEnterLeave_Compat(
              &dungeon, &things, 0, 1, 0, SENSOR_EVENT_WALK_ON,
              &effects) == 1,
          "Runtime C007: party walk-on is processed");
    CHECK(effects.count == 0,
          "Runtime C007: creature-only sensor ignores party walk-on");
}

/* F0276 C008 uses F0274 party possession, including G4055's separate hand. */
static void test_floor_party_possession_runtime_uses_party_context(void) {
    struct DungeonDatState_Compat dungeon;
    struct DungeonMapDesc_Compat maps[2];
    struct DungeonMapTiles_Compat tiles[2];
    struct DungeonThings_Compat things;
    struct PartyState_Compat party;
    struct DungeonWeapon_Compat weapons[1];
    unsigned char rawWeapon[4] = {0xfe, 0xff, 8, 0};
    unsigned char squares[4];
    unsigned char emptyMapSquares[4];
    unsigned short squareFirstThings[4];
    struct DungeonSensor_Compat sensors[1];
    struct SensorEffectList_Compat effects;
    unsigned short carried = make_thing(THING_TYPE_WEAPON, 0, 0);
    int i;

    memset(&dungeon, 0, sizeof(dungeon));
    memset(maps, 0, sizeof(maps));
    memset(tiles, 0, sizeof(tiles));
    memset(&things, 0, sizeof(things));
    memset(&party, 0, sizeof(party));
    memset(weapons, 0, sizeof(weapons));
    memset(sensors, 0, sizeof(sensors));
    for (i = 0; i < 4; ++i) {
        squares[i] = (unsigned char)(DUNGEON_ELEMENT_CORRIDOR << 5);
        emptyMapSquares[i] = (unsigned char)(DUNGEON_ELEMENT_CORRIDOR << 5);
        squareFirstThings[i] = THING_ENDOFLIST;
    }
    maps[0].width = maps[1].width = 2;
    maps[0].height = maps[1].height = 2;
    tiles[0].squareData = emptyMapSquares;
    tiles[1].squareData = squares;
    tiles[0].squareCount = tiles[1].squareCount = 4;
    dungeon.header.mapCount = 2;
    dungeon.maps = maps;
    dungeon.tiles = tiles;
    dungeon.loaded = 1;
    dungeon.tilesLoaded = 1;
    squares[2] = (unsigned char)((DUNGEON_ELEMENT_CORRIDOR << 5) |
                                  DUNGEON_SQUARE_MASK_THING_LIST);
    squareFirstThings[0] = make_thing(THING_TYPE_SENSOR, 0, 0);
    sensors[0] = make_sensor(DM1_SENSOR_FLOOR_PARTY_POSSESSION, 32,
                             DM1_EFFECT_TOGGLE, 0, 1, 1, 2,
                             0, 1, 1, 2);
    sensors[0].next = THING_ENDOFLIST;
    things.squareFirstThings = squareFirstThings;
    things.squareFirstThingCount = 4;
    things.sensors = sensors;
    things.sensorCount = 1;
    things.weapons = weapons;
    things.weaponCount = things.thingCounts[THING_TYPE_WEAPON] = 1;
    things.rawThingData[THING_TYPE_WEAPON] = rawWeapon;
    things.loaded = 1;
    party.mapIndex = 1;
    party.mapX = 1;
    party.mapY = 0;
    party.championCount = 1;
    party.champions[0].present = 1;
    party.champions[0].hp.current = 10;
    for (i = 0; i < CHAMPION_SLOT_COUNT; ++i) {
        party.champions[0].inventory[i] = THING_NONE;
    }
    weapons[0].type = 8; /* DUNGEON.C G0237[31].Type == 32, Dagger */
    weapons[0].next = THING_ENDOFLIST;

    CHECK(F0718_SENSOR_ProcessPartyEnterLeave_Compat(
              &dungeon, &things, 1, 1, 0, SENSOR_EVENT_WALK_ON,
              &effects) == 1 && effects.count == 0,
          "Runtime C008: context-free wrapper fails closed");
    CHECK(F0719_SENSOR_ProcessPartyEnterLeaveWithParty_Compat(
              &dungeon, &things, 1, 1, 0, SENSOR_EVENT_WALK_ON,
              0, &party, THING_NONE, &effects) == 1 && effects.count == 0,
          "Runtime C008: missing icon does not trigger TOGGLE");

    party.champions[0].inventory[CHAMPION_SLOT_BACKPACK_1] = carried;
    CHECK(F0719_SENSOR_ProcessPartyEnterLeaveWithParty_Compat(
              &dungeon, &things, 1, 1, 0, SENSOR_EVENT_WALK_ON,
              0, &party, THING_NONE, &effects) == 1 && effects.count == 1,
          "Runtime C008: carried icon triggers remote effect");
    CHECK(effects.effects[0].textIndex == DM1_EFFECT_TOGGLE &&
              effects.effects[0].destMapX == 1 &&
              effects.effects[0].destMapY == 1,
          "Runtime C008: carried icon preserves sensor effect and target");
    /* F0276:1782-1789 sound belongs to the triggering square, whereas
     * F0272/F0268 target the remote square on that same source map. */
    CHECK(effects.effects[0].destMapIndex == 1 &&
              effects.effects[0].destCell == 2 &&
              effects.effects[0].delayTicks == 2 &&
              effects.effects[0].sourceSensorIndex == 0 &&
              effects.effects[0].sourceOnceOnly == 1 &&
              effects.effects[0].sourceAudible == 1 &&
              effects.effects[0].sourceAudibleRequested == 0 &&
              effects.effects[0].sourceMapIndex == 1 &&
              effects.effects[0].sourceMapX == 1 &&
              effects.effects[0].sourceMapY == 0,
          "Runtime C008: remote map, OnceOnly owner and pending source sound position survive evaluation");

    party.champions[0].inventory[CHAMPION_SLOT_BACKPACK_1] = THING_NONE;
    sensors[0].effect = DM1_EFFECT_HOLD;
    CHECK(F0719_SENSOR_ProcessPartyEnterLeaveWithParty_Compat(
              &dungeon, &things, 1, 1, 0, SENSOR_EVENT_WALK_ON,
              0, &party, THING_NONE, &effects) == 1 && effects.count == 1 &&
              effects.effects[0].textIndex == DM1_EFFECT_CLEAR,
          "Runtime C008: HOLD clears when icon is absent");
    CHECK(F0719_SENSOR_ProcessPartyEnterLeaveWithParty_Compat(
              &dungeon, &things, 1, 1, 0, SENSOR_EVENT_WALK_ON,
              0, &party, carried, &effects) == 1 && effects.count == 1 &&
              effects.effects[0].textIndex == DM1_EFFECT_SET,
          "Runtime C008: G4055 leader-hand icon resolves HOLD as SET");

    /* F0276 C008 deliberately ignores both AddThing and PartySquare. In
     * particular, removal is not automatically CLEAR when possession holds. */
    CHECK(F0719_SENSOR_ProcessPartyEnterLeaveWithParty_Compat(
              &dungeon, &things, 1, 1, 0, SENSOR_EVENT_WALK_OFF,
              1, &party, carried, &effects) == 1 && effects.count == 1 &&
              effects.effects[0].textIndex == DM1_EFFECT_SET,
          "Runtime C008: turn/walk-off HOLD remains SET with the mouse-hand object");
    CHECK(F0719_SENSOR_ProcessPartyEnterLeaveWithParty_Compat(
              &dungeon, &things, 1, 1, 0, SENSOR_EVENT_WALK_OFF,
              1, &party, THING_NONE, &effects) == 1 && effects.count == 1 &&
              effects.effects[0].textIndex == DM1_EFFECT_CLEAR,
          "Runtime C008: turn/walk-off HOLD becomes CLEAR only when possession is absent");
    sensors[0].revertEffect = 1;
    CHECK(F0719_SENSOR_ProcessPartyEnterLeaveWithParty_Compat(
              &dungeon, &things, 1, 1, 0, SENSOR_EVENT_WALK_OFF,
              0, &party, carried, &effects) == 1 && effects.count == 1 &&
              effects.effects[0].textIndex == DM1_EFFECT_CLEAR,
          "Runtime C008: walk-off preserves possession XOR RevertEffect before HOLD");
    sensors[0].revertEffect = 0;
    sensors[0].localEffect = 1;
    sensors[0].localMultiple = DM1_EFFECT_ADD_300XP_STEAL_SKILL;
    CHECK(F0719_SENSOR_ProcessPartyEnterLeaveWithParty_Compat(
              &dungeon, &things, 1, 1, 0, SENSOR_EVENT_WALK_OFF,
              1, &party, carried, &effects) == 1 && effects.count == 1 &&
              effects.effects[0].kind == SENSOR_EFFECT_LOCAL_STEAL_XP &&
              effects.effects[0].textIndex == DM1_EFFECT_ADD_300XP_STEAL_SKILL &&
              effects.effects[0].destMapIndex == 1 &&
              effects.effects[0].destMapX == 1 &&
              effects.effects[0].destMapY == 0 &&
              effects.effects[0].destCell == -1 &&
              effects.effects[0].sourceSensorIndex == 0 &&
              effects.effects[0].sourceOnceOnly == 1 &&
              effects.effects[0].sourceAudible == 1 &&
              effects.effects[0].sourceMapIndex == 1 &&
              effects.effects[0].sourceMapX == 1 &&
              effects.effects[0].sourceMapY == 0,
          "Runtime C008: local C10 keeps source square, CELL_ANY, OnceOnly and audible ownership");
    sensors[0].localMultiple = DM1_EFFECT_CLEAR;
    CHECK(F0719_SENSOR_ProcessPartyEnterLeaveWithParty_Compat(
              &dungeon, &things, 1, 1, 0, SENSOR_EVENT_WALK_ON,
              1, &party, carried, &effects) == 1 && effects.count == 1 &&
              effects.effects[0].kind == SENSOR_EFFECT_LOCAL_DEFERRED &&
              effects.effects[0].textIndex == DM1_EFFECT_CLEAR &&
              effects.effects[0].destMapIndex == 1 &&
              effects.effects[0].destMapX == 1 &&
              effects.effects[0].destMapY == 0 &&
              effects.effects[0].destCell == -1,
          "Runtime C008: deferred rotation targets the source square rather than unused remote coordinates");

}

/* ----------------------------------------------------------------
 *  Test F0718: Runtime floor C001 gate -- party does not retrigger
 *  a pressure pad already held down by object weight.
 *  Source: MOVESENS.C F0276 lines 1624-1648 and case C001 at 1664-1667.
 * ---------------------------------------------------------------- */
static void test_floor_pressure_plate_runtime_party_object_weight_gate(void) {
    struct DungeonDatState_Compat dungeon;
    struct DungeonMapDesc_Compat map;
    struct DungeonMapTiles_Compat tiles;
    struct DungeonThings_Compat things;
    unsigned char squares[4];
    unsigned short squareFirstThings[4];
    struct DungeonSensor_Compat sensors[1];
    struct DungeonWeapon_Compat weapons[1];
    struct SensorEffectList_Compat effects;
    int i;

    memset(&dungeon, 0, sizeof(dungeon));
    memset(&map, 0, sizeof(map));
    memset(&tiles, 0, sizeof(tiles));
    memset(&things, 0, sizeof(things));
    memset(sensors, 0, sizeof(sensors));
    memset(weapons, 0, sizeof(weapons));
    for (i = 0; i < 4; ++i) {
        squares[i] = (unsigned char)(DUNGEON_ELEMENT_CORRIDOR << 5);
        squareFirstThings[i] = THING_ENDOFLIST;
    }

    map.width = 2;
    map.height = 2;
    tiles.squareData = squares;
    tiles.squareCount = 4;
    dungeon.header.mapCount = 1;
    dungeon.maps = &map;
    dungeon.tiles = &tiles;
    dungeon.loaded = 1;
    dungeon.tilesLoaded = 1;

    squares[2] = (unsigned char)((DUNGEON_ELEMENT_CORRIDOR << 5) | DUNGEON_SQUARE_MASK_THING_LIST);
    squareFirstThings[0] = make_thing(THING_TYPE_SENSOR, 0, 0);
    sensors[0].sensorType = DM1_SENSOR_FLOOR_THERON_PARTY_CREATURE_OBJECT;
    sensors[0].targetMapX = 1;
    sensors[0].targetMapY = 1;
    sensors[0].targetCell = 0;
    sensors[0].next = THING_ENDOFLIST;
    weapons[0].next = THING_ENDOFLIST;
    things.squareFirstThings = squareFirstThings;
    things.squareFirstThingCount = 4;
    things.sensors = sensors;
    things.sensorCount = 1;
    things.weapons = weapons;
    things.weaponCount = 1;
    things.loaded = 1;

    F0718_SENSOR_ProcessPartyEnterLeave_Compat(&dungeon, &things, 0, 1, 0,
                                               SENSOR_EVENT_WALK_ON, &effects);
    CHECK(effects.count == 1, "Runtime C001: party triggers empty pressure pad");
    CHECK(effects.effects[0].kind == SENSOR_EFFECT_TOGGLE_REMOTE,
          "Runtime C001: empty pressure pad emits remote toggle");
    CHECK(effects.effects[0].sensorType == DM1_SENSOR_FLOOR_THERON_PARTY_CREATURE_OBJECT,
          "Runtime C001: empty pressure pad carries sensor type");

    sensors[0].next = make_thing(THING_TYPE_WEAPON, 0, 0);
    F0718_SENSOR_ProcessPartyEnterLeave_Compat(&dungeon, &things, 0, 1, 0,
                                               SENSOR_EVENT_WALK_ON, &effects);
    CHECK(effects.count == 0, "Runtime C001: object weight suppresses party retrigger");
}

/* ----------------------------------------------------------------
 *  Test F0718: Runtime floor C001 multi-item weight gate.
 *
 *  Verifies a party/object/creature pressure pad (sensor type 1)
 *  stays SET the entire time multiple items of different categories
 *  (weapon + armour + junk) all weigh the same square, and that the
 *  party walk-on does not retrigger a TOGGLE while the stacked
 *  weight is present.
 *
 *  Source: MOVESENS.C F0276 lines 1624-1648 and case C001 at
 *  lines 1664-1667.  Case C001 suppresses the party/object/creature
 *  pressure pad whenever L0772_B_SquareContainsObject or
 *  L0773_B_SquareContainsGroup holds for the entered square; the
 *  weight decision is square-wide and ignores the item category.
 * ---------------------------------------------------------------- */
static void test_floor_pressure_plate_runtime_multi_item_weight_gate(void) {
    struct DungeonDatState_Compat dungeon;
    struct DungeonMapDesc_Compat map;
    struct DungeonMapTiles_Compat tiles;
    struct DungeonThings_Compat things;
    unsigned char squares[4];
    unsigned short squareFirstThings[4];
    struct DungeonSensor_Compat sensors[1];
    struct DungeonWeapon_Compat weapons[1];
    struct DungeonArmour_Compat armours[1];
    struct DungeonJunk_Compat junks[1];
    struct SensorEffectList_Compat effects;
    int i;

    memset(&dungeon, 0, sizeof(dungeon));
    memset(&map, 0, sizeof(map));
    memset(&tiles, 0, sizeof(tiles));
    memset(&things, 0, sizeof(things));
    memset(sensors, 0, sizeof(sensors));
    memset(weapons, 0, sizeof(weapons));
    memset(armours, 0, sizeof(armours));
    memset(junks, 0, sizeof(junks));
    for (i = 0; i < 4; ++i) {
        squares[i] = (unsigned char)(DUNGEON_ELEMENT_CORRIDOR << 5);
        squareFirstThings[i] = THING_ENDOFLIST;
    }

    map.width = 2;
    map.height = 2;
    tiles.squareData = squares;
    tiles.squareCount = 4;
    dungeon.header.mapCount = 1;
    dungeon.maps = &map;
    dungeon.tiles = &tiles;
    dungeon.loaded = 1;
    dungeon.tilesLoaded = 1;

    squares[1] = (unsigned char)((DUNGEON_ELEMENT_CORRIDOR << 5) | DUNGEON_SQUARE_MASK_THING_LIST);
    squareFirstThings[0] = make_thing(THING_TYPE_SENSOR, 0, 0);
    sensors[0].sensorType = DM1_SENSOR_FLOOR_THERON_PARTY_CREATURE_OBJECT;
    sensors[0].targetMapX = 1;
    sensors[0].targetMapY = 1;
    sensors[0].targetCell = 0;
    /* Baseline: with no items weighing the pad, the party walk-on
     * must still fire TOGGLE_REMOTE -- this confirms the helper is
     * invoked on the deterministic square (map 0, x=0, y=1). */
    sensors[0].next = THING_ENDOFLIST;
    things.squareFirstThings = squareFirstThings;
    things.squareFirstThingCount = 4;
    things.sensors = sensors;
    things.sensorCount = 1;
    things.weapons = weapons;
    things.weaponCount = 1;
    things.armours = armours;
    things.armourCount = 1;
    things.junks = junks;
    things.junkCount = 1;
    things.loaded = 1;

    F0718_SENSOR_ProcessPartyEnterLeave_Compat(&dungeon, &things, 0, 0, 1,
                                               SENSOR_EVENT_WALK_ON, &effects);
    CHECK(effects.count == 1,
          "Runtime C001 multi-item baseline: empty pad triggers party walk-on");

    /* Now stack three weight-bearing items of different categories on
     * the same deterministic pressure pad square.  The chain is
     * sensor -> weapon -> armour -> junk -> ENDOFLIST, so the helper
     * must walk past the head sensor (not weight-bearing) before the
     * first weight-bearing item suppresses the party retrigger. */
    sensors[0].next = make_thing(THING_TYPE_WEAPON, 0, 0);
    weapons[0].next = make_thing(THING_TYPE_ARMOUR, 0, 0);
    armours[0].next = make_thing(THING_TYPE_JUNK, 0, 0);
    junks[0].next = THING_ENDOFLIST;
    F0718_SENSOR_ProcessPartyEnterLeave_Compat(&dungeon, &things, 0, 0, 1,
                                               SENSOR_EVENT_WALK_ON, &effects);
    CHECK(effects.count == 0,
          "Runtime C001 multi-item: weapon+armour+junk stack suppresses party walk-on");
}

/* ----------------------------------------------------------------
 *  Test F0718/F0724: Runtime floor C003 party plate targets a door
 *  event.
 *  Source: MOVESENS.C F0268 lines 1000-1035 queues timed target
 *  events; DATA.C G0059 lines 470-477 maps target square type
 *  C04_ELEMENT_DOOR to C10_EVENT_DOOR.
 * ---------------------------------------------------------------- */
static void test_floor_party_plate_runtime_door_event_gate(void) {
    struct DungeonDatState_Compat dungeon;
    struct DungeonMapDesc_Compat map;
    struct DungeonMapTiles_Compat tiles;
    struct DungeonThings_Compat things;
    unsigned char squares[4];
    unsigned short squareFirstThings[4];
    struct DungeonSensor_Compat sensors[1];
    struct SensorEffectList_Compat effects;
    struct SensorTriggerResult_Compat dispatch;
    struct PartyState_Compat party;
    int i;

    memset(&dungeon, 0, sizeof(dungeon));
    memset(&map, 0, sizeof(map));
    memset(&tiles, 0, sizeof(tiles));
    memset(&things, 0, sizeof(things));
    memset(sensors, 0, sizeof(sensors));
    memset(&party, 0, sizeof(party));
    for (i = 0; i < 4; ++i) {
        squares[i] = (unsigned char)(DUNGEON_ELEMENT_CORRIDOR << 5);
        squareFirstThings[i] = THING_ENDOFLIST;
    }

    map.width = 2;
    map.height = 2;
    tiles.squareData = squares;
    tiles.squareCount = 4;
    dungeon.header.mapCount = 1;
    dungeon.maps = &map;
    dungeon.tiles = &tiles;
    dungeon.loaded = 1;
    dungeon.tilesLoaded = 1;

    squares[2] = (unsigned char)((DUNGEON_ELEMENT_CORRIDOR << 5) | DUNGEON_SQUARE_MASK_THING_LIST);
    squares[3] = (unsigned char)(DUNGEON_ELEMENT_DOOR << 5);
    squareFirstThings[0] = make_thing(THING_TYPE_SENSOR, 0, 0);
    sensors[0] = make_sensor(DM1_SENSOR_FLOOR_PARTY, 0, DM1_EFFECT_TOGGLE,
                             0, 0, 1, 4, 0, 1, 1, 0);
    sensors[0].next = THING_ENDOFLIST;
    things.squareFirstThings = squareFirstThings;
    things.squareFirstThingCount = 4;
    things.sensors = sensors;
    things.sensorCount = 1;
    things.loaded = 1;
    party.championCount = 1;
    party.direction = 0;

    CHECK(F0718_SENSOR_ProcessPartyEnterLeave_Compat(
              &dungeon, &things, 0, 1, 0, SENSOR_EVENT_WALK_ON,
              &effects) == 1 && effects.count == 0,
          "Runtime C003: context-free party passage cannot guess champion count");
    F0719_SENSOR_ProcessPartyEnterLeaveWithParty_Compat(
        &dungeon, &things, 0, 1, 0, SENSOR_EVENT_WALK_ON,
        0, &party, THING_NONE, &effects);
    CHECK(effects.count == 1, "Runtime C003: party plate emits one remote effect");
    CHECK(effects.effects[0].kind == SENSOR_EFFECT_TOGGLE_REMOTE,
          "Runtime C003: party plate emits remote toggle");
    CHECK(effects.effects[0].destMapX == 1 && effects.effects[0].destMapY == 1,
          "Runtime C003: party plate targets door square (1,1)");

    sensors[0].sensorData = 2u;
    F0719_SENSOR_ProcessPartyEnterLeaveWithParty_Compat(
        &dungeon, &things, 0, 1, 0, SENSOR_EVENT_WALK_ON,
        0, &party, THING_NONE, &effects);
    CHECK(effects.count == 0,
          "Runtime C003: direction-coded plate rejects the wrong party direction");
    sensors[0].sensorData = 1u;
    F0719_SENSOR_ProcessPartyEnterLeaveWithParty_Compat(
        &dungeon, &things, 0, 1, 0, SENSOR_EVENT_WALK_ON,
        0, &party, THING_NONE, &effects);
    CHECK(effects.count == 1,
          "Runtime C003: direction-coded plate accepts ordinal party direction");

    sensors[0].sensorType = DM1_SENSOR_FLOOR_THERON_PARTY_CREATURE_OBJECT;
    sensors[0].sensorData = 0u;
    F0719_SENSOR_ProcessPartyEnterLeaveWithParty_Compat(
        &dungeon, &things, 0, 1, 0, SENSOR_EVENT_WALK_ON,
        0, &party, THING_NONE, &effects);
    CHECK(effects.count == 1,
          "Runtime C001: floor pad triggers on a fresh party entry");
    F0719_SENSOR_ProcessPartyEnterLeaveWithParty_Compat(
        &dungeon, &things, 0, 1, 0, SENSOR_EVENT_WALK_ON,
        1, &party, THING_NONE, &effects);
    CHECK(effects.count == 0,
          "Runtime C001: floor pad does not retrigger when party remains on square");

    sensors[0].sensorType = DM1_SENSOR_FLOOR_THERON_PARTY_CREATURE;
    F0719_SENSOR_ProcessPartyEnterLeaveWithParty_Compat(
        &dungeon, &things, 0, 1, 0, SENSOR_EVENT_WALK_ON,
        1, &party, THING_NONE, &effects);
    CHECK(effects.count == 0,
          "Runtime C002: partySquare suppresses floor party/creature sensor");

    memset(&dispatch, 0, sizeof(dispatch));
    F0724_SENSOR_ResolveEffectDispatch_Compat(&sensors[0], DM1_EFFECT_TOGGLE,
        DM1_SQUARE_DOOR, 1, 0, &dispatch);
    CHECK(dispatch.targetSquareType == DM1_SQUARE_DOOR,
          "Runtime C003 door gate: dispatch records target square type door");
    CHECK(dispatch.targetEventType == DM1_EVENT_DOOR,
          "Runtime C003 door gate: pressure plate target resolves to EVENT_DOOR");
    CHECK(dispatch.effectKind == SENSOR_EFFECT_TOGGLE_TARGET,
          "Runtime C003 door gate: pressure plate consequence is toggle target");
    CHECK(dispatch.targetCell == 0,
          "Runtime C003 door gate: non-wall door target uses northwest cell");
    CHECK(dispatch.delayTicks == 4,
          "Runtime C003 door gate: door event delay comes from sensor value");
}

/* ReDMCSB MOVESENS.C F0276 -> F0272 -> F0270: a floor C10 local effect
 * passes CM1_CELL_ANY, so it awards split 300 Steal XP. */
static void test_floor_c10_local_steal_xp_effect(void) {
    struct DungeonDatState_Compat dungeon;
    struct DungeonMapDesc_Compat map;
    struct DungeonMapTiles_Compat tiles;
    struct DungeonThings_Compat things;
    unsigned char squares[4];
    unsigned short squareFirstThings[4];
    struct DungeonSensor_Compat sensors[1];
    struct PartyState_Compat party;
    struct SensorEffectList_Compat effects;
    int i;

    memset(&dungeon, 0, sizeof(dungeon));
    memset(&map, 0, sizeof(map));
    memset(&tiles, 0, sizeof(tiles));
    memset(&things, 0, sizeof(things));
    memset(sensors, 0, sizeof(sensors));
    memset(&party, 0, sizeof(party));
    for (i = 0; i < 4; ++i) {
        squares[i] = (unsigned char)(DUNGEON_ELEMENT_CORRIDOR << 5);
        squareFirstThings[i] = THING_ENDOFLIST;
    }
    map.width = 2;
    map.height = 2;
    tiles.squareData = squares;
    tiles.squareCount = 4;
    dungeon.header.mapCount = 1;
    dungeon.maps = &map;
    dungeon.tiles = &tiles;
    dungeon.loaded = 1;
    dungeon.tilesLoaded = 1;
    squares[2] |= DUNGEON_SQUARE_MASK_THING_LIST;
    squareFirstThings[0] = make_thing(THING_TYPE_SENSOR, 0, 0);
    sensors[0] = make_sensor(DM1_SENSOR_FLOOR_PARTY, 0, DM1_EFFECT_SET,
                             0, 0, 0, 0, 1, 0, 0, 0);
    sensors[0].localMultiple = DM1_EFFECT_ADD_300XP_STEAL_SKILL;
    sensors[0].onceOnly = 1;
    sensors[0].next = THING_ENDOFLIST;
    things.squareFirstThings = squareFirstThings;
    things.squareFirstThingCount = 4;
    things.sensors = sensors;
    things.sensorCount = 1;
    things.loaded = 1;
    party.championCount = 2;

    CHECK(F0719_SENSOR_ProcessPartyEnterLeaveWithParty_Compat(
              &dungeon, &things, 0, 1, 0, SENSOR_EVENT_WALK_ON,
              0, &party, THING_NONE, &effects) == 1 && effects.count == 1,
          "Runtime C003 C10: party walk-on emits local XP effect");
    CHECK(effects.effects[0].kind == SENSOR_EFFECT_LOCAL_STEAL_XP &&
              effects.effects[0].textIndex == DM1_EFFECT_ADD_300XP_STEAL_SKILL &&
              effects.effects[0].destCell == -1 &&
              effects.effects[0].sourceSensorIndex == 0 &&
              effects.effects[0].sourceOnceOnly == 1,
          "Runtime C003 C10: preserves CELL_ANY and F0272 owner receipts");

    sensors[0].localMultiple = DM1_EFFECT_CLEAR;
    CHECK(F0719_SENSOR_ProcessPartyEnterLeaveWithParty_Compat(
              &dungeon, &things, 0, 1, 0, SENSOR_EVENT_WALK_ON,
              0, &party, THING_NONE, &effects) == 1 && effects.count == 1 &&
              effects.effects[0].kind == SENSOR_EFFECT_LOCAL_DEFERRED &&
              effects.effects[0].textIndex == DM1_EFFECT_CLEAR &&
              effects.effects[0].destMapIndex == 0 &&
              effects.effects[0].destMapX == 1 &&
              effects.effects[0].destMapY == 0 &&
              effects.effects[0].destCell == -1,
          "Runtime C003 local rotation: keeps the source F0270/F0271 receipt");
}

/* ----------------------------------------------------------------
 *  Test F0723: Wall sensor — simple click
 *  Source: F0275 case C001 (WALL_ORNAMENT_CLICK)
 * ---------------------------------------------------------------- */
static void test_wall_ornament_click(void) {
    struct DungeonSensor_Compat sensor;
    struct WallSensorContext_Compat ctx;
    struct SensorTriggerResult_Compat result;

    sensor = make_sensor(1, 0, DM1_EFFECT_TOGGLE, 0, 0, 1, 3,
                         0, 10, 12, 1);

    memset(&ctx, 0, sizeof(ctx));
    ctx.cell = 0;
    ctx.leaderHandObjectType = -1;
    ctx.leaderEmptyHanded = 1;
    ctx.leaderIndex = 0;
    ctx.sensorCountInCell = 0;

    F0723_SENSOR_EvaluateWall_Compat(&sensor, &ctx, &result);
    CHECK(result.triggered == 1, "Wall click: triggers");
    CHECK(result.resolvedEffect == DM1_EFFECT_TOGGLE, "Wall click: TOGGLE");
    CHECK(result.targetMapX == 10, "Wall click: target X=10");
    CHECK(result.targetMapY == 12, "Wall click: target Y=12");

    /* HOLD effect on wall click -> skip (source: F0275 case C001) */
    sensor.effect = DM1_EFFECT_HOLD;
    memset(&result, 0, sizeof(result));
    F0723_SENSOR_EvaluateWall_Compat(&sensor, &ctx, &result);
    CHECK(result.triggered == 0, "Wall click: HOLD -> skip");


    /* F0275 -> F0272 -> F0270 owns the clicked wall, not the overlaid
     * Remote coordinates or the zero-initialized result square. */
    {
        struct SensorOnSquare_Compat onSquare;
        struct SensorTriggerResultList_Compat results;
        memset(&onSquare, 0, sizeof(onSquare));
        onSquare.found = 1;
        onSquare.sensorIndex = 0;
        onSquare.cell = 3;
        ctx.mapX = 4;
        ctx.mapY = 11;
        ctx.cell = 3;
        sensor.effect = DM1_EFFECT_TOGGLE;
        sensor.localEffect = 1;
        sensor.localMultiple = DM1_EFFECT_CLEAR;
        F0723_SENSOR_EvaluateWall_Compat(&sensor, &ctx, &result);
        CHECK(result.triggered && result.isLocal &&
              result.effectKind == SENSOR_EFFECT_ROTATION &&
              result.localEffectValue == DM1_EFFECT_CLEAR &&
              result.targetMapX == 4 && result.targetMapY == 11 &&
              result.targetCell == 3,
              "Wall local CLEAR: F0270 retains clicked square and cell");
        F0726_SENSOR_ProcessWallClick_Compat(
            &onSquare, 1, &sensor, 1, &ctx, &results);
        CHECK(results.count == 1 && results.rotationPending &&
              results.rotationMapX == 4 && results.rotationMapY == 11 &&
              results.rotationCell == 3,
              "Wall local CLEAR: deferred F0271 rotates source wall");
    }
}

/* ----------------------------------------------------------------
 *  Test F0723: Wall sensor — click with specific object
 *  Source: F0275 case C003 (ORNAMENT_CLICK_WITH_SPECIFIC_OBJECT)
 * ---------------------------------------------------------------- */
static void test_wall_click_specific_object(void) {
    struct DungeonSensor_Compat sensor;
    struct WallSensorContext_Compat ctx;
    struct SensorTriggerResult_Compat result;

    /* Sensor expects object type 8 */
    sensor = make_sensor(3, 8, DM1_EFFECT_SET, 0, 0, 0, 0,
                         0, 5, 6, 0);

    memset(&ctx, 0, sizeof(ctx));
    ctx.leaderHandObjectType = 8; /* Matching */
    ctx.leaderEmptyHanded = 0;
    ctx.leaderIndex = 0;
    ctx.sensorCountInCell = 0;

    /* Source: doNotTrigger = ((data==objType(hand)) == revertEffect)
     * = (true == 0) = 0 -> triggers */
    F0723_SENSOR_EvaluateWall_Compat(&sensor, &ctx, &result);
    CHECK(result.triggered == 1, "Wall specific obj: matching object triggers");

    /* Wrong object */
    ctx.leaderHandObjectType = 9;
    memset(&result, 0, sizeof(result));
    F0723_SENSOR_EvaluateWall_Compat(&sensor, &ctx, &result);
    /* doNotTrigger = ((8==9) == 0) = (0==0) = 1 -> no trigger */
    CHECK(result.triggered == 0, "Wall specific obj: wrong object does NOT trigger");
}


/* ----------------------------------------------------------------
 *  Test F0723: Wall sensor C003/C004 leader-hand side effects
 *  Source: MOVESENS.C F0275 lines 1412-1414, 1527-1531
 * ---------------------------------------------------------------- */
static void test_wall_click_specific_object_removed(void) {
    struct DungeonSensor_Compat sensor;
    struct WallSensorContext_Compat ctx;
    struct SensorTriggerResult_Compat result;

    memset(&ctx, 0, sizeof(ctx));
    ctx.leaderHandObjectType = 8;
    ctx.leaderEmptyHanded = 0;
    ctx.leaderIndex = 0;
    ctx.sensorCountInCell = 0;

    sensor = make_sensor(DM1_SENSOR_WALL_ORNAMENT_CLICK_WITH_SPECIFIC_OBJECT,
                         8, DM1_EFFECT_SET, 0, 0, 0, 0, 0, 5, 6, 0);
    F0723_SENSOR_EvaluateWall_Compat(&sensor, &ctx, &result);
    CHECK(result.triggered == 1, "Wall C003: matching object triggers");
    CHECK(result.leaderHandObjectRemoved == 0, "Wall C003: matching object is not consumed");

    sensor = make_sensor(DM1_SENSOR_WALL_ORNAMENT_CLICK_WITH_SPECIFIC_OBJECT_REMOVED,
                         8, DM1_EFFECT_SET, 0, 0, 0, 0, 0, 5, 6, 0);
    memset(&result, 0, sizeof(result));
    F0723_SENSOR_EvaluateWall_Compat(&sensor, &ctx, &result);
    CHECK(result.triggered == 1, "Wall C004: matching object triggers");
    CHECK(result.leaderHandObjectRemoved == 1, "Wall C004: matching object is consumed");
    CHECK(result.leaderHandObjectTypeRemoved == 8, "Wall C004: consumed object type is reported");

    ctx.leaderHandObjectType = 9;
    memset(&result, 0, sizeof(result));
    F0723_SENSOR_EvaluateWall_Compat(&sensor, &ctx, &result);
    CHECK(result.triggered == 0, "Wall C004: wrong object does not trigger");
    CHECK(result.leaderHandObjectRemoved == 0, "Wall C004: wrong object is not consumed");

    /* ReDMCSB F0275 compares Sensor.Data with F0032's empty-hand icon
     * sentinel (-1) before applying RevertEffect. A reverted C003/C004 can
     * therefore trigger with an empty hand; only C004 consumes an object,
     * and there is none to consume in this case. */
    ctx.leaderHandObjectType = -1;
    ctx.leaderEmptyHanded = 1;
    sensor.sensorType = DM1_SENSOR_WALL_ORNAMENT_CLICK_WITH_SPECIFIC_OBJECT;
    sensor.revertEffect = 1;
    memset(&result, 0, sizeof(result));
    F0723_SENSOR_EvaluateWall_Compat(&sensor, &ctx, &result);
    CHECK(result.triggered == 1,
          "Wall C003: RevertEffect matches ReDMCSB empty-hand sentinel");
    CHECK(result.leaderHandObjectRemoved == 0,
          "Wall C003: empty-hand trigger removes no object");

    sensor.sensorType = DM1_SENSOR_WALL_ORNAMENT_CLICK_WITH_SPECIFIC_OBJECT_REMOVED;
    memset(&result, 0, sizeof(result));
    F0723_SENSOR_EvaluateWall_Compat(&sensor, &ctx, &result);
    CHECK(result.triggered == 1,
          "Wall C004: RevertEffect matches ReDMCSB empty-hand sentinel");
    CHECK(result.leaderHandObjectRemoved == 0,
          "Wall C004: empty-hand trigger removes no object");

    ctx.leaderHandObjectType = 8;
    ctx.leaderEmptyHanded = 0;
    sensor.sensorType = DM1_SENSOR_WALL_CLICK_OBJ_REMOVED_REMOVE_SENSOR;
    sensor.sensorData = 8;
    sensor.revertEffect = 0;
    memset(&result, 0, sizeof(result));
    F0723_SENSOR_EvaluateWall_Compat(&sensor, &ctx, &result);
    CHECK(result.triggered == 1,
          "Wall C017: matching object triggers the remove-sensor action");
    CHECK(result.sensorRemoveFromSquare == 1,
          "Wall C017: successful trigger requests the source sensor unlink");
    CHECK(result.leaderHandObjectRemoved == 1,
          "Wall C017: successful trigger consumes the matching hand object");
}

/* ----------------------------------------------------------------
 *  Test F0723: Wall sensor — door keyhole wrong object no-op
 *  Source: MOVESENS.C F0275 cases C003/C004 and lines 1527-1531
 * ---------------------------------------------------------------- */
static void test_wall_keyhole_wrong_object_noop(void) {
    struct DungeonSensor_Compat sensor;
    struct WallSensorContext_Compat ctx;
    struct SensorTriggerResult_Compat result;

    /* Keyhole-style wall ornament that only accepts object type 8. */
    sensor = make_sensor(DM1_SENSOR_WALL_ORNAMENT_CLICK_WITH_SPECIFIC_OBJECT_REMOVED,
                         8, DM1_EFFECT_SET, 0, 0, 0, 0, 0, 5, 6, 0);

    memset(&ctx, 0, sizeof(ctx));
    ctx.leaderHandObjectType = 9; /* Wrong object */
    ctx.leaderEmptyHanded = 0;
    ctx.leaderIndex = 0;
    ctx.sensorCountInCell = 0;

    memset(&result, 0xA5, sizeof(result));
    F0723_SENSOR_EvaluateWall_Compat(&sensor, &ctx, &result);
    CHECK(result.triggered == 0, "Door keyhole: wrong object does not trigger");
    CHECK(result.leaderHandObjectRemoved == 0, "Door keyhole: wrong object is not consumed");
    CHECK(result.leaderHandObjectReceived == 0, "Door keyhole: wrong object is not swapped");
    CHECK(result.resolvedEffect == 0, "Door keyhole: wrong object leaves no resolved effect");
}

/* ----------------------------------------------------------------
 *  Test F0723: Wall sensor C013 single-object storage + rotate
 *  Source: MOVESENS.C F0275 lines 1464-1477, 1478-1487, 1549
 * ---------------------------------------------------------------- */
static void test_wall_single_object_storage_rotate(void) {
    struct DungeonSensor_Compat sensor;
    struct WallSensorContext_Compat ctx;
    struct SensorTriggerResult_Compat result;

    sensor = make_sensor(DM1_SENSOR_WALL_SINGLE_OBJECT_STORAGE_ROTATE,
                         8, DM1_EFFECT_TOGGLE, 0, 0, 0, 0, 0, 5, 6, 0);

    memset(&ctx, 0, sizeof(ctx));
    ctx.leaderIndex = 0;
    ctx.leaderEmptyHanded = 1;
    ctx.leaderHandObjectType = -1;
    ctx.cellHasStorageObjectOfType = 0;
    F0723_SENSOR_EvaluateWall_Compat(&sensor, &ctx, &result);
    CHECK(result.triggered == 0, "Wall C013: empty hand skips when no stored object exists");

    ctx.cellHasStorageObjectOfType = 1;
    memset(&result, 0, sizeof(result));
    F0723_SENSOR_EvaluateWall_Compat(&sensor, &ctx, &result);
    CHECK(result.triggered == 1, "Wall C013: empty hand takes matching stored object");
    CHECK(result.leaderHandObjectReceived == 1, "Wall C013: taken object is put in leader hand");
    CHECK(result.leaderHandObjectTypeReceived == 8, "Wall C013: received object type matches sensor data");
    CHECK(result.wallStorageObjectTaken == 1, "Wall C013: stored wall object is removed from cell");
    CHECK(result.wallStorageObjectType == 8, "Wall C013: stored wall object type reported");

    ctx.leaderEmptyHanded = 0;
    ctx.leaderHandObjectType = 8;
    ctx.cellHasStorageObjectOfType = 1;
    memset(&result, 0, sizeof(result));
    F0723_SENSOR_EvaluateWall_Compat(&sensor, &ctx, &result);
    CHECK(result.triggered == 0, "Wall C013: occupied matching hand skips if cell already stores that type");

    ctx.cellHasStorageObjectOfType = 0;
    memset(&result, 0, sizeof(result));
    F0723_SENSOR_EvaluateWall_Compat(&sensor, &ctx, &result);
    CHECK(result.triggered == 1, "Wall C013: matching leader object stores into empty cell");
    CHECK(result.leaderHandObjectRemoved == 1, "Wall C013: stored object leaves leader hand");
    CHECK(result.leaderHandObjectTypeRemoved == 8, "Wall C013: stored object type matches sensor data");
    CHECK(result.wallStorageObjectStored == 1, "Wall C013: leader object is linked into wall cell");
    CHECK(result.wallStorageObjectType == 8, "Wall C013: stored wall object type reported");

    ctx.leaderHandObjectType = 9;
    memset(&result, 0, sizeof(result));
    F0723_SENSOR_EvaluateWall_Compat(&sensor, &ctx, &result);
    CHECK(result.triggered == 0, "Wall C013: wrong leader object type skips");

    sensor.effect = DM1_EFFECT_HOLD;
    ctx.leaderEmptyHanded = 1;
    ctx.leaderHandObjectType = -1;
    ctx.cellHasStorageObjectOfType = 1;
    memset(&result, 0, sizeof(result));
    F0723_SENSOR_EvaluateWall_Compat(&sensor, &ctx, &result);
    CHECK(result.triggered == 1, "Wall C013 HOLD: pickup still triggers");
    CHECK(result.resolvedEffect == DM1_EFFECT_SET, "Wall C013 HOLD: pickup resolves to SET");

    ctx.leaderEmptyHanded = 0;
    ctx.leaderHandObjectType = 8;
    ctx.cellHasStorageObjectOfType = 0;
    memset(&result, 0, sizeof(result));
    F0723_SENSOR_EvaluateWall_Compat(&sensor, &ctx, &result);
    CHECK(result.triggered == 1, "Wall C013 HOLD: store still triggers");
    CHECK(result.resolvedEffect == DM1_EFFECT_CLEAR, "Wall C013 HOLD: store resolves to CLEAR");
}

/* ----------------------------------------------------------------
 *  Test F0723: Wall sensor C012 object generator receipt
 *  Source: MOVESENS.C F0275 case C012 -> F0167
 * ---------------------------------------------------------------- */
static void test_wall_object_generator_receipt(void) {
    struct DungeonSensor_Compat sensor;
    struct WallSensorContext_Compat ctx;
    struct SensorTriggerResult_Compat result;

    sensor = make_sensor(DM1_SENSOR_WALL_OBJECT_GENERATOR_ROTATE,
                         23, DM1_EFFECT_SET, 0, 0, 0, 0, 0, 5, 6, 0);
    memset(&ctx, 0, sizeof(ctx));
    ctx.leaderIndex = 0;
    ctx.leaderEmptyHanded = 1;
    ctx.sensorCountInCell = 0;
    memset(&result, 0xA5, sizeof(result));
    F0723_SENSOR_EvaluateWall_Compat(&sensor, &ctx, &result);
    CHECK(result.triggered == 1, "Wall C012: empty hand triggers generator");
    CHECK(result.leaderHandObjectReceived == 1,
          "Wall C012: generated object enters leader hand");
    CHECK(result.leaderHandObjectTypeReceived == 23,
          "Wall C012: generator preserves the source icon index");

    ctx.leaderEmptyHanded = 0;
    memset(&result, 0, sizeof(result));
    F0723_SENSOR_EvaluateWall_Compat(&sensor, &ctx, &result);
    CHECK(result.triggered == 0,
          "Wall C012: occupied hand does not trigger generator");
}

/* ----------------------------------------------------------------
 *  Test F0723: Wall sensor C016 object exchanger
 *  Source: MOVESENS.C F0275 lines 1489-1499
 * ---------------------------------------------------------------- */
static void test_wall_object_exchanger(void) {
    struct DungeonSensor_Compat sensor;
    struct WallSensorContext_Compat ctx;
    struct SensorTriggerResult_Compat result;

    sensor = make_sensor(DM1_SENSOR_WALL_OBJECT_EXCHANGER,
                         8, DM1_EFFECT_TOGGLE, 0, 0, 0, 0, 0, 5, 6, 0);

    memset(&ctx, 0, sizeof(ctx));
    ctx.leaderIndex = 0;
    ctx.leaderEmptyHanded = 0;
    ctx.leaderHandObjectType = 8;
    ctx.sensorCountInCell = 0;
    ctx.squareHasObject = 1;
    ctx.squareObjectType = 12;
    F0723_SENSOR_EvaluateWall_Compat(&sensor, &ctx, &result);
    CHECK(result.triggered == 1, "Wall C016: matching leader object and square object trigger exchange");
    CHECK(result.resolvedEffect == DM1_EFFECT_TOGGLE, "Wall C016: keeps sensor effect");
    CHECK(result.leaderHandObjectRemoved == 1, "Wall C016: leader hand object is removed");
    CHECK(result.leaderHandObjectTypeRemoved == 8, "Wall C016: removed leader object matches sensor data");
    CHECK(result.leaderHandObjectReceived == 1, "Wall C016: square object enters leader hand");
    CHECK(result.leaderHandObjectTypeReceived == 12, "Wall C016: received object is the old square object");
    CHECK(result.wallObjectTaken == 1, "Wall C016: old square object is unlinked");
    CHECK(result.wallObjectTypeTaken == 12, "Wall C016: unlinked square object type is reported");
    CHECK(result.wallObjectStored == 1, "Wall C016: leader object is linked into clicked wall cell");
    CHECK(result.wallObjectTypeStored == 8, "Wall C016: stored wall object type is reported");

    ctx.squareHasObject = 0;
    memset(&result, 0, sizeof(result));
    F0723_SENSOR_EvaluateWall_Compat(&sensor, &ctx, &result);
    CHECK(result.triggered == 0, "Wall C016: no square object skips exchange");

    ctx.squareHasObject = 1;
    ctx.leaderHandObjectType = 9;
    memset(&result, 0, sizeof(result));
    F0723_SENSOR_EvaluateWall_Compat(&sensor, &ctx, &result);
    CHECK(result.triggered == 0, "Wall C016: wrong leader object type skips exchange");

    ctx.leaderHandObjectType = 8;
    ctx.sensorCountInCell = 1;
    memset(&result, 0, sizeof(result));
    F0723_SENSOR_EvaluateWall_Compat(&sensor, &ctx, &result);
    CHECK(result.triggered == 0, "Wall C016: only the last same-cell sensor may exchange");

    sensor.effect = DM1_EFFECT_HOLD;
    ctx.sensorCountInCell = 0;
    memset(&result, 0, sizeof(result));
    F0723_SENSOR_EvaluateWall_Compat(&sensor, &ctx, &result);
    CHECK(result.triggered == 1, "Wall C016 HOLD: exchange still triggers");
    CHECK(result.resolvedEffect == DM1_EFFECT_SET, "Wall C016 HOLD: exchange resolves to SET");
}

/* ----------------------------------------------------------------
 *  Test F0723: Wall sensor — champion portrait
 *  Source: F0275 case C127 (CHAMPION_PORTRAIT)
 * ---------------------------------------------------------------- */
static void test_wall_champion_portrait(void) {
    struct DungeonSensor_Compat sensor;
    struct WallSensorContext_Compat ctx;
    struct SensorTriggerResult_Compat result;

    sensor = make_sensor(127, 3, 0, 0, 0, 0, 0, 0, 0, 0, 0);

    memset(&ctx, 0, sizeof(ctx));
    ctx.leaderIndex = -1; /* No leader — portraits don't need one */

    F0723_SENSOR_EvaluateWall_Compat(&sensor, &ctx, &result);
    CHECK(result.triggered == 1, "Champion portrait: triggers even without leader");
    CHECK(result.effectKind == SENSOR_EFFECT_CHAMPION, "Champion portrait: CHAMPION effect");
}

/* ----------------------------------------------------------------
 *  Test F0723: Wall sensor — event-triggered types skip on click
 *  Source: F0275 default: goto T0275058_ProceedToNextThing
 * ---------------------------------------------------------------- */
static void test_wall_event_triggered_skip(void) {
    struct DungeonSensor_Compat sensor;
    struct WallSensorContext_Compat ctx;
    struct SensorTriggerResult_Compat result;

    memset(&ctx, 0, sizeof(ctx));
    ctx.leaderIndex = 0;

    /* AND/OR gate (type 5) — event-triggered only */
    sensor = make_sensor(5, 0, DM1_EFFECT_TOGGLE, 0, 0, 0, 0, 0, 0, 0, 0);
    F0723_SENSOR_EvaluateWall_Compat(&sensor, &ctx, &result);
    CHECK(result.triggered == 0, "AND/OR gate: not triggered by click");

    /* Countdown (type 6) */
    sensor = make_sensor(6, 2, DM1_EFFECT_TOGGLE, 0, 0, 0, 0, 0, 0, 0, 0);
    memset(&result, 0, sizeof(result));
    F0723_SENSOR_EvaluateWall_Compat(&sensor, &ctx, &result);
    CHECK(result.triggered == 0, "Countdown: not triggered by click");

    /* Launcher (type 7) */
    sensor = make_sensor(7, 0, DM1_EFFECT_TOGGLE, 0, 0, 0, 0, 0, 0, 0, 0);
    memset(&result, 0, sizeof(result));
    F0723_SENSOR_EvaluateWall_Compat(&sensor, &ctx, &result);
    CHECK(result.triggered == 0, "Launcher: not triggered by click");

    /* End game (type 18) */
    sensor = make_sensor(18, 0, DM1_EFFECT_TOGGLE, 0, 0, 0, 0, 0, 0, 0, 0);
    memset(&result, 0, sizeof(result));
    F0723_SENSOR_EvaluateWall_Compat(&sensor, &ctx, &result);
    CHECK(result.triggered == 0, "End game: not triggered by click");
}


/* ----------------------------------------------------------------
 *  Test F0729: Wall sensor C006 countdown/timer event
 *  Source: TIMELINE.C F0248 lines 1198-1266
 * ---------------------------------------------------------------- */
static void test_wall_countdown_event(void) {
    struct DungeonSensor_Compat sensor;
    struct SensorTriggerResult_Compat result;

    sensor = make_sensor(DM1_SENSOR_WALL_COUNTDOWN, 2,
                         DM1_EFFECT_TOGGLE, 0, 0, 1, 4,
                         0, 7, 8, 2);
    F0729_SENSOR_EvaluateWallCountdownEvent_Compat(
        &sensor, DM1_EFFECT_CLEAR, 3, 4, 1, &result);
    CHECK(result.sensorDataBefore == 2, "Countdown: records starting data");
    CHECK(result.sensorDataAfter == 1, "Countdown: CLEAR decrements data");
    CHECK(result.sensorDataChanged == 1, "Countdown: data changed on decrement");
    CHECK(result.triggered == 0, "Countdown: non-HOLD does not trigger until zero");

    sensor.sensorData = 1;
    memset(&result, 0, sizeof(result));
    F0729_SENSOR_EvaluateWallCountdownEvent_Compat(
        &sensor, DM1_EFFECT_CLEAR, 3, 4, 1, &result);
    CHECK(result.sensorDataAfter == 0, "Countdown: last decrement reaches zero");
    CHECK(result.triggered == 1, "Countdown: non-HOLD triggers when data reaches zero");
    CHECK(result.resolvedEffect == DM1_EFFECT_TOGGLE, "Countdown: non-HOLD dispatches sensor effect");
    CHECK(result.audible == 1, "Countdown: audible flag is preserved");
    CHECK(result.delayTicks == 4, "Countdown: delay ticks come from sensor value");
    CHECK(result.targetMapX == 7, "Countdown: remote target X comes from sensor");
    CHECK(result.targetMapY == 8, "Countdown: remote target Y comes from sensor");
    CHECK(result.targetCell == 2, "Countdown: remote target cell comes from sensor");

    sensor.effect = DM1_EFFECT_HOLD;
    sensor.revertEffect = 0;
    sensor.sensorData = 1;
    memset(&result, 0, sizeof(result));
    F0729_SENSOR_EvaluateWallCountdownEvent_Compat(
        &sensor, DM1_EFFECT_CLEAR, 3, 4, 1, &result);
    CHECK(result.triggered == 1, "Countdown HOLD: dispatches when decremented to zero");
    CHECK(result.resolvedEffect == DM1_EFFECT_SET, "Countdown HOLD: zero resolves to SET without revert");

    sensor.revertEffect = 1;
    sensor.sensorData = 1;
    memset(&result, 0, sizeof(result));
    F0729_SENSOR_EvaluateWallCountdownEvent_Compat(
        &sensor, DM1_EFFECT_CLEAR, 3, 4, 1, &result);
    CHECK(result.resolvedEffect == DM1_EFFECT_CLEAR, "Countdown HOLD: zero resolves to CLEAR with revert");

    sensor.revertEffect = 0;
    sensor.sensorData = 511;
    memset(&result, 0, sizeof(result));
    F0729_SENSOR_EvaluateWallCountdownEvent_Compat(
        &sensor, DM1_EFFECT_SET, 3, 4, 1, &result);
    CHECK(result.sensorDataAfter == 511, "Countdown: SET caps increment at 511");
    CHECK(result.sensorDataChanged == 0, "Countdown: capped SET reports no data change");
    CHECK(result.triggered == 1, "Countdown HOLD: still dispatches after capped SET event");
    CHECK(result.resolvedEffect == DM1_EFFECT_CLEAR, "Countdown HOLD: nonzero resolves to CLEAR without revert");

    sensor.sensorData = 0;
    memset(&result, 0, sizeof(result));
    F0729_SENSOR_EvaluateWallCountdownEvent_Compat(
        &sensor, DM1_EFFECT_CLEAR, 3, 4, 1, &result);
    CHECK(result.sensorDataAfter == 0, "Countdown: zero counter stays zero");
    CHECK(result.triggered == 0, "Countdown: zero starting counter is skipped");

    sensor.sensorData = 1;
    sensor.localEffect = 1;
    sensor.localMultiple = DM1_EFFECT_TOGGLE;
    sensor.onceOnly = 1;
    memset(&result, 0, sizeof(result));
    F0729_SENSOR_EvaluateWallCountdownEvent_Compat(
        &sensor, DM1_EFFECT_CLEAR, 3, 4, 1, &result);
    CHECK(result.isLocal == 1, "Countdown: local effect dispatch is reported");
    CHECK(result.effectKind == SENSOR_EFFECT_ROTATION, "Countdown: local effect maps to rotation kind");
    CHECK(result.targetMapX == 3, "Countdown: local effect uses source X");
    CHECK(result.targetMapY == 4, "Countdown: local effect uses source Y");
    CHECK(result.targetCell == 1, "Countdown: local effect uses event cell");
    CHECK(result.sensorDisabled == 1, "Countdown: once-only disables only on dispatch");
}


/* ----------------------------------------------------------------
 *  Test F0730: wall projectile launcher C008 single explosion
 *  Source: TIMELINE.C F0247 lines 1068-1077, 1114-1123 and
 *  F0248 lines 1312-1316.
 * ---------------------------------------------------------------- */
static void test_wall_projectile_launcher_single_explosion(void) {
    struct DungeonSensor_Compat sensor;
    struct ProjectileLauncherContext_Compat ctx;
    struct ProjectileLauncherResult_Compat result;

    sensor = make_sensor(DM1_SENSOR_WALL_SINGLE_PROJ_LAUNCHER_EXPLOSION,
                         3, DM1_EFFECT_TOGGLE, 0, 1, 0, 0,
                         0, 0, 0, 0);
    sensor.localMultiple = (unsigned short)((4 << 8) | 55);
    memset(&ctx, 0, sizeof(ctx));
    ctx.randomBit = 1;
    ctx.newObjectThings[0] = THING_NONE;
    ctx.newObjectThings[1] = THING_NONE;

    F0730_SENSOR_EvaluateWallProjectileLauncherEvent_Compat(
        &sensor, 1, 10, 20, 1, &ctx, &result);

    CHECK(result.triggered == 1, "Launcher C008: matching wall event triggers");
    CHECK(result.sensorDisabled == 1, "Launcher C008: once-only disables after event");
    CHECK(result.launchSingleProjectile == 1, "Launcher C008: single launcher uses one projectile");
    CHECK(result.launchCount == 1, "Launcher C008: creates one projectile");
    CHECK(result.launches[0].associatedThing == (unsigned short)(DM1_THING_FIRST_EXPLOSION + 3),
          "Launcher C008: explosion thing comes from data + first explosion");
    CHECK(result.launches[0].mapX == 11 && result.launches[0].mapY == 20,
          "Launcher C008: launch square is one step in event cell direction");
    CHECK(result.launches[0].cell == 0, "Launcher C008: single projectile cell applies random bit");
    CHECK(result.launches[0].direction == 1, "Launcher C008: direction is event cell");
    CHECK(result.launches[0].kineticEnergy == 55, "Launcher C008: kinetic energy is localMultiple low byte");
    CHECK(result.launches[0].stepEnergy == 4, "Launcher C008: PC34 step energy is localMultiple high byte");
    CHECK(result.launches[0].attack == DM1_PROJECTILE_LAUNCHER_ATTACK,
          "Launcher C008: attack is fixed at 100");
}

/* ----------------------------------------------------------------
 *  Test F0730: wall projectile launcher C010 double explosion
 *  Source: TIMELINE.C F0247 lines 1073-1077, 1125-1130.
 * ---------------------------------------------------------------- */
static void test_wall_projectile_launcher_double_explosion(void) {
    struct DungeonSensor_Compat sensor;
    struct ProjectileLauncherContext_Compat ctx;
    struct ProjectileLauncherResult_Compat result;

    sensor = make_sensor(DM1_SENSOR_WALL_DOUBLE_PROJ_LAUNCHER_EXPLOSION,
                         7, DM1_EFFECT_TOGGLE, 0, 0, 0, 0,
                         0, 0, 0, 0);
    sensor.localMultiple = (unsigned short)((9 << 8) | 80);
    memset(&ctx, 0, sizeof(ctx));

    F0730_SENSOR_EvaluateWallProjectileLauncherEvent_Compat(
        &sensor, 0, 4, 4, 0, &ctx, &result);

    CHECK(result.launchCount == 2, "Launcher C010: double explosion creates two projectiles");
    CHECK(result.launchSingleProjectile == 0, "Launcher C010: double launcher does not randomize cell");
    CHECK(result.launches[0].associatedThing == (unsigned short)(DM1_THING_FIRST_EXPLOSION + 7),
          "Launcher C010: first projectile uses explosion thing");
    CHECK(result.launches[1].associatedThing == (unsigned short)(DM1_THING_FIRST_EXPLOSION + 7),
          "Launcher C010: second projectile uses same explosion thing");
    CHECK(result.launches[0].mapX == 4 && result.launches[0].mapY == 3,
          "Launcher C010: north-facing launcher moves to y-1");
    CHECK(result.launches[0].cell == 2 && result.launches[1].cell == 3,
          "Launcher C010: double cells are opposite and next cell");
    CHECK(result.launches[1].stepEnergy == 9, "Launcher C010: second projectile keeps step energy");
}

/* ----------------------------------------------------------------
 *  Test F0730: wall projectile launcher C007/C009 new objects
 *  Source: TIMELINE.C F0247 lines 1105-1115.
 * ---------------------------------------------------------------- */
static void test_wall_projectile_launcher_new_objects(void) {
    struct DungeonSensor_Compat sensor;
    struct ProjectileLauncherContext_Compat ctx;
    struct ProjectileLauncherResult_Compat result;
    unsigned short arrow = make_thing(THING_TYPE_WEAPON, 3, 0);

    sensor = make_sensor(DM1_SENSOR_WALL_DOUBLE_PROJ_LAUNCHER_NEW_OBJ,
                         12, DM1_EFFECT_TOGGLE, 0, 0, 0, 0,
                         0, 0, 0, 0);
    sensor.localMultiple = (unsigned short)((2 << 8) | 33);
    memset(&ctx, 0, sizeof(ctx));
    ctx.randomBit = 1;
    ctx.newObjectThings[0] = arrow;
    ctx.newObjectThings[1] = THING_NONE;

    F0730_SENSOR_EvaluateWallProjectileLauncherEvent_Compat(
        &sensor, 2, 8, 9, 2, &ctx, &result);

    CHECK(result.triggered == 1, "Launcher C009: matching event triggers");
    CHECK(result.launchCount == 1, "Launcher C009: missing second object collapses to one projectile");
    CHECK(result.launchSingleProjectile == 1, "Launcher C009: collapsed double uses single-launch cell randomization");
    CHECK(result.launches[0].associatedThing == arrow, "Launcher C009: uses first F0167 object");
    CHECK(result.launches[0].mapX == 8 && result.launches[0].mapY == 10,
          "Launcher C009: south-facing launcher moves to y+1");
    CHECK(result.launches[0].cell == 1, "Launcher C009: collapsed single cell includes random bit");
    CHECK(result.unlinkCount == 0, "Launcher C009: generated objects are not square unlinks");

    sensor.sensorType = DM1_SENSOR_WALL_SINGLE_PROJ_LAUNCHER_NEW_OBJ;
    sensor.onceOnly = 1;
    ctx.newObjectThings[0] = THING_NONE;
    memset(&result, 0, sizeof(result));
    F0730_SENSOR_EvaluateWallProjectileLauncherEvent_Compat(
        &sensor, 2, 8, 9, 2, &ctx, &result);
    CHECK(result.triggered == 1, "Launcher C007: event still matches with no generated object");
    CHECK(result.sensorDisabled == 1, "Launcher C007: once-only disables even when F0247 returns early");
    CHECK(result.launchCount == 0, "Launcher C007: no generated object means no projectile create");
}

/* ----------------------------------------------------------------
 *  Test F0730: wall projectile launcher C014/C015 square objects
 *  Source: TIMELINE.C F0247 lines 1079-1103.
 * ---------------------------------------------------------------- */
static void test_wall_projectile_launcher_square_objects(void) {
    struct DungeonSensor_Compat sensor;
    struct ProjectileLauncherContext_Compat ctx;
    struct ProjectileLauncherSquareThing_Compat things[4];
    struct ProjectileLauncherResult_Compat result;
    unsigned short ignoredSensor = make_thing(THING_TYPE_SENSOR, 1, 3);
    unsigned short firstObj = make_thing(THING_TYPE_WEAPON, 4, 0);
    unsigned short ignoredObj = make_thing(THING_TYPE_ARMOUR, 5, 2);
    unsigned short secondObj = make_thing(THING_TYPE_JUNK, 6, 3);

    things[0].thing = ignoredSensor; things[0].cell = 3; things[0].thingType = THING_TYPE_SENSOR;
    things[1].thing = firstObj; things[1].cell = 0; things[1].thingType = THING_TYPE_WEAPON;
    things[2].thing = ignoredObj; things[2].cell = 2; things[2].thingType = THING_TYPE_ARMOUR;
    things[3].thing = secondObj; things[3].cell = 3; things[3].thingType = THING_TYPE_JUNK;

    sensor = make_sensor(DM1_SENSOR_WALL_DOUBLE_PROJ_LAUNCHER_SQUARE_OBJ,
                         0, DM1_EFFECT_TOGGLE, 0, 0, 0, 0,
                         0, 0, 0, 0);
    sensor.localMultiple = (unsigned short)((6 << 8) | 44);
    memset(&ctx, 0, sizeof(ctx));
    ctx.squareThings = things;
    ctx.squareThingCount = 4;

    F0730_SENSOR_EvaluateWallProjectileLauncherEvent_Compat(
        &sensor, 3, 12, 6, 3, &ctx, &result);

    CHECK(result.launchCount == 2, "Launcher C015: two matching square objects create two projectiles");
    CHECK(result.unlinkCount == 2, "Launcher C015: selected square objects are unlinked");
    CHECK(result.unlinkThings[0] == firstObj && result.unlinkThings[1] == secondObj,
          "Launcher C015: square object selection follows thing-list order and cell filter");
    CHECK(result.launches[0].mapX == 11 && result.launches[0].mapY == 6,
          "Launcher C015: west-facing launcher moves to x-1");
    CHECK(result.launches[0].cell == 1 && result.launches[1].cell == 2,
          "Launcher C015: double square-object cells are opposite and next");

    sensor.sensorType = DM1_SENSOR_WALL_SINGLE_PROJ_LAUNCHER_SQUARE_OBJ;
    ctx.randomBit = 1;
    memset(&result, 0, sizeof(result));
    F0730_SENSOR_EvaluateWallProjectileLauncherEvent_Compat(
        &sensor, 3, 12, 6, 3, &ctx, &result);
    CHECK(result.launchCount == 1, "Launcher C014: single square-object launcher creates one projectile");
    CHECK(result.unlinkCount == 1 && result.unlinkThings[0] == firstObj,
          "Launcher C014: single square-object launcher unlinks one object");
    CHECK(result.launches[0].cell == 2, "Launcher C014: single square-object cell includes random bit");

    memset(&result, 0, sizeof(result));
    F0730_SENSOR_EvaluateWallProjectileLauncherEvent_Compat(
        &sensor, 0, 12, 6, 3, &ctx, &result);
    CHECK(result.triggered == 0, "Launcher C014: sensor cell must match wall event cell");
}

/* ----------------------------------------------------------------
 *  Test F0724: Effect dispatch resolution
 *  Source: F0272_SENSOR_TriggerEffect (MOVESENS.C line ~1154)
 * ---------------------------------------------------------------- */
static void test_effect_dispatch(void) {
    struct DungeonSensor_Compat sensor;
    struct SensorTriggerResult_Compat result;

    /* Remote sensor targeting a door square */
    sensor = make_sensor(1, 0, DM1_EFFECT_TOGGLE, 0, 0, 0, 5,
                         0, 6, 7, 0);

    memset(&result, 0, sizeof(result));
    F0724_SENSOR_ResolveEffectDispatch_Compat(&sensor, DM1_EFFECT_TOGGLE,
        DM1_SQUARE_DOOR, 2, 3, &result);
    CHECK(result.effectKind == SENSOR_EFFECT_TOGGLE_TARGET, "Dispatch: TOGGLE -> TOGGLE_TARGET");
    CHECK(result.targetEventType == DM1_EVENT_DOOR, "Dispatch: door -> EVENT_DOOR (10)");
    CHECK(result.targetMapX == 6, "Dispatch: target X from sensor");
    CHECK(result.targetMapY == 7, "Dispatch: target Y from sensor");
    CHECK(result.delayTicks == 5, "Dispatch: delay ticks from sensor value");

    /* Local sensor */
    sensor.localEffect = 1;
    sensor.localMultiple = DM1_EFFECT_TOGGLE;
    memset(&result, 0, sizeof(result));
    F0724_SENSOR_ResolveEffectDispatch_Compat(&sensor, DM1_EFFECT_SET,
        DM1_SQUARE_CORRIDOR, 2, 3, &result);
    CHECK(result.isLocal == 1, "Dispatch: local flag set");
    CHECK(result.effectKind == SENSOR_EFFECT_ROTATION, "Dispatch: local -> ROTATION");

    /* Once-only */
    sensor.localEffect = 0;
    sensor.onceOnly = 1;
    memset(&result, 0, sizeof(result));
    F0724_SENSOR_ResolveEffectDispatch_Compat(&sensor, DM1_EFFECT_SET,
        DM1_SQUARE_WALL, 2, 3, &result);
    CHECK(result.sensorDisabled == 1, "Dispatch: once-only -> disabled");
}


/* ----------------------------------------------------------------
 *  Test F0729: Wall AND/OR gate sensor C005 event handling
 *  Source: TIMELINE.C F0248 lines 1268-1309; DEFS.H M042/M043
 *  lines 1298-1299.
 * ---------------------------------------------------------------- */
static void test_wall_and_or_gate_event(void) {
    struct DungeonSensor_Compat sensor;
    struct SensorTriggerResult_Compat result;

    /* current=0001, reference=0011. SET on cell 1 makes current match. */
    sensor = make_sensor(DM1_SENSOR_WALL_AND_OR_GATE,
                         0x31, DM1_EFFECT_TOGGLE, 0, 0, 1, 0, 0, 6, 7, 2);
    F0730_SENSOR_EvaluateWallAndOrGateEvent_Compat(
        &sensor, 1, DM1_EFFECT_SET, DM1_SQUARE_WALL, 4, 5, &result);
    CHECK(result.triggered == 1, "Wall C005: SET matching bit triggers non-HOLD gate");
    CHECK(result.sensorDataAfter == 0x33, "Wall C005: low-nibble current mask updated");
    CHECK(result.gateCurrentMask == 0x3, "Wall C005: current mask is low nibble");
    CHECK(result.gateReferenceMask == 0x3, "Wall C005: reference mask is high nibble");
    CHECK(result.gateTriggerSetEffect == 1, "Wall C005: current==reference triggers set effect");
    CHECK(result.resolvedEffect == DM1_EFFECT_TOGGLE, "Wall C005: non-HOLD dispatches sensor effect");
    CHECK(result.targetMapX == 6, "Wall C005: target X comes from sensor remote target");
    CHECK(result.targetCell == 2, "Wall C005: wall targets preserve sensor target cell");

    /* TOGGLE clears an already-set bit, so current no longer matches. */
    sensor.sensorData = 0x33;
    memset(&result, 0, sizeof(result));
    F0730_SENSOR_EvaluateWallAndOrGateEvent_Compat(
        &sensor, 1, DM1_EFFECT_TOGGLE, DM1_SQUARE_WALL, 4, 5, &result);
    CHECK(result.triggered == 0, "Wall C005: non-HOLD does not dispatch when mask differs");
    CHECK(result.sensorDataAfter == 0x31, "Wall C005: TOGGLE clears active event-cell bit");
    CHECK(result.gateTriggerSetEffect == 0, "Wall C005: mismatch clears trigger-set flag");

    /* HOLD always dispatches SET/CLEAR from the comparison, after revert. */
    sensor.sensorData = 0x33;
    sensor.effect = DM1_EFFECT_HOLD;
    sensor.revertEffect = 1;
    memset(&result, 0, sizeof(result));
    F0730_SENSOR_EvaluateWallAndOrGateEvent_Compat(
        &sensor, 0, DM1_EFFECT_SET, DM1_SQUARE_DOOR, 4, 5, &result);
    CHECK(result.triggered == 1, "Wall C005 HOLD: dispatches even when reverted comparison is false");
    CHECK(result.resolvedEffect == DM1_EFFECT_CLEAR, "Wall C005 HOLD: false comparison resolves to CLEAR");
    CHECK(result.targetEventType == DM1_EVENT_DOOR, "Wall C005 HOLD: dispatch resolves target square event type");
    CHECK(result.targetCell == 0, "Wall C005 HOLD: non-wall targets force northwest cell");
}

/* ----------------------------------------------------------------
 *  Test F0731: Wall end-game sensor C018 event handling
 *  Source: TIMELINE.C F0248 lines 1317-1339; DEFS.H line 1283.
 * ---------------------------------------------------------------- */
static void test_wall_endgame_event(void) {
    struct DungeonSensor_Compat sensor;
    struct SensorTriggerResult_Compat result;

    sensor = make_sensor(DM1_SENSOR_WALL_END_GAME,
                         12, DM1_EFFECT_TOGGLE, 0, 1, 1, 3,
                         0, 6, 7, 2);

    F0731_SENSOR_EvaluateWallEndGameEvent_Compat(
        &sensor, 0, DM1_EFFECT_CLEAR, 3, &result);
    CHECK(result.triggered == 1, "Wall C018: event triggers end-game sensor");
    CHECK(result.effectKind == SENSOR_EFFECT_END_GAME, "Wall C018: reports END_GAME effect kind");
    CHECK(result.resolvedEffect == DM1_EFFECT_NONE, "Wall C018: ignores sensor remote effect");
    CHECK(result.sensorDisabled == 0, "Wall C018: once-only does not disable in F0248 branch");
    CHECK(result.endGameGameWon == 1, "Wall C018: marks game won");
    CHECK(result.endGameRestartGameAllowedCleared == 1, "Wall C018: clears restart permission on DM1 media branch");
    CHECK(result.endGamePresentationRequested == 1, "Wall C018: requests end-game presentation");
    CHECK(result.endGameDelayTicks == 180, "Wall C018: optional delay is 60 * sensor value");

    memset(&result, 0, sizeof(result));
    F0731_SENSOR_EvaluateWallEndGameEvent_Compat(
        &sensor, 2, DM1_EFFECT_SET, 1, &result);
    CHECK(result.triggered == 1, "Wall C018: unlike projectiles, mismatched event cell still triggers");

    sensor.sensorType = DM1_SENSOR_WALL_COUNTDOWN;
    memset(&result, 0, sizeof(result));
    F0731_SENSOR_EvaluateWallEndGameEvent_Compat(
        &sensor, 0, DM1_EFFECT_CLEAR, 0, &result);
    CHECK(result.triggered == 0, "Wall C018: other wall sensor types are skipped");
}

/* ----------------------------------------------------------------
 *  Test F0725: Process floor square with multiple sensors
 *  Source: F0276 outer loop
 * ---------------------------------------------------------------- */
static void test_process_floor_square(void) {
    struct SensorOnSquare_Compat sensors[SENSOR_ENUM_CAPACITY];
    struct DungeonSensor_Compat sensorData[3];
    struct FloorSensorContext_Compat ctx;
    struct SensorTriggerResultList_Compat results;

    memset(sensors, 0, sizeof(sensors));
    memset(sensorData, 0, sizeof(sensorData));

    /* Sensor 0: type 1 (theron), TOGGLE, remote (3,4) */
    sensorData[0] = make_sensor(1, 0, DM1_EFFECT_TOGGLE, 0, 0, 1, 0, 0, 3, 4, 0);
    /* Sensor 1: type 3 (party), SET, remote (5,6) */
    sensorData[1] = make_sensor(3, 0, DM1_EFFECT_SET, 0, 0, 0, 0, 0, 5, 6, 0);
    /* Sensor 2: type 7 (creature), TOGGLE - should NOT trigger for party */
    sensorData[2] = make_sensor(7, 0, DM1_EFFECT_TOGGLE, 0, 0, 0, 0, 0, 7, 8, 0);

    sensors[0].found = 1; sensors[0].sensorIndex = 0;
    sensors[1].found = 1; sensors[1].sensorIndex = 1;
    sensors[2].found = 1; sensors[2].sensorIndex = 2;

    memset(&ctx, 0, sizeof(ctx));
    ctx.thingType = DM1_TRIGGER_SOURCE_PARTY;
    ctx.isAddition = 1;
    ctx.partyChampionCount = 3;

    F0725_SENSOR_ProcessFloorSquare_Compat(sensors, 3, sensorData, 3, &ctx, &results);
    CHECK(results.count == 2, "Floor square: 2 of 3 sensors triggered (theron + party)");
    CHECK(results.results[0].targetMapX == 3, "Floor square: first result targets (3,4)");
    CHECK(results.results[1].targetMapX == 5, "Floor square: second result targets (5,6)");
}

/* ----------------------------------------------------------------
 *  Test F0726: Process wall click
 *  Source: F0275 outer loop
 * ---------------------------------------------------------------- */
static void test_process_wall_click(void) {
    struct SensorOnSquare_Compat sensors[SENSOR_ENUM_CAPACITY];
    struct DungeonSensor_Compat sensorData[2];
    struct WallSensorContext_Compat ctx;
    struct SensorTriggerResultList_Compat results;

    memset(sensors, 0, sizeof(sensors));
    memset(sensorData, 0, sizeof(sensorData));

    /* Sensor 0: click (type 1), TOGGLE */
    sensorData[0] = make_sensor(1, 0, DM1_EFFECT_TOGGLE, 0, 0, 1, 0, 0, 10, 11, 0);
    /* Sensor 1: launcher (type 7) -- should NOT trigger on click */
    sensorData[1] = make_sensor(7, 0, DM1_EFFECT_TOGGLE, 0, 0, 0, 0, 0, 0, 0, 0);

    sensors[0].found = 1; sensors[0].sensorIndex = 0;
    sensors[1].found = 1; sensors[1].sensorIndex = 1;

    memset(&ctx, 0, sizeof(ctx));
    ctx.cell = 0;
    ctx.leaderEmptyHanded = 1;
    ctx.leaderHandObjectType = -1;
    ctx.leaderIndex = 0;

    F0726_SENSOR_ProcessWallClick_Compat(sensors, 2, sensorData, 2, &ctx, &results);
    CHECK(results.count == 1, "Wall click: only 1 of 2 sensors triggered");
    CHECK(results.results[0].resolvedEffect == DM1_EFFECT_TOGGLE, "Wall click: TOGGLE effect");
    CHECK(results.results[0].targetMapX == 10, "Wall click: target X=10");

    /* F0275 C017 emits its self-unlink receipt only after its source predicate
     * passes. It remains behind C001 so the list-order/last-sensor gate is
     * exercised through the complete F0726 adapter. */
    sensorData[1] = make_sensor(
        DM1_SENSOR_WALL_CLICK_OBJ_REMOVED_REMOVE_SENSOR, 8,
        DM1_EFFECT_SET, 0, 0, 0, 0, 0, 12, 13, 0);
    ctx.leaderEmptyHanded = 0;
    ctx.leaderHandObjectType = 8;
    F0726_SENSOR_ProcessWallClick_Compat(sensors, 2, sensorData, 2, &ctx, &results);
    CHECK(results.count == 2, "Wall click C017: source matching sensors remain ordered");
    CHECK(results.results[1].sensorIndex == 1 &&
          results.results[1].sensorRemoveFromSquare == 1,
          "Wall click C017: F0726 carries the non-head unlink receipt");
}

/* ----------------------------------------------------------------
 *  Test F0726: wall click selects one cell and defers its rotation
 *  Source: MOVESENS.C:F0275 counts sensors per cell at 1368-1384,
 *  C011 schedules F0270 at 1429-1454, and F0271 applies the pending
 *  rotation after the full sensor scan at 1549.
 * ---------------------------------------------------------------- */
static void test_process_wall_click_local_rotation_value(void) {
    struct SensorOnSquare_Compat sensors[3];
    struct DungeonSensor_Compat data[3];
    struct WallSensorContext_Compat ctx;
    struct SensorTriggerResultList_Compat results;
    memset(sensors, 0, sizeof(sensors));
    memset(data, 0, sizeof(data));
    memset(&ctx, 0, sizeof(ctx));
    ctx.mapX = 24; ctx.mapY = 3; ctx.cell = 2;
    ctx.leaderIndex = 0; ctx.leaderHandObjectType = 197;
    ctx.squareHasObject = 1; ctx.squareObjectType = 28;
    for (int i = 0; i < 3; ++i) {
        sensors[i].found = 1; sensors[i].sensorIndex = i;
        sensors[i].cell = 2;
    }
    data[0] = make_sensor(0, 0, DM1_EFFECT_SET, 0, 0, 0, 0, 0, 0, 0, 0);
    data[1] = make_sensor(16, 27, DM1_EFFECT_SET, 0, 1, 0, 0, 1, 0, 0, 1);
    data[2] = make_sensor(17, 197, DM1_EFFECT_SET, 0, 0, 0, 0, 1, 0, 0, 0);
    /* Original Amalgam C000 -> C016 -> C017. F0270 stores the local
     * effect unchanged; F0271 rotates only for CLEAR/TOGGLE, never SET. */
    for (int effect = DM1_EFFECT_SET; effect <= DM1_EFFECT_TOGGLE; ++effect) {
        data[2].localMultiple = effect;
        F0726_SENSOR_ProcessWallClick_Compat(sensors, 3, data, 3, &ctx, &results);
        CHECK(results.count == 1 && results.results[0].sensorIndex == 2 &&
              results.results[0].sensorRemoveFromSquare,
              "Amalgam C017: only plasma consumer triggers before unlink");
        CHECK(results.rotationPending && results.rotationEffect == effect,
              "Amalgam C017: preserve SET/CLEAR/TOGGLE for deferred F0271");
    }
    /* F0275 schedules C011's implicit TOGGLE before F0272 dispatches
     * its local effect. The later SET must overwrite that pending value. */
    data[1] = make_sensor(11, 197, DM1_EFFECT_SET, 0, 0, 0, 0, 1, 0, 0, 0);
    F0726_SENSOR_ProcessWallClick_Compat(sensors, 2, data, 2, &ctx, &results);
    CHECK(results.count == 1 && results.rotationPending &&
          results.rotationEffect == DM1_EFFECT_SET,
          "C011: later local SET overrides its implicit TOGGLE");
    /* Across sensors, the final non-XP F0270 call wins as well. */
    data[0] = make_sensor(1, 0, DM1_EFFECT_SET, 0, 0, 0, 0, 1, 0, 0, 0);
    data[0].localMultiple = DM1_EFFECT_TOGGLE;
    data[1] = data[0]; data[1].localMultiple = DM1_EFFECT_SET;
    F0726_SENSOR_ProcessWallClick_Compat(sensors, 2, data, 2, &ctx, &results);
    CHECK(results.count == 2 && results.rotationEffect == DM1_EFFECT_SET,
          "Wall local effects: final SET cancels an earlier pending rotation");

    /* F0275 schedules the implicit C011 rotation only when its original
     * object predicate passes, before HOLD can turn the click into CLEAR. */
    memset(sensors, 0, sizeof(sensors));
    memset(data, 0, sizeof(data));
    sensors[0].found = 1; sensors[0].sensorIndex = 0; sensors[0].cell = 2;
    memset(&ctx, 0, sizeof(ctx));
    ctx.mapX = 24; ctx.mapY = 3; ctx.cell = 2;
    ctx.leaderIndex = 0; ctx.leaderEmptyHanded = 0;
    ctx.leaderHandObjectType = 196;
    data[0] = make_sensor(11, 197, DM1_EFFECT_HOLD,
                          0, 0, 0, 0, 0, 0, 0, 0);
    F0726_SENSOR_ProcessWallClick_Compat(sensors, 1, data, 1, &ctx, &results);
    CHECK(results.count == 1 &&
          results.results[0].resolvedEffect == DM1_EFFECT_CLEAR,
          "C011 HOLD mismatch: source still triggers the resolved CLEAR");
    CHECK(!results.rotationPending,
          "C011 HOLD mismatch: no pre-resolution implicit rotation");

    /* F0272 local effects happen after the conditional implicit call and
     * remain authoritative even when the C011 object predicate failed. */
    data[0].localEffect = 1;
    data[0].localMultiple = DM1_EFFECT_SET;
    F0726_SENSOR_ProcessWallClick_Compat(sensors, 1, data, 1, &ctx, &results);
    CHECK(results.count == 1 && results.rotationPending &&
          results.rotationEffect == DM1_EFFECT_SET,
          "C011 HOLD mismatch: explicit local SET is still preserved");

    /* Matching C011 inputs do schedule the ordinary source TOGGLE. */
    data[0] = make_sensor(11, 197, DM1_EFFECT_SET,
                          0, 0, 0, 0, 0, 0, 0, 0);
    ctx.leaderHandObjectType = 197;
    F0726_SENSOR_ProcessWallClick_Compat(sensors, 1, data, 1, &ctx, &results);
    CHECK(results.count == 1 && results.rotationPending &&
          results.rotationEffect == DM1_EFFECT_TOGGLE,
          "C011 matching object: implicit TOGGLE remains scheduled");

    data[0].revertEffect = 1;
    data[0].effect = DM1_EFFECT_HOLD;
    F0726_SENSOR_ProcessWallClick_Compat(sensors, 1, data, 1, &ctx, &results);
    CHECK(results.count == 1 &&
          results.results[0].resolvedEffect == DM1_EFFECT_CLEAR &&
          !results.rotationPending,
          "C011 reverted HOLD: matching object yields CLEAR without rotation");
    ctx.leaderHandObjectType = 196;
    data[0].effect = DM1_EFFECT_SET;
    F0726_SENSOR_ProcessWallClick_Compat(sensors, 1, data, 1, &ctx, &results);
    CHECK(results.count == 1 && results.rotationPending &&
          results.rotationEffect == DM1_EFFECT_TOGGLE,
          "C011 reverted predicate: different object schedules implicit TOGGLE");

    /* F0275 changes the hand as it goes: a key eaten by the first C004 is
     * gone for the second, and C002 then sees an empty hand. */
    {
        int types[2] = { 40, 41 };
        for (int i = 0; i < 2; ++i) {
            sensors[i].found = 1; sensors[i].sensorIndex = i; sensors[i].cell = 2;
        }
        ctx.leaderEmptyHanded = 0; ctx.leaderHandObjectType = 197;
        data[0] = make_sensor(4, 197, DM1_EFFECT_SET, 0, 0, 0, 0, 0, 1, 1, 0);
        data[1] = data[0];
        F0726_SENSOR_ProcessWallClick_Compat(sensors, 2, data, 2, &ctx, &results);
        CHECK(results.count == 1 && results.results[0].sensorIndex == 0,
              "C004 twice: one key opens one lock");
        data[1] = make_sensor(2, 0, DM1_EFFECT_SET, 0, 0, 0, 0, 0, 1, 1, 0);
        F0726_SENSOR_ProcessWallClick_Compat(sensors, 2, data, 2, &ctx, &results);
        CHECK(results.count == 1, "C004 then C002: the hand is empty by then");
        /* C013 takes one object, so the next C013 sees a full hand; with
         * the same type it puts the object back. */
        ctx.leaderEmptyHanded = 1; ctx.leaderHandObjectType = -1;
        ctx.cellObjectTypes = types; ctx.cellObjectTypeCount = 2;
        data[0] = make_sensor(13, 40, DM1_EFFECT_SET, 0, 0, 0, 0, 0, 1, 1, 0);
        data[1] = make_sensor(13, 41, DM1_EFFECT_SET, 0, 0, 0, 0, 0, 1, 1, 0);
        F0726_SENSOR_ProcessWallClick_Compat(sensors, 2, data, 2, &ctx, &results);
        CHECK(results.count == 1 && results.results[0].wallStorageObjectTaken,
              "C013 twice: only one object fits in the hand");
        data[1] = data[0];
        F0726_SENSOR_ProcessWallClick_Compat(sensors, 2, data, 2, &ctx, &results);
        CHECK(results.count == 2 && results.results[1].wallStorageObjectStored,
              "C013 twice, same type: the second stores it again");
        ctx.cellObjectTypes = NULL; ctx.cellObjectTypeCount = 0;
        ctx.leaderEmptyHanded = 0; ctx.leaderHandObjectType = 196;
        memset(sensors, 0, sizeof(sensors));
        sensors[0].found = 1; sensors[0].cell = 2;
    }

    /* C012 schedules its implicit toggle only for an initially empty hand.
     * HOLD can still yield a triggered CLEAR with a held object. */
    data[0] = make_sensor(12, 0, DM1_EFFECT_HOLD,
                          0, 0, 0, 0, 0, 0, 0, 0);
    ctx.leaderEmptyHanded = 0;
    F0726_SENSOR_ProcessWallClick_Compat(sensors, 1, data, 1, &ctx, &results);
    CHECK(results.count == 1 &&
          results.results[0].resolvedEffect == DM1_EFFECT_CLEAR,
          "C012 HOLD occupied hand: source still triggers the resolved CLEAR");
    CHECK(!results.rotationPending,
          "C012 HOLD occupied hand: no implicit rotation");

    data[0].effect = DM1_EFFECT_SET;
    ctx.leaderEmptyHanded = 1;
    ctx.leaderHandObjectType = -1;
    F0726_SENSOR_ProcessWallClick_Compat(sensors, 1, data, 1, &ctx, &results);
    CHECK(results.count == 1 && results.rotationPending &&
          results.rotationEffect == DM1_EFFECT_TOGGLE,
          "C012 empty hand: implicit TOGGLE remains scheduled");
}

static void test_process_wall_click_rotation_per_cell_deferred(void) {
    struct SensorOnSquare_Compat sensors[SENSOR_ENUM_CAPACITY];
    struct DungeonSensor_Compat sensorData[2];
    struct WallSensorContext_Compat ctx;
    struct SensorTriggerResultList_Compat results;

    memset(sensors, 0, sizeof(sensors));
    memset(sensorData, 0, sizeof(sensorData));

    sensorData[0] = make_sensor(11, 8, DM1_EFFECT_TOGGLE, 0, 0, 0, 0, 0, 4, 5, 0);
    sensorData[1] = make_sensor(1, 0, DM1_EFFECT_SET, 0, 0, 0, 0, 0, 6, 7, 0);

    sensors[0].found = 1; sensors[0].sensorIndex = 0; sensors[0].cell = 0;
    sensors[1].found = 1; sensors[1].sensorIndex = 1; sensors[1].cell = 1;

    memset(&ctx, 0, sizeof(ctx));
    ctx.mapX = 12;
    ctx.mapY = 9;
    ctx.cell = 0;
    ctx.leaderEmptyHanded = 0;
    ctx.leaderHandObjectType = 8;
    ctx.leaderIndex = 0;

    F0726_SENSOR_ProcessWallClick_Compat(sensors, 2, sensorData, 2, &ctx, &results);
    CHECK(results.count == 1, "Wall rotate: only sensors on the clicked cell are evaluated");
    CHECK(results.results[0].sensorIndex == 0, "Wall rotate: C011 result remains first");
    CHECK(results.rotationPending == 1, "Wall rotate: rotation pending");
    CHECK(results.rotationEffect == DM1_EFFECT_TOGGLE, "Wall rotate: deferred rotation effect is TOGGLE");
    CHECK(results.rotationMapX == 12, "Wall rotate: rotation source X preserved");
    CHECK(results.rotationMapY == 9, "Wall rotate: rotation source Y preserved");
    CHECK(results.rotationCell == 0, "Wall rotate: rotation cell preserved");
    CHECK(results.rotationDeferredUntilAfterResultCount == 1, "Wall rotate: rotation is scheduled after triggering sensor");
}

/* ----------------------------------------------------------------
 *  Test F0722: Floor sensor — version checker
 *  Source: F0276 case C009
 * ---------------------------------------------------------------- */
static void test_floor_version_checker(void) {
    struct DungeonSensor_Compat sensor;
    struct FloorSensorContext_Compat ctx;
    struct SensorTriggerResult_Compat result;
    static const int limits[] = {14, 20, 21, 30, 31, 33, 34, 35, 36};
    size_t i;

    /* data=20 -> version <= 20 -> triggers for DM1 V1 */
    sensor = make_sensor(9, 20, DM1_EFFECT_SET, 0, 0, 0, 0, 0, 1, 1, 0);

    memset(&ctx, 0, sizeof(ctx));
    ctx.thingType = DM1_TRIGGER_SOURCE_PARTY;
    ctx.isAddition = 1;
    ctx.partyOnSquare = 0;

    F0722_SENSOR_EvaluateFloor_Compat(&sensor, &ctx, &result);
    CHECK(result.triggered == 1, "Version checker: data=20 triggers for V1 (<=20)");

    /* data=21 -> version > 20 -> does NOT trigger */
    sensor.sensorData = 21;
    memset(&result, 0, sizeof(result));
    F0722_SENSOR_EvaluateFloor_Compat(&sensor, &ctx, &result);
    CHECK(result.triggered == 0, "Version checker: data=21 does NOT trigger for V1");

    ctx.editionPolicyBound = 1;
    ctx.floorC009Supported = 1;
    for (i = 0; i < sizeof(limits) / sizeof(limits[0]); ++i) {
        ctx.floorC009VersionLimit = limits[i];
        sensor.sensorData = (unsigned short)limits[i];
        F0722_SENSOR_EvaluateFloor_Compat(&sensor, &ctx, &result);
        CHECK(result.triggered == 1, "Version checker: admitted edition threshold triggers");
        sensor.sensorData = (unsigned short)(limits[i] + 1);
        F0722_SENSOR_EvaluateFloor_Compat(&sensor, &ctx, &result);
        CHECK(result.triggered == 0, "Version checker: above edition threshold is rejected");
    }
    ctx.floorC009Supported = 0;
    F0722_SENSOR_EvaluateFloor_Compat(&sensor, &ctx, &result);
    CHECK(result.triggered == 0, "Version checker: editions without MEDIA278 skip C009");
}

static void test_floor_sensor_edition_policy(void) {
    struct Dm1SensorEditionPolicy_Compat policy;
    struct DungeonSensor_Compat sensor;
    struct FloorSensorContext_Compat ctx;
    struct SensorTriggerResult_Compat result;
    static const char* const admittedGraphics[] = {
        "c10c512f63461ebe79b5ac365115b61b",
        "edf47d7da5de8184604d6d80477ef01f",
        "fa6b1aa29e191418713bf2cda93d962e",
        "f934d97e43e1ba6e5159839acbcd0611",
        "b3cfd84e44cdf07ce2eeba47e87f772b",
        "7eee396993745e8af212f44d75ff6c1a",
        "5095a13692702235d2e74f6b2b1367a9",
        "9ce2eaf7a9e78620e3f17594437caffa",
        "2bdc5f431f84c0ece738f54dbd787c3b",
        "0d7af44dd14f383464288abdcec76afc",
        "6a2f135b53c2220f0251fa103e2a6e7e",
        "dd373954b3fb127db7387946131ea322",
        "0679e39da9dcc2e855cb33c6c64ddcb5",
        "b35931b55db649a1bd2d415b61b29801",
        "7f9458e4a3972d06e649a6fa85a7f34b",
        "491ca939f9abb33ceeb26619b841fe91",
        "1045a36952e64eb2bc7b4c7b2965b112"
    };
    size_t editionIndex;

    {
        /* Independent original English FIRES12253-12278 effect switch;
         * I34M/Amiga3.6 additionally follow MEDIA716 source selection.
         * These are policy vectors, not original-media campaign evidence. */
        static const struct { const char* md5; int byEffect; } cases[] = {
            {"fa6b1aa29e191418713bf2cda93d962e", 1},
            {"f934d97e43e1ba6e5159839acbcd0611", 1},
            {"7f9458e4a3972d06e649a6fa85a7f34b", 1},
            {"1045a36952e64eb2bc7b4c7b2965b112", 0},
            {"b3cfd84e44cdf07ce2eeba47e87f772b", 0},
            {"c10c512f63461ebe79b5ac365115b61b", 0}
        };
        static const int effects[3] = {DM1_EFFECT_SET, DM1_EFFECT_CLEAR, DM1_EFFECT_TOGGLE};
        static const int priorities[3] = {1, 3, 2};
        for (size_t i = 0; i < sizeof(cases)/sizeof(cases[0]); ++i) {
            struct Dm1SensorEditionPolicy_Compat resolved = {0};
            CHECK(DM1_V1_SensorEditionPolicy_ResolveGraphicsMd5_Compat(cases[i].md5, &resolved) == 1 &&
                  resolved.f0268PriorityByEffect == cases[i].byEffect,
                  "Original/source F0268 policy selects IBM PC/Amiga separately from Apple IIGS/ST/FM Towns");
            for (int e = 0; e < 3; ++e) {
                int actual = -1;
                int expected = cases[i].byEffect ? priorities[e] : 0;
                CHECK(DM1_V1_F0268_EventPriority_Compat(effects[e], resolved.f0268PriorityByEffect, &actual) == 1 &&
                      actual == expected,
                      "Graphics-bound F0268 matches independent SET1/CLEAR3/TOGGLE2 or legacy zero vector");
            }
            if (i < 2) {
                /* Original English FIRES12d23..12e64 binds the raw Data
                 * to <=34; I34M additionally follows MEDIA707 source.
                 * Exercise the actual resolved profile, not a literal
                 * context limit detached from graphics identity. */
                static const unsigned short data[3] = {21, 34, 35};
                static const int triggers[3] = {1, 1, 0};
                struct FloorSensorContext_Compat versionContext = {0};
                CHECK(resolved.floorC009VersionLimit == 34 && resolved.floorC009Supported == 1,
                      "DOS PC3.4 resolved C009 profile uses original/source threshold34");
                versionContext.thingType = DM1_TRIGGER_SOURCE_PARTY;
                versionContext.isAddition = 1;
                versionContext.editionPolicyBound = 1;
                versionContext.floorC009Supported = resolved.floorC009Supported;
                versionContext.floorC009VersionLimit = resolved.floorC009VersionLimit;
                for (int v = 0; v < 3; ++v) {
                    struct DungeonSensor_Compat versionSensor =
                        make_sensor(DM1_SENSOR_FLOOR_VERSION_CHECKER, data[v], DM1_EFFECT_SET,
                                    0, 0, 0, 0, 0, 1, 1, 0);
                    struct SensorTriggerResult_Compat versionResult = {0};
                    F0722_SENSOR_EvaluateFloor_Compat(&versionSensor, &versionContext, &versionResult);
                    CHECK(versionResult.triggered == triggers[v],
                          "Identity-bound DOS C009 accepts21/34 and rejects35");
                }
            }
        }
    }

    CHECK(DM1_V1_SensorEditionPolicy_ResolveGraphicsMd5_Compat(
              "b3cfd84e44cdf07ce2eeba47e87f772b", &policy) == 1 &&
              policy.floorC009Supported == 0 &&
              policy.floorC005PartyTypeFix == 0,
          "Edition policy: Atari ST 1.x excludes C009 and retains old C005 path");
    CHECK(DM1_V1_SensorEditionPolicy_ResolveGraphicsMd5_Compat(
              "b35931b55db649a1bd2d415b61b29801", &policy) == 1 &&
              policy.floorC009Supported == 1 &&
              policy.floorC009VersionLimit == 21 &&
              policy.floorC005PartyTypeFix == 0,
          "Edition policy: Amiga 2.1 uses MEDIA342 limit and legacy C005");
    CHECK(DM1_V1_SensorEditionPolicy_ResolveGraphicsMd5_Compat(
              "7f9458e4a3972d06e649a6fa85a7f34b", &policy) == 1 &&
              policy.floorC009Supported == 1 &&
              policy.floorC009VersionLimit == 36 &&
              policy.floorC005PartyTypeFix == 1 &&
              policy.f0268PriorityByEffect == 1,
          "Edition policy: Amiga 3.6 uses MEDIA744 and MEDIA716 sensor rules");
    CHECK(DM1_V1_SensorEditionPolicy_ResolveGraphicsMd5_Compat(
              "1045a36952e64eb2bc7b4c7b2965b112", &policy) == 1 &&
              policy.floorC009VersionLimit == 34 &&
              policy.floorC005PartyTypeFix == 1 &&
              policy.f0268PriorityByEffect == 0,
          "Edition policy: Apple IIGS retains its existing floor policy and zero F0268 priority");
    {
        int priority = -1;
        CHECK(DM1_V1_F0268_EventPriority_Compat(
                  DM1_EFFECT_SET, 1, &priority) == 1 && priority == 1,
              "MEDIA716 F0268 SET receives priority 1");
        CHECK(DM1_V1_F0268_EventPriority_Compat(
                  DM1_EFFECT_CLEAR, 1, &priority) == 1 && priority == 3,
              "MEDIA716 F0268 CLEAR receives priority 3");
        CHECK(DM1_V1_F0268_EventPriority_Compat(
                  DM1_EFFECT_TOGGLE, 1, &priority) == 1 && priority == 2,
              "MEDIA716 F0268 TOGGLE receives priority 2");
        CHECK(DM1_V1_F0268_EventPriority_Compat(
                  DM1_EFFECT_CLEAR, 0, &priority) == 1 && priority == 0,
              "other editions keep F0268 priority zero");
        CHECK(DM1_V1_F0268_EventPriority_Compat(
                  DM1_EFFECT_HOLD, 1, &priority) == 0,
              "unresolved F0268 HOLD cannot be assigned a priority");
    }
    CHECK(DM1_V1_SensorEditionPolicy_ResolveGraphicsMd5_Compat(
              "not-an-admitted-edition", &policy) == 0,
          "Edition policy: unknown graphics identity does not resolve");
    for (editionIndex = 0;
         editionIndex < sizeof(admittedGraphics) / sizeof(admittedGraphics[0]);
         ++editionIndex) {
        CHECK(DM1_V1_SensorEditionPolicy_ResolveGraphicsMd5_Compat(
                  admittedGraphics[editionIndex], &policy) == 1,
              "Edition policy: every M12-supported DM1 graphics identity resolves");
    }

    sensor = make_sensor(DM1_SENSOR_FLOOR_PARTY_ON_STAIRS, 0,
                         DM1_EFFECT_SET, 0, 0, 0, 0, 0, 1, 1, 0);
    memset(&ctx, 0, sizeof(ctx));
    ctx.thingType = DM1_TRIGGER_SOURCE_PARTY;
    ctx.squareType = DM1_SQUARE_STAIRS;
    ctx.isAddition = 1;
    ctx.editionPolicyBound = 1;
    ctx.floorC005PartyTypeFix = 0;
    F0722_SENSOR_EvaluateFloor_Compat(&sensor, &ctx, &result);
    CHECK(result.triggered == 0, "C005: legacy wrong-variable edition does not trigger");
    ctx.floorC005PartyTypeFix = 1;
    F0722_SENSOR_EvaluateFloor_Compat(&sensor, &ctx, &result);
    CHECK(result.triggered == 1, "C005: corrected edition tests the party and stairs square");
}

/* ----------------------------------------------------------------
 *  Test F0722: Floor sensor — disabled sensor
 *  Source: F0276: if (M039_TYPE == C000_SENSOR_DISABLED) goto skip
 * ---------------------------------------------------------------- */
static void test_floor_disabled(void) {
    struct DungeonSensor_Compat sensor;
    struct FloorSensorContext_Compat ctx;
    struct SensorTriggerResult_Compat result;

    sensor = make_sensor(0, 0, DM1_EFFECT_TOGGLE, 0, 0, 0, 0, 0, 0, 0, 0);

    memset(&ctx, 0, sizeof(ctx));
    ctx.thingType = DM1_TRIGGER_SOURCE_PARTY;
    ctx.isAddition = 1;

    F0722_SENSOR_EvaluateFloor_Compat(&sensor, &ctx, &result);
    CHECK(result.triggered == 0, "Disabled sensor: never triggers");
}

/* ----------------------------------------------------------------
 *  Test F0722: Floor sensor — group generator skipped
 *  Source: F0276 case C006 -> goto skip
 * ---------------------------------------------------------------- */
static void test_floor_group_generator_skipped(void) {
    struct DungeonSensor_Compat sensor;
    struct FloorSensorContext_Compat ctx;
    struct SensorTriggerResult_Compat result;

    sensor = make_sensor(6, 0, DM1_EFFECT_TOGGLE, 0, 0, 0, 0, 0, 0, 0, 0);

    memset(&ctx, 0, sizeof(ctx));
    ctx.thingType = DM1_TRIGGER_SOURCE_PARTY;
    ctx.isAddition = 1;

    F0722_SENSOR_EvaluateFloor_Compat(&sensor, &ctx, &result);
    CHECK(result.triggered == 0, "Group generator: skipped in floor processing");
}

/* ReDMCSB F0276 C004 fires when an object of the sensor's type is added to
 * or removed from a floor square, provided no matching object was already
 * there. The M11 caller owns the chain mutation; this tests the bounded
 * PC34 effect adapter around that mutation. */
static void test_object_floor_change_runtime(void) {
    struct DungeonDatState_Compat dungeon;
    struct DungeonMapDesc_Compat map;
    struct DungeonMapTiles_Compat tiles;
    struct DungeonThings_Compat things;
    struct DungeonWeapon_Compat weapons[3];
    struct DungeonSensor_Compat sensors[1];
    unsigned char square = (unsigned char)((DUNGEON_ELEMENT_CORRIDOR << 5) |
                                            DUNGEON_SQUARE_MASK_THING_LIST);
    /* DUNGEON.C G0237: torches have raw subtype2/F0032 type4, independent
     * of lit/charge state. A dagger has subtype8/F0032 type32. */
    unsigned char weaponRaw[12] = {
        0xfe, 0xff, 2, 0x90, 0xfe, 0xff, 2, 0, 0xfe, 0xff, 8, 0
    };
    unsigned char originalRaw[sizeof(weaponRaw)];
    struct DungeonWeapon_Compat originalWeapons[3];
    unsigned short sft[1] = { make_thing(THING_TYPE_SENSOR, 0, 0) };
    unsigned short object = make_thing(THING_TYPE_WEAPON, 0, 0);
    unsigned short sameType = make_thing(THING_TYPE_WEAPON, 1, 0);
    unsigned short differentType = make_thing(THING_TYPE_WEAPON, 2, 0);
    struct SensorEffectList_Compat effects;

    memset(&dungeon, 0, sizeof(dungeon));
    memset(&map, 0, sizeof(map));
    memset(&tiles, 0, sizeof(tiles));
    memset(&things, 0, sizeof(things));
    memset(weapons, 0, sizeof(weapons));
    memset(sensors, 0, sizeof(sensors));
    map.width = map.height = 1;
    tiles.squareData = &square;
    tiles.squareCount = 1;
    dungeon.header.mapCount = 1;
    dungeon.maps = &map;
    dungeon.tiles = &tiles;
    dungeon.loaded = dungeon.tilesLoaded = 1;
    things.loaded = 1;
    things.squareFirstThings = sft;
    things.squareFirstThingCount = 1;
    things.sensors = sensors;
    things.sensorCount = 1;
    things.weapons = weapons;
    things.weaponCount = things.thingCounts[THING_TYPE_WEAPON] = 3;
    things.rawThingData[THING_TYPE_WEAPON] = weaponRaw;
    for (int i = 0; i < 3; ++i) {
        weapons[i].next = THING_ENDOFLIST;
        weapons[i].type = weaponRaw[i * 4 + 2];
    }
    weapons[0].chargeCount = 4;
    weapons[0].lit = 1;
    memcpy(originalRaw, weaponRaw, sizeof(originalRaw));
    memcpy(originalWeapons, weapons, sizeof(originalWeapons));
    sensors[0] = make_sensor(DM1_SENSOR_FLOOR_OBJECT, 4,
                             DM1_EFFECT_TOGGLE, 0, 0, 1, 0,
                             0, 0, 0, 0);
    sensors[0].next = object;

    CHECK(F0276_SENSOR_ProcessObjectFloorChange_Compat(
              &dungeon, &things, 0, 0, 0, object, 1, &effects) == 1 &&
              effects.count == 1 &&
              effects.effects[0].kind == SENSOR_EFFECT_TOGGLE_REMOTE &&
              effects.effects[0].textIndex == DM1_EFFECT_TOGGLE &&
              effects.effects[0].sourceAudible == 1,
          "F0276 C004 add: a lit torch matches base F0032 type4 and keeps audible receipt");
    CHECK(F0276_SENSOR_ProcessObjectFloorChangeWithParty_Compat(
              &dungeon, &things, 0, 0, 0, object, 1, 1, &effects) == 1 &&
              effects.count == 1,
          "F0276 C004 object-type gate remains independent of party occupancy");
    CHECK(F0276_SENSOR_ProcessObjectFloorChange_Compat(
              &dungeon, &things, 0, 0, 0, differentType, 1, &effects) == 1 &&
              effects.count == 0,
          "F0276 C004 add: actual dagger type32 does not match torch type4");

    /* After unlink, the sensor remains the square-chain head. */
    sensors[0].next = THING_ENDOFLIST;
    sensors[0].revertEffect = 1;
    CHECK(F0276_SENSOR_ProcessObjectFloorChange_Compat(
              &dungeon, &things, 0, 0, 0, object, 0, &effects) == 1 &&
              effects.count == 1 && effects.effects[0].textIndex == DM1_EFFECT_TOGGLE,
          "F0276 C004 remove: source RevertEffect inverts removal before TOGGLE");
    sensors[0].revertEffect = 0;
    sensors[0].effect = DM1_EFFECT_HOLD;
    CHECK(F0276_SENSOR_ProcessObjectFloorChange_Compat(
              &dungeon, &things, 0, 0, 0, object, 1, &effects) == 1 &&
              effects.count == 1 && effects.effects[0].textIndex == DM1_EFFECT_SET,
          "F0276 C004 HOLD: first matching addition sets target");
    CHECK(F0276_SENSOR_ProcessObjectFloorChange_Compat(
              &dungeon, &things, 0, 0, 0, object, 0, &effects) == 1 &&
              effects.count == 1 && effects.effects[0].textIndex == DM1_EFFECT_CLEAR,
          "F0276 C004 HOLD: last matching removal clears target");

    /* Same base F0032 identity suppresses both operations even when the
     * existing torch has a different dynamic icon (unlit/uncharged). */
    sensors[0].next = sameType;
    CHECK(F0276_SENSOR_ProcessObjectFloorChange_Compat(
              &dungeon, &things, 0, 0, 0, object, 1, &effects) == 1 && effects.count == 0,
          "F0276 C004 HOLD: existing same-type torch suppresses another addition");
    CHECK(F0276_SENSOR_ProcessObjectFloorChange_Compat(
              &dungeon, &things, 0, 0, 0, object, 0, &effects) == 1 && effects.count == 0,
          "F0276 C004 HOLD: remaining same-type torch suppresses removal CLEAR");
    sensors[0].next = differentType;
    CHECK(F0276_SENSOR_ProcessObjectFloorChange_Compat(
              &dungeon, &things, 0, 0, 0, object, 0, &effects) == 1 &&
              effects.count == 1 && effects.effects[0].textIndex == DM1_EFFECT_CLEAR,
          "F0276 C004 HOLD: a remaining different-type dagger does not retain the torch gate");
    CHECK(memcmp(originalRaw, weaponRaw, sizeof(originalRaw)) == 0 &&
              memcmp(originalWeapons, weapons, sizeof(originalWeapons)) == 0,
          "F0276 C004 evaluation preserves all original raw payloads and typed object records");

    /* MOVESENS.C F0276:1666-1669 skips a C001 pass when the party is
     * already an occupant, for both normal and inverted HOLD. Removing
     * the final object beneath a party must not release its weight. */
    sensors[0].sensorType = DM1_SENSOR_FLOOR_THERON_PARTY_CREATURE_OBJECT;
    sensors[0].sensorData = 0;
    sensors[0].next = THING_ENDOFLIST;
    for (int inverted = 0; inverted < 2; ++inverted) {
        sensors[0].revertEffect = inverted;
        for (int addition = 0; addition < 2; ++addition) {
            CHECK(F0276_SENSOR_ProcessObjectFloorChangeWithParty_Compat(
                      &dungeon, &things, 0, 0, 0, object, addition, 1, &effects) == 1 &&
                      effects.count == 0,
                  "F0276 C001 HOLD existing party suppresses object add/remove");
            CHECK(F0276_SENSOR_ProcessObjectFloorChangeWithParty_Compat(
                      &dungeon, &things, 0, 0, 0, object, addition, 0, &effects) == 1 &&
                      effects.count == 1 && effects.effects[0].textIndex ==
                          ((addition ^ inverted) ? DM1_EFFECT_SET : DM1_EFFECT_CLEAR),
                  "F0276 C001 HOLD absent party retains exact addition/revert effect");
        }
    }

    /* MOVESENS.C F0276:1640-1648/1758-1785 uses only the changed wall
     * cell and its object add/remove gates, never F0275 click/key locks. */
    {
        struct SensorTriggerResultList_Compat results;
        unsigned short wallObject = make_thing(THING_TYPE_WEAPON, 0, 2);
        square = DUNGEON_SQUARE_MASK_THING_LIST; /* WALL */
        sft[0] = make_thing(THING_TYPE_SENSOR, 0, 2);
        sensors[0].sensorType = DM1_SENSOR_WALL_ORNAMENT_CLICK_WITH_ANY_OBJECT;
        sensors[0].sensorData = 4;
        for (int inverted = 0; inverted < 2; ++inverted) {
            sensors[0].revertEffect = inverted;
            for (int addition = 0; addition < 2; ++addition) {
                CHECK(F0276_SENSOR_EvaluateObjectChangeWithParty_Compat(
                          &dungeon,&things,0,0,0,wallObject,addition,0,&results) &&
                          results.count == 1 && results.results[0].resolvedEffect ==
                              ((addition ^ inverted) ? DM1_EFFECT_SET : DM1_EFFECT_CLEAR),
                      "F0276 wall C002 matches F0032 and resolves source HOLD/revert on add/remove");
            }
        }
        sensors[0].revertEffect = 0;
        CHECK(F0276_SENSOR_EvaluateObjectChangeWithParty_Compat(
                  &dungeon,&things,0,0,0,make_thing(THING_TYPE_WEAPON,0,3),1,0,&results) && !results.count,
              "F0276 wall sensors on another cell do not trigger");
        sensors[0].next = make_thing(THING_TYPE_WEAPON,1,2);
        CHECK(F0276_SENSOR_EvaluateObjectChangeWithParty_Compat(
                  &dungeon,&things,0,0,0,wallObject,0,0,&results) && !results.count,
              "F0276 wall C002 retains weight of same-type object in its cell");
        sensors[0].next = make_thing(THING_TYPE_WEAPON,1,1);
        CHECK(F0276_SENSOR_EvaluateObjectChangeWithParty_Compat(
                  &dungeon,&things,0,0,0,wallObject,0,0,&results) && results.count == 1,
              "F0276 wall census ignores an object in another cell");
        sensors[0].next = THING_ENDOFLIST;
        sensors[0].sensorType = DM1_SENSOR_WALL_ORNAMENT_CLICK_WITH_SPECIFIC_OBJECT;
        CHECK(F0276_SENSOR_EvaluateObjectChangeWithParty_Compat(
                  &dungeon,&things,0,0,0,wallObject,1,0,&results) && !results.count,
              "F0276 wall C003 excludes its named F0032 type");
        sensors[0].sensorData = 32;
        CHECK(F0276_SENSOR_EvaluateObjectChangeWithParty_Compat(
                  &dungeon,&things,0,0,0,wallObject,1,0,&results) && results.count == 1,
              "F0276 wall C003 accepts a different F0032 type");
        sensors[0].next = make_thing(THING_TYPE_WEAPON,2,2);
        CHECK(F0276_SENSOR_EvaluateObjectChangeWithParty_Compat(
                  &dungeon,&things,0,0,0,wallObject,1,0,&results) && !results.count,
              "F0276 wall C003 is suppressed by an existing different-type object");
        sensors[0].next = THING_ENDOFLIST;
        sensors[0].sensorType = DM1_SENSOR_WALL_ORNAMENT_CLICK_WITH_SPECIFIC_OBJECT_REMOVED;
        CHECK(F0276_SENSOR_EvaluateObjectChangeWithParty_Compat(
                  &dungeon,&things,0,0,0,wallObject,1,0,&results) && !results.count,
              "F0276 object placement does not activate a F0275 C004 key lock");
        sensors[0].sensorType = DM1_SENSOR_WALL_ORNAMENT_CLICK_WITH_ANY_OBJECT;
        sensors[0].sensorData = 4;sensors[0].localEffect = 1;
        sensors[0].localMultiple = DM1_EFFECT_TOGGLE;
        CHECK(F0276_SENSOR_EvaluateObjectChangeWithParty_Compat(
                  &dungeon,&things,0,0,0,wallObject,1,0,&results) && results.count == 1 &&
                  results.rotationPending && results.rotationCell == -1 &&
                  results.results[0].targetCell == -1,
              "F0276 wall object local effect passes source CM1_CELL_ANY to F0272/F0271");
        CHECK(!memcmp(originalRaw,weaponRaw,sizeof(originalRaw)) &&
                  !memcmp(originalWeapons,weapons,sizeof(originalWeapons)),
              "shared wall object evaluator preserves actual raw/typed item records");
    }
}

/* Isolate local-square indexing from object-type matching: C001 does not
 * compare object types. The global SFT index1 points at a WALL byte in the
 * local tile array, while the actual local index0 is a floor. F0276 must
 * therefore retain CELL_ANY despite different object/sensor cell bits. */
static void test_object_floor_change_uses_map_local_square(void) {
    struct DungeonDatState_Compat dungeon;
    struct DungeonMapDesc_Compat maps[2];
    struct DungeonMapTiles_Compat tiles[2];
    struct DungeonThings_Compat things;
    struct DungeonWeapon_Compat weapon;
    struct DungeonSensor_Compat sensors[2];
    struct SensorEffectList_Compat effects;
    unsigned char prefixSquare = 0x30;
    unsigned char squares[4] = {0x30, 0x00, 0x20, 0x20};
    unsigned char rawWeapon[4] = {0xfe, 0xff, 2, 0};
    unsigned char originalRaw[4];
    unsigned short object = make_thing(THING_TYPE_WEAPON, 0, 2);
    unsigned short sft[2] = {
        make_thing(THING_TYPE_SENSOR, 1, 0), make_thing(THING_TYPE_SENSOR, 0, 0)
    };
    memset(&dungeon, 0, sizeof(dungeon));
    memset(maps, 0, sizeof(maps));
    memset(tiles, 0, sizeof(tiles));
    memset(&things, 0, sizeof(things));
    memset(&weapon, 0, sizeof(weapon));
    memset(sensors, 0, sizeof(sensors));
    maps[0].width = maps[0].height = 1;
    maps[1].width = maps[1].height = 2;
    tiles[0].squareData = &prefixSquare;
    tiles[0].squareCount = 1;
    tiles[1].squareData = squares;
    tiles[1].squareCount = 4;
    dungeon.header.mapCount = 2;
    dungeon.maps = maps;
    dungeon.tiles = tiles;
    dungeon.loaded = dungeon.tilesLoaded = 1;
    things.loaded = 1;
    things.squareFirstThings = sft;
    things.squareFirstThingCount = 2;
    things.sensors = sensors;
    things.sensorCount = 2;
    things.weapons = &weapon;
    things.weaponCount = things.thingCounts[THING_TYPE_WEAPON] = 1;
    things.rawThingData[THING_TYPE_WEAPON] = rawWeapon;
    weapon.next = THING_ENDOFLIST;
    weapon.type = 2;
    sensors[0] = make_sensor(DM1_SENSOR_FLOOR_THERON_PARTY_CREATURE_OBJECT, 0,
                             DM1_EFFECT_SET, 0, 0, 0, 0, 1, 0, 0, 0);
    sensors[0].localMultiple = DM1_EFFECT_ADD_300XP_STEAL_SKILL;
    sensors[0].next = object;
    sensors[1].next = THING_ENDOFLIST; /* Disabled source on the preceding map. */
    memcpy(originalRaw, rawWeapon, sizeof(originalRaw));

    CHECK(F0276_SENSOR_ProcessObjectFloorChange_Compat(
              &dungeon, &things, 1, 0, 0, object, 1, &effects) == 1 &&
              effects.count == 1 && effects.effects[0].kind == SENSOR_EFFECT_LOCAL_STEAL_XP &&
              effects.effects[0].destMapIndex == 1 &&
              effects.effects[0].destMapX == 0 && effects.effects[0].destMapY == 0 &&
              effects.effects[0].destCell == -1,
          "F0276 floor cell uses local map byte, not the global compact SFT index");
    {
        const int invalid[][3] = {{-1,0,0},{2,0,0},{1,-1,0},{1,2,0},{1,0,-1},{1,0,2}};
        for (size_t i = 0; i < sizeof(invalid)/sizeof(invalid[0]); ++i) {
            memset(&effects, 0xa5, sizeof(effects));
            CHECK(F0276_SENSOR_ProcessObjectFloorChange_Compat(
                      &dungeon, &things, invalid[i][0], invalid[i][1], invalid[i][2],
                      object, 1, &effects) == 0 && effects.count == 0,
                  "F0276 invalid map coordinates fail closed and clear stale effects");
        }
    }
    tiles[1].squareCount = 3;
    CHECK(F0276_SENSOR_ProcessObjectFloorChange_Compat(
              &dungeon, &things, 1, 0, 0, object, 1, &effects) == 0 && effects.count == 0,
          "F0276 mismatched map dimensions and tile capacity reject before indexing");
    tiles[1].squareCount = 4;
    CHECK(memcmp(originalRaw, rawWeapon, sizeof(originalRaw)) == 0 &&
              weapon.next == THING_ENDOFLIST && weapon.type == 2 &&
              sensors[0].next == object && sensors[1].next == THING_ENDOFLIST &&
              squares[0] == 0x30 && squares[1] == 0x00,
          "F0276 local-square validation preserves source objects, chains and tile bytes");
}

/* ================================================================ */

int main(void) {
    printf("=== DM1 V1 Sensor/Trigger System Tests ===\n\n");

    test_square_type_to_event_type();
    test_hold_effect_resolution();
    test_sensor_classification();
    test_floor_theron_pressure_plate();
    test_floor_party_only_plate();
    test_floor_direction_sensitive_plate();
    test_floor_specific_object();
    test_floor_creature_only();
    test_floor_once_only();
    test_floor_revert_effect();
    test_floor_local_effect();
    test_f0274_possession_scan_inventory_slot();
    test_f0274_possession_scan_closed_chest();
    test_f0274_possession_scan_mixed_categories();
    test_floor_party_possession();
    test_floor_party_on_stairs();
    test_floor_party_on_stairs_runtime_gate();
    test_floor_creature_sensor_skips_party_runtime();
    test_floor_party_possession_runtime_uses_party_context();
    test_floor_pressure_plate_runtime_party_object_weight_gate();
    test_floor_pressure_plate_runtime_multi_item_weight_gate();
    test_floor_party_plate_runtime_door_event_gate();
    test_floor_c10_local_steal_xp_effect();
    test_pressure_plate_actuator_dispatch_per_square_type();
    test_wall_ornament_click();
    test_wall_click_specific_object();
    test_wall_click_specific_object_removed();
    test_wall_keyhole_wrong_object_noop();
    test_wall_single_object_storage_rotate();
    test_wall_object_generator_receipt();
    test_wall_object_exchanger();
    test_wall_champion_portrait();
    test_wall_event_triggered_skip();
    test_wall_countdown_event();
    test_wall_projectile_launcher_single_explosion();
    test_wall_projectile_launcher_double_explosion();
    test_wall_projectile_launcher_new_objects();
    test_wall_projectile_launcher_square_objects();
    test_effect_dispatch();
    test_wall_and_or_gate_event();
    test_wall_endgame_event();
    test_process_floor_square();
    test_process_wall_click();
    test_process_wall_click_local_rotation_value();
    test_process_wall_click_rotation_per_cell_deferred();
    test_floor_version_checker();
    test_floor_sensor_edition_policy();
    test_floor_disabled();
    test_floor_group_generator_skipped();
    test_object_floor_change_runtime();
    test_object_floor_change_uses_map_local_square();

    printf("\n%d passed, %d failed\n", g_pass, g_fail);
    return g_fail ? 1 : 0;
}
