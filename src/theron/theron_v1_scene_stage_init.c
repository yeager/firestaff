#include "theron_v1_scene_stage_init.h"

static bool direction_exists(const TheronV1SceneStageSlot *slots,
    uint8_t count, uint8_t direction)
{
    /* $5B43 decrements $DA before testing the sign. */
    while (count) {
        const TheronV1SceneStageSlot *slot = &slots[--count];
        if (slot->direction == direction &&
            (slot->bound_2977 | slot->bound_297b))
            return true;
    }
    return false;
}

bool theron_v1_scene_stage_init_direction(TheronV1SceneStageSlot *slots,
    size_t capacity, uint8_t active_count, uint8_t stage, uint8_t direction)
{
    if (!slots || active_count > 128u || active_count > capacity ||
        stage >= capacity)
        return false;
    uint8_t y = 0;
    for (; y < 4u; ++y) {
        uint8_t candidate = (uint8_t)((y + direction) & 3u);
        if (!direction_exists(slots, active_count, candidate))
            break;
    }
    /* If all four directions match, Y is 4 and the original wraps. */
    slots[stage].direction = (uint8_t)((y + direction) & 3u);
    slots[stage].flags = 4u;
    slots[stage].initial_direction = direction;
    return true;
}
