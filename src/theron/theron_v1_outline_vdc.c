#include "theron_v1_outline_vdc.h"

bool theron_v1_outline_to_vdc(Theron_V1_VdcDevice *device,
    const TheronV1RectSurface *surface, uint8_t color, const uint8_t record[4])
{
    unsigned x1, x2, y1, y2, last_y;
    size_t last;
    if (!device || !surface || !record || !surface->row_stride_words ||
        (surface->row_stride_words & 15u) ||
        (device->ports.registers[5] & 0x1800u)) return false;
    x1 = record[0]; x2 = record[1]; y1 = record[2]; y2 = record[3];
    if (x1 == 255u || x2 < x1 || y2 <= y1 || x2 - x1 == 255u ||
        x2 >= (unsigned)surface->row_stride_words / 2u) return false;
    last_y = x1 == x2 ? y2 - 1u : y2;
    last = (size_t)surface->base_word + (last_y / 8u) *
        (size_t)surface->row_stride_words + (x2 / 8u) * 16u + 15u;
    if (last >= THERON_V1_VDC_VRAM_WORDS) return false;

    /* $BA72 draws top and bottom, then $BA94 draws left and right
     * through $BB5D. Vertical spans exclude the bottom endpoint. */
    if (x1 != x2) {
        const uint8_t top[5] = {color, x1, y1, x2 - x1 + 1u, 1};
        const uint8_t bottom[5] = {color, x1, y2, x2 - x1 + 1u, 1};
        if (!theron_v1_rect_draw_to_vdc(device, surface, top) ||
            !theron_v1_rect_draw_to_vdc(device, surface, bottom)) return false;
    }
    const uint8_t left[5] = {color, x1, y1, 1, y2 - y1};
    if (!theron_v1_rect_draw_to_vdc(device, surface, left)) return false;
    if (x1 != x2) {
        const uint8_t right[5] = {color, x2, y1, 1, y2 - y1};
        if (!theron_v1_rect_draw_to_vdc(device, surface, right)) return false;
    }
    return true;
}
