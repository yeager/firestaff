#ifndef FIRESTAFF_CSB_V22_BRDF_LUT_H
#define FIRESTAFF_CSB_V22_BRDF_LUT_H

#include <stddef.h>

#define CSB_V22_BRDF_LUT_SIZE 64
#define CSB_V22_BRDF_LUT_FLOATS \
    (CSB_V22_BRDF_LUT_SIZE * CSB_V22_BRDF_LUT_SIZE * 2)

/* Numerically integrate the view/roughness term of dielectric GGX image
 * lighting. Each texel stores A,B for F0*A+B in linear light. */
int csb_v22_brdf_lut_build(float *output, size_t output_count);

#endif
