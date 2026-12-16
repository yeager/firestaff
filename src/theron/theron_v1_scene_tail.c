#include "theron_v1_scene_tail.h"

bool theron_v1_scene_tail_begin(TheronV1SceneTail *tail, uint8_t stage,
    uint8_t flags, uint16_t bounds, uint8_t comparison, uint8_t port_flags)
{
    if (!tail) return false;
    TheronV1SceneTail result = {port_flags, 0, THERON_SCENE_TAIL_DBCF};
    if (bounds) {
        result.action = THERON_SCENE_TAIL_DADE;
        if (flags & 1u) {
            result.port_flags = stage == comparison ? 0xb0u : 0x40u;
            result.action = THERON_SCENE_TAIL_5D97;
        }
    }
    *tail = result;
    return true;
}

bool theron_v1_scene_tail_after_5d97(TheronV1SceneTail *tail,
    uint8_t selector, uint8_t port_flags, uint8_t stage)
{
    if (!tail || tail->action != THERON_SCENE_TAIL_5D97) return false;
    tail->port_flags = port_flags;
    if (selector) {
        tail->action = THERON_SCENE_TAIL_43BF;
    } else {
        tail->port_flags |= 2u;
        tail->surface_index = (uint8_t)(stage + 3u);
        tail->action = THERON_SCENE_TAIL_CLEAR_RECT;
    }
    return true;
}
