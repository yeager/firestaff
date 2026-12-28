#ifndef FIRESTAFF_CSB_V22_SOURCE_ENVIRONMENT_H
#define FIRESTAFF_CSB_V22_SOURCE_ENVIRONMENT_H

#include "csb_v22_fmtowns_atlas.h"

#define CSB_V22_ENV_WIDTH 128
#define CSB_V22_ENV_HEIGHT 64
#define CSB_V22_ENV_FLOATS (CSB_V22_ENV_WIDTH * CSB_V22_ENV_HEIGHT * 3)
#define CSB_V22_ENV_MAX_RADIANCE 64.0f
#define CSB_V22_ENV_PREFILTER_LEVELS 7
#define CSB_V22_ENV_PREFILTER_FLOATS \
    (CSB_V22_ENV_FLOATS + CSB_V22_ENV_FLOATS / 4 + \
     CSB_V22_ENV_FLOATS / 16 + CSB_V22_ENV_FLOATS / 64 + \
     CSB_V22_ENV_FLOATS / 256 + CSB_V22_ENV_FLOATS / 1024 + \
     CSB_V22_ENV_FLOATS / 4096)

/* Small equirectangular linear-light environment derived only from source
 * ceiling, wall and floor atlas colors. The spatial lighting model is a
 * V2.2 interpretation, not a reconstruction of original game lighting. */
int csb_v22_source_environment_build(
    const uint8_t *albedo_rgba, size_t albedo_size,
    const CSB_V22_AtlasRect rects[CSB_V22_F31_SURFACE_COUNT],
    float *output_rgb, size_t output_count);

/* Load the generated 256x128 little-endian RGB PFM lighting study and
 * solid-angle average it into the renderer's bounded 128x64 environment.
 * The destination is unchanged on invalid input. */
int csb_v22_source_environment_load_pfm(
    const char *path, float *output_rgb, size_t output_count);

/* Cosine-convolve a linear equirectangular source environment. The output
 * stores irradiance divided by pi, ready for a Lambertian diffuse BRDF. */
int csb_v22_source_environment_irradiance(
    const float *environment_rgb, size_t environment_count,
    float *output_rgb, size_t output_count);

/* Level zero is the exact input; levels one through five are GGX-weighted
 * specular prefilters for roughness level/6. Levels are tightly packed. */
int csb_v22_source_environment_prefilter(
    const float *environment_rgb, size_t environment_count,
    float *output_rgb, size_t output_count);

#endif
