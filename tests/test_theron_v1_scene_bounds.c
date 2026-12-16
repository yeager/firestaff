#include "theron_v1_scene_bounds.h"

#include <assert.h>
#include <stdio.h>
#include <string.h>

static uint16_t polynomial(const uint8_t b[4])
{
    uint32_t sum = 0;
    for (unsigned i = 0; i < 4; ++i)
        sum += (uint32_t)(uint8_t)(b[i] - 0x41u) << (12u - 4u*i);
    return (uint16_t)sum;
}

int main(void)
{
    const uint8_t sample[3][4] = {{'A','A','K','P'}, {'A','F','N','M'}, {'A','A','D','C'}};
    const uint16_t expected[3] = {0x00af, 0x05dc, 0x0032};
    uint16_t value = 0;
    for (unsigned i = 0; i < 3; ++i) {
        assert(theron_v1_scene_bounds_decode(sample[i], &value));
        assert(value == expected[i]);
    }
    /* Include every possible byte in each position, including underflow. */
    for (unsigned pos = 0; pos < 4; ++pos) {
        for (unsigned byte = 0; byte < 256; ++byte) {
            uint8_t b[4] = {0x50, 0x00, 0xff, 0x40};
            b[pos] = (uint8_t)byte;
            assert(theron_v1_scene_bounds_decode(b, &value));
            assert(value == polynomial(b));
        }
    }
    value = 0xa55a;
    assert(!theron_v1_scene_bounds_decode(NULL, &value) && value == 0xa55a);
    assert(!theron_v1_scene_bounds_decode(sample[0], NULL));
    for (unsigned offset = 0; offset < 256; ++offset) {
        uint8_t table[300], reference[300];
        memset(table, 0xa5, sizeof table);
        memcpy(reference, table, sizeof table);
        assert(!theron_v1_scene_bounds_store(table, offset + 44u, offset, expected));
        assert(!memcmp(table, reference, sizeof table));
        for (unsigned i = 0; i < 3; ++i) {
            reference[offset+16*i] = reference[offset+16*i+8] = (uint8_t)expected[i];
            reference[offset+16*i+4] = reference[offset+16*i+12] = (uint8_t)(expected[i] >> 8);
        }
        assert(theron_v1_scene_bounds_store(table, offset + 45u, offset, expected));
        assert(!memcmp(table, reference, sizeof table));
    }
    puts("PASS: bounded source decode and destination layout");
    return 0;
}
