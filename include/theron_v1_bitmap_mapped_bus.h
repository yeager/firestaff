#ifndef THERON_V1_BITMAP_MAPPED_BUS_H
#define THERON_V1_BITMAP_MAPPED_BUS_H

#include "theron_v1_bitmap_blocks.h"

typedef uint8_t (*TheronV1BitmapPhysicalRead)(void *context, uint8_t bank,
                                               uint16_t offset);
typedef void (*TheronV1BitmapPhysicalWrite)(void *context, uint8_t bank,
                                               uint16_t offset, uint8_t value);

/* The caller owns the live MPR array and physical memory. All accesses,
 * including writes to a bank that originated on CD, go to the callbacks. */
typedef struct {
    uint8_t *mpr;
    void *context;
    TheronV1BitmapPhysicalRead read;
    TheronV1BitmapPhysicalWrite write;
} TheronV1BitmapMappedBus;

/* Bind the CPU-addressed bitmap transfer bus to the caller's live mapping.
 * Keep state, mpr and callback context alive throughout the transfer.
 * Mapping MPR5 changes the caller's array immediately. */
bool theron_v1_bitmap_mapped_bus(TheronV1BitmapMappedBus *state, uint8_t mpr[8],
    void *context, TheronV1BitmapPhysicalRead read, TheronV1BitmapPhysicalWrite write,
    TheronV1BitmapBlockBus *out);

#endif
