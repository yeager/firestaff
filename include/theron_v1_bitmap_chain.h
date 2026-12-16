#ifndef THERON_V1_BITMAP_CHAIN_H
#define THERON_V1_BITMAP_CHAIN_H

#include "theron_v1_bitmap_blocks.h"

typedef struct {
    uint16_t caller_return; /* raw JSR return address, before $B920 */
    uint16_t saved_pointer; /* $01/$02 saved by $5981 on the CPU stack */
    bool us, has_tiles, pending;
} TheronV1BitmapChain;

/* Execute $B920, $5981, the inline record loads and, for nonempty
 * records, $B8C3/$B8DF/$B948. The caller supplies the raw JSR return
 * address. Five inline bytes after it contain flags, column, row,
 * width and height. On an empty record execution stops at $B985.
 * The caller owns MPRs, CPU stack/IRQ timing and binary arithmetic.
 * Record and table memory must be ordinary and separate from scratch.
 * The returned state retains the pointer that $5981 pushed on the stack. */
bool theron_v1_bitmap_chain_start(const TheronV1BitmapBlockBus *bus,
    uint16_t caller_return, bool us, bool decimal_mode, TheronV1BitmapChain *out);

/* Call at $B985 after an empty record or the iterator's DONE action.
 * Restore scratch and the saved pointer, project $59A3/$59A5, and
 * return the continuation PC and A=$06. CPU stack and other registers
 * remain caller-owned. Invalid arguments leave memory unchanged. */
bool theron_v1_bitmap_chain_finish(const TheronV1BitmapBlockBus *bus,
    TheronV1BitmapChain *state, uint16_t *next_pc, uint8_t *accumulator);

#endif
