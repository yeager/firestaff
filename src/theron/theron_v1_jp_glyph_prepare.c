#include "theron_v1_jp_glyph_prepare.h"

uint8_t theron_v1_jp_glyph_prepare(uint8_t rows[THERON_V1_JP_GLYPH_BYTES],
                                  bool fixed)
{
    uint16_t occupied = 0;
    unsigned width = 0;
    if (!rows) return 0;
    if (fixed) return 16;

    for (unsigned i = 0; i < 32; i += 2)
        occupied |= (uint16_t)(((uint16_t)rows[i] << 8) | rows[i + 1]);
    if (!occupied) return 4;

    while (!(occupied & 0x8000u)) {
        occupied = (uint16_t)(occupied << 1);
        for (unsigned i = 0; i < 32; i += 2) {
            uint16_t row = (uint16_t)(((uint16_t)rows[i] << 8) | rows[i + 1]);
            row = (uint16_t)(row << 1);
            rows[i] = (uint8_t)(row >> 8);
            rows[i + 1] = (uint8_t)row;
        }
    }
    while (occupied) {
        ++width;
        occupied = (uint16_t)(occupied << 1);
    }
    return (uint8_t)(width < 16 ? width + 1 : 16);
}
