#ifndef FIRESTAFF_CSB_V22_CORBUM_H
#define FIRESTAFF_CSB_V22_CORBUM_H

#include <stddef.h>
#include <stdint.h>

/* CSB junk subtype 46, F31 G572. The original shows a narrow faceted
 * yellow object. The beveled solid is a Modern interpretation of that view. */
int csb_v22_corbum_build(float *vertices, size_t float_capacity, int *vertex_count);
int csb_v22_corbum_textures(const uint8_t palette[16][3], uint8_t *color,
                            uint8_t *detail, size_t channel_bytes);
#endif
