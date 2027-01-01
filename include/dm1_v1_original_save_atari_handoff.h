#ifndef DM1_V1_ORIGINAL_SAVE_ATARI_HANDOFF_H
#define DM1_V1_ORIGINAL_SAVE_ATARI_HANDOFF_H

#include "dm1_v1_champion_needs_pc34_compat.h"
#include <stddef.h>
#include <stdint.h>

#include "dm1_v1_original_save_classifier.h"

struct GameWorld_Compat;
struct DM1_EventQueue_V1;

#ifdef __cplusplus
extern "C" {
#endif

enum {
    DM1_V1_ATARI_SAVE_F0435_HEADER_BYTES = 512,
    DM1_V1_ATARI_SAVE_PART_COUNT = 5,
    DM1_V1_ATARI_SAVE_GLOBAL_BYTES = 128,
    DM1_V1_ATARI_SAVE_ACTIVE_GROUP_BYTES = 16,
    DM1_V1_ATARI_SAVE_CHAMPION_BYTES = 800,
    DM1_V1_ATARI_SAVE_PORTRAIT_BYTES = 464,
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

typedef struct {
    int16_t temporary_experience;
    int32_t experience;
} Dm1V1AtariSaveSkillReceipt;

/* Atari v1.0 C2 champion bytes, retained in source terms. In particular,
 * skill slots and planar portraits are not silently coerced to Amiga C2. */
typedef struct {
    uint8_t name[8];
    uint8_t title[20];
    uint8_t direction;
    uint8_t cell;
    uint8_t action_index;
    uint8_t symbol_step;
    uint8_t symbols[5];
    uint8_t poison_event_count;
    int16_t enable_action_event_index;
    int16_t hide_damage_event_index;
    uint16_t attributes;
    uint16_t wounds;
    int16_t health_current, health_maximum;
    int16_t stamina_current, stamina_maximum;
    int16_t mana_current, mana_maximum;
    int16_t action_defense;
    int16_t food, water;
    uint8_t attribute_maximums[6];
    uint8_t attribute_values[6];
    uint8_t attribute_minimums[6];
    uint8_t luck[3]; /* Statistics[0]: maximum, current, minimum */
    Dm1V1AtariSaveSkillReceipt skills[20];
    uint16_t inventory[30];
    uint16_t load;
    int16_t shield_defense;
    uint8_t planar_portrait[DM1_V1_ATARI_SAVE_PORTRAIT_BYTES];
} Dm1V1AtariSaveChampionReceipt;

typedef struct {
    Dm1V1AtariSaveChampionReceipt champions[4];
    int16_t magical_light_amount;
    uint8_t thieves_eye_count, footprints_count;
    int16_t shield_defense, fire_shield_defense, spell_shield_defense;
    uint8_t scent_count, freeze_life_ticks, first_scent_index;
    uint8_t last_scent_index, invisibility_count;
    uint8_t raw_party_info[DM1_V1_ATARI_SAVE_PARTY_INFO_BYTES];
} Dm1V1AtariSavePartyReceipt;

int dm1_v1_original_save_atari_f0435_receipt_bytes(
    const uint8_t *bytes, size_t size,
    Dm1V1AtariSaveF0435Receipt *out_receipt);

/* Decode the authenticated C2 source fields without publishing a runtime
 * party. Atari champion records contain 20 source skills and planar portraits;
 * the caller must use an Atari-specific runtime conversion before resume. */
int dm1_v1_original_save_atari_f0435_party_receipt_bytes(
    const uint8_t *bytes, size_t size,
    Dm1V1AtariSavePartyReceipt *out_party,
    Dm1V1AtariSaveF0435Receipt *out_receipt);

/* Convert one 32x29 Atari ST four-plane champion portrait into Firestaff's
 * high-nibble-first 4-bpp runtime bitmap. Input and output may be identical. */
int dm1_v1_original_save_atari_portrait_to_runtime_bytes(
    const uint8_t source[DM1_V1_ATARI_SAVE_PORTRAIT_BYTES],
    uint8_t out_runtime_bitmap[DM1_V1_ATARI_SAVE_PORTRAIT_BYTES]);

/* Materialize Atari C0/C2 champion and PARTY_INFO state into a world whose
 * dungeon is already loaded. */
int dm1_v1_original_save_atari_f0435_materialize_party_bytes(
    const uint8_t *bytes, size_t size,
    struct GameWorld_Compat *in_out_world,
    Dm1V1AtariSaveF0435Receipt *out_receipt);

/* Materialize the authenticated Atari C3/C4 source event table and heap.
 * This is a source queue only; M11 timeline adoption remains transactional. */
int dm1_v1_original_save_atari_f0435_materialize_event_queue_bytes(
    const uint8_t *bytes, size_t size,
    struct DM1_EventQueue_V1 *out_queue,
    Dm1V1AtariSaveF0435Receipt *out_receipt);

/* Materialize an Atari FormatID 1 save as one candidate world and timeline.
 * Unsupported active event families reject the whole candidate. */
int dm1_v1_original_save_atari_f0435_materialize_session_bytes(
    const uint8_t *bytes, size_t size,
    struct GameWorld_Compat *out_world,
    struct DM1_EventQueue_V1 *out_queue,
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

/* Runs the session made above on the saved EVENT pool and heap themselves,
 * as the original does. Returns 0 and changes nothing when it cannot. */
int dm1_v1_original_save_atari_f0435_use_event_pool_bytes(
    const uint8_t *bytes, size_t size,
    const struct DM1_EventQueue_V1 *queue, struct GameWorld_Compat *world);

/* Shared with the Amiga saves, which have the same 68000 records. */

struct TimelineEvent_Compat;
struct DM1_Event_V1;
struct DungeonDatState_Compat;

/* One saved EVENT as a host event (TIMELINE.C F0261). */
int dm1_v1_original_save_68000_event_to_timeline(
    const struct DM1_Event_V1 *source, int source_event_index,
    struct GameWorld_Compat *world, struct TimelineEvent_Compat *event);

/* The party's trail out of the 128 bytes of PARTY_INFO. `first_field_high`
 * says that the compiler packed bit fields from the highest bit down. */
int dm1_v1_original_save_68000_scents(
    const uint8_t *party_info, int first_field_high, const struct DungeonDatState_Compat *dungeon,
    DM1_V1_NeedsScentListPc34Compat *out_scents, uint32_t *out_fingerprint);

/* The ACTIVE_GROUP slots in use, in order. Returns how many, or -1. */
int dm1_v1_original_save_68000_active_group_slots(
    const uint8_t *rows, unsigned int row_count,
    int16_t *out_slots, int slot_capacity);

const char *dm1_v1_original_save_atari_f0435_result_name(int result);

#ifdef __cplusplus
}
#endif

#endif
