#ifndef FIRESTAFF_CSB_V22_RENDER_EXTENT_H
#define FIRESTAFF_CSB_V22_RENDER_EXTENT_H

/* Bound allocation by the previous 4096-square budget while admitting
 * 7680 x 2160 ultrawide output. GPU texture limits are checked separately. */
static inline int csb_v22_render_extent_valid(int width, int height)
{
    return width > 0 && height > 0 && width <= 8192 && height <= 4096 &&
           (unsigned long long)width * (unsigned long long)height <= 16777216ULL;
}

/* Use a depth-aware contact pass for large scaled outputs and a
 * half-resolution cache at native 4K and above. */
static inline int csb_v22_contact_cache_needed(int width, int height,
                                              int scene_width, int scene_height)
{
    return csb_v22_render_extent_valid(width, height) &&
           scene_width > 0 && scene_height > 0 &&
           scene_width <= width && scene_height <= height &&
           (((scene_width < width || scene_height < height) &&
             (unsigned long long)width * (unsigned long long)height >= 12000000ULL) ||
            (scene_width == width && scene_height == height &&
             (unsigned long long)width * (unsigned long long)height >= 8000000ULL));
}

static inline int csb_v22_contact_cache_dimension(int scene_dimension,
                                                  int native_scale)
{
    return native_scale ? (scene_dimension + 1) / 2 : scene_dimension;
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
