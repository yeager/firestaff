#include "dm1_v1_original_save_atari_handoff.h"
#include "memory_dungeon_dat_pc34_compat.h"
#include "memory_tick_orchestrator_pc34_compat.h"
#include "dm1_v1_group_state_bundle_pc34_compat.h"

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

    /* Atari v1.0 precedes F0422's appended dungeon checksum. The complete
     * source stream must end exactly at the last raw-map byte. */
    if (expected_size != tail_size) return 0;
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
     * dungeon tail without the later F0422 checksum trailer. Its boundary
     * was authenticated above before the shared body decoder is called. */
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
        }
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
