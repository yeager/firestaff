#include "theron_v1_scene_case1.h"

/* JP Track 02 bank $6A $DA01..$DA27 selects case 1 when flag
 * bit 4 and the stage bounds are nonzero. Bank $68 $4E2C..$4E70
 * emits the fixed commands below. The $2E1C comparison chooses
 * the second outline's color. See docs/THERON_V1_SCENE_CASE1.md. */
bool theron_v1_scene_case1_plan(uint8_t flags, uint16_t bounds,
                                uint8_t stage, uint8_t stage_capacity,
                                uint8_t selected_champion,
                                TheronV1SceneCase1Plan *plan)
{
    if (!plan || !(flags & 0x10u) || !bounds || !stage_capacity ||
        stage_capacity > 8u || stage >= stage_capacity)
        return false;

    const TheronV1SceneCase1Plan result = {
        (uint8_t)(stage + 3u),
        {1, 0, 0, 0x46, 0x1d},
        {2, (uint8_t)(stage + 1u == selected_champion ? 8u : 2u)},
        {{0x02, 0x14, 0x09, 0x1a}, {0x16, 0x28, 0x09, 0x1a}}
    };
    *plan = result;
    return true;
}
