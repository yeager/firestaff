#ifndef THERON_V1_BITMAP_PARTIAL_VDC_H
#define THERON_V1_BITMAP_PARTIAL_VDC_H

#include "theron_v1_bitmap_blocks.h"
#include "theron_v1_vdc_device.h"

/* Execute the data-port behavior of $CA98–$CB55 with decimal mode clear.
 * The bus supplies live zero-page inputs and the $A000 lookup mapping.
 * $92 must be 1–8. The masked path requires a mapped initial MARR.
 * The routine writes $99/$9A in the caller bus. The caller owns CPU
 * registers, timing and continuation. Invalid inputs leave the device and
 * bus unchanged apart from ordinary zero-page reads.
 */
bool theron_v1_bitmap_partial_to_vdc(Theron_V1_VdcDevice *device,
                                      const TheronV1BitmapBlockBus *bus);

#endif
