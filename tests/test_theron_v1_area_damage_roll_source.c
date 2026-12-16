#include "theron_v1_area_damage_roll_source.h"

#include <assert.h>
#include <stdio.h>

static void check_roll(uint8_t base, uint8_t seed) {
    Theron_V1_RngState actual, reference;
    unsigned int spread, expected;
    theron_v1_rng_seed(&actual, seed);
    reference = actual;
    if (base == 0u) {
        assert(theron_v1_source_area_damage_roll(&actual, base) == 0u);
    } else {
        /* $D372 shifts the 16-bit base right three times, increments it,
         * subtracts it from the base, then doubles it for $462A. */
        spread = ((unsigned int)base / 8u) + 1u;
        expected = (unsigned int)base - spread +
                   (unsigned int)theron_v1_rng_next(&reference) %
                       (spread * 2u);
        if (expected == 0u) expected = 1u;
        assert(theron_v1_source_area_damage_roll(&actual, base) == expected);
    }
    assert(actual.state_28b9 == reference.state_28b9);
    assert(actual.state_28ba == reference.state_28ba);
    assert(actual.state_28bb == reference.state_28bb);
}

int main(void) {
    Theron_V1_RngState state;
    assert(theron_v1_source_area_damage_roll(NULL, 20u) == 0u);
    theron_v1_rng_seed(&state, 0u);
    /* The source pit passes base $14. The first RNG byte is $84. */
    assert(theron_v1_source_area_damage_roll(&state, 20u) == 17u);
    assert(theron_v1_source_area_damage_roll(&state, 20u) == 19u);
    for (unsigned int base = 0u; base <= 255u; ++base)
        for (unsigned int seed = 0u; seed <= 255u; ++seed)
            check_roll((uint8_t)base, (uint8_t)seed);
    puts("PASS: theron_v1_area_damage_roll_source");
    return 0;
}
