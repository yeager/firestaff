#ifndef DM1_V1_ORIGINAL_SAVE_ATARI_HANDOFF_H
#define DM1_V1_ORIGINAL_SAVE_ATARI_HANDOFF_H

#include <stddef.h>
#include <stdint.h>

#include "dm1_v1_original_save_classifier.h"

struct GameWorld_Compat;

#ifdef __cplusplus
extern "C" {
#endif

enum {
    DM1_V1_ATARI_SAVE_F0435_HEADER_BYTES = 512,
    DM1_V1_ATARI_SAVE_PART_COUNT = 5,
    DM1_V1_ATARI_SAVE_GLOBAL_BYTES = 128,
    DM1_V1_ATARI_SAVE_ACTIVE_GROUP_BYTES = 16,
    DM1_V1_ATARI_SAVE_CHAMPION_BYTES = 800,
    DM1_V1_ATARI_SAVE_PARTY_INFO_BYTES = 128,
    DM1_V1_ATARI_SAVE_PARTY_BYTES =
        4 * DM1_V1_ATARI_SAVE_CHAMPION_BYTES +
        DM1_V1_ATARI_SAVE_PARTY_INFO_BYTES,
    DM1_V1_ATARI_SAVE_EVENT_BYTES = 10,
    DM1_V1_ATARI_SAVE_TIMELINE_BYTES = 2,
    DM1_V1_ATARI_DUNGEON_HEADER_BYTES = 44,
    DM1_V1_ATARI_DUNGEON_MAP_BYTES = 16,
    DM1_V1_ATARI_MAX_DUNGEON_MAPS = 32,
    DM1_V1_ATARI_MAX_ACTIVE_GROUPS = 2048,
    DM1_V1_ATARI_MAX_EVENTS = 4096
};

typedef enum {
    DM1_V1_ATARI_SAVE_OK = 0,
    DM1_V1_ATARI_SAVE_ERR_ARGUMENT = -1,
    DM1_V1_ATARI_SAVE_ERR_NOT_FORMAT1 = -2,
    DM1_V1_ATARI_SAVE_ERR_HEADER = -3,
    DM1_V1_ATARI_SAVE_ERR_PART = -4,
    DM1_V1_ATARI_SAVE_ERR_COUNTS = -5,
    DM1_V1_ATARI_SAVE_ERR_DUNGEON = -6
} Dm1V1AtariSaveResult;

/* Read-only admission receipt for legacy FormatID 1 Dungeon Master Atari ST
 * saves. The v1.0 on-disk champion records include 464-byte portraits; they
 * are not Amiga format-5's 320-byte champion records. The receipt authenticates
 * each keyed F0435 part and accounts for the complete unchecksummed F0434
 * dungeon tail. It does not materialize or publish runtime state. */
typedef struct {
    DM1OriginalSaveClassifyResult classify;
    uint16_t expected_checksums[DM1_V1_ATARI_SAVE_PART_COUNT];
    uint16_t actual_checksums[DM1_V1_ATARI_SAVE_PART_COUNT];
    uint32_t part_offsets[DM1_V1_ATARI_SAVE_PART_COUNT];
    uint32_t part_byte_counts[DM1_V1_ATARI_SAVE_PART_COUNT];
    uint32_t dungeon_offset;
    uint32_t dungeon_byte_count;
    uint32_t dungeon_column_count;
    uint16_t dungeon_ornament_seed;
    uint16_t dungeon_raw_map_byte_count;
    uint16_t dungeon_text_word_count;
    uint16_t dungeon_square_first_thing_count;
    /* ReDMCSB LOADSAVE.C GLOBAL_DATA scalars, published only after C0's
     * keyed checksum passes. Coordinates and indices retain source signedness. */
    uint16_t party_champion_count;
    uint32_t game_time;
    uint32_t last_random_number;
    uint16_t leader_hand_thing;
    int16_t party_map_x;
    int16_t party_map_y;
    int16_t party_direction;
    int16_t party_map_index;
    int16_t leader_index;
    int16_t magic_caster_champion_index;
    uint16_t event_count;
    uint16_t first_unused_event_index;
    uint16_t event_capacity;
    uint16_t current_active_group_count;
    uint16_t maximum_active_group_count;
    int32_t last_creature_attack_time;
    int32_t last_party_movement_time;
    int16_t disabled_movement_ticks;
    int16_t projectile_disabled_movement_ticks;
    uint16_t last_projectile_disabled_movement_direction;
    uint8_t dungeon_map_count;
    uint8_t parts_authenticated;
    int header_authenticated;
    int body_authenticated;
    int dungeon_layout_authenticated;
} Dm1V1AtariSaveF0435Receipt;

int dm1_v1_original_save_atari_f0435_receipt_bytes(
    const uint8_t *bytes, size_t size,
    Dm1V1AtariSaveF0435Receipt *out_receipt);

/* Authenticate and materialize the complete original Atari ST v1.0 save
 * dungeon tail as an owned big-endian runtime dungeon. out_world must point
 * to a zero-initialized GameWorld_Compat. This restores only F0434 state;
 * party champions and F0435 event queues are not imported. */
int dm1_v1_original_save_atari_f0435_materialize_dungeon_bytes(
    const uint8_t *bytes, size_t size,
    struct GameWorld_Compat *out_world,
    Dm1V1AtariSaveF0435Receipt *out_receipt);

/* Apply authenticated C1 ACTIVE_GROUP rows to a world whose Atari F0434
 * dungeon tail is already materialized. This does not publish an M11 save
 * session; C2 party champions and C3/C4 event queues must also be restored. */
int dm1_v1_original_save_atari_f0435_materialize_active_groups_bytes(
    const uint8_t *bytes, size_t size,
    struct GameWorld_Compat *in_out_world,
    Dm1V1AtariSaveF0435Receipt *out_receipt);

const char *dm1_v1_original_save_atari_f0435_result_name(int result);

#ifdef __cplusplus
}
#endif

#endif
