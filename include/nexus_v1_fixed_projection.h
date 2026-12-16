#ifndef NEXUS_V1_FIXED_PROJECTION_H
#define NEXUS_V1_FIXED_PROJECTION_H

#include <stdint.h>

/*
 * Compose two row-major 3x4 affine matrices as observed at SH-2 0x06088c72.
 * The output may alias either input. Return zero on arithmetic overflow.
 */
int nexus_v1_fixed_compose(const int32_t left[12], const int32_t right[12],
                          int32_t output[12]);

/*
 * Evaluate the 16.16 matrix projection observed in the Nexus Ymir captures.
 * Matrix rows contain three coefficients followed by a translation.
 * Return zero for invalid pointers, arithmetic overflow or zero depth.
 * Clipping, instance ownership and renderer admission are handled separately.
 */
int nexus_v1_fixed_project(const int32_t xyz[3], const int32_t matrix[12],
                           int32_t xy[2]);

#endif
