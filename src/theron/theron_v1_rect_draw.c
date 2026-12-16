#include "theron_v1_rect_draw.h"

/* Theron JP track 02, bank $70, $B8C3/$B8DF: the $4842 table's
 * first byte is shifted four times, and bytes 2/3 form the word base.
 * $B9B9..$BA49 reads and writes 16 VDC words per 8x8 tile.
 * See docs/THERON_V1_RECT_DRAW.md for the source and capture boundaries. */
bool theron_v1_rect_surface_decode(const uint8_t entry[8],
                                  TheronV1RectSurface *surface)
{
    if (!entry || !surface || !entry[0])
        return false;
    surface->base_word = (uint16_t)(entry[2] | ((uint16_t)entry[3] << 8));
    surface->row_stride_words = (uint16_t)((uint16_t)entry[0] << 4);
    return true;
}

bool theron_v1_rect_draw(uint16_t *vram, size_t word_count,
                         const TheronV1RectSurface *surface,
                         const uint8_t descriptor[5])
{
    if (!vram || !surface || !descriptor || !surface->row_stride_words ||
        (surface->row_stride_words & 15u))
        return false;

    const unsigned color = descriptor[0];
    const unsigned x0 = descriptor[1], y0 = descriptor[2];
    const unsigned x1 = x0 + descriptor[3], y1 = y0 + descriptor[4];
    if (x0 == x1 || y0 == y1)
        return true;
    if (x1 > (unsigned)surface->row_stride_words / 2u)
        return false;

    /* $B8DF advances y tiles by the row stride and x tiles by 16 words.
     * Reject VDC wrapping and short buffers before the first write. */
    const size_t last = (size_t)surface->base_word +
        (size_t)((y1 - 1u) / 8u) * surface->row_stride_words +
        (size_t)((x1 - 1u) / 8u) * 16u + 15u;
    if (last >= 0x8000u || last >= word_count)
        return false;

    for (unsigned y = y0; y < y1; ++y) {
        const size_t row = (size_t)surface->base_word +
            (size_t)(y / 8u) * surface->row_stride_words + (y & 7u);
        for (unsigned x = x0; x < x1;) {
            const unsigned start = x & 7u;
            const unsigned length = (x1 - x < 8u - start) ? x1 - x : 8u - start;
            const unsigned end = start + length;
            /* $B991/$B999 masks select the inclusive pixel span. */
            const uint8_t mask = (uint8_t)((0xffu >> start) &
                                            (0xffu << (8u - end)));
            const size_t word = row + (size_t)(x / 8u) * 16u;
            for (unsigned pair = 0; pair < 2; ++pair) {
                const unsigned shift = pair * 2u;
                const uint16_t mask16 = (uint16_t)(mask | ((uint16_t)mask << 8));
                const uint16_t bits = (uint16_t)(
                    ((color & (1u << shift)) ? mask : 0u) |
                    (((color & (2u << shift)) ? mask : 0u) << 8));
                const size_t dst = word + pair * 8u;
                vram[dst] = (uint16_t)((vram[dst] & (uint16_t)~mask16) | bits);
            }
            x += length;
        }
    }
    return true;
}
