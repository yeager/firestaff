#include "theron_v1_scene_stage_words.h"
#include "theron_v1_rng_source.h"

bool theron_v1_scene_stage_words(uint16_t *seed, bool decimal_mode,
    uint16_t words[2])
{
    if (!seed || !words || decimal_mode) return false;
    Theron_V1_RngState state = {
        (uint8_t)*seed, (uint8_t)(*seed >> 8u), 0u
    };
    uint16_t first = (uint16_t)(0x05dcu + theron_v1_rng_next(&state));
    uint16_t second = (uint16_t)(0x05dcu + theron_v1_rng_next(&state));
    words[0] = first;
    words[1] = second;
    *seed = (uint16_t)(state.state_28b9 | ((uint16_t)state.state_28ba << 8u));
    return true;
}
