#include "theron_v1_startup_timer_source.h"

#include <assert.h>
#include <stdio.h>

int main(void) {
    Theron_V1_RngState actual, same;
    theron_v1_source_rng_seed_samples(NULL, 0u, 0u);
    for (unsigned int first = 0u; first <= 255u; ++first) {
        theron_v1_rng_seed(&same, (uint8_t)first);
        for (unsigned int second = 0u; second <= 255u; ++second) {
            unsigned int doubled = first * 2u;
            unsigned int low = (doubled & 255u) + 0x42u + (doubled >> 8u);
            unsigned int high = second + 0x64u + (low >> 8u);
            theron_v1_source_rng_seed_samples(&actual, (uint8_t)first, (uint8_t)second);
            assert(actual.state_28b9 == (uint8_t)low);
            assert(actual.state_28ba == (uint8_t)((high & 255u) ^ 0x4du));
            assert(actual.state_28bb == actual.state_28ba);
            if (first == second) {
                assert(actual.state_28b9 == same.state_28b9);
                assert(actual.state_28ba == same.state_28ba);
                assert(actual.state_28bb == same.state_28bb);
            }
        }
    }
    puts("PASS: theron_v1_startup_timer_source");
    return 0;
}
