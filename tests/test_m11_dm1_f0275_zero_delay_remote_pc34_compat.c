/* Native M11 C080 -> F0377/F0275 -> F0272/F0268 timer ownership.
 * MOVESENS.C:1194-1210 always queues GameTime+Value, including zero.
 * TIMELINE.C F0242:846-870 owns fakewall occupancy retry; F0251:1494-1504
 * owns pit CLEAR. No original media, engine-only test entrypoint or timer
 * injection substitutes for the actual public wall click below. */
#include "m11_game_view.h"
#include "dm1_v1_mouse_routes_pc34_compat.h"
#include "dm1_v1_sensor_trigger_pc34_compat.h"
#include <stdio.h>
#include <string.h>

static int expect(int condition, const char* message)
{
    if (!condition) fprintf(stderr, "FAIL: %s\n", message);
    return condition;
}

static void word(unsigned char* bytes, unsigned int value)
{
    bytes[0] = (unsigned char)value;
    bytes[1] = (unsigned char)(value >> 8);
}

static int wall_clear_transaction(int fakewall, int delay, int partyOccupied, int missed)
{
    static M11_GameViewState state;
    struct DungeonDatState_Compat dungeon;
    struct DungeonMapDesc_Compat map;
    struct DungeonMapTiles_Compat tiles;
    struct DungeonThings_Compat things;
    struct DungeonSensor_Compat sensor;
    unsigned char squares[4] = {0x10, 0x20, 0x20, 0x20};
    unsigned short heads[1] = {(2u << 14) | (THING_TYPE_SENSOR << 10)};
    unsigned short columns[2] = {0, 1};
    unsigned char rawSensor[8];
    unsigned char* target;
    uint32_t rng;
    int ornament = -1, ok = 1;
    int targetX = partyOccupied ? 0 : 1;
    int eventType = fakewall ? DM1_EVENT_FAKEWALL : DM1_EVENT_PIT;
    unsigned int flags = (4u << 12) | ((unsigned int)delay << 7) |
                         (1u << 6) | ((unsigned int)(missed ? DM1_EFFECT_HOLD : DM1_EFFECT_CLEAR) << 3);

    memset(&state, 0, sizeof(state));
    M11_GameView_Init(&state);
    memset(&dungeon, 0, sizeof(dungeon));
    memset(&map, 0, sizeof(map)); memset(&tiles, 0, sizeof(tiles));
    memset(&things, 0, sizeof(things)); memset(&sensor, 0, sizeof(sensor));
    memset(rawSensor, 0, sizeof(rawSensor));
    state.active = 1; state.sourceKind = M11_GAME_SOURCE_DIRECT_DUNGEON;
    strcpy(state.sourceId, "dm1");
    state.world.gameTick = 100;
    state.world.partyMapIndex = state.world.party.mapIndex = 0;
    state.world.newPartyMapIndex = -1;
    state.world.party.mapX = 0; state.world.party.mapY = 1;
    state.world.party.direction = 0; state.world.party.activeChampionIndex = 0;
    state.world.party.championCount = 1;
    state.world.party.champions[0].present = 1;
    state.world.party.champions[0].hp.current = 100;
    state.world.party.champions[0].hp.maximum = 100;
    state.world.party.champions[0].stamina.current = 100;
    state.world.party.champions[0].stamina.maximum = 100;
    for (int slot = 0; slot < CHAMPION_SLOT_COUNT; ++slot)
        state.world.party.champions[0].inventory[slot] = THING_NONE;
    dungeon.loaded = dungeon.tilesLoaded = 1; dungeon.header.mapCount = 1;
    dungeon.maps = &map; dungeon.tiles = &tiles;
    dungeon.columnsCumulativeSquareFirstThingCount = columns;
    dungeon.dungeonColumnCount = 2;
    dungeon.header.thingCounts[THING_TYPE_SENSOR] = 1;
    map.width = map.height = 2; map.wallOrnamentCount = 4;
    tiles.squareData = squares; tiles.squareCount = 4;
    target = &squares[targetX * 2 + 1];
    *target = fakewall ? 0xc4 : 0x48;
    things.loaded = 1; things.squareFirstThings = heads;
    things.squareFirstThingCount = 1;
    things.sensors = &sensor; things.sensorCount = things.thingCounts[THING_TYPE_SENSOR] = 1;
    things.rawThingData[THING_TYPE_SENSOR] = rawSensor;
    sensor.next = THING_ENDOFLIST; sensor.sensorType = DM1_SENSOR_WALL_ORNAMENT_CLICK;
    sensor.effect = missed ? DM1_EFFECT_HOLD : DM1_EFFECT_CLEAR;
    sensor.value = (unsigned char)delay;
    sensor.audible = 1; sensor.ornamentOrdinal = 4;
    sensor.targetMapX = (unsigned char)targetX; sensor.targetMapY = 1;
    sensor.targetCell = 2; /* F0272 ignores this packed wall-cell field for C07/C09. */
    word(rawSensor, THING_ENDOFLIST); word(rawSensor + 2, sensor.sensorType);
    word(rawSensor + 4, flags);
    word(rawSensor + 6, (2u << 4) | ((unsigned int)targetX << 6) | (1u << 11));
    state.world.dungeon = &dungeon; state.world.things = &things;
    state.world.ownsDungeon = 0;
    rng = state.world.masterRng.seed;

    ok &= expect(M11_GameView_ProbeViewportRenderMetadata(&state, 1, 0,
                     NULL, NULL, NULL, &ornament, NULL, NULL, NULL) && ornament == 4,
                 "native F0172 front wall exposes the authenticated C001 ornament");
    if (!delay && !missed) {
        struct TimelineEvent_Compat control;
        memset(&control, 0, sizeof(control));
        control.kind = TIMELINE_EVENT_SQUARE_STATE; control.fireAtTick = 100;
        control.mapX = targetX; control.mapY = 1;
        control.aux0 = eventType; control.aux1 = DM1_EFFECT_SET;
        ok &= expect(DM1_V1_F0268_EventPriority_Compat(DM1_EFFECT_SET,
                         dungeon.dm1SensorF0268PriorityByEffect, &control.aux4) &&
                     F0721_TIMELINE_Schedule_Compat(&state.world.timeline, &control),
                     "native earlier F0268 SET control owns the same square at T100");
    }
    /* GAMELOOP:69,124,215 is cyclic: this API starts in input(T100).
     * CLIKVIEW.C F0372:25 ends it iff F0275 actually triggered. The old
     * native SET is setup evidence, not a replacement for the public CLEAR
     * click: queued FIFO SET->CLEAR closes; direct CLEAR then SET reopens. */
    (void)M11_GameView_HandlePointerButton(&state, 112, 80,
                                         DM1_V1_MOUSE_MASK_LEFT_PC34);
    ok &= expect(state.world.gameTick == (unsigned int)(missed ? 100 : 101) &&
                 state.world.masterRng.seed == rng,
                 "only actually triggered F0372 wall click ends input T and opens T+1");
    if (missed) {
        ok &= expect(*target == (fakewall ? 0xc4 : 0x48) && state.world.timeline.count == 0,
                     "untriggered C001 HOLD touch has no timer, map mutation or end-input tick");
    } else if (delay || partyOccupied) {
        ok &= expect(*target == (fakewall ? 0xc4 : 0x48) && state.world.timeline.count == 1,
                     "future CLEAR or occupied fakewall retry remains owned at next input phase");
        if (state.world.timeline.count == 1) {
            const struct TimelineEvent_Compat* event = &state.world.timeline.events[0];
            ok &= expect(event->kind == TIMELINE_EVENT_SQUARE_STATE && event->aux0 == eventType &&
                         event->aux1 == DM1_EFFECT_CLEAR && event->fireAtTick == 101 &&
                         event->mapIndex == 0 && event->mapX == targetX && event->mapY == 1 &&
                         event->cell == 0,
                         "native C07/C09 keeps target/effect/deadline and canonical nonwall cell0");
        }
        if (partyOccupied) {
            /* Unit-fixture pose vacates the wall before its native retry.
             * Original-media route verification must make an actual move. */
            state.world.party.mapX = 1;
        }
        (void)M11_GameView_AdvanceIdleTick(&state);
        ok &= expect(state.world.gameTick == 102 &&
                     *target == (fakewall ? 0xc0 : 0x40) && state.world.timeline.count == 0,
                     "next input-phase end consumes its native CLEAR before incrementing again");
    } else {
        ok &= expect(*target == (fakewall ? 0xc0 : 0x40) && state.world.timeline.count == 0,
                     "real queued zero CLEAR follows prior native SET in FIFO order before input T101");
    }
    ok &= expect(sensor.sensorType == DM1_SENSOR_WALL_ORNAMENT_CLICK &&
                 rawSensor[2] == DM1_SENSOR_WALL_ORNAMENT_CLICK,
                 "ordinary repeatable Time-style C001 sensor is not spuriously disabled");
    M11_Audio_Shutdown(&state.audioState);
    return ok;
}

int main(void)
{
    int ok = 1;
    ok &= wall_clear_transaction(0, 0, 0, 0);
    ok &= wall_clear_transaction(0, 1, 0, 0);
    ok &= wall_clear_transaction(1, 0, 0, 0);
    ok &= wall_clear_transaction(1, 1, 0, 0);
    ok &= wall_clear_transaction(1, 0, 1, 0);
    ok &= wall_clear_transaction(0, 0, 0, 1);
    return ok ? 0 : 1;
}
