#ifndef THERON_V1_VRR_MASK_VDC_H
#define THERON_V1_VRR_MASK_VDC_H

#include "theron_v1_vdc_device.h"
#include "theron_v1_vrr_mask_source.h"

/* Project $B9B9-$BA03 using the caller's $20B4 word address and
 * precomputed $BA/$B8/$A9/$B7. Requires a one-word VDC increment.
 * Invalid inputs leave the device unchanged. CPU timing remains caller-owned. */
bool theron_v1_vrr_mask_to_vdc(Theron_V1_VdcDevice *device, uint16_t address,
    uint8_t first_row, uint8_t height, uint8_t mask, uint8_t control);

#endif
