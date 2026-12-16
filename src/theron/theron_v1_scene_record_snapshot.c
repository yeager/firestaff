#include "theron_v1_scene_record_snapshot.h"
#include "theron_v1_scene_record_bounds.h"
#include "theron_v1_map_chain_step.h"
#include "theron_v1_scene_bounds.h"
#include "theron_v1_track02.h"
#include <string.h>

#define SNAPSHOT_TAG UINT32_C(0x54515331)
static const uint16_t bases[4] = {0x753b,0x75b7,0x774f,0x7793};
static const uint16_t counts[4] = {31,68,17,269};
static const uint16_t offsets[4] = {0,31,99,116};
static const uint8_t strides[4] = {4,6,4,8};

static bool read_bank74(const uint8_t *track, size_t size, const char *md5,
    unsigned address, uint8_t *out, size_t length)
{
    size_t ignored;
    if (address < 0x6000u || address >= 0x8000u ||
        length > 0x8000u - address) return false;
    size_t user = 0x81800u + 12u * 0x2000u + (address & 0x1fffu);
    size_t raw = (user / 2048u) * 2352u + 16u + user % 2048u;
    return theron_v1_track02_copy_raw_user_data_range(track,size,md5,raw,
        length,out,length,&ignored) == THERON_TRACK02_SIGNAL_OK;
}

bool theron_v1_scene_record_snapshot_read_jp(const uint8_t *track, size_t size,
    const char *md5, TheronV1SceneRecordSnapshot *snapshot)
{
    uint8_t tables[0x34], stores[45];
    TheronV1SceneRecordSnapshot result;
    TheronV1SceneRecordReceipt first;
    if (!track || !md5 || !snapshot ||
        theron_v1_track02_variant_for_md5(md5) != THERON_TRACK02_VARIANT_JP_BIN)
        return false;
    /* This also checks the chain, copy, bounds instructions and the
     * known cold source record against the authenticated layout. */
    memset(stores,0,sizeof stores);
    if (!theron_v1_scene_record_bounds_from_handle_jp(track,size,md5,
            0x0400,0,stores,sizeof stores,&first) ||
        first.selected_handle != 0x0800 || first.descriptor_bank != 0x74 ||
        first.descriptor_address != 0x774f || first.packed != 0 ||
        !read_bank74(track,size,md5,0x69e3,tables,sizeof tables))
        return false;
    for (unsigned t = 0; t < 4; ++t) {
        uint16_t base = (uint16_t)(tables[0x10u+t] |
                                    (uint16_t)tables[0x20u+t] << 8u);
        if (tables[t] != strides[t] || base != bases[t] ||
            tables[0x30u+t] != 0x0cu) return false;
    }
    memset(&result,0,sizeof result);
    for (unsigned t = 0; t < 4; ++t) {
        for (unsigned i = 0; i < counts[t]; ++i) {
            uint8_t fields[4];
            unsigned address = bases[t] + i * strides[t];
            if (!read_bank74(track,size,md5,address,fields,t == 2 ? 4u : 2u))
                return false;
            uint16_t word = t == 2 ?
                (uint16_t)(fields[2] | (uint16_t)fields[3] << 8u) :
                (uint16_t)(fields[0] | (uint16_t)fields[1] << 8u);
            result.entries[offsets[t]+i] = word;
            if (t == 2) {
                memset(stores,0,sizeof stores);
                if (theron_v1_scene_record_bounds_jp(track,size,md5,word,0,
                        stores,sizeof stores)) {
                    result.valid_bounds[i] = 1;
                    for (unsigned j = 0; j < 3; ++j) {
                        unsigned b = j * 16u;
                        result.bounds[i][j] = (uint16_t)(stores[b] |
                            (uint16_t)stores[b+4u] << 8u);
                    }
                }
            }
        }
    }
    result.tag = SNAPSHOT_TAG;
    *snapshot = result;
    return true;
}

bool theron_v1_scene_record_snapshot_bounds(const TheronV1SceneRecordSnapshot *snapshot,
    uint16_t handle, uint8_t stage_offset, uint8_t *table, size_t table_size,
    TheronV1SceneRecordReceipt *receipt)
{
    uint16_t seen[64];
    unsigned n = 0;
    if (!snapshot || snapshot->tag != SNAPSHOT_TAG || !table || !receipt)
        return false;
    while (n < 64u) {
        for (unsigned i = 0; i < n; ++i) if (seen[i] == handle) return false;
        seen[n++] = handle;
        Theron_V1_MapChainStep step = theron_v1_map_chain_step(handle);
        if (step.kind != THERON_MAP_CHAIN_NEXT &&
            step.kind != THERON_MAP_CHAIN_ATTRIBUTE_NEXT) return false;
        unsigned t = step.type, i = step.index;
        if (i >= counts[t]) return false;
        uint16_t word = snapshot->entries[offsets[t]+i];
        if (t == 2) {
            if (!snapshot->valid_bounds[i]) return false;
            TheronV1SceneRecordReceipt result = {handle,
                (uint16_t)(bases[t] + i * strides[t]),word,0x74,(uint8_t)(n-1u)};
            if (!theron_v1_scene_bounds_store(table,table_size,stage_offset,
                    snapshot->bounds[i])) return false;
            *receipt = result;
            return true;
        }
        handle = word;
    }
    return false;
}
