#include "theron_v1_scene_case0.h"
#include <assert.h>
#include <string.h>

static Theron_V1_VdcDevice device, before;
static uint8_t expected[65536];
static unsigned writes;

static void observe(void *context, uint16_t address, uint16_t word)
{
    (void)context;
    unsigned tile = writes / 16u;
    unsigned expected_address = 0x4800u + (tile / 9u) * 144u +
                                (tile % 9u) * 16u + writes % 16u;
    assert(address == expected_address);
    assert(word == (uint16_t)(expected[2u * address] |
                              ((uint16_t)expected[2u * address + 1u] << 8)));
    ++writes;
}

int main(void)
{
    uint8_t surfaces[8][8] = {{0}};
    surfaces[3][0] = 9;
    surfaces[3][2] = 0;
    surfaces[3][3] = 0x48;
    theron_v1_vdc_device_init(&device);
    for (unsigned i = 0; i < sizeof device.vram; ++i)
        device.vram[i] = expected[i] = (uint8_t)(i * 193u + 17u);
    /* Independent four-plane pixel oracle for the 72x29 clear rectangle. */
    for (unsigned y = 0; y < 29; ++y)
        for (unsigned x = 0; x < 72; ++x)
            for (unsigned plane = 0; plane < 4; ++plane) {
                unsigned word = 0x4800u + (y / 8u) * 144u +
                    (x / 8u) * 16u + (y & 7u) + (plane / 2u) * 8u;
                unsigned byte = 2u * word + (plane & 1u);
                expected[byte] &= (uint8_t)~(1u << (7u - (x & 7u)));
            }
    theron_v1_vdc_device_set_vwr_observer(&device, observe, 0);
    assert(theron_v1_scene_case0_to_vdc(&device, 0, 1,
                                        (const uint8_t (*)[8])surfaces, 8));
    assert(writes == 9u * 4u * 16u);
    assert(!memcmp(device.vram, expected, sizeof expected));
    writes = 0;
    before = device;
    assert(!theron_v1_scene_case0_to_vdc(&device, 1, 1,
                                         (const uint8_t (*)[8])surfaces, 8));
    assert(!theron_v1_scene_case0_to_vdc(&device, 0, 1,
                                         (const uint8_t (*)[8])surfaces, 3));
    surfaces[3][0] = 8;
    assert(!theron_v1_scene_case0_to_vdc(&device, 0, 1,
                                         (const uint8_t (*)[8])surfaces, 8));
    surfaces[3][0] = 9;
    surfaces[3][2] = 0xf0;
    surfaces[3][3] = 0x7f;
    assert(!theron_v1_scene_case0_to_vdc(&device, 0, 1,
                                         (const uint8_t (*)[8])surfaces, 8));
    assert(!memcmp(&before, &device, sizeof device) && writes == 0);
    return 0;
}
