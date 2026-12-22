#include "csb_v22_material.h"

#include <math.h>

int csb_v22_material_from_indexed(const uint8_t *indices,
                                   size_t width, size_t height,
                                   const uint8_t palette_rgb6[256][3],
                                   CSB_V22_MaterialPixel *output,
                                   size_t output_count)
{
    size_t i;
    if (!indices || !palette_rgb6 || !output || !width || !height ||
        width > SIZE_MAX / height || width * height > output_count) {
        return 0;
    }
    for (i = 0; i < width * height; ++i) {
        size_t channel;
        const uint8_t *rgb = palette_rgb6[indices[i]];
        for (channel = 0; channel < 3; ++channel) {
            float srgb = (float)rgb[channel] / 63.0f;
            if (srgb > 1.0f) {
                srgb = 1.0f;
            }
            output[i].albedo_linear[channel] = srgb <= 0.04045f
                ? srgb / 12.92f
                : powf((srgb + 0.055f) / 1.055f, 2.4f);
        }
        output[i].normal[0] = 0.0f;
        output[i].normal[1] = 0.0f;
        output[i].normal[2] = 1.0f;
        output[i].roughness = 1.0f;
        output[i].metallic = 0.0f;
    }
    return 1;
}
