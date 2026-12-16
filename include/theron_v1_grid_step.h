#ifndef THERON_V1_GRID_STEP_H
#define THERON_V1_GRID_STEP_H

#include <stdbool.h>
#include <stdint.h>

typedef struct {
    uint8_t x;
    uint8_t y;
} TheronV1GridPosition;

/* Bounded $50AF cardinal step. Coordinates wrap as source bytes.
 * Reject directions outside 0..3, leaving out unchanged. The caller
 * performs map bounds and tile admission separately. */
bool theron_v1_grid_step(uint8_t x, uint8_t y, uint8_t direction,
                         TheronV1GridPosition *out);

#endif
