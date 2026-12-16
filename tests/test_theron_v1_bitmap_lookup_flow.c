#include "theron_v1_bitmap_lookup_flow.h"

#include <assert.h>
#include <stddef.h>
#include <string.h>

typedef struct {
    uint8_t bytes[65536];
    uint16_t address[32], word[32];
    unsigned count;
} Fixture;

static Fixture f, before;
static Theron_V1_VdcDevice device, original;

static uint8_t read_byte(void *context, uint16_t address)
{
    return ((Fixture *)context)->bytes[address];
}

static void write_byte(void *context, uint16_t address, uint8_t value)
{
    ((Fixture *)context)->bytes[address] = value;
}

static void commit(void *context, uint16_t address, uint16_t word)
{
    Fixture *state = context;
    assert(state->count < 32);
    state->address[state->count] = address;
    state->word[state->count++] = word;
}

static uint16_t lookup_word(unsigned lo, unsigned hi)
{
    return (uint16_t)(f.bytes[0xa000u + f.bytes[lo]] |
        ((unsigned)f.bytes[0xa000u + f.bytes[hi]] << 8u));
}

int main(void)
{
    TheronV1BitmapBlockBus bus = {&f, read_byte, write_byte, NULL};
    for (unsigned rows = 0; rows <= 7; ++rows) {
        memset(&f, 0, sizeof f);
        theron_v1_vdc_device_init(&device);
        theron_v1_vdc_device_set_vwr_observer(&device, commit, &f);
        for (unsigned i = 0; i < 32; ++i) f.bytes[0x2062u+i] = (uint8_t)(i*11u+5u);
        for (unsigned i = 0; i < 256; ++i) f.bytes[0xa000u+i] = (uint8_t)(i*31u+9u);
        f.bytes[0x2092] = (uint8_t)rows;
        f.bytes[0x2021] = 0xfc;
        f.bytes[0x2022] = 0x12;
        f.bytes[0x2094] = 3;
        f.bytes[0x2020] = 0xc8;
        f.bytes[0x20a0] = 0xf0;
        f.bytes[0x20a1] = 0x30;
        f.bytes[0x2096] = 0xf0;
        uint16_t expected[32];
        unsigned count = 0;
        uint16_t start = (uint16_t)(0x1200u | ((0xfcu+rows)&255u));
        for (unsigned half = 0; half < 2; ++half)
            for (unsigned i = 0; i < 8u-rows; ++i)
                expected[count++] = lookup_word(0x2062u+16u*half+i,
                                                0x206au+16u*half+i);
        for (unsigned half = 0; half < 2; ++half)
            for (unsigned i = 8u-rows; i < 8; ++i)
                expected[count++] = lookup_word(0x2062u+16u*half+i,
                                                0x206au+16u*half+i);
        assert(theron_v1_bitmap_lookup_flow(&device, &bus, false));
        assert(f.count == count);
        unsigned n = 0;
        for (unsigned half = 0; half < 2; ++half)
            for (unsigned i = 0; i < 8u-rows; ++i, ++n) {
                uint16_t address = rows ?
                    (half ? (uint16_t)(0x1200u | (uint8_t)(start+8u)) : start) + i :
                    (uint16_t)(start + 8u*half + i);
                assert(f.address[n] == address && f.word[n] == expected[n]);
            }
        for (unsigned half = 0; half < 2; ++half)
            for (unsigned i = 0; i < rows; ++i, ++n) {
                assert(f.address[n] == (uint16_t)((half ? 0x1207u : 0x12ffu) + i));
                assert(f.word[n] == expected[n]);
            }
        assert(f.bytes[0x2020] == 0 && f.bytes[0x20a0] == 0xb8 &&
               f.bytes[0x20a1] == 0x31 && f.bytes[0x2021] == 0xec &&
               f.bytes[0x2022] == 0x12);
        assert(device.ports.selected == 2);
    }
    memset(&f, 0, sizeof f);
    theron_v1_vdc_device_init(&device);
    original = device; before = f;
    assert(!theron_v1_bitmap_lookup_flow(&device, &bus, true));
    assert(!memcmp(&device, &original, sizeof device) && !memcmp(&f, &before, sizeof f));
    f.bytes[0x209b] = 1; before = f;
    assert(!theron_v1_bitmap_lookup_flow(&device, &bus, false));
    assert(!memcmp(&device, &original, sizeof device) && !memcmp(&f, &before, sizeof f));
    f.bytes[0x209b] = 0; f.bytes[0x2092] = 8; before = f;
    assert(!theron_v1_bitmap_lookup_flow(&device, &bus, false));
    assert(!memcmp(&device, &original, sizeof device) && !memcmp(&f, &before, sizeof f));
    return 0;
}
