#include "theron_v1_startup_timer_source.h"

void theron_v1_source_rng_seed_samples(Theron_V1_RngState *state,
                                       uint8_t first, uint8_t second) {
    unsigned int sum;
    if (!state) return;
    /* ASL carries bit 7 into ADC #$42. STA and the next LDA preserve
     * the resulting carry for ADC #$64 on the second timer sample. */
    sum = (unsigned int)(uint8_t)(first << 1u) + 0x42u + (first >> 7u);
    state->state_28b9 = (uint8_t)sum;
    state->state_28ba = (uint8_t)((uint8_t)(second + 0x64u + (sum >> 8u)) ^ 0x4du);
    state->state_28bb = state->state_28ba;
}
