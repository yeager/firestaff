#ifndef THERON_V1_SOURCE_PLANE_MASK_H
#define THERON_V1_SOURCE_PLANE_MASK_H

#include <stdint.h>

/* Apply the source $BA18 four-plane masked write to one eight-pixel row.
 * planes[0..3] are the existing bitplane bytes. The low four bits of color
 * select the replacement value for each plane. Bits clear in mask survive.
 * This operation does not choose a tile, address, or source color. */
void theron_v1_source_plane_mask(uint8_t planes[4], uint8_t mask,
                                 uint8_t color);

#endif
