#ifndef THERON_V1_BITMAP_BLOCK_SOURCE_H
#define THERON_V1_BITMAP_BLOCK_SOURCE_H

#include <stdbool.h>
#include <stdint.h>

/* Read one byte in the caller's current CPU mapping. The resolver performs
 * only the two pointer reads, before any requested MPR5 change. */
typedef bool (*TheronV1BitmapReadByte)(void *context, uint16_t address,
                                        uint8_t *value);

typedef struct {
    uint16_t source_address;
    uint8_t next_y;
    uint8_t shifted_flags;
    bool switch_mpr5;
    uint8_t mpr5_bank;
} TheronV1BitmapBlockSource;

/* Resolve one $C5E1 block. base is $A0/$A1, flags is $9E and bank_base
 * is zero-page $00. On success the caller applies the requested MPR5
 * mapping before the source's eight-byte TII. Inline blocks do not switch
 * banks. The caller owns the TII, destination, and subsequent state.
 * Failed reads and invalid arguments leave the result unchanged. */
bool theron_v1_bitmap_block_source(uint16_t base, uint8_t y, uint8_t flags,
                                   uint8_t bank_base,
                                   TheronV1BitmapReadByte read_byte,
                                   void *context,
                                   TheronV1BitmapBlockSource *result);

#endif
