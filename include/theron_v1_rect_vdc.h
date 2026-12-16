#ifndef THERON_V1_RECT_VDC_H
#define THERON_V1_RECT_VDC_H

#include "theron_v1_rect_draw.h"
#include "theron_v1_vdc_device.h"

/* Draw the source rectangle into native VRAM using VWR port writes.
 * Requires the one-word VDC increment. Invalid ranges leave the device
 * unchanged. VRR read timing and MARR side effects remain caller-owned. */
bool theron_v1_rect_draw_to_vdc(Theron_V1_VdcDevice *device,
    const TheronV1RectSurface *surface, const uint8_t descriptor[5]);

#endif
