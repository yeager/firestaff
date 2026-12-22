#include "csb_v22_fmtowns_atlas.h"

#include <math.h>
#include <stdlib.h>
#include <string.h>

static uint8_t encode_srgb8(float linear)
{
    float srgb;
    if (linear < 0.0f) linear = 0.0f;
    if (linear > 1.0f) linear = 1.0f;
    srgb = linear <= 0.0031308f
        ? 12.92f * linear
        : 1.055f * powf(linear, 1.0f / 2.4f) - 0.055f;
    return (uint8_t)(srgb * 255.0f + 0.5f);
}

int csb_v22_fmtowns_build_albedo_atlas(
    const uint8_t *graphics, size_t graphics_size,
    const uint8_t palette_rgb6[256][3],
    uint8_t *output_rgba, size_t output_size,
    CSB_V22_AtlasRect output_rects[4])
{
    static const int x[4] = {1, 227, 1, 163};
    static const int y[4] = {1, 1, 100, 100};
    uint8_t *next;
    CSB_V22_MaterialPixel *pixels;
    CSB_V22_AtlasRect rects[4];
    int surface;
    if (!graphics || !palette_rgb6 || !output_rgba || !output_rects ||
        output_size < CSB_V22_F31_ATLAS_RGBA_BYTES) return 0;
    next = (uint8_t *)calloc(CSB_V22_F31_ATLAS_RGBA_BYTES, 1u);
    pixels = (CSB_V22_MaterialPixel *)malloc(
        224u * 136u * sizeof(CSB_V22_MaterialPixel));
    if (!next || !pixels) {
        free(next); free(pixels);
        return 0;
    }
    for (surface = 0; surface < 4; ++surface) {
        int width, height, row, column;
        if (!csb_v22_fmtowns_material_from_graphics(
                graphics, graphics_size, (CSB_V22_F31Surface)surface,
                palette_rgb6, pixels, 224u * 136u, &width, &height) ||
            x[surface] + width >= CSB_V22_F31_ATLAS_WIDTH ||
            y[surface] + height >= CSB_V22_F31_ATLAS_HEIGHT) {
            free(next); free(pixels);
            return 0;
        }
        for (row = 0; row < height; ++row) {
            for (column = 0; column < width; ++column) {
                const CSB_V22_MaterialPixel *pixel =
                    &pixels[(size_t)(height - 1 - row) * width + column];
                size_t destination =
                    ((size_t)(y[surface] + row) * CSB_V22_F31_ATLAS_WIDTH +
                     (size_t)(x[surface] + column)) * 4u;
                int channel;
                for (channel = 0; channel < 3; ++channel) {
                    next[destination + (size_t)channel] =
                        encode_srgb8(pixel->albedo_linear[channel]);
                }
                next[destination + 3u] = 255u;
            }
        }
        rects[surface].u0 = (float)(x[surface] + 0.5f) /
                             CSB_V22_F31_ATLAS_WIDTH;
        rects[surface].v0 = (float)(y[surface] + 0.5f) /
                             CSB_V22_F31_ATLAS_HEIGHT;
        rects[surface].u1 = (float)(x[surface] + width - 0.5f) /
                             CSB_V22_F31_ATLAS_WIDTH;
        rects[surface].v1 = (float)(y[surface] + height - 0.5f) /
                             CSB_V22_F31_ATLAS_HEIGHT;
        rects[surface].width = width;
        rects[surface].height = height;
    }
    memcpy(output_rgba, next, CSB_V22_F31_ATLAS_RGBA_BYTES);
    memcpy(output_rects, rects, sizeof(rects));
    free(next); free(pixels);
    return 1;
}
