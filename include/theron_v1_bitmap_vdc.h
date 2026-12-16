#ifndef THERON_V1_BITMAP_VDC_H
#define THERON_V1_BITMAP_VDC_H

#include "theron_v1_vdc_device.h"
#include "theron_v1_bitmap_bank_source.h"
#include "theron_v1_bitmap_blocks.h"

/* $B9FC path. Set MAWR from the source's destination and emit 16 words.
 * The caller supplies the live $2062 buffer and current CR increment. */
bool theron_v1_bitmap_direct_to_vdc(Theron_V1_VdcDevice *device,
    uint16_t destination, const uint8_t source[32]);

/* $C957/$C96D path. VWR must already be selected and MAWR set by the
 * caller. An unsupported bank or invalid input leaves the device unchanged. */
bool theron_v1_bitmap_banked_to_vdc(Theron_V1_VdcDevice *device,
    const TheronV1BitmapBankSource *banks, uint8_t mpr5, const uint8_t source[32]);

/* Execute one $C957/$C96D loop using the caller's live CPU mapping.
 * VWR must already be selected. half 0 reads $2062/$206A and half 1
 * reads $2072/$207A. Each byte is looked up through $A000 before it
 * is sent to the VDC. The caller owns the choice and timing of the call. */
bool theron_v1_bitmap_lookup_half_to_vdc(Theron_V1_VdcDevice *device,
    const TheronV1BitmapBlockBus *bus, unsigned half);

#endif
