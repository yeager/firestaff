#include "theron_v1_scene_record_chain.h"
#include "theron_v1_map_chain_step.h"
#include "theron_v1_scene_record_bounds.h"
#include "theron_v1_track02.h"
#include <string.h>

static bool read_jp(const uint8_t *track, size_t size, const char *md5,
    unsigned bank, unsigned address, uint8_t *out, size_t length)
{
    size_t ignored;
    if (bank < 0x68u || bank > 0xffu || address < 0x6000u ||
        address >= 0x8000u || length > 0x8000u - address) return false;
    size_t user = 0x81800u + (bank - 0x68u) * 0x2000u + (address & 0x1fffu);
    size_t raw = (user / 2048u) * 2352u + 16u + user % 2048u;
    return theron_v1_track02_copy_raw_user_data_range(track, size, md5,
        raw, length, out, length, &ignored) == THERON_TRACK02_SIGNAL_OK;
}

static bool code_jp(const uint8_t *track, size_t size, const char *md5,
    unsigned address, const uint8_t *expected, size_t length)
{
    size_t ignored;
    uint8_t actual[32];
    if (length > sizeof actual) return false;
    size_t user = 0x81800u + (address & 0x1fffu);
    size_t raw = (user / 2048u) * 2352u + 16u + user % 2048u;
    return theron_v1_track02_copy_raw_user_data_range(track, size, md5,
        raw, length, actual, sizeof actual, &ignored) == THERON_TRACK02_SIGNAL_OK &&
        !memcmp(actual, expected, length);
}

bool theron_v1_scene_record_bounds_from_handle_jp(const uint8_t *track,
    size_t size, const char *md5, uint16_t handle, uint8_t stage_offset,
    uint8_t *table, size_t table_size, TheronV1SceneRecordReceipt *receipt)
{
    static const uint8_t type_code[] = {0xa5,0x37,0x29,0x3c,0x4a,0x4a,0x60};
    static const uint8_t select_code[] = {0xa2,0x02,0x80,0x18};
    static const uint8_t address_code[] = {0xa9,0x0c,0x20,0xe7,0x44,0xda,
        0xbd,0xe3,0x69,0x85,0x16,0x64,0x17,0xa5,0x36,0x85,0x14,0xa5,
        0x37,0x29,0x03,0x85,0x15,0x20,0xb9,0x59};
    static const uint8_t next_code[] = {0xa5,0x36,0xc9,0xfe,0xd0,0x04,
        0xa5,0x37,0xc9,0xff,0xf0,0x0c,0x44,0xbb,0xc2,0xb1,0x3a,0x85,
        0x36,0xc8,0xb1,0x3a,0x85,0x37,0x60};
    uint8_t tables[0x34], seen_count = 0;
    uint16_t seen[64];
    if (!track || !md5 || !table || !receipt ||
        theron_v1_track02_variant_for_md5(md5) != THERON_TRACK02_VARIANT_JP_BIN ||
        !code_jp(track,size,md5,0x510c,type_code,sizeof type_code) ||
        !code_jp(track,size,md5,0x512a,select_code,sizeof select_code) ||
        !code_jp(track,size,md5,0x5146,address_code,sizeof address_code) ||
        !code_jp(track,size,md5,0x5179,next_code,sizeof next_code) ||
        !read_jp(track,size,md5,0x74,0x69e3,tables,sizeof tables)) return false;
    while (seen_count < 64u) {
        for (unsigned i = 0; i < seen_count; ++i)
            if (seen[i] == handle) return false;
        seen[seen_count++] = handle;
        Theron_V1_MapChainStep step = theron_v1_map_chain_step(handle);
        if (step.kind != THERON_MAP_CHAIN_NEXT &&
            step.kind != THERON_MAP_CHAIN_ATTRIBUTE_NEXT) return false;
        unsigned type = step.type;
        uint16_t base = (uint16_t)(tables[0x10u+type] |
                                    (uint16_t)tables[0x20u+type] << 8u);
        Theron_V1_MapChainAddress address;
        if (!theron_v1_map_chain_address(handle,tables[type],base,
                tables[0x30u+type],0x68,&address)) return false;
        uint8_t fields[4];
        if (!read_jp(track,size,md5,address.mpr3,address.next_low,fields,
                type == 2u ? 4u : 2u)) return false;
        if (type == 2u) {
            uint16_t packed = (uint16_t)(fields[2] | (uint16_t)fields[3] << 8u);
            TheronV1SceneRecordReceipt result = {handle,address.next_low,
                packed,address.mpr3,(uint8_t)(seen_count-1u)};
            if (!theron_v1_scene_record_bounds_jp(track,size,md5,packed,
                    stage_offset,table,table_size)) return false;
            *receipt = result;
            return true;
        }
        handle = (uint16_t)(fields[0] | (uint16_t)fields[1] << 8u);
    }
    return false;
}
