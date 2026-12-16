#ifndef THERON_V1_VDC_BACKGROUND_H
#define THERON_V1_VDC_BACKGROUND_H

#include <stdbool.h>
#include <stdint.h>

/* Decode one HuC6270 background pixel from little-endian VRAM bytes.
 * bat_address is a word address, x/y are coordinates within its 8x8 tile.
 * A clear pixel returns palette index zero. Bit 11 marks an unmapped
 * background pattern. Invalid inputs leave the output unchanged. */
bool theron_v1_vdc_background_pixel(const uint8_t vram[65536],
                                     uint16_t bat_address, unsigned int x,
                                     unsigned int y, uint16_t *palette_index);

#endif
