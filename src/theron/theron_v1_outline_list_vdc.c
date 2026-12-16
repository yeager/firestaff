#include "theron_v1_outline_list_vdc.h"

#include <string.h>

/* Match the bounded domain of outline_to_vdc before issuing any writes. */
static bool outline_record_fits(const TheronV1RectSurface *surface,
                                const uint8_t record[4])
{
    unsigned x1 = record[0], x2 = record[1];
    unsigned y1 = record[2], y2 = record[3];
    size_t last;
    if (x1 == 255u || x2 < x1 || y2 <= y1 || x2 - x1 == 255u ||
        x2 >= (unsigned)surface->row_stride_words / 2u) return false;
    last = (size_t)surface->base_word +
        (size_t)((x1 == x2 ? y2 - 1u : y2) / 8u) * surface->row_stride_words +
        (x2 / 8u) * 16u + 15u;
    return last < THERON_V1_VDC_VRAM_WORDS;
}

bool theron_v1_outline_list_to_vdc(Theron_V1_VdcDevice *device,
    const TheronV1RectSurface *surface, uint8_t color,
    const uint8_t *list, size_t length, size_t *consumed)
{
    size_t offset = 0;
    if (!device || !surface || !list || !surface->row_stride_words ||
        (surface->row_stride_words & 15u) ||
        (device->ports.registers[5] & 0x1800u)) return false;

    /* $BA58 reads x1 and tests $FF before reading the other three bytes.
     * Its Y index wraps after 256 bytes. */
    for (unsigned count = 0; count <= 63u; ++count) {
        if (offset >= length) return false;
        if (list[offset] == 255u) {
            uint8_t records[63u * 4u];
            /* The input may reside in VRAM. Preserve it across VWR writes. */
            memcpy(records, list, offset);
            for (size_t i = 0; i < offset; i += 4u)
                if (!theron_v1_outline_to_vdc(device, surface, color, records + i))
                    return false;
            if (consumed) *consumed = offset + 1u;
            return true;
        }
        if (count == 63u || length - offset < 4u ||
            !outline_record_fits(surface, list + offset)) return false;
        offset += 4u;
    }
    return false;
}
