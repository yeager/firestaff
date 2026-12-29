#ifndef FIRESTAFF_CSB_V22_RENDER_EXTENT_H
#define FIRESTAFF_CSB_V22_RENDER_EXTENT_H

/* Bound allocation by the previous 4096-square budget while admitting
 * 7680 x 2160 ultrawide output. GPU texture limits are checked separately. */
static inline int csb_v22_render_extent_valid(int width, int height)
{
    return width > 0 && height > 0 && width <= 8192 && height <= 4096 &&
           (unsigned long long)width * (unsigned long long)height <= 16777216ULL;
}

/* Cache at scene resolution when large outputs upscale the scene.
 * At 4K, measurements favor the extra pass when each scene axis is at
 * most 80 percent of the output. Near-native 4K retains direct evaluation.
 * Ultrawide outputs keep their existing cache policy. */
static inline int csb_v22_contact_cache_needed(int width, int height,
                                              int scene_width, int scene_height)
{
    unsigned long long output_pixels;
    if (!csb_v22_render_extent_valid(width, height) ||
        scene_width <= 0 || scene_height <= 0 ||
        scene_width > width || scene_height > height ||
        (scene_width == width && scene_height == height)) return 0;
    output_pixels = (unsigned long long)width * height;
    return output_pixels >= 12000000ULL ||
           (output_pixels >= 8000000ULL &&
            5ULL * scene_width <= 4ULL * width &&
            5ULL * scene_height <= 4ULL * height);
}

/* UI scales are whole percentages. Avoid rounding an exact integer upward
 * because a percentage such as 0.60 is not exactly representable in float.
 * Preserve fractional scales used by other renderer callers. */
static inline int csb_v22_scaled_dimension(int dimension, float scale)
{
    int percent, rounded;
    float scaled;
    if (dimension < 1 || dimension > 8192 || !(scale >= 0.5f && scale <= 1.0f))
        return 0;
    percent = (int)(scale * 100.0f + 0.5f);
    if (scale == (float)percent / 100.0f)
        return (dimension * percent + 99) / 100;
    scaled = dimension * scale;
    rounded = (int)scaled;
    return rounded + (scaled > (float)rounded);
}

#endif
