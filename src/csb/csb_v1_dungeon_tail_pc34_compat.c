#include "csb_v1_dungeon_tail_pc34_compat.h"
#include "redmcsb_f7059_dungeon_part_checksum_pc34_compat.h"

#include <stdlib.h>
#include <string.h>

static void swap_word(uint8_t *bytes, int offset)
{
    uint8_t tmp = bytes[offset];
    bytes[offset] = bytes[offset + 1];
    bytes[offset + 1] = tmp;
}

int csb_v1_dungeon_encode_le_tail_pc34_compat(
    const CSB_V1_DungeonData *dungeon, uint8_t *output, size_t output_size)
{
    CSB_V1_DungeonData decoded;
    uint16_t checksum = 0u;
    size_t size, offset;

    if (!dungeon || !dungeon->raw_data || !output || dungeon->square_bytes != 1 ||
        dungeon->raw_size < 2) return 0;
    size = (size_t)dungeon->raw_size;
    if (output_size != size + 2u) return 0;

    /* F0433 writes the live header, maps, column counts, first-Thing links,
     * text, Thing records and raw map bytes in order. The loader owns one
     * contiguous normalized little-endian buffer containing those sections.
     * Re-admit it before exposing any output. */
    memset(&decoded, 0, sizeof(decoded));
    if (csb_v1_dungeon_load_source_bytes(&decoded, dungeon->raw_data,
                                         dungeon->raw_size) != 0) return 0;
    csb_v1_dungeon_free(&decoded);
    for (offset = 0u; offset < size;) {
        const uint16_t count = (uint16_t)((size - offset) > UINT16_MAX
            ? UINT16_MAX : size - offset);
        redmcsb_f7060_write_dungeon_part_with_checksum_pc34(
            dungeon->raw_data + offset, count, &checksum);
        offset += count;
    }
    memmove(output, dungeon->raw_data, size);
    output[size] = (uint8_t)checksum;
    output[size + 1u] = (uint8_t)(checksum >> 8);
    return 1;
}

int csb_v1_dungeon_encode_be_tail_pc34_compat(
    const CSB_V1_DungeonData *dungeon, uint8_t *output, size_t output_size)
{
    CSB_V1_DungeonData parsed;
    uint8_t *encoded, *probe;
    uint16_t checksum = 0u;
    size_t size, index;
    int type, word, map, ok = 0;

    if (!dungeon || !dungeon->raw_data || !output || dungeon->square_bytes != 1 ||
        dungeon->raw_size < 2) return 0;
    size = (size_t)dungeon->raw_size;
    if (output_size != size + 2u) return 0;
    memset(&parsed, 0, sizeof(parsed));
    if (csb_v1_dungeon_load_source_bytes(&parsed, dungeon->raw_data,
                                         dungeon->raw_size) != 0) return 0;
    encoded = (uint8_t *)malloc(size + 2u);
    probe = (uint8_t *)malloc(size);
    if (!encoded || !probe) goto done;
    memcpy(encoded, dungeon->raw_data, size);

    /* Reverse the source loader's word normalization. Header byte fields,
     * MAP offsets, raw squares and metadata remain in their native byte order.
     * DEFS.H DUNGEON_HEADER and MAP; DUNGEON.C F0237/F0433. */
    swap_word(encoded, 0);
    swap_word(encoded, 2);
    for (word = 6; word < 44; word += 2) swap_word(encoded, word);
    for (map = 0; map < parsed.level_count; ++map) {
        int base = 44 + map * 16;
        swap_word(encoded, base);
        for (word = 8; word < 16; word += 2) swap_word(encoded, base + word);
    }
    for (word = 44 + parsed.level_count * 16;
         word < parsed.thing_data_bases[0]; word += 2) swap_word(encoded, word);
    for (type = 0; type < 16; ++type) {
        int count = parsed.thing_type_counts[type];
        int base = parsed.thing_data_bases[type];
        int end = type == 15 ? parsed.raw_map_data_base : parsed.thing_data_bases[type + 1];
        int stride;
        if (!count) continue;
        if (count < 0 || end < base || (end - base) % count != 0) goto done;
        stride = (end - base) / count;
        if (stride < 2 || base < 0 || end > dungeon->raw_size) goto done;
        for (word = 0; word < count; ++word) {
            int record = base + word * stride;
            int field;
            swap_word(encoded, record);
            if (type == 4 || type == 9) {
                swap_word(encoded, record + 2);
                for (field = 6; field + 1 < stride; field += 2)
                    swap_word(encoded, record + field);
            } else if (type == 14) {
                swap_word(encoded, record + 2);
                swap_word(encoded, record + 6);
            } else {
                for (field = 2; field + 1 < stride; field += 2)
                    swap_word(encoded, record + field);
            }
        }
    }
    /* Confirm the inverse against the same source normalization boundary,
     * including authentic saves whose final map metadata is truncated. */
    memcpy(probe, encoded, size);
    if (!csb_v1_dungeon_normalize_big_endian_tail_pc34_compat(
            probe, dungeon->raw_size) || memcmp(probe, dungeon->raw_data, size) != 0)
        goto done;
    for (index = 0u; index < size;) {
        uint16_t count = (uint16_t)((size - index) > UINT16_MAX
            ? UINT16_MAX : size - index);
        redmcsb_f7060_write_dungeon_part_with_checksum_pc34(
            encoded + index, count, &checksum);
        index += count;
    }
    encoded[size] = (uint8_t)(checksum >> 8);
    encoded[size + 1u] = (uint8_t)checksum;
    memmove(output, encoded, size + 2u);
    ok = 1;
done:
    free(probe);
    free(encoded);
    csb_v1_dungeon_free(&parsed);
    return ok;
}
