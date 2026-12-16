#include "theron_v1_bitmap_selection.h"

#include <stddef.h>

bool theron_v1_bitmap_select(uint8_t b1, uint8_t ba, uint8_t ad, uint8_t b8,
    uint8_t a7, TheronV1BitmapSelection *out)
{
    if (!out) return false;
    TheronV1BitmapSelection result = {THERON_BITMAP_READBACK, false, a7};
    if (!(b1 | ba) && ad >= 8u && b8 >= 8u) {
        result.write_a7 = true;
        result.a7 |= 1u;
        if (a7) result.action = THERON_BITMAP_UPLOAD;
    }
    *out = result;
    return true;
}

bool theron_v1_bitmap_readback_mask(uint8_t b1, uint8_t ad, bool decimal_mode,
    TheronV1BitmapReadbackMask *out)
{
    static const uint8_t left[8] = {0xff,0x7f,0x3f,0x1f,0x0f,0x07,0x03,0x01};
    static const uint8_t right[8] = {0x80,0xc0,0xe0,0xf0,0xf8,0xfc,0xfe,0xff};
    if (!out || b1 >= 8u || decimal_mode) return false;
    uint8_t mask = left[b1];
    uint8_t last = (uint8_t)(b1 + ad - 1u);
    if (last < 8u) mask &= right[last];
    TheronV1BitmapReadbackMask result = {mask, (uint8_t)~mask};
    *out = result;
    return true;
}
