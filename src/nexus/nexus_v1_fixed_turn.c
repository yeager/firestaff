#include "nexus_v1_fixed_turn.h"

static int32_t signed_word(uint16_t word)
{
    return word < 32768U ? (int32_t)word : (int32_t)word - 65536;
}

static int32_t magnitude(int32_t value)
{
    return value < 0 ? -value : value;
}

int nexus_v1_fixed_turn_step(Nexus_V1_FixedTurnState *state,
                              uint16_t rate, uint16_t ticks)
{
    int32_t remaining, product, product_word, step;
    if (!state) return 0;
    remaining = signed_word(state->remaining);
    product = signed_word(rate) * signed_word(ticks);
    product_word = signed_word((uint16_t)product);
    /* The SH-2 compares the signed low word of the product. */
    step = magnitude(remaining) < magnitude(product_word) ? remaining : product;
    state->heading = (uint16_t)((uint32_t)state->heading + (uint32_t)step);
    state->remaining = (uint16_t)((uint32_t)state->remaining - (uint32_t)step);
    return 1;
}
