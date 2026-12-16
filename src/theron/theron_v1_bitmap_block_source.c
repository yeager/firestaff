#include "theron_v1_bitmap_block_source.h"

#include <stddef.h>

bool theron_v1_bitmap_block_source(uint16_t base, uint8_t y, uint8_t flags,
                                   uint8_t bank_base,
                                   TheronV1BitmapReadByte read_byte,
                                   void *context,
                                   TheronV1BitmapBlockSource *result) {
    TheronV1BitmapBlockSource resolved = {0};
    if (!result) return false;
    resolved.shifted_flags = (uint8_t)(flags >> 1);
    if (flags & 1u) {
        resolved.source_address = (uint16_t)(base + y);
        resolved.next_y = (uint8_t)(y + 8u);
    } else {
        uint8_t low, high;
        uint8_t second_y = (uint8_t)(y + 1u);
        if (!read_byte ||
            !read_byte(context, (uint16_t)(base + y), &low) ||
            !read_byte(context, (uint16_t)(base + second_y), &high))
            return false;
        resolved.source_address = (uint16_t)(
            ((uint16_t)(uint8_t)(low + 0xa0u) << 8) | (high & 0xfcu));
        resolved.next_y = (uint8_t)(second_y + 1u);
        resolved.switch_mpr5 = true;
        resolved.mpr5_bank = (uint8_t)(bank_base + 0x0au + (high & 3u));
    }
    *result = resolved;
    return true;
}
