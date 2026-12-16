#include "theron_v1_type2_damage_scale_source.h"

#include <assert.h>
#include <stdio.h>

/* Model the source's repeated addition and six logical shifts independently. */
static uint16_t source_scale(unsigned int base, unsigned int armor) {
    uint16_t product = 0u;
    unsigned int factor = 130u - armor / 2u;
    for (unsigned int i = 0u; i < factor; ++i)
        product = (uint16_t)(product + base);
    for (unsigned int i = 0u; i < 6u; ++i)
        product = (uint16_t)(product >> 1u);
    return product;
}

int main(void) {
    for (unsigned int base = 17u; base <= 22u; ++base) {
        for (unsigned int armor = 0u; armor <= 100u; ++armor)
            assert(theron_v1_source_type2_damage_scale(
                       (uint16_t)base, (uint8_t)armor) ==
                   source_scale(base, armor));
    }
    assert(theron_v1_source_type2_damage_scale(20u, 0u) == 40u);
    assert(theron_v1_source_type2_damage_scale(20u, 100u) == 25u);
    assert(theron_v1_source_type2_damage_scale(16u, 0u) == 0u);
    assert(theron_v1_source_type2_damage_scale(23u, 0u) == 0u);
    assert(theron_v1_source_type2_damage_scale(20u, 101u) == 0u);
    puts("PASS: theron_v1_type2_damage_scale_source");
    return 0;
}
