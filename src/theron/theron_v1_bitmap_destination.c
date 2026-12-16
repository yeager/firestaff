#include "theron_v1_bitmap_destination.h"

#include <stddef.h>

bool theron_v1_bitmap_destination(uint8_t mode, uint8_t ba, uint8_t bb,
    const uint8_t entry[4], bool decimal_mode, TheronV1BitmapDestination *out)
{
    if (!entry || !out || decimal_mode) return false;
    TheronV1BitmapDestination result;
    result.table_index = (uint8_t)(mode << 3);
    result.delta = (uint16_t)((unsigned)entry[0] << 4);
    uint16_t base = (uint16_t)(entry[2] | ((unsigned)entry[3] << 8));
    for (unsigned i = 0; i < (ba >> 3); ++i)
        base = (uint16_t)(base + result.delta);
    result.base = base;
    uint16_t destination = base;
    for (unsigned i = 0; i < (bb >> 3); ++i)
        destination = (uint16_t)(destination + 0x10u);
    result.destination = destination;
    result.ba_remainder = ba & 7u;
    result.bb_remainder = bb & 7u;
    *out = result;
    return true;
}
