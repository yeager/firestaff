/* Observe Modern gait from a committed ReDMCSB C04 movement transaction.
 * The bounded two-square fixture follows the F0252/F0266 transaction test.
 * It exercises real runtime relinking, without requiring installed media. */
#include "csb_v1_runtime_pc34_compat.h"
#include "csb_v22_creature_locomotion.h"
#include "csb_v22_scene_things_pc34.h"

#include <stdio.h>
#include <string.h>

#define CHECK(condition) do { \
    if (!(condition)) { fprintf(stderr, "%s:%d: %s\n", \
        __FILE__, __LINE__, #condition); return 1; } \
} while (0)

static void put16(uint8_t *raw, int offset, unsigned value)
{
    raw[offset] = (uint8_t)value;
    raw[offset + 1] = (uint8_t)(value >> 8);
}

static void seed(CSB_V1_RuntimeProfile *profile, CSB_V1_DungeonData *dungeon,
                 uint8_t raw[160])
{
    unsigned group = THING_TYPE_GROUP << 10;
    memset(dungeon, 0, sizeof(*dungeon));
    memset(raw, 0, 160);
    dungeon->raw_data = raw;
    dungeon->raw_size = 160;
    dungeon->level_count = 1;
    dungeon->level_widths[0] = 2;
    dungeon->level_heights[0] = 1;
    dungeon->square_bytes = 1;
    dungeon->square_first_thing_base = 64;
    dungeon->square_first_thing_count = 2;
    dungeon->thing_data_bases[THING_TYPE_GROUP] = 80;
    dungeon->thing_type_counts[THING_TYPE_GROUP] = 1;
    raw[0] = 0x30u;
    raw[1] = 0x50u;
    put16(raw, 60, 0);
    put16(raw, 62, 1);
    put16(raw, 64, group);
    put16(raw, 66, THING_ENDOFLIST);
    put16(raw, 80, THING_ENDOFLIST);
    raw[84] = 3;
    raw[85] = 0xff;
    put16(raw, 86, 40);
    put16(raw, 94, 0);
    csb_v1_runtime_init(profile, NULL);
    profile->dungeon_handle = dungeon;
}

/* Read the same stable C04 identity and packed cell used by the viewport.
 * This intentionally derives the square from the live Thing chain. */
static float observe(CSB_V22_LocomotionTracker *tracker,
                     const CSB_V1_DungeonData *dungeon, int x, uint32_t tick)
{
    CSB_V1_F0175GroupThingReceiptPc34 group;
    if (!csb_v1_runtime_f0175_group_thing_receipt_pc34(dungeon, 0, x, 0, &group))
        return -1.0f;
    const uint8_t *record = dungeon->raw_data + group.group_record_offset;
    int cell = record[5] == 0xffu ? 4 : record[5] & 3;
    return csb_v22_creature_locomotion(tracker,
        csb_v22_scene_creature_key(group.group_thing, 0),
        group.map_index, record[4], group.map_x, group.map_y, cell, tick);
}

int main(void)
{
    CSB_V1_RuntimeProfile profile;
    CSB_V1_DungeonData dungeon;
    CSB_V22_LocomotionTracker tracker = {0};
    CSB_V1_F0252F0266GroupMoveTransactionReceiptPc34 receipt;
    struct DM1_DispatchRecord_V1 event = {0};
    uint8_t raw[160];
    unsigned group = THING_TYPE_GROUP << 10;
    seed(&profile, &dungeon, raw);
    CHECK(observe(&tracker, &dungeon, 0, 10) == 0);
    event.eventType = DM1_EVENT_MOVE_GROUP_SILENT;
    event.mapIndex = 0;
    event.mapX = 1;
    event.mapY = 0;
    event.cell = group & 0xffu;
    event.effect = group >> 8;
    CHECK(csb_v1_runtime_f0252_f0266_group_move_transaction_pc34(
        &profile, &event, &receipt));
    CHECK(receipt.committed && receipt.move.source_map_x == 0 &&
          receipt.move.target_map_x == 1);
    CHECK(observe(&tracker, &dungeon, 1, 11) == 1);
    CHECK(observe(&tracker, &dungeon, 1, 11) == 1);
    CHECK(observe(&tracker, &dungeon, 1, 14) == 0.5f);
    CHECK(observe(&tracker, &dungeon, 1, 17) == 0);
    /* Facing changes alone do not claim a step. */
    raw[95] ^= 1u;
    CHECK(observe(&tracker, &dungeon, 1, 18) == 0);
    /* A rejected destination must leave the live group and gait unchanged. */
    event.mapX = 2;
    CHECK(!csb_v1_runtime_f0252_f0266_group_move_transaction_pc34(
        &profile, &event, &receipt));
    CHECK(observe(&tracker, &dungeon, 1, 19) == 0);
    event.mapX = 0;
    CHECK(csb_v1_runtime_f0252_f0266_group_move_transaction_pc34(
        &profile, &event, &receipt));
    CHECK(receipt.committed && receipt.move.source_map_x == 1 &&
          receipt.move.target_map_x == 0);
    CHECK(observe(&tracker, &dungeon, 0, 20) == 1);
    printf("F0252/F0266 committed C04 relocation drives gait and decays.\n");
    profile.dungeon_handle = NULL;
    csb_v1_runtime_cleanup(&profile);
    return 0;
}
