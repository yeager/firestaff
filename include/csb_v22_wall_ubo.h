#ifndef FIRESTAFF_CSB_V22_WALL_UBO_H
#define FIRESTAFF_CSB_V22_WALL_UBO_H

#include "csb_v22_wide_draw_packet.h"

/* A cell can contribute four solid wall faces or two masked door panels.
 * This block fits the minimum 16 KiB GL 3.3 uniform block size. */
#define CSB_V22_WALL_UBO_MAX_MASKS (CSB_V22_WIDE_MAX_CELLS * 2)
#define CSB_V22_WALL_UBO_BYTES 14880

/* std140 layout for the future wide shader. Each row is one GLSL vec4.
 * segments[j] = (x0,z0,x1,z1)
 * info[j] = (bottom,top,mask_index or -1,0)
 * masks[mask_index] = (u0,v0,u1,v1), preserving both UV directions.
 * Only entries below the separate wall count are read by the shader.
 * The current source-framed shader uses its original layout unchanged. */
typedef struct CSB_V22_WallUBO {
    float segments[CSB_V22_WIDE_MAX_WALLS][4];
    float info[CSB_V22_WIDE_MAX_WALLS][4];
    float masks[CSB_V22_WALL_UBO_MAX_MASKS][4];
} CSB_V22_WallUBO;

/* Pack source or wide draw walls atomically. Reject malformed walls and
 * excess masks instead of silently dropping shadow casters. */
int csb_v22_wall_ubo_pack(const CSB_V22_DrawWall *walls, int count,
                           CSB_V22_WallUBO *output);

#endif
