#ifndef FIRESTAFF_CSB_V22_TORCH_WALL_MASK_H
#define FIRESTAFF_CSB_V22_TORCH_WALL_MASK_H

#include "csb_v22_wall_ubo.h"
#include <stdint.h>
#include <string.h>

enum {
    CSB_V22_TORCH_MASK_LIGHTS = 16,
    CSB_V22_TORCH_MASK_WORDS = (CSB_V22_WIDE_MAX_WALLS + 31) / 32
};

/* The shader's light sphere has radius 1.5. Its soft wall endpoints
 * extend at most one quarter of the segment length in each direction.
 * Keep a conservative horizontal envelope and leave height to the shader. */
static inline void csb_v22_torch_wall_masks(
    const float *segments, int wall_count, const float *lights, int light_count,
    uint32_t masks[CSB_V22_TORCH_MASK_LIGHTS][CSB_V22_TORCH_MASK_WORDS])
{
    memset(masks, 0, sizeof(uint32_t) * CSB_V22_TORCH_MASK_LIGHTS *
                     CSB_V22_TORCH_MASK_WORDS);
    if (!segments || !lights || wall_count < 0 ||
        wall_count > CSB_V22_WIDE_MAX_WALLS || light_count < 0 ||
        light_count > CSB_V22_TORCH_MASK_LIGHTS) return;
    for (int light = 0; light < light_count; ++light) {
        float x = lights[light*4], z = lights[light*4+2];
        for (int wall = 0; wall < wall_count; ++wall) {
            const float *s = segments + wall*4;
            float dx = s[2]-s[0], dz = s[3]-s[1];
            float ex = (dx < 0 ? -dx : dx)*0.25f;
            float ez = (dz < 0 ? -dz : dz)*0.25f;
            float x0 = s[0] < s[2] ? s[0] : s[2];
            float x1 = s[0] > s[2] ? s[0] : s[2];
            float z0 = s[1] < s[3] ? s[1] : s[3];
            float z1 = s[1] > s[3] ? s[1] : s[3];
            if (x + 1.5f < x0-ex || x - 1.5f > x1+ex ||
                z + 1.5f < z0-ez || z - 1.5f > z1+ez) continue;
            masks[light][wall/32] |= UINT32_C(1) << (wall%32);
        }
    }
}
#endif
