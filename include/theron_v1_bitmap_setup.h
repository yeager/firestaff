#ifndef THERON_V1_BITMAP_SETUP_H
#define THERON_V1_BITMAP_SETUP_H

#include "theron_v1_bitmap_blocks.h"

/* $B8C3 loads $B6 and $B3:$B2 from the live regional table.
 * $B8DF separately consumes $B6, $B3:$B2, $BA and $BB, and sets
 * $AA/$AB and $B4/$B5. $AA/$AB includes the column adjustment.
 * The caller owns MPRs, ordinary non-failing bus memory and CPU flags.
 * Table memory must not alias the modified scratch. Binary ADC is required.
 * `us` selects the US instruction operands. Invalid calls write nothing. */
bool theron_v1_bitmap_setup_parameters(const TheronV1BitmapBlockBus *bus,
    bool us, bool decimal_mode);
bool theron_v1_bitmap_setup_destination(const TheronV1BitmapBlockBus *bus,
    bool us, bool decimal_mode);
bool theron_v1_bitmap_setup(const TheronV1BitmapBlockBus *bus,
    bool us, bool decimal_mode);

#endif
