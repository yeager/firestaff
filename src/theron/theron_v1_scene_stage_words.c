#include "theron_v1_scene_stage_words.h"

static uint16_t next_seed(uint16_t seed)
{
    uint8_t low = (uint8_t)seed;
    const uint8_t high = (uint8_t)(seed >> 8u);
    /* ASL then ROL of the original low byte leaves its bit 7 in carry.
     * ADC #$4E consumes that carry. EOR does not change carry. */
    unsigned sum = (unsigned)(uint8_t)((low << 1u) | (low >> 7u)) + 0x4eu +
                   (low >> 7u);
    low = (uint8_t)sum ^ 0x3au;
    sum = (unsigned)(low ^ high) + 0xc3u + (sum >> 8u);
    return (uint16_t)(((uint16_t)(uint8_t)sum << 8u) | low);
}

bool theron_v1_scene_stage_words(uint16_t *seed, bool decimal_mode,
    uint16_t words[2])
{
    if (!seed || !words || decimal_mode) return false;
    uint16_t next = next_seed(*seed);
    uint16_t first = (uint16_t)(0x05dcu + (next >> 8u));
    next = next_seed(next);
    uint16_t second = (uint16_t)(0x05dcu + (next >> 8u));
    words[0] = first;
    words[1] = second;
    *seed = next;
    return true;
}
