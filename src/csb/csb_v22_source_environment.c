#include "csb_v22_source_environment.h"

#include <math.h>
#include <string.h>

static float linear_from_srgb8(uint8_t value)
{
    float srgb = (float)value / 255.0f;
    return srgb <= 0.04045f
        ? srgb / 12.92f
        : powf((srgb + 0.055f) / 1.055f, 2.4f);
}

static int rect_origin(const CSB_V22_AtlasRect *rect, int *x, int *y)
{
    if (!rect || !isfinite(rect->u0) || !isfinite(rect->v0) ||
        rect->u0 < 0.0f || rect->u0 > 1.0f ||
        rect->v0 < 0.0f || rect->v0 > 1.0f ||
        rect->width < 1 || rect->height < 1 ||
        rect->width > CSB_V22_F31_ATLAS_WIDTH ||
        rect->height > CSB_V22_F31_ATLAS_HEIGHT) return 0;
    *x = (int)lroundf(rect->u0 * CSB_V22_F31_ATLAS_WIDTH - 0.5f);
    *y = (int)lroundf(rect->v0 * CSB_V22_F31_ATLAS_HEIGHT - 0.5f);
    return *x >= 0 && *y >= 0 &&
           *x <= CSB_V22_F31_ATLAS_WIDTH - rect->width &&
           *y <= CSB_V22_F31_ATLAS_HEIGHT - rect->height;
}

int csb_v22_source_environment_build(
    const uint8_t *albedo_rgba, size_t albedo_size,
    const CSB_V22_AtlasRect rects[CSB_V22_F31_SURFACE_COUNT],
    float *output_rgb, size_t output_count)
{
    const int families[3] = {CSB_V22_F31_CEILING_SET0,
                             CSB_V22_F31_WALL_D1C_SET0,
                             CSB_V22_F31_FLOOR_SET0};
    float columns[3][CSB_V22_ENV_WIDTH][3] = {{{0}}};
    float next[CSB_V22_ENV_FLOATS];
    int family, x, y, channel;
    if (!albedo_rgba || !rects || !output_rgb ||
        albedo_size < CSB_V22_F31_ATLAS_RGBA_BYTES ||
        output_count < CSB_V22_ENV_FLOATS) return 0;
    for (family = 0; family < 3; ++family) {
        const CSB_V22_AtlasRect *rect = &rects[families[family]];
        int x0, y0;
        if (!rect_origin(rect, &x0, &y0)) return 0;
        for (x = 0; x < CSB_V22_ENV_WIDTH; ++x) {
            int sx = x0 + x * rect->width / CSB_V22_ENV_WIDTH;
            int opaque = 0;
            for (y = 0; y < rect->height; ++y) {
                const uint8_t *pixel = albedo_rgba +
                    ((size_t)(y0 + y) * CSB_V22_F31_ATLAS_WIDTH +
                     (size_t)sx) * 4u;
                if (!pixel[3]) continue;
                ++opaque;
                for (channel = 0; channel < 3; ++channel)
                    columns[family][x][channel] +=
                        linear_from_srgb8(pixel[channel]);
            }
            if (!opaque) return 0;
            for (channel = 0; channel < 3; ++channel)
                columns[family][x][channel] /= (float)opaque;
        }
    }
    for (y = 0; y < CSB_V22_ENV_HEIGHT; ++y) {
        float latitude = ((float)y + 0.5f) / CSB_V22_ENV_HEIGHT;
        int source = latitude < 0.32f ? 0 : latitude < 0.68f ? 1 : 2;
        for (x = 0; x < CSB_V22_ENV_WIDTH; ++x) {
            for (channel = 0; channel < 3; ++channel) {
                /* ReDMCSB DUNVIEW.C F0128:8318-8431 owns floor/ceiling
                 * presentation; DEFS.H MEDIA720 binds wall item 97.
                 * Their source colors form this bounded V2.2 lighting image;
                 * no external HDR art enters. */
                next[((size_t)y * CSB_V22_ENV_WIDTH + x) * 3u + channel] =
                    columns[source][x][channel];
            }
        }
    }
    memcpy(output_rgb, next, sizeof(next));
    return 1;
}
