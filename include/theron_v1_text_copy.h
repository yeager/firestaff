#ifndef THERON_V1_TEXT_COPY_H
#define THERON_V1_TEXT_COPY_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

enum { THERON_V1_TEXT_COPY_DEST_BYTES = 258 };

typedef struct {
    uint8_t end_x;
    uint8_t newline_count;
    uint8_t end_y;
    uint8_t accumulator;
} TheronV1TextCopyResult;

/* Model $DABB..$DAF4. source[0] corresponds to ($B7),Y with initial Y=0.
 * destination[0] is $27F2, destination[1] is $27F3. The 258-byte
 * minimum includes the previous byte and both possible terminator stores.
 * The caller supplies initial X, $B9, $BB and $2876. Source, destination
 * and result must be disjoint. Accesses aliasing the separately supplied
 * $2876 counter are rejected. Source size is 1..256. On failure neither
 * destination nor result changes. Source and destination are host views
 * of separate memory; overlapping emulated source/destination is unsupported. */
bool theron_v1_text_copy(const uint8_t *source, size_t source_size,
    uint8_t *destination, size_t destination_size, uint8_t initial_x,
    uint8_t newline_byte, uint8_t bb, uint8_t newline_count,
    TheronV1TextCopyResult *result);

#endif
