#ifndef THERON_V1_BITMAP_SELECTION_H
#define THERON_V1_BITMAP_SELECTION_H

#include <stdbool.h>
#include <stdint.h>

typedef enum {
    THERON_BITMAP_READBACK,
    THERON_BITMAP_UPLOAD
} TheronV1BitmapSelectionAction;

typedef struct {
    TheronV1BitmapSelectionAction action;
    bool write_a7;
    uint8_t a7;
} TheronV1BitmapSelection;

/* JP $B9A1..$B9B8. $A7 is tested before SMB0 writes it. The caller
 * performs the requested write and the selected VDC operation. */
bool theron_v1_bitmap_select(uint8_t b1, uint8_t ba, uint8_t ad, uint8_t b8,
    uint8_t a7, TheronV1BitmapSelection *out);

typedef struct {
    uint8_t a9, a8;
} TheronV1BitmapReadbackMask;

/* After $B9B9 readback, $B9CD..$B9EE selects the mask for $BA05.
 * The bounded table projection supports $B1 < 8 and binary ADC only.
 * Failure leaves the output unchanged. Buffer mutation is caller-owned. */
bool theron_v1_bitmap_readback_mask(uint8_t b1, uint8_t ad, bool decimal_mode,
    TheronV1BitmapReadbackMask *out);

#endif
