#ifndef CSB_V22_RESOLUTION_H
#define CSB_V22_RESOLUTION_H

/* Bound the source-page multiplier while allowing high-resolution Modern
 * rendering. Wide displays retain the source camera framing. */
#define CSB_V22_MAX_PAGE_SCALE 12
static inline int csb_v22_modern_scale_for_output(int width, int height)
{
    if (width <= 0 || height <= 0) return 3;
    int sx = (width - 1) / 320 + 1;
    int sy = (height - 1) / 200 + 1;
    int scale = sx < sy ? sx : sy;
    if (scale < 3) scale = 3;
    if (scale > CSB_V22_MAX_PAGE_SCALE) scale = CSB_V22_MAX_PAGE_SCALE;
    return scale;
}

#endif
