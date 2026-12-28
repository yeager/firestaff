#ifndef FIRESTAFF_CSB_V22_CEILING_PBR_H
#define FIRESTAFF_CSB_V22_CEILING_PBR_H

#include <stddef.h>
#include <stdint.h>

/* Generate a seamless Modern rock surface for the F31 ceiling. The source
 * ceiling is granular rather than a masonry tile. The viewport applies its
 * original projected tint separately. Channels use RGBA8, with OpenGL
 * tangent-space normals and packed occlusion, roughness and metallic.
 * Size must be a power of two from 64 through 1024. */
int csb_v22_ceiling_pbr_build(int size, uint8_t *color, uint8_t *normal,
                              uint8_t *orm, size_t channel_bytes);
#endif
