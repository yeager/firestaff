#include "theron_v1_scene_stage_post.h"
#include <string.h>

static uint32_t read_planes(const TheronV1SceneStagePost *state, unsigned i)
{
    uint32_t result = 0;
    for (unsigned p = 0; p < 4; ++p)
        result |= (uint32_t)state->planes[p][i] << (8u * p);
    return result;
}

static void write_planes(TheronV1SceneStagePost *state, unsigned i, uint32_t v)
{
    for (unsigned p = 0; p < 4; ++p)
        state->planes[p][i] = (uint8_t)(v >> (8u * p));
}

bool theron_v1_scene_stage_post(TheronV1SceneStagePost *state,
    uint8_t stage, const uint8_t tail[32], bool decimal_mode,
    uint32_t *final_sum)
{
    if (!state || !tail || !final_sum || stage >= 4u || decimal_mode)
        return false;
    uint8_t text[32];
    memcpy(text, tail, sizeof text);
    /* $D5DD skips one byte, then $D4BA decodes seven pairs.
     * Only the low byte of each decoded word is stored. */
    for (unsigned i = 0; i < 7; ++i) {
        unsigned slot = stage + 4u * i;
        uint8_t a = (uint8_t)(text[1u + 2u*i] - 0x41u);
        uint8_t b = (uint8_t)(text[2u + 2u*i] - 0x41u);
        uint8_t value = (uint8_t)(((unsigned)a << 4u) + b);
        state->timers[slot] = i ? 0x1eu : 0x0au;
        state->values_a[slot] = value;
        state->values_b[slot] = value;
    }
    /* $D617 skips an A. Otherwise it replaces the low plane with $7D,
     * then shifts the existing four-byte value once per decrement. */
    for (unsigned i = 0; i < 16; ++i) {
        unsigned slot = stage + 4u * (i + 4u);
        uint8_t shifts = (uint8_t)(text[16u+i] - 0x41u);
        if (shifts) {
            uint32_t value = (read_planes(state, slot) & UINT32_C(0xffffff00)) |
                             UINT32_C(0x7d);
            value = shifts >= 32u ? 0u : value << shifts;
            write_planes(state, slot, value);
        }
    }
    uint32_t sum = 0;
    /* $D64E clears the sum for each row and adds four columns
     * spaced by four after the double scaling at $D658..D65D. The carry out of the fourth byte is discarded. */
    for (unsigned row = 0; row < 4; ++row) {
        sum = 0;
        unsigned first = stage + 16u * (row + 1u);
        for (unsigned col = 0; col < 4; ++col)
            sum += read_planes(state, first + 4u * col);
        write_planes(state, stage + 4u * row, sum);
    }
    *final_sum = sum;
    return true;
}
