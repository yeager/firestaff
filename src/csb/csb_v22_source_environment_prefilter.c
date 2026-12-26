#include "csb_v22_source_environment.h"

#include <math.h>
#include <string.h>

#define CSB_V22_PREFILTER_SAMPLES 128u

typedef struct CSB_V22_PrefilterSample {
    float cosine, sine, nh, sh;
} CSB_V22_PrefilterSample;

static float inverse_bits(unsigned int bits)
{
    bits = (bits << 16) | (bits >> 16);
    bits = ((bits & 0x55555555u) << 1) | ((bits & 0xaaaaaaaau) >> 1);
    bits = ((bits & 0x33333333u) << 2) | ((bits & 0xccccccccu) >> 2);
    bits = ((bits & 0x0f0f0f0fu) << 4) | ((bits & 0xf0f0f0f0u) >> 4);
    bits = ((bits & 0x00ff00ffu) << 8) | ((bits & 0xff00ff00u) >> 8);
    return (float)((double)bits * 2.3283064365386963e-10);
}

static void sample_environment(const float *pixels, float dx, float dy,
                               float dz, float rgb[3])
{
    const float pi = 3.14159265358979323846f;
    float u = atan2f(dz, dx) / (2.0f * pi) + 0.5f;
    float v = acosf(fmaxf(-1.0f, fminf(1.0f, dy))) / pi;
    float fx = u * CSB_V22_ENV_WIDTH - 0.5f;
    float fy = v * CSB_V22_ENV_HEIGHT - 0.5f;
    int x0 = (int)floorf(fx), y0 = (int)floorf(fy);
    int x1 = x0 + 1, y1 = y0 + 1;
    float tx = fx - floorf(fx), ty = fy - floorf(fy);
    int channel;
    x0 = (x0 + CSB_V22_ENV_WIDTH) % CSB_V22_ENV_WIDTH;
    x1 = (x1 + CSB_V22_ENV_WIDTH) % CSB_V22_ENV_WIDTH;
    if (y0 < 0) y0 = 0;
    if (y1 >= CSB_V22_ENV_HEIGHT) y1 = CSB_V22_ENV_HEIGHT - 1;
    for (channel = 0; channel < 3; ++channel) {
        float a = pixels[(y0 * CSB_V22_ENV_WIDTH + x0) * 3 + channel];
        float b = pixels[(y0 * CSB_V22_ENV_WIDTH + x1) * 3 + channel];
        float c = pixels[(y1 * CSB_V22_ENV_WIDTH + x0) * 3 + channel];
        float d = pixels[(y1 * CSB_V22_ENV_WIDTH + x1) * 3 + channel];
        rgb[channel] = (1.0f - ty) * ((1.0f - tx) * a + tx * b) +
                       ty * ((1.0f - tx) * c + tx * d);
    }
}

int csb_v22_source_environment_prefilter(
    const float *environment_rgb, size_t environment_count,
    float *output_rgb, size_t output_count)
{
    float next[CSB_V22_ENV_PREFILTER_FLOATS];
    const float pi = 3.14159265358979323846f;
    size_t offset = CSB_V22_ENV_FLOATS;
    int level, x, y, channel;
    if (!environment_rgb || !output_rgb ||
        environment_count < CSB_V22_ENV_FLOATS ||
        output_count < CSB_V22_ENV_PREFILTER_FLOATS) return 0;
    for (x = 0; x < CSB_V22_ENV_FLOATS; ++x)
        if (!isfinite(environment_rgb[x]) || environment_rgb[x] < 0.0f ||
            environment_rgb[x] > CSB_V22_ENV_MAX_RADIANCE)
            return 0;
    memcpy(next, environment_rgb, CSB_V22_ENV_FLOATS * sizeof(float));
    for (level = 1; level < CSB_V22_ENV_PREFILTER_LEVELS; ++level) {
        CSB_V22_PrefilterSample samples[CSB_V22_PREFILTER_SAMPLES];
        int width = CSB_V22_ENV_WIDTH >> level;
        int height = CSB_V22_ENV_HEIGHT >> level;
        float rough = (float)level /
                      (CSB_V22_ENV_PREFILTER_LEVELS - 1);
        float alpha = rough * rough;
        float alpha2 = alpha * alpha;
        /* GGX sample directions depend on roughness and sample index,
         * not on the output texel's tangent frame. */
        for (unsigned int sample = 0; sample < CSB_V22_PREFILTER_SAMPLES;
             ++sample) {
            float u = ((float)sample + 0.5f) /
                      CSB_V22_PREFILTER_SAMPLES;
            float v = inverse_bits(sample);
            float angle = 2.0f * pi * u;
            samples[sample].cosine = cosf(angle);
            samples[sample].sine = sinf(angle);
            samples[sample].nh = sqrtf((1.0f - v) /
                (1.0f + (alpha2 - 1.0f) * v));
            samples[sample].sh = sqrtf(fmaxf(
                0.0f, 1.0f - samples[sample].nh * samples[sample].nh));
        }
        for (y = 0; y < height; ++y) {
            float theta = pi * ((float)y + 0.5f) / height;
            for (x = 0; x < width; ++x) {
                float phi = 2.0f * pi * (((float)x + 0.5f) / width - 0.5f);
                float nx = cosf(phi) * sinf(theta);
                float ny = cosf(theta);
                float nz = sinf(phi) * sinf(theta);
                float ux = fabsf(ny) < 0.999f ? 0.0f : 1.0f;
                float uy = fabsf(ny) < 0.999f ? 1.0f : 0.0f;
                float tx = uy * nz, ty = -ux * nz;
                float tz = ux * ny - uy * nx;
                float tl = sqrtf(tx * tx + ty * ty + tz * tz);
                float bx, by, bz, sum[3] = {0.0f, 0.0f, 0.0f};
                float total_weight = 0.0f;
                unsigned int sample;
                tx /= tl; ty /= tl; tz /= tl;
                bx = ny * tz - nz * ty;
                by = nz * tx - nx * tz;
                bz = nx * ty - ny * tx;
                for (sample = 0; sample < CSB_V22_PREFILTER_SAMPLES;
                     ++sample) {
                    float nh = samples[sample].nh;
                    float sh = samples[sample].sh;
                    float cosine = samples[sample].cosine;
                    float sine = samples[sample].sine;
                    float hx = (tx * cosine + bx * sine) * sh + nx * nh;
                    float hy = (ty * cosine + by * sine) * sh + ny * nh;
                    float hz = (tz * cosine + bz * sine) * sh + nz * nh;
                    float lx = 2.0f * nh * hx - nx;
                    float ly = 2.0f * nh * hy - ny;
                    float lz = 2.0f * nh * hz - nz;
                    float nl = nx * lx + ny * ly + nz * lz;
                    float rgb[3];
                    if (nl <= 0.0f) continue;
                    sample_environment(environment_rgb, lx, ly, lz, rgb);
                    total_weight += nl;
                    for (channel = 0; channel < 3; ++channel)
                        sum[channel] += rgb[channel] * nl;
                }
                if (total_weight <= 0.0f) return 0;
                for (channel = 0; channel < 3; ++channel)
                    next[offset + ((size_t)y * width + x) * 3u + channel] =
                        sum[channel] / total_weight;
            }
        }
        offset += (size_t)width * height * 3u;
    }
    if (offset != CSB_V22_ENV_PREFILTER_FLOATS) return 0;
    memcpy(output_rgb, next, sizeof(next));
    return 1;
}
