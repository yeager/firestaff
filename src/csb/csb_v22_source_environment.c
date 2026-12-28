#include "csb_v22_source_environment.h"

#include <math.h>
#include <stdio.h>
#include <string.h>

int csb_v22_source_environment_load_pfm(
    const char *path, float *output_rgb, size_t output_count)
{
    enum { width = 256, height = 128, factor = width / CSB_V22_ENV_WIDTH };
    float next[CSB_V22_ENV_FLOATS] = {0};
    float weights[CSB_V22_ENV_HEIGHT] = {0};
    uint8_t row[width * 3 * 4];
    char header[32];
    FILE *file;
    int ok = 0;
    _Static_assert(sizeof(float) == 4, "PFM requires 32-bit float");
    _Static_assert(width % CSB_V22_ENV_WIDTH == 0 &&
                   height == CSB_V22_ENV_HEIGHT * factor,
                   "PFM and environment must have matching integer scales");
    if (!path || !output_rgb || output_count < CSB_V22_ENV_FLOATS ||
        !(file = fopen(path, "rb"))) return 0;
    /* Accept only the fixed study format, including its little-endian
     * scale. PFM stores rows from bottom to top. */
    if (!fgets(header, sizeof(header), file) || strcmp(header, "PF\n") ||
        !fgets(header, sizeof(header), file) || strcmp(header, "256 128\n") ||
        !fgets(header, sizeof(header), file) || strcmp(header, "-1.0\n"))
        goto cleanup;
    for (int row_index = 0; row_index < height; ++row_index) {
        int y = height - 1 - row_index;
        int target_y = y / factor;
        float weight = sinf(3.14159265358979323846f * (y + 0.5f) / height);
        if (fread(row, 1, sizeof(row), file) != sizeof(row)) goto cleanup;
        weights[target_y] += weight;
        for (int x = 0; x < width; ++x) {
            for (int channel = 0; channel < 3; ++channel) {
                size_t offset = (size_t)(x * 3 + channel) * 4u;
                uint32_t bits = (uint32_t)row[offset] |
                    (uint32_t)row[offset + 1] << 8 |
                    (uint32_t)row[offset + 2] << 16 |
                    (uint32_t)row[offset + 3] << 24;
                float value;
                memcpy(&value, &bits, sizeof(value));
                if (!isfinite(value) || value < 0 ||
                    value > CSB_V22_ENV_MAX_RADIANCE) goto cleanup;
                next[(target_y * CSB_V22_ENV_WIDTH + x / factor) * 3 + channel]
                    += value * weight;
            }
        }
    }
    if (fgetc(file) != EOF || ferror(file)) goto cleanup;
    for (int y = 0; y < CSB_V22_ENV_HEIGHT; ++y)
        for (int x = 0; x < CSB_V22_ENV_WIDTH; ++x)
            for (int c = 0; c < 3; ++c)
                next[(y * CSB_V22_ENV_WIDTH + x) * 3 + c] /=
                    weights[y] * factor;
    memcpy(output_rgb, next, sizeof(next));
    ok = 1;
cleanup:
    fclose(file);
    return ok;
}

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
    enum {
        pixels = CSB_V22_ENV_WIDTH * CSB_V22_ENV_HEIGHT,
        diffuse_width = CSB_V22_ENV_WIDTH / 2,
        diffuse_height = CSB_V22_ENV_HEIGHT / 2
    };
    float directions[pixels][3], solid_angle[pixels];
    float diffuse[diffuse_height][diffuse_width][3];
    float next[CSB_V22_ENV_FLOATS];
    const double pi = 3.14159265358979323846;
    int x, y, i, j, channel;
    if (!environment_rgb || !output_rgb ||
        environment_count < CSB_V22_ENV_FLOATS ||
        output_count < CSB_V22_ENV_FLOATS) return 0;
    for (i = 0; i < CSB_V22_ENV_FLOATS; ++i)
        if (!isfinite(environment_rgb[i]) || environment_rgb[i] < 0.0f ||
            environment_rgb[i] > CSB_V22_ENV_MAX_RADIANCE) return 0;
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
    /* Lambertian irradiance is a broad cosine convolution. Evaluate it
     * on a half-resolution angular grid, retaining every input texel. */
    for (y = 0; y < diffuse_height; ++y) {
        double theta = pi * ((double)y + 0.5) / diffuse_height;
        double s = sin(theta), ny = cos(theta);
        for (x = 0; x < diffuse_width; ++x) {
            double phi = 2.0 * pi * (((double)x + 0.5) / diffuse_width - 0.5);
            double nx = cos(phi) * s, nz = sin(phi) * s;
            double sum[3] = {0.0, 0.0, 0.0};
            for (j = 0; j < pixels; ++j) {
                double cosine = nx * directions[j][0] +
                                ny * directions[j][1] +
                                nz * directions[j][2];
                double weight;
                if (cosine <= 0.0) continue;
                weight = cosine * solid_angle[j] / pi;
                for (channel = 0; channel < 3; ++channel)
                    sum[channel] += environment_rgb[j * 3 + channel] * weight;
            }
            for (channel = 0; channel < 3; ++channel)
                diffuse[y][x][channel] = (float)sum[channel];
        }
    }
    /* Across a pole the neighboring latitude reflects by half a turn
     * in longitude. This keeps interpolation continuous on the sphere. */
    for (y = 0; y < CSB_V22_ENV_HEIGHT; ++y) {
        float fy = ((float)y + 0.5f) * 0.5f - 0.5f;
        int y0 = (int)floorf(fy), y1 = y0 + 1;
        int shift0 = y0 < 0 ? diffuse_width / 2 : 0;
        int shift1 = y1 >= diffuse_height ? diffuse_width / 2 : 0;
        float ty = fy - (float)y0;
        if (y0 < 0) y0 = 0;
        if (y1 >= diffuse_height) y1 = diffuse_height - 1;
        for (x = 0; x < CSB_V22_ENV_WIDTH; ++x) {
            float fx = ((float)x + 0.5f) * 0.5f - 0.5f;
            int x0 = (int)floorf(fx), x1 = x0 + 1;
            float tx = fx - (float)x0;
            x0 = (x0 + diffuse_width) % diffuse_width;
            x1 %= diffuse_width;
            for (channel = 0; channel < 3; ++channel) {
                float a = diffuse[y0][(x0+shift0)%diffuse_width][channel] * (1.0f-tx) +
                          diffuse[y0][(x1+shift0)%diffuse_width][channel] * tx;
                float b = diffuse[y1][(x0+shift1)%diffuse_width][channel] * (1.0f-tx) +
                          diffuse[y1][(x1+shift1)%diffuse_width][channel] * tx;
                next[(y * CSB_V22_ENV_WIDTH + x)*3 + channel] =
                    a*(1.0f-ty) + b*ty;
            }
        }
    }
    memcpy(output_rgb, next, sizeof(next));
    return 1;
}
