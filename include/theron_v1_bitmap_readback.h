#ifndef THERON_V1_BITMAP_READBACK_H
#define THERON_V1_BITMAP_READBACK_H

#include "theron_v1_bitmap_blocks.h"
#include "theron_v1_vdc_device.h"

/* $B9B9 selects MARR, loads the supplied live $20B4/$20B5 word,
 * selects VRR, then copies 32 alternating port bytes to $2062-$2081.
 * The caller owns IRQ timing and the destination producer. Only addresses
 * within the device's supported initial MARR range are accepted.
 * Invalid arguments leave both device and bus untouched. The bus must
 * provide a non-failing write callback. */
bool theron_v1_bitmap_readback(Theron_V1_VdcDevice *device,
    const TheronV1BitmapBlockBus *bus, uint16_t destination);

#endif
