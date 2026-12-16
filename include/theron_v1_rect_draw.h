#ifndef THERON_V1_RECT_DRAW_H
#define THERON_V1_RECT_DRAW_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

/* HuC6270 VRAM addresses are in 16-bit words. */
typedef struct {
    uint16_t base_word;
    uint16_t row_stride_words;
} TheronV1RectSurface;

/* Decode the first four bytes of the $4842 surface table entry. */
bool theron_v1_rect_surface_decode(const uint8_t entry[8],
                                  TheronV1RectSurface *surface);

/* $B920 inline bytes are color, x, y, width, height. Writes four planar
 * bits per pixel into a caller-owned VDC word array. Rejects rectangles
 * outside the supplied storage or surface row before changing any word. */
bool theron_v1_rect_draw(uint16_t *vram, size_t word_count,
                         const TheronV1RectSurface *surface,
                         const uint8_t descriptor[5]);

#endif
