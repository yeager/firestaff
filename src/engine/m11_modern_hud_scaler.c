#include "m11_modern_hud_scaler.h"
#include "m11_modern_page_pictures.h"
#include "m11_modern_page_text.h"

#include <math.h>
#include <stdlib.h>
#include <string.h>
#ifdef FIRESTAFF_DM1_PARALLEL_SCENE
#include <SDL3/SDL.h>
#include <stdatomic.h>
#endif

/* Contour reconstruction for indexed artwork. Each color in a 5x5 source
 * neighbourhood is treated as a coverage field, reconstructed with a
 * quadratic B-spline. The strongest group of similar colors owns a sample.
 * Distinct colors therefore meet along smooth, sharp contours, while the
 * close shades used for modelling blend into each other. Colors that are
 * locally rare get a small advantage, which keeps one-pixel diagonal lines
 * and lettering connected. */

enum { RADIUS = 2, SIDE = 2 * RADIUS + 1, TAPS = SIDE * SIDE, GRID = 4,
       RARITY_STEPS = 256 };
/* A covered cell shows a part of a page picture instead of its own pixels. */
enum { CELL_STALE, CELL_PENDING, CELL_READY, CELL_COVERED };

/* Luma-weighted RGB distances between "same surface" and "separate shape". */
static const float SIMILAR = 15.0f, DISTINCT = 75.0f;
static const float RARITY_EXPONENT = -0.3f, RARITY_FLOOR = 0.05f;

static float spline(float x)
{
    x = fabsf(x);
    if (x < 0.5f) return 0.75f - x * x;
    return x < 1.5f ? 0.5f * (1.5f - x) * (1.5f - x) : 0.0f;
}

static float similarity(const uint8_t *a, const uint8_t *b)
{
    float r = (float)a[0] - b[0], g = (float)a[1] - b[1], c = (float)a[2] - b[2];
    float d = (sqrtf(0.30f * r * r + 0.59f * g * g + 0.11f * c * c) - SIMILAR) /
        (DISTINCT - SIMILAR);
    if (d <= 0.0f) return 1.0f;
    return d >= 1.0f ? 0.0f : 1.0f - d * d * (3.0f - 2.0f * d);
}

/* Sample positions lie on a grid of quarter output pixels. Both kernels are
 * separable, so each position along an axis has two rows of taps: local
 * coverage, then the wider coverage that measures how rare a color is. The
 * rarity curve follows the table. */
static size_t weight_count(int scale)
{
    return ((size_t)scale * GRID + 1u) * 2u * SIDE + RARITY_STEPS + 1u;
}

static void build_weights(float *out, int scale)
{
    const int n = scale * GRID;
    for (int u = 0; u <= n; ++u, out += 2 * SIDE) for (int i = 0; i < SIDE; ++i) {
        float x = (float)(i - RADIUS) - ((float)u / (float)n - 0.5f);
        out[i] = spline(x);
        out[SIDE + i] = 0.6f * spline(x * 0.6f);
    }
    for (int i = 0; i <= RARITY_STEPS; ++i)
        out[i] = powf(RARITY_FLOOR + (float)i / RARITY_STEPS, RARITY_EXPONENT);
}

static int inside(const M11_HudRect *r, int x, int y)
{
    return x >= r->x && y >= r->y && x < r->x + r->width && y < r->y + r->height;
}

static int region(const M11_ModernHudScaler *s, int x, int y)
{
    if (s->partitioned && inside(&s->partition, x, y)) return 1;
    for (int i = 0; i < 3; ++i) if (inside(&s->strips[i], x, y)) return 2 + i;
    return 0;
}

static void fill_cell(uint8_t *out, size_t stride, int scale, const uint8_t *rgb)
{
    for (int x = 0; x < scale; ++x) {
        memcpy(out + x * 4, rgb, 3u);
        out[x * 4 + 3] = 255u;
    }
    for (int y = 1; y < scale; ++y) memcpy(out + (size_t)y * stride, out, (size_t)scale * 4u);
}

typedef struct Cell {
    const uint8_t (*palette)[3];
    const float *weights, *rarity;
    const uint8_t *tap, *color;
    const float (*match)[TAPS];
    int colors;
} Cell;

/* Coverage of each color, summed over one column of taps at a sample row. */
typedef struct CellRow { float local[SIDE][TAPS], wide[SIDE][TAPS]; } CellRow;

static void sum_row(const Cell *cell, int v, CellRow *row)
{
    const float *w = cell->weights + (size_t)v * 2u * SIDE;
    for (int i = 0; i < SIDE; ++i) {
        for (int c = 0; c < cell->colors; ++c) row->local[i][c] = row->wide[i][c] = 0.0f;
        for (int j = 0; j < SIDE; ++j) {
            const int c = cell->tap[j * SIDE + i];
            row->local[i][c] += w[j];
            row->wide[i][c] += w[SIDE + j];
        }
    }
}

/* Add one sample to sum. Returns how clearly its color group won, from 0 on
 * a contour to 1 where no distinct color competes. */
static float sample_cell(const Cell *cell, const CellRow *row, int u, float sum[3])
{
    const float *w = cell->weights + (size_t)u * 2u * SIDE;
    const int colors = cell->colors;
    float local[TAPS], wide[TAPS], score[TAPS], mix[3] = {0.0f, 0.0f, 0.0f};
    float total = 0.0f, rival = 0.0f, top = 0.0f;
    int best = 0;
    for (int c = 0; c < colors; ++c) local[c] = wide[c] = 0.0f;
    for (int i = 0; i < SIDE; ++i) for (int c = 0; c < colors; ++c) {
        local[c] += w[i] * row->local[i][c];
        wide[c] += w[SIDE + i] * row->wide[i][c];
    }
    for (int c = 0; c < colors; ++c) {
        int step = (int)(wide[c] * RARITY_STEPS + 0.5f);
        local[c] *= cell->rarity[step > RARITY_STEPS ? RARITY_STEPS : step];
    }
    for (int a = 0; a < colors; ++a) {
        score[a] = 0.0f;
        for (int b = 0; b < colors; ++b) score[a] += local[b] * cell->match[a][b];
        if (score[a] > top) { top = score[a]; best = a; }
    }
    for (int c = 0; c < colors; ++c) {
        float share = local[c] * cell->match[best][c];
        const uint8_t *rgb = cell->palette[cell->color[c]];
        if (cell->match[best][c] < 0.9f && score[c] > rival) rival = score[c];
        share *= share;
        total += share;
        for (int k = 0; k < 3; ++k) mix[k] += share * rgb[k];
    }
    for (int k = 0; k < 3; ++k) sum[k] += mix[k] / total;
    return 1.0f - rival / top;
}

/* Squared distance from a point to the strokes of a letter: lines between the
 * centers of its neighbouring pixels. Without a corner to walk around, two
 * pixels that touch at their tips are joined too. */
static float stroke_distance(const uint8_t close[SIDE][SIDE], float x, float y)
{
    static const int8_t to[4][2] = {{1, 0}, {0, 1}, {1, 1}, {-1, 1}};
    float best = 1e9f;
    for (int j = 0; j < SIDE; ++j) for (int i = 0; i < SIDE; ++i) {
        if (!close[j][i]) continue;
        const float dx = x - (float)i, dy = y - (float)j;
        float d = dx * dx + dy * dy;
        if (d < best) best = d;
        for (int k = 0; k < 4; ++k) {
            const int a = to[k][0], b = to[k][1];
            if (i + a < 0 || i + a >= SIDE || j + b >= SIDE || !close[j + b][i + a]) continue;
            if (a && b && close[j][i + a] != close[j + b][i]) continue;
            if (a && b && close[j][i + a] && close[j + b][i] && a < 0) continue;
            float t = (dx * (float)a + dy * (float)b) / (float)(a * a + b * b);
            t = t < 0.0f ? 0.0f : t > 1.0f ? 1.0f : t;
            const float ex = dx - t * (float)a, ey = dy - t * (float)b;
            d = ex * ex + ey * ey;
            if (d < best) best = d;
        }
    }
    return best;
}

/* Lay a letter, or first the shadow under it, over a finished cell. */
static void draw_ink(const M11_ModernHudScaler *s, int x, int y)
{
    const size_t cells = (size_t)s->width * (size_t)s->height;
    const uint8_t *ink = s->source + 2u * cells, *tint = ink + cells;
    const int scale = s->scale;
    const size_t stride = (size_t)s->width * (size_t)scale * 4u;
    uint8_t *out = s->rgba + (size_t)y * (size_t)scale * stride + (size_t)x * (size_t)scale * 4u;
    /* The shadow is the letter's own form one step down, then also one step
     * right. The letter comes last. */
    for (int pass = 2; pass >= 0; --pass) {
        const int right = pass == 2, down = pass > 0;
        uint8_t close[SIDE][SIDE];
        int color = -1, shadow = -1;
        for (int j = 0; j < SIDE; ++j) for (int i = 0; i < SIDE; ++i) {
            const int sx = x + i - RADIUS - right, sy = y + j - RADIUS - down;
            close[j][i] = 0;
            if (sx < 0 || sy < 0 || sx + right >= s->width || sy + down >= s->height) continue;
            const size_t at = (size_t)sy * (size_t)s->width + (size_t)sx;
            if (ink[at] != M11_INK_LETTER) continue;
            if (down) {
                const size_t below = at + (size_t)s->width + (size_t)right;
                if (!ink[below]) continue;
                if (ink[below] == M11_INK_SHADOW) shadow = tint[below];
            }
            close[j][i] = 1;
            if (color < 0 || (i == RADIUS && j == RADIUS)) color = tint[at];
        }
        if (down) color = shadow;
        if (color < 0) continue;
        const uint8_t *rgb = s->palette[color];
        const float half = 0.44f;
        for (int py = 0; py < scale; ++py) for (int px = 0; px < scale; ++px) {
            uint8_t *p = out + (size_t)py * stride + (size_t)px * 4u;
            const float u = ((float)px + 0.5f) / (float)scale - 0.5f + (float)RADIUS;
            const float v = ((float)py + 0.5f) / (float)scale - 0.5f + (float)RADIUS;
            float a = (half - sqrtf(stroke_distance((const uint8_t (*)[SIDE])close, u, v))) *
                (float)scale + 0.5f;
            if (a <= 0.0f) continue;
            if (a > 1.0f) a = 1.0f;
            for (int k = 0; k < 3; ++k)
                p[k] = (uint8_t)((float)p[k] + ((float)rgb[k] - (float)p[k]) * a + 0.5f);
        }
    }
}

static void draw_ground(const M11_ModernHudScaler *s, int x, int y)
{
    const int scale = s->scale;
    const size_t stride = (size_t)s->width * (size_t)scale * 4u;
    uint8_t *out = s->rgba + (size_t)y * (size_t)scale * stride + (size_t)x * (size_t)scale * 4u;
    const uint8_t center = s->source[(size_t)y * (size_t)s->width + (size_t)x];
    const int home = region(s, x, y);
    uint8_t color[TAPS], tap[TAPS];
    float match[TAPS][TAPS];
    int colors = 0;
    for (int j = -RADIUS, k = 0; j <= RADIUS; ++j) for (int i = -RADIUS; i <= RADIUS; ++i, ++k) {
        int sx = x + i, sy = y + j, c;
        uint8_t value = center;
        if (sx < 0) sx = 0;
        if (sy < 0) sy = 0;
        if (sx >= s->width) sx = s->width - 1;
        if (sy >= s->height) sy = s->height - 1;
        if (region(s, sx, sy) == home)
            value = s->source[(size_t)sy * (size_t)s->width + (size_t)sx];
        for (c = 0; c < colors; ++c)
            if (color[c] == value || !memcmp(s->palette[color[c]], s->palette[value], 3u)) break;
        if (c == colors) color[colors++] = value;
        tap[k] = (uint8_t)c;
    }
    if (colors == 1) {
        fill_cell(out, stride, scale, s->palette[center]);
        return;
    }
    for (int a = 0; a < colors; ++a) for (int b = 0; b <= a; ++b)
        match[a][b] = match[b][a] = similarity(s->palette[color[a]], s->palette[color[b]]);
    const Cell cell = {s->palette, s->weights,
        s->weights + ((size_t)scale * GRID + 1u) * 2u * SIDE, tap, color, match, colors};
    /* One sample at the pixel center settles interiors. Near a contour the
     * runner-up is close, and only there are more samples worth their cost. */
    const float contour = 2.0f / (float)scale;
    for (int py = 0; py < scale; ++py) {
        CellRow middle, split[2];
        int divided = 0;
        sum_row(&cell, py * GRID + GRID / 2, &middle);
        for (int px = 0; px < scale; ++px) {
            uint8_t *p = out + (size_t)py * stride + (size_t)px * 4u;
            float sum[3] = {0.0f, 0.0f, 0.0f};
            const int u = px * GRID;
            float samples = 1.0f;
            if (sample_cell(&cell, &middle, u + GRID / 2, sum) < contour) {
                if (!divided) {
                    sum_row(&cell, py * GRID + 1, &split[0]);
                    sum_row(&cell, py * GRID + 3, &split[1]);
                    divided = 1;
                }
                sum[0] = sum[1] = sum[2] = 0.0f;
                samples = 4.0f;
                for (int k = 0; k < 4; ++k)
                    (void)sample_cell(&cell, &split[k >> 1], u + 1 + 2 * (k & 1), sum);
            }
            for (int k = 0; k < 3; ++k) p[k] = (uint8_t)(sum[k] / samples + 0.5f);
            p[3] = 255u;
        }
    }
}

/* The lines of a large picture, followed further than a cell can see. Curves
 * that the original drew in steps of two to four pixels become even, while
 * the colors still meet sharply. */
enum { FLOW_STEPS = 4 };
static const float FLOW_REACH = 5.5f;

typedef struct FlowCell {
    const M11_ModernHudScaler *scaler;
    const M11_HudRect *box;
    uint8_t slot[256], color[256];
    int colors;
    float match[16][16];
} FlowCell;

static int held(int v, int first, int size)
{
    return v < first ? first : v >= first + size ? first + size - 1 : v;
}

static float flow_at(const FlowCell *cell, int part, float x, float y)
{
    const M11_HudRect *b = cell->box;
    const int ix = (int)floorf(x), iy = (int)floorf(y);
    const float a = x - (float)ix, c = y - (float)iy;
    float sum = 0.0f;
    for (int j = 0; j < 2; ++j) for (int i = 0; i < 2; ++i)
        sum += (i ? a : 1.0f - a) * (j ? c : 1.0f - c) * cell->scaler->flow[
            (held(iy + j, b->y, b->height) * cell->scaler->width + held(ix + i, b->x, b->width)) * 2 + part];
    return sum;
}

typedef float FlowPath[2 * FLOW_STEPS + 1][2];

/* The line through x,y, as steps from there. */
static void walk_flow(const FlowCell *cell, float x, float y, FlowPath path)
{
    float firstX = 0.0f, firstY = 0.0f;
    path[FLOW_STEPS][0] = path[FLOW_STEPS][1] = 0.0f;
    for (int way = -1; way <= 1; way += 2) {
        float px = x, py = y, lastX = 0.0f, lastY = 0.0f;
        for (int k = 1; k <= FLOW_STEPS; ++k) {
            /* Half the angle of the vector, and a right angle to that. */
            const float u = flow_at(cell, 0, px, py), v = flow_at(cell, 1, px, py);
            const float whole = u * u + v * v, size = sqrtf(whole) + 1e-6f;
            const float along = FLOW_REACH * whole / FLOW_STEPS;
            const float c = sqrtf(fmaxf(0.5f + 0.5f * u / size, 0.0f));
            const float d = sqrtf(fmaxf(0.5f - 0.5f * u / size, 0.0f));
            float dx = (v < 0.0f ? d : -d) * along, dy = c * along;
            if (k == 1 && way < 0) { firstX = dx; firstY = dy; }
            if (k == 1 ? way > 0 && dx * firstX + dy * firstY >= 0.0f : dx * lastX + dy * lastY < 0.0f) {
                dx = -dx;
                dy = -dy;
            }
            px += lastX = dx;
            py += lastY = dy;
            path[FLOW_STEPS + way * k][0] = px - x;
            path[FLOW_STEPS + way * k][1] = py - y;
        }
    }
}

/* As sample_cell, with the coverage summed along the line through x,y. */
static float sample_flow(const FlowCell *cell, const FlowPath path, float x, float y, float sum[3])
{
    const M11_ModernHudScaler *s = cell->scaler;
    const M11_HudRect *b = cell->box;
    const float *rarity = s->weights + ((size_t)s->scale * GRID + 1u) * 2u * SIDE;
    const float fine = (float)(s->scale * GRID);
    const int colors = cell->colors;
    float local[16] = {0.0f}, wide[16] = {0.0f}, score[16], mix[3] = {0.0f, 0.0f, 0.0f};
    float all = 0.0f, total = 0.0f, rival = 0.0f, top = 0.0f;
    int best = 0;
    for (int k = -FLOW_STEPS; k <= FLOW_STEPS; ++k) {
        const float weight = expf(-0.11f * (float)(k * k));
        const float px = x + path[FLOW_STEPS + k][0], py = y + path[FLOW_STEPS + k][1];
        const int cx = (int)floorf(px + 0.5f), cy = (int)floorf(py + 0.5f);
        const float *across = s->weights + (int)((px - (float)cx + 0.5f) * fine + 0.5f) * 2 * SIDE;
        const float *down = s->weights + (int)((py - (float)cy + 0.5f) * fine + 0.5f) * 2 * SIDE;
        all += weight;
        for (int j = 0; j < SIDE; ++j) {
            const float here = weight * down[j], around = weight * down[SIDE + j];
            const uint8_t *row = s->source + held(cy + j - RADIUS, b->y, b->height) * s->width;
            for (int i = 0; i < SIDE; ++i) {
                const int c = cell->slot[row[held(cx + i - RADIUS, b->x, b->width)]];
                local[c] += across[i] * here;
                wide[c] += across[SIDE + i] * around;
            }
        }
    }
    for (int c = 0; c < colors; ++c) {
        const int step = (int)(wide[c] / all * RARITY_STEPS + 0.5f);
        local[c] *= rarity[step > RARITY_STEPS ? RARITY_STEPS : step];
    }
    for (int a = 0; a < colors; ++a) {
        score[a] = 0.0f;
        for (int c = 0; c < colors; ++c) score[a] += local[c] * cell->match[a][c];
        if (local[a] > 0.0f && score[a] > top) { top = score[a]; best = a; }
    }
    for (int c = 0; c < colors; ++c) {
        float share = local[c] * cell->match[best][c];
        if (cell->match[best][c] < 0.9f && score[c] > rival) rival = score[c];
        share *= share;
        total += share;
        for (int k = 0; k < 3; ++k) mix[k] += share * s->palette[cell->color[c]][k];
    }
    for (int k = 0; k < 3; ++k) sum[k] += mix[k] / total;
    return 1.0f - rival / top;
}

/* Returns zero where a cell is flat or its box has too many colors. */
static int draw_flow(const M11_ModernHudScaler *s, const M11_HudRect *box, int x, int y)
{
    /* FLOW_REACH and RADIUS, and the rounding. What lies further off than FLAT
     * never outweighs the color at the middle. */
    enum { SEEN = 9, FLAT = 4 };
    const int scale = s->scale;
    const size_t stride = (size_t)s->width * (size_t)scale * 4u;
    uint8_t *out = s->rgba + (size_t)y * (size_t)scale * stride + (size_t)x * (size_t)scale * 4u;
    const uint8_t middle = s->source[y * s->width + x];
    uint8_t known[256] = {0};
    int flat = 1;
    FlowCell cell;
    cell.scaler = s;
    cell.box = box;
    cell.colors = 0;
    for (int j = y - SEEN; j <= y + SEEN; ++j) for (int i = x - SEEN; i <= x + SEEN; ++i) {
        const uint8_t value = s->source[held(j, box->y, box->height) * s->width + held(i, box->x, box->width)];
        if (value != middle && abs(i - x) <= FLAT && abs(j - y) <= FLAT) flat = 0;
        if (known[value]) continue;
        if (cell.colors == 16) return 0;
        known[value] = 1;
        cell.slot[value] = (uint8_t)cell.colors;
        cell.color[cell.colors++] = value;
    }
    if (flat) return 0;
    for (int a = 0; a < cell.colors; ++a) for (int b = 0; b < cell.colors; ++b)
        cell.match[a][b] = similarity(s->palette[cell.color[a]], s->palette[cell.color[b]]);
    for (int py = 0; py < scale; ++py) for (int px = 0; px < scale; ++px) {
        uint8_t *p = out + (size_t)py * stride + (size_t)px * 4u;
        float sum[3] = {0.0f, 0.0f, 0.0f}, samples = 1.0f;
        const float sx = (float)x - 0.5f + ((float)px + 0.5f) / (float)scale;
        const float sy = (float)y - 0.5f + ((float)py + 0.5f) / (float)scale;
        FlowPath path;
        walk_flow(&cell, sx, sy, path);
        if (sample_flow(&cell, (const float (*)[2])path, sx, sy, sum) < 2.0f / (float)scale) {
            sum[0] = sum[1] = sum[2] = 0.0f;
            samples = 4.0f;
            for (int k = 0; k < 4; ++k)
                (void)sample_flow(&cell, (const float (*)[2])path, sx + ((k & 1) ? 0.25f : -0.25f) / (float)scale,
                                  sy + ((k & 2) ? 0.25f : -0.25f) / (float)scale, sum);
        }
        for (int k = 0; k < 3; ++k) p[k] = (uint8_t)(sum[k] / samples + 0.5f);
        p[3] = 255u;
    }
    return 1;
}

/* The direction of the lines in a box: twice the angle of the steepest
 * change, as a vector that is shorter the less the pixels around agree. */
static void find_flow(M11_ModernHudScaler *s, const uint8_t *page, const uint8_t palette[256][3],
                      const M11_HudRect *b)
{
    enum { REACH = 4 };
    float weight[2 * REACH + 1];
    for (int i = -REACH; i <= REACH; ++i) weight[i + REACH] = expf(-(float)(i * i) / 6.5f);
    for (int y = b->y; y < b->y + b->height; ++y) for (int x = b->x; x < b->x + b->width; ++x) {
        float xx = 0.0f, xy = 0.0f, yy = 0.0f;
        for (int j = -REACH; j <= REACH; ++j) for (int i = -REACH; i <= REACH; ++i) {
            const int cx = x + i, cy = y + j;
            const float w = weight[i + REACH] * weight[j + REACH];
            if (cx < b->x || cy < b->y || cx >= b->x + b->width || cy >= b->y + b->height) continue;
            const uint8_t *c[3][3];
            for (int v = 0; v < 3; ++v) for (int u = 0; u < 3; ++u)
                c[v][u] = palette[page[held(cy + v - 1, b->y, b->height) * s->width + held(cx + u - 1, b->x, b->width)]];
            for (int k = 0; k < 3; ++k) {
                const float dx = (float)(c[0][2][k] + 2 * c[1][2][k] + c[2][2][k] - c[0][0][k] - 2 * c[1][0][k] - c[2][0][k]);
                const float dy = (float)(c[2][0][k] + 2 * c[2][1][k] + c[2][2][k] - c[0][0][k] - 2 * c[0][1][k] - c[0][2][k]);
                xx += w * dx * dx;
                xy += w * dx * dy;
                yy += w * dy * dy;
            }
        }
        float *flow = s->flow + (y * s->width + x) * 2;
        /* A dot on its own is no part of a line and would fade along it. */
        int alike = 0;
        for (int j = -1; j <= 1; ++j) for (int i = -1; i <= 1; ++i)
            alike += page[held(y + j, b->y, b->height) * s->width + held(x + i, b->x, b->width)] ==
                page[y * s->width + x];
        const float sum = alike > 1 ? xx + yy + 1.0f : 1e30f;
        flow[0] = (xx - yy) / sum;
        flow[1] = 2.0f * xy / sum;
    }
}

/* Name the boxes whose lines are followed on the page about to be drawn. */
static int set_flowing(M11_ModernHudScaler *s, const uint8_t *page, const uint8_t palette[256][3],
                       const M11_PagePart *parts, int count)
{
    M11_HudRect boxes[M11_HUD_FLOWING] = {{0, 0, 0, 0}};
    int found = 0, changed;
    for (int i = 0; i < count && found < M11_HUD_FLOWING; ++i)
        if (parts[i].inked == M11_PAGE_FLOW)
            boxes[found++] = (M11_HudRect){parts[i].x, parts[i].y, parts[i].width, parts[i].height};
    changed = memcmp(boxes, s->flowing, sizeof(boxes)) != 0 ||
        (found && memcmp(palette, s->palette, sizeof(s->palette)) != 0);
    for (int i = 0; i < found && !changed; ++i)
        for (int y = boxes[i].y; y < boxes[i].y + boxes[i].height && !changed; ++y)
            changed = memcmp(page + y * 320 + boxes[i].x, s->source + y * 320 + boxes[i].x, (size_t)boxes[i].width) != 0;
    if (!changed) return 1;
    if (found && !s->flow && !(s->flow = malloc(320u * 200u * 2u * sizeof(*s->flow)))) return 0;
    for (int k = 0; k < 2; ++k) { /* What the boxes were, and what they are. */
        for (int i = 0; i < M11_HUD_FLOWING; ++i)
            for (int y = s->flowing[i].y; y < s->flowing[i].y + s->flowing[i].height; ++y)
                memset(s->source + 320 * 200 + y * 320 + s->flowing[i].x, CELL_STALE, (size_t)s->flowing[i].width);
        memcpy(s->flowing, boxes, sizeof(boxes));
    }
    for (int i = 0; i < found; ++i) find_flow(s, page, palette, &boxes[i]);
    return 1;
}

static void draw_cell(const M11_ModernHudScaler *s, int x, int y)
{
    int drawn = 0;
    for (int i = 0; i < M11_HUD_FLOWING && !drawn; ++i)
        drawn = inside(&s->flowing[i], x, y) && draw_flow(s, &s->flowing[i], x, y);
    if (!drawn) draw_ground(s, x, y);
    draw_ink(s, x, y);
}

void m11_modern_hud_scaler_destroy(M11_ModernHudScaler *scaler)
{
    if (!scaler) return;
    free(scaler->source);
    free(scaler->rgba);
    free(scaler->weights);
    free(scaler->flow);
    memset(scaler, 0, sizeof(*scaler));
}

static int prepare(M11_ModernHudScaler *s, int width, int height, int scale,
                   const M11_HudRect *partition)
{
    const M11_HudRect none = {0, 0, 0, 0};
    const M11_HudRect rect = partition ? *partition : none;
    const size_t cells = (size_t)width * (size_t)height;
    if (!s->rgba || s->width != width || s->height != height || s->scale != scale) {
        M11_HudRect strips[3];
        memcpy(strips, s->strips, sizeof(strips));
        m11_modern_hud_scaler_destroy(s);
        memcpy(s->strips, strips, sizeof(strips));
        s->source = calloc(cells, 4u);
        s->rgba = malloc(cells * (size_t)scale * (size_t)scale * 4u);
        s->weights = malloc(weight_count(scale) * sizeof(*s->weights));
        if (!s->source || !s->rgba || !s->weights) {
            m11_modern_hud_scaler_destroy(s);
            return 0;
        }
        s->width = width;
        s->height = height;
        s->scale = scale;
        build_weights(s->weights, scale);
    } else if (s->partitioned != (partition != NULL) ||
               memcmp(&s->partition, &rect, sizeof(rect)) != 0) {
        memset(s->source + cells, 0, cells);
    }
    s->partitioned = partition != NULL;
    s->partition = rect;
    return 1;
}

void m11_modern_hud_scaler_set_strips(M11_ModernHudScaler *s, const M11_HudRect strips[3])
{
    static const M11_HudRect none[3];
    if (!s) return;
    if (!strips) strips = none;
    if (!memcmp(s->strips, strips, sizeof(s->strips))) return;
    memcpy(s->strips, strips, sizeof(s->strips));
    if (s->source) {
        const size_t cells = (size_t)s->width * (size_t)s->height;
        memset(s->source + cells, 0, cells);
    }
}

/* Cells write disjoint output and read only the shared page and tables. */
static void draw_rows(const M11_ModernHudScaler *s, int first, int end)
{
    uint8_t *ready = s->source + (size_t)s->width * (size_t)s->height;
    for (int y = first; y < end; ++y) for (int x = 0; x < s->width; ++x) {
        uint8_t *state = ready + (size_t)y * (size_t)s->width + (size_t)x;
        if (*state != CELL_PENDING) continue;
        draw_cell(s, x, y);
        *state = CELL_READY;
    }
}

#ifdef FIRESTAFF_DM1_PARALLEL_SCENE
enum { BAND_ROWS = 4, MAX_WORKERS = 8, PARALLEL_CELLS = 2000 };

typedef struct RowQueue {
    const M11_ModernHudScaler *scaler;
    atomic_int next;
} RowQueue;

static int SDLCALL draw_worker(void *argument)
{
    RowQueue *queue = argument;
    const int height = queue->scaler->height;
    for (;;) {
        int first = atomic_fetch_add(&queue->next, BAND_ROWS);
        if (first >= height) return 0;
        draw_rows(queue->scaler, first,
                  first + BAND_ROWS < height ? first + BAND_ROWS : height);
    }
}
#endif

static void draw_pending(const M11_ModernHudScaler *s)
{
#ifdef FIRESTAFF_DM1_PARALLEL_SCENE
    /* Opening the inventory replaces most of the page at once. Ordinary
     * frames change a few cells and never start a thread. */
    int workers = SDL_GetNumLogicalCPUCores();
    if (workers > MAX_WORKERS) workers = MAX_WORKERS;
    if (workers > 1 && s->rendered >= PARALLEL_CELLS) {
        SDL_Thread *threads[MAX_WORKERS] = {0};
        RowQueue queue = {.scaler = s};
        atomic_init(&queue.next, 0);
        for (int i = 1; i < workers; ++i)
            threads[i] = SDL_CreateThread(draw_worker, "Modern HUD", &queue);
        (void)draw_worker(&queue);
        for (int i = 1; i < workers; ++i)
            if (threads[i]) SDL_WaitThread(threads[i], NULL);
        return;
    }
#endif
    draw_rows(s, 0, s->height);
}

static void copy_page(const M11_ModernHudScaler *s, const M11_HudRect *skip,
                      uint8_t *rgba, size_t stride)
{
    const int scale = s->scale;
    const size_t row = (size_t)s->width * (size_t)scale * 4u;
    for (int y = 0; y < s->height * scale; ++y) {
        const uint8_t *from = s->rgba + (size_t)y * row;
        uint8_t *to = rgba + (size_t)y * stride;
        if (skip && y >= skip->y * scale && y < (skip->y + skip->height) * scale) {
            size_t left = (size_t)skip->x * (size_t)scale * 4u;
            size_t right = left + (size_t)skip->width * (size_t)scale * 4u;
            memcpy(to, from, left);
            memcpy(to + right, from + right, row - right);
        } else memcpy(to, from, row);
    }
}

static int draw_lettered(M11_ModernHudScaler *s,
    const uint8_t *indexed, const uint8_t *ink, const uint8_t *tint, int width, int height,
    const uint8_t palette[256][3], const M11_HudRect *partition,
    int skipPartition, int scale, uint8_t *rgba, size_t stride)
{
    uint8_t recolored[256];
    if (!s || !indexed || !palette || width <= 0 || height <= 0 ||
        width > 1024 || height > 1024 ||
        scale < M11_HUD_SCALE_MIN || scale > M11_HUD_SCALE_MAX ||
        (rgba && stride < (size_t)width * (size_t)scale * 4u) ||
        (partition && (partition->x < 0 || partition->y < 0 ||
            partition->width <= 0 || partition->height <= 0 ||
            partition->width > width - partition->x ||
            partition->height > height - partition->y)) ||
        !prepare(s, width, height, scale, partition)) return 0;
    uint8_t *ready = s->source + (size_t)width * (size_t)height;
    const int skip = partition && skipPartition;
    for (int i = 0; i < 256; ++i)
        recolored[i] = (uint8_t)(memcmp(s->palette[i], palette[i], 3u) != 0);
    memcpy(s->palette, palette, sizeof(s->palette));
    /* A changed source pixel invalidates every cell that samples it. */
    for (int y = 0; y < height; ++y) for (int x = 0; x < width; ++x) {
        size_t at = (size_t)y * (size_t)width + (size_t)x;
        if (skip && inside(partition, x, y)) { ready[at] = CELL_STALE; continue; }
        uint8_t *oldInk = ready + (size_t)width * (size_t)height + at;
        uint8_t *oldTint = oldInk + (size_t)width * (size_t)height;
        const uint8_t newInk = ink ? ink[at] : 0u, newTint = newInk ? tint[at] : 0u;
        if (s->source[at] == indexed[at] && !recolored[indexed[at]] &&
            *oldInk == newInk && *oldTint == newTint && !(newInk && recolored[newTint])) continue;
        s->source[at] = indexed[at];
        *oldInk = newInk;
        *oldTint = newTint;
        for (int j = y - RADIUS; j <= y + RADIUS; ++j) for (int i = x - RADIUS; i <= x + RADIUS; ++i)
            if (i >= 0 && j >= 0 && i < width && j < height)
                ready[(size_t)j * (size_t)width + (size_t)i] = CELL_STALE;
    }
    s->rendered = 0;
    for (int y = 0; y < height; ++y) for (int x = 0; x < width; ++x) {
        size_t at = (size_t)y * (size_t)width + (size_t)x;
        if (ready[at] == CELL_READY || ready[at] == CELL_COVERED || (skip && inside(partition, x, y))) continue;
        ready[at] = CELL_PENDING;
        ++s->rendered;
    }
    draw_pending(s);
    if (rgba) copy_page(s, skip ? partition : NULL, rgba, stride);
    return 1;
}

int m11_modern_hud_scaler_draw(M11_ModernHudScaler *s,
    const uint8_t *indexed, int width, int height,
    const uint8_t palette[256][3], const M11_HudRect *partition,
    int skipPartition, int scale, uint8_t *rgba, size_t stride)
{
    return draw_lettered(s, indexed, NULL, NULL, width, height, palette, partition,
                         skipPartition, scale, rgba, stride);
}

/* BLITFILL.C F0136 greys out a disabled control box by forcing every second
 * pixel to black: those with an even x^y, or an odd one on the Atari ST.
 * Enlarged, that checker is the most visible pixel pattern in the HUD. Show the same box filled in at reduced
 * brightness. An enabled box always has colored pixels of both parities, so
 * the page itself says which boxes are disabled. */
static void fill_hatched(uint8_t *page,uint8_t palette[256][3],int japanese)
{
    /* COORD.C C009 movement, C013 spells and C011 actions, then the same
     * boxes on the Japanese FM Towns page. The attack buttons come last, since
     * a champion who has just struck cannot use one for a while. */
    enum { BOXES=7 };
    static const M11_HudRect layouts[2][BOXES]={
        {{233,124,87,45},{233,42,87,33},{233,77,87,45},
         {233,86,20,35},{255,86,20,35},{277,86,20,35},{299,86,20,35}},
        {{233,159,87,41},{233,50,87,33},{233,85,87,72},
         {233,85,20,62},{255,85,20,62},{277,85,20,62},{299,85,20,62}}};
    const M11_HudRect *boxes=layouts[japanese!=0];
    int dimmed[256];
    uint8_t used[256]={0},black[256];
    for(int i=0;i<320*200;i++)used[page[i]]=1;
    for(int i=0;i<256;i++){
        dimmed[i]=-1;
        black[i]=!palette[i][0] && !palette[i][1] && !palette[i][2];
    }
    int spare=255;
    for(unsigned b=0;b<BOXES;b++){
        const M11_HudRect *r=&boxes[b];
        const int right=r->x+r->width-1,bottom=r->y+r->height-1;
        unsigned lit[2]={0,0};
        for(int y=r->y;y<=bottom && !(lit[0] && lit[1]);y++)for(int x=r->x;x<=right;x++)
            lit[(x^y)&1]+=!black[page[y*320+x]];
        if((lit[0] && lit[1]) || lit[0]+lit[1]<64)continue;
        const int kept=lit[1]!=0;
        /* Untouched pixels only ever read untouched neighbours, so the box
         * can be rebuilt in place, then dimmed. */
        for(int y=r->y;y<=bottom;y++)for(int x=r->x;x<=right;x++){
            if(((x^y)&1)==kept)continue;
            uint8_t *p=page+y*320+x;
            const int l=x>r->x?p[-1]:-1,q=x<right?p[1]:-1;
            const int u=y>r->y?p[-320]:-1,d=y<bottom?p[320]:-1;
            if(l>=0 && l==q && !black[l])*p=(uint8_t)l;
            else if(u>=0 && u==d && !black[u])*p=(uint8_t)u;
            else{
                /* A frame along the box edge lacks one outside neighbour. */
                const int h=l>=0?l:q,v=u>=0?u:d;
                if((l<0 || q<0) && (u<0 || d<0) && h==v && !black[h])*p=(uint8_t)h;
            }
        }
        for(int y=r->y;y<=bottom;y++)for(int x=r->x;x<=right;x++){
            uint8_t *p=page+y*320+x;
            const uint8_t color=*p;
            if(black[color])continue;
            if(dimmed[color]<0){
                while(spare>=0 && used[spare])spare--;
                if(spare<0)continue;
                for(int c=0;c<3;c++)palette[spare][c]=(uint8_t)(palette[color][c]*3u/5u);
                used[spare]=1;
                dimmed[color]=spare;
            }
            *p=(uint8_t)dimmed[color];
        }
    }
}

/* Redraw the cells that lost their picture. */
static void uncover(M11_ModernHudScaler *s, const M11_PagePart *parts, int count)
{
    static uint8_t keep[320 * 200];
    uint8_t *ready = s->source + sizeof(keep);
    if (!s->source || s->width != 320 || s->height != 200) return;
    memset(keep, 0, sizeof(keep));
    for (int i = 0; i < count; ++i)
        for (int y = 0; y < parts[i].height && parts[i].inked != M11_PAGE_FLOW; ++y)
            memset(keep + (parts[i].y + y) * 320 + parts[i].x, 1, (size_t)parts[i].width);
    for (size_t at = 0; at < sizeof(keep); ++at)
        if (ready[at] == CELL_COVERED && !keep[at]) ready[at] = CELL_STALE;
}

/* A picture is drawn again only when one of its cells was, or when it lies
 * over a picture that was. Returns whether it was drawn. */
static int cover(M11_ModernHudScaler *s, const M11_PagePart *part,
                 const uint8_t palette[256][3], int below)
{
    uint8_t *ready = s->source + 320 * 200 + part->y * 320 + part->x;
    int whole = 1;
    for (int y = 0; y < part->height; ++y)
        for (int x = 0; x < part->width; ++x) whole &= ready[y * 320 + x] == CELL_COVERED;
    if (whole && !(part->over && below)) return 0;
    if (part->inked == M11_PAGE_WORD)
        for (int y = 0; y < part->height; ++y)
            for (int x = 0; x < part->width; ++x) draw_cell(s, part->x + x, part->y + y);
    m11_modern_page_draw(part, palette, s->scale, s->rgba);
    for (int y = 0; y < part->height; ++y) memset(ready + y * 320, CELL_COVERED, (size_t)part->width);
    return 1;
}

/* The cells beside a picture blend with the page under it. Give its rim the
 * colors outside, so that nothing of the original shows there. */
static void clear_rim(uint8_t *page, const M11_PagePart *part)
{
    const int right = part->x + part->width - 1, bottom = part->y + part->height - 1;
    if (part->over || part->inked == M11_PAGE_FLOW || part->inked == M11_PAGE_WORD || part->inked == M11_PAGE_LINE) return;
    for (int y = part->y; y <= bottom; ++y) {
        uint8_t *row = page + y * 320;
        if (part->x > 0) row[part->x] = row[part->x - 1];
        if (right < 319) row[right] = row[right + 1];
    }
    if (part->y > 0) memcpy(page + part->y * 320 + part->x, page + (part->y - 1) * 320 + part->x, (size_t)part->width);
    if (bottom < 199) memcpy(page + bottom * 320 + part->x, page + (bottom + 1) * 320 + part->x, (size_t)part->width);
}

int m11_modern_hud_draw_page(M11_ModernHudScaler *scaler,
    const uint8_t *indexed, const uint8_t palette[256][3],
    int viewportX, int viewportY, int skipViewport, int scale, uint8_t *rgba)
{
    static uint8_t page[320 * 200], ink[320 * 200], tint[320 * 200];
    uint8_t colors[256][3];
    M11_PagePart parts[M11_PAGE_PARTS];
    const M11_HudRect viewport = {viewportX, viewportY, 224, 136};
    if (!indexed || !palette || scale < M11_HUD_SCALE_MIN || scale > M11_HUD_SCALE_MAX) return 0;
    memcpy(page, indexed, sizeof(page));
    memcpy(colors, palette, sizeof(colors));
    fill_hatched(page, colors, viewportY == 31);
    const int count = m11_modern_page_parts(page, indexed, viewportX, viewportY, skipViewport, parts);
    if (scaler) uncover(scaler, parts, count);
    for (int i = 0; i < count; ++i) clear_rim(page, &parts[i]);
    for (int i = 0; i < count; ++i)
        if (parts[i].inked == M11_PAGE_WORD)
            m11_modern_page_text_erase(page, (const uint8_t (*)[3])colors, parts[i].x, parts[i].y,
                                       parts[i].width, parts[i].height);
    (void)m11_modern_page_text(page, (const uint8_t (*)[3])colors, viewportX, viewportY,
                               skipViewport ? viewport.width : 0, viewport.height, viewportY == 31, ink, tint);
    if (!scaler || !prepare(scaler, 320, 200, scale, &viewport) ||
        !set_flowing(scaler, page, (const uint8_t (*)[3])colors, parts, count)) return 0;
    if (!draw_lettered(scaler, page, ink, tint, 320, 200, (const uint8_t (*)[3])colors,
            &viewport, skipViewport, scale, NULL, 0)) return 0;
    for (int i = 0, below = 0; i < count; ++i) {
        if (parts[i].inked == M11_PAGE_FLOW) continue;
        const int drawn = cover(scaler, &parts[i], (const uint8_t (*)[3])colors, below);
        if (!parts[i].over) below = drawn;
    }
    if (rgba) copy_page(scaler, skipViewport ? &viewport : NULL, rgba,
                        (size_t)320 * (size_t)scale * 4u);
    return 1;
}

int m11_modern_hud_smooth_enabled(void)
{
    const char *value = getenv("FIRESTAFF_MODERN_HUD_SMOOTH");
    return !value || strcmp(value, "0") != 0;
}
