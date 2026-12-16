#include "theron_v1_vdc_background.h"

bool theron_v1_vdc_background_pixel(const uint8_t vram[65536],
                                     uint16_t bat_address, unsigned int x,
                                     unsigned int y, uint16_t *palette_index) {
    unsigned int bat, offset, bit, pixel;
    if (!vram || !palette_index || bat_address >= 32768u || x >= 8u || y >= 8u)
        return false;
    bat = (unsigned int)vram[2u * bat_address] |
          ((unsigned int)vram[2u * bat_address + 1u] << 8u);
    if (bat & 0x0800u) return false;
    /* HuC6270 patterns contain interleaved plane pairs in two 16-byte
     * halves. The leftmost pixel is bit 7 of each row byte. */
    offset = (bat & 0x07ffu) * 32u + y * 2u;
    bit = 7u - x;
    pixel = ((vram[offset] >> bit) & 1u) |
            (((vram[offset + 1u] >> bit) & 1u) << 1u) |
            (((vram[offset + 16u] >> bit) & 1u) << 2u) |
            (((vram[offset + 17u] >> bit) & 1u) << 3u);
    *palette_index = (uint16_t)(pixel ? ((bat >> 12u) << 4u) | pixel : 0u);
    return true;
}
