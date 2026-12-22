#ifndef FIRESTAFF_CSB_V22_SOURCE_ENVIRONMENT_H
#define FIRESTAFF_CSB_V22_SOURCE_ENVIRONMENT_H

#include "csb_v22_fmtowns_atlas.h"

#define CSB_V22_ENV_WIDTH 64
#define CSB_V22_ENV_HEIGHT 32
#define CSB_V22_ENV_FLOATS (CSB_V22_ENV_WIDTH * CSB_V22_ENV_HEIGHT * 3)

/* Small equirectangular linear-light environment derived only from source
 * ceiling, wall and floor atlas colors. The spatial lighting model is a
 * V2.2 interpretation, not a reconstruction of original game lighting. */
int csb_v22_source_environment_build(
    const uint8_t *albedo_rgba, size_t albedo_size,
    const CSB_V22_AtlasRect rects[CSB_V22_F31_SURFACE_COUNT],
    float *output_rgb, size_t output_count);

/* Cosine-convolve a linear equirectangular source environment. The output
 * stores irradiance divided by pi, ready for a Lambertian diffuse BRDF. */
int csb_v22_source_environment_irradiance(
    const float *environment_rgb, size_t environment_count,
    float *output_rgb, size_t output_count);

#endif
