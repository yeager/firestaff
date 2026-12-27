#include "csb_v22_viewport_composite.h"
#include "csb_v22_resolution.h"

#include <string.h>

int csb_v22_viewport_composite_rgba(
    const CSB_V1_BootProfile *profile,
    const uint8_t *viewport_rgba, size_t viewport_size,
    int viewport_width, int viewport_height, int viewport_stride,
    uint8_t *frame_rgba, size_t frame_size,
    int frame_width, int frame_height, int frame_stride)
{
    int scale, origin_x, origin_y, row;
    size_t view_row, frame_row;
    if (!profile || !viewport_rgba || !frame_rgba ||
        (profile->variant_id != CSB_V1_VARIANT_FMTOWNS_EN &&
         profile->variant_id != CSB_V1_VARIANT_FMTOWNS_JA) ||
        frame_width < 320 || frame_width > 320 * CSB_V22_MAX_PAGE_SCALE ||
        frame_width % 320 || frame_height < 200 ||
        frame_height != frame_width / 320 * 200)
        return 0;
    scale = frame_width / 320;
    if (viewport_width != 224 * scale ||
        viewport_height != 136 * scale ||
        viewport_stride < viewport_width * 4 ||
        frame_stride < frame_width * 4) return 0;
    view_row = (size_t)viewport_width * 4u;
    frame_row = (size_t)frame_width * 4u;
    if (viewport_size < (size_t)(viewport_height - 1) *
                        (size_t)viewport_stride + view_row ||
        frame_size < (size_t)(frame_height - 1) *
                     (size_t)frame_stride + frame_row)
        return 0;
    /* ReDMCSB COORD.C F0635 C696 C007 is 224x136. The retained
     * F31E/F31J layout owner resolves (0,33)/(0,31) respectively. */
    csb_v1_boot_viewport_origin_pc34(profile, &origin_x, &origin_y);
    if (origin_x < 0 || origin_y < 0 ||
        origin_x + 224 > 320 || origin_y + 136 > 200) return 0;
    for (row = 0; row < viewport_height; ++row)
        memcpy(frame_rgba + (size_t)(origin_y * scale + row) *
                            frame_stride + (size_t)origin_x * scale * 4u,
               viewport_rgba + (size_t)row * viewport_stride,
               view_row);
    return 1;
}
