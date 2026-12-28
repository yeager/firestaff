#ifndef FIRESTAFF_CSB_V22_HORIZONTAL_SOURCE_MEAN_H
#define FIRESTAFF_CSB_V22_HORIZONTAL_SOURCE_MEAN_H

#include "csb_v22_fmtowns_atlas.h"
#include <math.h>
#include <stddef.h>
#include <stdint.h>

/* Average one perspective-painted source raster in linear light. */
static inline void csb_v22_horizontal_source_mean(
    const uint8_t *atlas, int source_x, int height, float rgb[3])
{
    float linear[256];
    for (int i = 0; i < 256; ++i) {
        float s = (float)i / 255.0f;
        linear[i] = s <= 0.04045f ? s / 12.92f :
            powf((s + 0.055f) / 1.055f, 2.4f);
    }
    double sum[3] = {0, 0, 0};
    for (int y = 0; y < height; ++y)
        for (int x = 0; x < CSB_V22_F31_HORIZONTAL_WIDTH; ++x) {
            const uint8_t *pixel = atlas + 4u * (
                (size_t)(CSB_V22_F31_HORIZONTAL_Y + y) * CSB_V22_F31_ATLAS_WIDTH +
                source_x + x);
            for (int c = 0; c < 3; ++c) sum[c] += linear[pixel[c]];
        }
    for (int c = 0; c < 3; ++c)
        rgb[c] = (float)(sum[c] / (height *
                                   CSB_V22_F31_HORIZONTAL_WIDTH));
}

static inline void csb_v22_ceiling_source_mean(const uint8_t *atlas, float rgb[3])
{
    csb_v22_horizontal_source_mean(atlas, CSB_V22_F31_CEILING_X,
                                    CSB_V22_F31_CEILING_HEIGHT, rgb);
}

static inline void csb_v22_floor_source_mean(const uint8_t *atlas, float rgb[3])
{
    csb_v22_horizontal_source_mean(atlas, CSB_V22_F31_FLOOR_X,
                                  CSB_V22_F31_FLOOR_HEIGHT, rgb);
}

#endif
