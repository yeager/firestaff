#include "theron_v1_scene_record_us.h"
#include "theron_v1_scene_text_us_internal.h"
#include "theron_v1_map_chain_step.h"
#include "theron_v1_scene_bounds.h"
#include "theron_v1_track02.h"
#include "theron_v1_dungeon_handoff.h"
#include <string.h>

#define US_TAG UINT32_C(0x55535331)
static const uint16_t bases[4] = {0x750f,0x758b,0x7723,0x7767};
static const uint16_t counts[4] = {31,68,17,275};
static const uint16_t offsets[4] = {0,31,99,116};
static const uint8_t strides[4] = {4,6,4,8};

/* User-data coordinates of the US BIN. Each mapped CPU bank spans 8 KiB.
 * The exact US ISO omits the first 225 sectors. The caller authenticates
 * the complete image before using this reader. */
static bool read_bank(const uint8_t *track, size_t size, const char *md5, unsigned bank,
    unsigned address, uint8_t *out, size_t length)
{
    if (!track || !out || bank < 0x68u || bank > 0x75u ||
        address > 0xffffu || length > 0x2000u - (address & 0x1fffu)) return false;
    size_t user = 0x82000u + (bank - 0x68u) * 0x2000u + (address & 0x1fffu);
    if (md5 && !strcmp(md5, THERON_TRACK02_MD5_US_ISO)) {
        const size_t pregap = 225u * 2048u;
        if (size % 2048u || user < pregap) return false;
        user -= pregap;
        if (user > size || length > size - user) return false;
        memcpy(out, track + user, length);
        return true;
    }
    while (length) {
        size_t sector = user / 2048u, within = user % 2048u;
        if (sector >= size / 2352u) return false;
        size_t raw = sector * 2352u + 16u + within;
        size_t n = 2048u - within;
        if (n > length) n = length;
        if (raw > size || n > size - raw) return false;
        memcpy(out, track + raw, n);
        out += n; user += n; length -= n;
    }
    return true;
}

/* Source instruction spans are checked against the exact authenticated
 * US layout before any projection is published. */
static bool source_ready(const uint8_t *track, size_t size, const char *md5)
{
    if (!track || !md5 ||
        (strcmp(md5, THERON_TRACK02_MD5_US_BIN) &&
         strcmp(md5, THERON_TRACK02_MD5_US_ISO)) ||
        size % (!strcmp(md5, THERON_TRACK02_MD5_US_ISO) ? 2048u : 2352u) ||
        !theron_v1_track02_raw_bytes_match_md5(track, size, md5)) return false;
    static const uint8_t chain[] = {
        0x36,0xc9,0xfe,0xd0,0x04,0xa5,0x37,0xc9,0xff,0xf0,0x0c,0x20,
        0x11,0x51,0xc9,0x02,0xf0,0x06,0x20,0x7e,0x51,0x80,0xe8,0x60,
    };
    static const uint8_t caller[] = {
        0xa9,0x82,0x20,0xe3,0x45,0x9f,0xbb,0xa6,0xba,0x20,0xe3,0x45,
        0x5f,0x95,
    };
    static const uint8_t type[] = {
        0xa5,0x37,0x29,0x3c,0x4a,0x4a,0x60,
    };
    static const uint8_t select[] = {
        0xa2,0x02,0x80,0x18,
    };
    static const uint8_t address[] = {
        0xa9,0x0c,0x20,0xed,0x44,0xda,0xbd,0xb7,0x69,0x85,0x16,0x64,
        0x17,0xa5,0x36,0x85,0x14,0xa5,0x37,0x29,0x03,0x85,0x15,0x20,
        0xbb,0x59,0xfa,0xbd,0xc7,0x69,0x18,0x65,0x1a,0x85,0x3a,0xbd,
        0xd7,0x69,0x65,0x1b,0x85,0x3b,
    };
    static const uint8_t next[] = {
        0xa5,0x36,0xc9,0xfe,0xd0,0x04,0xa5,0x37,0xc9,0xff,0xf0,0x0c,
        0x44,0xbb,0xc2,0xb1,0x3a,0x85,0x36,0xc8,0xb1,0x3a,0x85,0x37,
    };
    static const uint8_t extract[] = {
        0xa0,0x02,0xb1,0x3a,0x29,0xf8,0x85,0xc4,0xc8,0xb1,0x3a,0x4a,
        0x66,0xc4,0x4a,0x66,0xc4,0xa8,0xa6,0xc4,0x60,0xa0,
    };
    static const uint8_t mode[] = {
        0x20,0x40,0x45,0x08,0x9c,0x76,0x28,0x85,0xbb,0x64,0xba,0x20,
        0x2f,0x51,0x20,0x58,0x53,0xd0,0x09,0xa5,0xbb,0x29,
    };
    static const uint8_t decode[] = {
        0x20,0x5f,0x53,0x8a,0x18,0x69,0xd8,0x85,0xb4,0x98,0x69,0x71,
        0x85,0xb5,0xa9,0x0d,0x20,0xed,0x44,0x64,0xb8,0xa4,0xb8,0xa5,
        0xb7,0xd0,0x09,0xc8,0xb1,0xb4,0x4a,0x4a,0xe6,0xb7,0x80,0x20,
        0x3a,0xd0,0x15,0xb1,0xb4,0x4a,0x4a,0x4a,0x4a,0x4a,0x85,0xc4,
        0xc8,0xb1,0xb4,0x0a,0x0a,0x0a,0x05,0xc4,0xe6,0xb7,0x80,0x08,
        0xb1,0xb4,0xc8,0xc8,0x84,0xb8,0x64,0xb7,
    };
    static const uint8_t symbols[] = {
        0x29,0x1f,0xa4,0xba,0xa6,0xb6,0xf0,0x2b,0xa4,0xbb,0xe0,0x1e,
        0xd0,0x0a,0x0a,0x0a,0x18,0x69,0x20,0xaa,0xa9,0x04,0x80,0x03,
        0xaa,0xa9,0x01,0xa4,0xba,0x85,0xc4,0xbd,0x50,0x74,0xf0,0x09,
        0x99,0xf3,0x27,0xe8,0xc8,0xc6,0xc4,0xd0,0xf2,0x84,0xba,0x64,
        0xb6,0x80,0x32,0xc9,0x1c,0xb0,0x1a,0xc9,0x1a,0xd0,0x04,0xa9,
        0x20,0x80,0x0b,0xc9,0x1b,0xd0,0x04,0xa9,0x2e,0x80,0x03,0x18,
        0x69,0x41,0x99,0xf3,0x27,0xe6,0xba,0x80,0x14,0xd0,0x0c,0xee,
        0x76,0x28,0xa5,0xb9,0x99,0xf3,0x27,0xe6,0xba,0x80,0x06,0xc9,
        0x1f,0xb0,0x05,0x85,0xb6,0x4c,0xf4,0xdb,
    };
    static const uint8_t entry[] = {
        0x20,0x40,0x45,0x06,0x86,0xbb,0xa5,0xbb,0x20,0x99,0x5d,0x82,
        0xbd,
    };
    static const uint8_t stores[] = {
        0xe8,0xe8,0xa0,0x04,0x20,0xba,0xd4,0xa4,0xbb,0xa5,0x8c,0x99,
        0x78,0x29,0x99,0x80,0x29,0xa5,0x8d,0x99,0x7c,0x29,0x99,0x84,
        0x29,0xa0,0x04,0x20,0xba,0xd4,0xa4,0xbb,0xa5,0x8c,0x99,0x88,
        0x29,0x99,0x90,0x29,0xa5,0x8d,0x99,0x8c,0x29,0x99,0x94,0x29,
        0xa0,0x04,0x20,0xba,0xd4,0xa4,0xbb,0xa5,0x8c,0x99,0x98,0x29,
        0x99,0xa0,0x29,0xa5,0x8d,
    };
    static const uint8_t digits[] = {
        0x64,0x8c,0x64,0x8d,0xbd,0xf3,0x27,0x38,0xe9,0x41,0x18,0x65,
        0x8c,0x85,0x8c,0x90,0x02,0xe6,0x8d,0xe8,0x88,0xf0,0x12,0x06,
        0x8c,0x26,0x8d,0x06,0x8c,0x26,0x8d,0x06,0x8c,0x26,0x8d,0x06,
        0x8c,0x26,0x8d,0x80,0xdb,0x60,
    };
    uint8_t actual[104];
    if (!read_bank(track,size,md5,0x6a,0xcbdf,actual,sizeof chain) ||
        memcmp(actual,chain,sizeof chain)) return false;
    if (!read_bank(track,size,md5,0x6a,0xcbf7,actual,sizeof caller) ||
        memcmp(actual,caller,sizeof caller)) return false;
    if (!read_bank(track,size,md5,0x68,0x5111,actual,sizeof type) ||
        memcmp(actual,type,sizeof type)) return false;
    if (!read_bank(track,size,md5,0x68,0x512f,actual,sizeof select) ||
        memcmp(actual,select,sizeof select)) return false;
    if (!read_bank(track,size,md5,0x68,0x514b,actual,sizeof address) ||
        memcmp(actual,address,sizeof address)) return false;
    if (!read_bank(track,size,md5,0x68,0x517e,actual,sizeof next) ||
        memcmp(actual,next,sizeof next)) return false;
    if (!read_bank(track,size,md5,0x68,0x535f,actual,sizeof extract) ||
        memcmp(actual,extract,sizeof extract)) return false;
    if (!read_bank(track,size,md5,0x6d,0xdb9f,actual,sizeof mode) ||
        memcmp(actual,mode,sizeof mode)) return false;
    if (!read_bank(track,size,md5,0x6d,0xdbdf,actual,sizeof decode) ||
        memcmp(actual,decode,sizeof decode)) return false;
    if (!read_bank(track,size,md5,0x6d,0xdc23,actual,sizeof symbols) ||
        memcmp(actual,symbols,sizeof symbols)) return false;
    if (!read_bank(track,size,md5,0x6c,0xd55f,actual,sizeof entry) ||
        memcmp(actual,entry,sizeof entry)) return false;
    if (!read_bank(track,size,md5,0x6c,0xd596,actual,sizeof stores) ||
        memcmp(actual,stores,sizeof stores)) return false;
    if (!read_bank(track,size,md5,0x6c,0xd4ba,actual,sizeof digits) ||
        memcmp(actual,digits,sizeof digits)) return false;
    return true;
}

/* $535F clears the low three bits and shifts right twice. The JP
 * routine shifts three times. $DBDF adds the resulting byte offset
 * directly to $71D8. $DB9F selects $0A for mode $82. */
bool theron_v1_scene_text_decode_us(const uint8_t bank[8192], uint16_t packed,
    uint16_t words[3], uint8_t tail[32], bool *tail_valid)
{
    unsigned start = 0x11d8u + ((packed & 0xfff8u) >> 2u);
    unsigned mode = 0, pos = 0, fields_end = 0;
    bool have_bounds = false;
    uint8_t text[256];
    if (tail_valid) *tail_valid = false;
    if (start >= 8192u) return false;
    for (unsigned n = 0; pos < sizeof text; ++n) {
        unsigned at = start + 2u * (n / 3u);
        if (at + 1u >= 8192u) return have_bounds;
        unsigned pair = bank[at] | (unsigned)bank[at + 1u] << 8u;
        unsigned symbol = (pair >> (10u - 5u * (n % 3u))) & 31u;
        if (mode) {
            unsigned index = mode == 30u ? 32u + symbol * 4u : symbol;
            unsigned count = mode == 30u ? 4u : 1u;
            for (unsigned k = 0; k < count; ++k) {
                uint8_t c = bank[0x1450u + index + k];
                if (!c) break;
                if (pos >= sizeof text) return have_bounds;
                text[pos++] = c;
            }
            mode = 0;
        } else if (symbol == 31u) {
            return have_bounds;
        } else if (symbol >= 29u) {
            mode = symbol;
        } else {
            uint8_t c = symbol < 26u ? (uint8_t)(0x41u + symbol) :
                        symbol == 26u ? 0x20u :
                        symbol == 27u ? 0x2eu : 0x0au;
            text[pos++] = c;
        }
        if (!have_bounds) {
            unsigned line = 0, i = 0;
            for (; i < pos && line < 3u; ++i)
                if (text[i] == 0x0au) ++line;
            if (line != 3u || pos < i + 14u) continue;
            if (!text[i] || !text[i+1u] || text[i] & 0x80u ||
                text[i+1u] & 0x80u) return false;
            i += 2u;
            for (unsigned k = 0; k < 12u; ++k)
                if (text[i+k] < 0x41u || text[i+k] > 0x50u) return false;
            for (unsigned k = 0; k < 3u; ++k)
                if (!theron_v1_scene_bounds_decode(text + i + 4u*k, &words[k]))
                    return false;
            have_bounds = true;
            fields_end = i + 12u;
            /* Bounds retain the original reader's acceptance contract. */
            if (!tail || !tail_valid) return true;
        }
        if (have_bounds && pos >= fields_end + 32u) {
            for (unsigned i = 0; i < 32u; ++i) {
                uint8_t c = text[fields_end+i];
                if (!c || (c & 0x80u)) return true;
            }
            memcpy(tail, text + fields_end, 32u);
            *tail_valid = true;
            return true;
        }
    }
    return have_bounds;
}

static bool load_projection(const uint8_t *track, size_t size, const char *md5,
    TheronV1SceneRecordSnapshotUS *result)
{
    uint8_t tables[0x34], bank74[8192], bank75[8192];
    if (!read_bank(track,size,md5,0x74,0x69b7,tables,sizeof tables) ||
        !read_bank(track,size,md5,0x74,0x6000,bank74,sizeof bank74) ||
        !read_bank(track,size,md5,0x75,0x6000,bank75,sizeof bank75)) return false;
    for (unsigned t = 0; t < 4u; ++t) {
        uint16_t base = (uint16_t)(tables[0x10u+t] |
                                  (uint16_t)tables[0x20u+t] << 8u);
        if (tables[t] != strides[t] || base != bases[t] ||
            tables[0x30u+t] != 0x0cu) return false;
    }
    memset(result,0,sizeof *result);
    for (unsigned t = 0; t < 4u; ++t) {
        for (unsigned i = 0; i < counts[t]; ++i) {
            unsigned at = bases[t] - 0x6000u + i * strides[t];
            if (at + (t == 2u ? 3u : 1u) >= sizeof bank74) return false;
            if (t == 2u) at += 2u;
            uint16_t word = (uint16_t)(bank74[at] | (uint16_t)bank74[at+1u] << 8u);
            result->entries[offsets[t]+i] = word;
            if (t == 2u && theron_v1_scene_text_decode_us(bank75,word,result->bounds[i],NULL,NULL))
                result->valid_bounds[i] = 1;
        }
    }
    result->tag = US_TAG;
    return true;
}

bool theron_v1_scene_record_snapshot_read_us(const uint8_t *track, size_t size,
    const char *md5, TheronV1SceneRecordSnapshotUS *snapshot)
{
    TheronV1SceneRecordSnapshotUS result;
    if (!snapshot || !source_ready(track,size,md5) ||
        !load_projection(track,size,md5,&result)) return false;
    *snapshot = result;
    return true;
}

bool theron_v1_scene_record_snapshot_bounds_us(
    const TheronV1SceneRecordSnapshotUS *snapshot, uint16_t handle,
    uint8_t stage_offset, uint8_t *table, size_t table_size,
    TheronV1SceneRecordReceipt *receipt)
{
    uint16_t seen[64];
    unsigned n = 0;
    if (!snapshot || snapshot->tag != US_TAG || !table || !receipt) return false;
    while (n < 64u) {
        for (unsigned i = 0; i < n; ++i) if (seen[i] == handle) return false;
        seen[n++] = handle;
        Theron_V1_MapChainStep step = theron_v1_map_chain_step(handle);
        if (step.kind != THERON_MAP_CHAIN_NEXT &&
            step.kind != THERON_MAP_CHAIN_ATTRIBUTE_NEXT) return false;
        unsigned t = step.type, i = step.index;
        if (i >= counts[t]) return false;
        uint16_t word = snapshot->entries[offsets[t]+i];
        if (t == 2u) {
            if (!snapshot->valid_bounds[i]) return false;
            TheronV1SceneRecordReceipt result = {handle,
                (uint16_t)(bases[t] + i*strides[t]),word,0x74,(uint8_t)(n-1u)};
            if (!theron_v1_scene_bounds_store(table,table_size,stage_offset,
                    snapshot->bounds[i])) return false;
            *receipt = result;
            return true;
        }
        handle = word;
    }
    return false;
}

bool theron_v1_scene_record_bounds_from_handle_us(const uint8_t *track,
    size_t size, const char *md5, uint16_t handle, uint8_t stage_offset,
    uint8_t *table, size_t table_size, TheronV1SceneRecordReceipt *receipt)
{
    uint16_t seen[64];
    uint8_t bank75[8192];
    unsigned n = 0;
    if (!table || !receipt || !source_ready(track,size,md5) ||
        !read_bank(track,size,md5,0x75,0x6000,bank75,sizeof bank75)) return false;
    while (n < 64u) {
        for (unsigned j = 0; j < n; ++j) if (seen[j] == handle) return false;
        seen[n++] = handle;
        Theron_V1_MapChainStep step = theron_v1_map_chain_step(handle);
        if (step.kind != THERON_MAP_CHAIN_NEXT &&
            step.kind != THERON_MAP_CHAIN_ATTRIBUTE_NEXT) return false;
        unsigned t = step.type, i = step.index;
        if (i >= counts[t]) return false;
        unsigned address = bases[t] + i*strides[t];
        uint8_t fields[4];
        if (!read_bank(track,size,md5,0x74,address,fields,t == 2u ? 4u : 2u))
            return false;
        if (t == 2u) {
            uint16_t packed = (uint16_t)(fields[2] | (uint16_t)fields[3] << 8u);
            uint16_t words[3];
            if (!theron_v1_scene_text_decode_us(bank75,packed,words,NULL,NULL)) return false;
            TheronV1SceneRecordReceipt result = {handle,(uint16_t)address,
                packed,0x74,(uint8_t)(n-1u)};
            if (!theron_v1_scene_bounds_store(table,table_size,stage_offset,words))
                return false;
            *receipt = result;
            return true;
        }
        handle = (uint16_t)(fields[0] | (uint16_t)fields[1] << 8u);
    }
    return false;
}
