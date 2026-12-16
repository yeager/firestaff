#include "theron_v1_rect_vdc.h"

#include <stddef.h>

bool theron_v1_rect_draw_to_vdc(Theron_V1_VdcDevice *device,
    const TheronV1RectSurface *surface, const uint8_t descriptor[5])
{
    unsigned x0, y0, x1, y1;
    size_t last;
    const TheronV1RectSurface tile_surface = {0, 16};
    if (!device || !surface || !descriptor || !surface->row_stride_words ||
        (surface->row_stride_words & 15u) ||
        (device->ports.registers[5] & 0x1800u)) return false;
    x0 = descriptor[1]; y0 = descriptor[2];
    x1 = x0 + descriptor[3]; y1 = y0 + descriptor[4];
    if (x0 == x1 || y0 == y1) return true;
    if (x1 > (unsigned)surface->row_stride_words / 2u) return false;
    last = (size_t)surface->base_word + ((y1 - 1u) / 8u) * (size_t)surface->row_stride_words +
           ((x1 - 1u) / 8u) * 16u + 15u;
    if (last >= THERON_V1_VDC_VRAM_WORDS) return false;

    for (unsigned ty = y0 / 8u; ty <= (y1 - 1u) / 8u; ++ty) {
        for (unsigned tx = x0 / 8u; tx <= (x1 - 1u) / 8u; ++tx) {
            uint16_t tile[16];
            unsigned left = x0 > tx * 8u ? x0 : tx * 8u;
            unsigned top = y0 > ty * 8u ? y0 : ty * 8u;
            unsigned right = x1 < tx * 8u + 8u ? x1 : tx * 8u + 8u;
            unsigned bottom = y1 < ty * 8u + 8u ? y1 : ty * 8u + 8u;
            uint8_t local[5] = {descriptor[0], (uint8_t)(left & 7u),
                (uint8_t)(top & 7u), (uint8_t)(right - left), (uint8_t)(bottom - top)};
            size_t base = (size_t)surface->base_word + ty * (size_t)surface->row_stride_words + tx * 16u;
            for (unsigned i = 0; i < 16; ++i)
                tile[i] = (uint16_t)device->vram[2u * (base + i)] |
                          ((uint16_t)device->vram[2u * (base + i) + 1u] << 8u);
            if (!theron_v1_rect_draw(tile, 16, &tile_surface, local)) return false;
            theron_v1_vdc_device_write(device, 0, 0, NULL);
            theron_v1_vdc_device_write(device, 2, (uint8_t)base, NULL);
            theron_v1_vdc_device_write(device, 3, (uint8_t)(base >> 8u), NULL);
            theron_v1_vdc_device_write(device, 0, 2, NULL);
            for (unsigned i = 0; i < 16; ++i) {
                theron_v1_vdc_device_write(device, 2, (uint8_t)tile[i], NULL);
                theron_v1_vdc_device_write(device, 3, (uint8_t)(tile[i] >> 8u), NULL);
            }
        }
    }
    return true;
}
