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

#endif
