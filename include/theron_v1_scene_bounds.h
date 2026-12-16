#ifndef THERON_V1_SCENE_BOUNDS_H
#define THERON_V1_SCENE_BOUNDS_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

/* JP $D4BA with Y=4. The source subtracts $41 from each byte in byte arithmetic.
 * Values outside A..P retain the source's wrapping behavior. */
bool theron_v1_scene_bounds_decode(const uint8_t bytes[4], uint16_t *value);

/* Project the three words written by $D5A1 onward into a byte buffer whose
 * offset zero corresponds to $2977. stage_offset is the original Y index.
 * Reject a short buffer before writing any byte. */
bool theron_v1_scene_bounds_store(uint8_t *table, size_t table_size,
    uint8_t stage_offset, const uint16_t values[3]);

#endif
