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
