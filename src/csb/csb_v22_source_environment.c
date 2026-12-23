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
    float linear_lut[256];
    int family, x, y, channel;
    if (!albedo_rgba || !rects || !output_rgb ||
        albedo_size < CSB_V22_F31_ATLAS_RGBA_BYTES ||
        output_count < CSB_V22_ENV_FLOATS) return 0;
    /* F31 material channels are 8-bit; decode once for all source columns. */
    for (x = 0; x < 256; ++x)
        linear_lut[x] = linear_from_srgb8((uint8_t)x);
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
                        linear_lut[pixel[channel]];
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

int csb_v22_source_environment_irradiance(
    const float *environment_rgb, size_t environment_count,
    float *output_rgb, size_t output_count)
{
    enum { pixels = CSB_V22_ENV_WIDTH * CSB_V22_ENV_HEIGHT };
    float directions[pixels][3], solid_angle[pixels];
    float next[CSB_V22_ENV_FLOATS];
    const double pi = 3.14159265358979323846;
    int x, y, i, j, channel;
    if (!environment_rgb || !output_rgb ||
        environment_count < CSB_V22_ENV_FLOATS ||
        output_count < CSB_V22_ENV_FLOATS) return 0;
    for (i = 0; i < CSB_V22_ENV_FLOATS; ++i)
        if (!isfinite(environment_rgb[i]) || environment_rgb[i] < 0.0f)
            return 0;
    for (y = 0; y < CSB_V22_ENV_HEIGHT; ++y) {
        double theta = pi * ((double)y + 0.5) / CSB_V22_ENV_HEIGHT;
        double s = sin(theta);
        for (x = 0; x < CSB_V22_ENV_WIDTH; ++x) {
            double phi = 2.0 * pi * (((double)x + 0.5) /
                                       CSB_V22_ENV_WIDTH - 0.5);
            i = y * CSB_V22_ENV_WIDTH + x;
            directions[i][0] = (float)(cos(phi) * s);
            directions[i][1] = (float)cos(theta);
            directions[i][2] = (float)(sin(phi) * s);
            solid_angle[i] = (float)(s * 2.0 * pi * pi /
                (CSB_V22_ENV_WIDTH * CSB_V22_ENV_HEIGHT));
        }
    }
    for (i = 0; i < pixels; ++i) {
        double sum[3] = {0.0, 0.0, 0.0};
        for (j = 0; j < pixels; ++j) {
            double cosine = directions[i][0] * directions[j][0] +
                            directions[i][1] * directions[j][1] +
                            directions[i][2] * directions[j][2];
            double weight;
            if (cosine <= 0.0) continue;
            weight = cosine * solid_angle[j] / pi;
            for (channel = 0; channel < 3; ++channel)
                sum[channel] += environment_rgb[j * 3 + channel] * weight;
        }
        for (channel = 0; channel < 3; ++channel)
            next[i * 3 + channel] = (float)sum[channel];
    }
    memcpy(output_rgb, next, sizeof(next));
    return 1;
}
