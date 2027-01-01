#include "dm1_v1_original_save_atari_handoff.h"
#include "memory_dungeon_dat_pc34_compat.h"
#include "memory_tick_orchestrator_pc34_compat.h"
#include "dm1_v1_group_state_bundle_pc34_compat.h"
#include "dm1_v1_skill_experience_pc34_compat.h"
#include "dm1_v1_event_timer_pc34_compat.h"
#include "dm1_v1_inventory_slot_placement_pc34_compat.h"
#include "memory_champion_lifecycle_pc34_compat.h"

#include "dm1_v1_sound_pc34_compat.h"
#include "dm1_v1_resurrection_pc34_compat.h"
#include "dm1_v1_original_save_pc34_handoff.h"
#include "memory_runtime_dynamics_pc34_compat.h"

#include <limits.h>
#include <stdlib.h>
#include <string.h>

static const uint8_t k_thing_record_bytes[16] = {
    4u, 6u, 4u, 8u, 16u, 4u, 4u, 4u,
    4u, 8u, 4u, 0u, 0u, 0u, 8u, 4u
};

static uint16_t read_be16(const uint8_t *bytes)
{
    return (uint16_t)(((uint16_t)bytes[0] << 8) | bytes[1]);
}

static uint32_t read_be32(const uint8_t *bytes)
{
    return ((uint32_t)bytes[0] << 24) |
           ((uint32_t)bytes[1] << 16) |
           ((uint32_t)bytes[2] << 8) |
           (uint32_t)bytes[3];
}

static int16_t read_be_i16(const uint8_t *bytes)
{
    return (int16_t)read_be16(bytes);
}

static int32_t read_be_i32(const uint8_t *bytes)
{
    return (int32_t)read_be32(bytes);
}

static uint16_t header_first_half_checksum(const uint8_t *header)
{
    uint16_t checksum = 0u;
    size_t index;

    for (index = 0u; index < 32u; ++index) {
        const uint8_t *row = header + index * 8u;
        checksum = (uint16_t)(checksum + read_be16(row));
        checksum = (uint16_t)(checksum ^ read_be16(row + 2u));
        checksum = (uint16_t)(checksum - read_be16(row + 4u));
        checksum = (uint16_t)(checksum ^ read_be16(row + 6u));
    }
    return checksum;
}

/* ReDMCSB READWRIT.C F0418/F0419 word stream. The returned checksum includes
 * each encrypted and plain word, starting with the part key. */
static uint16_t decode_part(uint8_t *bytes, size_t byte_count, uint16_t key)
{
    uint16_t checksum = key;
    const size_t word_count = byte_count / 2u;
    size_t index;

    for (index = 0u; index < word_count; ++index) {
        const uint16_t encrypted = read_be16(bytes + index * 2u);
        const uint16_t plain = (uint16_t)(encrypted ^ key);
        checksum = (uint16_t)(checksum + encrypted);
        bytes[index * 2u] = (uint8_t)(plain >> 8);
        bytes[index * 2u + 1u] = (uint8_t)plain;
        checksum = (uint16_t)(checksum + plain);
        key = (uint16_t)(key + (uint16_t)(word_count - index));
    }
    return checksum;
}

static int atari_dungeon_tail_layout(const uint8_t *tail, size_t tail_size,
                                     Dm1V1AtariSaveF0435Receipt *receipt)
{
    size_t expected_size = DM1_V1_ATARI_DUNGEON_HEADER_BYTES;
    size_t map_bytes;
    size_t column_count = 0u;
    size_t thing_bytes = 0u;
    uint16_t raw_map_bytes;
    uint16_t text_words;
    uint16_t square_words;
    uint8_t map_count;
    unsigned int map_index;
    unsigned int type;

    if (!tail || !receipt || tail_size < DM1_V1_ATARI_DUNGEON_HEADER_BYTES) {
        return 0;
    }
    raw_map_bytes = read_be16(tail + 2u);
    map_count = tail[4u];
    text_words = read_be16(tail + 6u);
    square_words = read_be16(tail + 10u);
    if (map_count == 0u || map_count > DM1_V1_ATARI_MAX_DUNGEON_MAPS) {
        return 0;
    }
    map_bytes = (size_t)map_count * DM1_V1_ATARI_DUNGEON_MAP_BYTES;
    if (map_bytes > tail_size - expected_size) return 0;
    expected_size += map_bytes;

    /* DEFS.H MEDIA016 stores Atari's DUNGEON_MAP bitfields big-endian, with
     * WidthMax in bits 6..10. F0434 allocates one cumulative entry for every
     * column (WidthMax + 1) on every map. */
    for (map_index = 0u; map_index < map_count; ++map_index) {
        const uint16_t bitfield_a = read_be16(
            tail + DM1_V1_ATARI_DUNGEON_HEADER_BYTES +
            map_index * DM1_V1_ATARI_DUNGEON_MAP_BYTES + 8u);
        column_count += ((size_t)(bitfield_a >> 6u) & 0x1fu) + 1u;
    }
    if (column_count > (SIZE_MAX - expected_size) / 2u) return 0;
    expected_size += column_count * 2u;
    if ((size_t)square_words > (SIZE_MAX - expected_size) / 2u) return 0;
    expected_size += (size_t)square_words * 2u;
    if ((size_t)text_words > (SIZE_MAX - expected_size) / 2u) return 0;
    expected_size += (size_t)text_words * 2u;

    for (type = 0u; type < 16u; ++type) {
        const size_t count = read_be16(tail + 12u + type * 2u);
        const size_t unit = k_thing_record_bytes[type];
        if (unit == 0u && count != 0u) return 0;
        if (unit != 0u && count > (SIZE_MAX - expected_size) / unit) return 0;
        thing_bytes += count * unit;
    }
    if (thing_bytes > SIZE_MAX - expected_size) return 0;
    expected_size += thing_bytes;
    if ((size_t)raw_map_bytes > SIZE_MAX - expected_size) return 0;
    expected_size += raw_map_bytes;

    /* Atari 1.0 and 1.1 end at the last raw-map byte. From 1.2 on, F0433
     * (CHANGE3_15) adds the sum of all the dungeon's bytes. */
    if (tail_size != expected_size) {
        uint16_t sum = 0u;
        size_t index;

        if (tail_size != expected_size + 2u) return 0;
        for (index = 0u; index < expected_size; ++index) {
            sum = (uint16_t)(sum + tail[index]);
        }
        if (sum != read_be16(tail + expected_size)) return 0;
    }
    receipt->dungeon_ornament_seed = read_be16(tail);
    receipt->dungeon_raw_map_byte_count = raw_map_bytes;
    receipt->dungeon_text_word_count = text_words;
    receipt->dungeon_square_first_thing_count = square_words;
    receipt->dungeon_column_count = (uint32_t)column_count;
    receipt->dungeon_map_count = map_count;
    receipt->dungeon_byte_count = (uint32_t)expected_size;
    receipt->dungeon_layout_authenticated = 1;
    return 1;
}

int dm1_v1_original_save_atari_f0435_receipt_bytes(
    const uint8_t *bytes, size_t size,
    Dm1V1AtariSaveF0435Receipt *out_receipt)
{
    Dm1V1AtariSaveF0435Receipt staged;
    uint8_t header[DM1_V1_ATARI_SAVE_F0435_HEADER_BYTES];
    uint8_t global[DM1_V1_ATARI_SAVE_GLOBAL_BYTES];
    uint16_t key;
    uint16_t header_sum;
    uint16_t actual_header_sum = 0u;
    size_t part_sizes[DM1_V1_ATARI_SAVE_PART_COUNT];
    size_t cursor = DM1_V1_ATARI_SAVE_F0435_HEADER_BYTES;
    size_t index;

    if (!bytes || !out_receipt) return DM1_V1_ATARI_SAVE_ERR_ARGUMENT;
    memset(&staged, 0, sizeof(staged));
    if (!dm1_v1_original_save_classify_bytes(bytes, size, &staged.classify)) {
        return DM1_V1_ATARI_SAVE_ERR_ARGUMENT;
    }
    if (staged.classify.shape != DM1_ORIGINAL_SAVE_SHAPE_ORIGINAL_DM1 ||
        staged.classify.format_id != 1u) {
        *out_receipt = staged;
        return DM1_V1_ATARI_SAVE_ERR_NOT_FORMAT1;
    }
    if (size < sizeof(header)) {
        *out_receipt = staged;
        return DM1_V1_ATARI_SAVE_ERR_HEADER;
    }
    memcpy(header, bytes, sizeof(header));
    header_sum = header_first_half_checksum(header);
    key = read_be16(header + 20u);
    actual_header_sum = decode_part(header + 256u, 256u, key);
    /* F0429's header sum covers decoded second-half words, not F0419's
     * running part checksum. */
    actual_header_sum = 0u;
    for (index = 0u; index < 128u; ++index) {
        actual_header_sum = (uint16_t)(actual_header_sum +
                                       read_be16(header + 256u + index * 2u));
    }
    if (header_sum != actual_header_sum || !staged.classify.header_checksum_ok) {
        *out_receipt = staged;
        return DM1_V1_ATARI_SAVE_ERR_HEADER;
    }
    staged.header_authenticated = 1;
    for (index = 0u; index < DM1_V1_ATARI_SAVE_PART_COUNT; ++index) {
        staged.expected_checksums[index] = read_be16(header + 342u + index * 2u);
    }

    if (size - cursor < sizeof(global)) {
        *out_receipt = staged;
        return DM1_V1_ATARI_SAVE_ERR_PART;
    }
    memcpy(global, bytes + cursor, sizeof(global));
    staged.part_offsets[0] = (uint32_t)cursor;
    staged.part_byte_counts[0] = sizeof(global);
    staged.actual_checksums[0] = decode_part(
        global, sizeof(global), read_be16(header + 310u));
    if (staged.actual_checksums[0] != staged.expected_checksums[0]) {
        *out_receipt = staged;
        return DM1_V1_ATARI_SAVE_ERR_PART;
    }
    ++staged.parts_authenticated;
    staged.game_time = read_be32(global);
    staged.last_random_number = read_be32(global + 4u);
    staged.leader_hand_thing = read_be16(global + 8u);
    staged.party_champion_count = read_be16(global + 10u);
    staged.party_map_x = read_be_i16(global + 12u);
    staged.party_map_y = read_be_i16(global + 14u);
    staged.party_direction = read_be_i16(global + 16u);
    staged.party_map_index = read_be_i16(global + 18u);
    staged.leader_index = read_be_i16(global + 20u);
    staged.magic_caster_champion_index = read_be_i16(global + 22u);
    staged.event_count = read_be16(global + 24u);
    staged.first_unused_event_index = read_be16(global + 26u);
    staged.event_capacity = read_be16(global + 28u);
    staged.current_active_group_count = read_be16(global + 30u);
    staged.last_creature_attack_time = read_be_i32(global + 32u);
    staged.last_party_movement_time = read_be_i32(global + 36u);
    staged.disabled_movement_ticks = read_be_i16(global + 40u);
    staged.projectile_disabled_movement_ticks = read_be_i16(global + 42u);
    staged.last_projectile_disabled_movement_direction = read_be16(global + 44u);
    staged.maximum_active_group_count = read_be16(global + 46u);
    if (staged.party_champion_count == 0u || staged.party_champion_count > 4u ||
        staged.party_map_x < 0 || staged.party_map_x >= 32 ||
        staged.party_map_y < 0 || staged.party_map_y >= 32 ||
        staged.party_direction < 0 || staged.party_direction > 3 ||
        staged.party_map_index < 0 || staged.party_map_index >= 32 ||
        (staged.leader_index != -1 &&
         (staged.leader_index < 0 ||
          staged.leader_index >= (int16_t)staged.party_champion_count)) ||
        (staged.magic_caster_champion_index != -1 &&
         (staged.magic_caster_champion_index < 0 ||
          staged.magic_caster_champion_index >=
              (int16_t)staged.party_champion_count)) ||
        staged.event_count > staged.event_capacity ||
        staged.first_unused_event_index > staged.event_capacity ||
        staged.event_capacity > DM1_V1_ATARI_MAX_EVENTS ||
        staged.current_active_group_count > staged.maximum_active_group_count ||
        staged.maximum_active_group_count > DM1_V1_ATARI_MAX_ACTIVE_GROUPS ||
        staged.disabled_movement_ticks < 0 ||
        staged.projectile_disabled_movement_ticks < 0 ||
        staged.last_projectile_disabled_movement_direction > 3u) {
        *out_receipt = staged;
        return DM1_V1_ATARI_SAVE_ERR_COUNTS;
    }

    part_sizes[0] = sizeof(global);
    part_sizes[1] = (size_t)staged.maximum_active_group_count *
                     DM1_V1_ATARI_SAVE_ACTIVE_GROUP_BYTES;
    part_sizes[2] = DM1_V1_ATARI_SAVE_PARTY_BYTES;
    part_sizes[3] = (size_t)staged.event_capacity * DM1_V1_ATARI_SAVE_EVENT_BYTES;
    part_sizes[4] = (size_t)staged.event_capacity * DM1_V1_ATARI_SAVE_TIMELINE_BYTES;
    cursor += part_sizes[0];
    for (index = 1u; index < DM1_V1_ATARI_SAVE_PART_COUNT; ++index) {
        uint8_t *part;
        if ((part_sizes[index] & 1u) != 0u ||
            part_sizes[index] > UINT32_MAX || cursor > UINT32_MAX ||
            cursor > size ||
            part_sizes[index] > size - cursor) {
            *out_receipt = staged;
            return DM1_V1_ATARI_SAVE_ERR_PART;
        }
        part = (uint8_t *)malloc(part_sizes[index] ? part_sizes[index] : 1u);
        if (!part) {
            *out_receipt = staged;
            return DM1_V1_ATARI_SAVE_ERR_PART;
        }
        memcpy(part, bytes + cursor, part_sizes[index]);
        staged.part_offsets[index] = (uint32_t)cursor;
        staged.part_byte_counts[index] = (uint32_t)part_sizes[index];
        staged.actual_checksums[index] = decode_part(
            part, part_sizes[index], read_be16(header + 310u + index * 2u));
        free(part);
        if (staged.actual_checksums[index] != staged.expected_checksums[index]) {
            *out_receipt = staged;
            return DM1_V1_ATARI_SAVE_ERR_PART;
        }
        cursor += part_sizes[index];
        ++staged.parts_authenticated;
    }
    staged.body_authenticated = 1;
    staged.dungeon_offset = (uint32_t)cursor;
    if (!atari_dungeon_tail_layout(bytes + cursor, size - cursor, &staged)) {
        *out_receipt = staged;
        return DM1_V1_ATARI_SAVE_ERR_DUNGEON;
    }
    if (cursor > UINT32_MAX || size - cursor > UINT32_MAX ||
        staged.party_map_index >= (int16_t)staged.dungeon_map_count) {
        staged.dungeon_layout_authenticated = 0;
        *out_receipt = staged;
        return DM1_V1_ATARI_SAVE_ERR_DUNGEON;
    }
    {
        const uint8_t *map = bytes + cursor +
            DM1_V1_ATARI_DUNGEON_HEADER_BYTES +
            (size_t)staged.party_map_index * DM1_V1_ATARI_DUNGEON_MAP_BYTES;
        const uint16_t bitfield_a = read_be16(map + 8u);
        const unsigned int width =
            ((unsigned int)(bitfield_a >> 6u) & 0x1fu) + 1u;
        const unsigned int height =
            ((unsigned int)(bitfield_a >> 11u) & 0x1fu) + 1u;
        if ((unsigned int)staged.party_map_x >= width ||
            (unsigned int)staged.party_map_y >= height) {
            staged.dungeon_layout_authenticated = 0;
            *out_receipt = staged;
            return DM1_V1_ATARI_SAVE_ERR_DUNGEON;
        }
    }
    /* FormatID 1 carries neither Platform nor DungeonID. Match the original
     * LOADSAVE.C legacy DM detector so this adapter cannot admit another
     * campaign's tail as Dungeon Master. */
    if (staged.dungeon_map_count != 14u || staged.dungeon_ornament_seed != 99u) {
        staged.dungeon_layout_authenticated = 0;
        *out_receipt = staged;
        return DM1_V1_ATARI_SAVE_ERR_DUNGEON;
    }
    *out_receipt = staged;
    return DM1_V1_ATARI_SAVE_OK;
}

const char *dm1_v1_original_save_atari_f0435_result_name(int result)
{
    switch (result) {
    case DM1_V1_ATARI_SAVE_OK: return "ok";
    case DM1_V1_ATARI_SAVE_ERR_ARGUMENT: return "argument";
    case DM1_V1_ATARI_SAVE_ERR_NOT_FORMAT1: return "not-format1";
    case DM1_V1_ATARI_SAVE_ERR_HEADER: return "header";
    case DM1_V1_ATARI_SAVE_ERR_PART: return "part";
    case DM1_V1_ATARI_SAVE_ERR_COUNTS: return "counts";
    case DM1_V1_ATARI_SAVE_ERR_DUNGEON: return "dungeon";
    default: return "unknown";
    }
}

int dm1_v1_original_save_atari_f0435_materialize_dungeon_bytes(
    const uint8_t *bytes, size_t size,
    struct GameWorld_Compat *out_world,
    Dm1V1AtariSaveF0435Receipt *out_receipt)
{
    Dm1V1AtariSaveF0435Receipt receipt;
    struct GameWorld_Compat candidate_world;
    struct DungeonDatState_Compat *dungeon = NULL;
    struct DungeonThings_Compat *things = NULL;
    uint8_t *tail = NULL;
    int result = DM1_V1_ATARI_SAVE_ERR_DUNGEON;

    if (!bytes || !out_world || out_world->dungeon || out_world->things ||
        out_world->ownsDungeon) {
        return DM1_V1_ATARI_SAVE_ERR_ARGUMENT;
    }
    memset(&candidate_world, 0, sizeof(candidate_world));
    memset(&receipt, 0, sizeof(receipt));
    result = dm1_v1_original_save_atari_f0435_receipt_bytes(
        bytes, size, &receipt);
    if (out_receipt) *out_receipt = receipt;
    if (result != DM1_V1_ATARI_SAVE_OK) return result;
    if (!receipt.dungeon_layout_authenticated ||
        receipt.dungeon_byte_count == 0u ||
        receipt.dungeon_byte_count > (uint32_t)INT_MAX ||
        receipt.dungeon_offset > size ||
        receipt.dungeon_byte_count > size - receipt.dungeon_offset) {
        return DM1_V1_ATARI_SAVE_ERR_DUNGEON;
    }

    tail = (uint8_t *)malloc(receipt.dungeon_byte_count);
    dungeon = (struct DungeonDatState_Compat *)calloc(1u, sizeof(*dungeon));
    things = (struct DungeonThings_Compat *)calloc(1u, sizeof(*things));
    if (!tail || !dungeon || !things) {
        result = DM1_V1_ATARI_SAVE_ERR_PART;
        goto cleanup;
    }
    memcpy(tail, bytes + receipt.dungeon_offset, receipt.dungeon_byte_count);
    /* ReDMCSB LOADSAVE.C F0435/F0434 loads Atari FormatID 1's big-endian
     * dungeon tail. Its end, and the checksum after it from 1.2 on, were
     * checked above before the shared body decoder is called. */
    if (!F0505_DUNGEON_LoadAtariV10TailBuffer_Compat(
            tail, (int)receipt.dungeon_byte_count, dungeon, things)) {
        result = DM1_V1_ATARI_SAVE_ERR_DUNGEON;
        goto cleanup;
    }
    dungeon->originalSaveTailBytes = tail;
    dungeon->originalSaveTailByteCount = (int)receipt.dungeon_byte_count;
    dungeon->originalSaveTailPristine = 1;
    tail = NULL;
    candidate_world.dungeon = dungeon;
    candidate_world.things = things;
    candidate_world.ownsDungeon = 1;
    candidate_world.dungeonFingerprint =
        ((uint32_t)receipt.dungeon_ornament_seed << 16) ^
        receipt.dungeon_byte_count;
    result = DM1_V1_ATARI_SAVE_OK;
    dungeon = NULL;
    things = NULL;
    out_world->dungeon = candidate_world.dungeon;
    out_world->things = candidate_world.things;
    out_world->ownsDungeon = candidate_world.ownsDungeon;
    out_world->dungeonFingerprint = candidate_world.dungeonFingerprint;
    candidate_world.dungeon = NULL;
    candidate_world.things = NULL;
    candidate_world.ownsDungeon = 0;

cleanup:
    if (things) {
        F0504_DUNGEON_FreeThingData_Compat(things);
        free(things);
    }
    if (dungeon) {
        F0502_DUNGEON_FreeTileData_Compat(dungeon);
        F0500_DUNGEON_FreeDatHeader_Compat(dungeon);
        free(dungeon);
    }
    free(tail);
    if (out_receipt && result != DM1_V1_ATARI_SAVE_OK) {
        *out_receipt = receipt;
    }
    return result;
}

static int atari_f0435_plain_part(
    const uint8_t *bytes, size_t size,
    const Dm1V1AtariSaveF0435Receipt *receipt,
    unsigned int part_index, uint8_t **out_part, size_t *out_size)
{
    uint8_t header[DM1_V1_ATARI_SAVE_F0435_HEADER_BYTES];
    uint8_t *part;
    uint16_t header_key;
    uint16_t part_key;
    size_t part_size;

    if (out_part) *out_part = NULL;
    if (out_size) *out_size = 0u;
    if (!bytes || !receipt || !out_part || !out_size ||
        part_index >= DM1_V1_ATARI_SAVE_PART_COUNT ||
        !receipt->body_authenticated || size < sizeof(header) ||
        receipt->part_offsets[part_index] > size ||
        receipt->part_byte_counts[part_index] >
            size - receipt->part_offsets[part_index]) {
        return DM1_V1_ATARI_SAVE_ERR_ARGUMENT;
    }
    part_size = receipt->part_byte_counts[part_index];
    if ((part_size & 1u) != 0u) return DM1_V1_ATARI_SAVE_ERR_PART;
    memcpy(header, bytes, sizeof(header));
    header_key = read_be16(header + 20u);
    (void)decode_part(header + 256u, 256u, header_key);
    part_key = read_be16(header + 310u + part_index * 2u);
    part = (uint8_t *)malloc(part_size ? part_size : 1u);
    if (!part) return DM1_V1_ATARI_SAVE_ERR_PART;
    if (part_size) {
        memcpy(part, bytes + receipt->part_offsets[part_index], part_size);
        if (decode_part(part, part_size, part_key) !=
            receipt->expected_checksums[part_index]) {
            free(part);
            return DM1_V1_ATARI_SAVE_ERR_PART;
        }
    }
    *out_part = part;
    *out_size = part_size;
    return DM1_V1_ATARI_SAVE_OK;
}

int dm1_v1_original_save_atari_f0435_party_receipt_bytes(
    const uint8_t *bytes, size_t size,
    Dm1V1AtariSavePartyReceipt *out_party,
    Dm1V1AtariSaveF0435Receipt *out_receipt)
{
    Dm1V1AtariSaveF0435Receipt receipt;
    Dm1V1AtariSavePartyReceipt staged;
    uint8_t *source = NULL;
    size_t source_size = 0u;
    unsigned int champion;
    int result;

    if (!bytes || !out_party) return DM1_V1_ATARI_SAVE_ERR_ARGUMENT;
    memset(&receipt, 0, sizeof(receipt));
    memset(&staged, 0, sizeof(staged));
    result = dm1_v1_original_save_atari_f0435_receipt_bytes(
        bytes, size, &receipt);
    if (out_receipt) *out_receipt = receipt;
    if (result != DM1_V1_ATARI_SAVE_OK) return result;
    result = atari_f0435_plain_part(bytes, size, &receipt, 2u,
                                    &source, &source_size);
    if (result != DM1_V1_ATARI_SAVE_OK) return result;
    if (source_size != DM1_V1_ATARI_SAVE_PARTY_BYTES) {
        free(source);
        return DM1_V1_ATARI_SAVE_ERR_PART;
    }

    /* ReDMCSB DEFS.H CHAMPION_INCLUDING_PORTRAIT and LOADSAVE.C:F0435.
     * The Atari compiler's 16-bit layout inserts byte 91; the 20 SKILL
     * records and planar portrait remain source-shaped in this receipt. */
    for (champion = 0u; champion < 4u; ++champion) {
        const uint8_t *src = source +
            (size_t)champion * DM1_V1_ATARI_SAVE_CHAMPION_BYTES;
        Dm1V1AtariSaveChampionReceipt *dst = &staged.champions[champion];
        unsigned int index;
        memcpy(dst->name, src, sizeof(dst->name));
        memcpy(dst->title, src + 8u, sizeof(dst->title));
        dst->direction = src[28u];
        dst->cell = src[29u];
        dst->action_index = src[32u];
        dst->symbol_step = src[33u];
        memcpy(dst->symbols, src + 34u, sizeof(dst->symbols));
        dst->poison_event_count = src[42u];
        dst->enable_action_event_index = read_be_i16(src + 44u);
        dst->hide_damage_event_index = read_be_i16(src + 46u);
        dst->attributes = read_be16(src + 48u);
        dst->wounds = read_be16(src + 50u);
        dst->health_current = read_be_i16(src + 52u);
        dst->health_maximum = read_be_i16(src + 54u);
        dst->stamina_current = read_be_i16(src + 56u);
        dst->stamina_maximum = read_be_i16(src + 58u);
        dst->mana_current = read_be_i16(src + 60u);
        dst->mana_maximum = read_be_i16(src + 62u);
        dst->action_defense = read_be_i16(src + 64u);
        dst->food = read_be_i16(src + 66u);
        dst->water = read_be_i16(src + 68u);
        for (index = 0u; index < 6u; ++index) {
            const uint8_t *stat = src + 70u + (index + 1u) * 3u;
            dst->attribute_maximums[index] = stat[0u];
            dst->attribute_values[index] = stat[1u];
            dst->attribute_minimums[index] = stat[2u];
        }
        memcpy(dst->luck, src + 70u, sizeof(dst->luck));
        for (index = 0u; index < 20u; ++index) {
            const uint8_t *skill = src + 92u + (size_t)index * 6u;
            dst->skills[index].temporary_experience = read_be_i16(skill);
            dst->skills[index].experience = read_be_i32(skill + 2u);
        }
        for (index = 0u; index < 30u; ++index) {
            dst->inventory[index] = read_be16(src + 212u + index * 2u);
        }
        dst->load = read_be16(src + 272u);
        dst->shield_defense = read_be_i16(src + 274u);
        memcpy(dst->planar_portrait, src + 336u,
               sizeof(dst->planar_portrait));
        if (dst->direction > 3u || dst->cell > 3u ||
            dst->symbol_step > 3u) {
            free(source);
            return DM1_V1_ATARI_SAVE_ERR_PART;
        }
    }
    {
        const uint8_t *info = source +
            4u * DM1_V1_ATARI_SAVE_CHAMPION_BYTES;
        memcpy(staged.raw_party_info, info, sizeof(staged.raw_party_info));
        staged.magical_light_amount = read_be_i16(info);
        staged.thieves_eye_count = info[2u];
        staged.footprints_count = info[3u];
        staged.shield_defense = read_be_i16(info + 4u);
        staged.fire_shield_defense = read_be_i16(info + 6u);
        staged.spell_shield_defense = read_be_i16(info + 8u);
        staged.scent_count = info[10u];
        staged.freeze_life_ticks = info[11u];
        /* PARTY_INFO: header through First/LastScentIndex is 14 bytes;
         * SCENT[24] is 48 bytes and ScentStrengths[24] ends at offset 86. */
        staged.first_scent_index = info[12u];
        staged.last_scent_index = info[13u];
        staged.invisibility_count = info[86u];
    }
    free(source);
    *out_party = staged;
    return DM1_V1_ATARI_SAVE_OK;
}

int dm1_v1_original_save_atari_portrait_to_runtime_bytes(
    const uint8_t source[DM1_V1_ATARI_SAVE_PORTRAIT_BYTES],
    uint8_t out_runtime_bitmap[DM1_V1_ATARI_SAVE_PORTRAIT_BYTES])
{
    uint8_t decoded[DM1_V1_ATARI_SAVE_PORTRAIT_BYTES];
    unsigned int y;
    if (!source || !out_runtime_bitmap) return 0;
    memset(decoded, 0, sizeof(decoded));
    /* ReDMCSB PORTRAIT.C:F0516 reads two adjacent 16-pixel words from each
     * plane per scanline. Decode those four big-endian plane words directly
     * to the nibble-packed 32x29 bitmap consumed by the M11 champion panel. */
    for (y = 0u; y < 29u; ++y) {
        unsigned int word_group;
        for (word_group = 0u; word_group < 2u; ++word_group) {
            uint16_t planes[4];
            unsigned int plane;
            unsigned int xbit;
            const size_t group_offset = (size_t)y * 16u +
                                        (size_t)word_group * 8u;
            for (plane = 0u; plane < 4u; ++plane) {
                planes[plane] = read_be16(source + group_offset + plane * 2u);
            }
            for (xbit = 0u; xbit < 16u; ++xbit) {
                uint8_t pixel = 0u;
                const uint16_t mask = (uint16_t)(0x8000u >> xbit);
                const unsigned int x = word_group * 16u + xbit;
                size_t pixel_offset = (size_t)y * 16u + x / 2u;
                for (plane = 0u; plane < 4u; ++plane) {
                    if (planes[plane] & mask) pixel |= (uint8_t)(1u << plane);
                }
                decoded[pixel_offset] |= (uint8_t)(pixel <<
                    ((x & 1u) == 0u ? 4u : 0u));
            }
        }
    }
    memcpy(out_runtime_bitmap, decoded, sizeof(decoded));
    return 1;
}

static uint32_t atari_scent_receipt_fingerprint(
    const DM1_V1_NeedsScentListPc34Compat *scents)
{
    uint32_t hash = UINT32_C(2166136261);
    uint16_t index;
#define ATARI_SCENT_HASH_BYTE(value) \
    do { hash ^= (uint8_t)(value); hash *= UINT32_C(16777619); } while (0)
    if (!scents) return 0u;
    ATARI_SCENT_HASH_BYTE(scents->count);
    ATARI_SCENT_HASH_BYTE(scents->count >> 8u);
    ATARI_SCENT_HASH_BYTE(scents->firstScentIndex);
    ATARI_SCENT_HASH_BYTE(scents->firstScentIndex >> 8u);
    ATARI_SCENT_HASH_BYTE(scents->lastScentIndex);
    ATARI_SCENT_HASH_BYTE(scents->lastScentIndex >> 8u);
    for (index = 0u; index < scents->count; ++index) {
        const DM1_V1_NeedsScentPc34Compat *scent = &scents->entries[index];
        ATARI_SCENT_HASH_BYTE(scent->mapX);
        ATARI_SCENT_HASH_BYTE(scent->mapX >> 8u);
        ATARI_SCENT_HASH_BYTE(scent->mapY);
        ATARI_SCENT_HASH_BYTE(scent->mapY >> 8u);
        ATARI_SCENT_HASH_BYTE(scent->mapIndex);
        ATARI_SCENT_HASH_BYTE(scent->mapIndex >> 8u);
        ATARI_SCENT_HASH_BYTE(scent->strength);
    }
#undef ATARI_SCENT_HASH_BYTE
    return hash ? hash : 1u;
}

static int atari_event_is_before(const struct DM1_Event_V1 *a, int index_a,
                                const struct DM1_Event_V1 *b, int index_b)
{
    const uint32_t time_a = a->map_time & UINT32_C(0x00ffffff);
    const uint32_t time_b = b->map_time & UINT32_C(0x00ffffff);
    const uint16_t type_priority_a =
        (uint16_t)(((uint16_t)a->type << 8u) | a->priority);
    const uint16_t type_priority_b =
        (uint16_t)(((uint16_t)b->type << 8u) | b->priority);
    if (time_a != time_b) return time_a < time_b;
    if (type_priority_a != type_priority_b) {
        return type_priority_a > type_priority_b;
    }
    return index_a <= index_b;
}

int dm1_v1_original_save_68000_scents(
    const uint8_t *party_info, int first_field_high, const struct DungeonDatState_Compat *dungeon,
    DM1_V1_NeedsScentListPc34Compat *out_scents, uint32_t *out_fingerprint)
{
    DM1_V1_NeedsScentListPc34Compat scents;
    unsigned int index;

    if (!party_info || !dungeon || !out_scents || !out_fingerprint) return 0;
    memset(&scents, 0, sizeof(scents));
    /* DEFS.H PARTY_INFO:861-866: ScentCount at 10, First and LastScentIndex
     * at 12 and 13, 24 scents at 14 and their strengths at 62. */
    scents.count = party_info[10u];
    scents.firstScentIndex = party_info[12u];
    scents.lastScentIndex = party_info[13u];
    if (scents.count > DM1_V1_NEEDS_SCENT_CAPACITY ||
        scents.firstScentIndex > scents.count ||
        scents.lastScentIndex > scents.count) return 0;
    for (index = 0u; index < scents.count; ++index) {
        uint16_t packed_location = read_be16(party_info + 14u + index * 2u);
        DM1_V1_NeedsScentPc34Compat *scent = &scents.entries[index];
        const struct DungeonMapDesc_Compat *map;
        /* DEFS.H SCENT is MapX:5, MapY:5, MapIndex:6. The Atari ST compiler
         * puts the first field in the lowest bits, the Amiga one in the
         * highest. */
        if (first_field_high) {
            packed_location = (uint16_t)((packed_location >> 11u) |
                (((packed_location >> 6u) & 0x1fu) << 5u) |
                ((packed_location & 0x3fu) << 10u));
        }
        scent->mapX = (uint16_t)(packed_location & 0x1fu);
        scent->mapY = (uint16_t)((packed_location >> 5u) & 0x1fu);
        scent->mapIndex = (uint16_t)((packed_location >> 10u) & 0x3fu);
        scent->strength = party_info[62u + index];
        if (scent->mapIndex >= dungeon->header.mapCount) return 0;
        map = &dungeon->maps[scent->mapIndex];
        if (scent->mapX >= map->width || scent->mapY >= map->height) return 0;
    }
    *out_scents = scents;
    *out_fingerprint = scents.count != 0u
        ? atari_scent_receipt_fingerprint(&scents) : 0u;
    return 1;
}

int dm1_v1_original_save_68000_active_group_slots(
    const uint8_t *rows, unsigned int row_count,
    int16_t *out_slots, int slot_capacity)
{
    unsigned int index;
    int count = 0;

    if ((!rows && row_count) || !out_slots) return -1;
    for (index = 0u; index < row_count; ++index) {
        /* F0184 leaves GroupThingIndex at -1 in a slot no longer used. */
        if (read_be_i16(rows + (size_t)index *
                        DM1_V1_ATARI_SAVE_ACTIVE_GROUP_BYTES) < 0) continue;
        if (count >= slot_capacity) return -1;
        out_slots[count++] = (int16_t)index;
    }
    return count;
}

int dm1_v1_original_save_atari_f0435_use_event_pool_bytes(
    const uint8_t *bytes, size_t size,
    const struct DM1_EventQueue_V1 *queue, struct GameWorld_Compat *world)
{
    Dm1V1AtariSaveF0435Receipt receipt;
    int16_t slots[DM1_PC34_ACTIVE_GROUP_CAPACITY];
    uint8_t *rows = NULL;
    size_t rows_size = 0u;
    int count;

    if (!bytes || !queue || !world ||
        dm1_v1_original_save_atari_f0435_receipt_bytes(
            bytes, size, &receipt) != DM1_V1_ATARI_SAVE_OK ||
        atari_f0435_plain_part(bytes, size, &receipt, 1u, &rows, &rows_size) !=
            DM1_V1_ATARI_SAVE_OK) return 0;
    count = dm1_v1_original_save_68000_active_group_slots(
        rows, (unsigned int)(rows_size / DM1_V1_ATARI_SAVE_ACTIVE_GROUP_BYTES),
        slots, DM1_PC34_ACTIVE_GROUP_CAPACITY);
    free(rows);
    return count >= 0 && dm1_v1_original_save_68000_use_event_pool(
        queue, slots, count, DM1_NATIVE_EDITION_ATARI_ST, world);
}

int dm1_v1_original_save_atari_f0435_materialize_party_bytes(
    const uint8_t *bytes, size_t size,
    struct GameWorld_Compat *in_out_world,
    Dm1V1AtariSaveF0435Receipt *out_receipt)
{
    Dm1V1AtariSaveF0435Receipt receipt;
    Dm1V1AtariSavePartyReceipt source_party;
    struct PartyState_Compat candidate_party;
    struct LifecycleState_Compat candidate_lifecycle;
    struct MagicState_Compat candidate_magic;
    struct RngState_Compat candidate_rng;
    DM1_V1_NeedsScentListPc34Compat candidate_scents;
    uint32_t candidate_scent_fingerprint = 0u;
    DM1_ChampionSkillState candidate_skill_states[CHAMPION_MAX_PARTY];
    unsigned int champion;
    int result;

    if (!bytes || !in_out_world || !in_out_world->dungeon ||
        !in_out_world->things || !in_out_world->things->loaded) {
        return DM1_V1_ATARI_SAVE_ERR_ARGUMENT;
    }
    memset(&receipt, 0, sizeof(receipt));
    memset(&source_party, 0, sizeof(source_party));
    result = dm1_v1_original_save_atari_f0435_receipt_bytes(
        bytes, size, &receipt);
    if (out_receipt) *out_receipt = receipt;
    if (result != DM1_V1_ATARI_SAVE_OK) return result;
    if (receipt.party_champion_count == 0u ||
        receipt.party_champion_count > CHAMPION_MAX_PARTY ||
        receipt.party_map_index < 0 ||
        receipt.party_map_index >= in_out_world->dungeon->header.mapCount ||
        receipt.party_map_x < 0 || receipt.party_map_y < 0 ||
        receipt.party_map_x >=
            in_out_world->dungeon->maps[receipt.party_map_index].width ||
        receipt.party_map_y >=
            in_out_world->dungeon->maps[receipt.party_map_index].height ||
        receipt.party_direction < 0 || receipt.party_direction > 3 ||
        receipt.leader_index < 0 ||
        receipt.leader_index >= (int16_t)receipt.party_champion_count) {
        return DM1_V1_ATARI_SAVE_ERR_COUNTS;
    }
    result = dm1_v1_original_save_atari_f0435_party_receipt_bytes(
        bytes, size, &source_party, NULL);
    if (result != DM1_V1_ATARI_SAVE_OK) return result;
    if (!dm1_v1_original_save_68000_scents(
            source_party.raw_party_info, 0, in_out_world->dungeon,
            &candidate_scents, &candidate_scent_fingerprint)) {
        return DM1_V1_ATARI_SAVE_ERR_COUNTS;
    }

    memset(&candidate_party, 0, sizeof(candidate_party));
    candidate_party.championCount = receipt.party_champion_count;
    candidate_party.mapIndex = receipt.party_map_index;
    candidate_party.mapX = receipt.party_map_x;
    candidate_party.mapY = receipt.party_map_y;
    candidate_party.direction = receipt.party_direction;
    candidate_party.activeChampionIndex = receipt.leader_index;
    for (champion = 0u; champion < CHAMPION_MAX_PARTY; ++champion) {
        const Dm1V1AtariSaveChampionReceipt *src =
            &source_party.champions[champion];
        struct ChampionState_Compat *dst =
            &candidate_party.champions[champion];
        unsigned int index;
        F0600_CHAMPION_InitEmpty_Compat(dst);
        dm1_skill_state_init(&candidate_skill_states[champion]);
        if (champion >= receipt.party_champion_count) continue;
        dst->present = 1;
        dst->portraitIndex = (int)champion;
        memcpy(dst->name, src->name, sizeof(dst->name));
        memcpy(dst->title, src->title, sizeof(dst->title));
        dst->direction = src->direction;
        dst->cell = src->cell;
        dst->actionIndex = src->action_index;
        /* C2 stores PoisonEventCount (the number of queued poison events),
         * not the accumulated poison dose used by gameplay. C3 ownership is
         * restored separately; never turn a timer count into poison damage. */
        dst->poisonDose = 0u;
        dst->wounds = src->wounds;
        dst->hp.current = src->health_current;
        dst->hp.maximum = src->health_maximum;
        dst->hp.shifted = (uint16_t)((uint16_t)dst->hp.maximum << 1u);
        dst->stamina.current = src->stamina_current;
        dst->stamina.maximum = src->stamina_maximum;
        dst->stamina.shifted = (uint16_t)((uint16_t)dst->stamina.maximum << 1u);
        dst->mana.current = src->mana_current;
        dst->mana.maximum = src->mana_maximum;
        dst->mana.shifted = (uint16_t)((uint16_t)dst->mana.maximum << 1u);
        dst->actionDefense = src->action_defense;
        dst->food = src->food;
        dst->water = src->water;
        dst->load = src->load;
        for (index = 0u; index < CHAMPION_ATTR_COUNT; ++index) {
            dst->attributeMaximums[index] = src->attribute_maximums[index];
            dst->attributes[index] = src->attribute_values[index];
        }
        for (index = 0u; index < CHAMPION_SLOT_COUNT; ++index) {
            const uint16_t thing = src->inventory[index];
            if (thing != THING_NONE) {
                const unsigned int type = (thing >> 10u) & 0x0fu;
                const unsigned int thing_index = thing & 0x03ffu;
                if (thing == THING_ENDOFLIST || type >= 16u ||
                    thing_index >=
                        (unsigned int)in_out_world->things->thingCounts[type]) {
                    return DM1_V1_ATARI_SAVE_ERR_COUNTS;
                }
            }
            /* DEFS.H C00_SLOT_READY_HAND..C29: the file has the hands first. */
            dst->inventory[dm1_v1_inventory_champion_slot_for_source_slot_box_pc34(
                (int)index + 8)] = thing;
        }
        if (!dm1_v1_original_save_atari_portrait_to_runtime_bytes(
                src->planar_portrait, dst->portraitBitmap)) {
            return DM1_V1_ATARI_SAVE_ERR_PART;
        }
        dst->portraitBitmapValid = 1;
        for (index = 0u; index < DM1_BASE_SKILL_COUNT; ++index) {
            const int32_t experience = src->skills[index].experience;
            candidate_skill_states[champion].skills[index].temporaryExperience =
                src->skills[index].temporary_experience;
            candidate_skill_states[champion].skills[index].experience = experience;
            dst->skillExperience[index] = (uint32_t)experience;
            dst->skillLevels[index] = (unsigned short)dm1_skill_get_level(
                &candidate_skill_states[champion], (int)index, 0);
        }
        for (; index < DM1_TOTAL_SKILL_COUNT; ++index) {
            candidate_skill_states[champion].skills[index].temporaryExperience =
                src->skills[index].temporary_experience;
            candidate_skill_states[champion].skills[index].experience =
                src->skills[index].experience;
        }
    }

    if (!F0859_LIFECYCLE_Init_Compat(&candidate_lifecycle,
                                     &candidate_party)) {
        return DM1_V1_ATARI_SAVE_ERR_PART;
    }
    for (champion = 0u; champion < receipt.party_champion_count; ++champion) {
        const Dm1V1AtariSaveChampionReceipt *src =
            &source_party.champions[champion];
        struct ChampionLifecycleState_Compat *dst =
            &candidate_lifecycle.champions[champion];
        unsigned int index;
        dst->shieldDefense = src->shield_defense;
        dst->poisonEventCount = src->poison_event_count;
        dst->food = src->food;
        dst->water = src->water;
        dst->maxHealth = src->health_maximum;
        dst->maxStamina = src->stamina_maximum;
        dst->maxMana = src->mana_maximum;
        memcpy(dst->statistics[LIFECYCLE_STAT_LUCK], src->luck,
               sizeof(src->luck));
        for (index = 0u; index < CHAMPION_ATTR_COUNT; ++index) {
            const unsigned int row = index + 1u;
            dst->statistics[row][LIFECYCLE_STAT_MAXIMUM] =
                src->attribute_maximums[index];
            dst->statistics[row][LIFECYCLE_STAT_CURRENT] =
                src->attribute_values[index];
            dst->statistics[row][LIFECYCLE_STAT_MINIMUM] =
                src->attribute_minimums[index];
        }
        for (index = 0u; index < LIFECYCLE_SKILL_COUNT; ++index) {
            dst->skills20[index].experience =
                candidate_skill_states[champion].skills[index].experience;
            dst->skills20[index].temporaryExperience =
                candidate_skill_states[champion].skills[index].temporaryExperience;
        }
    }
    memset(&candidate_magic, 0, sizeof(candidate_magic));
    candidate_magic.magicalLightAmount = source_party.magical_light_amount;
    candidate_magic.event73CountThievesEye = source_party.thieves_eye_count;
    candidate_magic.event79CountFootprints = source_party.footprints_count;
    candidate_magic.event71CountInvisibility = source_party.invisibility_count;
    candidate_magic.magicFootprintsActive = source_party.footprints_count > 0u;
    candidate_magic.partyShieldDefense = source_party.shield_defense;
    candidate_magic.fireShieldDefense = source_party.fire_shield_defense;
    candidate_magic.spellShieldDefense = source_party.spell_shield_defense;
    candidate_magic.scentCount = source_party.scent_count;
    candidate_magic.firstScentIndex = source_party.first_scent_index;
    candidate_magic.lastScentIndex = source_party.last_scent_index;
    candidate_magic.freezeLifeTicks = source_party.freeze_life_ticks;

    if (!F0730_COMBAT_RngInit_Compat(&candidate_rng,
                                     receipt.last_random_number)) {
        return DM1_V1_ATARI_SAVE_ERR_PART;
    }

    in_out_world->party = candidate_party;
    in_out_world->lifecycle = candidate_lifecycle;
    in_out_world->magic = candidate_magic;
    in_out_world->pc34PartyScentReceipt = candidate_scents;
    in_out_world->pc34PartyScentReceiptFingerprint =
        candidate_scent_fingerprint;
    in_out_world->pc34PartyScentReceiptValid =
        candidate_scents.count != 0u;
    in_out_world->partyMapIndex = receipt.party_map_index;
    in_out_world->newPartyMapIndex = receipt.party_map_index;
    in_out_world->freezeLifeTicks = source_party.freeze_life_ticks;
    in_out_world->disabledMovementTicks = receipt.disabled_movement_ticks;
    in_out_world->projectileDisabledMovementTicks =
        receipt.projectile_disabled_movement_ticks;
    in_out_world->lastProjectileDisabledMovementDirection =
        receipt.last_projectile_disabled_movement_direction;
    in_out_world->gameTick = receipt.game_time;
    in_out_world->lifecycle.gameTime = receipt.game_time;
    in_out_world->lifecycle.lastCreatureAttackTime =
        (uint32_t)receipt.last_creature_attack_time;
    in_out_world->masterRng = candidate_rng;
    in_out_world->lifecycle.status.partyShieldDefense =
        source_party.shield_defense;
    in_out_world->lifecycle.status.partyFireShieldDefense =
        source_party.fire_shield_defense;
    in_out_world->lifecycle.status.partySpellShieldDefense =
        source_party.spell_shield_defense;
    in_out_world->lifecycle.status.invisibilityCount =
        source_party.invisibility_count;
    in_out_world->lifecycle.status.thievesEyeCount =
        source_party.thieves_eye_count;
    in_out_world->lifecycle.status.footprintsCount =
        source_party.footprints_count;
    return DM1_V1_ATARI_SAVE_OK;
}

int dm1_v1_original_save_atari_f0435_materialize_event_queue_bytes(
    const uint8_t *bytes, size_t size,
    struct DM1_EventQueue_V1 *out_queue,
    Dm1V1AtariSaveF0435Receipt *out_receipt)
{
    Dm1V1AtariSaveF0435Receipt receipt;
    struct DM1_EventQueue_V1 candidate;
    uint8_t *events = NULL;
    uint8_t *heap = NULL;
    uint8_t referenced[DM1_EVENT_MAX_COUNT];
    size_t event_size, heap_size;
    unsigned int index;
    int result;

    if (!bytes || !out_queue) return DM1_V1_ATARI_SAVE_ERR_ARGUMENT;
    memset(&receipt, 0, sizeof(receipt));
    result = dm1_v1_original_save_atari_f0435_receipt_bytes(
        bytes, size, &receipt);
    if (out_receipt) *out_receipt = receipt;
    if (result != DM1_V1_ATARI_SAVE_OK) return result;
    if (receipt.event_capacity > DM1_EVENT_MAX_COUNT ||
        receipt.event_count > receipt.event_capacity ||
        receipt.first_unused_event_index > receipt.event_capacity) {
        return DM1_V1_ATARI_SAVE_ERR_COUNTS;
    }
    event_size = receipt.part_byte_counts[3u];
    heap_size = receipt.part_byte_counts[4u];
    if (event_size != (size_t)receipt.event_capacity *
                      DM1_V1_ATARI_SAVE_EVENT_BYTES ||
        heap_size != (size_t)receipt.event_capacity *
                     DM1_V1_ATARI_SAVE_TIMELINE_BYTES) {
        return DM1_V1_ATARI_SAVE_ERR_PART;
    }
    result = atari_f0435_plain_part(bytes, size, &receipt, 3u,
                                    &events, &event_size);
    if (result != DM1_V1_ATARI_SAVE_OK) goto cleanup;
    result = atari_f0435_plain_part(bytes, size, &receipt, 4u,
                                    &heap, &heap_size);
    if (result != DM1_V1_ATARI_SAVE_OK) goto cleanup;
    memset(&candidate, 0, sizeof(candidate));
    memset(referenced, 0, sizeof(referenced));
    candidate.gameTick = receipt.game_time;
    candidate.maxEvents = receipt.event_capacity;
    candidate.eventCount = receipt.event_count;
    candidate.firstUnusedIndex = receipt.first_unused_event_index;
    for (index = 0u; index < receipt.event_capacity; ++index) {
        const uint8_t *src = events +
            (size_t)index * DM1_V1_ATARI_SAVE_EVENT_BYTES;
        candidate.events[index].map_time = read_be32(src);
        candidate.events[index].type = src[4u];
        candidate.events[index].priority = src[5u];
        candidate.events[index].b_mapX = src[6u];
        candidate.events[index].b_mapY = src[7u];
        candidate.events[index].c_cell = src[8u];
        candidate.events[index].c_effect = src[9u];
    }
    for (index = 0u; index < receipt.event_count; ++index) {
        const uint16_t event_index = read_be16(
            heap + (size_t)index * DM1_V1_ATARI_SAVE_TIMELINE_BYTES);
        unsigned int earlier;
        if (event_index >= receipt.event_capacity ||
            candidate.events[event_index].type == DM1_EVENT_NONE) {
            result = DM1_V1_ATARI_SAVE_ERR_COUNTS;
            goto cleanup;
        }
        for (earlier = 0u; earlier < index; ++earlier) {
            if (candidate.timeline[earlier] == event_index) {
                result = DM1_V1_ATARI_SAVE_ERR_COUNTS;
                goto cleanup;
            }
        }
        candidate.timeline[index] = event_index;
        referenced[event_index] = 1u;
        if (index != 0u) {
            const unsigned int parent = (index - 1u) / 2u;
            const uint16_t parent_event = candidate.timeline[parent];
            if (!atari_event_is_before(
                    &candidate.events[parent_event], parent_event,
                    &candidate.events[event_index], event_index)) {
                result = DM1_V1_ATARI_SAVE_ERR_COUNTS;
                goto cleanup;
            }
        }
    }
    if (receipt.first_unused_event_index < receipt.event_capacity &&
        candidate.events[receipt.first_unused_event_index].type !=
            DM1_EVENT_NONE) {
        result = DM1_V1_ATARI_SAVE_ERR_COUNTS;
        goto cleanup;
    }
    /* F0435's C3/C4 pair represents the complete live event set. Like
     * ReDMCSB's rebuild of the timeline from every non-NONE EVENT row, reject
     * an active row that the persisted C4 heap would otherwise drop. */
    for (index = 0u; index < receipt.event_capacity; ++index) {
        if (candidate.events[index].type != DM1_EVENT_NONE &&
            !referenced[index]) {
            result = DM1_V1_ATARI_SAVE_ERR_COUNTS;
            goto cleanup;
        }
    }
    *out_queue = candidate;
    result = DM1_V1_ATARI_SAVE_OK;

cleanup:
    free(events);
    free(heap);
    return result;
}

static int atari_group_on_square(const struct GameWorld_Compat *world,
                                 int map_index, int map_x, int map_y,
                                 int *out_group_index)
{
    uint16_t thing;
    int group_index = -1;
    int matches = 0;
    int safety = 0;
    if (out_group_index) *out_group_index = -1;
    if (!world || !world->dungeon || !world->things ||
        !world->things->groups || map_index < 0 ||
        map_index >= (int)world->dungeon->header.mapCount || map_x < 0 ||
        map_y < 0 || map_x >= world->dungeon->maps[map_index].width ||
        map_y >= world->dungeon->maps[map_index].height) return 0;
    thing = F0511_DUNGEON_GetSquareFirstThing_Compat(
        world->dungeon, world->things, map_index, map_x, map_y);
    while (thing != THING_NONE && thing != THING_ENDOFLIST && safety++ < 64) {
        const int index = (int)THING_GET_INDEX(thing);
        if (THING_GET_TYPE(thing) == THING_TYPE_GROUP && index >= 0 &&
            index < world->things->groupCount) {
            group_index = index;
            ++matches;
        }
        thing = F0512_DUNGEON_GetThingNext_Compat(world->things, thing);
    }
    if (matches != 1) return 0;
    if (out_group_index) *out_group_index = group_index;
    return 1;
}

/* GROUP.C F0209:1911-1914: a group on another level is not active, and one
 * that died or left after the event was made is no error: the event finds
 * nobody and is dropped when it is due. The host event still has to name a
 * group, so name the first one. */
static int atari_event_group(const struct GameWorld_Compat *world,
                             int map_index, const struct DM1_Event_V1 *source,
                             int *out_group_index)
{
    if (!world || !world->things || !world->things->groups ||
        world->things->groupCount < 1) return 0;
    if (!atari_group_on_square(world, map_index, source->b_mapX,
                               source->b_mapY, out_group_index))
        *out_group_index = 0;
    return 1;
}

int dm1_v1_original_save_68000_event_to_timeline(
    const struct DM1_Event_V1 *source, int source_event_index,
    struct GameWorld_Compat *world, struct TimelineEvent_Compat *event)
{
    int map_index;
    if (!source || !world || !event) return 0;
    map_index = (int)((source->map_time >> 24u) & 0xffu);
    memset(event, 0, sizeof(*event));
    event->fireAtTick = source->map_time & UINT32_C(0x00ffffff);
    if (source->type == DM1_EVENT_WATCHDOG) {
        /* TIMELINE.C F0256 C53 consumes only Map_Time and Type. */
        if (map_index != 0) return 0;
        event->kind = TIMELINE_EVENT_WATCHDOG;
        event->aux0 = DM1_EVENT_WATCHDOG;
        event->aux2 = DM1_EVENT_WATCHDOG;
        return 1;
    }
    if (source->type == DM1_EVENT_CPSE) {
        /* NEWMAP.C schedules C22 with Map_Time only when the party changes
         * level. Nothing in the game acts on it. */
        event->kind = TIMELINE_EVENT_CPSE_CHECK;
        event->mapIndex = map_index;
        event->aux0 = DM1_EVENT_CPSE;
        event->aux2 = DM1_EVENT_CPSE;
        return 1;
    }
    if (source->type == DM1_EVENT_ENABLE_CHAMPION_ACTION) {
        /* ReDMCSB CHAMPION.C F0330 / MENU.C F0407 stores the champion in
         * Priority and the slot ordinal in B.MapX. */
        if (source->priority >= CHAMPION_MAX_PARTY ||
            (source->b_mapX != 0u && source->b_mapX != 2u)) return 0;
        event->kind = TIMELINE_EVENT_ENABLE_CHAMPION_ACTION;
        event->mapIndex = map_index;
        event->aux0 = DM1_EVENT_ENABLE_CHAMPION_ACTION;
        event->aux1 = source->b_mapX;
        event->aux2 = DM1_EVENT_ENABLE_CHAMPION_ACTION;
        event->mapX = source->b_mapY;
        event->mapY = source->c_cell;
        event->cell = source->c_effect;
        event->aux4 = source->priority;
        return 1;
    }
    if (source->type == DM1_EVENT_HIDE_DAMAGE_RECEIVED) {
        /* TIMELINE.C F0254 consumes C12 Map_Time and Priority only. */
        if (source->priority >= CHAMPION_MAX_PARTY) return 0;
        event->kind = TIMELINE_EVENT_STATUS_TIMEOUT;
        event->mapIndex = map_index;
        event->aux0 = DM1_EVENT_HIDE_DAMAGE_RECEIVED;
        event->aux2 = DM1_EVENT_HIDE_DAMAGE_RECEIVED;
        event->aux4 = source->priority;
        return 1;
    }
    if (source->type == DM1_EVENT_INVISIBILITY ||
        source->type == DM1_EVENT_THIEVES_EYE ||
        source->type == DM1_EVENT_FOOTPRINTS) {
        /* ReDMCSB TIMELINE.C C71/C73/C79 consumes only the party counter.
         * MENU.C creates these records with zero Priority; B/C are unused. */
        if (source->priority != 0u) return 0;
        event->kind = TIMELINE_EVENT_STATUS_TIMEOUT;
        event->mapIndex = map_index;
        event->aux0 = source->type;
        event->aux2 = source->type;
        return 1;
    }
    if (source->type == DM1_EVENT_CHAMPION_SHIELD ||
        source->type == DM1_EVENT_PARTY_SHIELD ||
        source->type == DM1_EVENT_SPELLSHIELD ||
        source->type == DM1_EVENT_FIRESHIELD) {
        const int defense = (int)(int16_t)(((uint16_t)source->b_mapX << 8u) |
                                          source->b_mapY);
        const int owner = source->priority;
        /* ReDMCSB TIMELINE.C C72/C74/C77/C78 subtract signed B.Defense.
         * C72 owns a champion Priority; party shields use Priority zero. */
        if (source->type == DM1_EVENT_CHAMPION_SHIELD) {
            if (owner >= CHAMPION_MAX_PARTY ||
                owner >= world->party.championCount ||
                !world->party.champions[owner].present) return 0;
        } else if (owner != 0 || defense <= 0) return 0;
        event->kind = TIMELINE_EVENT_STATUS_TIMEOUT;
        event->mapIndex = map_index;
        event->aux0 = source->type;
        event->aux1 = defense;
        event->aux2 = source->type;
        event->aux4 = owner;
        return 1;
    }
    if (source->type == DM1_EVENT_DOOR_ANIMATION ||
        source->type == DM1_EVENT_DOOR_DESTRUCTION) {
        const struct DungeonMapTiles_Compat *tiles;
        size_t square_index;
        if (!world->dungeon || !world->dungeon->maps ||
            !world->dungeon->tiles || !world->dungeon->tilesLoaded ||
            map_index >= world->dungeon->header.mapCount ||
            source->b_mapX >= world->dungeon->maps[map_index].width ||
            source->b_mapY >= world->dungeon->maps[map_index].height ||
            (source->type == DM1_EVENT_DOOR_ANIMATION && source->c_effect > 1u) ||
            (source->type == DM1_EVENT_DOOR_DESTRUCTION && source->priority != 0u)) return 0;
        tiles = &world->dungeon->tiles[map_index];
        square_index = (size_t)source->b_mapX *
            world->dungeon->maps[map_index].height + source->b_mapY;
        if (!tiles->squareData ||
            (tiles->squareCount > 0 && square_index >= (size_t)tiles->squareCount) ||
            (tiles->squareData[square_index] >> 5) != DUNGEON_ELEMENT_DOOR) return 0;
        /* ReDMCSB TIMELINE.C F0241/F0243 consumes B.Location; C01 also
         * owns C.A.Effect (SET/CLEAR), while C02 owns no C union arm. */
        event->kind = source->type == DM1_EVENT_DOOR_ANIMATION
            ? TIMELINE_EVENT_DOOR_ANIMATE : TIMELINE_EVENT_DOOR_DESTRUCTION;
        event->mapIndex = map_index;
        event->mapX = source->b_mapX;
        event->mapY = source->b_mapY;
        event->aux0 = source->type;
        event->aux1 = source->type == DM1_EVENT_DOOR_ANIMATION ? source->c_effect : 0;
        event->aux2 = source->type;
        event->aux4 = source->priority;
        return 1;
    }
    if (source->type >= DM1_EVENT_CORRIDOR && source->type <= DM1_EVENT_DOOR) {
        if (source->c_effect > DM1_EFFECT_TOGGLE ||
            (source->type == DM1_EVENT_WALL && source->c_cell > 3u)) return 0;
        if (source->type == DM1_EVENT_FAKEWALL) {
            const struct DungeonMapTiles_Compat *tiles;
            size_t square_index;
            if (!world->dungeon || !world->dungeon->maps ||
                !world->dungeon->tiles || !world->dungeon->tilesLoaded ||
                map_index >= world->dungeon->header.mapCount ||
                source->b_mapX >= world->dungeon->maps[map_index].width ||
                source->b_mapY >= world->dungeon->maps[map_index].height) return 0;
            tiles = &world->dungeon->tiles[map_index];
            square_index = (size_t)source->b_mapX *
                world->dungeon->maps[map_index].height + source->b_mapY;
            if (!tiles->squareData ||
                (tiles->squareCount > 0 && square_index >= (size_t)tiles->squareCount) ||
                (tiles->squareData[square_index] >> 5) != DUNGEON_ELEMENT_FAKEWALL) return 0;
        }
        /* ReDMCSB TIMELINE.C dispatch owns C05/C06/C08-C10 square checks.
         * Preserve their Cell/Effect union; C07 ignores Cell entirely. */
        event->kind = TIMELINE_EVENT_SQUARE_STATE;
        event->mapIndex = map_index;
        event->mapX = source->b_mapX;
        event->mapY = source->b_mapY;
        event->cell = source->type == DM1_EVENT_FAKEWALL ? 0 : source->c_cell;
        event->aux0 = source->type;
        event->aux1 = source->c_effect;
        event->aux2 = source->type;
        event->aux4 = source->priority;
        return 1;
    }
    if (source->type == DM1_EVENT_PLAY_SOUND) {
        const int native_index = (int)(int16_t)(((uint16_t)source->c_cell << 8u) |
                                               source->c_effect);
        int priority = -1;
        const int semantic = DM1_AtariSoundReceipt(native_index, &priority);
        if (semantic < 0 || source->priority != priority) return 0;
        event->kind = TIMELINE_EVENT_PLAY_SOUND;
        event->mapIndex = map_index;
        event->mapX = source->b_mapX;
        event->mapY = source->b_mapY;
        event->aux0 = semantic;
        event->aux1 = native_index;
        event->aux2 = DM1_EVENT_PLAY_SOUND;
        event->aux3 = DM1_ATARI_C20_RECEIPT;
        event->aux4 = priority;
        return 1;
    }
    if (source->type == DM1_EVENT_ENABLE_GROUP_GENERATOR) {
        uint16_t thing;
        int safety = 0;
        int sensor_index = -1;
        if (source->priority != 0u || !world->dungeon || !world->things ||
            !world->things->loaded || !world->things->sensors ||
            map_index >= world->dungeon->header.mapCount ||
            source->b_mapX >= world->dungeon->maps[map_index].width ||
            source->b_mapY >= world->dungeon->maps[map_index].height) return 0;
        /* ReDMCSB TIMELINE.C F0246 uses B.Location only, not a C.Thing:
         * the first disabled sensor in this square's chain owns C65. */
        thing = F0511_DUNGEON_GetSquareFirstThing_Compat(world->dungeon,
            world->things, map_index, source->b_mapX, source->b_mapY);
        while (thing != THING_NONE && thing != THING_ENDOFLIST && safety++ < 64) {
            const int index = THING_GET_INDEX(thing);
            if (THING_GET_TYPE(thing) == THING_TYPE_SENSOR &&
                index < world->things->sensorCount &&
                world->things->sensors[index].sensorType == RUNTIME_SENSOR_TYPE_DISABLED) {
                sensor_index = index;
                break;
            }
            thing = F0512_DUNGEON_GetThingNext_Compat(world->things, thing);
        }
        if (sensor_index < 0) return 0;
        event->kind = TIMELINE_EVENT_GROUP_GENERATOR;
        event->mapIndex = map_index;
        event->mapX = source->b_mapX;
        event->mapY = source->b_mapY;
        event->aux0 = GENERATOR_EVENT_AUX0_REENABLE;
        event->aux1 = sensor_index;
        event->aux2 = DM1_EVENT_ENABLE_GROUP_GENERATOR;
        return 1;
    }
    if (source->type == DM1_EVENT_MOVE_GROUP_SILENT ||
        source->type == DM1_EVENT_MOVE_GROUP_AUDIBLE) {
        const uint16_t slot = (uint16_t)(((uint16_t)source->c_cell << 8u) | source->c_effect);
        const int group = THING_GET_INDEX(slot);
        int map;
        if (source->priority != 0u || !world->dungeon || !world->things ||
            !world->things->groups || !world->things->rawThingData[THING_TYPE_GROUP] ||
            THING_GET_TYPE(slot) != THING_TYPE_GROUP || group >= world->things->groupCount ||
            map_index >= world->dungeon->header.mapCount ||
            source->b_mapX >= world->dungeon->maps[map_index].width ||
            source->b_mapY >= world->dungeon->maps[map_index].height ||
            world->things->groups[group].next != THING_ENDOFLIST ||
            ((uint16_t)world->things->rawThingData[THING_TYPE_GROUP][(size_t)group * 16u] |
             ((uint16_t)world->things->rawThingData[THING_TYPE_GROUP][(size_t)group * 16u + 1u] << 8u)) != THING_ENDOFLIST)
            return 0;
        /* MOVESENS.C F0265 defers an already detached C04. Never admit a
         * still-linked group: F0252 would otherwise insert a duplicate.
         * DUNGEON.C F0164:1920 terminates Next after unlink. The loaded raw
         * record is canonical little-endian even for an Atari source tail. */
        for (map = 0; map < world->dungeon->header.mapCount; ++map) {
            int x, y;
            for (x = 0; x < world->dungeon->maps[map].width; ++x)
                for (y = 0; y < world->dungeon->maps[map].height; ++y) {
                    uint16_t thing = F0511_DUNGEON_GetSquareFirstThing_Compat(world->dungeon, world->things, map, x, y);
                    int safety = 0;
                    while (thing != THING_NONE && thing != THING_ENDOFLIST && safety++ < 64) {
                        if (THING_GET_TYPE(thing) == THING_TYPE_GROUP && THING_GET_INDEX(thing) == group) return 0;
                        thing = F0512_DUNGEON_GetThingNext_Compat(world->things, thing);
                    }
                    if (safety >= 64) return 0;
                }
        }
        event->kind = source->type == DM1_EVENT_MOVE_GROUP_SILENT ? TIMELINE_EVENT_MOVE_GROUP_SILENT : TIMELINE_EVENT_MOVE_GROUP_AUDIBLE;
        event->mapIndex = map_index;
        event->mapX = source->b_mapX;
        event->mapY = source->b_mapY;
        event->aux0 = group;
        event->aux1 = slot;
        event->aux2 = source->type;
        return 1;
    }
    if (source->type == DM1_EVENT_MOVE_PROJECTILE_IGNORE_IMPACTS ||
        source->type == DM1_EVENT_MOVE_PROJECTILE) {
        struct DM1_Event_V1 canonical = *source;
        /* DEFS.H EVENT B.Slot and C.Projectile are BE words. MEDIA016's
         * MapX:5/MapY:5/Direction:2/StepEnergy:4 bit positions are retained.
         * ReDMCSB PROJEXPL.C F0212:43-92 writes Type at82/84, StepEnergy90
         * and the reciprocal C14.EventIndex at92. */
        {
            const uint16_t slot = (uint16_t)(((uint16_t)source->b_mapX << 8u) | source->b_mapY);
            const uint16_t motion = (uint16_t)(((uint16_t)source->c_cell << 8u) | source->c_effect);
            const int index = THING_GET_INDEX(slot);
            const int x = motion & 31u, y = (motion >> 5u) & 31u;
            uint16_t thing, associated;
            int matches = 0, safety = 0;
            if (!world->dungeon || !world->things || !world->things->projectiles ||
                THING_GET_TYPE(slot) != THING_TYPE_PROJECTILE || index >= world->things->projectileCount ||
                map_index >= world->dungeon->header.mapCount || x >= world->dungeon->maps[map_index].width ||
                y >= world->dungeon->maps[map_index].height) return 0;
            associated = world->things->projectiles[index].slot;
            if (associated >= 0xff80u) {
                const int subtype = associated & 0x7fu;
                switch (subtype) {
                    case 0: case 1: case 2: case 3: case 4: case 6: case 7:
                    case 40: case 50: case 100: case 101: break;
                    default: return 0;
                }
            } else {
                const int type = THING_GET_TYPE(associated);
                if (type < THING_TYPE_WEAPON || type > THING_TYPE_JUNK ||
                    THING_GET_INDEX(associated) >= world->things->thingCounts[type]) return 0;
            }
            thing = F0511_DUNGEON_GetSquareFirstThing_Compat(world->dungeon, world->things, map_index, x, y);
            while (thing != THING_NONE && thing != THING_ENDOFLIST && safety++ < 64) {
                if (thing == slot) matches++;
                thing = F0512_DUNGEON_GetThingNext_Compat(world->things, thing);
            }
            if (matches != 1 || safety >= 64) return 0;
        }
        canonical.b_mapX = source->b_mapY;
        canonical.b_mapY = source->b_mapX;
        canonical.c_cell = source->c_effect;
        canonical.c_effect = source->c_cell;
        return dm1_v1_original_save_materialize_canonical_projectile_event(
            &canonical, source_event_index, world, event) == DM1_ORIGINAL_SAVE_PC34_HANDOFF_OK;
    }
    if (source->type == DM1_EVENT_EXPLOSION) {
        struct DM1_Event_V1 canonical = *source;
        /* PROJEXPL.C F0213 creates C25 with Priority zero; F0220 retains
         * that event for continuation. C.Slot is an Atari BE Thing. */
        if (source->priority != 0u) return 0;
        canonical.c_cell = source->c_effect;
        canonical.c_effect = source->c_cell;
        return dm1_v1_original_save_materialize_canonical_explosion_event(
            &canonical, world, event) == DM1_ORIGINAL_SAVE_PC34_HANDOFF_OK;
    }
    if (source->type == DM1_EVENT_REMOVE_FLUXCAGE) {
        struct DM1_Event_V1 canonical = *source;
        canonical.c_cell = source->c_effect;
        canonical.c_effect = source->c_cell;
        return dm1_v1_original_save_materialize_canonical_remove_fluxcage_event(
            &canonical, world, event) == DM1_ORIGINAL_SAVE_PC34_HANDOFF_OK;
    }
    if (source->type == DM1_EVENT_VI_ALTAR_REBIRTH) {
        DM1OriginalSavePC34ViAltarRebirthEventPlan plan;
        /* ReDMCSB CLIKVIEW.C F0374:179-186 and TIMELINE.C F0255:1665-1699:
         * Priority owns the champion; B.Location and C.Cell/Effect are bytes,
         * so the Atari event needs no word normalization for this union. */
        if (!dm1_v1_original_save_pc34_handoff_vi_altar_rebirth_event_plan(
                source, source_event_index, &plan) ||
            plan.champion_index >= world->party.championCount ||
            !world->party.champions[plan.champion_index].present ||
            !world->dungeon || map_index >= world->dungeon->header.mapCount ||
            plan.map_x >= world->dungeon->maps[map_index].width ||
            plan.map_y >= world->dungeon->maps[map_index].height) return 0;
        event->kind = TIMELINE_EVENT_VI_ALTAR_REBIRTH;
        event->mapIndex = map_index;
        event->mapX = plan.map_x;
        event->mapY = plan.map_y;
        event->cell = plan.cell;
        event->aux0 = DM1_EVENT_VI_ALTAR_REBIRTH;
        event->aux1 = plan.step;
        event->aux4 = plan.champion_index;
        return 1;
    }
    if (source->type == DM1_EVENT_LIGHT) {
        const int power = (int)(int16_t)(((uint16_t)source->b_mapX << 8u) |
                                        source->b_mapY);
        /* ReDMCSB TIMELINE.C F0257 consumes signed B.LightPower; G0039
         * admits magnitudes 1..15 and continuation Priority is zero. */
        if (source->priority != 0u || power == 0 || power < -15 || power > 15)
            return 0;
        event->kind = TIMELINE_EVENT_MAGIC_LIGHT_DECAY;
        event->mapIndex = map_index;
        event->mapX = (uint8_t)power;
        event->mapY = (uint8_t)((uint16_t)power >> 8u);
        event->aux0 = power;
        event->aux1 = DM1_EVENT_LIGHT;
        return 1;
    }
    if (source->type == DM1_EVENT_POISON_CHAMPION) {
        const int champion_index = source->priority;
        const int attack = ((int)source->b_mapX << 8) | (int)source->b_mapY;
        /* ReDMCSB CHAMPION.C F0322 stores the champion in Priority and
         * unsigned B.Attack in the big-endian C3 bytes 6-7. C is unused. */
        if (champion_index >= world->party.championCount ||
            champion_index >= CHAMPION_MAX_PARTY ||
            !world->party.champions[champion_index].present || attack <= 0) {
            return 0;
        }
        event->kind = TIMELINE_EVENT_STATUS_TIMEOUT;
        event->mapIndex = map_index;
        event->aux0 = DM1_EVENT_POISON_CHAMPION;
        event->aux1 = attack;
        event->aux2 = DM1_EVENT_POISON_CHAMPION;
        event->aux4 = champion_index;
        return 1;
    }
    if (source->type >= DM1_EVENT_GROUP_REACTION_DANGER_ON_SQUARE &&
        source->type <= DM1_EVENT_GROUP_REACTION_PARTY_IS_ADJACENT) {
        int group_index;
        /* ReDMCSB GROUP.C F0209 C29-C31 locates its source group from
         * B.Location. C is not part of these event union arms, so use the
         * authenticated C04 and ACTIVE_GROUP owners as the M10 identities. */
        if (!atari_event_group(world, map_index, source, &group_index)) return 0;
        event->kind = TIMELINE_EVENT_CREATURE_REACTION;
        event->mapIndex = map_index;
        event->mapX = source->b_mapX;
        event->mapY = source->b_mapY;
        event->aux0 = group_index;
        event->aux1 = world->things->groups[group_index].creatureType;
        event->aux2 = source->type;
        event->aux4 = (int)source->priority |
                      TIMELINE_AUX4_SOURCE_PRIORITY_VALID;
        return 1;
    }
    if (source->type >= DM1_EVENT_UPDATE_ASPECT_GROUP &&
        source->type <= DM1_EVENT_UPDATE_BEHAVIOR_CREATURE_3) {
        int group_index;
        if (!atari_event_group(world, map_index, source, &group_index)) return 0;
        event->kind = TIMELINE_EVENT_CREATURE_REACTION;
        event->mapIndex = map_index;
        event->mapX = source->b_mapX;
        event->mapY = source->b_mapY;
        event->aux0 = group_index;
        event->aux1 = world->things->groups[group_index].creatureType;
        event->aux2 = source->type;
        /* Atari EVENT.C is big-endian, and C.Ticks is the first byte of C. */
        event->aux3 = source->c_cell;
        event->aux4 = (int)source->priority | 0x100 |
                      TIMELINE_AUX4_SOURCE_PRIORITY_VALID;
        return 1;
    }
    return 0;
}

static int atari_validate_champion_event_references(
    const Dm1V1AtariSavePartyReceipt *party,
    const struct DM1_EventQueue_V1 *queue)
{
    uint8_t poison_event_counts[CHAMPION_MAX_PARTY] = {0u};
    unsigned int champion;
    int heap_index;
    if (!party || !queue) return 0;
    for (champion = 0u; champion < CHAMPION_MAX_PARTY; ++champion) {
        const Dm1V1AtariSaveChampionReceipt *source =
            &party->champions[champion];
        const int16_t references[2] = {
            source->enable_action_event_index,
            source->hide_damage_event_index
        };
        const uint8_t expected_types[2] = {
            DM1_EVENT_ENABLE_CHAMPION_ACTION,
            DM1_EVENT_HIDE_DAMAGE_RECEIVED
        };
        unsigned int reference;
        for (reference = 0u; reference < 2u; ++reference) {
            const int16_t event_index = references[reference];
            if (event_index == -1) continue;
            if (event_index < 0 || event_index >= queue->maxEvents ||
                queue->events[event_index].type != expected_types[reference] ||
                queue->events[event_index].priority != champion) {
                return 0;
            }
            {
                int heap_index;
                int found = 0;
                for (heap_index = 0; heap_index < queue->eventCount;
                     ++heap_index) {
                    if (queue->timeline[heap_index] ==
                        (uint16_t)event_index) {
                        found = 1;
                        break;
                    }
                }
                if (!found) return 0;
            }
        }
    }
    for (heap_index = 0; heap_index < queue->eventCount; ++heap_index) {
        const uint16_t event_index = queue->timeline[heap_index];
        const struct DM1_Event_V1 *event;
        int owner;
        int attack;
        if (event_index >= queue->maxEvents) return 0;
        event = &queue->events[event_index];
        if (event->type != DM1_EVENT_POISON_CHAMPION) continue;
        owner = event->priority;
        attack = ((int)event->b_mapX << 8) | (int)event->b_mapY;
        if (owner >= CHAMPION_MAX_PARTY || attack <= 0 ||
            !party->champions[owner].name[0] ||
            poison_event_counts[owner] == UINT8_MAX) return 0;
        ++poison_event_counts[owner];
    }
    for (champion = 0u; champion < CHAMPION_MAX_PARTY; ++champion) {
        if (poison_event_counts[champion] !=
            party->champions[champion].poison_event_count) return 0;
    }
    return 1;
}

int dm1_v1_original_save_atari_f0435_materialize_session_bytes(
    const uint8_t *bytes, size_t size,
    struct GameWorld_Compat *out_world,
    struct DM1_EventQueue_V1 *out_queue,
    Dm1V1AtariSaveF0435Receipt *out_receipt)
{
    struct GameWorld_Compat candidate_world;
    struct DM1_EventQueue_V1 candidate_queue;
    Dm1V1AtariSavePartyReceipt source_party;
    Dm1V1AtariSaveF0435Receipt receipt;
    int result;
    int index;
    if (!bytes || !out_world || !out_queue) {
        return DM1_V1_ATARI_SAVE_ERR_ARGUMENT;
    }
    memset(&candidate_world, 0, sizeof(candidate_world));
    memset(&candidate_queue, 0, sizeof(candidate_queue));
    memset(&source_party, 0, sizeof(source_party));
    memset(&receipt, 0, sizeof(receipt));
    result = dm1_v1_original_save_atari_f0435_materialize_dungeon_bytes(
        bytes, size, &candidate_world, &receipt);
    if (result != DM1_V1_ATARI_SAVE_OK) goto fail;
    result = dm1_v1_original_save_atari_f0435_party_receipt_bytes(
        bytes, size, &source_party, NULL);
    if (result != DM1_V1_ATARI_SAVE_OK) goto fail;
    result = dm1_v1_original_save_atari_f0435_materialize_party_bytes(
        bytes, size, &candidate_world, NULL);
    if (result != DM1_V1_ATARI_SAVE_OK) goto fail;
    result = dm1_v1_original_save_atari_f0435_materialize_active_groups_bytes(
        bytes, size, &candidate_world, NULL);
    if (result != DM1_V1_ATARI_SAVE_OK) goto fail;
    result = dm1_v1_original_save_atari_f0435_materialize_event_queue_bytes(
        bytes, size, &candidate_queue, NULL);
    if (result != DM1_V1_ATARI_SAVE_OK) goto fail;
    if (!atari_validate_champion_event_references(&source_party,
                                                  &candidate_queue) ||
        !F0720_TIMELINE_Init_Compat(&candidate_world.timeline,
                                    candidate_world.gameTick)) {
        result = DM1_V1_ATARI_SAVE_ERR_COUNTS;
        goto fail;
    }
    for (index = 0; index < candidate_queue.eventCount; ++index) {
        const uint16_t event_index = candidate_queue.timeline[index];
        struct TimelineEvent_Compat event;
        if (event_index >= candidate_queue.maxEvents ||
            !dm1_v1_original_save_68000_event_to_timeline(
                &candidate_queue.events[event_index], event_index, &candidate_world,
                &event) ||
            !F0721_TIMELINE_Schedule_Compat(&candidate_world.timeline,
                                            &event)) {
            result = DM1_V1_ATARI_SAVE_ERR_COUNTS;
            goto fail;
        }
    }
    if (candidate_world.timeline.count != candidate_queue.eventCount ||
        candidate_world.timeline.nowTick != candidate_world.gameTick ||
        candidate_queue.gameTick != candidate_world.gameTick) {
        result = DM1_V1_ATARI_SAVE_ERR_COUNTS;
        goto fail;
    }
    candidate_world.dm1RebirthBonesPolicy = DM1_REBIRTH_BONES_PRESERVE_ORPHAN;
    *out_world = candidate_world;
    *out_queue = candidate_queue;
    if (out_receipt) *out_receipt = receipt;
    return DM1_V1_ATARI_SAVE_OK;

fail:
    F0883_WORLD_Free_Compat(&candidate_world);
    if (out_receipt) *out_receipt = receipt;
    return result;
}

int dm1_v1_original_save_atari_f0435_materialize_active_groups_bytes(
    const uint8_t *bytes, size_t size,
    struct GameWorld_Compat *in_out_world,
    Dm1V1AtariSaveF0435Receipt *out_receipt)
{
    Dm1V1AtariSaveF0435Receipt receipt;
    DM1_V1_SourceActiveGroupPc34Compat rows[DM1_PC34_ACTIVE_GROUP_CAPACITY];
    DM1_V1_GroupStateBundleReceiptPc34Compat bundle_receipt;
    uint8_t *source = NULL;
    size_t source_size = 0u;
    unsigned int index;
    unsigned int live_count = 0u;
    int result;

    if (!bytes || !in_out_world || !in_out_world->dungeon ||
        !in_out_world->things || !in_out_world->things->loaded) {
        return DM1_V1_ATARI_SAVE_ERR_ARGUMENT;
    }
    memset(&receipt, 0, sizeof(receipt));
    result = dm1_v1_original_save_atari_f0435_receipt_bytes(
        bytes, size, &receipt);
    if (out_receipt) *out_receipt = receipt;
    if (result != DM1_V1_ATARI_SAVE_OK) return result;
    if (receipt.maximum_active_group_count > DM1_PC34_ACTIVE_GROUP_CAPACITY ||
        receipt.current_active_group_count > receipt.maximum_active_group_count) {
        return DM1_V1_ATARI_SAVE_ERR_COUNTS;
    }
    if (receipt.maximum_active_group_count == 0u) {
        return dm1_v1_group_state_initialize_f0196_pc34(
            in_out_world, &bundle_receipt)
            ? DM1_V1_ATARI_SAVE_OK : DM1_V1_ATARI_SAVE_ERR_PART;
    }
    result = atari_f0435_plain_part(bytes, size, &receipt, 1u,
                                    &source, &source_size);
    if (result != DM1_V1_ATARI_SAVE_OK) return result;
    if (source_size != (size_t)receipt.maximum_active_group_count *
                       DM1_V1_ATARI_SAVE_ACTIVE_GROUP_BYTES) {
        free(source);
        return DM1_V1_ATARI_SAVE_ERR_PART;
    }
    memset(rows, 0, sizeof(rows));
    /* F0184 leaves removed source slots at -1. Scan all C1 rows and compact
     * only live groups, rejecting checksum-valid inconsistent C0/C1 counts. */
    for (index = 0u; index < receipt.maximum_active_group_count; ++index) {
        const uint8_t *row = source +
            (size_t)index * DM1_V1_ATARI_SAVE_ACTIVE_GROUP_BYTES;
        const int group_thing = read_be_i16(row);
        if (group_thing == -1) continue;
        if (group_thing < 0 || live_count >= receipt.current_active_group_count) {
            free(source);
            return DM1_V1_ATARI_SAVE_ERR_COUNTS;
        }
        rows[live_count].groupThing = group_thing;
        rows[live_count].directions = row[2u];
        rows[live_count].cells = row[3u];
        rows[live_count].lastMoveTime = row[4u];
        rows[live_count].delayFleeingFromTarget = row[5u];
        rows[live_count].targetMapX = row[6u];
        rows[live_count].targetMapY = row[7u];
        rows[live_count].priorMapX = row[8u];
        rows[live_count].priorMapY = row[9u];
        rows[live_count].homeMapX = row[10u];
        rows[live_count].homeMapY = row[11u];
        memcpy(rows[live_count].aspect, row + 12u,
               sizeof(rows[live_count].aspect));
        ++live_count;
    }
    free(source);
    if (live_count != receipt.current_active_group_count ||
        !dm1_v1_group_state_apply_save_handoff_pc34(
            in_out_world, rows, (int)receipt.current_active_group_count,
            (int)receipt.maximum_active_group_count, &bundle_receipt)) {
        return DM1_V1_ATARI_SAVE_ERR_COUNTS;
    }
    for (index = 0u; index < live_count; ++index) {
        const unsigned int thing = (unsigned int)(uint16_t)rows[index].groupThing;
        const unsigned int type = (thing >> 10u) & 0x0fu;
        const unsigned int group_index = type == THING_TYPE_GROUP
            ? thing & 0x03ffu : thing;
        if (group_index >= (unsigned int)in_out_world->things->groupCount) {
            return DM1_V1_ATARI_SAVE_ERR_COUNTS;
        }
        in_out_world->things->groups[group_index].cells = (uint8_t)index;
        if (in_out_world->things->rawThingData[THING_TYPE_GROUP]) {
            in_out_world->things->rawThingData[THING_TYPE_GROUP]
                [(size_t)group_index * 16u + 5u] = (uint8_t)index;
        }
    }
    return DM1_V1_ATARI_SAVE_OK;
}
