#ifndef THERON_V1_BITMAP_DESTINATION_H
#define THERON_V1_BITMAP_DESTINATION_H

#include <stdbool.h>
#include <stdint.h>

typedef struct {
    uint16_t delta;       /* $B3:$B2 */
    uint16_t base;        /* $AB:$AA after the row additions */
    uint16_t destination; /* $B5:$B4 after the column additions */
    uint8_t table_index;  /* $B6 */
    uint8_t ba_remainder, bb_remainder; /* $BA, $BB */
} TheronV1BitmapDestination;

/* Binary ADC only. entry contains the four source bytes at regional
 * $4842/$4848 + ((mode << 3) & 255), including the unused second byte.
 * The caller resolves the current MPR2 mapping and supplies live $07/$BA/$BB.
 * No VDC writes or memory side effects are performed. */
bool theron_v1_bitmap_destination(uint8_t mode, uint8_t ba, uint8_t bb,
    const uint8_t entry[4], bool decimal_mode, TheronV1BitmapDestination *out);

#endif
