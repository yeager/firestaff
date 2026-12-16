#ifndef THERON_V1_BITMAP_BLOCKS_H
#define THERON_V1_BITMAP_BLOCKS_H

#include <stdbool.h>
#include <stdint.h>

/* The caller owns the current CPU mapping and memory. Accesses are ordered.
 * The callbacks must provide valid, non-failing bus operations. */
typedef struct {
    void *context;
    uint8_t (*read)(void *context, uint16_t address);
    void (*write)(void *context, uint16_t address, uint8_t value);
    void (*map_mpr5)(void *context, uint8_t bank);
} TheronV1BitmapBlockBus;

typedef struct {
    uint8_t next_y;
    uint8_t shifted_flags;
    uint8_t blocks_written;
} TheronV1BitmapBlocksResult;

/* Project the data transfers at $C64B-$C6B2 with decimal mode clear.
 * control is $9D, flags is
 * $9E, base is $A0/$A1 and bank_base is zero-page $00. The caller owns
 * other CPU state, instruction operand patches and the continuation.
 * Source reads must not alias the routine's scratch or patched operands.
 * TII data copies are performed in byte order, including overlapping
 * source and destination. The optional $2082 block precedes $2062-$2081.
 * Invalid arguments do not access the bus or modify the result. */
bool theron_v1_bitmap_blocks(const TheronV1BitmapBlockBus *bus,
    uint16_t base, uint8_t y, uint8_t flags, uint8_t bank_base,
    uint8_t control, TheronV1BitmapBlocksResult *result);

#endif
