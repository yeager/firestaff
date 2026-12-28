#ifndef FIRESTAFF_CSB_V22_CORBUM_H
#define FIRESTAFF_CSB_V22_CORBUM_H

#include <stddef.h>
#include <stdint.h>

/* F31 G573 is shared by Corbum (junk 47) and Zokathra Spell (51).
 * Both floor and flight use the same local geometry and active palette. */
int csb_v22_corbum_build(float *vertices, size_t float_capacity, int *vertex_count);
int csb_v22_distant_corbum_build(float *vertices, size_t float_capacity, int *vertex_count);
int csb_v22_corbum_textures(const uint8_t palette[16][3], uint8_t *color,
                            uint8_t *detail, size_t channel_bytes);
#endif
