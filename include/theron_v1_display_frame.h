#ifndef THERON_V1_DISPLAY_FRAME_H
#define THERON_V1_DISPLAY_FRAME_H

#include "theron_v1_viewport_native_frame.h"

/* Publish a stable snapshot taken at the first active display scanline.
 * The caller owns the display clock and must establish that register and
 * VRAM contents remain stable for the frame. The active width, height and
 * initial scroll are read from HDR, VDR, BXR and BYR. Mid-frame changes
 * require scanline scheduling and are outside this helper. */
bool theron_vp_publish_native_display_start(Theron_V1_Viewport *viewport,
    const Theron_V1_VdcDevice *vdc, const TheronV1VcePalettePorts *vce);

#endif
