/* Shared bounded record access for the loader and mutable pool owner. */
#ifndef DM2_V1_RECORD_ACCESS_INTERNAL_H
#define DM2_V1_RECORD_ACCESS_INTERNAL_H

#include "dm2_v1_record_pool_pc34_compat.h"

/* SKULLWIN/c_record.cpp:48-56. Keep the separately owned G1 continuation
 * in the same ObjectID index space as the declared pool. */
static inline uint8_t *dm2_v1_record_access_address(
    const DM2_V1_RecordPoolSet *set, int16_t handle)
{
    const DM2_V1_RecordPool *pool;
    unsigned index;
    if (!set || !set->valid || handle == DM2_V1_RECORD_HANDLE_NULL ||
        handle == DM2_V1_RECORD_HANDLE_END) return NULL;
    pool = &set->pools[((uint16_t)handle >> 10) & 15u];
    index = (uint16_t)handle & DM2_V1_RECORD_INDEX_MASK;
    if (pool->record_size <= 0 || pool->record_count < 0) return NULL;
    if (index < (unsigned)pool->record_count)
        return pool->bytes ? pool->bytes + (size_t)index * pool->record_size : NULL;
    index -= (unsigned)pool->record_count;
    if (!pool->extension_bytes || pool->extension_count <= 0 ||
        index >= (unsigned)pool->extension_count) return NULL;
    return pool->extension_bytes + (size_t)index * pool->record_size;
}

static inline int dm2_v1_record_access_next(
    const DM2_V1_RecordPoolSet *set, int16_t handle, int16_t *out)
{
    const uint8_t *p = dm2_v1_record_access_address(set, handle);
    if (!p || !out || set->pools[((uint16_t)handle >> 10) & 15u].record_size < 2)
        return 0;
    *out = set->source_words_big_endian || set->words_big_endian
        ? (int16_t)(((uint16_t)p[0] << 8) | p[1])
        : (int16_t)(p[0] | ((uint16_t)p[1] << 8));
    return 1;
}
#endif
