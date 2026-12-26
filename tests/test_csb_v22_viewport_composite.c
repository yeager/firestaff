#include "csb_v22_viewport_composite.h"
#include "csb_v22_resolution.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static int check(int variant, int origin_y, int scale)
{
    CSB_V1_BootProfile *profile = NULL;
    uint8_t *view = NULL, *frame = NULL, *before = NULL;
    int frame_w = 320 * scale, frame_h = 200 * scale;
    int view_w = 224 * scale, view_h = 136 * scale;
    size_t frame_bytes = (size_t)frame_w * frame_h * 4u;
    size_t view_bytes = (size_t)view_w * view_h * 4u;
    int x, y, ok = 0;
    profile = (CSB_V1_BootProfile *)calloc(1, sizeof(*profile));
    view = (uint8_t *)malloc(view_bytes);
    frame = (uint8_t *)malloc(frame_bytes);
    before = (uint8_t *)malloc(frame_bytes);
    if (!profile || !view || !frame || !before) goto done;
    profile->variant_id = variant;
    for (y = 0; y < view_h; ++y)
        for (x = 0; x < view_w; ++x) {
            size_t pixel = ((size_t)y * view_w + x) * 4u;
            view[pixel] = (uint8_t)x;
            view[pixel + 1u] = (uint8_t)y;
            view[pixel + 2u] = 77u;
            view[pixel + 3u] = 255u;
        }
    memset(frame, 0x5a, frame_bytes);
    if (!csb_v22_viewport_composite_rgba(
            profile, view, view_bytes, view_w, view_h, view_w * 4,
            frame, frame_bytes, frame_w, frame_h, frame_w * 4)) goto done;
    for (y = 0; y < frame_h; ++y)
        for (x = 0; x < frame_w; ++x) {
            const uint8_t *pixel = frame + ((size_t)y * frame_w + x) * 4u;
            if (x < view_w && y >= origin_y * scale &&
                y < origin_y * scale + view_h) {
                const uint8_t *source = view +
                    ((size_t)(y - origin_y * scale) * view_w + x) * 4u;
                if (memcmp(pixel, source, 4u) != 0) goto done;
            } else if (pixel[0] != 0x5a || pixel[1] != 0x5a ||
                       pixel[2] != 0x5a || pixel[3] != 0x5a) goto done;
        }
    memcpy(before, frame, frame_bytes);
    if (csb_v22_viewport_composite_rgba(
            profile, view, view_bytes - 1u, view_w, view_h, view_w * 4,
            frame, frame_bytes, frame_w, frame_h, frame_w * 4) ||
        memcmp(frame, before, frame_bytes) != 0) goto done;
    ok = 1;
done:
    free(profile); free(view); free(frame); free(before);
    return ok;
}

int main(void)
{
    if (csb_v22_modern_scale_for_output(1280, 800) != 4 ||
        csb_v22_modern_scale_for_output(3840, 2160) != 11 ||
        csb_v22_modern_scale_for_output(7680, 2160) != 11 ||
        csb_v22_modern_scale_for_output(100000, 100000) != CSB_V22_MAX_PAGE_SCALE ||
        csb_v22_modern_scale_for_output(0, 0) != 3 ||
        !check(CSB_V1_VARIANT_FMTOWNS_EN, 33, 11) ||
        !check(CSB_V1_VARIANT_FMTOWNS_JA, 31, 12) ||
        !check(CSB_V1_VARIANT_FMTOWNS_EN, 33, 2) ||
        !check(CSB_V1_VARIANT_FMTOWNS_JA, 31, 2) ||
        !check(CSB_V1_VARIANT_FMTOWNS_EN, 33, 4) ||
        !check(CSB_V1_VARIANT_FMTOWNS_JA, 31, 4)) {
        fputs("FAIL: CSB V2.2 viewport RGBA composition\n", stderr);
        return 1;
    }
    puts("CSB V2.2 F31E/F31J viewport composition: scale=2/4/11/12, source chrome intact, invalid frame unchanged");
    return 0;
}
