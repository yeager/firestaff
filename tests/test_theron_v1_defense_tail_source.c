#include "theron_v1_defense_tail_source.h"

#include <assert.h>
#include <stdio.h>

static void add_word(unsigned int *lo, unsigned int *hi, unsigned int word) {
    unsigned int carry;
    *lo += word & 255u;
    carry = *lo >> 8u;
    *lo &= 255u;
    *hi = (*hi + (word >> 8u) + carry) & 255u;
}

static void check(Theron_V1_DefenseTailInput input) {
    Theron_V1_DefenseTailResult actual;
    unsigned int lo = input.initial & 255u, hi = input.initial >> 8u;
    unsigned int wound = (input.wounds >> input.part) & 1u;
    unsigned int expected;
    add_word(&lo, &hi, input.part_word);
    add_word(&lo, &hi, input.global_word);
    add_word(&lo, &hi, input.part_byte);
    add_word(&lo, &hi, input.shield_bonus);
    if (wound) {
        unsigned int original = lo;
        lo = (lo - original) & 255u;
    }
    if (input.half_flag) {
        lo = (lo >> 1u) | ((hi & 1u) << 7u);
        hi >>= 1u;
    }
    expected = hi || lo > 100u ? 100u : lo;
    assert(theron_v1_source_defense_wound_draw_required(input.part, input.wounds)
           == (wound != 0u));
    assert(theron_v1_source_defense_tail(&input, &actual));
    assert(actual.defense == expected);
    assert(actual.wound_draw_required == (wound != 0u));
    assert(actual.wound_scratch == (wound ? (input.wound_random & 3u) + 8u : 0u));
}

int main(void) {
    Theron_V1_DefenseTailInput input = {0};
    Theron_V1_DefenseTailResult result;
    for (unsigned int word = 0u; word <= 65535u; ++word) {
        for (unsigned int part = 0u; part < 6u; ++part) {
            input.initial = (uint16_t)word;
            input.part_word = (uint16_t)(word * 13u);
            input.global_word = (uint16_t)(word * 7u + 123u);
            input.part_byte = (uint8_t)word;
            input.shield_bonus = (uint8_t)(word >> 8u);
            input.part = (uint8_t)part;
            input.wounds = (uint8_t)(word >> 3u);
            input.half_flag = (uint8_t)(word & 1u);
            input.wound_random = (uint8_t)(word >> 5u);
            check(input);
        }
    }
    input = (Theron_V1_DefenseTailInput){.initial = 0x0101u, .part = 0u,
                                        .wounds = 1u, .half_flag = 1u,
                                        .wound_random = 255u};
    assert(theron_v1_source_defense_tail(&input, &result));
    assert(result.defense == 100u && result.wound_scratch == 11u);
    input.initial = 99u;
    assert(theron_v1_source_defense_tail(&input, &result));
    assert(result.defense == 0u);
    input.part = 6u;
    assert(!theron_v1_source_defense_tail(&input, &result));
    assert(!theron_v1_source_defense_wound_draw_required(6u, 255u));
    assert(!theron_v1_source_defense_tail(NULL, &result));
    assert(!theron_v1_source_defense_tail(&input, NULL));
    puts("PASS: theron_v1_defense_tail_source");
    return 0;
}
