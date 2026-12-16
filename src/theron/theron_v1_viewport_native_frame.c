#include "theron_v1_viewport_native_frame.h"

#include <stdlib.h>

bool theron_vp_publish_native_frame(Theron_V1_Viewport *vp,
    const Theron_V1_VdcDevice *vdc, const TheronV1VcePalettePorts *vce,
    uint16_t scroll_x, uint16_t scroll_y, unsigned width, unsigned height)
{
    if (!vp || !vp->initialized || !vp->fb.data || vp->vram_trace_loaded ||
        !vdc || !vce || !width || width > 1024u || !height || height > 1024u)
        return false;
    size_t count = (size_t)width * height;
    uint16_t *source = malloc(count * sizeof(*source));
    uint8_t *indexed = malloc(count);
    TheronV1HostPalette palette;
    if (!source || !indexed ||
        !theron_v1_vdc_device_render_frame(vdc, scroll_x, scroll_y,
                                            width, height, source, width, count) ||
        !theron_v1_vce_compact_frame(vce, source, count, indexed, &palette)) {
        free(source);
        free(indexed);
        return false;
    }
    free(source);
    /* Commit only after the complete frame and palette have been validated. */
    free(vp->fb.data);
    vp->fb.data = indexed;
    vp->fb.w = (int)width;
    vp->fb.h = (int)height;
    vp->fb.stride = (int)width;
    vp->host_palette_source_count = (uint16_t)palette.count;
    for (size_t i = 0; i < THERON_V1_VCE_COLORS; ++i) {
        vp->palette.entries[i].bgr333 = vce->colors[i] & 0x1ffu;
        vp->palette.entries[i].rgba = tqr_bgr333_to_rgba(vce->colors[i]);
    }
    for (size_t i = 0; i < palette.count; ++i)
        vp->host_palette_source_indices[i] = palette.source_indices[i];
    vp->native_vdc_frame_ready = 1;
    return true;
}
