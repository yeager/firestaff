#ifndef THERON_V1_VDC_SPRITES_H
#define THERON_V1_VDC_SPRITES_H

#include <stdbool.h>
#include <stdint.h>

/* Composite one HuC6270 sprite scanline over background palette indices.
 * SAT contains 64 little-endian eight-byte entries. Width is at most 1024.
 * A clear sprite leaves the background untouched. Invalid inputs leave it
 * unchanged. The caller owns display enable and scanline scheduling. */
bool theron_v1_vdc_sprite_scanline(const uint8_t vram[65536],
    const uint8_t sat[512], uint16_t mwr, unsigned int y,
    unsigned int width, uint16_t *background);

#endif
