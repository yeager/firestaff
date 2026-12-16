#include "theron_v1_scene_tail.h"

bool theron_v1_scene_tail_begin(TheronV1SceneTail *tail, uint8_t stage,
    uint8_t flags, uint16_t bounds, uint8_t comparison, uint8_t port_flags)
{
    if (!tail) return false;
    TheronV1SceneTail result = {port_flags, 0, 0, THERON_SCENE_TAIL_DBCF};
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

bool theron_v1_scene_tail_begin_dade(TheronV1SceneTail *tail, uint8_t flags)
{
    if (!tail || (tail->action != THERON_SCENE_TAIL_DADE &&
                  tail->action != THERON_SCENE_TAIL_CLEAR_RECT &&
                  tail->action != THERON_SCENE_TAIL_43BF)) return false;
    tail->action = (flags & 2u) ? THERON_SCENE_TAIL_D961 : THERON_SCENE_TAIL_DB31;
    return true;
}

bool theron_v1_scene_tail_after_d961(TheronV1SceneTail *tail,
    uint8_t selector, uint8_t flags_or, uint8_t state_byte)
{
    if (!tail || tail->action != THERON_SCENE_TAIL_D961) return false;
    if (!selector) {
        tail->action = THERON_SCENE_TAIL_DB31;
    } else {
        tail->draw_argument_y = ((flags_or & 0x80u) || state_byte) ? 0x0cu : 1u;
        tail->action = THERON_SCENE_TAIL_DRAW_45DD;
    }
    return true;
}
