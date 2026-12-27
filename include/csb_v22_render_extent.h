#ifndef FIRESTAFF_CSB_V22_RENDER_EXTENT_H
#define FIRESTAFF_CSB_V22_RENDER_EXTENT_H

/* Bound allocation by the previous 4096-square budget while admitting
 * 7680 x 2160 ultrawide output. GPU texture limits are checked separately. */
static inline int csb_v22_render_extent_valid(int width, int height)
{
    return width > 0 && height > 0 && width <= 8192 && height <= 4096 &&
           (unsigned long long)width * (unsigned long long)height <= 16777216ULL;
}

#endif
