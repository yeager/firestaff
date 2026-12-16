#include "theron_v1_bitmap_destination.h"

#include <assert.h>
#include <stddef.h>
#include <string.h>

/* Bytewise reference for the source ADC/STA/INC sequence. */
static void add_byte(uint8_t *lo, uint8_t *hi, uint8_t a, uint8_t b)
{
    unsigned v = *lo + a;
    *lo = (uint8_t)v;
    *hi = (uint8_t)(*hi + b + (v >> 8));
}

int main(void)
{
    for (unsigned n = 0; n < 256; ++n) {
        uint8_t entry[4] = {(uint8_t)n, 0xA5,
            (uint8_t)(n * 17u + 13u), (uint8_t)(255u - n)};
        uint8_t delta_lo = 0, delta_hi = 0, v = entry[0];
        for (unsigned i = 0; i < 4; ++i) {
            unsigned carry = v >> 7;
            v = (uint8_t)(v << 1);
            delta_hi = (uint8_t)((delta_hi << 1) | carry);
        }
        delta_lo = v;
        for (unsigned row = 0; row < 256; ++row)
            for (unsigned column = 0; column < 256; ++column) {
                TheronV1BitmapDestination result;
                assert(theron_v1_bitmap_destination((uint8_t)n, (uint8_t)row,
                    (uint8_t)column, entry, false, &result));
                uint8_t lo = entry[2], hi = entry[3];
                for (unsigned i = 0; i < (row >> 3); ++i)
                    add_byte(&lo, &hi, delta_lo, delta_hi);
                assert(result.base == (uint16_t)(lo | ((unsigned)hi << 8)));
                for (unsigned i = 0; i < (column >> 3); ++i)
                    add_byte(&lo, &hi, 0x10, 0);
                assert(result.destination == (uint16_t)(lo | ((unsigned)hi << 8)));
                assert(result.delta == (uint16_t)(delta_lo | ((unsigned)delta_hi << 8)));
                assert(result.table_index == (uint8_t)(n << 3));
                assert(result.ba_remainder == (row & 7));
                assert(result.bb_remainder == (column & 7));
            }
    }
    TheronV1BitmapDestination result, previous;
    memset(&result, 0xA5, sizeof result);
    memcpy(&previous, &result, sizeof result);
    const uint8_t entry[4] = {0};
    assert(!theron_v1_bitmap_destination(0, 0, 0, entry, true, &result));
    assert(!theron_v1_bitmap_destination(0, 0, 0, NULL, false, &result));
    assert(!theron_v1_bitmap_destination(0, 0, 0, entry, false, NULL));
    assert(!memcmp(&result, &previous, sizeof result));
    return 0;
}
