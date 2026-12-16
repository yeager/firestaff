#include "theron_v1_scene_case1_vdc.h"

#include <assert.h>
#include <stdio.h>
#include <string.h>

typedef struct { uint16_t address, word; } Commit;
static Theron_V1_VdcDevice device, before;
static uint16_t words[32768];
static Commit expected[8192];
static size_t count, seen;

/* Independent pixel oracle. The bridge writes each touched 8x8 tile as
 * sixteen consecutive VDC words after applying the command's pixel mask. */
static void rectangle(unsigned base, unsigned stride, unsigned color,
                      unsigned x, unsigned y, unsigned width, unsigned height)
{
    for (unsigned ty = y / 8; ty <= (y + height - 1) / 8; ++ty) {
        for (unsigned tx = x / 8; tx <= (x + width - 1) / 8; ++tx) {
            unsigned tile = base + ty * stride + tx * 16;
            for (unsigned py = ty * 8; py < ty * 8 + 8; ++py) {
                for (unsigned px = tx * 8; px < tx * 8 + 8; ++px) {
                    if (px < x || px >= x + width || py < y || py >= y + height)
                        continue;
                    unsigned bit = 7 - (px & 7);
                    for (unsigned plane = 0; plane < 4; ++plane) {
                        unsigned dst = tile + (py & 7) + (plane / 2) * 8;
                        unsigned shift = bit + (plane & 1) * 8;
                        words[dst] = (uint16_t)((words[dst] & ~(1u << shift)) |
                                      (((color >> plane) & 1u) << shift));
                    }
                }
            }
            for (unsigned i = 0; i < 16; ++i) {
                assert(count < sizeof expected / sizeof expected[0]);
                expected[count++] = (Commit){(uint16_t)(tile + i), words[tile + i]};
            }
        }
    }
}

static void outline(unsigned base, unsigned stride, unsigned color,
                    unsigned x1, unsigned x2, unsigned y1, unsigned y2)
{
    rectangle(base, stride, color, x1, y1, x2 - x1 + 1, 1);
    rectangle(base, stride, color, x1, y2, x2 - x1 + 1, 1);
    rectangle(base, stride, color, x1, y1, 1, y2 - y1);
    rectangle(base, stride, color, x2, y1, 1, y2 - y1);
}

static void observe(void *context, uint16_t address, uint16_t word)
{
    (void)context;
    assert(seen < count);
    assert(expected[seen].address == address);
    assert(expected[seen].word == word);
    ++seen;
}

int main(void)
{
    uint8_t surfaces[8][8] = {{0}};
    surfaces[3][0] = 9; surfaces[3][2] = 0; surfaces[3][3] = 0x48;
    surfaces[4][0] = 10; surfaces[4][2] = 0; surfaces[4][3] = 0x54;
    for (unsigned stage = 0; stage < 2; ++stage) {
        unsigned base = stage ? 0x5400 : 0x4800;
        unsigned stride = stage ? 160 : 144;
        theron_v1_vdc_device_init(&device);
        for (unsigned i = 0; i < 32768; ++i) {
            words[i] = (uint16_t)(i * 193u + stage * 7919u);
            device.vram[2*i] = (uint8_t)words[i];
            device.vram[2*i+1] = (uint8_t)(words[i] >> 8);
        }
        count = seen = 0;
        rectangle(base, stride, 1, 0, 0, 0x46, 0x1d);
        outline(base, stride, 2, 2, 0x14, 9, 0x1a);
        outline(base, stride, stage ? 8 : 2, 0x16, 0x28, 9, 0x1a);
        theron_v1_vdc_device_set_vwr_observer(&device, observe, NULL);
        assert(theron_v1_scene_case1_to_vdc(&device, 0x5f, 0xaf, stage, 2, 2,
                                           (const uint8_t (*)[8])surfaces, 8));
        assert(seen == count);
        for (unsigned i = 0; i < 32768; ++i)
            assert(words[i] == (uint16_t)(device.vram[2*i] |
                                          ((uint16_t)device.vram[2*i+1] << 8)));
    }
    count = seen = 0;
    before = device;
    assert(!theron_v1_scene_case1_to_vdc(&device, 0x0f, 1, 0, 2, 2,
                                          (const uint8_t (*)[8])surfaces, 8));
    assert(!theron_v1_scene_case1_to_vdc(&device, 0x10, 0, 0, 2, 2,
                                          (const uint8_t (*)[8])surfaces, 8));
    assert(!theron_v1_scene_case1_to_vdc(&device, 0x10, 1, 0, 2, 2,
                                          (const uint8_t (*)[8])surfaces, 3));
    assert(!memcmp(&before, &device, sizeof device) && seen == 0);
    surfaces[3][0] = 8; /* Too narrow for the rectangle. */
    assert(!theron_v1_scene_case1_to_vdc(&device, 0x10, 1, 0, 2, 2,
                                          (const uint8_t (*)[8])surfaces, 8));
    surfaces[3][0] = 9; surfaces[3][2] = 0xf0; surfaces[3][3] = 0x7f;
    assert(!theron_v1_scene_case1_to_vdc(&device, 0x10, 1, 0, 2, 2,
                                          (const uint8_t (*)[8])surfaces, 8));
    assert(!memcmp(&before, &device, sizeof device) && seen == 0);
    surfaces[3][2] = 0; surfaces[3][3] = 0x48;
    device.ports.registers[5] = 0x0800;
    before = device;
    assert(!theron_v1_scene_case1_to_vdc(&device, 0x10, 1, 0, 2, 2,
                                          (const uint8_t (*)[8])surfaces, 8));
    assert(!memcmp(&before, &device, sizeof device) && seen == 0);
    puts("PASS: case 1 source command order through native VWR");
    return 0;
}
