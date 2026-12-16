#include "theron_v1_vdc_vce_frame.h"
#include "theron_v1_palette.h"

bool theron_v1_vdc_vce_render_frame(const Theron_V1_VdcDevice *vdc,
    const TheronV1VcePalettePorts *vce, uint16_t scroll_x, uint16_t scroll_y,
    unsigned width, unsigned height, uint32_t *pixels, size_t stride,
    size_t pixel_count) {
    uint16_t line[1024];
    uint32_t colors[THERON_V1_VCE_COLORS];
    if (!vdc || !vce || !pixels || !width || width > 1024u || !height ||
        height > 1024u || stride < width || pixel_count < width ||
        (size_t)(height - 1u) > (pixel_count - width) / stride)
        return false;
    for (size_t i = 0; i < THERON_V1_VCE_COLORS; ++i)
        colors[i] = tqr_bgr333_to_rgba(vce->colors[i]);
    for (unsigned y = 0; y < height; ++y) {
        if (!theron_v1_vdc_device_render_line(vdc, y, scroll_x, scroll_y,
                                              width, line))
            return false;
        for (unsigned x = 0; x < width; ++x)
            pixels[(size_t)y * stride + x] = colors[line[x] & 0x1ffu];
    }
    return true;
}

bool theron_v1_vce_compact_frame(const TheronV1VcePalettePorts *vce,
    const uint16_t *source, size_t count, uint8_t *indexed,
    TheronV1HostPalette *palette) {
    uint16_t lookup[THERON_V1_VCE_COLORS];
    TheronV1HostPalette result = {0};
    if (!vce || !source || !count || !indexed || !palette) return false;
    for (size_t i = 0; i < THERON_V1_VCE_COLORS; ++i) lookup[i] = 0xffffu;
    /* Discover all source entries before changing either output. */
    for (size_t i = 0; i < count; ++i) {
        uint16_t index = source[i];
        if (index >= THERON_V1_VCE_COLORS) return false;
        if (lookup[index] == 0xffffu) {
            if (result.count == THERON_V1_HOST_PALETTE_COLORS) return false;
            lookup[index] = (uint16_t)result.count;
            result.source_indices[result.count] = index;
            result.rgba[result.count] = tqr_bgr333_to_rgba(vce->colors[index]);
            ++result.count;
        }
    }
    for (size_t i = 0; i < count; ++i) indexed[i] = (uint8_t)lookup[source[i]];
    *palette = result;
    return true;
}
