#include "theron_v1_area_damage_roll_source.h"

uint16_t theron_v1_source_area_damage_roll(
    Theron_V1_RngState *state, uint8_t base) {
    unsigned int spread;
    unsigned int amount;

    if (!state || base == 0u) return 0u;

    /* $D36B-$D393 computes the spread and lower bound in 16 bits.
     * $D39F-$D3B7 adds the $462A remainder and changes zero to one. */
    spread = ((unsigned int)base >> 3u) + 1u;
    amount = (unsigned int)base - spread +
             theron_v1_rng_mod(state, (uint8_t)(spread * 2u));
    return (uint16_t)(amount == 0u ? 1u : amount);
}
