#ifndef THERON_V1_OUTLINE_VDC_H
#define THERON_V1_OUTLINE_VDC_H

#include "theron_v1_outline_draw.h"
#include "theron_v1_rect_vdc.h"

/* Draw one ordered source outline through VWR in source segment order.
 * Requires the one-word VDC increment. Invalid input leaves the device unchanged. */
bool theron_v1_outline_to_vdc(Theron_V1_VdcDevice *device,
    const TheronV1RectSurface *surface, uint8_t color, const uint8_t record[4]);

#endif
