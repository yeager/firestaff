#include "csb_v22_wide_hud.h"
#include "csb_v22_half.h"

#include <stdint.h>
#include <math.h>
#include <string.h>

static int scaled(int n, int height)
{
    return (int)(((int64_t)n * height + 100) / 200);
}

int csb_v22_wide_hud_layout(int width, int height, int viewport_y,
                            CSB_V22_WideHud *output)
{
    CSB_V22_WideHud next;
    int right, left, top, bottom;
    if (!output || width < 1 || height < 1 || width > 16384 || height > 16384 ||
        (int64_t)width * 5 < (int64_t)height * 8 ||
        (int64_t)width * 9 > (int64_t)height * 32 ||
        (viewport_y != 31 && viewport_y != 33)) return 0;
    right = scaled(96, height);
    left = scaled(224, height);
    top = scaled(viewport_y, height);
    bottom = scaled(viewport_y + 136, height);
    if (right < 1 || left < 1 || top < 1 || bottom >= height ||
        left > width - right) return 0;
    memset(&next, 0, sizeof(next));
    next.width = width; next.height = height;
    /* ReDMCSB COORD.C F0635 and DRAWVIEW.C F0097 place the
     * F31 C007 viewport in the left 224x136 part of the source page. */
    next.source[0] = (CSB_V22_HudRect){0, 0, 224, viewport_y};
    /* F31E controls end at row 168. Keep the four blank rows and
     * F0696's 320-wide C015 together so a word spanning column 224
     * cannot split when the controls move to the right edge. F31J
     * has a 224-wide C015 and independent controls beside it. */
    const int full_message = viewport_y == 33;
    next.source[1] = (CSB_V22_HudRect){0, viewport_y + 136, full_message ? 320 : 224,
                                      200 - viewport_y - 136};
    next.source[2] = (CSB_V22_HudRect){224, 0, 96, full_message ? viewport_y + 136 : 200};
    next.destination[0] = (CSB_V22_HudRect){0, 0, left, top};
    next.destination[1] = (CSB_V22_HudRect){0, bottom, full_message ? left + right : left,
                                           height - bottom};
    next.destination[2] = (CSB_V22_HudRect){width - right, 0, right,
                                           full_message ? bottom : height};
    *output = next;
    return 1;
}

static int valid_layout(const CSB_V22_WideHud *layout)
{
    CSB_V22_WideHud expected;
    if (!layout || !csb_v22_wide_hud_layout(layout->width, layout->height,
            layout->source[0].height, &expected)) return 0;
    return !memcmp(layout, &expected, sizeof(expected));
}

int csb_v22_wide_hud_hit(const CSB_V22_WideHud *layout, int x, int y,
                         int *source_x, int *source_y)
{
    if (!source_x || !source_y || !valid_layout(layout)) return 0;
    for (int i = 0; i < 3; ++i) {
        const CSB_V22_HudRect *d = &layout->destination[i], *s = &layout->source[i];
        if (x >= d->x && x < d->x + d->width &&
            y >= d->y && y < d->y + d->height) {
            *source_x = s->x + (int)((int64_t)(x - d->x) * s->width / d->width);
            *source_y = s->y + (int)((int64_t)(y - d->y) * s->height / d->height);
            return 1;
        }
    }
    return 0;
}

static int has_rows(size_t size, int stride, int rows, size_t bytes)
{
    return stride > 0 && rows > 0 && (size_t)stride >= bytes && size >= bytes &&
        (rows == 1 || (size - bytes) / (size_t)(rows - 1) >= (size_t)stride);
}

int csb_v22_wide_hud_composite(const CSB_V22_WideHud *layout,
                               const uint8_t *source, size_t source_size,
                               int source_stride, uint8_t *destination,
                               size_t destination_size, int destination_stride)
{
    if (!source || !destination || source == destination || !valid_layout(layout) ||
        !has_rows(source_size, source_stride, 200, 320u * 4u) ||
        !has_rows(destination_size, destination_stride, layout->height,
                  (size_t)layout->width * 4u)) return 0;
    for (int i = 0; i < 3; ++i) {
        const CSB_V22_HudRect *d = &layout->destination[i], *s = &layout->source[i];
        for (int y = 0; y < d->height; ++y) {
            int sy = s->y + (int)((int64_t)y * s->height / d->height);
            uint8_t *row = destination + (size_t)(d->y + y) * destination_stride;
            const uint8_t *src = source + (size_t)sy * source_stride;
            for (int x = 0; x < d->width; ++x) {
                int sx = s->x + (int)((int64_t)x * s->width / d->width);
                memcpy(row + (size_t)(d->x + x) * 4u, src + (size_t)sx * 4u, 4);
            }
        }
    }
    return 1;
}

int csb_v22_wide_hud_composite_hdr(const CSB_V22_WideHud *layout,
    const uint8_t *indices, const uint8_t palette[256][3],
    float *rgba, size_t count)
{
    float linear[64], colors[256][4];
    int source_x[16384];
    if (!indices || !palette || !rgba || !valid_layout(layout) ||
        (size_t)layout->width > SIZE_MAX / (size_t)layout->height / 4u ||
        count < (size_t)layout->width * (size_t)layout->height * 4u) return 0;
    for (int i = 0; i < 256; ++i)
        for (int c = 0; c < 3; ++c)
            if (palette[i][c] > 63) return 0;
    for (int i = 0; i < 64; ++i) {
        float s = (float)((i << 2) | (i >> 4)) / 255.0f;
        linear[i] = s <= 0.04045f ? s / 12.92f : powf((s + 0.055f) / 1.055f, 2.4f);
    }
    for (int i = 0; i < 256; ++i) {
        for (int c = 0; c < 3; ++c) colors[i][c] = linear[palette[i][c]];
        colors[i][3] = 1.0f;
    }
    for (int i = 0; i < 3; ++i) {
        const CSB_V22_HudRect *d = &layout->destination[i], *s = &layout->source[i];
        for (int x = 0; x < d->width; ++x)
            source_x[x] = s->x + (int)((int64_t)x * s->width / d->width);
        for (int y = 0; y < d->height; ++y) {
            int sy = s->y + (int)((int64_t)y * s->height / d->height);
            float *row = rgba + ((size_t)(d->y + y) * layout->width + d->x) * 4u;
            const uint8_t *src = indices + sy * 320;
            /* Integer HUD scaling often repeats source rows. Copy the
             * already converted span instead of expanding each pixel again. */
            if (y && sy == s->y + (int)((int64_t)(y - 1) * s->height / d->height)) {
                memcpy(row, row - (size_t)layout->width * 4u,
                       (size_t)d->width * 4u * sizeof(float));
                continue;
            }
            for (int x = 0; x < d->width; ++x) {
                memcpy(row + (size_t)x * 4u, colors[src[source_x[x]]], 4u * sizeof(float));
            }
        }
    }
    return 1;
}

int csb_v22_wide_hud_composite_hdr_half(const CSB_V22_WideHud *layout,
    const uint8_t *indices, const uint8_t palette[256][3],
    uint16_t *rgba, size_t count)
{
    float linear[64];
    uint16_t colors[256][4];
    int source_x[16384];
    if (!indices || !palette || !rgba || !valid_layout(layout) ||
        (size_t)layout->width > SIZE_MAX / (size_t)layout->height / 4u ||
        count < (size_t)layout->width * (size_t)layout->height * 4u) return 0;
    for (int i = 0; i < 256; ++i)
        for (int c = 0; c < 3; ++c)
            if (palette[i][c] > 63) return 0;
    for (int i = 0; i < 64; ++i) {
        float s = (float)((i << 2) | (i >> 4)) / 255.0f;
        linear[i] = s <= 0.04045f ? s / 12.92f : powf((s + 0.055f) / 1.055f, 2.4f);
    }
    for (int i = 0; i < 256; ++i) {
        for (int c = 0; c < 3; ++c) colors[i][c] = csb_v22_float_to_half(linear[palette[i][c]]);
        colors[i][3] = 0x3c00u;
    }
    for (int i = 0; i < 3; ++i) {
        const CSB_V22_HudRect *d = &layout->destination[i], *s = &layout->source[i];
        for (int x = 0; x < d->width; ++x)
            source_x[x] = s->x + (int)((int64_t)x * s->width / d->width);
        for (int y = 0; y < d->height; ++y) {
            int sy = s->y + (int)((int64_t)y * s->height / d->height);
            uint16_t *row = rgba + ((size_t)(d->y + y) * layout->width + d->x) * 4u;
            const uint8_t *src = indices + sy * 320;
            /* Integer HUD scaling often repeats source rows. Copy the
             * already converted span instead of expanding each pixel again. */
            if (y && sy == s->y + (int)((int64_t)(y - 1) * s->height / d->height)) {
                memcpy(row, row - (size_t)layout->width * 4u,
                       (size_t)d->width * 4u * sizeof(uint16_t));
                continue;
            }
            for (int x = 0; x < d->width; ++x) {
                memcpy(row + (size_t)x * 4u, colors[src[source_x[x]]], 4u * sizeof(uint16_t));
            }
        }
    }
    return 1;
}
