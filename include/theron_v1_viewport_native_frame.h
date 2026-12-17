#ifndef THERON_V1_VIEWPORT_NATIVE_FRAME_H
#define THERON_V1_VIEWPORT_NATIVE_FRAME_H

#include "theron_v1_viewport.h"
#include "theron_v1_vdc_vce_frame.h"

/* Publish a stable native VDC/VCE snapshot to the host viewport. The caller
 * owns scene selection, device updates, scroll and display timing. Captured
 * viewports retain their separate ownership. Failure leaves vp unchanged. */
bool theron_vp_publish_native_frame(Theron_V1_Viewport *vp,
    const Theron_V1_VdcDevice *vdc, const TheronV1VcePalettePorts *vce,
    uint16_t scroll_x, uint16_t scroll_y, unsigned width, unsigned height);

/* Publish a completed RGBA scanout using exact PCE colors. Different lines
 * may use different VCE palettes. At most 256 distinct colors can be handed
 * to the indexed host; invalid colors or excess colors leave vp unchanged.
 * Palette indices in this route identify BGR333 colors, not VCE addresses.
 * The caller owns scan timing and synchronization. */
bool theron_vp_publish_native_scanout(Theron_V1_Viewport *vp,
    const uint32_t *rgba, size_t stride, size_t capacity,
    unsigned width, unsigned height);

/* Bind a successfully published cold scene to its live world pose. */
void theron_vp_bind_native_cold_pose(Theron_V1_Viewport *,const Theron_V1_World *);
/* Unbound native frames retain their independent producer's contract. */
bool theron_vp_native_cold_pose_current(const Theron_V1_Viewport *,
    const Theron_V1_World *);

#endif
