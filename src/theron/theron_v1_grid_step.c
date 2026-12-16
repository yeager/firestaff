#include "theron_v1_grid_step.h"

bool theron_v1_grid_step(uint8_t x, uint8_t y, uint8_t direction,
                         TheronV1GridPosition *out)
{
    static const uint8_t dx[4] = {0, 1, 0, 255};
    static const uint8_t dy[4] = {255, 0, 1, 0};
    if (!out || direction >= 4u) return false;
    const TheronV1GridPosition position = {
        (uint8_t)(x + dx[direction]), (uint8_t)(y + dy[direction])
    };
    *out = position;
    return true;
}
