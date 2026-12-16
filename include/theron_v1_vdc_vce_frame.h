#ifndef THERON_V1_VDC_VCE_FRAME_H
#define THERON_V1_VDC_VCE_FRAME_H

#include "theron_v1_vdc_device.h"
#include "theron_v1_vce_palette_ports.h"

/* Render a stable VDC/VCE snapshot to 0xAARRGGBB pixels. The caller owns
 * timing and scroll. Stride and capacity are measured in pixels. */
bool theron_v1_vdc_vce_render_frame(const Theron_V1_VdcDevice *vdc,
    const TheronV1VcePalettePorts *vce, uint16_t scroll_x, uint16_t scroll_y,
    unsigned width, unsigned height, uint32_t *pixels, size_t stride,
    size_t pixel_count);

#endif
