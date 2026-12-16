#include "theron_v1_outline_draw.h"

/* JP Track 02 bank $70, $BA4A..$BAE4 and $BB5D..$BBBF.
 * Horizontal endpoints are inclusive. Vertical segments stop before y2.
 * The $FF list terminator and caller's bank/register state are handled outside
 * this primitive. See docs/THERON_V1_OUTLINE_DRAW.md. */
bool theron_v1_outline_draw(uint16_t *vram, size_t word_count,
                            const TheronV1RectSurface *surface, uint8_t color,
                            const uint8_t record[4])
{
    if (!vram || !surface || !record || !surface->row_stride_words ||
        (surface->row_stride_words & 15u))
        return false;

    const unsigned x1 = record[0], x2 = record[1];
    const unsigned y1 = record[2], y2 = record[3];
    /* The original byte arithmetic wraps for reversed or oversized spans.
     * Those cases are outside this bounded operation. */
    if (x1 == 255u || x2 < x1 || y2 <= y1 || x2 - x1 == 255u)
        return false;
    const unsigned last_y = x1 == x2 ? y2 - 1u : y2;
    if (x2 >= (unsigned)surface->row_stride_words / 2u)
        return false;
    const size_t last = (size_t)surface->base_word +
        (size_t)(last_y / 8u) * surface->row_stride_words +
        (size_t)(x2 / 8u) * 16u + 15u;
    if (last >= 0x8000u || last >= word_count)
        return false;

    if (x1 != x2) {
        const uint8_t top[5] = {color, x1, y1, x2 - x1 + 1u, 1};
        const uint8_t bottom[5] = {color, x1, y2, x2 - x1 + 1u, 1};
        if (!theron_v1_rect_draw(vram, word_count, surface, top) ||
            !theron_v1_rect_draw(vram, word_count, surface, bottom))
            return false;
    }
    const uint8_t left[5] = {color, x1, y1, 1, y2 - y1};
    if (!theron_v1_rect_draw(vram, word_count, surface, left))
        return false;
    if (x1 != x2) {
        const uint8_t right[5] = {color, x2, y1, 1, y2 - y1};
        if (!theron_v1_rect_draw(vram, word_count, surface, right))
            return false;
    }
    return true;
}
