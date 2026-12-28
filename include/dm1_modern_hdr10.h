#ifndef DM1_MODERN_HDR10_H
#define DM1_MODERN_HDR10_H

#include <math.h>
#include <stdint.h>

/* SDL's linear HDR renderer converts scRGB to the display colorspace.
 * Values are relative to the renderer's SDR white point. */
static inline void dm1_modern_hdr_linear_rgb(const float rgb[3], float exposure,
                                              float headroom, float out[3])
{
    float c[3], peak = 0.0f, mapped;
    if (!isfinite(exposure) || exposure <= 0.0f) exposure = 1.0f;
    if (!isfinite(headroom) || headroom < 1.0f) headroom = 1.0f;
    for (int i = 0; i < 3; ++i) {
        float v = rgb[i] * exposure;
        c[i] = isfinite(v) ? fmaxf(0.0f, v) : 0.0f;
        peak = fmaxf(peak, c[i]);
    }
    mapped = peak;
    if (peak > 1.0f) {
        float range = headroom - 1.0f;
        mapped = range > 0.0f ? 1.0f + range * ((peak - 1.0f) /
                 ((peak - 1.0f) + range)) : 1.0f;
    }
    for (int i = 0; i < 3; ++i)
        out[i] = peak > 0.0f ? c[i] * (mapped / peak) : 0.0f;
}

/* Source UI is sRGB encoded. Convert it to the linear renderer's space. */
static inline float dm1_modern_srgb8_linear(uint8_t value)
{
    float v = (float)value / 255.0f;
    return v <= 0.04045f ? v / 12.92f : powf((v + 0.055f) / 1.055f, 2.4f);
}

#endif
