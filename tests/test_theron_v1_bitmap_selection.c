#include "theron_v1_bitmap_selection.h"

#include <assert.h>
#include <stddef.h>

int main(void)
{
    for (unsigned b1 = 0; b1 < 256; ++b1)
        for (unsigned ba = 0; ba < 256; ++ba)
            for (unsigned edge = 0; edge < 32; ++edge) {
                uint8_t ad = (edge & 1u) ? 8 : 7;
                uint8_t b8 = (edge & 2u) ? 255 : 0;
                uint8_t a7 = (edge & 4u) ? 0x80 : (edge & 8u) ? 1 : 0;
                TheronV1BitmapSelection r;
                assert(theron_v1_bitmap_select(b1, ba, ad, b8, a7, &r));
                bool latch = !(b1 || ba) && ad >= 8 && b8 >= 8;
                assert(r.write_a7 == latch);
                assert(r.a7 == (uint8_t)(a7 | (latch ? 1 : 0)));
                assert(r.action == (latch && a7 ? THERON_BITMAP_UPLOAD :
                                                       THERON_BITMAP_READBACK));
            }
    static const uint8_t left[] = {255,127,63,31,15,7,3,1};
    static const uint8_t right[] = {128,192,224,240,248,252,254,255};
    for (unsigned b1 = 0; b1 < 8; ++b1)
        for (unsigned ad = 0; ad < 256; ++ad) {
            TheronV1BitmapReadbackMask r;
            assert(theron_v1_bitmap_readback_mask(b1, ad, false, &r));
            unsigned index = (b1 + ad + 255u) & 255u;
            uint8_t expected = left[b1];
            if (index < 8) expected &= right[index];
            assert(r.a9 == expected && r.a8 == (uint8_t)(expected ^ 255u));
        }
    TheronV1BitmapReadbackMask mask = {1,2};
    assert(!theron_v1_bitmap_readback_mask(8, 0, false, &mask));
    assert(!theron_v1_bitmap_readback_mask(0, 0, true, &mask));
    assert(mask.a9 == 1 && mask.a8 == 2);
    assert(!theron_v1_bitmap_select(0, 0, 0, 0, 0, NULL));
    return 0;
}
