#ifndef THERON_V1_BITMAP_LOOKUP_FLOW_H
#define THERON_V1_BITMAP_LOOKUP_FLOW_H

#include "theron_v1_bitmap_blocks.h"
#include "theron_v1_vdc_device.h"

/* Execute the zero-$92 unmasked lookup through the jump to $C71A.
 * The caller owns stable, non-aliasing bus mappings and the continuation. */
bool theron_v1_bitmap_lookup_plain(Theron_V1_VdcDevice *device,
    const TheronV1BitmapBlockBus *bus, bool decimal_mode);

/* Execute the plain $C6EC -> $C956/$C96C -> $C71A path, including the
 * optional $CA98 partial transfer and $C721 address advance. The caller
 * owns CPU flags, IRQ timing, stable MPR mappings and non-aliasing bus memory.
 * $9B bit zero must be clear, $92 must be at most seven, and decimal
 * mode must be clear. Invalid inputs leave the bus and device unchanged
 * apart from ordinary bus reads. The caller must have installed the $C4xx jump patches for $92.
 * The masked path is outside this helper. */
bool theron_v1_bitmap_lookup_flow(Theron_V1_VdcDevice *device,
    const TheronV1BitmapBlockBus *bus, bool decimal_mode);

#endif
