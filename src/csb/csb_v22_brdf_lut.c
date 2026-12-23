#include "csb_v22_brdf_lut.h"

#include <math.h>
#include <string.h>

#define CSB_V22_BRDF_SAMPLES 128u

typedef struct CSB_V22_BRDFSample {
    float cosine, nh, sh;
} CSB_V22_BRDFSample;

static float radical_inverse(unsigned int bits)
{
    bits = (bits << 16) | (bits >> 16);
    bits = ((bits & 0x55555555u) << 1) | ((bits & 0xaaaaaaaau) >> 1);
    bits = ((bits & 0x33333333u) << 2) | ((bits & 0xccccccccu) >> 2);
    bits = ((bits & 0x0f0f0f0fu) << 4) | ((bits & 0xf0f0f0f0u) >> 4);
    bits = ((bits & 0x00ff00ffu) << 8) | ((bits & 0xff00ff00u) >> 8);
    return (float)((double)bits * 2.3283064365386963e-10);
}

static float smith_g1(float cosine, float alpha2)
{
    return 2.0f * cosine /
        (cosine + sqrtf(alpha2 + (1.0f - alpha2) * cosine * cosine));
}

int csb_v22_brdf_lut_build(float *output, size_t output_count)
{
    float next[CSB_V22_BRDF_LUT_FLOATS];
    const float pi = 3.14159265358979323846f;
    int x, y;
    if (!output || output_count < CSB_V22_BRDF_LUT_FLOATS) return 0;
    for (y = 0; y < CSB_V22_BRDF_LUT_SIZE; ++y) {
        CSB_V22_BRDFSample samples[CSB_V22_BRDF_SAMPLES];
        float rough = ((float)y + 0.5f) / CSB_V22_BRDF_LUT_SIZE;
        float alpha = rough * rough;
        float alpha2 = alpha * alpha;
        /* GGX directions depend on roughness and sample index, not Nv. */
        for (unsigned int sample = 0; sample < CSB_V22_BRDF_SAMPLES;
             ++sample) {
            float u = ((float)sample + 0.5f) / CSB_V22_BRDF_SAMPLES;
            float v = radical_inverse(sample);
            float phi = 2.0f * pi * u;
            samples[sample].cosine = cosf(phi);
            samples[sample].nh = sqrtf((1.0f - v) /
                (1.0f + (alpha2 - 1.0f) * v));
            samples[sample].sh = sqrtf(fmaxf(
                0.0f, 1.0f - samples[sample].nh * samples[sample].nh));
        }
        for (x = 0; x < CSB_V22_BRDF_LUT_SIZE; ++x) {
            float nv = ((float)x + 0.5f) / CSB_V22_BRDF_LUT_SIZE;
            float vx = sqrtf(1.0f - nv * nv);
            float g1v = smith_g1(nv, alpha2);
            float a = 0.0f, b = 0.0f;
            unsigned int sample;
            for (sample = 0; sample < CSB_V22_BRDF_SAMPLES; ++sample) {
                float nh = samples[sample].nh;
                float sh = samples[sample].sh;
                float hx = samples[sample].cosine * sh;
                float hz = nh;
                float vh = fmaxf(vx * hx + nv * hz, 0.0f);
                float nl = 2.0f * vh * hz - nv;
                float g, fc, weight;
                if (nl <= 0.0f || vh <= 0.0f) continue;
                g = g1v * smith_g1(nl, alpha2);
                weight = g * vh / (nv * nh);
                fc = powf(1.0f - vh, 5.0f);
                a += (1.0f - fc) * weight;
                b += fc * weight;
            }
            next[(y * CSB_V22_BRDF_LUT_SIZE + x) * 2] =
                a / CSB_V22_BRDF_SAMPLES;
            next[(y * CSB_V22_BRDF_LUT_SIZE + x) * 2 + 1] =
                b / CSB_V22_BRDF_SAMPLES;
        }
    }
    memcpy(output, next, sizeof(next));
    return 1;
}
