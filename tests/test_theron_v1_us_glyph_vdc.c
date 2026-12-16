#include "theron_v1_us_glyph_vdc.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>

typedef struct {
    uint16_t address[64], word[64];
    unsigned count;
} Writes;

static void observe(void *context, uint16_t address, uint16_t word)
{
    Writes *writes = context;
    assert(writes->count < 64);
    writes->address[writes->count] = address;
    writes->word[writes->count++] = word;
}

static void check(unsigned x, unsigned y, uint16_t base, uint16_t stride)
{
    Theron_V1_VdcDevice device;
    TheronV1UsGlyphPrepared glyph;
    TheronV1UsGlyphTileSpan spans[4];
    uint8_t expected[THERON_V1_VDC_VRAM_BYTES];
    Writes actual = {{0}, {0}, 0}, reference = {{0}, {0}, 0};
    theron_v1_vdc_device_init(&device);
    for (unsigned i = 0; i < sizeof device.vram; ++i)
        device.vram[i] = (uint8_t)(i * 43u + (i >> 7u));
    memcpy(expected, device.vram, sizeof expected);
    for (unsigned i = 0; i < 6; ++i) {
        glyph.main[i] = (uint8_t)(0xe3u + i * 19u);
        glyph.spill[i] = (uint8_t)(0x1du + i * 31u);
    }
    unsigned count = theron_v1_us_glyph_tile_plan((uint8_t)x, (uint8_t)y,
                                                    base, stride, spans);
    assert(count);
    for (unsigned i = 0; i < count; ++i) {
        uint16_t address = spans[i].word_address;
        uint8_t tile[32];
        assert(address <= THERON_V1_VDC_VRAM_WORDS - 16u);
        memcpy(tile, expected + 2u * address, 32);
        assert(theron_v1_us_glyph_composite(&glyph, &spans[i], 0x96, false, tile));
        for (unsigned j = 0; j < 16; ++j) {
            reference.address[reference.count] = (uint16_t)(address + j);
            reference.word[reference.count++] = (uint16_t)tile[2*j] |
                                                 ((uint16_t)tile[2*j+1] << 8);
        }
        memcpy(expected + 2u * address, tile, 32);
    }
    theron_v1_vdc_device_set_vwr_observer(&device, observe, &actual);
    assert(theron_v1_us_glyph_to_vdc(&device, &glyph, (uint8_t)x, (uint8_t)y,
                                     base, stride, 0x96, false));
    assert(!memcmp(expected, device.vram, sizeof expected));
    assert(actual.count == reference.count);
    assert(!memcmp(actual.address, reference.address, actual.count * sizeof(uint16_t)));
    assert(!memcmp(actual.word, reference.word, actual.count * sizeof(uint16_t)));
    assert(device.ports.selected == 2);
    assert(device.ports.registers[0] == (uint16_t)(spans[count-1].word_address + 16u));
    assert(device.ports.registers[1] == (uint16_t)(spans[count-1].word_address + 16u));
}

int main(void)
{
    for (unsigned x = 0; x < 8; ++x)
        for (unsigned y = 0; y < 8; ++y) {
            check(x, y, 0x100, 0x100);
            check(x, y, 0x100, 0);   /* upper/lower alias */
            check(x, y, 0x100, 8);   /* partially overlapping tiles */
        }
    check(0, 0, 0x7ff0, 0);
    Theron_V1_VdcDevice device, before;
    TheronV1UsGlyphPrepared glyph = {{0}, {0}};
    theron_v1_vdc_device_init(&device);
    before = device;
    assert(!theron_v1_us_glyph_to_vdc(&device, &glyph, 8, 0, 0, 0, 0, false));
    assert(!memcmp(&device, &before, sizeof device));
    assert(!theron_v1_us_glyph_to_vdc(&device, &glyph, 3, 0, 0x7ff0, 0, 0, false));
    assert(!memcmp(&device, &before, sizeof device));
    device.ports.registers[5] = 0x0800;
    before = device;
    assert(!theron_v1_us_glyph_to_vdc(&device, &glyph, 0, 0, 0, 0, 0, false));
    assert(!memcmp(&device, &before, sizeof device));
    assert(!theron_v1_us_glyph_to_vdc(NULL, &glyph, 0, 0, 0, 0, 0, false));
    puts("PASS: ordered US glyph VDC transfers");
    return 0;
}
