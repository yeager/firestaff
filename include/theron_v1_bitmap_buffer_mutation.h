#ifndef THERON_V1_BITMAP_BUFFER_MUTATION_H
#define THERON_V1_BITMAP_BUFFER_MUTATION_H

#include "theron_v1_bitmap_blocks.h"

/* Apply the bounded $BA05–$BA49 mutation to live $2062–$2081.
 * The caller supplies the mapped bus, including $BA/$B8, $B7 and
 * independent $A8/$A9 masks. Binary arithmetic is required. The source
 * can loop outside the tile for other inputs, which this adapter rejects.
 * Invalid inputs leave the bus unchanged apart from zero-page reads. */
bool theron_v1_bitmap_buffer_mutate(const TheronV1BitmapBlockBus *bus);

#endif
