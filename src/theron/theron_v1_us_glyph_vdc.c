#include "theron_v1_us_glyph_vdc.h"

static void load_address(Theron_V1_VdcDevice *device, uint8_t reg, uint16_t address)
{
    theron_v1_vdc_device_write(device, 0, reg, NULL);
    theron_v1_vdc_device_write(device, 2, (uint8_t)address, NULL);
    theron_v1_vdc_device_write(device, 3, (uint8_t)(address >> 8), NULL);
}

bool theron_v1_us_glyph_to_vdc(Theron_V1_VdcDevice *device,
    const TheronV1UsGlyphPrepared *glyph, uint8_t x, uint8_t y,
    uint16_t base_word, uint16_t row_stride, uint8_t color, bool preserve_mask)
{
    TheronV1UsGlyphTileSpan spans[THERON_V1_US_GLYPH_MAX_TILES];
    unsigned count;
    if (!device || !glyph || (device->ports.registers[5] & 0x1800u)) return false;
    count = theron_v1_us_glyph_tile_plan(x, y, base_word, row_stride, spans);
    if (!count) return false;
    for (unsigned i = 0; i < count; ++i)
        if (spans[i].word_address > THERON_V1_VDC_VRAM_WORDS - 16u)
            return false;

    for (unsigned i = 0; i < count; ++i) {
        uint8_t tile[THERON_V1_US_GLYPH_TILE_BYTES];
        uint16_t address = spans[i].word_address;
        /* $A1F6: select MARR, then VRR and TAI 32 port bytes. */
        load_address(device, 1, address);
        theron_v1_vdc_device_write(device, 0, 2, NULL);
        for (unsigned j = 0; j < sizeof tile; ++j)
            if (!theron_v1_vdc_device_read_vrr(device, (uint8_t)(2u + (j & 1u)),
                                               &tile[j])) return false;
        if (!theron_v1_us_glyph_composite(glyph, &spans[i], color, preserve_mask, tile))
            return false;
        /* $A25F: select MAWR, then VWR and TIA 32 port bytes. */
        load_address(device, 0, address);
        theron_v1_vdc_device_write(device, 0, 2, NULL);
        for (unsigned j = 0; j < sizeof tile; ++j)
            theron_v1_vdc_device_write(device, (uint8_t)(2u + (j & 1u)), tile[j], NULL);
    }
    return true;
}
