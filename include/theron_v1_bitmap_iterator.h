#ifndef THERON_V1_BITMAP_ITERATOR_H
#define THERON_V1_BITMAP_ITERATOR_H

#include "theron_v1_bitmap_blocks.h"
#include "theron_v1_vdc_device.h"

typedef enum {
    THERON_BITMAP_NEXT_COLUMN,
    THERON_BITMAP_NEXT_ROW,
    THERON_BITMAP_ITERATION_DONE
} TheronV1BitmapIteratorAction;

/* $B948 row setup, after $B8DF has prepared $AA/$AB and $B2/$B3.
 * Requires ordinary, non-failing bus memory. No VDC operation. */
bool theron_v1_bitmap_iterator_row_start(const TheronV1BitmapBlockBus *bus);

/* Execute one $B959 -> $B9A1 transaction and the $B95B continuation.
 * $B1 and $BA must be in 0..7, and binary arithmetic must be enabled.
 * The caller owns live MPRs, memory and VDC state. A mapped bus may bind
 * CPU addresses to the current MPR array. The finish action stops at
 * $B985 before the restore and jump. Failure leaves memory/device unchanged
 * apart from ordinary bus reads. The caller must supply non-aliasing
 * scratch and source memory for the transaction. */
bool theron_v1_bitmap_iterator_tile(Theron_V1_VdcDevice *device,
    const TheronV1BitmapBlockBus *bus, bool decimal_mode,
    TheronV1BitmapIteratorAction *action);

/* The $B920 entry saves $20A7..$20BB to the regional scratch backup
 * before the caller's $5981/$B8C3/$B8DF setup. */
bool theron_v1_bitmap_iterator_save(const TheronV1BitmapBlockBus *bus, bool us);

/* $B985 copies 21 bytes from JP $2F2C / US $2F09 to $20A7 in order,
 * then loads A=$06
 * and jumps to the caller's continuation. Returns the loaded A value. */
bool theron_v1_bitmap_iterator_finish(const TheronV1BitmapBlockBus *bus,
    bool us, uint8_t *accumulator);

#endif
