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

void theron_v1_source_plane_mask_tile(uint8_t tile[32], uint8_t mask,
                                      uint8_t color) {
    if (!tile) return;
    /* $BA18-$BA47 advances X twice per iteration. The $62/$63 and
     * $72/$73 pairs occupy the two halves of the transferred tile. */
    for (unsigned int row = 0u; row < 8u; ++row) {
        uint8_t planes[4] = {tile[2u * row], tile[2u * row + 1u],
                             tile[16u + 2u * row], tile[17u + 2u * row]};
        theron_v1_source_plane_mask(planes, mask, color);
        tile[2u * row] = planes[0];
        tile[2u * row + 1u] = planes[1];
        tile[16u + 2u * row] = planes[2];
        tile[17u + 2u * row] = planes[3];
    }
}
