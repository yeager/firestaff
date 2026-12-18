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

/* Incremental RGBA scanout into caller-owned staging storage. Initialize
 * the state to zero. The caller supplies live device/palette state at each
 * active line's draw boundary and publishes only after finish succeeds.
 * Background Y is the live row offset, including any source-side advance.
 * This API does not advance clocks, run CPU work or deliver interrupts. */
typedef struct {
    uint32_t *pixels;
    size_t stride, capacity;
    unsigned width, height, next_line;
    bool active, finished;
} TheronV1VceScanFrame;

bool theron_v1_vce_scan_begin(TheronV1VceScanFrame *frame, uint32_t *pixels,
    size_t stride, size_t capacity, unsigned width, unsigned height);
/* PCE Fast default color map. Bit 7 strips colorburst. */
uint32_t theron_v1_vce_color_rgba(uint16_t color, uint8_t control);
/* Sample the live VCE control at this line's draw boundary. */
/* PCE Fast DrawOverscan emits VCE $100 during latched burst mode. */
bool theron_v1_vce_scan_overscan_line(TheronV1VceScanFrame *frame,
    const TheronV1VcePalettePorts *vce, uint8_t control);
bool theron_v1_vce_scan_line_control(TheronV1VceScanFrame *frame,
    const Theron_V1_VdcDevice *vdc, const TheronV1VcePalettePorts *vce,
    uint16_t background_x, uint16_t background_y, uint8_t control);
/* Color-mode convenience API for callers without live VCE control. */
bool theron_v1_vce_scan_line(TheronV1VceScanFrame *frame,
    const Theron_V1_VdcDevice *vdc, const TheronV1VcePalettePorts *vce,
    uint16_t background_x, uint16_t background_y);
bool theron_v1_vce_scan_finish(TheronV1VceScanFrame *frame);
/* Finish a complete scan, then copy it to a separate host RGBA buffer.
 * Invalid or incomplete frames leave the destination untouched. A successful
 * publish consumes the finished frame. The caller synchronizes destination
 * access and exposes it after this call returns. */
bool theron_v1_vce_scan_publish(TheronV1VceScanFrame *frame, uint32_t *destination,
    size_t stride, size_t capacity);

/* Discard incomplete staging output before reusing the state. */
void theron_v1_vce_scan_abort(TheronV1VceScanFrame *frame);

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
