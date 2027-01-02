#include "dm1_modern_dialog.h"

#include <math.h>
#include <stdlib.h>
#include <string.h>

enum { LEFT = 0, TOP = 33, WIDTH = 224, HEIGHT = 136, PAGE_W = 320 };

static int light(int color) { return (color & 15) == 2 || (color & 15) == 13; }

void dm1_modern_dialog_clean(const uint8_t page[320 * 200], uint8_t out[320 * 200])
{
    enum { MOST = 16 }; /* pixels of a glint; the lit edges are far longer */
    static const int step[8] = { -1, 1, -PAGE_W, PAGE_W,
        -PAGE_W - 1, -PAGE_W + 1, PAGE_W - 1, PAGE_W + 1 };
    uint8_t seen[320 * 200] = { 0 };
    memcpy(out, page, 320 * 200);
    for (int y = TOP + 1; y < TOP + HEIGHT - 1; ++y)
        for (int x = LEFT + 1; x < LEFT + WIDTH - 1; ++x) {
            int list[WIDTH * 4], count = 1, gap = 0;
            if (seen[y * PAGE_W + x] || !light(page[y * PAGE_W + x])) continue;
            list[0] = y * PAGE_W + x;
            seen[list[0]] = 1;
            for (int next = 0; next < count; ++next)
                for (int k = 0; k < 8; ++k) {
                    const int at = list[next] + step[k];
                    const int column = at % PAGE_W, row = at / PAGE_W;
                    if (column < LEFT || column >= LEFT + WIDTH ||
                        row < TOP || row >= TOP + HEIGHT) continue;
                    gap += !(page[at] & 15);
                    if (seen[at] || !light(page[at]) ||
                        count >= (int)(sizeof(list) / sizeof(list[0]))) continue;
                    seen[at] = 1;
                    list[count++] = at;
                }
            /* Letters do not touch the black gap around a button. */
            for (int i = 0; gap && count <= MOST && i < count; ++i)
                out[list[i]] = (uint8_t)((page[list[i]] & 0xf0) |
                                         ((page[list[i]] & 15) == 13 ? 12 : 0));
        }
}

static float lattice(int x, int y)
{
    uint32_t h = (uint32_t)x * 374761393u + (uint32_t)y * 668265263u;
    h = (h ^ (h >> 13)) * 1274126177u;
    return (float)((h ^ (h >> 16)) & 1023u) / 1023.0f;
}

static float noise(float x, float y)
{
    const float fx = floorf(x), fy = floorf(y);
    const int ix = (int)fx, iy = (int)fy;
    float u = x - fx, v = y - fy;
    u = u * u * (3.0f - 2.0f * u);
    v = v * v * (3.0f - 2.0f * v);
    return (lattice(ix, iy) * (1.0f - u) + lattice(ix + 1, iy) * u) * (1.0f - v) +
           (lattice(ix, iy + 1) * (1.0f - u) + lattice(ix + 1, iy + 1) * u) * v;
}

static float limit(float v) { return v < 0.0f ? 0.0f : v > 1.0f ? 1.0f : v; }

/* How open a place is: the black gaps around the buttons shade what is near. */
static void openness(const uint8_t *page, float *open)
{
    for (int y = 0; y < HEIGHT; ++y) for (int x = 0; x < WIDTH; ++x) {
        float dark = 0.0f, all = 0.0f;
        for (int dy = -3; dy <= 3; ++dy) for (int dx = -3; dx <= 3; ++dx) {
            const int px = x + dx, py = y + dy;
            const float weight = 1.0f / (1.0f + (float)(dx * dx + dy * dy));
            if (px < 0 || py < 0 || px >= WIDTH || py >= HEIGHT) continue;
            all += weight;
            if (!(page[(TOP + py) * PAGE_W + LEFT + px] & 15)) dark += weight;
        }
        open[y * WIDTH + x] = 1.0f - 0.9f * dark / all;
    }
}

static void paint_surfaces(const uint8_t page[320 * 200], uint8_t *rgba, int scale)
{
    float open[WIDTH * HEIGHT];
    openness(page, open);
    for (int y = 0; y < HEIGHT * scale; ++y) {
        uint8_t *out = rgba + ((size_t)(TOP * scale + y) * (size_t)(PAGE_W * scale) +
                               (size_t)(LEFT * scale)) * 4u;
        const float py = ((float)y + 0.5f) / (float)scale;
        for (int x = 0; x < WIDTH * scale; ++x, out += 4) {
            const float px = ((float)x + 0.5f) / (float)scale;
            const float r = out[0], g = out[1], b = out[2];
            const float top = r > g ? (r > b ? r : b) : (g > b ? g : b);
            if (top < 12.0f) continue;
            /* The colors at hand decide, so that smooth edges stay smooth. */
            const float low = r < g ? (r < b ? r : b) : (g < b ? g : b);
            const float warm = limit((r - b) / top * 2.2f - 0.5f);
            /* White letters, and the yellow ones of the older editions. */
            const float yellow = limit((g / top - 0.66f) * 12.0f) * limit((0.3f - b / top) * 10.0f);
            const float white = limit((low - 165.0f) / 50.0f);
            const float letter = white > yellow ? white : yellow;
            /* Light falls from a torch above the middle. */
            const float ax = (px - 112.0f) / 150.0f, ay = (py + 12.0f) / 190.0f;
            const float torch = 1.18f - 0.42f * (ax * ax + ay * ay);
            const float sx = px - 0.5f, sy = py - 0.5f;
            const int ix = sx < 0.0f ? 0 : sx >= WIDTH - 1 ? WIDTH - 2 : (int)sx;
            const int iy = sy < 0.0f ? 0 : sy >= HEIGHT - 1 ? HEIGHT - 2 : (int)sy;
            const float u = limit(sx - (float)ix), v = limit(sy - (float)iy);
            const float *o = open + iy * WIDTH + ix;
            const float shade = (o[0] * (1.0f - u) + o[1] * u) * (1.0f - v) +
                                (o[WIDTH] * (1.0f - u) + o[WIDTH + 1] * u) * v;
            /* Iron: scratches along the plate, and broad stains. */
            const float stain = noise(px * 0.055f, py * 0.075f) * 0.6f +
                                noise(px * 0.19f + 9.0f, py * 0.21f) * 0.4f;
            const float scratch = noise(px * 0.16f, py * 3.1f) - 0.5f;
            const float pit = noise(px * 1.7f, py * 1.7f) - 0.5f;
            const float iron = (0.80f + 0.24f * stain + 0.15f * scratch + 0.20f * pit);
            /* Wood: rings drawn out along the board, with fine fibres. */
            const float bend = noise(px * 0.021f, py * 0.10f + 40.0f);
            const float ring = 0.5f + 0.5f * sinf(py * 1.15f + bend * 17.0f);
            const float fibre = noise(px * 0.13f + 70.0f, py * 2.7f) - 0.5f;
            const float wood = 0.80f + 0.26f * ring * ring + 0.30f * fibre;
            const float light = torch * shade;
            const float keep = letter + (1.0f - letter) * light *
                (warm * wood + (1.0f - warm) * iron);
            /* The pure brown of the palette is orange. Old wood is calmer. */
            float c[3] = { r, g, b };
            const float calm = warm * (1.0f - letter) * 0.75f;
            c[0] += calm * (top * 0.74f - c[0]);
            c[1] += calm * (top * 0.46f - c[1]);
            c[2] += calm * (top * 0.27f - c[2]);
            /* Bare iron is a little cold where it shines and brown in stains. */
            const float cold = (1.0f - warm) * (1.0f - letter) * (stain - 0.45f);
            c[0] *= 1.02f - 0.05f * cold;
            c[2] *= 0.95f + 0.10f * cold;
            for (int k = 0; k < 3; ++k) {
                const float value = c[k] * keep + 0.5f;
                out[k] = (uint8_t)(value > 255.0f ? 255.0f : value);
            }
        }
    }
}

void dm1_modern_dialog_finish(const uint8_t page[320 * 200], uint8_t *rgba, int scale)
{
    /* The same dialog is shown for many pictures, so the last one is kept:
     * first as it came, then as it was painted. */
    static uint8_t *kept;
    static int keptScale;
    const size_t row = (size_t)WIDTH * (size_t)scale * 4u;
    const size_t rows = (size_t)HEIGHT * (size_t)scale, half = row * rows;
    const size_t pitch = (size_t)PAGE_W * (size_t)scale * 4u;
    uint8_t *start = rgba + (size_t)TOP * (size_t)scale * pitch + (size_t)LEFT * (size_t)scale * 4u;
    if (kept && keptScale == scale) {
        size_t y = 0;
        while (y < rows && !memcmp(kept + y * row, start + y * pitch, row)) ++y;
        if (y == rows) {
            for (y = 0; y < rows; ++y) memcpy(start + y * pitch, kept + half + y * row, row);
            return;
        }
    }
    if (!kept || keptScale != scale) {
        free(kept);
        kept = malloc(half * 2u);
        keptScale = scale;
    }
    if (kept) for (size_t y = 0; y < rows; ++y) memcpy(kept + y * row, start + y * pitch, row);
    paint_surfaces(page, rgba, scale);
    if (kept) for (size_t y = 0; y < rows; ++y)
        memcpy(kept + half + y * row, start + y * pitch, row);
}
