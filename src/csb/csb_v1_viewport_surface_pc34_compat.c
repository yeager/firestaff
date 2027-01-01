#include "csb_v1_viewport_surface_pc34_compat.h"
#include "csb_v1_fmtowns_f0115_scale.h"

static const char s_source_evidence[] =
    "ReDMCSB VIEWPORT.C:21-23,62-96 M091_BITPLANE_SIZE(224,136); "
    "CSBWin Viewport.cpp source screen rectangle (48,33,224,136).";

int csb_v1_viewport_screen_surface_pc34(
    uint8_t *screen_pixels, size_t screen_byte_count,
    int screen_width, int screen_height,
    uint8_t **out_viewport_pixels, int *out_stride)
{
    size_t required_bytes;
    size_t offset;

    if (out_viewport_pixels) *out_viewport_pixels = NULL;
    if (out_stride) *out_stride = 0;
    if (!screen_pixels || !out_viewport_pixels || !out_stride ||
        screen_width <= 0 || screen_height <= 0 ||
        screen_width < CSB_V1_VIEWPORT_SCREEN_X_PC34 +
            CSB_V1_VIEWPORT_SCREEN_WIDTH_PC34 ||
        screen_height < CSB_V1_VIEWPORT_SCREEN_Y_PC34 +
            CSB_V1_VIEWPORT_SCREEN_HEIGHT_PC34) {
        return 0;
    }
    required_bytes = (size_t)screen_width * (size_t)screen_height;
    if (screen_byte_count < required_bytes) return 0;
    offset = (size_t)CSB_V1_VIEWPORT_SCREEN_Y_PC34 *
             (size_t)screen_width + CSB_V1_VIEWPORT_SCREEN_X_PC34;
    *out_viewport_pixels = screen_pixels + offset;
    *out_stride = screen_width;
    return 1;
}

const char *csb_v1_viewport_screen_surface_source_evidence_pc34(void)
{
    return s_source_evidence;
}

int csb_v1_viewport_surface_blit_projectile_pc34(
    uint8_t *viewport, int stride, const uint8_t *source,
    int source_width, int source_height, int x, int y,
    int draw_width, int draw_height, int flip_flags)
{
    int dy;
    if (!viewport || !source || stride < CSB_V1_VIEWPORT_SCREEN_WIDTH_PC34 ||
        source_width <= 0 || source_height <= 0 ||
        draw_width <= 0 || draw_height <= 0) return 0;

    /* DUNVIEW.C F0115:5896-5900 uses local C2944/C2945 coordinates.
     * Match the existing host sprite sampling and clip to C224 x C136. */
    for (dy = 0; dy < draw_height; ++dy) {
        const int64_t dest_y = (int64_t)y + dy;
        int sy = (int)((int64_t)dy * source_height / draw_height);
        int dx;
        if (dest_y < 0 || dest_y >= CSB_V1_VIEWPORT_SCREEN_HEIGHT_PC34)
            continue;
        if (flip_flags & 2) sy = source_height - 1 - sy;
        for (dx = 0; dx < draw_width; ++dx) {
            const int64_t dest_x = (int64_t)x + dx;
            int sx = (int)((int64_t)dx * source_width / draw_width);
            uint8_t color;
            if (dest_x < 0 || dest_x >= CSB_V1_VIEWPORT_SCREEN_WIDTH_PC34)
                continue;
            if (flip_flags & 1) sx = source_width - 1 - sx;
            color = source[(size_t)sy * (size_t)source_width + (size_t)sx];
            if (color != 10)
                viewport[(size_t)dest_y * (size_t)stride + (size_t)dest_x] = color;
        }
    }
    return 1;
}

int csb_v1_fmtowns_f0115_blit_scaled(
    uint8_t *viewport, int stride, const uint8_t *source,
    int source_width, int source_height, int x, int y,
    int draw_width, int draw_height, int transparent_color,
    const uint8_t palette[16], int bitmap_flip)
{
    return csb_v1_media720_f0115_blit_scaled(0, viewport, stride, source,
        source_width, source_height, x, y, draw_width, draw_height,
        transparent_color, palette, bitmap_flip);
}

int csb_v1_media720_f0115_blit_scaled(
    int amiga, uint8_t *viewport, int stride, const uint8_t *source,
    int source_width, int source_height, int x, int y,
    int draw_width, int draw_height, int transparent_color,
    const uint8_t palette[16], int bitmap_flip)
{
    int dy;
    if (!viewport || !source || stride < CSB_V1_VIEWPORT_SCREEN_WIDTH_PC34 ||
        source_width <= 0 || source_height <= 0 ||
        draw_width <= 0 || draw_height <= 0) return 0;
    /* BLTSHRNK.C F0129/F0720/F0721 start each 6-bit accumulator
     * at half the truncated ratio; Amiga has its own F0129. F0791 clips after scaling. */
    for (dy = 0; dy < draw_height; ++dy) {
        int64_t dest_y = (int64_t)y + dy;
        /* F0675 flips the scaled bitmap before F0791 draws it. */
        int sy = csb_v1_media720_f0129_sample(amiga, source_height, draw_height,
            (bitmap_flip & 2) ? draw_height - 1 - dy : dy);
        int dx;
        if (dest_y < 0 || dest_y >= CSB_V1_VIEWPORT_SCREEN_HEIGHT_PC34) continue;
        for (dx = 0; dx < draw_width; ++dx) {
            int64_t dest_x = (int64_t)x + dx;
            int sx;
            uint8_t color;
            if (dest_x < 0 || dest_x >= CSB_V1_VIEWPORT_SCREEN_WIDTH_PC34) continue;
            sx = csb_v1_media720_f0129_sample(amiga, source_width, draw_width,
                (bitmap_flip & 1) ? draw_width - 1 - dx : dx);
            color = source[(size_t)sy * (size_t)source_width + (size_t)sx];
            if (palette) color = palette[color & 15u];
            if (transparent_color >= 0 && color == (uint8_t)transparent_color) continue;
            viewport[(size_t)dest_y * (size_t)stride + (size_t)dest_x] = color;
        }
    }
    return 1;
}

int csb_v1_viewport_surface_blit_creature_pc34(
    uint8_t *viewport, int stride, const uint8_t *source,
    int source_width, int source_height, int x, int y, int mirror,
    int transparent_color, const uint8_t palette[16])
{
    int sy;
    if (!viewport || !source || !palette || stride < CSB_V1_VIEWPORT_SCREEN_WIDTH_PC34 ||
        source_width <= 0 || source_height <= 0) return 0;
    /* F0791:3394-3420 and F0635:2388-2410 clip the bitmap to C004.
     * Preserve the source offsets when the C3200 anchor crosses an edge. */
    for (sy = 0; sy < source_height; ++sy) {
        const int64_t dy = (int64_t)y + sy;
        int sx;
        if (dy < 0 || dy >= CSB_V1_VIEWPORT_SCREEN_HEIGHT_PC34) continue;
        for (sx = 0; sx < source_width; ++sx) {
            const int64_t dx = (int64_t)x + sx;
            uint8_t color;
            if (dx < 0 || dx >= CSB_V1_VIEWPORT_SCREEN_WIDTH_PC34) continue;
            color = source[(size_t)sy * (size_t)source_width +
                           (size_t)(mirror ? source_width - 1 - sx : sx)];
            if (transparent_color >= 0 && color == (uint8_t)transparent_color)
                continue;
            viewport[(size_t)dy * (size_t)stride + (size_t)dx] = palette[color & 15u];
        }
    }
    return 1;
}
