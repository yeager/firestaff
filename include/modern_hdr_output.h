#ifndef FIRESTAFF_MODERN_HDR_OUTPUT_H
#define FIRESTAFF_MODERN_HDR_OUTPUT_H

#include <math.h>
#include <stddef.h>

/* SDL linear sRGB uses 1.0 for SDR white. Preserve the SDR presentation
 * below white and smoothly extend scene highlights into display headroom. */
static inline float modern_hdr_srgb_linear(unsigned char value)
{
    float s = (float)value / 255.0f;
    return s <= 0.04045f ? s / 12.92f : powf((s + 0.055f) / 1.055f, 2.4f);
}

static inline void modern_hdr_pixel_lut(const unsigned char rgba[4],
                                    const float rgb[3], float exposure,
                                    float headroom, const float lut[256], float out[4])
{
    if (!isfinite(exposure) || exposure <= 0.0f) exposure = 1.0f;
    if (!isfinite(headroom) || headroom < 1.0f) headroom = 1.0f;
    headroom = fminf(headroom, 64.0f);
    float peak = 0.0f;
    for (int c = 0; c < 3; ++c) {
        float v = rgb && isfinite(rgb[c]) ? fminf(1000000.0f, fmaxf(0.0f, rgb[c] * exposure)) : 0.0f;
        peak = fmaxf(peak, v);
    }
    float extra = 0.0f;
    if (peak > 1.0f && headroom > 1.0f) {
        float d = peak - 1.0f;
        extra = (headroom - 1.0f) * d / (d + headroom - 1.0f);
    }
    for (int c = 0; c < 3; ++c) {
        float v = lut ? lut[rgba[c]] : modern_hdr_srgb_linear(rgba[c]);
        float channel = rgb && isfinite(rgb[c]) ? fminf(1000000.0f, fmaxf(0.0f, rgb[c] * exposure)) : 0.0f;
        out[c] = v + (peak > 0.0f ? extra * channel / peak : 0.0f);
    }
    out[3] = 1.0f;
}
static inline void modern_hdr_pixel(const unsigned char rgba[4],
                                    const float rgb[3], float exposure,
                                    float headroom, float out[4])
{
    modern_hdr_pixel_lut(rgba, rgb, exposure, headroom, NULL, out);
}
#endif
