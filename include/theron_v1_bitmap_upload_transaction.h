#ifndef THERON_V1_BITMAP_UPLOAD_TRANSACTION_H
#define THERON_V1_BITMAP_UPLOAD_TRANSACTION_H

#include "theron_v1_bitmap_blocks.h"
#include "theron_v1_vdc_device.h"

/* Execute the bounded $B9A1 selection, optional readback and merge, and
 * $B9F0 upload against live mapped memory. Decimal mode must be clear.
 * The caller owns CPU flags, IRQ timing, destination production and MPRs.
 * Bus callbacks must access ordinary, non-failing memory. Unsupported
 * inputs are rejected before writes to the bus or device. */
bool theron_v1_bitmap_upload_transaction(Theron_V1_VdcDevice *device,
    const TheronV1BitmapBlockBus *bus, bool decimal_mode);

#endif
