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

#define THERON_V1_HOST_PALETTE_COLORS 256u

typedef struct {
    size_t count;
    uint16_t source_indices[THERON_V1_HOST_PALETTE_COLORS];
    uint32_t rgba[THERON_V1_HOST_PALETTE_COLORS];
} TheronV1HostPalette;

/* Remap a contiguous frame of 9-bit VCE indices to an 8-bit host frame.
 * Palette entries retain first-use order and source identity. The caller
 * supplies non-overlapping storage. Invalid indices or more than 256 source
 * entries leave the output frame and palette unchanged. */
bool theron_v1_vce_compact_frame(const TheronV1VcePalettePorts *vce,
    const uint16_t *source, size_t count, uint8_t *indexed,
    TheronV1HostPalette *palette);

#endif
