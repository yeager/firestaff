#ifndef FIRESTAFF_CSB_V22_SOFT_TEXTURE_H
#define FIRESTAFF_CSB_V22_SOFT_TEXTURE_H

#include "dm1_modern_soft_pixels.h"

#include <math.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>

/* Enlarge a source bitmap for Modern without showing its pixels. */
enum {
    CSB_V22_SOFT_SCALE = 4,
    CSB_V22_SOFT_NONE = 0,
    CSB_V22_SOFT_CUTOUT = 1, /* DM1 Modern's smooth shapes, for an alpha test. */
    CSB_V22_SOFT_GLOW = 2    /* Soft round sparks in a tile that repeats. */
};

/* Returns width x height x CSB_V22_SOFT_SCALE^2 RGBA8 to free, or NULL. */
static inline uint8_t *csb_v22_soft_texture(const uint8_t *rgba, int width, int height,
                                            int mode)
{
    enum { S = CSB_V22_SOFT_SCALE };
    float weight[S][4], light[256];
    uint8_t *out;
    if (!rgba || width < 1 || height < 1 ||
        !(out = (uint8_t *)malloc((size_t)width * height * S * S * 4u))) return NULL;
    if (mode == CSB_V22_SOFT_CUTOUT) {
        if (!dm1_modern_soft_bitmap(rgba, width, height, S, out)) { free(out); return NULL; }
        /* Smaller mip levels mix in the color of empty texels. */
        for (int y = 0; y < height * S; ++y) for (int x = 0; x < width * S; ++x) {
            uint8_t *to = out + ((size_t)y * width * S + x) * 4u;
            const uint8_t *from = rgba + ((size_t)(y / S) * width + x / S) * 4u;
            if (!to[3]) memcpy(to, from, 3);
            /* 254 marks the paint of a portrait for the shader. */
            else if (to[3] == 255u && from[3] == 254u) to[3] = 254u;
        }
        return out;
    }
    for (int i = 0; i < 256; ++i) light[i] = (i / 255.0f) * (i / 255.0f);
    for (int s = 0; s < S; ++s) for (int k = 0; k < 4; ++k) {
        const float u = (s + 0.5f) / S - 0.5f, f = u - floorf(u), d = (float)(k - 1) - f;
        weight[s][k] = expf(-1.6f * d * d);
    }
    for (int y = 0; y < height * S; ++y) for (int x = 0; x < width * S; ++x) {
        const int left = (x % S < S / 2 ? x / S - 1 : x / S) - 1;
        const int top = (y % S < S / 2 ? y / S - 1 : y / S) - 1;
        float sum[3] = {0, 0, 0}, full = 0, total = 0, alpha;
        uint8_t *to = out + ((size_t)y * width * S + x) * 4u;
        for (int j = 0; j < 4; ++j) for (int i = 0; i < 4; ++i) {
            const int px = (left + i + width) % width, py = (top + j + height) % height;
            const float w = weight[y % S][j] * weight[x % S][i];
            const uint8_t *from = rgba + ((size_t)py * width + px) * 4u;
            total += w;
            if (from[3] < 128) continue;
            full += w;
            for (int c = 0; c < 3; ++c) sum[c] += w * light[from[c]];
        }
        alpha = 1.35f * full / total;
        for (int c = 0; c < 3; ++c)
            to[c] = full > 0 ? (uint8_t)(sqrtf(sum[c] / full) * 255.0f + 0.5f) : 0;
        to[3] = (uint8_t)((alpha > 1 ? 1 : alpha) * 255.0f + 0.5f);
    }
    return out;
}

#endif
