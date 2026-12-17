#ifndef THERON_V1_BITMAP_ADVANCE_BUS_H
#define THERON_V1_BITMAP_ADVANCE_BUS_H
#include "theron_v1_scene_descriptor.h"
#include "theron_v1_vdc_device.h"

typedef struct { uint32_t tag; } TheronV1BitmapAdvanceBusSource;
bool theron_v1_bitmap_advance_bus_read(const uint8_t *,size_t,const char *,
    TheronV1BitmapAdvanceBusSource *);
/* $C721 entry skips $CA98, regardless of $92. The caller owns CPU flags,
 * registers, stack and IRQ timing. Ordinary, stable bus memory is required. */
bool theron_v1_bitmap_advance_bus_c721(const TheronV1BitmapAdvanceBusSource *,
    const TheronV1BitmapBlockBus *,uint8_t mpr6,bool decimal);
/* $C71A entry invokes $CA98 when $92 is nonzero, then executes $C721.
 * $92 must be 0..8. Masked partial transfers require a mapped MARR
 * address as documented by theron_v1_bitmap_partial_to_vdc. A device
 * failure can leave partial effects. Invalid initial arguments, code or
 * bounds are rejected before writes. */
bool theron_v1_bitmap_advance_bus_c71a(const TheronV1BitmapAdvanceBusSource *,
    const TheronV1BitmapBlockBus *,Theron_V1_VdcDevice *,uint8_t mpr6,bool decimal);
#endif
