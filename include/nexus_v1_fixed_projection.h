#ifndef NEXUS_V1_FIXED_PROJECTION_H
#define NEXUS_V1_FIXED_PROJECTION_H

#include <stdint.h>

/*
 * Evaluate the 16.16 matrix projection observed in the Nexus Ymir captures.
 * Matrix rows contain three coefficients followed by a translation.
 * Return zero for invalid pointers, arithmetic overflow or zero depth.
 * Clipping, instance ownership and renderer admission are handled separately.
 */
int nexus_v1_fixed_project(const int32_t xyz[3], const int32_t matrix[12],
                           int32_t xy[2]);

#endif
