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
    int right, left, top, bottom, origin;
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
    /* Keep the original 320x200 HUD together in the middle of the output.
     * Only the world continues into the space on both sides. */
    origin = (width - left - right) / 2;
    memset(&next, 0, sizeof(next));
    next.width = width; next.height = height;
    /* ReDMCSB COORD.C F0635 and DRAWVIEW.C F0097 place the
     * F31 C007 viewport in the left 224x136 part of the source page. */
    next.source[0] = (CSB_V22_HudRect){0, 0, 224, viewport_y};
    /* F31E controls end at row 168. Keep the four blank rows and
     * F0696's 320-wide C015 together so a word spanning column 224
     * stays in one strip. F31J has a 224-wide C015 and independent controls beside it. */
    const int full_message = viewport_y == 33;
    next.source[1] = (CSB_V22_HudRect){0, viewport_y + 136, full_message ? 320 : 224,
                                      200 - viewport_y - 136};
    next.source[2] = (CSB_V22_HudRect){224, 0, 96, full_message ? viewport_y + 136 : 200};
    next.destination[0] = (CSB_V22_HudRect){origin, 0, left, top};
    next.destination[1] = (CSB_V22_HudRect){origin, bottom, full_message ? left + right : left,
                                           height - bottom};
    next.destination[2] = (CSB_V22_HudRect){origin + left, 0, right,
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

int csb_v22_wide_hud_world_rects(const CSB_V22_WideHud *layout,
    CSB_V22_HudRect *rects, int capacity, int *count)
{
    CSB_V22_HudRect result[CSB_V22_HUD_MAX_WORLD_RECTS];
    int edges[8], n=0, edge_count=0;
    if (!rects || !count || capacity<0 || !valid_layout(layout)) return 0;
    edges[edge_count++]=0;
    edges[edge_count++]=layout->height;
    for (int i=0;i<3;++i) {
        const CSB_V22_HudRect *d=&layout->destination[i];
        edges[edge_count++]=d->y;
        edges[edge_count++]=d->y+d->height;
    }
    for (int i=1;i<edge_count;++i) {
        int v=edges[i],j=i;
        while (j>0 && edges[j-1]>v) { edges[j]=edges[j-1]; --j; }
        edges[j]=v;
    }
    for (int band=1;band<edge_count;++band) {
        int y=edges[band-1], bottom=edges[band], x=0;
        if (y==bottom) continue;
        while (x<layout->width) {
            int next=layout->width, covered_until=x;
            for (int i=0;i<3;++i) {
                const CSB_V22_HudRect *d=&layout->destination[i];
                if (y<d->y || y>=d->y+d->height) continue;
                if (d->x<=x && x<d->x+d->width) {
                    if (d->x+d->width>covered_until) covered_until=d->x+d->width;
                } else if (d->x>x && d->x<next) next=d->x;
            }
            if (covered_until>x) { x=covered_until; continue; }
            if (n>=CSB_V22_HUD_MAX_WORLD_RECTS) return 0;
            result[n++]=(CSB_V22_HudRect){x,y,next-x,bottom-y};
            x=next;
        }
    }
    if (n>capacity) return 0;
    memcpy(rects,result,(size_t)n*sizeof(*rects));
    *count=n;
    return 1;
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

int csb_v22_wide_hud_page_scale(int height)
{
    int scale = (height + 199) / 200;
    return scale < 2 ? 2 : scale > 16 ? 16 : scale;
}

static int valid_page(const CSB_V22_HudPage *page)
{
    return page && page->rgba && page->scale >= 2 && page->scale <= 16;
}

/* Page coordinate under a destination pixel center. Centers fall on multiples
 * of 1/(2*destination). A bias of half that step keeps every one of them as
 * far as possible from a boundary, so the GPU sampler agrees. */
static int page_coordinate(int position, int source, int extent, int scale, int destination)
{
    return source * scale + (int)(((2 * (int64_t)position + 1) * extent * scale * 2 + 1) /
        (4 * (int64_t)destination));
}

typedef void (*WritePixels)(void *output, size_t offset, const uint8_t *row,
                            const int *columns, int count, const void *table);

static void write_rgba(void *output, size_t offset, const uint8_t *row,
                       const int *columns, int count, const void *table)
{
    uint8_t *to = (uint8_t *)output + offset;
    (void)table;
    for (int x = 0; x < count; ++x)
        memcpy(to + (size_t)x * 4u, row + (size_t)columns[x] * 4u, 4);
}

static void write_float(void *output, size_t offset, const uint8_t *row,
                        const int *columns, int count, const void *table)
{
    float *to = (float *)output + offset;
    const float *linear = table;
    for (int x = 0; x < count; ++x, to += 4) {
        const uint8_t *from = row + (size_t)columns[x] * 4u;
        for (int c = 0; c < 3; ++c) to[c] = linear[from[c]];
        to[3] = 1.0f;
    }
}

static void write_half(void *output, size_t offset, const uint8_t *row,
                       const int *columns, int count, const void *table)
{
    uint16_t *to = (uint16_t *)output + offset;
    const uint16_t *linear = table;
    for (int x = 0; x < count; ++x, to += 4) {
        const uint8_t *from = row + (size_t)columns[x] * 4u;
        for (int c = 0; c < 3; ++c) to[c] = linear[from[c]];
        to[3] = 0x3c00u;
    }
}

static void composite_page(const CSB_V22_WideHud *layout, const CSB_V22_HudPage *page,
    void *output, size_t stride, WritePixels write, const void *table)
{
    int columns[16384];
    for (int i = 0; i < 3; ++i) {
        const CSB_V22_HudRect *d = &layout->destination[i], *s = &layout->source[i];
        for (int x = 0; x < d->width; ++x)
            columns[x] = page_coordinate(x, s->x, s->width, page->scale, d->width);
        for (int y = 0; y < d->height; ++y) {
            int row = page_coordinate(y, s->y, s->height, page->scale, d->height);
            write(output, (size_t)(d->y + y) * stride + (size_t)d->x * 4u,
                  page->rgba + (size_t)row * 320u * (size_t)page->scale * 4u,
                  columns, d->width, table);
        }
    }
}

int csb_v22_wide_hud_composite_page(const CSB_V22_WideHud *layout,
    const CSB_V22_HudPage *page, uint8_t *destination,
    size_t destination_size, int destination_stride)
{
    if (!valid_page(page) || !destination || !valid_layout(layout) ||
        !has_rows(destination_size, destination_stride, layout->height,
                  (size_t)layout->width * 4u)) return 0;
    composite_page(layout, page, destination, (size_t)destination_stride, write_rgba, NULL);
    return 1;
}

static int valid_hdr_page(const CSB_V22_WideHud *layout, const CSB_V22_HudPage *page,
                          const void *rgba, size_t count)
{
    return valid_page(page) && rgba && valid_layout(layout) &&
        (size_t)layout->width <= SIZE_MAX / (size_t)layout->height / 4u &&
        count >= (size_t)layout->width * (size_t)layout->height * 4u;
}

static float linear_component(int value)
{
    float s = (float)value / 255.0f;
    return s <= 0.04045f ? s / 12.92f : powf((s + 0.055f) / 1.055f, 2.4f);
}

int csb_v22_wide_hud_composite_page_hdr(const CSB_V22_WideHud *layout,
    const CSB_V22_HudPage *page, float *rgba, size_t count)
{
    float linear[256];
    if (!valid_hdr_page(layout, page, rgba, count)) return 0;
    for (int i = 0; i < 256; ++i) linear[i] = linear_component(i);
    composite_page(layout, page, rgba, (size_t)layout->width * 4u, write_float, linear);
    return 1;
}

int csb_v22_wide_hud_composite_page_hdr_half(const CSB_V22_WideHud *layout,
    const CSB_V22_HudPage *page, uint16_t *rgba, size_t count)
{
    uint16_t linear[256];
    if (!valid_hdr_page(layout, page, rgba, count)) return 0;
    for (int i = 0; i < 256; ++i) linear[i] = csb_v22_float_to_half(linear_component(i));
    composite_page(layout, page, rgba, (size_t)layout->width * 4u, write_half, linear);
    return 1;
}
