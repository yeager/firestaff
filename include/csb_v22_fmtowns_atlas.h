#ifndef FIRESTAFF_CSB_V22_FMTOWNS_ATLAS_H
#define FIRESTAFF_CSB_V22_FMTOWNS_ATLAS_H

#include "csb_v22_fmtowns_material.h"

#include <stddef.h>
#include <stdint.h>

#define CSB_V22_F31_ATLAS_WIDTH 512
#define CSB_V22_F31_ATLAS_HEIGHT 512
/* Fixed F31 source viewport rasters in the atlas. */
#define CSB_V22_F31_FLOOR_X 1
#define CSB_V22_F31_CEILING_X 227
#define CSB_V22_F31_HORIZONTAL_Y 1
#define CSB_V22_F31_HORIZONTAL_WIDTH 224
#define CSB_V22_F31_FLOOR_HEIGHT 97
#define CSB_V22_F31_CEILING_HEIGHT 39
#define CSB_V22_F31_GRATE_X 163
#define CSB_V22_F31_GRATE_Y 100
#define CSB_V22_F31_DAMAGED_GRATE_X 410
#define CSB_V22_F31_DAMAGED_GRATE_Y 134
#define CSB_V22_F31_TIMBER_X 1
#define CSB_V22_F31_TIMBER_Y 257
#define CSB_V22_F31_RIVETED_X 99
#define CSB_V22_F31_RIVETED_Y 257
#define CSB_V22_F31_RA_X 197
#define CSB_V22_F31_RA_Y 257
/* G439-masked sets 1..3 reuse the intact columns. */
#define CSB_V22_F31_DAMAGED_Y 346
#define CSB_V22_F31_ATLAS_RGBA_BYTES \
    (CSB_V22_F31_ATLAS_WIDTH * CSB_V22_F31_ATLAS_HEIGHT * 4)

typedef struct CSB_V22_AtlasRect {
    float u0, v0, u1, v1;
    int width, height;
} CSB_V22_AtlasRect;

/* In-memory source albedo atlas for floor, ceiling, D1C wall, door sets 0 through 3
 * panel, visible/invisible D1C pit, teleporter field and masked destroyed
 * door images, in CSB_V22_F31Surface order. Door and field color 10 become
 * transparent alpha; the source C15 mask also cuts holes in destroyed doors.
 * Pixels are sRGB8 for GPU upload
 * as GL_SRGB8_ALPHA8 or an equivalent sRGB format. The input palette may be
 * replaced per live F0093/VBlank state; no image data is cached to disk. */
int csb_v22_fmtowns_build_albedo_atlas(
    const uint8_t *graphics, size_t graphics_size,
    const uint8_t palette_rgb6[256][3],
    uint8_t *output_rgba, size_t output_size,
    CSB_V22_AtlasRect output_rects[CSB_V22_F31_SURFACE_COUNT]);

/* Diagnostic detail estimate from original sRGB albedo, never an authored
 * physical material. RGB stores tangent-space normal and A stores roughness.
 * Pixels outside the admitted source rectangles remain zero. */
int csb_v22_fmtowns_estimate_detail_atlas(
    const uint8_t *albedo_rgba, size_t albedo_size,
    const CSB_V22_AtlasRect rects[CSB_V22_F31_SURFACE_COUNT],
    uint8_t *output_rgba, size_t output_size);

#endif
