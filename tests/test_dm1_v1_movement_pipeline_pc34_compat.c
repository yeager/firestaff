#include <stdio.h>
#include <string.h>
#include <stdlib.h>

#include "dm1_v1_movement_pipeline_pc34_compat.h"
#include "dm1_v1_viewport_3d_pc34_compat.h"
#include "dm1_v1_input_poll_pc34_compat.h"
#include "dm1_v1_teleporter_pit_pc34_compat.h"
#include "dm1_v1_sensor_trigger_pc34_compat.h"

/*
 * Integration test for the complete DM1 V1 Movement Command Pipeline.
 *
 * Exercises the full chain: input event → command queue → movement
 * validation → party state mutation → timing cooldown → post-move
 * environment resolution.
 *
 * Source lock (ReDMCSB WIP20210206, Toolchains/Common/Source):
 *   MOVESENS.C: F0267_MOVE_GetMoveResult_CPSCE (movement validation),
 *               F0276_SENSOR_ProcessThingAdditionOrRemoval (sensors)
 *   COMMAND.C:  F0380 (process queue), F0358-F0361 (input routing)
 *   CLIKMENU.C: F0365 (turn), F0366 (step)
 *   CHAMPION.C: F0310 (movement ticks)
 *   GAMELOOP.C: cooldown decrement
 */

static int g_pass = 0;
static int g_fail = 0;

#define EXPECT(label, cond) do { \
    if (!(cond)) { \
        fprintf(stderr, "FAIL %s: %s\n", label, #cond); \
        g_fail++; \
    } else { \
        g_pass++; \
    } \
} while(0)

#define EXPECT_INT(label, got, want) do { \
    int _g = (got), _w = (want); \
    if (_g != _w) { \
        fprintf(stderr, "FAIL %s: got=%d want=%d\n", label, _g, _w); \
        g_fail++; \
    } else { \
        g_pass++; \
    } \
} while(0)

static unsigned char sq(int elementType, int attrs)
{
    return (unsigned char)((elementType << 5) | (attrs & 0x1F));
}

static int reject_pit_hop(void* context, const struct PartyState_Compat* party,
    int mapIndex, int mapX, int mapY, int ordinal,
    struct PostMoveResolution_Compat* resolution)
{
    int* calls = (int*)context;
    (void)party;
    (void)mapIndex;
    (void)mapX;
    (void)mapY;
    (void)ordinal;
    (void)resolution;
    ++*calls;
    return 0;
}

static int groupClearCalls;
static int count_group_clear(void* context, int mapIndex, int mapX, int mapY)
{
    (void)context;
    if (mapIndex == 0 && mapX == 2 && mapY == 1) ++groupClearCalls;
    return 1;
}

static void test_f0178_packed_group_value_replacement(void)
{
    EXPECT_INT("f0178_slot_zero_replaces_only_low_pair",
        (int)DM1_V1_GroupValueUpdatedWithCreatureValueF0178Pc34Compat(
            0xffffu, 0u, 0u), 0xfffcu);
    EXPECT_INT("f0178_masks_value_before_slot_shift",
        (int)DM1_V1_GroupValueUpdatedWithCreatureValueF0178Pc34Compat(
            0xffffu, 1u, 5u), 0xfff7u);
    EXPECT_INT("f0178_high_slot_preserves_all_lower_creatures",
        (int)DM1_V1_GroupValueUpdatedWithCreatureValueF0178Pc34Compat(
            0x0000u, 3u, 2u), 0x0080u);
}

static void set_sq(unsigned char* squares, int height, int x, int y, unsigned char value)
{
    squares[x * height + y] = value;
}

static void setup_dungeon(struct DungeonDatState_Compat* dungeon,
    struct DungeonMapDesc_Compat* map,
    struct DungeonMapTiles_Compat* tiles,
    unsigned char* squares,
    int width, int height)
{
    memset(dungeon, 0, sizeof(*dungeon));
    memset(map, 0, sizeof(*map));
    memset(tiles, 0, sizeof(*tiles));
    memset(squares, 0, (size_t)(width * height));
    map->width = (unsigned char)width;
    map->height = (unsigned char)height;
    tiles->squareData = squares;
    tiles->squareCount = width * height;
    dungeon->header.mapCount = 1;
    dungeon->maps = map;
    dungeon->tiles = tiles;
    dungeon->loaded = 1;
    dungeon->tilesLoaded = 1;
    /* Fill with corridors */
    for (int x = 0; x < width; ++x)
        for (int y = 0; y < height; ++y)
            set_sq(squares, height, x, y, sq(DUNGEON_ELEMENT_CORRIDOR, 0));
}

static void setup_two_level_stairs_dungeon(struct DungeonDatState_Compat* dungeon,
    struct DungeonMapDesc_Compat maps[2],
    struct DungeonMapTiles_Compat tiles[2],
    unsigned char level0[5 * 5],
    unsigned char level1[5 * 5])
{
    memset(dungeon, 0, sizeof(*dungeon));
    memset(maps, 0, sizeof(struct DungeonMapDesc_Compat) * 2);
    memset(tiles, 0, sizeof(struct DungeonMapTiles_Compat) * 2);
    memset(level0, 0, 25);
    memset(level1, 0, 25);

    for (int i = 0; i < 2; ++i) {
        maps[i].width = 5;
        maps[i].height = 5;
        maps[i].level = (unsigned char)i;
        maps[i].offsetMapX = 0;
        maps[i].offsetMapY = 0;
    }
    tiles[0].squareData = level0;
    tiles[0].squareCount = 25;
    tiles[1].squareData = level1;
    tiles[1].squareCount = 25;
    dungeon->header.mapCount = 2;
    dungeon->maps = maps;
    dungeon->tiles = tiles;
    dungeon->loaded = 1;
    dungeon->tilesLoaded = 1;

    for (int x = 0; x < 5; ++x) {
        for (int y = 0; y < 5; ++y) {
            set_sq(level0, 5, x, y, sq(DUNGEON_ELEMENT_CORRIDOR, 0));
            set_sq(level1, 5, x, y, sq(DUNGEON_ELEMENT_CORRIDOR, 0));
        }
    }
}

static void setup_party(struct PartyState_Compat* party,
    int mapX, int mapY, int dir, int championCount)
{
    memset(party, 0, sizeof(*party));
    party->mapX = mapX;
    party->mapY = mapY;
    party->direction = dir;
    party->mapIndex = 0;
    party->championCount = championCount;
    for (int i = 0; i < championCount && i < CHAMPION_MAX_PARTY; ++i) {
        party->champions[i].present = 1;
        party->champions[i].hp.current = 100;
        party->champions[i].hp.maximum = 100;
        party->champions[i].load = 100;
        party->champions[i].maxLoad = 500;
    }
}

static struct Dm1V1InputEventPc34Compat key_event(int keyCode)
{
    struct Dm1V1InputEventPc34Compat ev;
    memset(&ev, 0, sizeof(ev));
    ev.kind = DM1_V1_INPUT_KIND_KEY;
    ev.keyCode = keyCode;
    return ev;
}

static unsigned short thing_ref(int type, int index)
{
    return (unsigned short)(((type & 0x0f) << 10) | (index & 0x03ff));
}

static void setup_destination_sensor_chain(struct DungeonThings_Compat* things,
    unsigned short squareFirstThings[1],
    struct DungeonSensor_Compat sensors[1],
    unsigned short firstThing)
{
    memset(things, 0, sizeof(*things));
    memset(sensors, 0, sizeof(struct DungeonSensor_Compat));
    sensors[0].sensorType = 13; /* text/message floor sensor */
    sensors[0].sensorData = 77;
    sensors[0].localEffect = 1;
    sensors[0].next = THING_ENDOFLIST;
    squareFirstThings[0] = firstThing;
    things->squareFirstThings = squareFirstThings;
    things->squareFirstThingCount = 1;
    things->sensors = sensors;
    things->sensorCount = 1;
    things->loaded = 1;
}

/* ---- Test: keyboard forward step on open corridor ---- */
static void test_keyboard_forward_step(void)
{
    struct DungeonDatState_Compat dungeon;
    struct DungeonMapDesc_Compat map;
    struct DungeonMapTiles_Compat tiles;
    unsigned char squares[10 * 10];
    struct PartyState_Compat party;
    struct Dm1V1MovementPipelinePc34Compat pipeline;
    struct Dm1V1MovementPipelineResultPc34Compat result;

    setup_dungeon(&dungeon, &map, &tiles, squares, 10, 10);
    setup_party(&party, 5, 5, DIR_NORTH, 1);
    DM1_V1_MovementPipeline_InitPc34Compat(&pipeline);

    /* Enqueue forward key (numpad 5 / cursor up maps to MOVE_FORWARD) */
    DM1_V1_MovementPipeline_EnqueueInputPc34Compat(&pipeline,
        key_event(0xAB35));  /* keypad 5 = forward */

    /* Process tick */
    int rc = DM1_V1_MovementPipeline_ProcessOneTickPc34Compat(
        &pipeline, &dungeon, NULL, &party, NULL, &result);

    EXPECT("fwd_step_rc", rc == 1);
    EXPECT("fwd_step_applied", result.core.stepApplied == 1);
    EXPECT("fwd_step_turn", result.core.turnApplied == 0);
    EXPECT("fwd_step_blocked", result.core.movementBlocked == 0);
    /* North step: Y decreases by 1 (source: MOVESENS.C direction system) */
    EXPECT_INT("fwd_step_x", party.mapX, 5);
    EXPECT_INT("fwd_step_y", party.mapY, 4);
    EXPECT_INT("fwd_step_dir", party.direction, DIR_NORTH);
    EXPECT("fwd_step_viewport", result.viewportDirty == 1);
    EXPECT("fwd_step_movement", result.anyMovementOccurred == 1);
    /* Cooldown set after successful step (CLIKMENU.C:330-346) */
    EXPECT("fwd_step_cooldown", pipeline.disabledMovementTicks > 0);
}

/* ---- Test: keyboard turn left ---- */
static void test_keyboard_turn_left(void)
{
    struct DungeonDatState_Compat dungeon;
    struct DungeonMapDesc_Compat map;
    struct DungeonMapTiles_Compat tiles;
    unsigned char squares[10 * 10];
    struct PartyState_Compat party;
    struct Dm1V1MovementPipelinePc34Compat pipeline;
    struct Dm1V1MovementPipelineResultPc34Compat result;

    setup_dungeon(&dungeon, &map, &tiles, squares, 10, 10);
    setup_party(&party, 5, 5, DIR_NORTH, 1);
    DM1_V1_MovementPipeline_InitPc34Compat(&pipeline);

    /* Turn left key (numpad 4 / Home) */
    DM1_V1_MovementPipeline_EnqueueInputPc34Compat(&pipeline,
        key_event(0xAB34));

    int rc = DM1_V1_MovementPipeline_ProcessOneTickPc34Compat(
        &pipeline, &dungeon, NULL, &party, NULL, &result);

    EXPECT("turn_left_rc", rc == 1);
    EXPECT("turn_left_applied", result.core.turnApplied == 1);
    EXPECT("turn_left_step", result.core.stepApplied == 0);
    /* N turn-left = W (source: F0700 TurnDirection, direction+3 mod 4) */
    EXPECT_INT("turn_left_dir", party.direction, DIR_WEST);
    EXPECT_INT("turn_left_x", party.mapX, 5);
    EXPECT_INT("turn_left_y", party.mapY, 5);
    EXPECT("turn_left_viewport", result.viewportDirty == 1);
    /* Turns do NOT set movement cooldown (CLIKMENU.C:142-179) */
    EXPECT_INT("turn_left_cooldown", pipeline.disabledMovementTicks, 0);
}

/* ---- Test: wall blocks movement ---- */
static void test_wall_blocks_movement(void)
{
    struct DungeonDatState_Compat dungeon;
    struct DungeonMapDesc_Compat map;
    struct DungeonMapTiles_Compat tiles;
    unsigned char squares[10 * 10];
    struct PartyState_Compat party;
    struct Dm1V1MovementPipelinePc34Compat pipeline;
    struct Dm1V1MovementPipelineResultPc34Compat result;

    setup_dungeon(&dungeon, &map, &tiles, squares, 10, 10);
    /* Place wall at (5,4) — directly north of party */
    set_sq(squares, 10, 5, 4, sq(DUNGEON_ELEMENT_WALL, 0));
    setup_party(&party, 5, 5, DIR_NORTH, 1);
    DM1_V1_MovementPipeline_InitPc34Compat(&pipeline);

    DM1_V1_MovementPipeline_EnqueueInputPc34Compat(&pipeline,
        key_event(0xAB35));

    int rc = DM1_V1_MovementPipeline_ProcessOneTickPc34Compat(
        &pipeline, &dungeon, NULL, &party, NULL, &result);

    EXPECT("wall_rc", rc == 1);
    EXPECT("wall_blocked", result.core.movementBlocked == 1);
    EXPECT("wall_step", result.core.stepApplied == 0);
    EXPECT_INT("wall_blocked_vblank_wait_requested", result.blockedMovementVblankWaitRequested, 1);
    EXPECT_INT("wall_blocked_vblank_wait_count", result.blockedMovementVblankWaitCount, 1);
    EXPECT_INT("wall_blocked_keeps_input_wait", result.blockedMovementKeepsInputWaitArmed, 1);
    EXPECT_INT("wall_blocked_no_viewport_dirty", result.viewportDirty, 0);
    EXPECT_INT("wall_x", party.mapX, 5);
    EXPECT_INT("wall_y", party.mapY, 5);
}

/* ---- Test: accepted movement is the deterministic viewport present gate ---- */
static void test_accepted_movement_viewport_present_gate(void)
{
    struct DungeonDatState_Compat dungeon;
    struct DungeonMapDesc_Compat map;
    struct DungeonMapTiles_Compat tiles;
    unsigned char squares[10 * 10];
    struct PartyState_Compat party;
    struct Dm1V1MovementPipelinePc34Compat pipeline;
    struct Dm1V1MovementPipelineResultPc34Compat result;
    const char* evidence;

    setup_dungeon(&dungeon, &map, &tiles, squares, 10, 10);
    setup_party(&party, 5, 5, DIR_NORTH, 1);
    DM1_V1_MovementPipeline_InitPc34Compat(&pipeline);

    DM1_V1_MovementPipeline_EnqueueInputPc34Compat(&pipeline,
        key_event(0xAB35));
    EXPECT_INT("accepted_viewport_process",
        DM1_V1_MovementPipeline_ProcessOneTickPc34Compat(
            &pipeline, &dungeon, NULL, &party, NULL, &result),
        1);

    EXPECT_INT("accepted_viewport_dequeued", result.core.queue.dequeued, 1);
    EXPECT_INT("accepted_viewport_command", result.core.queue.command, DM1_V1_COMMAND_MOVE_FORWARD);
    EXPECT_INT("accepted_viewport_source_x", result.core.sourceMapX, 5);
    EXPECT_INT("accepted_viewport_source_y", result.core.sourceMapY, 5);
    EXPECT_INT("accepted_viewport_source_dir", result.core.sourceDirection, DIR_NORTH);
    EXPECT_INT("accepted_viewport_final_x", party.mapX, 5);
    EXPECT_INT("accepted_viewport_final_y", party.mapY, 4);
    EXPECT_INT("accepted_viewport_step", result.core.stepApplied, 1);
    EXPECT_INT("accepted_viewport_movement_flag", result.anyMovementOccurred, 1);
    EXPECT_INT("accepted_viewport_dirty", result.viewportDirty, 1);
    EXPECT_INT("accepted_viewport_present", result.provenance.viewportPresent, 1);
    EXPECT_INT("accepted_viewport_no_blocked_vblank", result.blockedMovementVblankWaitRequested, 0);
    EXPECT_INT("accepted_viewport_no_original_claim", result.provenance.originalRuntimeObserved, 0);
    EXPECT_INT("accepted_viewport_no_pixel_claim", result.provenance.noPixelParityClaim, 1);

    evidence = DM1_V1_MovementPipeline_SourceEvidencePc34Compat();
    EXPECT("accepted_viewport_evidence_dispatch", strstr(evidence, "COMMAND.C:2150-2156") != NULL);
    EXPECT("accepted_viewport_evidence_mutation", strstr(evidence, "CLIKMENU.C:325-346") != NULL);
    EXPECT("accepted_viewport_evidence_mainloop", strstr(evidence, "GAMELOOP.C:90") != NULL);
    EXPECT("accepted_viewport_evidence_dunview_present", strstr(evidence, "DUNVIEW.C:8609-8610") != NULL);
    EXPECT("accepted_viewport_evidence_drawview_present", strstr(evidence, "DRAWVIEW.C:721-722") != NULL);

    setup_dungeon(&dungeon, &map, &tiles, squares, 10, 10);
    set_sq(squares, 10, 5, 4, sq(DUNGEON_ELEMENT_WALL, 0));
    setup_party(&party, 5, 5, DIR_NORTH, 1);
    DM1_V1_MovementPipeline_InitPc34Compat(&pipeline);

    DM1_V1_MovementPipeline_EnqueueInputPc34Compat(&pipeline,
        key_event(0xAB35));
    EXPECT_INT("blocked_viewport_process",
        DM1_V1_MovementPipeline_ProcessOneTickPc34Compat(
            &pipeline, &dungeon, NULL, &party, NULL, &result),
        1);

    EXPECT_INT("blocked_viewport_dequeued", result.core.queue.dequeued, 1);
    EXPECT_INT("blocked_viewport_movement_blocked", result.core.movementBlocked, 1);
    EXPECT_INT("blocked_viewport_step", result.core.stepApplied, 0);
    EXPECT_INT("blocked_viewport_dirty", result.viewportDirty, 0);
    EXPECT_INT("blocked_viewport_present", result.provenance.viewportPresent, 0);
    EXPECT_INT("blocked_viewport_vblank_wait", result.blockedMovementVblankWaitRequested, 1);
    EXPECT_INT("blocked_viewport_keeps_input_wait", result.blockedMovementKeepsInputWaitArmed, 1);

    setup_dungeon(&dungeon, &map, &tiles, squares, 10, 10);
    setup_party(&party, 5, 5, DIR_NORTH, 1);
    DM1_V1_MovementPipeline_InitPc34Compat(&pipeline);
    pipeline.disabledMovementTicks = 2;

    DM1_V1_MovementPipeline_EnqueueInputPc34Compat(&pipeline,
        key_event(0xAB35));
    EXPECT_INT("cooldown_viewport_process",
        DM1_V1_MovementPipeline_ProcessOneTickPc34Compat(
            &pipeline, &dungeon, NULL, &party, NULL, &result),
        1);

    EXPECT_INT("cooldown_viewport_not_dequeued", result.core.queue.dequeued, 0);
    EXPECT_INT("cooldown_viewport_gate", result.core.queue.movementDisabledGate, 1);
    EXPECT_INT("cooldown_viewport_queue_kept", (int)pipeline.commandQueue.count, 1);
    EXPECT_INT("cooldown_viewport_dirty", result.viewportDirty, 0);
    EXPECT_INT("cooldown_viewport_present", result.provenance.viewportPresent, 0);
    EXPECT_INT("cooldown_viewport_x", party.mapX, 5);
    EXPECT_INT("cooldown_viewport_y", party.mapY, 5);
}

/* ---- Test: closed door blocks, open door passes ---- */
static void test_door_passability(void)
{
    struct DungeonDatState_Compat dungeon;
    struct DungeonMapDesc_Compat map;
    struct DungeonMapTiles_Compat tiles;
    unsigned char squares[10 * 10];
    struct PartyState_Compat party;
    struct Dm1V1MovementPipelinePc34Compat pipeline;
    struct Dm1V1MovementPipelineResultPc34Compat result;

    setup_dungeon(&dungeon, &map, &tiles, squares, 10, 10);
    /* Door state 3 = closed (blocks) */
    set_sq(squares, 10, 5, 4, sq(DUNGEON_ELEMENT_DOOR, 3));
    setup_party(&party, 5, 5, DIR_NORTH, 1);
    DM1_V1_MovementPipeline_InitPc34Compat(&pipeline);

    DM1_V1_MovementPipeline_EnqueueInputPc34Compat(&pipeline,
        key_event(0xAB35));
    DM1_V1_MovementPipeline_ProcessOneTickPc34Compat(
        &pipeline, &dungeon, NULL, &party, NULL, &result);
    EXPECT("door_closed_blocked", result.core.movementBlocked == 1);
    EXPECT_INT("door_closed_vblank_wait_requested", result.blockedMovementVblankWaitRequested, 1);
    EXPECT_INT("door_closed_y", party.mapY, 5);

    /* Door state 0 = open (passes) */
    set_sq(squares, 10, 5, 4, sq(DUNGEON_ELEMENT_DOOR, 0));
    setup_party(&party, 5, 5, DIR_NORTH, 1);
    DM1_V1_MovementPipeline_InitPc34Compat(&pipeline);
    DM1_V1_MovementPipeline_EnqueueInputPc34Compat(&pipeline,
        key_event(0xAB35));
    DM1_V1_MovementPipeline_ProcessOneTickPc34Compat(
        &pipeline, &dungeon, NULL, &party, NULL, &result);
    EXPECT("door_open_passed", result.core.stepApplied == 1);
    EXPECT_INT("door_open_no_blocked_vblank_wait", result.blockedMovementVblankWaitRequested, 0);
    EXPECT_INT("door_open_y", party.mapY, 4);
}

/* ---- Test: collision blocks before destination sensors ---- */
static void test_collision_blocks_before_destination_sensors(void)
{
    struct DungeonDatState_Compat dungeon;
    struct DungeonMapDesc_Compat map;
    struct DungeonMapTiles_Compat tiles;
    unsigned char squares[10 * 10];
    struct DungeonThings_Compat things;
    unsigned short squareFirstThings[1];
    struct DungeonSensor_Compat sensors[1];
    struct DungeonGroup_Compat groups[1];
    struct PartyState_Compat party;
    struct Dm1V1MovementPipelinePc34Compat pipeline;
    struct Dm1V1MovementPipelineResultPc34Compat result;
    int rc;

    /*
     * Source lock:
     * - CLIKMENU.C:278-323 resolves wall/door/group collision and returns
     *   before the successful F0267 call at CLIKMENU.C:325-328.
     * - MOVESENS.C:799-818 owns party leave/enter sensor processing, so a
     *   blocked step must not run the destination sensor chain.
     */
    setup_dungeon(&dungeon, &map, &tiles, squares, 10, 10);
    set_sq(squares, 10, 5, 4,
        sq(DUNGEON_ELEMENT_WALL, DUNGEON_SQUARE_MASK_THING_LIST));
    setup_destination_sensor_chain(&things, squareFirstThings, sensors,
        thing_ref(THING_TYPE_SENSOR, 0));
    setup_party(&party, 5, 5, DIR_NORTH, 1);
    DM1_V1_MovementPipeline_InitPc34Compat(&pipeline);
    DM1_V1_MovementPipeline_EnqueueInputPc34Compat(&pipeline, key_event(0xAB35));
    rc = DM1_V1_MovementPipeline_ProcessOneTickPc34Compat(
        &pipeline, &dungeon, &things, &party, NULL, &result);
    EXPECT_INT("sensor_gate_wall_rc", rc, 1);
    EXPECT_INT("sensor_gate_wall_blocked", result.core.movementBlocked, 1);
    EXPECT_INT("sensor_gate_wall_no_step", result.core.stepApplied, 0);
    EXPECT_INT("sensor_gate_wall_leave_effects", result.core.leaveEffects.count, 0);
    EXPECT_INT("sensor_gate_wall_enter_effects", result.core.enterEffects.count, 0);
    EXPECT_INT("sensor_gate_wall_no_postmove_delete", result.postMoveDestinationGroupDeleted, 0);
    EXPECT_INT("sensor_gate_wall_x", party.mapX, 5);
    EXPECT_INT("sensor_gate_wall_y", party.mapY, 5);

    setup_dungeon(&dungeon, &map, &tiles, squares, 10, 10);
    set_sq(squares, 10, 5, 4,
        sq(DUNGEON_ELEMENT_DOOR, DUNGEON_SQUARE_MASK_THING_LIST | 3));
    setup_destination_sensor_chain(&things, squareFirstThings, sensors,
        thing_ref(THING_TYPE_SENSOR, 0));
    setup_party(&party, 5, 5, DIR_NORTH, 1);
    DM1_V1_MovementPipeline_InitPc34Compat(&pipeline);
    DM1_V1_MovementPipeline_EnqueueInputPc34Compat(&pipeline, key_event(0xAB35));
    rc = DM1_V1_MovementPipeline_ProcessOneTickPc34Compat(
        &pipeline, &dungeon, &things, &party, NULL, &result);
    EXPECT_INT("sensor_gate_door_rc", rc, 1);
    EXPECT_INT("sensor_gate_door_blocked", result.core.movementBlocked, 1);
    EXPECT_INT("sensor_gate_door_no_step", result.core.stepApplied, 0);
    EXPECT_INT("sensor_gate_door_leave_effects", result.core.leaveEffects.count, 0);
    EXPECT_INT("sensor_gate_door_enter_effects", result.core.enterEffects.count, 0);
    EXPECT_INT("sensor_gate_door_no_postmove_delete", result.postMoveDestinationGroupDeleted, 0);
    EXPECT_INT("sensor_gate_door_x", party.mapX, 5);
    EXPECT_INT("sensor_gate_door_y", party.mapY, 5);

    setup_dungeon(&dungeon, &map, &tiles, squares, 10, 10);
    set_sq(squares, 10, 5, 4,
        sq(DUNGEON_ELEMENT_CORRIDOR, DUNGEON_SQUARE_MASK_THING_LIST));
    memset(groups, 0, sizeof(groups));
    groups[0].next = thing_ref(THING_TYPE_SENSOR, 0);
    setup_destination_sensor_chain(&things, squareFirstThings, sensors,
        thing_ref(THING_TYPE_GROUP, 0));
    things.groups = groups;
    things.groupCount = 1;
    setup_party(&party, 5, 5, DIR_NORTH, 1);
    DM1_V1_MovementPipeline_InitPc34Compat(&pipeline);
    DM1_V1_MovementPipeline_EnqueueInputPc34Compat(&pipeline, key_event(0xAB35));
    rc = DM1_V1_MovementPipeline_ProcessOneTickPc34Compat(
        &pipeline, &dungeon, &things, &party, NULL, &result);
    EXPECT_INT("sensor_gate_group_rc", rc, 1);
    EXPECT_INT("sensor_gate_group_blocked", result.core.movementBlocked, 1);
    EXPECT_INT("sensor_gate_group_specific_block", result.core.blockedByGroup, 1);
    EXPECT_INT("sensor_gate_group_no_step", result.core.stepApplied, 0);
    EXPECT_INT("sensor_gate_group_leave_effects", result.core.leaveEffects.count, 0);
    EXPECT_INT("sensor_gate_group_enter_effects", result.core.enterEffects.count, 0);
    EXPECT_INT("sensor_gate_group_not_deleted", squareFirstThings[0], thing_ref(THING_TYPE_GROUP, 0));
    EXPECT_INT("sensor_gate_group_x", party.mapX, 5);
    EXPECT_INT("sensor_gate_group_y", party.mapY, 5);
}

/* ---- Test: movement cooldown gate (F0380 movement-disabled check) ---- */
static void test_movement_cooldown_gate(void)
{
    struct DungeonDatState_Compat dungeon;
    struct DungeonMapDesc_Compat map;
    struct DungeonMapTiles_Compat tiles;
    unsigned char squares[10 * 10];
    struct PartyState_Compat party;
    struct Dm1V1MovementPipelinePc34Compat pipeline;
    struct Dm1V1MovementPipelineResultPc34Compat result;

    setup_dungeon(&dungeon, &map, &tiles, squares, 10, 10);
    setup_party(&party, 5, 5, DIR_NORTH, 1);
    DM1_V1_MovementPipeline_InitPc34Compat(&pipeline);

    /* Move forward to set cooldown */
    DM1_V1_MovementPipeline_EnqueueInputPc34Compat(&pipeline,
        key_event(0xAB35));
    DM1_V1_MovementPipeline_ProcessOneTickPc34Compat(
        &pipeline, &dungeon, NULL, &party, NULL, &result);
    EXPECT("gate_first_step", result.core.stepApplied == 1);
    EXPECT("gate_cooldown_set", pipeline.disabledMovementTicks > 0);

    /* Try another forward while cooldown active — should be gated */
    DM1_V1_MovementPipeline_EnqueueInputPc34Compat(&pipeline,
        key_event(0xAB35));
    DM1_V1_MovementPipeline_ProcessOneTickPc34Compat(
        &pipeline, &dungeon, NULL, &party, NULL, &result);
    EXPECT("gate_blocked", result.core.queue.movementDisabledGate == 1);
    EXPECT("gate_not_applied", result.core.stepApplied == 0);
    EXPECT_INT("gate_y_unchanged", party.mapY, 4);

    /* Drain cooldown via DecrementCooldowns (GAMELOOP.C:150-155) */
    while (pipeline.disabledMovementTicks > 0) {
        DM1_V1_MovementPipeline_DecrementCooldownsPc34Compat(&pipeline);
    }

    /* Now movement should be accepted again */
    DM1_V1_MovementPipeline_EnqueueInputPc34Compat(&pipeline,
        key_event(0xAB35));
    DM1_V1_MovementPipeline_ProcessOneTickPc34Compat(
        &pipeline, &dungeon, NULL, &party, NULL, &result);
    EXPECT("gate_drained_step", result.core.stepApplied == 1);
    EXPECT_INT("gate_drained_y", party.mapY, 3);
}

/* ---- Test: multi-command queue sequencing ---- */
static void test_queue_sequencing(void)
{
    struct DungeonDatState_Compat dungeon;
    struct DungeonMapDesc_Compat map;
    struct DungeonMapTiles_Compat tiles;
    unsigned char squares[10 * 10];
    struct PartyState_Compat party;
    struct Dm1V1MovementPipelinePc34Compat pipeline;
    struct Dm1V1MovementPipelineResultPc34Compat result;

    setup_dungeon(&dungeon, &map, &tiles, squares, 10, 10);
    setup_party(&party, 5, 5, DIR_NORTH, 1);
    DM1_V1_MovementPipeline_InitPc34Compat(&pipeline);

    /* Enqueue: turn right, then forward */
    DM1_V1_MovementPipeline_EnqueueInputPc34Compat(&pipeline,
        key_event(0xAB36));  /* turn right */
    DM1_V1_MovementPipeline_EnqueueInputPc34Compat(&pipeline,
        key_event(0xAB35));  /* forward */

    /* Process turn right */
    DM1_V1_MovementPipeline_ProcessOneTickPc34Compat(
        &pipeline, &dungeon, NULL, &party, NULL, &result);
    EXPECT("seq_turn", result.core.turnApplied == 1);
    EXPECT_INT("seq_dir_east", party.direction, DIR_EAST);

    /* Process forward (now east) — no cooldown from turn */
    DM1_V1_MovementPipeline_ProcessOneTickPc34Compat(
        &pipeline, &dungeon, NULL, &party, NULL, &result);
    EXPECT("seq_step", result.core.stepApplied == 1);
    EXPECT_INT("seq_x", party.mapX, 6);  /* East step: X+1 */
    EXPECT_INT("seq_y", party.mapY, 5);
}

/* ---- Test: empty queue produces no movement ---- */
static void test_empty_queue(void)
{
    struct DungeonDatState_Compat dungeon;
    struct DungeonMapDesc_Compat map;
    struct DungeonMapTiles_Compat tiles;
    unsigned char squares[10 * 10];
    struct PartyState_Compat party;
    struct Dm1V1MovementPipelinePc34Compat pipeline;
    struct Dm1V1MovementPipelineResultPc34Compat result;

    setup_dungeon(&dungeon, &map, &tiles, squares, 10, 10);
    setup_party(&party, 5, 5, DIR_NORTH, 1);
    DM1_V1_MovementPipeline_InitPc34Compat(&pipeline);

    /* No input enqueued */
    int rc = DM1_V1_MovementPipeline_ProcessOneTickPc34Compat(
        &pipeline, &dungeon, NULL, &party, NULL, &result);
    EXPECT("empty_rc", rc == 1);
    EXPECT("empty_no_step", result.core.stepApplied == 0);
    EXPECT("empty_no_turn", result.core.turnApplied == 0);
    EXPECT_INT("empty_x", party.mapX, 5);
    EXPECT_INT("empty_y", party.mapY, 5);
}

/* ---- Test: bounds check (map edge) ---- */
static void test_bounds_check(void)
{
    struct DungeonDatState_Compat dungeon;
    struct DungeonMapDesc_Compat map;
    struct DungeonMapTiles_Compat tiles;
    unsigned char squares[5 * 5];
    struct PartyState_Compat party;
    struct Dm1V1MovementPipelinePc34Compat pipeline;
    struct Dm1V1MovementPipelineResultPc34Compat result;

    setup_dungeon(&dungeon, &map, &tiles, squares, 5, 5);
    /* Party at (2, 0) facing north — step would go to y=-1 */
    setup_party(&party, 2, 0, DIR_NORTH, 1);
    DM1_V1_MovementPipeline_InitPc34Compat(&pipeline);

    DM1_V1_MovementPipeline_EnqueueInputPc34Compat(&pipeline,
        key_event(0xAB35));
    DM1_V1_MovementPipeline_ProcessOneTickPc34Compat(
        &pipeline, &dungeon, NULL, &party, NULL, &result);
    EXPECT("bounds_blocked", result.core.movementBlocked == 1);
    EXPECT_INT("bounds_y", party.mapY, 0);
}

/* ---- Test: source evidence string ---- */
static void test_source_evidence(void)
{
    const char* ev = DM1_V1_MovementPipeline_SourceEvidencePc34Compat();
    EXPECT("evidence_not_null", ev != NULL);
    EXPECT("evidence_has_F0267", strstr(ev, "F0267") != NULL);
    EXPECT("evidence_has_F0276", strstr(ev, "F0276") != NULL);
    EXPECT("evidence_has_COMMAND", strstr(ev, "COMMAND.C") != NULL);
    EXPECT("evidence_has_MOVESENS", strstr(ev, "MOVESENS") != NULL);
    EXPECT("evidence_has_GAMELOOP", strstr(ev, "GAMELOOP") != NULL);
    EXPECT("evidence_has_blocked_vblank", strstr(ev, "one PC-34 blocked-movement VBlank") != NULL);
}

/* ---- Test: compat provenance chain without fake original evidence ---- */
static void test_command_movement_viewport_provenance(void)
{
    struct DungeonDatState_Compat dungeon;
    struct DungeonMapDesc_Compat map;
    struct DungeonMapTiles_Compat tiles;
    unsigned char squares[10 * 10];
    struct PartyState_Compat party;
    struct Dm1V1MovementPipelinePc34Compat pipeline;
    struct Dm1V1MovementPipelineResultPc34Compat result;

    setup_dungeon(&dungeon, &map, &tiles, squares, 10, 10);
    setup_party(&party, 5, 5, DIR_NORTH, 1);
    DM1_V1_MovementPipeline_InitPc34Compat(&pipeline);

    DM1_V1_MovementPipeline_EnqueueInputPc34Compat(&pipeline,
        key_event(0xAB35));
    DM1_V1_MovementPipeline_ProcessOneTickPc34Compat(
        &pipeline, &dungeon, NULL, &party, NULL, &result);

    EXPECT_INT("prov_command_accepted", result.provenance.commandAccepted, 1);
    EXPECT_INT("prov_movement_applied", result.provenance.movementApplied, 1);
    EXPECT_INT("prov_viewport_present", result.provenance.viewportPresent, 1);
    EXPECT_INT("prov_not_original_runtime", result.provenance.originalRuntimeObserved, 0);
    EXPECT_INT("prov_no_pixel_parity_claim", result.provenance.noPixelParityClaim, 1);
    EXPECT("prov_command_evidence", strstr(result.provenance.commandAcceptedEvidence, "COMMAND.C:2075-2099") != NULL);
    EXPECT("prov_movement_evidence", strstr(result.provenance.movementAppliedEvidence, "CLIKMENU.C:325-328") != NULL);
    EXPECT("prov_viewport_evidence", strstr(result.provenance.viewportPresentEvidence, "DRAWVIEW.C:721-722") != NULL);
    EXPECT("prov_blocked_wait_evidence", strstr(result.provenance.viewportPresentEvidence, "CLIKMENU.C:317-323") != NULL);
}

/* ---- Test: backward step ---- */
static void test_backward_step(void)
{
    struct DungeonDatState_Compat dungeon;
    struct DungeonMapDesc_Compat map;
    struct DungeonMapTiles_Compat tiles;
    unsigned char squares[10 * 10];
    struct PartyState_Compat party;
    struct Dm1V1MovementPipelinePc34Compat pipeline;
    struct Dm1V1MovementPipelineResultPc34Compat result;

    setup_dungeon(&dungeon, &map, &tiles, squares, 10, 10);
    setup_party(&party, 5, 5, DIR_NORTH, 1);
    DM1_V1_MovementPipeline_InitPc34Compat(&pipeline);

    /* Backward key (numpad 2) = MOVE_BACKWARD */
    DM1_V1_MovementPipeline_EnqueueInputPc34Compat(&pipeline,
        key_event(0xAB32));
    DM1_V1_MovementPipeline_ProcessOneTickPc34Compat(
        &pipeline, &dungeon, NULL, &party, NULL, &result);
    EXPECT("back_step_applied", result.core.stepApplied == 1);
    /* North backward = south step: Y+1 */
    EXPECT_INT("back_step_y", party.mapY, 6);
    EXPECT_INT("back_step_x", party.mapX, 5);
}

/* ---- Test: strafe left/right ---- */
static void test_strafe(void)
{
    struct DungeonDatState_Compat dungeon;
    struct DungeonMapDesc_Compat map;
    struct DungeonMapTiles_Compat tiles;
    unsigned char squares[10 * 10];
    struct PartyState_Compat party;
    struct Dm1V1MovementPipelinePc34Compat pipeline;
    struct Dm1V1MovementPipelineResultPc34Compat result;

    setup_dungeon(&dungeon, &map, &tiles, squares, 10, 10);
    setup_party(&party, 5, 5, DIR_NORTH, 1);
    DM1_V1_MovementPipeline_InitPc34Compat(&pipeline);

    /* Strafe right (numpad 3) = MOVE_RIGHT */
    DM1_V1_MovementPipeline_EnqueueInputPc34Compat(&pipeline,
        key_event(0xAB33));
    DM1_V1_MovementPipeline_ProcessOneTickPc34Compat(
        &pipeline, &dungeon, NULL, &party, NULL, &result);
    EXPECT("strafe_r_applied", result.core.stepApplied == 1);
    /* Facing north, right = east: X+1 */
    EXPECT_INT("strafe_r_x", party.mapX, 6);
    EXPECT_INT("strafe_r_y", party.mapY, 5);

    /* Reset and test strafe left (numpad 1) = MOVE_LEFT */
    setup_party(&party, 5, 5, DIR_NORTH, 1);
    DM1_V1_MovementPipeline_InitPc34Compat(&pipeline);
    DM1_V1_MovementPipeline_EnqueueInputPc34Compat(&pipeline,
        key_event(0xAB31));
    DM1_V1_MovementPipeline_ProcessOneTickPc34Compat(
        &pipeline, &dungeon, NULL, &party, NULL, &result);
    EXPECT("strafe_l_applied", result.core.stepApplied == 1);
    /* Facing north, left = west: X-1 */
    EXPECT_INT("strafe_l_x", party.mapX, 4);
    EXPECT_INT("strafe_l_y", party.mapY, 5);
}

/* ---- Test: source-locked stairs step consequences ---- */
static void test_stairs_step_consequence(void)
{
    struct DungeonDatState_Compat dungeon;
    struct DungeonMapDesc_Compat maps[2];
    struct DungeonMapTiles_Compat tiles[2];
    unsigned char level0[5 * 5];
    unsigned char level1[5 * 5];
    struct PartyState_Compat party;
    struct DungeonThings_Compat things;
    struct Dm1V1MovementPipelinePc34Compat pipeline;
    struct Dm1V1MovementPipelineResultPc34Compat result;

    setup_two_level_stairs_dungeon(&dungeon, maps, tiles, level0, level1);
    memset(&things, 0, sizeof(things));
    things.loaded = 1;

    /* CLIKMENU.C:271-276: stepping into a stairs square calls F0364 and
     * returns before the normal G0310 cooldown path at CLIKMENU.C:330-346.
     * DUNGEON.C:1508-1582 maps the target by level/offset and computes exit
     * facing from the destination stairs orientation/blocker probe.
     */
    set_sq(level0, 5, 2, 1, sq(DUNGEON_ELEMENT_STAIRS, 0));
    set_sq(level1, 5, 2, 1, sq(DUNGEON_ELEMENT_STAIRS, 0));
    setup_party(&party, 2, 2, DIR_NORTH, 1);
    DM1_V1_MovementPipeline_InitPc34Compat(&pipeline);
    DM1_V1_MovementPipeline_EnqueueInputPc34Compat(&pipeline,
        key_event(0xAB35));
    DM1_V1_MovementPipeline_ProcessOneTickPc34Compat(
        &pipeline, &dungeon, &things, &party, NULL, &result);

    EXPECT("stairs_into_transition", result.core.stairTransitionApplied == 1);
    EXPECT("stairs_into_no_regular_step", result.core.stepApplied == 0);
    EXPECT("stairs_into_source_walk_off", result.core.stairSourceLeaveProcessed == 1);
    EXPECT("stairs_into_target_walk_off", result.core.stairTargetLeaveProcessed == 1);
    EXPECT("stairs_into_destination_enter_deferred", result.core.stairDestinationEnterDeferred == 1);
    EXPECT_INT("stairs_into_no_immediate_destination_enter", result.core.enterEffects.count, 0);
    EXPECT("stairs_into_movement_flag", result.anyMovementOccurred == 1);
    EXPECT_INT("stairs_into_map", party.mapIndex, 1);
    EXPECT_INT("stairs_into_x", party.mapX, 2);
    EXPECT_INT("stairs_into_y", party.mapY, 1);
    EXPECT_INT("stairs_into_no_cooldown", pipeline.disabledMovementTicks, 0);

    /* CLIKMENU.C:237-267: every dequeued step command pays living-champion
     * stamina before stairs handling; backward while already on stairs then
     * consumes the stairs before any relative backward coordinate step.
     */
    setup_two_level_stairs_dungeon(&dungeon, maps, tiles, level0, level1);
    set_sq(level0, 5, 2, 2, sq(DUNGEON_ELEMENT_STAIRS, 0));
    set_sq(level1, 5, 2, 2, sq(DUNGEON_ELEMENT_STAIRS, 0));
    setup_party(&party, 2, 2, DIR_NORTH, 1);
    party.champions[0].stamina.current = 20;
    party.champions[0].stamina.maximum = 20;
    DM1_V1_MovementPipeline_InitPc34Compat(&pipeline);
    DM1_V1_MovementPipeline_EnqueueInputPc34Compat(&pipeline,
        key_event(0xAB32));
    DM1_V1_MovementPipeline_ProcessOneTickPc34Compat(
        &pipeline, &dungeon, &things, &party, NULL, &result);

    EXPECT("stairs_backward_transition", result.core.stairTransitionApplied == 1);
    EXPECT("stairs_backward_source_walk_off", result.core.stairSourceLeaveProcessed == 1);
    EXPECT("stairs_backward_no_target_walk_off", result.core.stairTargetLeaveProcessed == 0);
    EXPECT("stairs_backward_destination_enter_deferred", result.core.stairDestinationEnterDeferred == 1);
    EXPECT_INT("stairs_backward_no_immediate_destination_enter", result.core.enterEffects.count, 0);
    EXPECT_INT("stairs_backward_stamina_affected", result.core.staminaAffectedCount, 1);
    EXPECT_INT("stairs_backward_stamina_cost", result.core.staminaCost[0], 1);
    EXPECT_INT("stairs_backward_stamina_decremented_before_short_circuit",
        party.champions[0].stamina.current, 19);
    EXPECT_INT("stairs_backward_map", party.mapIndex, 1);
    EXPECT_INT("stairs_backward_x_not_south", party.mapX, 2);
    EXPECT_INT("stairs_backward_y_not_south", party.mapY, 2);
    EXPECT_INT("stairs_backward_no_cooldown", pipeline.disabledMovementTicks, 0);

    /* COMMAND.C:2095-2107 gates movement commands before dequeue/dispatch.
     * Even the F0366 backward-on-stairs shortcut cannot fire while G0310 is
     * non-zero: the command remains queued, the stairs transition is skipped,
     * and no pre-step stamina is spent.
     */
    setup_two_level_stairs_dungeon(&dungeon, maps, tiles, level0, level1);
    set_sq(level0, 5, 2, 2, sq(DUNGEON_ELEMENT_STAIRS, 0));
    set_sq(level1, 5, 2, 2, sq(DUNGEON_ELEMENT_STAIRS, 0));
    setup_party(&party, 2, 2, DIR_NORTH, 1);
    party.champions[0].stamina.current = 20;
    party.champions[0].stamina.maximum = 20;
    DM1_V1_MovementPipeline_InitPc34Compat(&pipeline);
    pipeline.disabledMovementTicks = 7;
    DM1_V1_MovementPipeline_EnqueueInputPc34Compat(&pipeline,
        key_event(0xAB32));
    DM1_V1_MovementPipeline_ProcessOneTickPc34Compat(
        &pipeline, &dungeon, &things, &party, NULL, &result);

    EXPECT("stairs_backward_cooldown_gate", result.core.queue.movementDisabledGate == 1);
    EXPECT_INT("stairs_backward_cooldown_queued", pipeline.commandQueue.count, 1);
    EXPECT_INT("stairs_backward_cooldown_not_dequeued", result.core.queue.dequeued, 0);
    EXPECT_INT("stairs_backward_cooldown_no_transition", result.core.stairTransitionApplied, 0);
    EXPECT_INT("stairs_backward_cooldown_no_stamina", result.core.staminaAffectedCount, 0);
    EXPECT_INT("stairs_backward_cooldown_stamina_unchanged",
        party.champions[0].stamina.current, 20);
    EXPECT_INT("stairs_backward_cooldown_map_unchanged", party.mapIndex, 0);
    EXPECT_INT("stairs_backward_cooldown_x_unchanged", party.mapX, 2);
    EXPECT_INT("stairs_backward_cooldown_y_unchanged", party.mapY, 2);
    EXPECT_INT("stairs_backward_cooldown_kept", pipeline.disabledMovementTicks, 7);

    /* CLIKMENU.C:325-328: moving from a stairs square to a non-stairs
     * square calls F0267 with CM1_MAPX_NOT_ON_A_SQUARE as the source.
     * That skips source-stairs walk-off processing, still applies the
     * destination walk-on pass, and continues into normal G0310 cooldown.
     */
    setup_two_level_stairs_dungeon(&dungeon, maps, tiles, level0, level1);
    set_sq(level0, 5, 2, 2, sq(DUNGEON_ELEMENT_STAIRS, 0));
    setup_party(&party, 2, 2, DIR_NORTH, 1);
    DM1_V1_MovementPipeline_InitPc34Compat(&pipeline);
    DM1_V1_MovementPipeline_EnqueueInputPc34Compat(&pipeline,
        key_event(0xAB35));
    DM1_V1_MovementPipeline_ProcessOneTickPc34Compat(
        &pipeline, &dungeon, &things, &party, NULL, &result);

    EXPECT("stairs_source_forward_regular_step", result.core.stepApplied == 1);
    EXPECT("stairs_source_forward_no_transition", result.core.stairTransitionApplied == 0);
    EXPECT("stairs_source_forward_skip_source_walk_off", result.core.sourceStairsWalkOffSkipped == 1);
    EXPECT_INT("stairs_source_forward_map", party.mapIndex, 0);
    EXPECT_INT("stairs_source_forward_x", party.mapX, 2);
    EXPECT_INT("stairs_source_forward_y", party.mapY, 1);
    EXPECT("stairs_source_forward_sets_cooldown", pipeline.disabledMovementTicks > 0);

    /* CLIKMENU.C:167-169: turn commands standing on stairs take the stairs
     * before F0284_CHAMPION_SetPartyDirection.  F0364 removes the party from
     * the source stairs square with a destination-not-on-square F0267 call;
     * MOVESENS.C:819-822 then defers cross-map arrival to the new-party-map
     * path instead of firing an immediate destination walk-on sensor.
     */
    setup_two_level_stairs_dungeon(&dungeon, maps, tiles, level0, level1);
    set_sq(level0, 5, 2, 2, sq(DUNGEON_ELEMENT_STAIRS, 0));
    set_sq(level1, 5, 2, 2, sq(DUNGEON_ELEMENT_STAIRS, 0));
    setup_party(&party, 2, 2, DIR_WEST, 1);
    DM1_V1_MovementPipeline_InitPc34Compat(&pipeline);
    pipeline.disabledMovementTicks = 7;
    DM1_V1_MovementPipeline_EnqueueInputPc34Compat(&pipeline,
        key_event(0xAB36));
    DM1_V1_MovementPipeline_ProcessOneTickPc34Compat(
        &pipeline, &dungeon, &things, &party, NULL, &result);

    EXPECT("stairs_turn_transition", result.core.stairTransitionApplied == 1);
    EXPECT("stairs_turn_marked_turn", result.core.turnApplied == 1);
    EXPECT("stairs_turn_no_regular_step", result.core.stepApplied == 0);
    EXPECT("stairs_turn_bypasses_movement_gate", result.core.queue.dequeued == 1);
    EXPECT("stairs_turn_source_walk_off", result.core.stairSourceLeaveProcessed == 1);
    EXPECT("stairs_turn_no_target_walk_off", result.core.stairTargetLeaveProcessed == 0);
    EXPECT("stairs_turn_destination_enter_deferred", result.core.stairDestinationEnterDeferred == 1);
    EXPECT_INT("stairs_turn_no_immediate_destination_enter", result.core.enterEffects.count, 0);
    EXPECT_INT("stairs_turn_no_step_stamina", result.core.staminaAffectedCount, 0);
    EXPECT_INT("stairs_turn_map", party.mapIndex, 1);
    EXPECT_INT("stairs_turn_x", party.mapX, 2);
    EXPECT_INT("stairs_turn_y", party.mapY, 2);
    EXPECT_INT("stairs_turn_keeps_existing_cooldown", pipeline.disabledMovementTicks, 7);
    EXPECT("stairs_turn_viewport_dirty", result.viewportDirty == 1);

    /* CLIKMENU.C F0364:135-139 owns the same F0284 rotation for a
     * forward stair entry, backward departure and turn on the stair.
     * Source stairs exit E; the input's ordinary turn must not run too. */
    for (int mode = 0; mode < 3; ++mode) {
        static const unsigned char cells[3] = {0, 1, 3};
        static const unsigned char directions[3] = {0, 2, 3};
        setup_two_level_stairs_dungeon(&dungeon, maps, tiles, level0, level1);
        set_sq(level0, 5, 2, 1, sq(DUNGEON_ELEMENT_STAIRS, 0));
        set_sq(level1, 5, 2, 1, sq(DUNGEON_ELEMENT_STAIRS, 0));
        setup_party(&party, 2, mode == 0 ? 2 : 1, DIR_NORTH, 3);
        for (int hero = 0; hero < 3; ++hero) {
            party.champions[hero].cell = cells[hero];
            party.champions[hero].direction = directions[hero];
            party.champions[hero].stamina.current = 100;
            party.champions[hero].stamina.maximum = 100;
        }
        DM1_V1_MovementPipeline_InitPc34Compat(&pipeline);
        DM1_V1_MovementPipeline_EnqueueInputPc34Compat(&pipeline,
            key_event(mode == 0 ? 0xAB35 : mode == 1 ? 0xAB32 : 0xAB36));
        DM1_V1_MovementPipeline_ProcessOneTickPc34Compat(
            &pipeline, &dungeon, &things, &party, NULL, &result);
        EXPECT_INT("stairs_formation_transition", result.core.stairTransitionApplied, 1);
        EXPECT_INT("stairs_formation_no_regular_step", result.core.stepApplied, 0);
        EXPECT_INT("stairs_formation_target_map", party.mapIndex, 1);
        EXPECT_INT("stairs_formation_target_x", party.mapX, 2);
        EXPECT_INT("stairs_formation_target_y", party.mapY, 1);
        EXPECT_INT("stairs_formation_exit_east", party.direction, DIR_EAST);
        for (int hero = 0; hero < 3; ++hero) {
            EXPECT_INT("stairs_formation_cell_once", party.champions[hero].cell, (cells[hero] + 1) & 3);
            EXPECT_INT("stairs_formation_direction_once", party.champions[hero].direction, (directions[hero] + 1) & 3);
            EXPECT_INT("stairs_formation_health_unchanged", party.champions[hero].hp.current, 100);
        }
    }
}


static int viewport_draw_order_index_for_square(DM1_ViewSquareIndex square)
{
    size_t i;

    for (i = 0; i < dm1_viewport_3d_draw_order_count(); ++i) {
        const DM1_ViewportDrawStep* step = dm1_viewport_3d_get_draw_order_step(i);
        if (step && step->square == square) {
            return (int)i;
        }
    }
    return -1;
}


/* ---- Test: consolidated command→movement→viewport wall-order source lock ---- */
static void test_command_movement_viewport_wall_order_source_lock(void)
{
    struct DungeonDatState_Compat dungeon;
    struct DungeonMapDesc_Compat map;
    struct DungeonMapTiles_Compat tiles;
    unsigned char squares[10 * 10];
    struct PartyState_Compat party;
    struct Dm1V1MovementPipelinePc34Compat pipeline;
    struct Dm1V1MovementPipelineResultPc34Compat result;
    const char* movementEvidence;
    const char* viewportEvidence;
    const DM1_ViewportDrawStep* step;
    const DM1_ViewportWallDrawSpec* wall;

    setup_dungeon(&dungeon, &map, &tiles, squares, 10, 10);
    setup_party(&party, 5, 5, DIR_NORTH, 1);
    DM1_V1_MovementPipeline_InitPc34Compat(&pipeline);

    DM1_V1_MovementPipeline_EnqueueInputPc34Compat(&pipeline, key_event(0xAB35));
    DM1_V1_MovementPipeline_ProcessOneTickPc34Compat(
        &pipeline, &dungeon, NULL, &party, NULL, &result);

    EXPECT_INT("cmd_move_view.command", result.provenance.commandAccepted, 1);
    EXPECT_INT("cmd_move_view.movement", result.provenance.movementApplied, 1);
    EXPECT_INT("cmd_move_view.viewport", result.provenance.viewportPresent, 1);
    EXPECT_INT("cmd_move_view.no_original_runtime_claim", result.provenance.originalRuntimeObserved, 0);
    EXPECT_INT("cmd_move_view.no_pixel_claim", result.provenance.noPixelParityClaim, 1);

    movementEvidence = DM1_V1_MovementPipeline_SourceEvidencePc34Compat();
    EXPECT("cmd_move_view.evidence.command_mouse", strstr(movementEvidence, "COMMAND.C:106-114") != NULL);
    EXPECT("cmd_move_view.evidence.command_keyboard", strstr(movementEvidence, "COMMAND.C:252-260") != NULL);
    EXPECT("cmd_move_view.evidence.f0380_gate", strstr(movementEvidence, "COMMAND.C:2075-2099") != NULL);
    EXPECT("cmd_move_view.evidence.f0380_dispatch", strstr(movementEvidence, "COMMAND.C:2150-2156") != NULL);
    EXPECT("cmd_move_view.evidence.f0366_deltas", strstr(movementEvidence, "CLIKMENU.C:224-233") != NULL);
    EXPECT("cmd_move_view.evidence.f0366_collision", strstr(movementEvidence, "CLIKMENU.C:278-323") != NULL);
    EXPECT("cmd_move_view.evidence.f0366_timing", strstr(movementEvidence, "CLIKMENU.C:325-346") != NULL);
    EXPECT("cmd_move_view.evidence.gameloop_cooldown", strstr(movementEvidence, "GAMELOOP.C:150-155") != NULL);
    EXPECT("cmd_move_view.evidence.projectile_precheck", strstr(movementEvidence, "MOVESENS.C:433-435") != NULL);
    EXPECT("cmd_move_view.evidence.post_move_teleporter", strstr(movementEvidence, "MOVESENS.C:475-535") != NULL);
    EXPECT("cmd_move_view.evidence.post_move_pit", strstr(movementEvidence, "MOVESENS.C:538-606") != NULL);
    EXPECT("cmd_move_view.evidence.fall_damage_fanout", strstr(movementEvidence, "CHAMPION.C:1991-2022") != NULL);
    EXPECT("cmd_move_view.evidence.fall_damage_kill_threshold", strstr(movementEvidence, "CHAMPION.C:1689-1737") != NULL);
    EXPECT("cmd_move_view.evidence.fall_party_dead", strstr(movementEvidence, "CHAMPION.C:1552-1668") != NULL);
    EXPECT("cmd_move_view.evidence.group_interlock", strstr(movementEvidence, "MOVESENS.C:830-887") != NULL);
    EXPECT("cmd_move_view.evidence.projectile_sensor_exception", strstr(movementEvidence, "MOVESENS.C:893-897") != NULL);
    EXPECT("cmd_move_view.evidence.viewport_order", strstr(movementEvidence, "DUNVIEW.C:8446-8542") != NULL);
    EXPECT("cmd_move_view.evidence.viewport_blit", strstr(movementEvidence, "DUNVIEW.C:8609-8610") != NULL);
    EXPECT("cmd_move_view.evidence.drawview_blit", strstr(movementEvidence, "DRAWVIEW.C:721-722") != NULL);

    viewportEvidence = dm1_viewport_3d_source_evidence();
    EXPECT("cmd_move_view.viewport_evidence.order", strstr(viewportEvidence, "DUNVIEW.C:8446-8542") != NULL);
    EXPECT("cmd_move_view.viewport_evidence.restore", strstr(viewportEvidence, "DUNVIEW.C:8577-8579") != NULL);
    EXPECT("cmd_move_view.viewport_evidence.f0097", strstr(viewportEvidence, "DRAWVIEW.C:721-722") != NULL);

    EXPECT_INT("cmd_move_view.draw_order.count", (int)dm1_viewport_3d_draw_order_count(), 19);
    step = dm1_viewport_3d_get_draw_order_step(3);
    EXPECT("cmd_move_view.draw_order.03", step && step->square == DM1_VIEW_SQUARE_D3L2 && strstr(step->source_lines, "8478-8482") != NULL);
    step = dm1_viewport_3d_get_draw_order_step(4);
    EXPECT("cmd_move_view.draw_order.04", step && step->square == DM1_VIEW_SQUARE_D3R2 && strstr(step->source_lines, "8483-8486") != NULL);
    step = dm1_viewport_3d_get_draw_order_step(18);
    EXPECT("cmd_move_view.draw_order.18", step && step->square == DM1_VIEW_SQUARE_D0C && strstr(step->source_lines, "8542") != NULL);

    EXPECT_INT("cmd_move_view.wall_bucket.d3l2", viewport_draw_order_index_for_square(DM1_VIEW_SQUARE_D3L2), 3);
    EXPECT_INT("cmd_move_view.wall_bucket.d3r2", viewport_draw_order_index_for_square(DM1_VIEW_SQUARE_D3R2), 4);
    EXPECT_INT("cmd_move_view.wall_bucket.d3l", viewport_draw_order_index_for_square(DM1_VIEW_SQUARE_D3L), 5);
    EXPECT_INT("cmd_move_view.wall_bucket.d3r", viewport_draw_order_index_for_square(DM1_VIEW_SQUARE_D3R), 6);
    EXPECT_INT("cmd_move_view.wall_bucket.d3c", viewport_draw_order_index_for_square(DM1_VIEW_SQUARE_D3C), 7);
    EXPECT_INT("cmd_move_view.wall_bucket.d2l2", viewport_draw_order_index_for_square(DM1_VIEW_SQUARE_D2L2), 8);
    EXPECT_INT("cmd_move_view.wall_bucket.d2r2", viewport_draw_order_index_for_square(DM1_VIEW_SQUARE_D2R2), 9);
    EXPECT_INT("cmd_move_view.wall_bucket.d2l", viewport_draw_order_index_for_square(DM1_VIEW_SQUARE_D2L), 10);
    EXPECT_INT("cmd_move_view.wall_bucket.d2r", viewport_draw_order_index_for_square(DM1_VIEW_SQUARE_D2R), 11);
    EXPECT_INT("cmd_move_view.wall_bucket.d2c", viewport_draw_order_index_for_square(DM1_VIEW_SQUARE_D2C), 12);
    EXPECT_INT("cmd_move_view.wall_bucket.d1l", viewport_draw_order_index_for_square(DM1_VIEW_SQUARE_D1L), 13);
    EXPECT_INT("cmd_move_view.wall_bucket.d1r", viewport_draw_order_index_for_square(DM1_VIEW_SQUARE_D1R), 14);
    EXPECT_INT("cmd_move_view.wall_bucket.d1c", viewport_draw_order_index_for_square(DM1_VIEW_SQUARE_D1C), 15);
    EXPECT_INT("cmd_move_view.wall_bucket.d0l", viewport_draw_order_index_for_square(DM1_VIEW_SQUARE_D0L), 16);
    EXPECT_INT("cmd_move_view.wall_bucket.d0r", viewport_draw_order_index_for_square(DM1_VIEW_SQUARE_D0R), 17);

    wall = dm1_viewport_3d_get_wall_draw_spec_for_square(DM1_VIEW_SQUARE_D3L2);
    EXPECT("cmd_move_view.wall.d3l2", wall && wall->native_wall == DM1_WALL_D3L2 && wall->parity_wall == DM1_WALL_D3R2 && wall->wall_case_returns);
    wall = dm1_viewport_3d_get_wall_draw_spec_for_square(DM1_VIEW_SQUARE_D3C);
    EXPECT("cmd_move_view.wall.d3c_front", wall && wall->center_wall && wall->front_alcove_reveals_contents && strstr(wall->source_lines, "6707-6714") != NULL);
    wall = dm1_viewport_3d_get_wall_draw_spec_for_square(DM1_VIEW_SQUARE_D2C);
    EXPECT("cmd_move_view.wall.d2c", wall && wall->center_wall && wall->front_alcove_reveals_contents && strstr(wall->occlusion_source_lines, "7312") != NULL);
    wall = dm1_viewport_3d_get_wall_draw_spec_for_square(DM1_VIEW_SQUARE_D1L);
    EXPECT("cmd_move_view.wall.d1l_side", wall && !wall->center_wall && wall->wall_case_returns && strstr(wall->source_lines, "7445-7455") != NULL);
    wall = dm1_viewport_3d_get_wall_draw_spec_for_square(DM1_VIEW_SQUARE_D0R);
    EXPECT("cmd_move_view.wall.d0r_side", wall && !wall->center_wall && wall->wall_case_returns && strstr(wall->occlusion_source_lines, "8144") != NULL);
}

static void test_rejected_pit_effect_stops_pipeline(void)
{
    struct DungeonDatState_Compat dungeon;
    struct DungeonMapDesc_Compat maps[2];
    struct DungeonMapTiles_Compat tiles[2];
    unsigned char level0[25], level1[25];
    struct PartyState_Compat party;
    struct Dm1V1MovementPipelinePc34Compat pipeline;
    struct Dm1V1MovementPipelineResultPc34Compat result;
    int calls = 0;

    setup_two_level_stairs_dungeon(&dungeon, maps, tiles, level0, level1);
    set_sq(level0, 5, 2, 1, sq(DUNGEON_ELEMENT_PIT, 0x08));
    setup_party(&party, 2, 2, DIR_NORTH, 1);
    DM1_V1_MovementPipeline_InitPc34Compat(&pipeline);
    pipeline.pitEffect = reject_pit_hop;
    pipeline.pitEffectContext = &calls;
    DM1_V1_MovementPipeline_EnqueueInputPc34Compat(&pipeline, key_event(0xAB35));

    EXPECT_INT("rejected_pit_pipeline_result",
        DM1_V1_MovementPipeline_ProcessOneTickPc34Compat(
            &pipeline, &dungeon, NULL, &party, NULL, &result), 0);
    EXPECT_INT("rejected_pit_callback_called", calls, 1);
    EXPECT_INT("rejected_pit_not_resolved", result.postMoveResolved, 0);
    EXPECT_INT("rejected_pit_no_final_map_commit", party.mapIndex, 0);
}

/* ---- Test: F0267 post-move environment side effects: pit + teleporter ---- */
static void test_post_move_environment_side_effects(void)
{
    struct DungeonDatState_Compat dungeon;
    struct DungeonMapDesc_Compat maps[2];
    struct DungeonMapTiles_Compat tiles[2];
    unsigned char level0[5 * 5];
    unsigned char level1[5 * 5];
    struct PartyState_Compat party;
    struct Dm1V1MovementPipelinePc34Compat pipeline;
    struct Dm1V1MovementPipelineResultPc34Compat result;

    /* MOVESENS.C:538-606: after a legal step onto an open, non-imaginary
     * pit, F0267 chains to the lower map and applies 20 fall damage to each
     * living champion.  This is not just position bookkeeping: the pipeline
     * must publish the map transition and HP side effect together. */
    setup_two_level_stairs_dungeon(&dungeon, maps, tiles, level0, level1);
    set_sq(level0, 5, 2, 1, sq(DUNGEON_ELEMENT_PIT, 0x08));
    setup_party(&party, 2, 2, DIR_NORTH, 1);
    DM1_V1_MovementPipeline_InitPc34Compat(&pipeline);
    DM1_V1_MovementPipeline_EnqueueInputPc34Compat(&pipeline, key_event(0xAB35));
    DM1_V1_MovementPipeline_ProcessOneTickPc34Compat(
        &pipeline, &dungeon, NULL, &party, NULL, &result);

    EXPECT("post_pit_step_applied", result.core.stepApplied == 1);
    EXPECT("post_pit_resolved", result.postMoveResolved == 1);
    EXPECT_INT("post_pit_count", result.postMove.pitCount, 1);
    EXPECT_INT("post_pit_map", party.mapIndex, 1);
    EXPECT_INT("post_pit_x", party.mapX, 2);
    EXPECT_INT("post_pit_y", party.mapY, 1);
    EXPECT_INT("post_pit_damage_recorded", result.postMove.championFallDamage[0], 20);
    EXPECT_INT("post_pit_no_death_recorded", result.postMove.championFallKilled[0], 0);
    EXPECT_INT("post_pit_party_survives", result.postMove.partyKilledByFall, 0);
    EXPECT_INT("post_pit_hp_applied", party.champions[0].hp.current, 80);
    EXPECT_INT("post_pit_any_movement", result.anyMovementOccurred, 1);

    /* ReDMCSB MOVESENS.C F0267 lines 538-606 resolves the open pit
     * before MOVESENS.C F0276 lines 799-818 publishes party leave/enter
     * sensors.  The pit square is an intermediate transition square: the
     * fall damage and final map tuple precede the lower-map destination
     * sensor. MOVESENS.C:817-822 defers that addition to GAMELOOP.C:60-61
     * after F0003. The 31/62 values below are synthetic adapter trace tags,
     * not claims about native raw local-effect operands. */
    {
        struct DungeonThings_Compat things;
        unsigned short firstThings[2];
        struct DungeonSensor_Compat sensors[2];
        struct SensorEffectList_Compat deferredEnter;

        setup_two_level_stairs_dungeon(&dungeon, maps, tiles, level0, level1);
        set_sq(level0, 5, 2, 1,
            sq(DUNGEON_ELEMENT_PIT, DUNGEON_SQUARE_MASK_THING_LIST | 0x08));
        set_sq(level1, 5, 2, 1,
            sq(DUNGEON_ELEMENT_CORRIDOR, DUNGEON_SQUARE_MASK_THING_LIST));
        memset(&things, 0, sizeof(things));
        memset(sensors, 0, sizeof(sensors));
        firstThings[0] = thing_ref(THING_TYPE_SENSOR, 0);
        firstThings[1] = thing_ref(THING_TYPE_SENSOR, 1);
        sensors[0].next = THING_ENDOFLIST;
        sensors[0].sensorType = DM1_SENSOR_FLOOR_PARTY;
        sensors[0].sensorData = 0;
        sensors[0].localEffect = 1;
        sensors[0].localMultiple = 31;
        sensors[1].next = THING_ENDOFLIST;
        sensors[1].sensorType = DM1_SENSOR_FLOOR_PARTY;
        sensors[1].sensorData = 0;
        sensors[1].localEffect = 1;
        sensors[1].localMultiple = 62;
        things.loaded = 1;
        things.squareFirstThings = firstThings;
        things.squareFirstThingCount = 2;
        things.sensors = sensors;
        things.sensorCount = 2;

        setup_party(&party, 2, 2, DIR_NORTH, 1);
        DM1_V1_MovementPipeline_InitPc34Compat(&pipeline);
        DM1_V1_MovementPipeline_EnqueueInputPc34Compat(&pipeline, key_event(0xAB35));
        DM1_V1_MovementPipeline_ProcessOneTickPc34Compat(
            &pipeline, &dungeon, &things, &party, NULL, &result);

        EXPECT_INT("post_pit_sensor_gate_step_applied", result.core.stepApplied, 1);
        EXPECT_INT("post_pit_sensor_gate_pit_count", result.postMove.pitCount, 1);
        EXPECT_INT("post_pit_sensor_gate_map", party.mapIndex, 1);
        EXPECT_INT("post_pit_sensor_gate_x", party.mapX, 2);
        EXPECT_INT("post_pit_sensor_gate_y", party.mapY, 1);
        EXPECT_INT("post_pit_sensor_gate_damage", result.postMove.championFallDamage[0], 20);
        EXPECT_INT("post_pit_sensor_gate_hp", party.champions[0].hp.current, 80);
        EXPECT_INT("post_pit_sensor_gate_enter_deferred_before_f0003", result.core.enterEffects.count, 0);
        /* Independently exercise the deferred source adapter at the final
         * tuple. Live F0003/C08 entry ownership is covered by M10/M11 tests;
         * this pure pipeline fixture does not execute a map handoff. */
        memset(&deferredEnter, 0, sizeof(deferredEnter));
        EXPECT("post_pit_sensor_gate_deferred_adapter",
            F0719_SENSOR_ProcessPartyEnterLeaveWithParty_Compat(
                &dungeon, &things, party.mapIndex, party.mapX, party.mapY,
                SENSOR_EVENT_WALK_ON, 0, &party, THING_NONE, &deferredEnter));
        EXPECT_INT("post_pit_sensor_gate_deferred_enter_count", deferredEnter.count, 1);
        EXPECT_INT("post_pit_sensor_gate_landing_text",
            deferredEnter.effects[0].textIndex, 62);
        EXPECT_INT("post_pit_sensor_gate_not_intermediate",
            deferredEnter.effects[0].textIndex == 31, 0);
    }

    setup_two_level_stairs_dungeon(&dungeon, maps, tiles, level0, level1);
    set_sq(level0, 5, 2, 1, sq(DUNGEON_ELEMENT_PIT, 0x08));
    setup_party(&party, 2, 2, DIR_NORTH, 1);
    party.champions[0].hp.current = 15;
    DM1_V1_MovementPipeline_InitPc34Compat(&pipeline);
    DM1_V1_MovementPipeline_EnqueueInputPc34Compat(&pipeline, key_event(0xAB35));
    DM1_V1_MovementPipeline_ProcessOneTickPc34Compat(
        &pipeline, &dungeon, NULL, &party, NULL, &result);

    EXPECT_INT("post_pit_lethal_damage_recorded", result.postMove.championFallDamage[0], 20);
    EXPECT_INT("post_pit_lethal_champion_recorded", result.postMove.championFallKilled[0], 1);
    EXPECT_INT("post_pit_lethal_party_recorded", result.postMove.partyKilledByFall, 1);
    EXPECT_INT("post_pit_lethal_hp_applied", party.champions[0].hp.current, 0);

    /* MOVESENS.C:475-535: teleporters only fire when open and scoped for
     * objects/party, then move the party to the target and apply absolute or
     * relative rotation before normal post-move completion. */
    {
        struct DungeonDatState_Compat tdungeon;
        struct DungeonMapDesc_Compat tmap;
        struct DungeonMapTiles_Compat ttiles;
        unsigned char tsquares[6 * 6];
        struct DungeonThings_Compat things;
        unsigned short firstThings[6 * 6];
        struct DungeonTeleporter_Compat teleporters[1];
        int i;

        setup_dungeon(&tdungeon, &tmap, &ttiles, tsquares, 6, 6);
        memset(&things, 0, sizeof(things));
        memset(teleporters, 0, sizeof(teleporters));
        for (i = 0; i < 6 * 6; ++i) firstThings[i] = THING_ENDOFLIST;
        things.loaded = 1;
        things.squareFirstThings = firstThings;
        things.squareFirstThingCount = 6 * 6;
        things.teleporters = teleporters;
        things.teleporterCount = 1;
        firstThings[1] = thing_ref(THING_TYPE_TELEPORTER, 0);
        set_sq(tsquares, 6, 3, 2,
            sq(DUNGEON_ELEMENT_TELEPORTER, DUNGEON_SQUARE_MASK_THING_LIST));
        set_sq(tsquares, 6, 1, 4,
            sq(DUNGEON_ELEMENT_CORRIDOR, DUNGEON_SQUARE_MASK_THING_LIST));
        teleporters[0].next = THING_ENDOFLIST;
        teleporters[0].targetMapIndex = 0;
        teleporters[0].targetMapX = 1;
        teleporters[0].targetMapY = 4;
        teleporters[0].rotation = DIR_SOUTH;
        teleporters[0].absoluteRotation = 1;
        teleporters[0].scope = 0x02;

        set_sq(tsquares, 6, 3, 2,
            sq(DUNGEON_ELEMENT_TELEPORTER, DUNGEON_SQUARE_MASK_THING_LIST));
        setup_party(&party, 2, 2, DIR_EAST, 1);
        DM1_V1_MovementPipeline_InitPc34Compat(&pipeline);
        DM1_V1_MovementPipeline_EnqueueInputPc34Compat(&pipeline, key_event(0xAB35));
        DM1_V1_MovementPipeline_ProcessOneTickPc34Compat(
            &pipeline, &tdungeon, &things, &party, NULL, &result);
        EXPECT_INT("post_teleporter_closed_no_chain", result.postMove.teleporterCount, 0);
        EXPECT_INT("post_teleporter_closed_x", party.mapX, 3);
        EXPECT_INT("post_teleporter_closed_y", party.mapY, 2);
        EXPECT_INT("post_teleporter_closed_dir", party.direction, DIR_EAST);

        set_sq(tsquares, 6, 3, 2,
            sq(DUNGEON_ELEMENT_TELEPORTER, 0x08 | DUNGEON_SQUARE_MASK_THING_LIST));
        setup_party(&party, 2, 2, DIR_EAST, 1);
        DM1_V1_MovementPipeline_InitPc34Compat(&pipeline);
        DM1_V1_MovementPipeline_EnqueueInputPc34Compat(&pipeline, key_event(0xAB35));
        DM1_V1_MovementPipeline_ProcessOneTickPc34Compat(
            &pipeline, &tdungeon, &things, &party, NULL, &result);
        EXPECT_INT("post_teleporter_count", result.postMove.teleporterCount, 1);
        EXPECT_INT("post_teleporter_final_x", party.mapX, 1);
        EXPECT_INT("post_teleporter_final_y", party.mapY, 4);
        EXPECT_INT("post_teleporter_abs_rotation", party.direction, DIR_SOUTH);
        EXPECT_INT("post_teleporter_any_movement", result.anyMovementOccurred, 1);

        /* F0267:503-518 calls F0284, not a party-direction assignment.
         * Exercise both absolute N/E and relative rotation with three
         * distinct cells and one independently facing champion. */
        for (int rotationCase = 0; rotationCase < 3; ++rotationCase) {
            static const unsigned char cells[3] = {1, 2, 0};
            static const unsigned char directions[3] = {1, 3, 0};
            int delta = rotationCase == 0 ? 3 : rotationCase == 1 ? 0 : 2;
            setup_party(&party, 2, 2, DIR_EAST, 3);
            for (int hero = 0; hero < 3; ++hero) {
                party.champions[hero].cell = cells[hero];
                party.champions[hero].direction = directions[hero];
            }
            teleporters[0].absoluteRotation = rotationCase != 2;
            teleporters[0].rotation = rotationCase == 0 ? DIR_NORTH :
                rotationCase == 1 ? DIR_EAST : DIR_SOUTH;
            DM1_V1_MovementPipeline_InitPc34Compat(&pipeline);
            DM1_V1_MovementPipeline_EnqueueInputPc34Compat(
                &pipeline, key_event(0xAB35));
            DM1_V1_MovementPipeline_ProcessOneTickPc34Compat(
                &pipeline, &tdungeon, &things, &party, NULL, &result);
            EXPECT_INT("post_tp_formation_one_hop", result.postMove.teleporterCount, 1);
            EXPECT_INT("post_tp_formation_party_direction", party.direction, (DIR_EAST + delta) & 3);
            for (int hero = 0; hero < 3; ++hero) {
                EXPECT_INT("post_tp_formation_cell", party.champions[hero].cell, (cells[hero] + delta) & 3);
                EXPECT_INT("post_tp_formation_direction", party.champions[hero].direction, (directions[hero] + delta) & 3);
                EXPECT_INT("post_tp_formation_hp_unchanged", party.champions[hero].hp.current, 100);
            }
        }
        teleporters[0].absoluteRotation = 1;
        teleporters[0].rotation = DIR_SOUTH;

        /* MOVESENS.C:438-606 resolves the teleporter chain before
         * MOVESENS.C:799-818 fires party leave/enter sensors.  A successful
         * step onto an open teleporter must therefore publish the final
         * target square enter sensor, not the intermediate teleporter
         * square sensor, even if the teleporter square carries its own sensor. */
        {
            struct DungeonSensor_Compat sensors[2];
            struct DungeonGroup_Compat groups[1];
            int teleporterCompactSftIndex = 1;
            int landingCompactSftIndex = 0;
            memset(sensors, 0, sizeof(sensors));
            memset(groups, 0, sizeof(groups));
            sensors[0].next = THING_ENDOFLIST;
            sensors[0].sensorType = DM1_SENSOR_FLOOR_PARTY;
            sensors[0].sensorData = 0;
            sensors[0].localEffect = 1;
            sensors[0].localMultiple = 11;
            sensors[1].next = THING_ENDOFLIST;
            sensors[1].sensorType = DM1_SENSOR_FLOOR_PARTY;
            sensors[1].sensorData = 0;
            sensors[1].localEffect = 1;
            sensors[1].localMultiple = 22;
            groups[0].next = thing_ref(THING_TYPE_SENSOR, 1);
            things.sensors = sensors;
            things.sensorCount = 2;
            things.groups = groups;
            things.groupCount = 1;
            teleporters[0].next = thing_ref(THING_TYPE_SENSOR, 0);
            firstThings[teleporterCompactSftIndex] = thing_ref(THING_TYPE_TELEPORTER, 0);
            firstThings[landingCompactSftIndex] = thing_ref(THING_TYPE_GROUP, 0);

            setup_party(&party, 2, 2, DIR_EAST, 1);
            DM1_V1_MovementPipeline_InitPc34Compat(&pipeline);
            EXPECT_INT("post_teleporter_intermediate_sft_sensor",
                firstThings[teleporterCompactSftIndex], thing_ref(THING_TYPE_TELEPORTER, 0));
            DM1_V1_MovementPipeline_EnqueueInputPc34Compat(&pipeline, key_event(0xAB35));
            DM1_V1_MovementPipeline_ProcessOneTickPc34Compat(
                &pipeline, &tdungeon, &things, &party, NULL, &result);
            EXPECT_INT("post_teleporter_group_delete_before_enter",
                result.postMoveDestinationGroupDeleted, 1);
            EXPECT_INT("post_teleporter_deleted_group_thing",
                result.postMoveDeletedGroupThing, thing_ref(THING_TYPE_GROUP, 0));
            EXPECT_INT("post_teleporter_group_unlinked_before_enter",
                firstThings[landingCompactSftIndex], thing_ref(THING_TYPE_SENSOR, 1));
            EXPECT_INT("post_teleporter_sensor_order_final_enter_count", result.core.enterEffects.count, 1);
            EXPECT_INT("post_teleporter_sensor_order_final_enter_text", result.core.enterEffects.effects[0].textIndex, 22);
            EXPECT_INT("post_teleporter_sensor_order_not_intermediate", result.core.enterEffects.effects[0].textIndex == 11, 0);
        }
    }

    /* MOVESENS.C:810-818 deletes a group already on the party
     * destination before destination enter sensors.  CLIKMENU.C:291-313
     * intentionally lets an empty party overrun a group before F0267, so the
     * same deletion has to run on the non-teleporter/non-pit path too. */
    {
        struct DungeonDatState_Compat gdungeon;
        struct DungeonMapDesc_Compat gmap;
        struct DungeonMapTiles_Compat gtiles;
        unsigned char gsquares[5 * 5];
        struct DungeonThings_Compat gthings;
        unsigned short gfirstThings[1];
        struct DungeonGroup_Compat groups[1];
        struct DungeonSensor_Compat sensors[1];

        setup_dungeon(&gdungeon, &gmap, &gtiles, gsquares, 5, 5);
        memset(&gthings, 0, sizeof(gthings));
        memset(groups, 0, sizeof(groups));
        memset(sensors, 0, sizeof(sensors));
        set_sq(gsquares, 5, 2, 1,
            sq(DUNGEON_ELEMENT_CORRIDOR, DUNGEON_SQUARE_MASK_THING_LIST));
        gfirstThings[0] = thing_ref(THING_TYPE_GROUP, 0);
        groups[0].next = thing_ref(THING_TYPE_SENSOR, 0);
        sensors[0].next = THING_ENDOFLIST;
        sensors[0].sensorType = DM1_SENSOR_FLOOR_THERON_PARTY_CREATURE_OBJECT;
        sensors[0].sensorData = 0;
        sensors[0].localEffect = 1;
        sensors[0].localMultiple = 77;
        gthings.loaded = 1;
        gthings.squareFirstThings = gfirstThings;
        gthings.squareFirstThingCount = 1;
        gthings.groups = groups;
        gthings.groupCount = 1;
        gthings.sensors = sensors;
        gthings.sensorCount = 1;

        setup_party(&party, 2, 2, DIR_NORTH, 0);
        DM1_V1_MovementPipeline_InitPc34Compat(&pipeline);
        DM1_V1_MovementPipeline_EnqueueInputPc34Compat(&pipeline, key_event(0xAB35));
        DM1_V1_MovementPipeline_ProcessOneTickPc34Compat(
            &pipeline, &gdungeon, &gthings, &party, NULL, &result);

        EXPECT_INT("post_normal_empty_party_group_step_applied", result.core.stepApplied, 1);
        EXPECT_INT("post_normal_empty_party_group_no_chain", result.postMove.transitioned, 0);
        EXPECT_INT("post_normal_empty_party_group_deleted",
            result.postMoveDestinationGroupDeleted, 1);
        EXPECT_INT("post_normal_empty_party_group_deleted_thing",
            result.postMoveDeletedGroupThing, thing_ref(THING_TYPE_GROUP, 0));
        EXPECT_INT("post_normal_empty_party_group_unlinked",
            gfirstThings[0], thing_ref(THING_TYPE_SENSOR, 0));
        EXPECT_INT("post_normal_empty_party_group_enter_sensor_count",
            result.core.enterEffects.count, 1);
        EXPECT_INT("post_normal_empty_party_group_enter_sensor_text",
            result.core.enterEffects.effects[0].textIndex, 77);
        EXPECT_INT("post_normal_empty_party_group_x", party.mapX, 2);
        EXPECT_INT("post_normal_empty_party_group_y", party.mapY, 1);

        /* A sensor in front of the group: the raw record's link has to change
         * together with the decoded one, or the freed group stays reachable. */
        {
            unsigned char rawSensors[8] = {0};
            const unsigned short group = thing_ref(THING_TYPE_GROUP, 0);
            gfirstThings[0] = thing_ref(THING_TYPE_SENSOR, 0);
            sensors[0].next = group;
            rawSensors[0] = (unsigned char)(group & 0xffu);
            rawSensors[1] = (unsigned char)(group >> 8);
            groups[0].next = THING_ENDOFLIST;
            gthings.rawThingData[THING_TYPE_SENSOR] = rawSensors;
            gthings.thingCounts[THING_TYPE_SENSOR] = 1;
            setup_party(&party, 2, 2, DIR_NORTH, 0);
            DM1_V1_MovementPipeline_InitPc34Compat(&pipeline);
            DM1_V1_MovementPipeline_EnqueueInputPc34Compat(&pipeline, key_event(0xAB35));
            DM1_V1_MovementPipeline_ProcessOneTickPc34Compat(
                &pipeline, &gdungeon, &gthings, &party, NULL, &result);
            EXPECT_INT("group_behind_sensor_deleted",
                result.postMoveDestinationGroupDeleted, 1);
            EXPECT_INT("group_behind_sensor_decoded_link",
                sensors[0].next, THING_ENDOFLIST);
            EXPECT_INT("group_behind_sensor_raw_link",
                rawSensors[0] | (rawSensors[1] << 8), THING_ENDOFLIST);

            /* With a world owner, the owner removes the group itself. */
            groupClearCalls = 0;
            sensors[0].next = group;
            setup_party(&party, 2, 2, DIR_NORTH, 0);
            DM1_V1_MovementPipeline_InitPc34Compat(&pipeline);
            pipeline.clearDestinationGroup = count_group_clear;
            DM1_V1_MovementPipeline_EnqueueInputPc34Compat(&pipeline, key_event(0xAB35));
            DM1_V1_MovementPipeline_ProcessOneTickPc34Compat(
                &pipeline, &gdungeon, &gthings, &party, NULL, &result);
            EXPECT_INT("group_owner_called_once", groupClearCalls, 1);
            EXPECT_INT("group_owner_reported_thing",
                result.postMoveDeletedGroupThing, group);
        }
    }
}


/* ---- Test: F0267 pit fall preserves party inventory/hand state ---- */
static void test_pit_fall_preserves_inventory_hand_state(void)
{
    struct DungeonDatState_Compat dungeon;
    struct DungeonMapDesc_Compat maps[2];
    struct DungeonMapTiles_Compat tiles[2];
    unsigned char level0[5 * 5];
    unsigned char level1[5 * 5];
    struct PartyState_Compat party;
    struct Dm1V1MovementPipelinePc34Compat pipeline;
    struct Dm1V1MovementPipelineResultPc34Compat result;
    unsigned short beforeInventory[CHAMPION_SLOT_COUNT];
    int beforeActiveChampion;
    unsigned short beforeReadyHand;
    unsigned short beforeActionHand;
    int i;

    /* ReDMCSB MOVESENS.C F0267 lines 438-606 updates only the party
     * coordinates/map and fall damage while chaining through an open pit.
     * G0423 inventory state is a draw gate for falling view refresh, and
     * CHAMPION.C F0297/F0298 lines 243-298 own leader-hand mutation; a pit
     * fall must not clear or reshuffle champion inventory/hand slots. */
    setup_two_level_stairs_dungeon(&dungeon, maps, tiles, level0, level1);
    set_sq(level0, 5, 2, 1, sq(DUNGEON_ELEMENT_PIT, 0x08));
    setup_party(&party, 2, 2, DIR_NORTH, 1);
    party.activeChampionIndex = 0;
    party.champions[0].inventory[CHAMPION_SLOT_HAND_LEFT] = 0x1400u;
    party.champions[0].inventory[CHAMPION_SLOT_HAND_RIGHT] = 0x1801u;
    party.champions[0].inventory[CHAMPION_SLOT_BACKPACK_1] = 0x1c02u;
    party.champions[0].inventory[CHAMPION_SLOT_POUCH_1] = 0x2003u;
    memcpy(beforeInventory, party.champions[0].inventory, sizeof(beforeInventory));
    beforeActiveChampion = party.activeChampionIndex;
    beforeReadyHand = party.champions[0].inventory[CHAMPION_SLOT_HAND_LEFT];
    beforeActionHand = party.champions[0].inventory[CHAMPION_SLOT_HAND_RIGHT];

    DM1_V1_MovementPipeline_InitPc34Compat(&pipeline);
    DM1_V1_MovementPipeline_EnqueueInputPc34Compat(&pipeline, key_event(0xAB35));
    DM1_V1_MovementPipeline_ProcessOneTickPc34Compat(
        &pipeline, &dungeon, NULL, &party, NULL, &result);

    EXPECT_INT("pit_state_gate_step_applied", result.core.stepApplied, 1);
    EXPECT_INT("pit_state_gate_pit_count", result.postMove.pitCount, 1);
    EXPECT_INT("pit_state_gate_position_map", party.mapIndex, 1);
    EXPECT_INT("pit_state_gate_position_x", party.mapX, 2);
    EXPECT_INT("pit_state_gate_position_y", party.mapY, 1);
    EXPECT_INT("pit_state_gate_hp_changed", party.champions[0].hp.current, 80);
    EXPECT_INT("pit_state_gate_active_champion_preserved",
        party.activeChampionIndex, beforeActiveChampion);
    EXPECT_INT("pit_state_gate_ready_hand_preserved",
        party.champions[0].inventory[CHAMPION_SLOT_HAND_LEFT], beforeReadyHand);
    EXPECT_INT("pit_state_gate_action_hand_preserved",
        party.champions[0].inventory[CHAMPION_SLOT_HAND_RIGHT], beforeActionHand);
    for (i = 0; i < CHAMPION_SLOT_COUNT; ++i) {
        EXPECT_INT("pit_state_gate_inventory_slot_preserved",
            party.champions[0].inventory[i], beforeInventory[i]);
    }
}


/* ---- Test: direct pipeline command wrapper bypasses key/mouse routing ---- */
static void test_direct_command_wrapper_forward_step(void)
{
    struct DungeonDatState_Compat dungeon;
    struct DungeonMapDesc_Compat map;
    struct DungeonMapTiles_Compat tiles;
    unsigned char squares[10 * 10];
    struct PartyState_Compat party;
    struct Dm1V1MovementPipelinePc34Compat pipeline;
    struct Dm1V1MovementPipelineResultPc34Compat result;
    struct Dm1V1QueuedCommandPc34Compat queued;
    int enqueued;

    setup_dungeon(&dungeon, &map, &tiles, squares, 10, 10);
    setup_party(&party, 5, 5, DIR_NORTH, 1);
    DM1_V1_MovementPipeline_InitPc34Compat(&pipeline);

    enqueued = DM1_V1_MovementPipeline_EnqueueCommandPc34Compat(
        &pipeline, DM1_V1_COMMAND_MOVE_FORWARD, 0, 0);
    EXPECT_INT("direct_wrapper_enqueued", enqueued, 1);
    EXPECT_INT("direct_wrapper_peek", DM1_V1_InputCommandQueue_PeekPc34Compat(
        &pipeline.commandQueue, &queued), 1);
    EXPECT_INT("direct_wrapper_command", queued.command, DM1_V1_COMMAND_MOVE_FORWARD);

    DM1_V1_MovementPipeline_ProcessOneTickPc34Compat(
        &pipeline, &dungeon, NULL, &party, NULL, &result);
    EXPECT("direct_wrapper_step", result.core.stepApplied == 1);
    EXPECT_INT("direct_wrapper_x", party.mapX, 5);
    EXPECT_INT("direct_wrapper_y", party.mapY, 4);
    EXPECT_INT("direct_wrapper_dequeued", result.core.queue.dequeued, 1);
}

/* ---- Test: original keyboard-buffer route to first redraw ---- */
static void test_original_keyboard_buffer_forward_route_to_first_redraw(void)
{
    struct DungeonDatState_Compat dungeon;
    struct DungeonMapDesc_Compat map;
    struct DungeonMapTiles_Compat tiles;
    unsigned char squares[10 * 10];
    struct PartyState_Compat party;
    struct Dm1V1MovementPipelinePc34Compat pipeline;
    struct Dm1V1MovementPipelineResultPc34Compat result;
    DM1_V1_InputStatePc34 input;
    unsigned short transcript[2];
    unsigned int transcriptCount = 0u;

    setup_dungeon(&dungeon, &map, &tiles, squares, 10, 10);
    setup_party(&party, 5, 5, DIR_NORTH, 1);
    DM1_V1_MovementPipeline_InitPc34Compat(&pipeline);
    DM1_V1_Input_InitPc34Compat(&input);

    /* Source lock:
     * - INPUT.C:822-858 stores/extracts the 64-slot keyboard buffer.
     * - IO2.C:47-50 normalizes the shifted PC-34 up-arrow route to 0x004C.
     * - COMMAND.C:677-684 maps G0459 movement keyboard 0x004C to C003.
     * - COMMAND.C:1709-1813 F0361 queues the keyboard command.
     * - COMMAND.C:2045-2156 F0380 dequeues it and dispatches C003 to F0366.
     * - CLIKMENU.C:256-347 applies the forward step and arms the next redraw.
     *
     * The original runtime transcript blocker is represented here at the
     * keyboard-buffer boundary: F1097 stores one normalized key and F1098
     * extracts the same key before the command queue sees it.
     */
    EXPECT_INT("keyboard_buffer_store_i34e_forward", DM1_V1_Input_StoreKeyPc34Compat(&input, 0x004C), 1);
    EXPECT_INT("keyboard_buffer_available_after_store", DM1_V1_Input_KeyAvailablePc34Compat(&input), 1);

    while (DM1_V1_Input_KeyAvailablePc34Compat(&input)) {
        unsigned short key = DM1_V1_Input_GetKeyPc34Compat(&input);
        if (transcriptCount < (sizeof(transcript) / sizeof(transcript[0]))) {
            transcript[transcriptCount++] = key;
        }
        EXPECT_INT("keyboard_buffer_enqueue_to_pipeline",
            DM1_V1_MovementPipeline_EnqueueInputPc34Compat(
                &pipeline,
                (struct Dm1V1InputEventPc34Compat){ DM1_V1_INPUT_KIND_KEY, key, 0, 0, 0 }),
            1);
    }

    EXPECT_INT("keyboard_buffer_transcript_count", (int)transcriptCount, 1);
    EXPECT_INT("keyboard_buffer_transcript_key", transcript[0], 0x004C);
    EXPECT_INT("keyboard_buffer_empty_after_drain", DM1_V1_Input_KeyAvailablePc34Compat(&input), 0);
    EXPECT_INT("keyboard_buffer_command_queued", (int)pipeline.commandQueue.count, 1);

    EXPECT_INT("keyboard_buffer_process_tick",
        DM1_V1_MovementPipeline_ProcessOneTickPc34Compat(
            &pipeline, &dungeon, NULL, &party, NULL, &result),
        1);
    EXPECT_INT("keyboard_buffer_route_command_c003", result.core.queue.command, DM1_V1_COMMAND_MOVE_FORWARD);
    EXPECT_INT("keyboard_buffer_route_dequeued", result.core.queue.dequeued, 1);
    EXPECT_INT("keyboard_buffer_route_dispatched_move", result.core.queue.dispatchedMove, 1);
    EXPECT_INT("keyboard_buffer_route_step_applied", result.core.stepApplied, 1);
    EXPECT_INT("keyboard_buffer_route_party_x", party.mapX, 5);
    EXPECT_INT("keyboard_buffer_route_party_y", party.mapY, 4);
    EXPECT_INT("keyboard_buffer_route_first_redraw_core", result.core.viewportRedrawRequested, 1);
    EXPECT_INT("keyboard_buffer_route_first_redraw_pipeline", result.viewportDirty, 1);
}

/* ---- Test: mouse click movement command ---- */
static void test_mouse_movement(void)
{
    struct DungeonDatState_Compat dungeon;
    struct DungeonMapDesc_Compat map;
    struct DungeonMapTiles_Compat tiles;
    unsigned char squares[10 * 10];
    struct PartyState_Compat party;
    struct Dm1V1MovementPipelinePc34Compat pipeline;
    struct Dm1V1MovementPipelineResultPc34Compat result;
    struct Dm1V1InputEventPc34Compat ev;

    setup_dungeon(&dungeon, &map, &tiles, squares, 10, 10);
    setup_party(&party, 5, 5, DIR_NORTH, 1);
    DM1_V1_MovementPipeline_InitPc34Compat(&pipeline);

    /* Click in the forward movement button box (263-289, 125-145) */
    memset(&ev, 0, sizeof(ev));
    ev.kind = DM1_V1_INPUT_KIND_MOUSE;
    ev.x = 276;
    ev.y = 135;
    ev.buttonMask = DM1_V1_BUTTON_LEFT;
    DM1_V1_MovementPipeline_EnqueueInputPc34Compat(&pipeline, ev);

    DM1_V1_MovementPipeline_ProcessOneTickPc34Compat(
        &pipeline, &dungeon, NULL, &party, NULL, &result);
    EXPECT("mouse_fwd_step", result.core.stepApplied == 1);
    EXPECT_INT("mouse_fwd_y", party.mapY, 4);
}

/* ---- Test: F0267 teleporter rotation side effects ---- */
static void test_teleporter_rotation_parity_source_lock(void)
{
    DM1_V1_TeleporterDefPc34 teleporter;
    int outDirection;
    int outCell;
    const char* evidence;

    memset(&teleporter, 0, sizeof(teleporter));
    teleporter.destFacing = DIR_SOUTH;
    teleporter.absoluteRotation = 1;

    EXPECT_INT("teleporter_rotation_party_absolute_ok",
        DM1_V1_ApplyTeleporterRotationF0267Pc34Compat(
            DM1_V1_TELEPORTER_ROTATE_THING_PARTY_PC34, 0, &teleporter,
            DIR_EAST, 3, &outDirection, &outCell),
        1);
    EXPECT_INT("teleporter_rotation_party_absolute_direction", outDirection, DIR_SOUTH);
    EXPECT_INT("teleporter_rotation_party_absolute_cell_unchanged", outCell, 3);

    teleporter.absoluteRotation = 0;
    EXPECT_INT("teleporter_rotation_party_relative_ok",
        DM1_V1_ApplyTeleporterRotationF0267Pc34Compat(
            DM1_V1_TELEPORTER_ROTATE_THING_PARTY_PC34, 0, &teleporter,
            DIR_EAST, 3, &outDirection, &outCell),
        1);
    EXPECT_INT("teleporter_rotation_party_relative_direction", outDirection, DIR_WEST);
    EXPECT_INT("teleporter_rotation_party_relative_cell_unchanged", outCell, 3);

    teleporter.absoluteRotation = 1;
    EXPECT_INT("teleporter_rotation_projectile_absolute_ok",
        DM1_V1_ApplyTeleporterRotationF0267Pc34Compat(
            DM1_V1_TELEPORTER_ROTATE_THING_PROJECTILE_PC34, 0, &teleporter,
            DIR_EAST, 1, &outDirection, &outCell),
        1);
    EXPECT_INT("teleporter_rotation_projectile_absolute_direction", outDirection, DIR_SOUTH);
    EXPECT_INT("teleporter_rotation_projectile_absolute_cell", outCell, 1);

    teleporter.absoluteRotation = 0;
    EXPECT_INT("teleporter_rotation_projectile_relative_ok",
        DM1_V1_ApplyTeleporterRotationF0267Pc34Compat(
            DM1_V1_TELEPORTER_ROTATE_THING_PROJECTILE_PC34, 0, &teleporter,
            DIR_EAST, 1, &outDirection, &outCell),
        1);
    EXPECT_INT("teleporter_rotation_projectile_relative_direction", outDirection, DIR_WEST);
    EXPECT_INT("teleporter_rotation_projectile_relative_cell", outCell, 3);

    EXPECT_INT("teleporter_rotation_object_relative_ok",
        DM1_V1_ApplyTeleporterRotationF0267Pc34Compat(
            DM1_V1_TELEPORTER_ROTATE_THING_OBJECT_PC34, 0, &teleporter,
            DIR_EAST, 1, &outDirection, &outCell),
        1);
    EXPECT_INT("teleporter_rotation_object_relative_direction_ignored", outDirection, DIR_EAST);
    EXPECT_INT("teleporter_rotation_object_relative_cell", outCell, 3);

    teleporter.absoluteRotation = 1;
    EXPECT_INT("teleporter_rotation_object_absolute_ok",
        DM1_V1_ApplyTeleporterRotationF0267Pc34Compat(
            DM1_V1_TELEPORTER_ROTATE_THING_OBJECT_PC34, 0, &teleporter,
            DIR_EAST, 1, &outDirection, &outCell),
        1);
    EXPECT_INT("teleporter_rotation_object_absolute_direction_ignored", outDirection, DIR_EAST);
    EXPECT_INT("teleporter_rotation_object_absolute_cell_unchanged", outCell, 1);

    teleporter.absoluteRotation = 1;
    EXPECT_INT("teleporter_rotation_group_absolute_ok",
        DM1_V1_ApplyTeleporterRotationF0267Pc34Compat(
            DM1_V1_TELEPORTER_ROTATE_THING_GROUP_PC34, 0, &teleporter,
            DIR_EAST, 1, &outDirection, &outCell),
        1);
    EXPECT_INT("teleporter_rotation_group_absolute_direction", outDirection, DIR_SOUTH);
    EXPECT_INT("teleporter_rotation_group_absolute_cell_unchanged", outCell, 1);

    teleporter.absoluteRotation = 0;
    EXPECT_INT("teleporter_rotation_group_relative_ok",
        DM1_V1_ApplyTeleporterRotationF0267Pc34Compat(
            DM1_V1_TELEPORTER_ROTATE_THING_GROUP_PC34, 0, &teleporter,
            DIR_EAST, 1, &outDirection, &outCell),
        1);
    EXPECT_INT("teleporter_rotation_group_relative_direction", outDirection, DIR_WEST);
    EXPECT_INT("teleporter_rotation_group_relative_cell", outCell, 3);

    EXPECT_INT("teleporter_rotation_group_single_centered_ok",
        DM1_V1_ApplyTeleporterRotationF0267Pc34Compat(
            DM1_V1_TELEPORTER_ROTATE_THING_GROUP_PC34, 0, &teleporter,
            DIR_EAST, DM1_V1_GROUP_CELL_SINGLE_CENTERED_PC34, &outDirection, &outCell),
        1);
    EXPECT_INT("teleporter_rotation_group_single_centered_cell", outCell, DM1_V1_GROUP_CELL_SINGLE_CENTERED_PC34);

    {
        unsigned int groupDirections;
        unsigned int groupCells;
        EXPECT_INT("teleporter_rotation_group_packed_relative_ok",
            DM1_V1_ApplyGroupTeleporterRotationF0262Pc34Compat(&teleporter, 1,
                DM1_V1_CREATURE_SIZE_QUARTER_SQUARE_PC34, 0x09u, 0x04u,
                &groupDirections, &groupCells),
            1);
        EXPECT_INT("teleporter_rotation_group_packed_relative_directions", (int)groupDirections, 0x03);
        EXPECT_INT("teleporter_rotation_group_packed_relative_cells", (int)groupCells, 0x0E);

        teleporter.absoluteRotation = 1;
        EXPECT_INT("teleporter_rotation_group_packed_absolute_ok",
            DM1_V1_ApplyGroupTeleporterRotationF0262Pc34Compat(&teleporter, 1,
                DM1_V1_CREATURE_SIZE_QUARTER_SQUARE_PC34, 0x09u, 0x04u,
                &groupDirections, &groupCells),
            1);
        EXPECT_INT("teleporter_rotation_group_packed_absolute_directions", (int)groupDirections, 0x0A);
        EXPECT_INT("teleporter_rotation_group_packed_absolute_cells", (int)groupCells, 0x04);

        EXPECT_INT("teleporter_rotation_group_packed_single_centered_ok",
            DM1_V1_ApplyGroupTeleporterRotationF0262Pc34Compat(&teleporter, 1,
                DM1_V1_CREATURE_SIZE_QUARTER_SQUARE_PC34, 0x09u,
                DM1_V1_GROUP_CELL_SINGLE_CENTERED_PC34, &groupDirections, &groupCells),
            1);
        EXPECT_INT("teleporter_rotation_group_packed_single_centered_cell",
            (int)groupCells, DM1_V1_GROUP_CELL_SINGLE_CENTERED_PC34);
    }

    teleporter.absoluteRotation = 0;
    EXPECT_INT("teleporter_rotation_projectile_assoc_object_relative_ok",
        DM1_V1_ApplyTeleporterRotationF0267Pc34Compat(
            DM1_V1_TELEPORTER_ROTATE_THING_OBJECT_PC34,
            DM1_V1_MAPX_PROJECTILE_ASSOCIATED_OBJECT_PC34,
            &teleporter, DIR_EAST, 1, &outDirection, &outCell),
        1);
    EXPECT_INT("teleporter_rotation_projectile_assoc_object_direction_ignored", outDirection, DIR_EAST);
    EXPECT_INT("teleporter_rotation_projectile_assoc_object_cell_unchanged", outCell, 1);

    EXPECT_INT("teleporter_rotation_unknown_kind_rejected",
        DM1_V1_ApplyTeleporterRotationF0267Pc34Compat(99, 0, &teleporter, DIR_EAST, 1,
            &outDirection, &outCell),
        0);

    evidence = DM1_V1_TeleporterRotation_SourceEvidencePc34Compat();
    EXPECT("teleporter_rotation_evidence_f0262_group", strstr(evidence, "MOVESENS.C:33-111") != NULL);
    EXPECT("teleporter_rotation_evidence_f0267_group", strstr(evidence, "MOVESENS.C:520-524") != NULL);
    EXPECT("teleporter_rotation_evidence_f0263", strstr(evidence, "MOVESENS.C:120-133") != NULL);
    EXPECT("teleporter_rotation_evidence_f0267_party", strstr(evidence, "MOVESENS.C:493-518") != NULL);
    EXPECT("teleporter_rotation_evidence_f0267_object", strstr(evidence, "MOVESENS.C:526-531") != NULL);
}

int main(void)
{
    printf("DM1 V1 Movement Pipeline Integration Tests\n");
    printf("Source: MOVESENS.C, COMMAND.C, CLIKMENU.C, CHAMPION.C, GAMELOOP.C\n\n");

    test_keyboard_forward_step();
    test_keyboard_turn_left();
    test_wall_blocks_movement();
    test_accepted_movement_viewport_present_gate();
    test_door_passability();
    test_collision_blocks_before_destination_sensors();
    test_movement_cooldown_gate();
    test_queue_sequencing();
    test_empty_queue();
    test_bounds_check();
    test_source_evidence();
    test_command_movement_viewport_provenance();
    test_backward_step();
    test_strafe();
    test_stairs_step_consequence();
    test_command_movement_viewport_wall_order_source_lock();
    test_rejected_pit_effect_stops_pipeline();
    test_post_move_environment_side_effects();
    test_pit_fall_preserves_inventory_hand_state();
    test_direct_command_wrapper_forward_step();
    test_original_keyboard_buffer_forward_route_to_first_redraw();
    test_mouse_movement();
    test_f0178_packed_group_value_replacement();
    test_teleporter_rotation_parity_source_lock();

    printf("\n%d passed, %d failed\n", g_pass, g_fail);
    return g_fail > 0 ? 1 : 0;
}
