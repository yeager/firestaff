#include "theron_v1_source_plane_mask.h"

void theron_v1_source_plane_mask(uint8_t planes[4], uint8_t mask,
                                 uint8_t color) {
    if (!planes) return;
    /* $BA18-$BA47 uses A8=~A9, then BBR0..3 on B7 to conditionally
     * OR A9 into each masked plane byte. */
    for (unsigned int plane = 0u; plane < 4u; ++plane) {
        uint8_t preserved = (uint8_t)(planes[plane] & (uint8_t)~mask);
        planes[plane] = (uint8_t)(preserved |
            ((color & (1u << plane)) ? mask : 0u));
    }
}
