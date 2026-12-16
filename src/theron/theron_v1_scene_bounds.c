#include "theron_v1_scene_bounds.h"

bool theron_v1_scene_bounds_decode(const uint8_t bytes[4], uint16_t *value)
{
    if (!bytes || !value) return false;
    uint16_t result = 0;
    for (unsigned i = 0; i < 4; ++i) {
        const uint8_t digit = (uint8_t)(bytes[i] - 0x41u);
        result = (uint16_t)(((uint32_t)result << 4u) + digit);
    }
    *value = result;
    return true;
}

bool theron_v1_scene_bounds_store(uint8_t *table, size_t table_size,
    uint8_t stage_offset, const uint16_t values[3])
{
    if (!table || !values || (size_t)stage_offset + 44u >= table_size)
        return false;
    /* Copy first so a caller's source values cannot be changed by the stores. */
    const uint16_t copy[3] = {values[0], values[1], values[2]};
    for (unsigned i = 0; i < 3; ++i) {
        const size_t base = (size_t)stage_offset + 16u * i;
        table[base] = (uint8_t)copy[i];
        table[base + 8u] = (uint8_t)copy[i];
        table[base + 4u] = (uint8_t)(copy[i] >> 8u);
        table[base + 12u] = (uint8_t)(copy[i] >> 8u);
    }
    return true;
}
