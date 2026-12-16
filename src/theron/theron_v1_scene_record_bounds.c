#include "theron_v1_scene_record_bounds.h"
#include "theron_v1_scene_bounds.h"
#include "theron_v1_track02.h"
#include "theron_v1_dungeon_handoff.h"
#include <string.h>

static bool read_jp(const uint8_t *track, size_t size, const char *md5,
    unsigned bank, unsigned address, uint8_t *out, size_t length)
{
    size_t ignored;
    const size_t user = 0x81800u + (bank - 0x68u) * 0x2000u + (address & 0x1fffu);
    const size_t raw = (user / 2048u) * 2352u + 16u + user % 2048u;
    return theron_v1_track02_copy_raw_user_data_range(track, size, md5,
        raw, length, out, length, &ignored) == THERON_TRACK02_SIGNAL_OK;
}

bool theron_v1_scene_record_bounds_jp(const uint8_t *track, size_t size,
    const char *md5, uint16_t packed, uint8_t stage_offset,
    uint8_t *table, size_t table_size)
{
    static const uint8_t extract[] = {
        0xa0,0x02,0xb1,0x3a,0x29,0xf8,0x85,0xc4,0xc8,0xb1,0x3a,
        0x4a,0x66,0xc4,0x4a,0x66,0xc4,0x4a,0x66,0xc4,0xa8,0xa6,0xc4,0x60
    };
    static const uint8_t copy[] = {
        0xda,0x20,0x5a,0x53,0x8a,0x18,0x69,0xd8,0x85,0xb7,0x98,
        0x69,0x71,0x85,0xb8,0xa9,0x0d,0x20,0xe7,0x44
    };
    static const uint8_t stores[] = {
        0xa4,0xbb,0xa5,0x8c,0x99,0x77,0x29,0x99,0x7f,0x29,
        0xa5,0x8d,0x99,0x7b,0x29,0x99,0x83,0x29
    };
    static const uint8_t caller[] = {
        0xa9,0x82,0x20,0xdd,0x45,0x6d,0xba,0xa6,0xba,0x20,0xdd,0x45,0x5f,0x95
    };
    static const uint8_t entry[] = {
        0x20,0x3a,0x45,0x06,0x86,0xbb,0xa5,0xbb,0x20,0x97,0x5d,0x82
    };
    uint8_t check[sizeof extract], record[256];
    uint16_t words[3];
    size_t pos = 0;
    unsigned lines = 0;
    if (!track || !md5 || !table ||
        theron_v1_track02_variant_for_md5(md5) != THERON_TRACK02_VARIANT_JP_BIN ||
        !theron_v1_track02_raw_bytes_match_md5(track, size, md5) ||
        (size_t)stage_offset + 44u >= table_size)
        return false;
    const unsigned address = 0x71d8u + (packed >> 3u);
    if (address >= 0x8000u) return false;
    if (!read_jp(track, size, md5, 0x68, 0x535a, check, sizeof extract) ||
        memcmp(check, extract, sizeof extract) ||
        !read_jp(track, size, md5, 0x6a, 0xcbe4, check, sizeof caller) ||
        memcmp(check, caller, sizeof caller) ||
        !read_jp(track, size, md5, 0x6c, 0xd55f, check, sizeof entry) ||
        memcmp(check, entry, sizeof entry) ||
        !read_jp(track, size, md5, 0x6d, 0xdaa5, check, sizeof copy) ||
        memcmp(check, copy, sizeof copy) ||
        !read_jp(track, size, md5, 0x6c, 0xd59d, check, sizeof stores) ||
        memcmp(check, stores, sizeof stores))
        return false;
    /* $DA6D copies ASCII bytes unchanged in mode $82. Stay within
     * the mapped bank and the source's 8-bit index range. */
    size_t length = 0x8000u - address;
    if (length > sizeof record) length = sizeof record;
    if (!length || !read_jp(track, size, md5, 0x75, address, record, length))
        return false;
    while (pos < length && record[pos] != 0) {
        if (record[pos] & 0x80u) return false;
        if (lines < 3u && record[pos] == 0x0au) ++lines;
        ++pos;
        if (lines == 3u) break;
    }
    if (lines != 3u || pos + 14u > length) return false;
    /* $D596 advances X twice after the third newline. */
    if (!record[pos] || !record[pos + 1u] ||
        (record[pos] & 0x80u) || (record[pos + 1u] & 0x80u)) return false;
    pos += 2u;
    for (unsigned i = 0; i < 12u; ++i)
        if (record[pos + i] < 0x41u || record[pos + i] > 0x50u) return false;
    for (unsigned i = 0; i < 3u; ++i)
        if (!theron_v1_scene_bounds_decode(record + pos + 4u * i, &words[i]))
            return false;
    return theron_v1_scene_bounds_store(table, table_size, stage_offset, words);
}
