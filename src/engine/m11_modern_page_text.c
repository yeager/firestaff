#include "m11_modern_page_text.h"

#include <stdlib.h>
#include <string.h>

enum { W = 320, H = 200, WIDE = 5, TALL = 6, STEP = 6, SLOTS = 1024, LONGEST = W / STEP };

static uint32_t s_known[SLOTS]; /* Open hash of glyphs; 0 is free. */

static unsigned slot(uint32_t key)
{
    unsigned at = (key * 2654435761u) >> 22;
    while (s_known[at] && s_known[at] != key) at = (at + 1u) % SLOTS;
    return at;
}

void m11_modern_page_text_font(const uint8_t *rows)
{
    static uint8_t last[M11_PAGE_FONT_BYTES];
    static unsigned count;
    const char *wanted = getenv("FIRESTAFF_MODERN_TEXT");
    if (!rows || (wanted && !strcmp(wanted, "0")) || !memcmp(last, rows, sizeof(last))) return;
    memcpy(last, rows, sizeof(last));
    for (int c = 0; c < 128; ++c) {
        uint32_t key = 0;
        for (int y = 0; y < TALL; ++y) key = key << WIDE | (rows[y * 128 + c] & 31u);
        if (!key || count >= SLOTS / 2) continue;
        const unsigned at = slot(key);
        count += !s_known[at];
        s_known[at] = key;
    }
}

static int bits(uint32_t v)
{
    int n = 0;
    for (; v; v &= v - 1u) ++n;
    return n;
}

typedef struct Scan {
    const uint8_t *page;
    int x0, y0, x1, y1; /* Skipped. */
} Scan;

/* The glyph whose cell starts at (x, y) in this color: 0 for an empty cell,
 * and all ones for something else, or for a cell that touches the next one. */
static uint32_t glyph(const Scan *s, int x, int y, uint8_t color)
{
    uint32_t key = 0;
    if (x < 0 || y < 0 || x + WIDE > W || y + TALL > H ||
        (x < s->x1 && x + WIDE > s->x0 && y < s->y1 && y + TALL > s->y0)) return UINT32_MAX;
    for (int j = 0; j < TALL; ++j) {
        const uint8_t *row = s->page + (y + j) * W + x;
        if (x + WIDE < W && row[WIDE] == color) return UINT32_MAX;
        for (int i = 0; i < WIDE; ++i) key = key << 1 | (row[i] == color);
    }
    return key && s_known[slot(key)] != key ? UINT32_MAX : key;
}

/* One letter alone counts when it is large and stands on a single color. */
static int stands_alone(const Scan *s, int x, int y, uint8_t color)
{
    if (x < 1 || y < 1 || x + WIDE >= W || y + TALL >= H) return 0;
    const uint8_t ground = s->page[(y - 1) * W + x - 1];
    for (int j = -1; j <= TALL; ++j) for (int i = -1; i <= WIDE; ++i) {
        const uint8_t at = s->page[(y + j) * W + x + i];
        const int edge = i < 0 || j < 0 || i == WIDE || j == TALL;
        if (at != ground && (edge || at != color)) return 0;
    }
    return 1;
}

static int dark(const uint8_t *rgb) { return rgb[0] + rgb[1] + rgb[2] < 48; }

/* Show what lies around the letters where they were. */
static void fill_ground(uint8_t *page, const uint8_t *ink)
{
    static uint8_t open[W * H];
    int left = 0;
    for (int i = 0; i < W * H; ++i) left += open[i] = ink[i] != 0;
    for (int round = 0; left && round < 8; ++round) {
        static uint8_t next[W * H];
        memcpy(next, open, sizeof(next));
        for (int y = 0; y < H; ++y) for (int x = 0; x < W; ++x) {
            static const int8_t around[8][2] = {{-1,0},{1,0},{0,-1},{0,1},{-1,-1},{1,-1},{-1,1},{1,1}};
            uint8_t color[8];
            int many[8] = {0}, n = 0, best = 0;
            if (!open[y * W + x]) continue;
            for (int k = 0; k < 8; ++k) {
                const int i = x + around[k][0], j = y + around[k][1];
                int c = 0;
                if (i < 0 || j < 0 || i >= W || j >= H || open[j * W + i]) continue;
                while (c < n && color[c] != page[j * W + i]) ++c;
                if (c == n) color[n++] = page[j * W + i];
                many[c] += k < 4 ? 3 : 2;
                if (many[c] > many[best]) best = c;
            }
            if (!n) continue;
            page[y * W + x] = color[best];
            next[y * W + x] = 0;
            --left;
        }
        memcpy(open, next, sizeof(open));
    }
}

void m11_modern_page_text_erase(uint8_t *page, const uint8_t palette[256][3],
                                int x, int y, int width, int height)
{
    static uint8_t gone[W * H], before[W * H];
    memset(gone, 0, sizeof(gone));
    memcpy(before, page, sizeof(before));
    /* What touches the place, such as the bar below, gives it no color. */
    for (int j = y - 1; j <= y + height; ++j) for (int i = x - 1; i <= x + width; ++i) {
        if (i < 0 || j < 0 || i >= W || j >= H) continue;
        const uint8_t *rgb = palette[page[j * W + i]];
        int low = rgb[0], high = rgb[0];
        for (int c = 1; c < 3; ++c) {
            if (rgb[c] < low) low = rgb[c];
            if (rgb[c] > high) high = rgb[c];
        }
        gone[j * W + i] = high - low > 100 || dark(rgb);
    }
    fill_ground(page, gone);
    for (int j = y - 1; j <= y + height; ++j) for (int i = x - 1; i <= x + width; ++i)
        if (i >= 0 && j >= 0 && i < W && j < H && (i < x || j < y || i == x + width || j == y + height))
            page[j * W + i] = before[j * W + i];
}

/* Japanese letters have no even grid. Where a place holds nothing but thin
 * strokes in a few colors on a single one, all of them belong to letters. */
static int written(const Scan *s, uint8_t *page, int x0, int y0, int x1, int y1,
                   const uint8_t palette[256][3], uint8_t *ink, uint8_t *tint)
{
    int many[256] = {0}, ground = 0, colors = -1, found = 0;
    if (x0 < s->x1 && x1 > s->x0 && y0 < s->y1 && y1 > s->y0) return 0;
    for (int y = y0; y < y1; ++y) for (int x = x0; x < x1; ++x)
        if (++many[s->page[y * W + x]] > many[ground]) ground = s->page[y * W + x];
    for (int c = 0; c < 256; ++c) colors += many[c] != 0;
    if (x0 == 104 && !dark(palette[ground])) return 0; /* The choices are written on black. */
    if (colors < 1 || colors > 3 || many[ground] * 2 < (x1 - x0) * (y1 - y0)) return 0;
    for (int y = y0; y + 2 < y1; ++y) for (int x = x0; x + 2 < x1; ++x) {
        const uint8_t *at = s->page + y * W + x;
        int same = at[0] != ground;
        for (int k = 1; k < 9 && same; ++k) same = at[k / 3 * W + k % 3] == at[0];
        if (same) return 0;
    }
    for (int y = y0; y < y1; ++y) for (int x = x0; x < x1; ++x) {
        const int at = y * W + x, before = at - W - 1;
        const uint8_t color = s->page[at];
        if (color == ground || ink[at]) continue;
        ink[at] = colors > 1 && dark(palette[color]) && x > x0 && y > y0 &&
            ink[before] && !dark(palette[tint[before]]) ? M11_INK_SHADOW : M11_INK_LETTER;
        tint[at] = color;
        ++found;
    }
    for (int y = y0; y < y1; ++y) for (int x = x0; x < x1; ++x)
        if (ink[y * W + x]) page[y * W + x] = (uint8_t)ground;
    return found;
}

int m11_modern_page_text(uint8_t *page, const uint8_t palette[256][3],
                         int skipX, int skipY, int skipWidth, int skipHeight,
                         int japanese, uint8_t *ink, uint8_t *tint)
{
    const Scan s = {page, skipX, skipY, skipX + skipWidth, skipY + skipHeight};
    int letters = 0;
    memset(ink, 0, W * H);
    memset(tint, 0, W * H);
    for (int y = 0; y + 5 <= H; ++y) for (int x = 0; x + WIDE <= W; ++x) {
        const uint8_t *top = page + y * W + x;
        for (int i = 0; i < WIDE; ++i) {
            const uint8_t color = top[i];
            uint32_t run[LONGEST];
            int n = 0, drawn = 0, set = 0, seen = 0;
            for (int k = 0; k < i; ++k) seen |= top[k] == color;
            if (seen || top[WIDE - 1 + (x + WIDE < W)] == color) continue;
            if (x > 0 && (top[-1] == color || top[W - 1] == color || top[2 * W - 1] == color)) continue;
            if (ink[y * W + x + i]) continue;
            /* A line may have up to three empty places between its words. */
            for (int gap = 0; n < LONGEST; ++n) {
                run[n] = glyph(&s, x + n * STEP, y, color);
                if (run[n] == UINT32_MAX || (!n && !run[n])) break;
                gap = run[n] ? 0 : gap + 1;
                if (gap > 3) break;
                drawn += run[n] != 0;
                set += bits(run[n]);
            }
            if (!((drawn >= 3 && set >= 15) || (drawn == 2 && set >= 16) ||
                  (drawn == 1 && set >= 9 && stands_alone(&s, x, y, color)))) continue;
            for (int k = 0; k < n; ++k) for (int b = 0; b < WIDE * TALL; ++b) {
                const int at = (y + b / WIDE) * W + x + k * STEP + b % WIDE;
                if (!(run[k] >> (WIDE * TALL - 1 - b) & 1u)) continue;
                ink[at] = M11_INK_LETTER;
                tint[at] = color;
            }
            letters += drawn;
        }
    }
    if (letters) {
        /* A shadow lies one step down of every pixel, and one step right of that. */
        for (int y = 0; y + 1 < H; ++y) for (int x = 0; x + 1 < W; ++x) {
            const int at = y * W + x;
            if (ink[at] != M11_INK_LETTER || dark(palette[tint[at]])) continue;
            for (int below = at + W; below <= at + W + 1; ++below) {
                if (ink[below] || !dark(palette[page[below]])) continue;
                ink[below] = M11_INK_SHADOW;
                tint[below] = page[below];
            }
        }
        fill_ground(page, ink);
    }
    if (japanese) {
        /* Messages by line; names of the three bars; food, water and poison
         * beside their bars; the three choices at a mirror. */
        static const uint8_t places[][4] = {
            {0, 167, 232, 184}, {0, 184, 232, 200}, {4, 139, 44, 148}, {4, 148, 44, 157}, {4, 157, 44, 167},
            {112, 84, 148, 102}, {112, 112, 148, 126}, {112, 136, 148, 150},
            {104, 84, 217, 107}, {104, 112, 217, 134}, {104, 140, 217, 154}};
        for (size_t i = 0; i < sizeof(places) / sizeof(places[0]); ++i)
            letters += written(&s, page, places[i][0], places[i][1], places[i][2], places[i][3],
                               palette, ink, tint);
    }
    return letters;
}
