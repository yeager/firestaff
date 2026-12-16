#ifndef THERON_V1_BITMAP_MASKED_FLOW_H
#define THERON_V1_BITMAP_MASKED_FLOW_H

#include "theron_v1_bitmap_blocks.h"
#include "theron_v1_vdc_device.h"

/* Execute the masked $C6EC -> $C5A5/$C799 -> $C71A path, including
 * optional $CA98 and the address advance. The caller must have installed
 * the $C4xx jump patches for $92 (0..7), and owns CPU flags, IRQ timing
 * and stable, non-aliasing ordinary bus memory. Initial MARR addresses must
 * be mapped. Decimal mode must be clear. Invalid inputs leave bus and
 * device unchanged apart from ordinary bus reads. */
bool theron_v1_bitmap_masked_flow(Theron_V1_VdcDevice *device,
    const TheronV1BitmapBlockBus *bus, bool decimal_mode);

#endif
