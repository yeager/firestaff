/*
 * test_csb_v1_input_command_queue_binding.c
 *
 * Focused CSB V1 input-command runtime binding gate.  This proves queued
 * C002 turn and C003 movement commands are dequeued through the shared V1
 * queue and applied to the bounded CSB runtime state: F0284 direction
 * rotation for turns and one-cell F0366 movement for open movement.  It
 * now also covers bounded movement consequences for real-format stairs,
 * pits, teleporters, doors/fake walls, and party floor sensors. It does not
 * claim wall-click sensors, object/group/projectile sensors, inventory,
 * action-area, or broader playability.
 *
 * Source-lock:
 *   ReDMCSB COMMAND.C F0380 lines 2045-2156 dispatches C001/C002 to
 *   F0365_COMMAND_ProcessTypes1To2_TurnParty.
 *   ReDMCSB CHAMPION.C F0284 lines 117-130 applies the turn delta to every
 *   champion Cell and Direction before writing G0308_i_PartyDirection.
 *   ReDMCSB CLIKMENU.C F0366 lines 224-351 plus DUNGEON.C F0150 lines
 *   1389-1391 apply one movement coordinate step.
 *   ReDMCSB MOVESENS.C F0267 lines 538-603 applies open-pit falls and
 *   CHAMPION.C F0324 lines 1991-2022 applies attack-20 fall damage to
 *   every living champion with legs/feet wound eligibility.
 */

#include "csb_v1_runtime_pc34_compat.h"
#include "memory_combat_pc34_compat.h"
#include "memory_creature_ai_pc34_compat.h"
#include "dm1_v1_sensor_trigger_pc34_compat.h"

#include <stdio.h>
#include <string.h>

static int passed;
static int failed;

#define CHECK(cond, msg) do { \
    if (cond) { passed++; printf("  PASS: %s\n", msg); } \
    else { failed++; printf("  FAIL: %s\n", msg); } \
} while (0)

static void put_le16(uint8_t *buf, int offset, uint16_t value)
{
    buf[offset + 0] = (uint8_t)(value & 0xffu);
    buf[offset + 1] = (uint8_t)(value >> 8);
}

static void make_party(CSB_V1_PartyState *party)
{
    int i;
    csb_v1_character_init_default(party);
    party->ChampionCount = 2;
    party->PartyDirection = CSB_V1_DIR_NORTH;
    party->LeaderIndex = 0;
    party->MagicCasterIndex = -1;
    party->PartyMapX = CSB_V1_START_PARTY_X;
    party->PartyMapY = CSB_V1_START_PARTY_Y;
    for (i = 0; i < party->ChampionCount; i++) {
        party->Champions[i].CurrentHealth = 100;
        party->Champions[i].MaximumHealth = 100;
        party->Champions[i].Cell = (uint8_t)i;
        party->Champions[i].Direction = CSB_V1_DIR_NORTH;
    }
}

static void test_turn_right_command_reaches_csb_runtime_state(void)
{
    CSB_V1_RuntimeProfile profile;
    CSB_V1_PartyState party;
    struct Dm1V1InputCommandQueuePc34Compat queue;
    CSB_V1_InputCommandRuntimeResult result;

    csb_v1_runtime_init(&profile, NULL);
    make_party(&party);
    CHECK(csb_v1_runtime_set_party_state(&profile, &party) == 0,
          "fixture party snapshot enters the CSB runtime profile");

    DM1_V1_InputCommandQueue_InitPc34Compat(&queue);
    CHECK(DM1_V1_InputCommandQueue_EnqueueEventPc34Compat(
              &queue,
              (struct Dm1V1InputEventPc34Compat){
                  DM1_V1_INPUT_KIND_KEY, 0xAB36, 0, 0, 0 }) == 1,
          "PC-34 right-turn key queues one V1 command");

    CHECK(csb_v1_runtime_process_input_queue(
              &profile, &queue, 0, 0, 0, &result) == 1,
          "CSB runtime consumes one queued input command");
    CHECK(result.queue_result.command == DM1_V1_COMMAND_TURN_RIGHT,
          "dequeued command is C002 turn-right");
    CHECK(result.queue_result.dispatchedTurn == 1,
          "shared V1 queue marks the command as a turn dispatch");
    CHECK(result.unsupported_runtime_command == 0,
          "turn-right is a supported CSB runtime binding");
    CHECK(result.runtime_state_changed == 1,
          "CSB runtime reports a party state mutation");
    CHECK(result.old_party_dir == CSB_V1_DIR_NORTH &&
          result.new_party_dir == CSB_V1_DIR_EAST,
          "runtime direction changes north to east");
    CHECK(profile.party_dir == CSB_V1_DIR_EAST,
          "CSB runtime party_dir reaches the intended state");
    CHECK(profile.party_state.PartyDirection == CSB_V1_DIR_EAST,
          "CSB party snapshot direction reaches the intended state");
    CHECK(profile.party_state.Champions[0].Cell == 1 &&
          profile.party_state.Champions[1].Cell == 2,
          "F0284 cell delta applies to every loaded champion");
    CHECK(profile.party_state.Champions[0].Direction == CSB_V1_DIR_EAST &&
          profile.party_state.Champions[1].Direction == CSB_V1_DIR_EAST,
          "F0284 direction delta applies to every loaded champion");
    CHECK(profile.party_x == CSB_V1_START_PARTY_X &&
          profile.party_y == CSB_V1_START_PARTY_Y,
          "turn binding does not claim movement or change map coordinates");
    CHECK(queue.count == 0u,
          "input queue is empty after the consumed command");
}

static void test_movement_gate_keeps_command_queued(void)
{
    CSB_V1_RuntimeProfile profile;
    CSB_V1_PartyState party;
    struct Dm1V1InputCommandQueuePc34Compat queue;
    CSB_V1_InputCommandRuntimeResult result;

    csb_v1_runtime_init(&profile, NULL);
    make_party(&party);
    CHECK(csb_v1_runtime_set_party_state(&profile, &party) == 0,
          "movement-gate fixture party enters runtime profile");

    DM1_V1_InputCommandQueue_InitPc34Compat(&queue);
    CHECK(DM1_V1_InputCommandQueue_EnqueueEventPc34Compat(
              &queue,
              (struct Dm1V1InputEventPc34Compat){
                  DM1_V1_INPUT_KIND_KEY, 0xAB35, 0, 0, 0 }) == 1,
          "PC-34 forward key queues one V1 movement command");

    CHECK(csb_v1_runtime_process_input_queue(
              &profile, &queue, 1, 0, 0, &result) == 0,
          "CSB runtime leaves movement queued while movement is disabled");
    CHECK(result.queue_result.movementDisabledGate == 1,
          "shared V1 queue reports the movement-disabled gate");
    CHECK(result.queue_result.dequeued == 0,
          "movement command is not dequeued behind the gate");
    CHECK(result.runtime_state_changed == 0,
          "movement gate does not mutate CSB runtime state");
    CHECK(profile.party_dir == CSB_V1_DIR_NORTH,
          "movement gate leaves party direction unchanged");
    CHECK(queue.count == 1u,
          "movement command remains queued for a later runtime boundary");
}

static void test_forward_command_applies_open_runtime_step(void)
{
    CSB_V1_RuntimeProfile profile;
    CSB_V1_PartyState party;
    struct Dm1V1InputCommandQueuePc34Compat queue;
    CSB_V1_InputCommandRuntimeResult result;

    csb_v1_runtime_init(&profile, NULL);
    make_party(&party);
    CHECK(csb_v1_runtime_set_party_state(&profile, &party) == 0,
          "no-dungeon fixture party enters runtime profile");

    DM1_V1_InputCommandQueue_InitPc34Compat(&queue);
    CHECK(DM1_V1_InputCommandQueue_EnqueueEventPc34Compat(
              &queue,
              (struct Dm1V1InputEventPc34Compat){
                  DM1_V1_INPUT_KIND_KEY, 0xAB35, 0, 0, 0 }) == 1,
          "PC-34 forward key queues one movement command without dungeon data");

    CHECK(csb_v1_runtime_process_input_queue(
              &profile, &queue, 0, 0, 0, &result) == 1,
          "CSB runtime consumes one movement command without dungeon data");
    CHECK(result.queue_result.command == DM1_V1_COMMAND_MOVE_FORWARD,
          "no-dungeon command is C003 move-forward");
    CHECK(result.queue_result.dispatchedMove == 1,
          "shared V1 queue marks the command as a move dispatch");
    CHECK(result.unsupported_runtime_command == 0,
          "move-forward is a supported bounded CSB runtime binding");
    CHECK(result.movement_command_handled == 1,
          "runtime result reports handled movement command");
    CHECK(result.movement_step_attempted == 1,
          "runtime result reports attempted movement step");
    CHECK(result.movement_step_applied == 0,
          "runtime blocks a movement step without authoritative dungeon data");
    CHECK(result.movement_blocked_by_wall == 1,
          "runtime reports the missing dungeon destination as blocked");
    CHECK(result.movement_destination_x == CSB_V1_START_PARTY_X &&
          result.movement_destination_y == CSB_V1_START_PARTY_Y - 1,
          "runtime result still exposes the blocked destination");
    CHECK(result.disabled_movement_ticks_after == 0,
          "blocked no-dungeon step does not create movement cooldown");
    CHECK(result.deferred_new_party_map_index_valid == 0,
          "blocked no-dungeon step does not publish NewPartyMapIndex");
    CHECK(result.runtime_state_changed == 0,
          "CSB runtime reports no mutation without dungeon data");
    CHECK(profile.party_x == CSB_V1_START_PARTY_X,
          "blocked no-dungeon step leaves x unchanged");
    CHECK(profile.party_y == CSB_V1_START_PARTY_Y,
          "blocked no-dungeon step leaves y unchanged");
    CHECK(profile.party_dir == CSB_V1_DIR_NORTH,
          "blocked no-dungeon step preserves party direction");
    CHECK(profile.party_state.PartyMapY == CSB_V1_START_PARTY_Y,
          "party snapshot remains unchanged without dungeon data");
    CHECK(profile.party_state.Champions[0].Cell == 0 &&
          profile.party_state.Champions[1].Cell == 1,
          "blocked no-dungeon step leaves champion cells unchanged");
    CHECK(queue.count == 0u,
          "input queue is empty after the consumed blocked step");
}

static void make_legacy_wall_dungeon(CSB_V1_DungeonData *dungeon,
                                     uint8_t *raw,
                                     size_t raw_size)
{
    size_t i;

    memset(dungeon, 0, sizeof(*dungeon));
    memset(raw, 0, raw_size);
    dungeon->level_count = 1;
    dungeon->level_widths[0] = 3;
    dungeon->level_heights[0] = 3;
    dungeon->level_offsets[0] = 0;
    dungeon->square_bytes = 2;
    dungeon->raw_data = raw;
    dungeon->raw_size = (int)raw_size;

    for (i = 0; i < 9; ++i) {
        raw[i * 2] = 2;      /* legacy fixture floor */
        raw[i * 2 + 1] = 0;
    }
    raw[(1 * 3 + 0) * 2] = 1; /* north of center: legacy fixture wall */
}

static void make_real_format_stair_dungeon(CSB_V1_DungeonData *dungeon,
                                           uint8_t *raw,
                                           size_t raw_size)
{
    size_t i;

    memset(dungeon, 0, sizeof(*dungeon));
    memset(raw, 0, raw_size);
    dungeon->level_count = 2;
    dungeon->level_widths[0] = 3;
    dungeon->level_heights[0] = 3;
    dungeon->level_offsets[0] = 0;
    dungeon->level_widths[1] = 3;
    dungeon->level_heights[1] = 3;
    dungeon->level_offsets[1] = 9;
    dungeon->square_bytes = 1;
    dungeon->raw_data = raw;
    dungeon->raw_size = (int)raw_size;

    for (i = 0; i < raw_size; ++i) {
        raw[i] = (uint8_t)(1u << 5); /* C01_ELEMENT_CORRIDOR */
    }
    raw[1 * 3 + 0] = (uint8_t)(3u << 5);       /* level 0: stairs down */
    raw[9 + 1 * 3 + 0] = (uint8_t)((3u << 5) | 0x04u); /* level 1: up */
    /* ReDMCSB DUNGEON.C F0154 resolves the stair target through global
     * map offsets/levels: both maps share the global window at (4,4),
     * map 1 one level below map 0. */
    dungeon->map_levels[0] = 0;
    dungeon->map_offset_x[0] = 4;
    dungeon->map_offset_y[0] = 4;
    dungeon->map_levels[1] = 1;
    dungeon->map_offset_x[1] = 4;
    dungeon->map_offset_y[1] = 4;
}

static void make_real_format_consequence_dungeon(CSB_V1_DungeonData *dungeon,
                                                 uint8_t *raw,
                                                 size_t raw_size)
{
    size_t i;

    memset(dungeon, 0, sizeof(*dungeon));
    memset(raw, 0, raw_size);
    dungeon->level_count = 3;
    dungeon->level_widths[0] = 3;
    dungeon->level_heights[0] = 3;
    dungeon->level_offsets[0] = 0;
    dungeon->level_widths[1] = 3;
    dungeon->level_heights[1] = 3;
    dungeon->level_offsets[1] = 9;
    dungeon->level_widths[2] = 3;
    dungeon->level_heights[2] = 3;
    dungeon->level_offsets[2] = 18;
    dungeon->square_bytes = 1;
    dungeon->raw_data = raw;
    dungeon->raw_size = (int)raw_size;

    for (i = 0; i < raw_size; ++i) {
        raw[i] = (uint8_t)(1u << 5); /* C01_ELEMENT_CORRIDOR */
    }
    /* ReDMCSB DUNGEON.C F0154 resolves pit/stair targets through global
     * map offsets/levels: stacked maps share the global window at (0,0),
     * one source level apart, so a fall lands on the next map index.
     * The offset-map scenarios override this default below. */
    for (i = 0; i < 3; ++i) {
        dungeon->map_levels[i] = (int)i;
        dungeon->map_offset_x[i] = 0;
        dungeon->map_offset_y[i] = 0;
    }
}

static void seed_center_party(CSB_V1_RuntimeProfile *profile);

static void set_real_format_offset_level_change_metadata(
    CSB_V1_DungeonData *dungeon)
{
    dungeon->map_levels[0] = 0;
    dungeon->map_offset_x[0] = 4;
    dungeon->map_offset_y[0] = 4;
    dungeon->map_levels[1] = 1;
    dungeon->map_offset_x[1] = 20;
    dungeon->map_offset_y[1] = 20;
    dungeon->map_levels[2] = 1;
    dungeon->map_offset_x[2] = 4;
    dungeon->map_offset_y[2] = 4;
}

static int load_real_format_teleporter_dungeon(CSB_V1_DungeonData *dungeon)
{
    uint8_t buf[114];
    const int level_count = 2;
    const int map0_desc = 44;
    const int map1_desc = 60;
    const int column_counts = 76;
    const int square_first_things = 88;
    const int teleporter_record = 90;
    const int raw_map = 96;
    const uint16_t map0_bits =
        (uint16_t)(0u | ((3u - 1u) << 6) | ((3u - 1u) << 11));
    const uint16_t map1_bits =
        (uint16_t)(1u | ((3u - 1u) << 6) | ((3u - 1u) << 11));
    uint16_t teleporter_word;

    memset(buf, 0, sizeof(buf));
    /* ReDMCSB DEFS.H:989-998: raw map bytes, not a legacy zero placeholder. */
    put_le16(buf, 2, 18);
    buf[4] = (uint8_t)level_count;
    put_le16(buf, 10, 1);      /* square-first-thing entries */
    put_le16(buf, 12 + 1 * 2, 1); /* one C01_THING_TYPE_TELEPORTER */
    put_le16(buf, map0_desc + 0, 0);
    put_le16(buf, map0_desc + 8, map0_bits);
    put_le16(buf, map1_desc + 0, 9);
    put_le16(buf, map1_desc + 8, map1_bits);

    put_le16(buf, column_counts + 2, 0); /* level 0, x=1, y=0 uses entry 0 */
    put_le16(buf, square_first_things, (uint16_t)(1u << 10));

    /* DEFS.H:433-434 / DUNGEON.C F0163:1799: allocated linked-list tail. */
    put_le16(buf, teleporter_record + 0, 0xfffeu);
    teleporter_word =
        (uint16_t)(2u | (2u << 5) | (1u << 10) | (2u << 13) | 0x8000u);
    put_le16(buf, teleporter_record + 2, teleporter_word);
    put_le16(buf, teleporter_record + 4, (uint16_t)(1u << 8));

    memset(buf + raw_map, (uint8_t)(1u << 5), 18);
    buf[raw_map + 1 * 3 + 0] = (uint8_t)((5u << 5) | 0x10u | 0x08u);
    return csb_v1_dungeon_load(dungeon, buf, (int)sizeof(buf));
}

static int load_real_format_chained_teleporter_dungeon(
    CSB_V1_DungeonData *dungeon)
{
    uint8_t buf[153];
    const int level_count = 3;
    const int map0_desc = 44;
    const int map1_desc = 60;
    const int map2_desc = 76;
    const int column_counts = 92;
    const int square_first_things = 110;
    const int teleporter0_record = 114;
    const int teleporter1_record = 120;
    const int raw_map = 126;
    const uint16_t map0_bits =
        (uint16_t)(0u | ((3u - 1u) << 6) | ((3u - 1u) << 11));
    const uint16_t map1_bits =
        (uint16_t)(1u | ((3u - 1u) << 6) | ((3u - 1u) << 11));
    const uint16_t map2_bits =
        (uint16_t)(2u | ((3u - 1u) << 6) | ((3u - 1u) << 11));
    uint16_t teleporter_word;

    memset(buf, 0, sizeof(buf));
    /* ReDMCSB DEFS.H:989-998: raw map bytes, not a legacy zero placeholder. */
    put_le16(buf, 2, 27);
    buf[4] = (uint8_t)level_count;
    put_le16(buf, 10, 2);          /* square-first-thing entries */
    put_le16(buf, 12 + 1 * 2, 2);  /* two C01_THING_TYPE_TELEPORTER records */
    put_le16(buf, map0_desc + 0, 0);
    put_le16(buf, map0_desc + 8, map0_bits);
    put_le16(buf, map1_desc + 0, 9);
    put_le16(buf, map1_desc + 8, map1_bits);
    put_le16(buf, map2_desc + 0, 18);
    put_le16(buf, map2_desc + 8, map2_bits);

    put_le16(buf, column_counts + 2, 0);  /* level 0, x=1 -> SFT 0 */
    put_le16(buf, column_counts + 8, 1);  /* level 1, x=1 -> SFT 1 */
    put_le16(buf, square_first_things + 0, (uint16_t)(1u << 10));
    put_le16(buf, square_first_things + 2, (uint16_t)((1u << 10) | 1u));

    /* DEFS.H:433-434 / DUNGEON.C F0163:1799: allocated linked-list tail. */
    put_le16(buf, teleporter0_record + 0, 0xfffeu);
    teleporter_word =
        (uint16_t)(1u | (1u << 5) | (1u << 10) | (2u << 13) | 0x8000u);
    put_le16(buf, teleporter0_record + 2, teleporter_word);
    put_le16(buf, teleporter0_record + 4, (uint16_t)(1u << 8));

    /* DEFS.H:433-434 / DUNGEON.C F0163:1799: allocated linked-list tail. */
    put_le16(buf, teleporter1_record + 0, 0xfffeu);
    teleporter_word =
        (uint16_t)(2u | (2u << 5) | (3u << 10) |
                   (1u << 12) | (2u << 13));
    put_le16(buf, teleporter1_record + 2, teleporter_word);
    put_le16(buf, teleporter1_record + 4, (uint16_t)(2u << 8));

    memset(buf + raw_map, (uint8_t)(1u << 5), 27);
    buf[raw_map + 1 * 3 + 0] = (uint8_t)((5u << 5) | 0x10u | 0x08u);
    buf[raw_map + 9 + 1 * 3 + 1] =
        (uint8_t)((5u << 5) | 0x10u | 0x08u);
    return csb_v1_dungeon_load(dungeon, buf, (int)sizeof(buf));
}

static int load_real_format_floor_sensor_dungeon(CSB_V1_DungeonData *dungeon)
{
    uint8_t buf[85];
    const int level_count = 1;
    const int map0_desc = 44;
    const int column_counts = 60;
    const int square_first_things = 66;
    const int sensor_record = 68;
    const int raw_map = 76;
    const uint16_t map0_bits =
        (uint16_t)(0u | ((3u - 1u) << 6) | ((3u - 1u) << 11));
    const uint16_t sensor_type_data =
        (uint16_t)3u; /* C003_SENSOR_FLOOR_PARTY, data=0 */
    const uint16_t sensor_flags =
        (uint16_t)((3u << 3) | (1u << 6)); /* HOLD + audible */
    const uint16_t sensor_target =
        (uint16_t)((1u << 6) | (0u << 11)); /* target x=1,y=0,cell=0 */

    memset(buf, 0, sizeof(buf));
    /* ReDMCSB DEFS.H:989-998: raw map bytes, not a legacy zero placeholder. */
    put_le16(buf, 2, 9);
    buf[4] = (uint8_t)level_count;
    put_le16(buf, 10, 1);          /* square-first-thing entries */
    put_le16(buf, 12 + 3 * 2, 1);  /* one C03_THING_TYPE_SENSOR record */
    put_le16(buf, map0_desc + 0, 0);
    put_le16(buf, map0_desc + 8, map0_bits);

    put_le16(buf, column_counts + 2, 0); /* level 0, x=1 -> SFT 0 */
    put_le16(buf, square_first_things, (uint16_t)(3u << 10));

    put_le16(buf, sensor_record + 0, 0xfffeu);
    put_le16(buf, sensor_record + 2, sensor_type_data);
    put_le16(buf, sensor_record + 4, sensor_flags);
    put_le16(buf, sensor_record + 6, sensor_target);

    memset(buf + raw_map, (uint8_t)(1u << 5), 9);
    buf[raw_map + 1 * 3 + 0] = (uint8_t)((1u << 5) | 0x10u);
    return csb_v1_dungeon_load(dungeon, buf, (int)sizeof(buf));
}

static void test_forward_command_blocks_legacy_wall_destination(void)
{
    CSB_V1_RuntimeProfile profile;
    CSB_V1_PartyState party;
    CSB_V1_DungeonData dungeon;
    uint8_t raw[18];
    struct Dm1V1InputCommandQueuePc34Compat queue;
    CSB_V1_InputCommandRuntimeResult result;

    csb_v1_runtime_init(&profile, NULL);
    make_party(&party);
    party.PartyMapX = 1;
    party.PartyMapY = 1;
    CHECK(csb_v1_runtime_set_party_state(&profile, &party) == 0,
          "legacy-wall fixture party enters runtime profile");
    profile.party_x = 1;
    profile.party_y = 1;
    profile.party_state.PartyMapX = 1;
    profile.party_state.PartyMapY = 1;
    make_legacy_wall_dungeon(&dungeon, raw, sizeof(raw));
    profile.dungeon_handle = &dungeon;

    DM1_V1_InputCommandQueue_InitPc34Compat(&queue);
    CHECK(DM1_V1_InputCommandQueue_EnqueueEventPc34Compat(
              &queue,
              (struct Dm1V1InputEventPc34Compat){
                  DM1_V1_INPUT_KIND_KEY, 0xAB35, 0, 0, 0 }) == 1,
          "PC-34 forward key queues a legacy-wall movement command");

    CHECK(csb_v1_runtime_process_input_queue(
              &profile, &queue, 0, 0, 0, &result) == 1,
          "CSB runtime consumes the wall-blocked command");
    CHECK(result.queue_result.command == DM1_V1_COMMAND_MOVE_FORWARD,
          "legacy-wall command is C003 move-forward");
    CHECK(result.unsupported_runtime_command == 0,
          "legacy-wall command is handled by bounded runtime movement");
    CHECK(result.movement_command_handled == 1,
          "legacy-wall result reports handled movement command");
    CHECK(result.movement_step_attempted == 1,
          "legacy-wall result reports attempted movement step");
    CHECK(result.movement_step_applied == 0,
          "legacy-wall result reports no applied movement step");
    CHECK(result.movement_blocked_by_wall == 1,
          "legacy-wall result reports wall block");
    CHECK(result.movement_destination_x == 1 &&
          result.movement_destination_y == 0,
          "legacy-wall result exposes blocked destination");
    CHECK(result.runtime_state_changed == 0,
          "legacy-wall block reports no coordinate mutation");
    CHECK(profile.party_x == 1 && profile.party_y == 1,
          "legacy wall destination blocks the runtime party step");
    CHECK(profile.party_state.PartyMapX == 1 &&
          profile.party_state.PartyMapY == 1,
          "legacy wall block keeps party snapshot coordinates");
    CHECK(queue.count == 0u,
          "input queue is empty after the consumed wall-blocked command");
}

static void test_forward_command_applies_real_format_stairs(void)
{
    CSB_V1_RuntimeProfile profile;
    CSB_V1_PartyState party;
    CSB_V1_DungeonData dungeon;
    uint8_t raw[18];
    struct Dm1V1InputCommandQueuePc34Compat queue;
    CSB_V1_InputCommandRuntimeResult result;

    csb_v1_runtime_init(&profile, NULL);
    make_party(&party);
    party.PartyMapX = 1;
    party.PartyMapY = 1;
    CHECK(csb_v1_runtime_set_party_state(&profile, &party) == 0,
          "stair fixture party enters runtime profile");
    profile.party_x = 1;
    profile.party_y = 1;
    profile.party_state.PartyMapX = 1;
    profile.party_state.PartyMapY = 1;
    make_real_format_stair_dungeon(&dungeon, raw, sizeof(raw));
    profile.dungeon_handle = &dungeon;
    profile.current_level = 0;
    csb_v1_dungeon_set_current_level(0);

    DM1_V1_InputCommandQueue_InitPc34Compat(&queue);
    CHECK(DM1_V1_InputCommandQueue_EnqueueEventPc34Compat(
              &queue,
              (struct Dm1V1InputEventPc34Compat){
                  DM1_V1_INPUT_KIND_KEY, 0xAB35, 0, 0, 0 }) == 1,
          "PC-34 forward key queues a stair-down movement command");
    CHECK(csb_v1_runtime_process_input_queue(
              &profile, &queue, 0, 0, 0, &result) == 1,
          "CSB runtime consumes the stair-down movement command");
    CHECK(result.movement_step_applied == 1,
          "stair-down movement still applies coordinate step");
    CHECK(result.movement_destination_square_type == 3,
          "stair-down result exposes destination stair square type");
    CHECK(result.movement_destination_raw_square == (3 << 5),
          "stair-down result exposes raw real-format square byte");
    CHECK(result.stair_transition_applied == 1,
          "stair-down result reports level transition");
    CHECK(result.movement_timing_applied == 0 &&
          result.disabled_movement_ticks_after == 0,
          "F0366 entering stairs returns before ordinary movement timing");
    CHECK(result.stair_up == 0,
          "stair-down result reports downward direction");
    CHECK(result.old_party_level == 0 && result.new_party_level == 1,
          "stair-down movement changes runtime level 0 to 1");
    CHECK(result.deferred_new_party_map_index_valid == 1 &&
          result.deferred_new_party_map_index == 1,
          "stair-down movement exposes deferred NewPartyMapIndex");
    CHECK(profile.current_level == 1 && csb_v1_dungeon_get_current_level() == 1,
          "stair-down movement updates profile and dungeon current level");

    seed_center_party(&profile);
    profile.current_level = 1;
    csb_v1_dungeon_set_current_level(1);
    DM1_V1_InputCommandQueue_InitPc34Compat(&queue);
    CHECK(DM1_V1_InputCommandQueue_EnqueueEventPc34Compat(
              &queue,
              (struct Dm1V1InputEventPc34Compat){
                  DM1_V1_INPUT_KIND_KEY, 0xAB35, 0, 0, 0 }) == 1,
          "PC-34 forward key queues a stair-up movement command");
    CHECK(csb_v1_runtime_process_input_queue(
              &profile, &queue, 0, 0, 0, &result) == 1,
          "CSB runtime consumes the stair-up movement command");
    CHECK(result.movement_destination_square_type == 3,
          "stair-up result exposes destination stair square type");
    CHECK(result.stair_transition_applied == 1,
          "stair-up result reports level transition");
    CHECK(result.movement_timing_applied == 0 &&
          result.disabled_movement_ticks_after == 0,
          "F0366 entering upward stairs preserves the movement gates");
    CHECK(result.stair_up == 1,
          "stair-up result reports upward direction");
    CHECK(result.old_party_level == 1 && result.new_party_level == 0,
          "stair-up movement changes runtime level 1 to 0");
    CHECK(result.deferred_new_party_map_index_valid == 1 &&
          result.deferred_new_party_map_index == 0,
          "stair-up movement exposes deferred NewPartyMapIndex");
    CHECK(profile.current_level == 0 && csb_v1_dungeon_get_current_level() == 0,
          "stair-up movement updates profile and dungeon current level");
}

/* GAMELOOP.C:58-63 adds the party from outside the square after F0003.
 * MOVESENS.C:752-783 records that F0267 arrival in the scent trail. */
static void test_stair_handoff_records_arrival_scent(void)
{
    CSB_V1_RuntimeProfile profile;
    CSB_V1_DungeonData dungeon;
    uint8_t raw[18];
    struct Dm1V1InputCommandQueuePc34Compat queue;
    CSB_V1_InputCommandRuntimeResult result;

    csb_v1_runtime_init(&profile, NULL);
    seed_center_party(&profile);
    make_real_format_stair_dungeon(&dungeon, raw, sizeof(raw));
    profile.dungeon_handle = &dungeon;
    profile.game_time = 123;
    profile.csbwin_last_party_move_time = 17;
    DM1_V1_InputCommandQueue_InitPc34Compat(&queue);
    DM1_V1_InputCommandQueue_EnqueueCommandPc34Compat(
        &queue, DM1_V1_COMMAND_MOVE_FORWARD, 0, 0);
    CHECK(csb_v1_runtime_process_input_queue(
              &profile, &queue, 0, 0, 0, &result) == 1 &&
          result.stair_transition_applied, "stair handoff completes");
    CHECK(profile.csbwin_last_party_move_time == 123 &&
          profile.pc34_party_scents.count == 1 &&
          profile.pc34_party_scents.entries[0].mapIndex == 1 &&
          profile.pc34_party_scents.entries[0].mapX == (unsigned)profile.party_x &&
          profile.pc34_party_scents.entries[0].mapY == (unsigned)profile.party_y &&
          profile.pc34_party_scents.entries[0].strength == 24,
          "F0003 follow-up F0267 records the stair arrival scent");
}

static void queue_forward_or_fail(struct Dm1V1InputCommandQueuePc34Compat *queue,
                                  const char *message)
{
    DM1_V1_InputCommandQueue_InitPc34Compat(queue);
    CHECK(DM1_V1_InputCommandQueue_EnqueueEventPc34Compat(
              queue,
              (struct Dm1V1InputEventPc34Compat){
                  DM1_V1_INPUT_KIND_KEY, 0xAB35, 0, 0, 0 }) == 1,
          message);
}

static void seed_center_party(CSB_V1_RuntimeProfile *profile)
{
    CSB_V1_PartyState party;

    make_party(&party);
    party.PartyMapX = 1;
    party.PartyMapY = 1;
    CHECK(csb_v1_runtime_set_party_state(profile, &party) == 0,
          "movement consequence fixture party enters runtime profile");
    profile->party_x = 1;
    profile->party_y = 1;
    profile->party_state.PartyMapX = 1;
    profile->party_state.PartyMapY = 1;
    profile->current_level = 0;
    csb_v1_dungeon_set_current_level(0);
}

static void test_forward_command_handles_real_format_door_fakewall_and_pit(void)
{
    CSB_V1_RuntimeProfile profile;
    CSB_V1_DungeonData dungeon;
    uint8_t raw[27];
    struct Dm1V1InputCommandQueuePc34Compat queue;
    CSB_V1_InputCommandRuntimeResult result;
    const int north_of_center = 1 * 3 + 0;

    csb_v1_runtime_init(&profile, NULL);
    make_real_format_consequence_dungeon(&dungeon, raw, sizeof(raw));
    profile.dungeon_handle = &dungeon;

    raw[north_of_center] = (uint8_t)((4u << 5) | 4u); /* closed door */
    seed_center_party(&profile);
    queue_forward_or_fail(&queue, "PC-34 forward key queues closed-door move");
    CHECK(csb_v1_runtime_process_input_queue(
              &profile, &queue, 0, 0, 0, &result) == 1,
          "CSB runtime consumes the closed-door movement command");
    CHECK(result.movement_step_applied == 0,
          "closed-door movement does not apply coordinate step");
    CHECK(result.movement_blocked_by_wall == 1,
          "closed-door movement is blocked by the movement probe");
    CHECK(result.movement_blocked_by_door == 1,
          "closed-door movement reports door block cause");
    CHECK(result.movement_destination_square_type == 4,
          "closed-door movement exposes destination door type");
    CHECK(result.movement_destination_door_state == 4,
          "closed-door movement exposes C4 closed state");
    CHECK(profile.party_x == 1 && profile.party_y == 1,
          "closed-door block preserves party coordinates");

    raw[north_of_center] = (uint8_t)(6u << 5); /* closed real fakewall */
    seed_center_party(&profile);
    queue_forward_or_fail(&queue, "PC-34 forward key queues closed-fakewall move");
    CHECK(csb_v1_runtime_process_input_queue(
              &profile, &queue, 0, 0, 0, &result) == 1,
          "CSB runtime consumes the closed-fakewall movement command");
    CHECK(result.movement_step_applied == 0,
          "closed-fakewall movement does not apply coordinate step");
    CHECK(result.movement_blocked_by_fakewall == 1,
          "closed-fakewall movement reports fakewall block cause");
    CHECK(result.movement_destination_square_type == 6,
          "closed-fakewall movement exposes destination fakewall type");
    CHECK(profile.party_x == 1 && profile.party_y == 1,
          "closed-fakewall block preserves party coordinates");

    raw[north_of_center] = (uint8_t)((2u << 5) | 0x08u); /* open pit */
    seed_center_party(&profile);
    profile.game_time = 123;
    profile.csbwin_last_party_move_time = 17;
    queue_forward_or_fail(&queue, "PC-34 forward key queues open-pit move");
    CHECK(csb_v1_runtime_process_input_queue(
              &profile, &queue, 0, 0, 0, &result) == 1,
          "CSB runtime consumes the open-pit movement command");
    CHECK(result.movement_step_applied == 1,
          "open-pit movement applies coordinate step before falling");
    CHECK(result.movement_timing_applied == 1 &&
          result.disabled_movement_ticks_after > 0,
          "F0366 still publishes movement timing after a pit entry");
    CHECK(result.movement_destination_square_type == 2,
          "open-pit movement exposes destination pit type");
    CHECK(result.pit_open == 1,
          "open-pit movement reports open pit bit");
    CHECK(result.pit_fall_applied == 1,
          "open-pit movement applies bounded level fall");
    CHECK(profile.csbwin_last_party_move_time == 123 &&
          profile.pc34_party_scents.count == 2 &&
          profile.pc34_party_scents.entries[0].mapIndex == 1 &&
          profile.pc34_party_scents.entries[0].strength == 24 &&
          profile.pc34_party_scents.entries[1].mapIndex == 1 &&
          profile.pc34_party_scents.entries[1].mapX == 1 &&
          profile.pc34_party_scents.entries[1].mapY == 0 &&
          profile.pc34_party_scents.entries[1].strength == 24,
          "cross-map pit records original move and F0003 arrival");
    CHECK(result.chained_move_count == 1 && result.pit_chain_count == 1,
          "open-pit movement reports one chained pit move");
    CHECK(result.pit_fall_damaged_champion_count == 2,
          "open-pit movement applies F0324 fall damage to both champions");
    CHECK(result.pit_fall_total_damage > 0 &&
          profile.party_state.Champions[0].CurrentHealth == 100 &&
          profile.party_state.Champions[1].CurrentHealth == 100 &&
          profile.champion_pending_damage[0] > 0 &&
          profile.champion_pending_damage[1] > 0,
          "open-pit F0324 queues damage without changing health");
    {
        unsigned int damage0 = profile.champion_pending_damage[0];
        unsigned int damage1 = profile.champion_pending_damage[1];
        CHECK(csb_v1_runtime_tick_v1(&profile) == 1 &&
              profile.party_state.Champions[0].CurrentHealth == 100 - (int)damage0 &&
              profile.party_state.Champions[1].CurrentHealth == 100 - (int)damage1 &&
              profile.champion_display_damage[0] == damage0 &&
              profile.champion_display_damage[1] == damage1 &&
              profile.champion_pending_damage[0] == 0 &&
              profile.champion_pending_damage[1] == 0,
              "open-pit F0320 applies damage and publishes both damage receipts");
    }
    CHECK((result.pit_fall_wound_mask &
           ~(COMBAT_WOUND_LEGS | COMBAT_WOUND_FEET)) == 0,
          "open-pit movement restricts fall wounds to legs/feet");
    CHECK(result.old_party_level == 0 && result.new_party_level == 1,
          "open-pit movement changes runtime level 0 to 1");
    CHECK(result.deferred_new_party_map_index_valid == 1 &&
          result.deferred_new_party_map_index == 1,
          "open-pit movement exposes deferred NewPartyMapIndex");
    CHECK(profile.current_level == 1 && csb_v1_dungeon_get_current_level() == 1,
          "open-pit movement updates profile and dungeon current level");
    CHECK(profile.party_x == 1 && profile.party_y == 0,
          "open-pit movement keeps destination coordinates on new level");
}

static void test_forward_command_applies_real_format_teleporter(void)
{
    CSB_V1_RuntimeProfile profile;
    CSB_V1_DungeonData dungeon;
    struct Dm1V1InputCommandQueuePc34Compat queue;
    CSB_V1_InputCommandRuntimeResult result;

    memset(&dungeon, 0, sizeof(dungeon));
    CHECK(load_real_format_teleporter_dungeon(&dungeon) == 0,
          "real-format teleporter fixture loads through CSB dungeon loader");
    csb_v1_runtime_init(&profile, NULL);
    profile.dungeon_handle = &dungeon;
    seed_center_party(&profile);
    profile.game_time = 123;
    profile.csbwin_last_party_move_time = 17;
    queue_forward_or_fail(&queue, "PC-34 forward key queues open-teleporter move");

    CHECK(csb_v1_runtime_process_input_queue(
              &profile, &queue, 0, 0, 0, &result) == 1,
          "CSB runtime consumes the open-teleporter movement command");
    CHECK(result.movement_step_applied == 1,
          "open-teleporter movement first applies destination coordinate step");
    CHECK(result.movement_destination_square_type == 5,
          "open-teleporter movement exposes destination teleporter type");
    CHECK(result.teleporter_open == 1,
          "open-teleporter movement reports open bit");
    CHECK(result.teleporter_scope == 2,
          "open-teleporter movement reports objects-or-party scope");
    CHECK(result.teleporter_transition_applied == 1,
          "open-teleporter movement applies party teleporter transition");
    CHECK(profile.csbwin_last_party_move_time == 123 &&
          profile.pc34_party_scents.count == 2 &&
          profile.pc34_party_scents.entries[0].mapIndex == 1 &&
          profile.pc34_party_scents.entries[0].strength == 24 &&
          profile.pc34_party_scents.entries[1].mapIndex == 1 &&
          profile.pc34_party_scents.entries[1].mapX == 2 &&
          profile.pc34_party_scents.entries[1].mapY == 2 &&
          profile.pc34_party_scents.entries[1].strength == 24,
          "cross-map teleporter records original move and F0003 arrival");
    CHECK(result.chained_move_count == 1 &&
          result.teleporter_chain_count == 1,
          "open-teleporter movement reports one chained teleporter move");
    CHECK(result.teleporter_target_x == 2 && result.teleporter_target_y == 2,
          "open-teleporter movement exposes target coordinates");
    CHECK(result.teleporter_target_level == 1,
          "open-teleporter movement exposes target map index");
    CHECK(result.teleporter_rotation == 1 &&
          result.teleporter_absolute_rotation == 0 &&
          result.teleporter_audible == 1,
          "open-teleporter movement exposes relative audible rotation");
    CHECK(result.old_party_level == 0 && result.new_party_level == 1,
          "open-teleporter movement changes runtime level 0 to 1");
    CHECK(result.deferred_new_party_map_index_valid == 1 &&
          result.deferred_new_party_map_index == 1,
          "open-teleporter movement exposes deferred NewPartyMapIndex");
    CHECK(profile.party_x == 2 && profile.party_y == 2,
          "open-teleporter movement updates party coordinates to target");
    CHECK(profile.current_level == 1 && csb_v1_dungeon_get_current_level() == 1,
          "open-teleporter movement updates profile and dungeon current level");
    CHECK(profile.audio_runtime.totalImmediatePlays == 1 &&
          profile.audio_runtime.lastPlayedSoundIndex == CSB_V1_SOUND_BUZZ,
          "audible party teleporter immediately plays the source buzz");
    CHECK(profile.party_dir == CSB_V1_DIR_EAST,
          "relative teleporter rotation turns north to east through F0284");
    CHECK(profile.party_state.Champions[0].Cell == 1 &&
          profile.party_state.Champions[1].Cell == 2,
          "relative teleporter rotation updates champion cells through F0284");
    csb_v1_dungeon_free(&dungeon);
}

static void test_forward_command_chains_real_format_pits(void)
{
    CSB_V1_RuntimeProfile profile;
    CSB_V1_DungeonData dungeon;
    uint8_t raw[27];
    struct Dm1V1InputCommandQueuePc34Compat queue;
    CSB_V1_InputCommandRuntimeResult result;
    const int north_of_center = 1 * 3 + 0;

    csb_v1_runtime_init(&profile, NULL);
    make_real_format_consequence_dungeon(&dungeon, raw, sizeof(raw));
    profile.dungeon_handle = &dungeon;
    raw[north_of_center] = (uint8_t)((2u << 5) | 0x08u);
    raw[9 + north_of_center] = (uint8_t)((2u << 5) | 0x08u);
    seed_center_party(&profile);
    queue_forward_or_fail(&queue, "PC-34 forward key queues chained-pit move");

    CHECK(csb_v1_runtime_process_input_queue(
              &profile, &queue, 0, 0, 0, &result) == 1,
          "CSB runtime consumes the chained-pit movement command");
    CHECK(result.movement_step_applied == 1,
          "chained-pit movement applies the initial coordinate step");
    CHECK(result.pit_fall_applied == 1,
          "chained-pit movement applies at least one pit fall");
    CHECK(result.chained_move_count == 2 && result.pit_chain_count == 2,
          "chained-pit movement follows both open pits");
    CHECK(result.pit_fall_damaged_champion_count == 4,
          "chained-pit movement applies F0324 damage once per champion per pit");
    CHECK(profile.audio_runtime.totalImmediatePlays == 2 &&
          profile.audio_runtime.lastPlayedSoundIndex == CSB_V1_SOUND_SCREAM,
          "each damaging party pit immediately plays one source scream");
    CHECK(result.pit_fall_total_damage > 0 &&
          profile.party_state.Champions[0].CurrentHealth == 100 &&
          profile.party_state.Champions[1].CurrentHealth == 100 &&
          profile.champion_pending_damage[0] > 0 &&
          profile.champion_pending_damage[1] > 0 &&
          result.pit_fall_total_damage ==
              profile.champion_pending_damage[0] + profile.champion_pending_damage[1],
          "chained-pit movement accumulates both falls before F0320");
    CHECK(result.chained_move_limit_hit == 0,
          "chained-pit movement stops before the F0267 chain limit");
    CHECK(result.old_party_level == 0 && result.new_party_level == 2,
          "chained-pit movement changes runtime level 0 to 2");
    CHECK(result.deferred_new_party_map_index_valid == 1 &&
          result.deferred_new_party_map_index == 2,
          "chained-pit movement exposes final deferred NewPartyMapIndex");
    CHECK(profile.current_level == 2 && csb_v1_dungeon_get_current_level() == 2,
          "chained-pit movement updates profile and dungeon to final level");
    CHECK(profile.party_x == 1 && profile.party_y == 0,
          "chained-pit movement keeps the falling coordinates");
}

static void test_forward_command_uses_f0154_offset_maps_for_level_changes(void)
{
    CSB_V1_RuntimeProfile profile;
    CSB_V1_DungeonData dungeon;
    uint8_t raw[27];
    struct Dm1V1InputCommandQueuePc34Compat queue;
    CSB_V1_InputCommandRuntimeResult result;
    const int north_of_center = 1 * 3 + 0;

    csb_v1_runtime_init(&profile, NULL);
    make_real_format_consequence_dungeon(&dungeon, raw, sizeof(raw));
    set_real_format_offset_level_change_metadata(&dungeon);
    profile.dungeon_handle = &dungeon;

    raw[north_of_center] = (uint8_t)(3u << 5);
    raw[18 + north_of_center] = (uint8_t)((3u << 5) | 0x04u);
    seed_center_party(&profile);
    queue_forward_or_fail(
        &queue,
        "PC-34 forward key queues offset-map stair-down move");
    CHECK(csb_v1_runtime_process_input_queue(
              &profile, &queue, 0, 0, 0, &result) == 1,
          "CSB runtime consumes the offset-map stair-down command");
    CHECK(result.stair_transition_applied == 1,
          "offset-map stair-down applies a level transition");
    CHECK(result.old_party_level == 0 && result.new_party_level == 2,
          "offset-map stair-down chooses F0154 target map over map_index+1");
    CHECK(result.deferred_new_party_map_index_valid == 1 &&
          result.deferred_new_party_map_index == 2,
          "offset-map stair-down exposes deferred NewPartyMapIndex");
    CHECK(profile.current_level == 2 && csb_v1_dungeon_get_current_level() == 2,
          "offset-map stair-down updates profile and dungeon current map");
    CHECK(profile.party_x == 1 && profile.party_y == 0,
          "offset-map stair-down preserves local destination coordinates");
    CHECK(profile.party_dir == CSB_V1_DIR_EAST,
          "offset-map stair-down applies F0155 exit direction");
    CHECK(profile.party_state.Champions[0].Cell == 1 &&
          profile.party_state.Champions[1].Cell == 2,
          "offset-map stair-down rotates champion cells through F0284");

    make_real_format_consequence_dungeon(&dungeon, raw, sizeof(raw));
    set_real_format_offset_level_change_metadata(&dungeon);
    raw[north_of_center] = (uint8_t)((2u << 5) | 0x08u);
    seed_center_party(&profile);
    queue_forward_or_fail(
        &queue,
        "PC-34 forward key queues offset-map pit move");
    CHECK(csb_v1_runtime_process_input_queue(
              &profile, &queue, 0, 0, 0, &result) == 1,
          "CSB runtime consumes the offset-map pit command");
    CHECK(result.pit_fall_applied == 1,
          "offset-map pit applies a fall transition");
    CHECK(result.old_party_level == 0 && result.new_party_level == 2,
          "offset-map pit chooses F0154 target map over map_index+1");
    CHECK(result.deferred_new_party_map_index_valid == 1 &&
          result.deferred_new_party_map_index == 2,
          "offset-map pit exposes deferred NewPartyMapIndex");
    CHECK(profile.current_level == 2 && csb_v1_dungeon_get_current_level() == 2,
          "offset-map pit updates profile and dungeon current map");
    CHECK(profile.party_x == 1 && profile.party_y == 0,
          "offset-map pit preserves local destination coordinates");
    CHECK(result.pit_fall_damaged_champion_count == 2,
          "offset-map pit applies F0324 damage at the resolved map");
}

static void test_forward_command_chains_real_format_teleporters(void)
{
    CSB_V1_RuntimeProfile profile;
    CSB_V1_DungeonData dungeon;
    struct Dm1V1InputCommandQueuePc34Compat queue;
    CSB_V1_InputCommandRuntimeResult result;

    memset(&dungeon, 0, sizeof(dungeon));
    CHECK(load_real_format_chained_teleporter_dungeon(&dungeon) == 0,
          "real-format chained-teleporter fixture loads through CSB loader");
    csb_v1_runtime_init(&profile, NULL);
    profile.dungeon_handle = &dungeon;
    seed_center_party(&profile);
    queue_forward_or_fail(&queue,
                          "PC-34 forward key queues chained-teleporter move");

    CHECK(csb_v1_runtime_process_input_queue(
              &profile, &queue, 0, 0, 0, &result) == 1,
          "CSB runtime consumes the chained-teleporter movement command");
    CHECK(result.movement_step_applied == 1,
          "chained-teleporter movement applies initial coordinate step");
    CHECK(result.teleporter_transition_applied == 1,
          "chained-teleporter movement applies teleporter transition");
    CHECK(result.chained_move_count == 2 &&
          result.teleporter_chain_count == 2,
          "chained-teleporter movement follows both teleporters");
    CHECK(result.chained_move_limit_hit == 0,
          "chained-teleporter movement stops before the F0267 chain limit");
    CHECK(result.teleporter_target_x == 1 &&
          result.teleporter_target_y == 1 &&
          result.teleporter_target_level == 1,
          "chained-teleporter result preserves first teleporter metadata");
    CHECK(result.old_party_level == 0 && result.new_party_level == 2,
          "chained-teleporter movement changes runtime level 0 to 2");
    CHECK(result.deferred_new_party_map_index_valid == 1 &&
          result.deferred_new_party_map_index == 2,
          "chained-teleporter movement exposes final deferred NewPartyMapIndex");
    CHECK(profile.party_x == 2 && profile.party_y == 2,
          "chained-teleporter movement reaches final target coordinates");
    CHECK(profile.current_level == 2 && csb_v1_dungeon_get_current_level() == 2,
          "chained-teleporter movement updates profile and dungeon level");
    CHECK(profile.party_dir == CSB_V1_DIR_WEST,
          "chained-teleporter absolute rotation from second teleporter wins");
    csb_v1_dungeon_free(&dungeon);
}

static void test_forward_command_triggers_real_format_party_floor_sensor(void)
{
    CSB_V1_RuntimeProfile profile;
    CSB_V1_DungeonData dungeon;
    struct Dm1V1InputCommandQueuePc34Compat queue;
    CSB_V1_InputCommandRuntimeResult result;

    memset(&dungeon, 0, sizeof(dungeon));
    CHECK(load_real_format_floor_sensor_dungeon(&dungeon) == 0,
          "real-format floor-sensor fixture loads through CSB loader");
    csb_v1_runtime_init(&profile, NULL);
    profile.dungeon_handle = &dungeon;
    seed_center_party(&profile);
    queue_forward_or_fail(&queue, "PC-34 forward key queues floor-sensor move");

    CHECK(csb_v1_runtime_process_input_queue(
              &profile, &queue, 0, 0, 0, &result) == 1,
          "CSB runtime consumes the floor-sensor movement command");
    CHECK(result.movement_step_applied == 1,
          "floor-sensor movement applies the coordinate step");
    CHECK(result.sensor_source_remove_checked == 1,
          "floor-sensor movement checks source-square removal sensors");
    CHECK(result.sensor_destination_add_checked == 1,
          "floor-sensor movement checks destination-square addition sensors");
    CHECK(result.sensor_trigger_count == 1,
          "destination C003 floor-party sensor triggers once");
    CHECK(result.sensor_event_count == 1,
          "floor-party sensor queues one F0268-style square event");
    CHECK(result.sensor_audible_count == 1,
          "floor-party sensor preserves the audible switch flag");
    CHECK(result.sensor_last_type == 3 && result.sensor_last_data == 0,
          "floor-party sensor exposes C003/data=0 metadata");
    CHECK(result.sensor_last_effect == DM1_EFFECT_SET,
          "HOLD floor-party add resolves to SET");
    CHECK(result.sensor_last_target_x == 1 &&
          result.sensor_last_target_y == 0 &&
          result.sensor_last_target_cell == 0,
          "floor-party sensor exposes remote target");
    CHECK(result.sensor_last_event_type == DM1_EVENT_CORRIDOR,
          "floor-party sensor maps corridor target to C05 event");
    CHECK(profile.timeline_queue.eventCount == 1,
          "CSB runtime timeline owns the queued sensor event");
    CHECK(profile.timeline_queue.events[0].type == DM1_EVENT_CORRIDOR &&
          profile.timeline_queue.events[0].b_mapX == 1 &&
          profile.timeline_queue.events[0].b_mapY == 0 &&
          profile.timeline_queue.events[0].c_effect == DM1_EFFECT_SET,
          "queued sensor event carries target square and SET effect");
    CHECK(profile.party_x == 1 && profile.party_y == 0,
          "floor-sensor movement leaves party on the destination square");
    csb_v1_dungeon_free(&dungeon);
}

/* CLIKMENU.C F0366:317-323 discards queued movement on a blocked
 * step. COMMAND.C F0357 retains only the release/stop commands. */
static void test_blocked_step_discards_following_commands(void)
{
    CSB_V1_RuntimeProfile profile;
    CSB_V1_PartyState party;
    CSB_V1_DungeonData dungeon;
    CSB_V1_InputCommandRuntimeResult result;
    struct Dm1V1InputCommandQueuePc34Compat queue;
    uint8_t raw[18];
    csb_v1_runtime_init(&profile, NULL);
    make_party(&party);
    party.PartyMapX = party.PartyMapY = 1;
    CHECK(csb_v1_runtime_set_party_state(&profile, &party) == 0,
          "blocked-step fixture binds party");
    profile.party_x = profile.party_y = 1;
    make_legacy_wall_dungeon(&dungeon, raw, sizeof(raw));
    profile.dungeon_handle = &dungeon;
    DM1_V1_InputCommandQueue_InitPc34Compat(&queue);
    CHECK(DM1_V1_InputCommandQueue_EnqueueCommandPc34Compat(
              &queue, DM1_V1_COMMAND_MOVE_FORWARD, 0, 0) &&
          DM1_V1_InputCommandQueue_EnqueueCommandPc34Compat(
              &queue, DM1_V1_COMMAND_MOVE_FORWARD, 0, 0) &&
          DM1_V1_InputCommandQueue_EnqueueCommandPc34Compat(
              &queue, DM1_V1_COMMAND_RELEASE_CHAMPION_ICON, 0, 0) &&
          DM1_V1_InputCommandQueue_EnqueueCommandPc34Compat(
              &queue, DM1_V1_COMMAND_STOP_PRESSING_EYE_MOUTH_WALL, 0, 0),
          "blocked-step queue contains moves and release commands");
    CHECK(csb_v1_runtime_process_input_queue(&profile, &queue, 0, 0, 0, &result) == 1 &&
              result.movement_blocked_by_wall && queue.count == 2 &&
              queue.commands[0].command == DM1_V1_COMMAND_RELEASE_CHAMPION_ICON &&
              queue.commands[1].command == DM1_V1_COMMAND_STOP_PRESSING_EYE_MOUTH_WALL,
          "blocked step discards queued movement and preserves release/stop");
}

/* F0313 visits hand shields through F0312 once per wound slot.
 * Both champions share the same source armour record, but only champion 0
 * holds it. The collision must still consume the native RNG and queue damage. */
static void test_wall_collision_hand_shield(void)
{
    CSB_V1_RuntimeProfile profile;
    CSB_V1_PartyState party;
    CSB_V1_DungeonData dungeon;
    CSB_V1_InputCommandRuntimeResult result;
    struct Dm1V1InputCommandQueuePc34Compat queue;
    CSB_V1_F0143ArmourDefenseReceiptPc34 armour;
    uint8_t raw[64];
    uint16_t shield = (uint16_t)(6u << 10);
    csb_v1_runtime_init(&profile, NULL);
    make_party(&party);
    party.ChampionCount = 4;
    for (int i = 0; i < 4; ++i) {
        party.Champions[i].CurrentHealth = 100;
        party.Champions[i].MaximumHealth = 100;
        party.Champions[i].CurrentStamina = 100;
        party.Champions[i].MaximumStamina = 100;
        /* A buckler at strength 100 crosses the F0321 damage rounding
         * boundary; strength 50 leaves both targets at two damage. */
        party.Champions[i].Statistics[CSB_V1_STAT_STR][CSB_V1_STAT_CUR] = 100;
        party.Champions[i].Cell = (uint8_t)i;
    }
    party.Champions[0].Slots[0] = shield;
    party.PartyMapX = party.PartyMapY = 1;
    CHECK(csb_v1_runtime_set_party_state(&profile, &party) == 0,
          "shield collision binds party");
    profile.party_x = profile.party_y = 1;
    profile.csbwin_random_seed_valid = 1;
    profile.csbwin_random_seed = 12345;
    make_legacy_wall_dungeon(&dungeon, raw, sizeof(raw));
    dungeon.square_bytes = 1;
    memset(raw, 1u << 5, 9);
    raw[3] = 0;
    dungeon.thing_data_bases[6] = 32;
    dungeon.thing_type_counts[6] = 1;
    raw[32] = 0xfe; raw[33] = 0xff;
    raw[34] = 28; raw[35] = 0;
    profile.dungeon_handle = &dungeon;
    CHECK(csb_v1_runtime_f0143_armour_defense_receipt_pc34(
              &dungeon, shield, 0, &armour) && armour.is_shield &&
              armour.defense == 22, "source hand shield is admitted");
    DM1_V1_InputCommandQueue_InitPc34Compat(&queue);
    DM1_V1_InputCommandQueue_EnqueueCommandPc34Compat(
        &queue, DM1_V1_COMMAND_MOVE_FORWARD, 0, 0);
    CHECK(csb_v1_runtime_process_input_queue(&profile, &queue, 0, 0, 0, &result) == 1 &&
          result.movement_blocked_by_wall, "shielded collision remains blocked");
    CHECK(profile.champion_pending_damage[0] == 1 &&
          profile.champion_pending_damage[1] == 2 &&
          profile.champion_pending_damage[2] == 0 &&
          profile.champion_pending_damage[3] == 0,
          "F0313 strength-scaled ready-hand shield reduces collision damage");
    CHECK(profile.csbwin_random_seed == 2972628611u &&
          !(profile.champion_pending_wounds[0] | profile.champion_pending_wounds[1]),
          "F0312 shield rolls precede each F0313 vitality roll");
}

/* F0366 calls F0286 twice, applying F0321 only once when both
 * selected cells resolve to the same living champion. Damage is pending. */
static void test_wall_collision_queues_source_damage(void)
{
    CSB_V1_RuntimeProfile profile;
    CSB_V1_PartyState party;
    CSB_V1_DungeonData dungeon;
    CSB_V1_InputCommandRuntimeResult result;
    struct Dm1V1InputCommandQueuePc34Compat queue;
    uint8_t raw[18]; /* make_legacy_wall_dungeon initializes 9 two-byte squares. */
    csb_v1_runtime_init(&profile, NULL);
    make_party(&party);
    party.ChampionCount = 4;
    for (int i = 0; i < 4; ++i) {
        party.Champions[i].CurrentHealth = 100;
        party.Champions[i].MaximumHealth = 100;
        party.Champions[i].Cell = (uint8_t)i;
    }
    party.PartyMapX = party.PartyMapY = 1;
    CHECK(csb_v1_runtime_set_party_state(&profile, &party) == 0,
          "collision fixture binds four living champions");
    profile.party_x = profile.party_y = 1;
    profile.csbwin_random_seed_valid = 1;
    profile.csbwin_random_seed = 12345;
    make_legacy_wall_dungeon(&dungeon, raw, sizeof(raw));
    dungeon.square_bytes = 1;
    memset(raw, 1u << 5, sizeof(raw)); /* Native corridor, wall immediately north. */
    raw[3] = 0;
    profile.dungeon_handle = &dungeon;
    DM1_V1_InputCommandQueue_InitPc34Compat(&queue);
    DM1_V1_InputCommandQueue_EnqueueCommandPc34Compat(
        &queue, DM1_V1_COMMAND_MOVE_FORWARD, 0, 0);
    CHECK(csb_v1_runtime_process_input_queue(&profile, &queue, 0, 0, 0, &result) == 1 &&
          result.movement_blocked_by_wall && profile.party_x == 1 && profile.party_y == 1,
          "wall collision leaves party on its original square");
    CHECK(profile.champion_pending_damage[0] == 2 &&
          profile.champion_pending_damage[1] == 2 &&
          profile.champion_pending_damage[2] == 0 &&
          profile.champion_pending_damage[3] == 0,
          "F0366 queues F0321 damage once for each selected leading champion");
    CHECK(profile.csbwin_random_seed == 2885186977u &&
          !(profile.champion_pending_wounds[0] | profile.champion_pending_wounds[1]),
          "F0313 and F0321 consume source RNG in order");
    CHECK(profile.party_state.Champions[0].CurrentHealth == 100 &&
          profile.party_state.Champions[1].CurrentHealth == 100 &&
          profile.party_state.Champions[2].CurrentHealth == 100 &&
          profile.party_state.Champions[3].CurrentHealth == 100,
          "collision does not apply HP loss before F0320");
    memset(profile.champion_pending_damage, 0, sizeof(profile.champion_pending_damage));
    memset(profile.champion_pending_wounds, 0, sizeof(profile.champion_pending_wounds));
    profile.candidate_champion_ordinal = 1;
    profile.csbwin_random_seed = 12345;
    DM1_V1_InputCommandQueue_InitPc34Compat(&queue);
    DM1_V1_InputCommandQueue_EnqueueCommandPc34Compat(
        &queue, DM1_V1_COMMAND_MOVE_FORWARD, 0, 0);
    CHECK(csb_v1_runtime_process_input_queue(&profile, &queue, 0, 0, 0, &result) == 1 &&
          profile.champion_pending_damage[0] == 0 && profile.champion_pending_damage[1] > 0,
          "F0321 excludes the candidate from wall damage");
    memset(profile.champion_pending_damage, 0, sizeof(profile.champion_pending_damage));
    profile.victory = 1;
    profile.csbwin_random_seed = 12345;
    DM1_V1_InputCommandQueue_InitPc34Compat(&queue);
    DM1_V1_InputCommandQueue_EnqueueCommandPc34Compat(
        &queue, DM1_V1_COMMAND_MOVE_FORWARD, 0, 0);
    CHECK(csb_v1_runtime_process_input_queue(&profile, &queue, 0, 0, 0, &result) == 1 &&
          profile.champion_pending_damage[0] == 0 && profile.champion_pending_damage[1] == 0,
          "F0321 does not queue damage for a victorious party");
}

/* CHAMPION.C F0324 consumes a draw even for the candidate. BASE.C F0027
 * advances G0349 for each draw; F0321 then consumes the eligible member's
 * defense and wound rolls. A native seed must survive the whole fall. */
static void test_pit_fall_uses_shared_random_stream(void)
{
    CSB_V1_RuntimeProfile profile;
    CSB_V1_DungeonData dungeon;
    uint8_t raw[27];
    struct Dm1V1InputCommandQueuePc34Compat queue;
    CSB_V1_InputCommandRuntimeResult result;

    csb_v1_runtime_init(&profile, NULL);
    make_real_format_consequence_dungeon(&dungeon, raw, sizeof(raw));
    profile.dungeon_handle = &dungeon;
    raw[3] = (uint8_t)((2u << 5) | 0x08u);
    seed_center_party(&profile);
    profile.candidate_champion_ordinal = 1;
    profile.csbwin_random_seed_valid = 1;
    profile.csbwin_random_seed = UINT32_C(0x12345678);
    queue_forward_or_fail(&queue, "PC-34 forward key queues seeded pit move");
    CHECK(csb_v1_runtime_process_input_queue(
              &profile, &queue, 0, 0, 0, &result) == 1 &&
          result.pit_fall_applied && result.pit_fall_damaged_champion_count == 1,
          "seeded pit damages only the non-candidate champion");
    /* Seed 0x12345678 advances six times: the step itself (F0267 calls
     * F0266, which calls F0228), candidate attack, active attack (17 + 3),
     * leg and foot defense, then wound threshold. The threshold is 118,
     * above the scaled attack of 40. */
    CHECK(profile.csbwin_random_seed == UINT32_C(0xb0e7f6d6) &&
          profile.champion_pending_damage[1] == 40 &&
          profile.champion_pending_wounds[1] == 0,
          "F0324/F0321 publish the source G0349 stream and damage");
    CHECK(profile.champion_pending_damage[0] == 0,
          "seeded pit leaves the candidate undamaged");
    csb_v1_runtime_init(&profile, NULL);
    profile.dungeon_handle = &dungeon;
    seed_center_party(&profile);
    profile.victory = 1;
    profile.csbwin_random_seed = UINT32_C(0x12345678);
    queue_forward_or_fail(&queue, "PC-34 forward key queues victorious pit move");
    CHECK(csb_v1_runtime_process_input_queue(&profile, &queue, 0, 0, 0, &result) == 1 &&
          result.pit_fall_applied && result.pit_fall_damaged_champion_count == 0 &&
          profile.csbwin_random_seed == UINT32_C(0x890bc7d5),
          "F0324 draws for each slot even when F0321 rejects a victorious party");
    CHECK(profile.audio_runtime.totalImmediatePlays == 0,
          "a pit without damaged champions does not request a scream");
}

static void test_pit_fall_hand_shield(void)
{
    CSB_V1_RuntimeProfile profile;
    CSB_V1_DungeonData dungeon;
    uint8_t raw[64];
    struct Dm1V1InputCommandQueuePc34Compat queue;
    CSB_V1_InputCommandRuntimeResult result;
    csb_v1_runtime_init(&profile, NULL);
    make_real_format_consequence_dungeon(&dungeon, raw, sizeof(raw));
    profile.dungeon_handle = &dungeon;
    raw[3] = (uint8_t)((2u << 5) | 0x08u);
    seed_center_party(&profile);
    profile.candidate_champion_ordinal = 1;
    profile.csbwin_random_seed_valid = 1;
    profile.csbwin_random_seed = UINT32_C(0x12345678);
    dungeon.thing_data_bases[6] = 40;
    dungeon.thing_type_counts[6] = 1;
    raw[40] = 0xfe; raw[41] = 0xff; raw[42] = 28; raw[43] = 0;
    profile.party_state.Champions[1].Slots[0] = (uint16_t)(6u << 10);
    profile.party_state.Champions[1].Statistics[CSB_V1_STAT_STR][CSB_V1_STAT_CUR] = 50;
    profile.party_state.Champions[1].CurrentStamina = 100;
    profile.party_state.Champions[1].MaximumStamina = 100;
    queue_forward_or_fail(&queue, "shielded pit queues movement");
    CHECK(csb_v1_runtime_process_input_queue(
              &profile, &queue, 0, 0, 0, &result) == 1 &&
          result.pit_fall_applied && result.pit_fall_damaged_champion_count == 1,
          "shielded pit applies F0324 damage");
    /* F0228 draws for the step first. Two F0312 hand-shield rolls precede F0313 vitality rolls
     * for legs and feet. The candidate still consumes its F0324 roll. */
    CHECK(profile.csbwin_random_seed == UINT32_C(0xd9c14ec0) &&
          profile.champion_pending_damage[1] == 40 &&
          profile.champion_pending_wounds[1] == 0,
          "F0324 shielded fall consumes source F0312/F0313 RNG in order");
}

/* MOVESENS.C F0267:579-603: G0402 substitutes a per-champion
 * F0325 cost for F0324 damage on the first open pit. */
static void test_climb_down_uses_rope_stamina(void)
{
    CSB_V1_RuntimeProfile profile;
    CSB_V1_DungeonData dungeon;
    uint8_t raw[27];
    CSB_V1_InputCommandRuntimeResult result;
    unsigned int maximum;
    csb_v1_runtime_init(&profile, NULL);
    make_real_format_consequence_dungeon(&dungeon, raw, sizeof(raw));
    profile.dungeon_handle = &dungeon;
    raw[3] = (uint8_t)((2u << 5) | 0x08u);
    seed_center_party(&profile);
    for (int i = 0; i < 2; ++i) {
        CSB_V1_Champion *c = &profile.party_state.Champions[i];
        c->CurrentStamina = c->MaximumStamina = 100;
        c->Statistics[CSB_V1_STAT_STR][CSB_V1_STAT_CUR] = 20;
        c->Load = i == 0 ? 130 : 0;
    }
    maximum = csb_v1_runtime_champion_maximum_load_pc34_compat(&profile, 0);
    CHECK(maximum == 260u, "F0309 fixture maximum load");
    CHECK(csb_v1_runtime_perform_climb_down_action(&profile, &result) == 1 &&
          result.pit_fall_applied && profile.current_level == 1,
          "F0407 rope reaches the lower map");
    CHECK(profile.party_state.Champions[0].CurrentStamina == 87 &&
          profile.party_state.Champions[1].CurrentStamina == 99,
          "F0267 rope charges load-scaled F0325 stamina");
    CHECK(result.pit_fall_damaged_champion_count == 0 &&
          profile.champion_pending_damage[0] == 0 &&
          profile.champion_pending_damage[1] == 0,
          "F0267 rope does not queue F0324 fall damage");
}

/* MOVESENS.C F0267: MEDIA009 predecrements 1000, MEDIA529
 * predecrements 100. A two-square cycle never hits the self-target exit. */
static void test_party_teleporter_chain_variant_limit(void)
{
    const int variants[] = { CSB_V1_VARIANT_REFERENCE_I34_EN,
                             CSB_V1_VARIANT_ST20_EN,
                             CSB_V1_VARIANT_ST_F20E };
    const int limits[] = { 99, 999, 99 };
    for (int i = 0; i < 3; ++i) {
        CSB_V1_RuntimeProfile profile;
        CSB_V1_DungeonData dungeon;
        struct Dm1V1InputCommandQueuePc34Compat queue;
        CSB_V1_InputCommandRuntimeResult result;
        uint8_t *first, *second;
        uint16_t word;
        memset(&dungeon, 0, sizeof(dungeon));
        if (load_real_format_chained_teleporter_dungeon(&dungeon) != 0) {
            CHECK(0, "F0267 cycle fixture loads");
            continue;
        }
        first = (uint8_t *)csb_v1_dungeon_get_thing_record(
            &dungeon, 1u << 10, NULL, NULL, NULL);
        second = (uint8_t *)csb_v1_dungeon_get_thing_record(
            &dungeon, (1u << 10) | 1u, NULL, NULL, NULL);
        if (!first || !second) {
            CHECK(0, "F0267 cycle fixture has both teleporters");
            csb_v1_dungeon_free(&dungeon);
            continue;
        }
        word = (uint16_t)(first[2] | ((uint16_t)first[3] << 8));
        word &= 0x7fffu;
        first[2] = (uint8_t)word;
        first[3] = (uint8_t)(word >> 8);
        /* Second teleporter returns to the first, on map 0. */
        word = (uint16_t)(1u | (2u << 13));
        second[2] = (uint8_t)word;
        second[3] = (uint8_t)(word >> 8);
        second[4] = second[5] = 0;
        csb_v1_runtime_init(&profile, NULL);
        profile.variant_id = variants[i];
        profile.dungeon_handle = &dungeon;
        seed_center_party(&profile);
        queue_forward_or_fail(&queue, "F0267 cycle queues movement");
        CHECK(csb_v1_runtime_process_input_queue(
                  &profile, &queue, 0, 0, 0, &result) == 1,
              "F0267 cycle consumes movement");
        CHECK(result.chained_move_limit_hit &&
              result.teleporter_chain_count == limits[i] &&
              result.chained_move_count == limits[i],
              "F0267 cycle respects edition-specific predecrement limit");
        CHECK(profile.current_level == 1 &&
              profile.party_x == 1 && profile.party_y == 1,
              "F0267 odd number of transfers ends on second map");
        csb_v1_dungeon_free(&dungeon);
    }
}

/* MOVESENS.C F0267:752-770 compares the final teleporter target
 * with the original square before scent and sensor processing. */
static void test_teleporter_return_to_source(void)
{
    for (int rotation = 0; rotation <= 1; ++rotation) {
        CSB_V1_RuntimeProfile profile;
        CSB_V1_DungeonData dungeon;
        CSB_V1_InputCommandRuntimeResult result;
        struct Dm1V1InputCommandQueuePc34Compat queue;
        uint8_t *record;
        uint16_t word;
        memset(&dungeon, 0, sizeof(dungeon));
        if (load_real_format_teleporter_dungeon(&dungeon) != 0) {
            CHECK(0, "F0267 return fixture loads");
            continue;
        }
        record = (uint8_t *)csb_v1_dungeon_get_thing_record(
            &dungeon, 1u << 10, NULL, NULL, NULL);
        if (!record) {
            CHECK(0, "F0267 return fixture has teleporter");
            csb_v1_dungeon_free(&dungeon);
            continue;
        }
        word = (uint16_t)(1u | (1u << 5) | ((unsigned)rotation << 10) |
                          (2u << 13));
        record[2] = (uint8_t)word;
        record[3] = (uint8_t)(word >> 8);
        record[4] = record[5] = 0;
        csb_v1_runtime_init(&profile, NULL);
        profile.dungeon_handle = &dungeon;
        seed_center_party(&profile);
        queue_forward_or_fail(&queue, "F0267 return queues movement");
        CHECK(csb_v1_runtime_process_input_queue(
                  &profile, &queue, 0, 0, 0, &result) == 1 &&
              result.teleporter_transition_applied &&
              profile.current_level == 0 &&
              profile.party_x == 1 && profile.party_y == 1 &&
              profile.party_dir == rotation,
              "F0267 teleporter returns to source with requested facing");
        CHECK(profile.pc34_party_scents.count == 0,
              "F0267 does not record scent for a return to the source square");
        csb_v1_dungeon_free(&dungeon);
    }
}

/* CLIKMENU.C F0366:151-155 removes the source and enters F0364.
 * F0364:135 removes the entered stair without an intervening arrival. */
static void test_stair_entry_sensor_departure_only(void)
{
    uint8_t buf[116] = {0};
    CSB_V1_DungeonData dungeon;
    CSB_V1_RuntimeProfile profile;
    CSB_V1_InputCommandRuntimeResult result;
    struct Dm1V1InputCommandQueuePc34Compat queue;
    const uint16_t dimensions = (uint16_t)(((3u - 1u) << 6) |
                                             ((3u - 1u) << 11));
    put_le16(buf, 2, 18);
    buf[4] = 2;
    put_le16(buf, 10, 1);
    put_le16(buf, 12 + 3 * 2, 1);
    put_le16(buf, 44 + 8, dimensions);
    put_le16(buf, 60, 9);
    put_le16(buf, 60 + 8, (uint16_t)(dimensions | 1u));
    put_le16(buf, 76 + 2, 0);
    put_le16(buf, 88, (uint16_t)(3u << 10));
    put_le16(buf, 90, 0xfffeu);
    put_le16(buf, 92, 5); /* C005 floor party on stairs */
    put_le16(buf, 94, (uint16_t)(3u << 3)); /* HOLD */
    put_le16(buf, 96, (uint16_t)((1u << 6) | (1u << 11)));
    memset(buf + 98, (uint8_t)(1u << 5), 18);
    buf[98 + 3] = (uint8_t)((3u << 5) | 0x10u);
    buf[98 + 9 + 3] = (uint8_t)((3u << 5) | 0x04u);
    if (csb_v1_dungeon_load(&dungeon, buf, sizeof(buf)) != 0) {
        CHECK(0, "F0366 stair sensor fixture loads");
        return;
    }
    csb_v1_runtime_init(&profile, NULL);
    profile.dungeon_handle = &dungeon;
    seed_center_party(&profile);
    queue_forward_or_fail(&queue, "F0366 stair sensor queues movement");
    CHECK(csb_v1_runtime_process_input_queue(
              &profile, &queue, 0, 0, 0, &result) == 1 &&
          result.stair_transition_applied && profile.current_level == 1,
          "F0366 enters stairs and F0364 changes level");
    CHECK(result.sensor_trigger_count == 1 && result.sensor_event_count == 1,
          "F0364 processes only the entered stair departure sensor");
    CHECK(profile.timeline_queue.eventCount == 1 &&
          profile.timeline_queue.events[0].c_effect == DM1_EFFECT_CLEAR,
          "F0364 queues only the stair HOLD clear");
    csb_v1_dungeon_free(&dungeon);
}

/* F0366 checks destination stairs before F0175 group collision. */
static void test_stair_before_group_collision(void)
{
    for (int scenario = 0; scenario < 3; ++scenario) {
        uint8_t raw[130] = {0};
        CSB_V1_DungeonData dungeon;
        CSB_V1_RuntimeProfile profile;
        CSB_V1_InputCommandRuntimeResult result;
        struct Dm1V1InputCommandQueuePc34Compat queue;
        memset(&dungeon, 0, sizeof(dungeon));
        dungeon.level_count = 2;
        dungeon.level_widths[0] = dungeon.level_widths[1] = 3;
        dungeon.level_heights[0] = dungeon.level_heights[1] = 3;
        dungeon.level_offsets[0] = 112;
        dungeon.level_offsets[1] = 121;
        dungeon.map_levels[1] = 1;
        dungeon.square_bytes = 1;
        dungeon.raw_data = raw;
        dungeon.raw_size = sizeof(raw);
        dungeon.square_first_thing_base = 88;
        dungeon.square_first_thing_count = 1;
        dungeon.thing_data_bases[4] = 90;
        dungeon.thing_type_counts[4] = 1;
        memset(raw + 112, 1u << 5, 18);
        raw[115] = scenario == 2 ? (1u << 5) : (3u << 5);
        if (scenario != 0) {
            raw[115] |= 0x10u;
            put_le16(raw, 88, 4u << 10);
            put_le16(raw, 90, 0xfffeu);
        }
        csb_v1_runtime_init(&profile, NULL);
        seed_center_party(&profile);
        profile.dungeon_handle = &dungeon;
        profile.current_level = 0;
        csb_v1_dungeon_set_current_level(0);
        queue_forward_or_fail(&queue, "F0366 collision fixture queues movement");
        CHECK(csb_v1_runtime_process_input_queue(
                  &profile, &queue, 0, 0, 0, &result) == 1,
              "F0366 collision fixture consumes movement");
        if (scenario == 2) {
            CHECK(result.movement_blocked_by_group && !result.movement_step_applied &&
                  !result.stair_transition_applied && profile.current_level == 0 &&
                  profile.party_x == 1 && profile.party_y == 1,
                  "F0366 blocks a corridor occupied by a group");
        } else {
            CHECK(result.movement_step_applied && result.stair_transition_applied &&
                  !result.movement_blocked_by_group && profile.current_level == 1 &&
                  result.deferred_new_party_map_index_valid &&
                  !result.movement_timing_applied,
                  "F0366 enters stairs before checking group collision");
        }
    }
}

/* CLIKMENU.C F0366:283-310 skips the group test for an empty party.
 * MOVESENS.C F0267:810-817 removes the group on arrival. */
static void test_empty_party_group_collision(void)
{
    for (int champions = 0; champions <= 1; ++champions) {
        uint8_t raw[130] = {0};
        CSB_V1_DungeonData dungeon;
        CSB_V1_RuntimeProfile profile;
        CSB_V1_PartyState party;
        CSB_V1_InputCommandRuntimeResult result;
        struct Dm1V1InputCommandQueuePc34Compat queue;
        memset(&dungeon, 0, sizeof(dungeon));
        dungeon.level_count = 1;
        dungeon.level_widths[0] = dungeon.level_heights[0] = 3;
        dungeon.level_offsets[0] = 112;
        dungeon.square_bytes = 1;
        dungeon.raw_data = raw;
        dungeon.raw_size = sizeof(raw);
        dungeon.square_first_thing_base = 88;
        dungeon.square_first_thing_count = 1;
        dungeon.thing_data_bases[4] = 90;
        dungeon.thing_type_counts[4] = 1;
        memset(raw + 112, 1u << 5, 9);
        raw[115] |= 0x10u; /* Corridor immediately north of the party. */
        /* Column 2 starts after the single Thing on column 1. */
        put_le16(raw, 64, 1);
        put_le16(raw, 88, 4u << 10);
        put_le16(raw, 90, 0xfffeu);
        put_le16(raw, 92, 0xfffeu);
        csb_v1_runtime_init(&profile, NULL);
        make_party(&party);
        party.ChampionCount = champions;
        party.LeaderIndex = champions ? 0 : -1;
        party.PartyMapX = party.PartyMapY = 1;
        CHECK(csb_v1_runtime_set_party_state(&profile, &party) == 0,
              "empty-group collision fixture binds party");
        profile.party_x = profile.party_y = 1;
        profile.current_level = 0;
        profile.dungeon_handle = &dungeon;
        csb_v1_dungeon_set_current_level(0);
        DM1_V1_InputCommandQueue_InitPc34Compat(&queue);
        DM1_V1_InputCommandQueue_EnqueueCommandPc34Compat(
            &queue, DM1_V1_COMMAND_MOVE_FORWARD, 0, 0);
        CHECK(csb_v1_runtime_process_input_queue(&profile, &queue, 0, 0, 0,
                                                 &result) == 1,
              "group collision fixture consumes movement");
        if (champions == 0) {
            CHECK(result.movement_step_applied && !result.movement_blocked_by_group &&
                  profile.party_x == 1 && profile.party_y == 0,
                  "F0366 permits an empty party to enter a group square");
            CHECK(!(raw[115] & 0x10u) && raw[90] == 0xffu && raw[91] == 0xffu,
                  "F0267 removes the destination group on arrival");
            CHECK(raw[64] == 0 && raw[65] == 0 && raw[88] == 0xff && raw[89] == 0xff,
                  "F0164 compacts the first-Thing table and column counts");
        } else {
            CHECK(!result.movement_step_applied && result.movement_blocked_by_group &&
                  profile.party_x == 1 && profile.party_y == 1 &&
                  (raw[115] & 0x10u),
                  "a recruited party remains blocked by the group");
        }
    }
}

/* Run separately against an original dungeon, without modifying its file.
 * The selected group has no possessions or fixed drops so the existing
 * bounded F0267 removal owner can complete the transition. */
static int test_original_empty_party_group(const char *path)
{
    CSB_V1_DungeonData dungeon;
    int found = 0;
    memset(&dungeon, 0, sizeof(dungeon));
    if (csb_v1_dungeon_load_from_file(&dungeon, path) != 0) return 1;
    for (int level = 0; level < dungeon.level_count && !found; ++level) {
        for (int x = 0; x < dungeon.level_widths[level] && !found; ++x) {
            for (int y = 0; y + 1 < dungeon.level_heights[level] && !found; ++y) {
                CSB_V1_F0175GroupThingReceiptPc34 group;
                const struct CreatureBehaviorProfile_Compat *creature;
                CSB_V1_RuntimeProfile profile;
                CSB_V1_PartyState party;
                CSB_V1_InputCommandRuntimeResult result;
                struct Dm1V1InputCommandQueuePc34Compat queue;
                const uint8_t *record;
                int group_offset, later_level = -1, later_x = -1, later_y = -1;
                int later_thing = -1, count_offset, later_count;
                if (csb_v1_dungeon_get_raw_square(&dungeon, level, x, y + 1) != 0x20 ||
                    !csb_v1_runtime_f0175_group_thing_receipt_pc34(
                        &dungeon, level, x, y, &group)) continue;
                record = dungeon.raw_data + group.group_record_offset;
                creature = CREATURE_GetProfile_Compat(record[4]);
                if (!creature || (creature->attributes & CREATURE_ATTR_MASK_DROP_FIXED) ||
                    record[0] != 0xfe || record[1] != 0xff ||
                    record[2] != 0xfe || record[3] != 0xff ||
                    csb_v1_dungeon_get_first_thing(&dungeon, level, x, y) != group.group_thing)
                    continue;
                found = 1;
                group_offset = group.group_record_offset;
                /* F0164 compacts the table. A later square must still resolve
                 * its own first Thing through the adjusted column counts. */
                for (int l = level; l < dungeon.level_count && later_level < 0; ++l) {
                    for (int cx = (l == level ? x + 1 : 0);
                         cx < dungeon.level_widths[l] && later_level < 0; ++cx) {
                        for (int cy = 0; cy < dungeon.level_heights[l]; ++cy) {
                            int first = csb_v1_dungeon_get_first_thing(&dungeon, l, cx, cy);
                            if (first < 0 || first == 0xfffe || first == 0xffff) continue;
                            later_level = l; later_x = cx; later_y = cy;
                            later_thing = first;
                            break;
                        }
                    }
                }
                count_offset = 44 + dungeon.level_count * 16;
                for (int l = 0; l < level; ++l) count_offset += dungeon.level_widths[l] * 2;
                count_offset += (x + 1) * 2;
                if (later_level < 0 || x + 1 >= dungeon.level_widths[level]) {
                    csb_v1_dungeon_free(&dungeon);
                    return 1;
                }
                later_count = dungeon.raw_data[count_offset] |
                    (dungeon.raw_data[count_offset + 1] << 8);
                csb_v1_runtime_init(&profile, NULL);
                make_party(&party);
                party.ChampionCount = 0;
                party.LeaderIndex = -1;
                party.PartyMapX = x;
                party.PartyMapY = y + 1;
                if (csb_v1_runtime_set_party_state(&profile, &party) != 0) {
                    csb_v1_dungeon_free(&dungeon);
                    return 1;
                }
                profile.party_x = x;
                profile.party_y = y + 1;
                profile.party_dir = CSB_V1_DIR_NORTH;
                profile.current_level = level;
                profile.dungeon_handle = &dungeon;
                csb_v1_dungeon_set_current(&dungeon);
                csb_v1_dungeon_set_current_level(level);
                DM1_V1_InputCommandQueue_InitPc34Compat(&queue);
                DM1_V1_InputCommandQueue_EnqueueCommandPc34Compat(
                    &queue, DM1_V1_COMMAND_MOVE_FORWARD, 0, 0);
                if (csb_v1_runtime_process_input_queue(&profile, &queue, 0, 0, 0, &result) != 1 ||
                    !result.movement_step_applied || result.movement_blocked_by_group ||
                    profile.party_x != x || profile.party_y != y ||
                    (csb_v1_dungeon_get_raw_square(&dungeon, level, x, y) & 0x10) ||
                    csb_v1_dungeon_get_first_thing(&dungeon, level, x, y) != -1 ||
                    dungeon.raw_data[group_offset] != 0xff ||
                    dungeon.raw_data[group_offset + 1] != 0xff ||
                    csb_v1_dungeon_get_first_thing(&dungeon, later_level, later_x, later_y) != later_thing ||
                    (dungeon.raw_data[count_offset] | (dungeon.raw_data[count_offset + 1] << 8)) != later_count - 1) {
                    fprintf(stderr, "Original empty-party group arrival failed.\n");
                    csb_v1_dungeon_free(&dungeon);
                    return 1;
                }
                printf("Original empty-party group arrival matched at map %d (%d,%d).\n",
                       level, x, y);
            }
        }
    }
    csb_v1_dungeon_free(&dungeon);
    if (!found) fprintf(stderr, "No supported original group arrival found.\n");
    return found ? 0 : 1;
}

/* GROUP.C F0186/F0188: test fixed drops on an original group square.
 * Weapon and armour cases substitute the creature type in memory. */
static int test_original_fixed_drop(const char *path, int exhaust, int drop_type)
{
    CSB_V1_DungeonData dungeon;
    int found = 0;
    memset(&dungeon, 0, sizeof(dungeon));
    if (csb_v1_dungeon_load_from_file(&dungeon, path) != 0) return 1;
    /* F0434 adds the NewGame Thing pools before any fixed drops occur. */
    if (csb_v1_dungeon_initialize_new_game_sft_pc34(&dungeon) != 0 ||
        csb_v1_dungeon_initialize_new_game_things_pc34(&dungeon) != 0) {
        csb_v1_dungeon_free(&dungeon);
        return 1;
    }
    for (int level = 0; level < dungeon.level_count && !found; ++level) {
        for (int x = 0; x < dungeon.level_widths[level] && !found; ++x) {
            for (int y = 0; y + 1 < dungeon.level_heights[level] && !found; ++y) {
                CSB_V1_F0175GroupThingReceiptPc34 group;
                const struct CreatureBehaviorProfile_Compat *creature;
                CSB_V1_RuntimeProfile profile;
                CSB_V1_PartyState party;
                CSB_V1_InputCommandRuntimeResult result;
                struct Dm1V1InputCommandQueuePc34Compat queue;
                const uint8_t *record;
                int group_offset, type, size;
                const uint8_t *dropped;
                uint16_t first;
                uint8_t *reclaimed_from_tail = NULL;
                int reclaimed_index = -1;
                int sensor_level = -1, target_x = -1, target_y = -1;
                uint8_t *sensor_record = NULL;
                int later_level = -1, later_x = -1, later_y = -1, later_thing = -1;
                int count_offset = -1, count_before = -1;
                uint16_t carried = 0xffffu, carried_second = 0xffffu;
                int expected_item = drop_type == THING_TYPE_JUNK ? 25 :
                    drop_type == THING_TYPE_WEAPON ? 23 : 41;
                if (csb_v1_dungeon_get_raw_square(&dungeon, level, x, y + 1) != 0x20 ||
                    !csb_v1_runtime_f0175_group_thing_receipt_pc34(
                        &dungeon, level, x, y, &group)) continue;
                record = dungeon.raw_data + group.group_record_offset;
                creature = CREATURE_GetProfile_Compat(record[4]);
                if (!creature ||
                    (exhaust == 4 ? (creature->attributes & CREATURE_ATTR_MASK_DROP_FIXED) != 0
                                  : (!(creature->attributes & CREATURE_ATTR_MASK_DROP_FIXED) ||
                                     record[4] != CREATURE_TYPE_ROCKPILE)) ||
                    record[0] != 0xfe || record[1] != 0xff ||
                    record[2] != 0xfe || record[3] != 0xff ||
                    csb_v1_dungeon_get_first_thing(&dungeon, level, x, y) != group.group_thing)
                    continue;
                found = 1;
                if (drop_type == THING_TYPE_WEAPON)
                    dungeon.raw_data[group.group_record_offset + 4] = CREATURE_TYPE_TROLIN;
                else if (drop_type == THING_TYPE_ARMOUR)
                    dungeon.raw_data[group.group_record_offset + 4] = CREATURE_TYPE_ANIMATED_ARMOUR;
                if (exhaust == 3 || exhaust == 4) {
                    /* The group square stays occupied by the dropped items,
                     * so its first-Thing table entry and counts must remain. */
                    for (int l = level; l < dungeon.level_count && later_level < 0; ++l) {
                        for (int cx = l == level ? x + 1 : 0;
                             cx < dungeon.level_widths[l] && later_level < 0; ++cx) {
                            for (int cy = 0; cy < dungeon.level_heights[l]; ++cy) {
                                int next = csb_v1_dungeon_get_first_thing(&dungeon, l, cx, cy);
                                if (next < 0 || next == 0xfffe || next == 0xffff) continue;
                                later_level = l; later_x = cx; later_y = cy;
                                later_thing = next;
                                break;
                            }
                        }
                    }
                    if (later_level < 0 || x + 1 >= dungeon.level_widths[level]) {
                        csb_v1_dungeon_free(&dungeon);
                        return 1;
                    }
                    count_offset = 44 + dungeon.level_count * 16;
                    for (int l = 0; l < level; ++l) count_offset += dungeon.level_widths[l] * 2;
                    count_offset += (x + 1) * 2;
                    count_before = dungeon.raw_data[count_offset] |
                        (dungeon.raw_data[count_offset + 1] << 8);
                    uint8_t *item, *second;
                    carried = csb_v1_dungeon_f0166_get_unused_thing_pc34(
                        &dungeon, THING_TYPE_WEAPON, NULL, NULL);
                    item = (uint8_t *)csb_v1_dungeon_get_thing_record(
                        &dungeon, carried, NULL, NULL, NULL);
                    if (carried == 0xffffu || !item) {
                        csb_v1_dungeon_free(&dungeon);
                        return 1;
                    }
                    carried_second = csb_v1_dungeon_f0166_get_unused_thing_pc34(
                        &dungeon, THING_TYPE_WEAPON, NULL, NULL);
                    second = (uint8_t *)csb_v1_dungeon_get_thing_record(
                        &dungeon, carried_second, NULL, NULL, NULL);
                    if (carried_second == 0xffffu || !second || carried == carried_second) {
                        csb_v1_dungeon_free(&dungeon);
                        return 1;
                    }
                    item[0] = (uint8_t)carried_second;
                    item[1] = (uint8_t)(carried_second >> 8);
                    item[2] = 8; item[3] = 0; /* Distinct carried dagger. */
                    second[2] = 9; second[3] = 0;
                    dungeon.raw_data[group.group_record_offset + 2] = (uint8_t)carried;
                    dungeon.raw_data[group.group_record_offset + 3] = (uint8_t)(carried >> 8);
                }
                if (exhaust == 1 || exhaust == 2 || exhaust == 5 || exhaust == 6) {
                    int placed = 0;
                    /* Force F0166 into F0165 while retaining one reclaimable
                     * object on a different map. No source file is written. */
                    for (int k = 0; k < dungeon.thing_type_counts[drop_type]; ++k) {
                        uint8_t *r = (uint8_t *)csb_v1_dungeon_get_thing_record(
                            &dungeon, (uint16_t)((drop_type << 10) | k), NULL, NULL, NULL);
                        if (!r) break;
                        if (r[0] == 255 && r[1] == 255) {
                            if (reclaimed_index < 0 &&
                                (drop_type != THING_TYPE_JUNK || k < dungeon.thing_type_counts[drop_type] - 3))
                                reclaimed_index = k;
                            r[0] = 0xfe; r[1] = 0xff;
                        }
                    }
                    if (reclaimed_index < 0) { csb_v1_dungeon_free(&dungeon); return 1; }
                    if (exhaust == 2) {
                        /* Every allocated JUNK is protected from F0165. */
                        for (int k = 0; k < dungeon.thing_type_counts[10]; ++k) {
                            uint8_t *item = (uint8_t *)csb_v1_dungeon_get_thing_record(
                                &dungeon, (uint16_t)((10 << 10) | k), NULL, NULL, NULL);
                            if (item) item[2] |= 0x80u;
                        }
                        placed = 1;
                    }
                    if (exhaust == 5 || exhaust == 6) {
                        /* F0163 appends Things without sorting their types.
                         * Exercise a sensor before or after a candidate. */
                        uint16_t blocker = csb_v1_dungeon_f0166_get_unused_thing_pc34(
                            &dungeon, THING_TYPE_JUNK, NULL, NULL);
                        uint8_t *block = (uint8_t *)csb_v1_dungeon_get_thing_record(
                            &dungeon, blocker, NULL, NULL, NULL);
                        for (int m = 0; m < dungeon.level_count && !placed; ++m) {
                            if (m == level) continue;
                            for (int xx = 0; xx < dungeon.level_widths[m] && !placed; ++xx) {
                                for (int yy = 0; yy < dungeon.level_heights[m] && !placed; ++yy) {
                                    int first_sensor = csb_v1_dungeon_get_first_thing(&dungeon, m, xx, yy);
                                    int stype, ssize;
                                    uint8_t *sensor = (uint8_t *)csb_v1_dungeon_get_thing_record(
                                        &dungeon, first_sensor, &stype, NULL, &ssize);
                                    if (!block || first_sensor < 0 || !sensor ||
                                        stype != THING_TYPE_SENSOR || ssize < 8)
                                        continue;
                                    for (int tx = 0; tx < dungeon.level_widths[m] && target_x < 0; ++tx) {
                                        for (int ty = 0; ty < dungeon.level_heights[m]; ++ty) {
                                            if (csb_v1_dungeon_get_raw_square(&dungeon, m, tx, ty) != 0x20)
                                                continue;
                                            target_x = tx; target_y = ty; break;
                                        }
                                    }
                                    if (target_x < 0) continue;
                                    int column = xx;
                                    for (int l = 0; l < m; ++l) column += dungeon.level_widths[l];
                                    int cp = 44 + dungeon.level_count * 16 + column * 2;
                                    int index = dungeon.raw_data[cp] | (dungeon.raw_data[cp + 1] << 8);
                                    for (int y0 = 0; y0 < yy; ++y0)
                                        if (csb_v1_dungeon_get_raw_square(&dungeon, m, xx, y0) & 0x10) ++index;
                                    int head = dungeon.square_first_thing_base + index * 2;
                                    uint8_t *weapon = (uint8_t *)csb_v1_dungeon_get_thing_record(
                                        &dungeon, (uint16_t)((drop_type << 10) | reclaimed_index),
                                        NULL, NULL, NULL);
                                    if (!weapon) { csb_v1_dungeon_free(&dungeon); return 1; }
                                    /* Convert this original sensor square to
                                     * a corridor for the controlled C004 case. */
                                    dungeon.raw_data[dungeon.level_offsets[m] +
                                        xx * dungeon.level_heights[m] + yy] = 0x30u;
                                    uint16_t candidate = (uint16_t)((drop_type << 10) | reclaimed_index);
                                    uint16_t old_next = (uint16_t)(sensor[0] | (sensor[1] << 8));
                                    weapon[0] = (uint8_t)blocker; weapon[1] = (uint8_t)(blocker >> 8);
                                    weapon[2] = 27; weapon[3] = 0;
                                    block[2] = 25; block[3] = 0;
                                    if (exhaust == 5) {
                                        block[0] = (uint8_t)first_sensor; block[1] = (uint8_t)(first_sensor >> 8);
                                        dungeon.raw_data[head] = (uint8_t)candidate;
                                        dungeon.raw_data[head + 1] = (uint8_t)(candidate >> 8);
                                    } else {
                                        sensor[0] = (uint8_t)candidate; sensor[1] = (uint8_t)(candidate >> 8);
                                        block[0] = (uint8_t)old_next; block[1] = (uint8_t)(old_next >> 8);
                                    }
                                    sensor_record = sensor;
                                    sensor[2] = (uint8_t)((51 << 7) | 4);
                                    sensor[3] = (uint8_t)(((51 << 7) | 4) >> 8);
                                    sensor[4] = 0x20; sensor[5] = 0; /* Revert SET on removal. */
                                    int target = (target_x << 6) | (target_y << 11);
                                    sensor[6] = (uint8_t)target; sensor[7] = (uint8_t)(target >> 8);
                                    dungeon.raw_data[dungeon.level_offsets[m] +
                                        target_x * dungeon.level_heights[m] + target_y] = 6u << 5;
                                    sensor_level = m;
                                    placed = 1;
                                }
                            }
                        }
                    }
                    for (int m = 0; m < dungeon.level_count && !placed; ++m) {
                        if (m == level) continue;
                        for (int xx = 0; xx < dungeon.level_widths[m] && !placed; ++xx) {
                            for (int yy = 0; yy < dungeon.level_heights[m] && !placed; ++yy) {
                                uint16_t t = csb_v1_dungeon_get_first_thing(&dungeon, m, xx, yy);
                                uint8_t *tail = NULL;
                                int guard, sensor = 0;
                                for (guard = 0; guard < 128 && t != 0xfffe && t != 0xffff; ++guard) {
                                    int type;
                                    const uint8_t *r = csb_v1_dungeon_get_thing_record(
                                        &dungeon, t, &type, NULL, NULL);
                                    if (!r) { sensor = 1; break; }
                                    if (type == THING_TYPE_SENSOR) sensor = 1;
                                    tail = (uint8_t *)r;
                                    t = (uint16_t)(r[0] | (r[1] << 8));
                                }
                                if (!tail || sensor || t != 0xfffe || guard == 128) continue;
                                uint16_t reclaimed = (uint16_t)((drop_type << 10) | reclaimed_index);
                                uint8_t *item = (uint8_t *)csb_v1_dungeon_get_thing_record(
                                    &dungeon, reclaimed, NULL, NULL, NULL);
                                if (!item) continue;
                                item[0] = 0xfe; item[1] = 0xff;
                                item[2] = 1; item[3] = 0;
                                tail[0] = (uint8_t)reclaimed;
                                tail[1] = (uint8_t)(reclaimed >> 8);
                                reclaimed_from_tail = tail;
                                placed = 1;
                            }
                        }
                    }
                    if (!placed) { csb_v1_dungeon_free(&dungeon); return 1; }
                }
                group_offset = group.group_record_offset;
                csb_v1_runtime_init(&profile, NULL);
                make_party(&party);
                party.ChampionCount = 0;
                party.LeaderIndex = -1;
                party.PartyMapX = x;
                party.PartyMapY = y + 1;
                if (csb_v1_runtime_set_party_state(&profile, &party) != 0) {
                    csb_v1_dungeon_free(&dungeon);
                    return 1;
                }
                profile.party_x = x;
                profile.party_y = y + 1;
                profile.party_dir = CSB_V1_DIR_NORTH;
                profile.current_level = level;
                profile.dungeon_handle = &dungeon;
                csb_v1_dungeon_set_current(&dungeon);
                csb_v1_dungeon_set_current_level(level);
                DM1_V1_InputCommandQueue_InitPc34Compat(&queue);
                DM1_V1_InputCommandQueue_EnqueueCommandPc34Compat(
                    &queue, DM1_V1_COMMAND_MOVE_FORWARD, 0, 0);
                if (csb_v1_runtime_process_input_queue(&profile, &queue, 0, 0, 0, &result) != 1 ||
                    !result.movement_step_applied || result.movement_blocked_by_group ||
                    profile.party_x != x || profile.party_y != y ||
                    dungeon.raw_data[group_offset] != 0xff ||
                    dungeon.raw_data[group_offset + 1] != 0xff) {
                    fprintf(stderr, "Original empty-party group arrival failed.\n");
                    csb_v1_dungeon_free(&dungeon);
                    return 1;
                }
                first = csb_v1_dungeon_get_first_thing(&dungeon, level, x, y);
                if (exhaust == 2) {
                    uint16_t current = first;
                    int guard;
                    for (guard = 0; guard < 128 && current != 0xfffeu &&
                         current != 0xffffu; ++guard) {
                        int actual_type;
                        const uint8_t *item = csb_v1_dungeon_get_thing_record(
                            &dungeon, current, &actual_type, NULL, NULL);
                        if (!item || actual_type == THING_TYPE_JUNK) {
                            fprintf(stderr, "Protected pool unexpectedly produced JUNK.\n");
                            csb_v1_dungeon_free(&dungeon);
                            return 1;
                        }
                        current = (uint16_t)(item[0] | (item[1] << 8));
                    }
                    if (guard == 128) { csb_v1_dungeon_free(&dungeon); return 1; }
                    printf("Original fixed JUNK skipped with no eligible candidate.\n");
                    continue;
                }
                dropped = csb_v1_dungeon_get_thing_record(&dungeon, first, &type, NULL, &size);
                if (exhaust != 4 && exhaust != 6 && (!dropped || type != drop_type || size < 4 ||
                    (dropped[2] & 0x7fu) != expected_item ||
                    (exhaust == 1 && (!reclaimed_from_tail ||
                        reclaimed_from_tail[0] != 0xfe || reclaimed_from_tail[1] != 0xff ||
                        (first & 0x03ffu) != reclaimed_index)))) {
                    fprintf(stderr, "Original fixed drop missing or not reclaimed.\n");
                    csb_v1_dungeon_free(&dungeon);
                    return 1;
                }
                if (exhaust == 5 || exhaust == 6) {
                    int triggered = 0;
                    for (int e = 0; e < profile.timeline_queue.maxEvents && e < DM1_EVENT_MAX_COUNT; ++e) {
                        const struct DM1_Event_V1 *ev = &profile.timeline_queue.events[e];
                        if (ev->type == DM1_EVENT_FAKEWALL && DM1_MAP_TIME_MAP(ev->map_time) == sensor_level &&
                            ev->b_mapX == target_x && ev->b_mapY == target_y &&
                            ev->c_effect == DM1_EFFECT_SET) triggered = 1;
                    }
                    if ((exhaust == 5 && !triggered) ||
                        (exhaust == 6 && (triggered || !sensor_record ||
                         ((sensor_record[0] | (sensor_record[1] << 8)) & 0x3fffu) !=
                          ((drop_type << 10) | reclaimed_index) || first != 0xffffu))) {
                        fprintf(stderr, "F0165 sensor-bearing square behavior mismatched.\n");
                        csb_v1_dungeon_free(&dungeon);
                        return 1;
                    }
                    printf("Original-square C004 sensor %s.\n",
                           exhaust == 5 ? "queued its removal effect" : "protected the candidate");
                    continue;
                }
                if (exhaust == 3 || exhaust == 4) {
                    uint16_t current = first;
                    int guard, found_carried = 0;
                    for (guard = 0; guard < 128 && current != 0xfffeu &&
                         current != 0xffffu; ++guard) {
                        int actual_type;
                        const uint8_t *item = csb_v1_dungeon_get_thing_record(
                            &dungeon, current, &actual_type, NULL, NULL);
                        if (!item || (current & 0x3fffu) == group.group_thing) break;
                        if ((current & 0x3fffu) == carried) {
                            const uint8_t *second = csb_v1_dungeon_get_thing_record(
                                &dungeon, carried_second, &actual_type, NULL, NULL);
                            found_carried = actual_type == THING_TYPE_WEAPON &&
                                (item[2] & 0x7fu) == 8u &&
                                ((uint16_t)(item[0] | (item[1] << 8)) & 0x3fffu) == carried_second &&
                                second && (second[2] & 0x7fu) == 9u &&
                                second[0] == 0xfe && second[1] == 0xff;
                            if (exhaust == 4 && (first & 0x3fffu) != carried)
                                found_carried = 0;
                            break;
                        }
                        current = (uint16_t)(item[0] | (item[1] << 8));
                    }
                    if (!found_carried || !(csb_v1_dungeon_get_raw_square(
                            &dungeon, level, x, y) & 0x10) ||
                        dungeon.raw_data[group_offset + 2] != 0xfe ||
                        dungeon.raw_data[group_offset + 3] != 0xff ||
                        (dungeon.raw_data[count_offset] |
                         (dungeon.raw_data[count_offset + 1] << 8)) != count_before ||
                        csb_v1_dungeon_get_first_thing(&dungeon, later_level,
                            later_x, later_y) != later_thing) {
                        fprintf(stderr, "Carried item was not last after fixed drops.\n");
                        csb_v1_dungeon_free(&dungeon);
                        return 1;
                    }
                    printf("Original %s.\n", exhaust == 3
                        ? "fixed drops precede the carried chain"
                        : "carried-only chain remains in order");
                    continue;
                }
                printf("Original fixed drop type %d matched at map %d (%d,%d)%s.\n",
                       drop_type, level, x, y, exhaust ? " after distant reclamation" : "");
            }
        }
    }
    csb_v1_dungeon_free(&dungeon);
    if (!found) fprintf(stderr, "No supported original group arrival found.\n");
    return found ? 0 : 1;
}

/* F0165 may reclaim an object before a later wall sensor in the same list.
 * Exercise the public click path with an original sensor square and a full
 * timer queue. All modifications stay in the loaded dungeon copy. */
static int test_original_wall_discard_rollback(const char *path, int full)
{
    CSB_V1_DungeonData dungeon;
    CSB_V1_RuntimeProfile profile;
    struct DM1_Event_V1 event;
    int sx = -1, sy = -1, dx = -1, dy = -1, tx = -1, ty = -1;
    int source_thing = -1, dest_thing = -1, index = -1, head = -1;
    uint8_t *source, *sensor, *weapon;
    uint16_t hand = THING_NONE, candidate;
    memset(&dungeon, 0, sizeof(dungeon));
    if (csb_v1_dungeon_load_from_file(&dungeon, path) != 0) return 1;
    if (csb_v1_dungeon_initialize_new_game_sft_pc34(&dungeon) != 0 ||
        csb_v1_dungeon_initialize_new_game_things_pc34(&dungeon) != 0) goto fail;
    for (int x = 0; x < dungeon.level_widths[0]; ++x) {
        for (int y = 0; y < dungeon.level_heights[0]; ++y) {
            int square = csb_v1_dungeon_get_raw_square(&dungeon, 0, x, y);
            int first = csb_v1_dungeon_get_first_thing(&dungeon, 0, x, y);
            int type, size;
            const uint8_t *r = csb_v1_dungeon_get_thing_record(
                &dungeon, (uint16_t)first, &type, NULL, &size);
            if (square == 0x20 && tx < 0) { tx = x; ty = y; }
            if (square < 0 || (square >> 5) != 0 || !r ||
                type != THING_TYPE_SENSOR || size < 8) continue;
            if (source_thing < 0) {
                source_thing = first; sx = x; sy = y;
            } else if (dest_thing < 0) {
                int column = x;
                int cp = 44 + dungeon.level_count * 16 + column * 2;
                int n = dungeon.raw_data[cp] | (dungeon.raw_data[cp + 1] << 8);
                for (int py = 0; py < y; ++py)
                    if (csb_v1_dungeon_get_raw_square(&dungeon, 0, x, py) & 0x10) ++n;
                head = dungeon.square_first_thing_base + n * 2;
                dest_thing = first; dx = x; dy = y;
            }
        }
    }
    if (source_thing < 0 || dest_thing < 0 || tx < 0 || head < 0) goto fail;
    for (int k = 0; k < dungeon.thing_type_counts[THING_TYPE_WEAPON]; ++k) {
        uint8_t *r = (uint8_t *)csb_v1_dungeon_get_thing_record(
            &dungeon, (uint16_t)((THING_TYPE_WEAPON << 10) | k), NULL, NULL, NULL);
        if (!r) goto fail;
        if (r[0] == 0xff && r[1] == 0xff) {
            if (index < 0) index = k;
            r[0] = 0xfe; r[1] = 0xff;
        }
        r[2] |= 0x80u; /* Protect all other weapons from F0165. */
    }
    if (index < 0) goto fail;
    weapon = (uint8_t *)csb_v1_dungeon_get_thing_record(
        &dungeon, (uint16_t)((THING_TYPE_WEAPON << 10) | index), NULL, NULL, NULL);
    source = (uint8_t *)csb_v1_dungeon_get_thing_record(
        &dungeon, (uint16_t)source_thing, NULL, NULL, NULL);
    sensor = (uint8_t *)csb_v1_dungeon_get_thing_record(
        &dungeon, (uint16_t)dest_thing, NULL, NULL, NULL);
    if (!weapon || !source || !sensor) goto fail;
    weapon[0] = (uint8_t)dest_thing; weapon[1] = (uint8_t)(dest_thing >> 8);
    weapon[2] = 27; weapon[3] = 0;
    candidate = (uint16_t)((dest_thing & 0xc000u) | (THING_TYPE_WEAPON << 10) | index);
    put_le16(dungeon.raw_data, head, candidate);
    put_le16(source, 0, THING_ENDOFLIST); /* Isolate the source generator cell. */
    put_le16(source, 2, (uint16_t)((51u << 7) | DM1_SENSOR_WALL_OBJECT_GENERATOR_ROTATE));
    put_le16(source, 4, 0);
    put_le16(source, 6, (uint16_t)((tx << 6) | (ty << 11)));
    put_le16(sensor, 2, (uint16_t)((50u << 7) | DM1_SENSOR_WALL_ORNAMENT_CLICK_WITH_SPECIFIC_OBJECT));
    put_le16(sensor, 4, 0x24u); /* Once-only, reverted SET on removal. */
    put_le16(sensor, 6, (uint16_t)((tx << 6) | (ty << 11)));
    dungeon.raw_data[dungeon.level_offsets[0] + tx * dungeon.level_heights[0] + ty] = 6u << 5;
    csb_v1_runtime_init(&profile, NULL);
    profile.chaos_magic.magic_initialized = 1;
    profile.dungeon_handle = &dungeon;
    profile.party_x = profile.party_y = 31;
    memset(&event, 0, sizeof(event));
    event.type = DM1_EVENT_FAKEWALL;
    event.map_time = DM1_MAP_TIME_MAKE(0, 0);
    event.b_mapX = (uint8_t)(tx + 1); event.b_mapY = (uint8_t)ty;
    event.c_effect = DM1_EFFECT_SET;
    if (dm1v1_event_add(&profile.timeline_queue, &event) < 0) goto fail;
    if (full) profile.timeline_queue.maxEvents = profile.timeline_queue.eventCount;
    if (csb_v1_runtime_trigger_wall_ornament_click_ex(
            &profile, sx, sy, (source_thing >> 14) & 3, &hand) != 1) goto fail;
    if (!full) {
        if (hand != (uint16_t)((THING_TYPE_WEAPON << 10) | index) ||
            csb_v1_dungeon_get_first_thing(&dungeon, 0, dx, dy) != dest_thing ||
            (sensor[2] | (sensor[3] << 8)) != (50u << 7) ||
            profile.timeline_queue.eventCount != 2) goto fail;
        printf("Original wall discard published its sensor effect.\n");
        csb_v1_dungeon_free(&dungeon);
        return 0;
    }
    if (hand != THING_NONE ||
        csb_v1_dungeon_get_first_thing(&dungeon, 0, dx, dy) !=
            candidate ||
        (weapon[0] | (weapon[1] << 8)) != dest_thing ||
        (sensor[2] | (sensor[3] << 8)) !=
            ((50u << 7) | DM1_SENSOR_WALL_ORNAMENT_CLICK_WITH_SPECIFIC_OBJECT) ||
        profile.timeline_queue.eventCount != 1) goto fail;
    printf("Original wall discard rollback preserved the source at map 0 (%d,%d).\n", dx, dy);
    csb_v1_dungeon_free(&dungeon);
    return 0;
fail:
    fprintf(stderr, "Original wall discard rollback failed.\n");
    csb_v1_dungeon_free(&dungeon);
    return 1;
}

/* GROUP.C F0209:1946-1951 ignores all events for a victorious
 * party's archenemy. F0366 still blocks movement into the group. */
static int test_original_victorious_archenemy(const char *path)
{
    CSB_V1_DungeonData dungeon;
    int found = 0, archenemy_type = -1;
    for (int type = 0; type < CREATURE_TYPE_COUNT; ++type) {
        const struct CreatureBehaviorProfile_Compat *creature = CREATURE_GetProfile_Compat(type);
        if (creature && (creature->attributes & CREATURE_ATTR_MASK_ARCHENEMY)) {
            archenemy_type = type;
            break;
        }
    }
    if (archenemy_type < 0) return 1;
    memset(&dungeon, 0, sizeof(dungeon));
    if (csb_v1_dungeon_load_from_file(&dungeon, path) != 0) return 1;
    for (int level = 0; level < dungeon.level_count && !found; ++level) {
        for (int x = 0; x < dungeon.level_widths[level] && !found; ++x) {
            for (int y = 0; y + 1 < dungeon.level_heights[level] && !found; ++y) {
                CSB_V1_F0175GroupThingReceiptPc34 group;
                if (csb_v1_dungeon_get_raw_square(&dungeon, level, x, y + 1) != 0x20 ||
                    !csb_v1_runtime_f0175_group_thing_receipt_pc34(
                        &dungeon, level, x, y, &group)) continue;
                /* Use an original group square and a controlled Chaos type.
                 * The original file is never modified. */
                dungeon.raw_data[group.group_record_offset + 4] = (uint8_t)archenemy_type;
                found = 1;
                for (int won = 0; won <= 1; ++won) {
                    CSB_V1_RuntimeProfile profile;
                    CSB_V1_PartyState party;
                    CSB_V1_InputCommandRuntimeResult result;
                    struct Dm1V1InputCommandQueuePc34Compat queue;
                    csb_v1_runtime_init(&profile, NULL);
                    make_party(&party);
                    party.ChampionCount = 1;
                    party.LeaderIndex = 0;
                    party.PartyMapX = x;
                    party.PartyMapY = y + 1;
                    if (csb_v1_runtime_set_party_state(&profile, &party) != 0) {
                        csb_v1_dungeon_free(&dungeon);
                        return 1;
                    }
                    profile.party_x = x;
                    profile.party_y = y + 1;
                    profile.party_dir = CSB_V1_DIR_NORTH;
                    profile.current_level = level;
                    profile.dungeon_handle = &dungeon;
                    profile.victory = won;
                    csb_v1_dungeon_set_current(&dungeon);
                    csb_v1_dungeon_set_current_level(level);
                    DM1_V1_InputCommandQueue_InitPc34Compat(&queue);
                    DM1_V1_InputCommandQueue_EnqueueCommandPc34Compat(
                        &queue, DM1_V1_COMMAND_MOVE_FORWARD, 0, 0);
                    if (csb_v1_runtime_process_input_queue(
                            &profile, &queue, 0, 0, 0, &result) != 1 ||
                        !result.movement_blocked_by_group ||
                        result.movement_group_reaction_scheduled != !won) {
                        fprintf(stderr, "Original archenemy reaction failed (won=%d).\n", won);
                        csb_v1_dungeon_free(&dungeon);
                        return 1;
                    }
                }
                printf("Original archenemy reaction matched at map %d (%d,%d).\n",
                       level, x, y);
            }
        }
    }
    csb_v1_dungeon_free(&dungeon);
    if (!found) fprintf(stderr, "No supported original archenemy adjacency found.\n");
    return found ? 0 : 1;
}

int main(int argc, char **argv)
{
    if (argc == 3 && strcmp(argv[1], "--original-victorious-archenemy") == 0)
        return test_original_victorious_archenemy(argv[2]);
    if (argc == 3 && strcmp(argv[1], "--original-wall-discard-success") == 0)
        return test_original_wall_discard_rollback(argv[2], 0);
    if (argc == 3 && strcmp(argv[1], "--original-wall-discard-rollback") == 0)
        return test_original_wall_discard_rollback(argv[2], 1);
    if (argc == 3 && strcmp(argv[1], "--original-discard-protected-sensor") == 0)
        return test_original_fixed_drop(argv[2], 6, THING_TYPE_WEAPON);
    if (argc == 3 && strcmp(argv[1], "--original-discard-sensor") == 0)
        return test_original_fixed_drop(argv[2], 5, THING_TYPE_WEAPON);
    if (argc == 3 && strcmp(argv[1], "--original-carried-only") == 0)
        return test_original_fixed_drop(argv[2], 4, THING_TYPE_JUNK);
    if (argc == 3 && strcmp(argv[1], "--original-fixed-and-carried") == 0)
        return test_original_fixed_drop(argv[2], 3, THING_TYPE_JUNK);
    if (argc == 3 && strcmp(argv[1], "--original-fixed-drop-no-candidate") == 0)
        return test_original_fixed_drop(argv[2], 2, THING_TYPE_JUNK);
    if (argc == 3 && strcmp(argv[1], "--original-weapon-drop-exhausted") == 0)
        return test_original_fixed_drop(argv[2], 1, THING_TYPE_WEAPON);
    if (argc == 3 && strcmp(argv[1], "--original-armour-drop-exhausted") == 0)
        return test_original_fixed_drop(argv[2], 1, THING_TYPE_ARMOUR);
    if (argc == 3 && strcmp(argv[1], "--original-fixed-drop-exhausted") == 0)
        return test_original_fixed_drop(argv[2], 1, THING_TYPE_JUNK);
    if (argc == 3 && strcmp(argv[1], "--original-fixed-drop") == 0)
        return test_original_fixed_drop(argv[2], 0, THING_TYPE_JUNK);
    if (argc == 3 && strcmp(argv[1], "--original-empty-party") == 0)
        return test_original_empty_party_group(argv[2]);
    test_empty_party_group_collision();
    test_stair_before_group_collision();
    test_teleporter_return_to_source();
    test_stair_entry_sensor_departure_only();
    test_party_teleporter_chain_variant_limit();
    test_climb_down_uses_rope_stamina();
    test_pit_fall_uses_shared_random_stream();
    test_pit_fall_hand_shield();
    test_wall_collision_queues_source_damage();
    test_wall_collision_hand_shield();
    test_blocked_step_discards_following_commands();
    printf("=== CSB V1 Input Command Queue Binding Gate ===\n\n");
    test_turn_right_command_reaches_csb_runtime_state();
    test_movement_gate_keeps_command_queued();
    test_forward_command_applies_open_runtime_step();
    test_forward_command_blocks_legacy_wall_destination();
    test_forward_command_applies_real_format_stairs();
    test_stair_handoff_records_arrival_scent();
    test_forward_command_handles_real_format_door_fakewall_and_pit();
    test_forward_command_applies_real_format_teleporter();
    test_forward_command_chains_real_format_pits();
    test_forward_command_uses_f0154_offset_maps_for_level_changes();
    test_forward_command_chains_real_format_teleporters();
    test_forward_command_triggers_real_format_party_floor_sensor();
    printf("\nPASSED: %d\nFAILED: %d\n", passed, failed);
    if (failed == 0) {
        puts("ok: queued CSB V1 turn and bounded movement commands reach CSB runtime party state");
        puts("sourceEvidence=ReDMCSB COMMAND.C F0380 lines 2045-2156; CLIKMENU.C F0366 lines 224-351; DUNGEON.C F0150 lines 1389-1391; CHAMPION.C F0284 lines 117-130");
    }
    return failed == 0 ? 0 : 1;
}
