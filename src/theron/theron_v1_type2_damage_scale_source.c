#include "theron_v1_type2_damage_scale_source.h"

uint16_t theron_v1_source_type2_damage_scale(uint16_t base, uint8_t armor) {
    unsigned int factor;

    /* $D352 with pit base 20 yields 17..22. $D506 caps defense at 100.
     * $D292 halves the average; $D2A5 subtracts it from $82.
     * $5956 multiplies and shifts right six times. The maximum product
     * is 22 * 130 = 2860, safely within the source's 16-bit result. */
    if (base < 17u || base > 22u || armor > 100u) return 0u;
    factor = 130u - ((unsigned int)armor >> 1u);
    return (uint16_t)(((unsigned int)base * factor) >> 6u);
}
