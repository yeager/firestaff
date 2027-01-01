#include "m11_modern_page_pictures.h"
#include "m11_modern_item_pictures.h"

#include <stddef.h>
#include <string.h>

enum { W = 320, H = 200, CODES = M11_PAGE_WINDOW - 1, SIEVE = 4096 };
static const uint64_t ACROSS = 0x9E3779B97F4A7C15u, DOWN = 0xC2B2AE3D27D4EB4Fu;

typedef struct {
    uint64_t pattern;
    const char *name;
    int8_t x, y, width, height; /* The picture's place from the window's corner. */
    int8_t ground_x, ground_y, ink_x, ink_y; /* From the picture's corner. */
    int8_t inked;
} Part;

#ifndef M11_PAGE_PATTERNS /* The test has a list of its own. */
#define M11_PAGE_PATTERNS "m11_modern_page_patterns.inc"
#endif
static const Part PARTS[] = {
#include M11_PAGE_PATTERNS
};
enum { PART_COUNT = (int)(sizeof(PARTS) / sizeof(PARTS[0])) };

/* Whether a pixel equals the next one and the one below. */
static uint64_t code(const uint8_t *at, int stride)
{
    return 1u + (at[0] == at[1]) + 2u * (at[0] == at[stride]);
}

static uint64_t power(uint64_t base, int n)
{
    uint64_t value = 1;
    while (n-- > 0) value *= base;
    return value;
}

uint64_t m11_modern_page_pattern(const uint8_t *window, int stride)
{
    uint64_t pattern = 0;
    for (int y = 0; y < CODES; ++y) {
        uint64_t row = 0;
        for (int x = 0; x < CODES; ++x) row = row * ACROSS + code(window + y * stride + x, stride);
        pattern = pattern * DOWN + row;
    }
    return pattern ? pattern : 1;
}

/* Calls back for every window of the page that passes the sieve, from rolling
 * sums over its rows and columns. */
typedef int (*Found)(void *context, int x, int y, uint64_t pattern);

static void scan(const uint8_t *page, const uint8_t sieve[SIEVE], Found found, void *context)
{
    uint64_t rows[CODES][W], columns[W];
    const uint64_t leave_row = power(ACROSS, CODES), leave_column = power(DOWN, CODES);
    memset(rows, 0, sizeof(rows));
    memset(columns, 0, sizeof(columns));
    for (int y = 0; y < H - 1; ++y) {
        uint64_t *row = rows[y % CODES], sum = 0;
        const uint8_t *line = page + y * W;
        for (int x = 0; x < W - 1; ++x) {
            const int first = x - CODES + 1;
            sum = sum * ACROSS + code(line + x, W);
            if (first > 0) sum -= leave_row * code(line + first - 1, W);
            if (first < 0) continue;
            const uint64_t pattern = columns[first] =
                columns[first] * DOWN + sum - leave_column * row[first];
            row[first] = sum;
            if (y >= CODES - 1 && sieve[pattern >> 52] &&
                found(context, first, y - CODES + 1, pattern)) return;
        }
    }
}

typedef struct { uint64_t pattern; int x, y, found; } Search;

static int search_found(void *context, int x, int y, uint64_t pattern)
{
    Search *search = context;
    if (pattern != search->pattern) return 0;
    search->x = x;
    search->y = y;
    return search->found = 1;
}

int m11_modern_page_search(const uint8_t *page, uint64_t pattern, int *x, int *y)
{
    uint8_t sieve[SIEVE] = {0};
    Search search = {pattern, 0, 0, 0};
    sieve[pattern >> 52] = 1;
    scan(page, sieve, search_found, &search);
    if (!search.found) return 0;
    *x = search.x;
    *y = search.y;
    return 1;
}

typedef struct {
    const uint8_t *page;
    int viewport_x, viewport_y, skip, count;
    M11_PagePart *parts;
} Listing;

static int list_found(void *context, int x, int y, uint64_t pattern)
{
    Listing *list = context;
    for (int i = 0; i < PART_COUNT; ++i) {
        const Part *known = &PARTS[i];
        if (known->pattern != pattern) continue;
        M11_PagePart part = {.x = x + known->x, .y = y + known->y,
            .width = known->width, .height = known->height, .inked = known->inked};
        const int ground_x = part.x + known->ground_x, ground_y = part.y + known->ground_y;
        const int ink_x = part.x + known->ink_x, ink_y = part.y + known->ink_y;
        if (part.x < 0 || part.y < 0 || part.x + part.width > W || part.y + part.height > H ||
            ground_x < 0 || ground_y < 0 || ground_x >= W || ground_y >= H ||
            ink_x < 0 || ink_y < 0 || ink_x >= W || ink_y >= H ||
            (list->skip && part.x + part.width > list->viewport_x && part.x < list->viewport_x + 224 &&
             part.y + part.height > list->viewport_y && part.y < list->viewport_y + 136)) continue;
        for (int k = 0; k < list->count; ++k) {
            const M11_PagePart *other = &list->parts[k];
            if (part.x < other->x + other->width && other->x < part.x + part.width &&
                part.y < other->y + other->height && other->y < part.y + part.height) return 0;
        }
        part.rgba = m11_modern_page_picture(known->name, &part.pictureWidth, &part.pictureHeight);
        if (!part.rgba) continue;
        part.ground = list->page[ground_y * W + ground_x];
        part.ink = list->page[ink_y * W + ink_x];
        list->parts[list->count++] = part;
        break;
    }
    return list->count == M11_PAGE_PARTS;
}

enum { SHAPES = 8, EMPTY_HAND = 201 };
static struct { int icon, x, y; uint8_t pixels[256]; } shapes[SHAPES];
static int shape_count, shape_cursor;

void m11_modern_page_note_shape(const uint8_t *page, int width, int height,
    int icon, int x, int y)
{
    int i = 0;
    if (!page || width != W || height != H || x < 0 || y < 0 || x > W - 16 || y > H - 16) return;
    while (i < shape_count && (shapes[i].x != x || shapes[i].y != y)) ++i;
    if (i == shape_count) {
        if (shape_count < SHAPES) ++shape_count;
        else i = shape_cursor++ % SHAPES;
    }
    shapes[i].icon = icon;
    shapes[i].x = x;
    shapes[i].y = y;
    for (int row = 0; row < 16; ++row) memcpy(shapes[i].pixels + row * 16, page + (y + row) * W + x, 16);
}

static void list_shape(Listing *list, const uint8_t *drawn, int i)
{
    const uint8_t *noted = shapes[i].pixels, *at = drawn + shapes[i].y * W + shapes[i].x;
    uint8_t ground = 0;
    int kept = 0, bank = -1, clear = -1;
    /* Atari ST 2.1 moves its HUD to the colors from 16. */
    for (int k = 0; k < 256; ++k) {
        const int now = at[k / 16 * W + k % 16];
        if (noted[k]) ground = noted[k];
        if (now % 16) {
            if (bank < 0) bank = now - noted[k];
            if ((bank != 0 && bank != 16) || now != noted[k] + bank) return;
            ++kept;
        }
    }
    for (int k = 0; k < 255 && clear < 0; ++k)
        if (k % 16 < 15 && noted[k] == ground && noted[k + 1] == ground) clear = k;
    if (kept < 32 || clear < 0 || list->count == M11_PAGE_PARTS) return;
    const uint8_t *under = list->page + (shapes[i].y + clear / 16) * W + shapes[i].x + clear % 16;
    M11_PagePart part = {.x = shapes[i].x, .y = shapes[i].y, .width = 16, .height = 16,
        .ground = under[0], .ink = under[0], .inked = M11_PAGE_DARK,
        .pictureWidth = 192, .pictureHeight = 192};
    if (under[0] != under[1]) return;
    if (shapes[i].icon == EMPTY_HAND)
        part.rgba = m11_modern_page_picture("page-empty-hand", &part.pictureWidth, &part.pictureHeight);
    else part.rgba = m11_modern_item_picture(shapes[i].icon);
    if (part.rgba) list->parts[list->count++] = part;
}

int m11_modern_page_parts(const uint8_t *page, const uint8_t *drawn, int viewportX, int viewportY,
    int skipViewport, M11_PagePart parts[M11_PAGE_PARTS])
{
    static uint8_t sieve[SIEVE];
    Listing list = {page, viewportX, viewportY, skipViewport, 0, parts};
    for (int i = 0; i < PART_COUNT; ++i) sieve[PARTS[i].pattern >> 52] = 1;
    scan(page, sieve, list_found, &list);
    for (int i = 0; i < shape_count; ++i) list_shape(&list, drawn, i);
    return list.count;
}

void m11_modern_page_draw(const M11_PagePart *part, const uint8_t palette[256][3],
    int scale, uint8_t *rgba)
{
    const int width = part->width * scale, height = part->height * scale;
    const int n = scale < 6 ? 12 / (scale < 2 ? 2 : scale) : 2;
    const uint8_t *ground = palette[part->ground], *ink = palette[part->ink];
    for (int y = 0; y < height; ++y) {
        uint8_t *to = rgba + ((size_t)(part->y * scale + y) * (size_t)(W * scale) +
                              (size_t)(part->x * scale)) * 4u;
        for (int x = 0; x < width; ++x, to += 4) {
            int sum[3] = {0}, alpha = 0;
            for (int k = 0; k < n * n; ++k) {
                const int sx = (2 * (n * x + k % n) + 1) * part->pictureWidth / (2 * n * width);
                const int sy = (2 * (n * y + k / n) + 1) * part->pictureHeight / (2 * n * height);
                const uint8_t *from = part->rgba + 4 * (sy * part->pictureWidth + sx);
                for (int c = 0; c < 3; ++c) {
                    int value = from[c];
                    if (part->inked == M11_PAGE_DARK) value /= 4;
                    else if (part->inked) value = value < 128 ? ink[c] * value / 128 :
                        ink[c] + (255 - ink[c]) * (value - 128) / 127;
                    sum[c] += value * from[3];
                }
                alpha += from[3];
            }
            for (int c = 0; c < 3; ++c)
                to[c] = (uint8_t)((sum[c] + (n * n * 255 - alpha) * ground[c]) / (n * n * 255));
            to[3] = 255;
        }
    }
}
