#ifndef THERON_V1_BITMAP_VDC_H
#define THERON_V1_BITMAP_VDC_H

#include "theron_v1_vdc_device.h"

/* $B9FC path. Set MAWR from the source's destination and emit 16 words.
 * The caller supplies the live $2062 buffer and current CR increment. */
bool theron_v1_bitmap_direct_to_vdc(Theron_V1_VdcDevice *device,
    uint16_t destination, const uint8_t source[32]);

/* $C957/$C96D path. VWR must already be selected and MAWR set by the
 * caller. An unsupported bank or invalid input leaves the device unchanged. */
bool theron_v1_bitmap_banked_to_vdc(Theron_V1_VdcDevice *device,
    uint8_t mpr5, const uint8_t source[32]);

#endif
