#ifndef FIRESTAFF_CSB_V22_FMTOWNS_ATLAS_H
#define FIRESTAFF_CSB_V22_FMTOWNS_ATLAS_H

#include "csb_v22_fmtowns_material.h"

#include <stddef.h>
#include <stdint.h>

#define CSB_V22_F31_ATLAS_WIDTH 512
#define CSB_V22_F31_ATLAS_HEIGHT 256
#define CSB_V22_F31_ATLAS_RGBA_BYTES \
    (CSB_V22_F31_ATLAS_WIDTH * CSB_V22_F31_ATLAS_HEIGHT * 4)

typedef struct CSB_V22_AtlasRect {
    float u0, v0, u1, v1;
    int width, height;
} CSB_V22_AtlasRect;

/* In-memory source albedo atlas for floor, ceiling, D1C wall and door-set-0
 * D1C panel, in CSB_V22_F31Surface order. Pixels are sRGB8 for GPU upload
 * as GL_SRGB8_ALPHA8 or an equivalent sRGB format. The input palette may be
 * replaced per live F0093/VBlank state; no image data is cached to disk. */
int csb_v22_fmtowns_build_albedo_atlas(
    const uint8_t *graphics, size_t graphics_size,
    const uint8_t palette_rgb6[256][3],
    uint8_t *output_rgba, size_t output_size,
    CSB_V22_AtlasRect output_rects[4]);

/* Diagnostic detail estimate from original sRGB albedo, never an authored
 * physical material. RGB stores tangent-space normal and A stores roughness.
 * Pixels outside the four admitted source rectangles remain zero. */
int csb_v22_fmtowns_estimate_detail_atlas(
    const uint8_t *albedo_rgba, size_t albedo_size,
    const CSB_V22_AtlasRect rects[4],
    uint8_t *output_rgba, size_t output_size);

#endif
