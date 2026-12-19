/*
 * menu_startup_render_modern_m12.c
 *
 * Bounded M12 slice: modern, high-resolution, true-color startup menu.
 * See menu_startup_render_modern_m12.h for the strict scope rules.
 *
 * Style goals:
 *   - 1920x1080 HD canvas, 24-bit RGB.
 *   - Indigo -> violet vertical gradient background with subtle
 *     diagonal lighting so the output demonstrably exceeds the 16
 *     colour VGA palette (tens of thousands of distinct RGB values).
 *   - Clean panel layout with rounded corners, soft outlines, and
 *     warm gold accents.
 *   - Title treatment with a gold gradient + shadow.
 *   - Card grid for DM1 / CSB / DM2 with legible version and
 *     checksum status.
 *   - V1 / V2 / V3 presentation mode badge drawn prominently.
 *   - Shared footer with keyboard hints.
 *
 * Base drawing is pure C99. The scan overlay can use the shared TTF adapter
 * for scalable localized text, then falls back to the built-in bitmap face.
 * The renderer only reads the public M12_StartupMenuState.
 */

#include "menu_startup_render_modern_m12.h"
#include "colorblind_m11.h"

#include "asset_status_m12.h"
#include "branding_firestaff_rail_m12.h"
#include "branding_logo_readme_m12.h"
#include "card_art_m12.h"
#include "card_art_generated_m12.h"
#include "changelog_m12.h"
#include "creature_art_m12.h"
#include "firestaff_l10n.h"
#include "menu_unicode_glyphs_m12.h"
#include "menu_row_metrics_m12.h"
#include "m11_game_text_ttf_renderer_pc34_compat.h"
#include "ui_scale_m11.h"

#include <ctype.h>
#include <stdarg.h>
#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "firestaff_po_loader.h"

/* -------------------------------------------------------------------------- */
/* Colour helpers                                                             */
/* -------------------------------------------------------------------------- */

typedef struct {
    unsigned char r;
    unsigned char g;
    unsigned char b;
} M12_RGB;

static M12_RGB rgb(unsigned char r, unsigned char g, unsigned char b) {
    M12_RGB c = {r, g, b};
    return c;
}

static unsigned char clamp_u8(int v) {
    if (v < 0) return 0;
    if (v > 255) return 255;
    return (unsigned char)v;
}

static M12_RGB mix_rgb(M12_RGB a, M12_RGB b, int t, int total) {
    if (total <= 0) {
        return a;
    }
    if (t < 0) t = 0;
    if (t > total) t = total;
    M12_RGB out;
    out.r = clamp_u8(a.r + ((b.r - a.r) * t) / total);
    out.g = clamp_u8(a.g + ((b.g - a.g) * t) / total);
    out.b = clamp_u8(a.b + ((b.b - a.b) * t) / total);
    return out;
}

static M12_RGB scale_rgb(M12_RGB c, int num, int den) {
    if (den <= 0) den = 1;
    M12_RGB out;
    out.r = clamp_u8((int)c.r * num / den);
    out.g = clamp_u8((int)c.g * num / den);
    out.b = clamp_u8((int)c.b * num / den);
    return out;
}

/* Theme palette */
static M12_RGB COLOR_BG_TOP(void)      { return rgb(9,  10, 28); }
static M12_RGB COLOR_BG_BOTTOM(void)   { return rgb(38, 17, 62); }
static M12_RGB COLOR_PANEL_FILL(void)  { return rgb(22, 22, 46); }
static M12_RGB COLOR_PANEL_EDGE(void)  { return rgb(92, 82, 148); }
static M12_RGB COLOR_TEXT(void)        { return rgb(240, 236, 225); }
static M12_RGB COLOR_TEXT_DIM(void)    { return rgb(176, 170, 192); }
static M12_RGB COLOR_TEXT_FAINT(void)  { return rgb(120, 112, 148); }
static M12_RGB COLOR_ACCENT(void)      { return rgb(232, 184, 88); }
static M12_RGB COLOR_ACCENT_HI(void)   { return rgb(255, 222, 148); }
static M12_RGB COLOR_OK(void)          { return rgb(120, 200, 130); }
static M12_RGB COLOR_WARN(void)        { return rgb(220, 170, 90); }
static M12_RGB COLOR_BAD(void)         { return rgb(210, 96, 96); }
static M12_RGB COLOR_V1(void)          { return rgb(232, 184, 88); }
static M12_RGB COLOR_V2(void)          { return rgb(120, 196, 236); }
static M12_RGB COLOR_SHADOW(void)      { return rgb(6, 6, 14); }

/* Keep the renderer ignorant of catalog storage.  Every semantic string
 * crosses this final presentation boundary; missing translations retain the
 * exact source/game string as the fallback. */
static const char* modern_tr(const M12_StartupMenuState* state,
                             const char* source_text) {
    return M12_StartupMenu_Translate(state, source_text);
}

/* Optional message rows are absent, not translatable empty strings. Keeping
 * that distinction here also prevents xgettext from treating "" as a real
 * catalog key (the empty msgid is reserved for gettext metadata). */
static const char* modern_tr_optional(const M12_StartupMenuState* state,
                                      const char* source_text) {
    return (source_text && source_text[0]) ? modern_tr(state, source_text) : "";
}

/* -------------------------------------------------------------------------- */
/* Pixel plotting                                                             */
/* -------------------------------------------------------------------------- */

typedef struct {
    unsigned char* rgba;
    int w;
    int h;
} M12_ModernCanvas;

static void put_pixel(M12_ModernCanvas* c, int x, int y, M12_RGB col) {
    if (x < 0 || y < 0 || x >= c->w || y >= c->h) {
        return;
    }
    unsigned char* p = c->rgba + (y * c->w + x) * 4;
    p[0] = col.r;
    p[1] = col.g;
    p[2] = col.b;
    p[3] = 0xFF;
}

static void blend_pixel(M12_ModernCanvas* c, int x, int y, M12_RGB col, int alpha) {
    if (x < 0 || y < 0 || x >= c->w || y >= c->h) {
        return;
    }
    if (alpha <= 0) return;
    if (alpha >= 255) {
        put_pixel(c, x, y, col);
        return;
    }
    unsigned char* p = c->rgba + (y * c->w + x) * 4;
    int invA = 255 - alpha;
    p[0] = clamp_u8((p[0] * invA + col.r * alpha) / 255);
    p[1] = clamp_u8((p[1] * invA + col.g * alpha) / 255);
    p[2] = clamp_u8((p[2] * invA + col.b * alpha) / 255);
    p[3] = 0xFF;
}

static void fill_rect(M12_ModernCanvas* c, int x, int y, int w, int h, M12_RGB col) {
    for (int yy = y; yy < y + h; ++yy) {
        for (int xx = x; xx < x + w; ++xx) {
            put_pixel(c, xx, yy, col);
        }
    }
}

static void hline(M12_ModernCanvas* c, int x, int y, int w, M12_RGB col) {
    for (int i = 0; i < w; ++i) put_pixel(c, x + i, y, col);
}
static void vline(M12_ModernCanvas* c, int x, int y, int h, M12_RGB col) {
    for (int i = 0; i < h; ++i) put_pixel(c, x, y + i, col);
}

/* Soft rounded rectangle: fill, then pinch corners and stroke. */
static void fill_rounded_rect(M12_ModernCanvas* c, int x, int y, int w, int h, int radius, M12_RGB col) {
    if (radius < 0) radius = 0;
    if (radius > w / 2) radius = w / 2;
    if (radius > h / 2) radius = h / 2;
    for (int yy = 0; yy < h; ++yy) {
        for (int xx = 0; xx < w; ++xx) {
            int dx = 0;
            int dy = 0;
            if (xx < radius)          dx = radius - xx;
            else if (xx >= w - radius) dx = xx - (w - radius - 1);
            if (yy < radius)          dy = radius - yy;
            else if (yy >= h - radius) dy = yy - (h - radius - 1);
            if (dx > 0 && dy > 0) {
                if (dx * dx + dy * dy > radius * radius) {
                    continue;
                }
            }
            put_pixel(c, x + xx, y + yy, col);
        }
    }
}

static void stroke_rounded_rect(M12_ModernCanvas* c, int x, int y, int w, int h, int radius, M12_RGB col) {
    /* Approximate by drawing a filled rounded rect one pixel bigger and
     * subtracting... but for simplicity: draw 4 straight edges, then
     * corner arcs. */
    if (radius < 0) radius = 0;
    if (radius > w / 2) radius = w / 2;
    if (radius > h / 2) radius = h / 2;
    hline(c, x + radius, y, w - 2 * radius, col);
    hline(c, x + radius, y + h - 1, w - 2 * radius, col);
    vline(c, x, y + radius, h - 2 * radius, col);
    vline(c, x + w - 1, y + radius, h - 2 * radius, col);
    for (int i = 0; i <= radius; ++i) {
        for (int j = 0; j <= radius; ++j) {
            int d2 = i * i + j * j;
            if (d2 <= radius * radius && d2 >= (radius - 1) * (radius - 1)) {
                put_pixel(c, x + radius - i, y + radius - j, col);
                put_pixel(c, x + w - 1 - (radius - i), y + radius - j, col);
                put_pixel(c, x + radius - i, y + h - 1 - (radius - j), col);
                put_pixel(c, x + w - 1 - (radius - i), y + h - 1 - (radius - j), col);
            }
        }
    }
}

/* Vertical gradient fill (rect spans y0..y1). */
static void fill_vgradient(M12_ModernCanvas* c, int x, int y, int w, int h, M12_RGB top, M12_RGB bot) {
    /* Most modern-menu gradients are wholly inside the canvas. Write those
     * rows directly instead of paying put_pixel's clipping checks for every
     * pixel; retain the clipped path for off-canvas layout edges. */
    if (w > 0 && h > 0 && x >= 0 && y >= 0 &&
        w <= c->w && h <= c->h && x <= c->w - w && y <= c->h - h) {
        for (int yy = 0; yy < h; ++yy) {
            M12_RGB row = mix_rgb(top, bot, yy, h - 1);
            unsigned char* pixel = c->rgba +
                (((size_t)(y + yy) * (size_t)c->w + (size_t)x) * 4U);
            for (int xx = 0; xx < w; ++xx) {
                pixel[0] = row.r;
                pixel[1] = row.g;
                pixel[2] = row.b;
                pixel[3] = 0xFF;
                pixel += 4;
            }
        }
        return;
    }
    for (int yy = 0; yy < h; ++yy) {
        M12_RGB row = mix_rgb(top, bot, yy, h - 1);
        for (int xx = 0; xx < w; ++xx) {
            put_pixel(c, x + xx, y + yy, row);
        }
    }
}

/* -------------------------------------------------------------------------- */
/* Background with subtle diagonal highlight + noise grid                     */
/* -------------------------------------------------------------------------- */

static void draw_background(M12_ModernCanvas* c, const M12_StartupMenuState* state) {
    M12_RGB top = COLOR_BG_TOP();
    M12_RGB bot = COLOR_BG_BOTTOM();
    unsigned int tick = state ? state->frameTick : 0U;
    for (int y = 0; y < c->h; ++y) {
        M12_RGB row = mix_rgb(top, bot, y, c->h - 1);
        for (int x = 0; x < c->w; ++x) {
            /* Diagonal highlight: soft brighten along the
             * top-left to bottom-right axis. */
            int diag = (x + y) - (c->w + c->h) / 4;
            int highlight = 0;
            if (diag > 0 && diag < (c->w + c->h) / 2) {
                highlight = (diag * 14) / ((c->w + c->h) / 2);
            }
            int r = row.r + highlight;
            int g = row.g + highlight;
            int b = row.b + highlight / 2;
            /* Stable deterministic texture noise so same state ->
             * same output. */
            int torch = (int)((tick * 3U + (unsigned int)(x / 18) + (unsigned int)(y / 11)) % 46U);
            if (torch > 23) torch = 46 - torch;
            highlight += torch / 5;
            int n = ((x * 131 + y * 197 + (x ^ y) * 17 + (int)(tick & 15U) * 23) & 0x1F) - 16;
            r += n / 8;
            g += n / 10;
            b += n / 6;
            put_pixel(c, x, y, rgb(clamp_u8(r), clamp_u8(g), clamp_u8(b)));
        }
    }

    /* Faded generated dungeon hall: perspective stones, door glow, and
     * torch movement. It behaves like a muted background video without
     * competing with the interactive cards. */
    {
        int cx = c->w / 2 + 150;
        int horizon = c->h / 2 - 42;
        M12_RGB stone = rgb(54, 48, 64);
        M12_RGB line = rgb(96, 78, 74);
        for (int i = -8; i <= 8; ++i) {
            int floorX = cx + i * 190;
            int topX = cx + i * 22;
            for (int t = 0; t < 100; ++t) {
                int x = topX + (floorX - topX) * t / 99;
                int y = horizon + (c->h - horizon) * t / 99;
                blend_pixel(c, x, y, line, 42);
                blend_pixel(c, x + 1, y, stone, 22);
            }
        }
        for (int j = 0; j < 10; ++j) {
            int y = horizon + 28 + j * j * 8;
            int w = 120 + j * 150;
            hline(c, cx - w / 2, y, w, rgb(78, 62, 64));
        }
        fill_rounded_rect(c, cx - 118, horizon - 130, 236, 276, 28, rgb(8, 7, 14));
        stroke_rounded_rect(c, cx - 118, horizon - 130, 236, 276, 28, rgb(94, 70, 54));
        for (int gy = 0; gy < 148; ++gy) {
            int alpha = 48 - gy / 4;
            if (alpha <= 0) break;
            hline(c, cx - 84 + gy / 3, horizon + 54 + gy, 168 - (gy * 2) / 3, rgb(214, 104, 40));
            for (int gx = cx - 84 + gy / 3; gx < cx + 84 - gy / 3; ++gx) {
                blend_pixel(c, gx, horizon + 54 + gy, rgb(238, 126, 48), alpha);
            }
        }
        for (int side = -1; side <= 1; side += 2) {
            int tx = cx + side * 330;
            int flame = (int)((tick + (unsigned int)(side > 0 ? 13 : 0)) % 36U);
            if (flame > 18) flame = 36 - flame;
            fill_rect(c, tx - 10, horizon - 24, 20, 120, rgb(30, 22, 16));
            for (int r = 0; r < 80; ++r) {
                int ww = 70 - r / 2 + flame / 2;
                int yy = horizon - 74 + r;
                int a = 52 - r / 2;
                if (a <= 0) break;
                for (int xx = tx - ww / 2; xx < tx + ww / 2; ++xx) {
                    blend_pixel(c, xx, yy, rgb(232, 116, 38), a);
                }
            }
        }
    }

    /* Dark veil keeps the living image behind the UI. */
    for (int y = 0; y < c->h; ++y) {
        for (int x = 0; x < c->w; ++x) {
            blend_pixel(c, x, y, rgb(0, 0, 0), 118);
        }
    }
}

/* The full host backdrop is a soft animated texture behind the controls. Its
 * source animation is deliberately slower than the menu's input and card
 * highlight updates. Keep one rendered backdrop for two menu frames so the
 * 1920x1080 gradient, hall and veil do not consume a full CPU pass every
 * 16 ms. The foreground still redraws and presents at the normal menu rate. */
static void draw_background_cached(M12_ModernCanvas* c,
                                   const M12_StartupMenuState* state) {
    enum { BACKGROUND_REFRESH_FRAMES = 2 };
    static unsigned char* cachedRgba;
    static size_t cachedBytes;
    static int cachedWidth;
    static int cachedHeight;
    static unsigned int cachedFrameBucket;
    static int cacheValid;
    const unsigned int frameTick = state ? state->frameTick : 0U;
    const unsigned int frameBucket = frameTick / BACKGROUND_REFRESH_FRAMES;
    const size_t byteCount = (size_t)c->w * (size_t)c->h * 4U;

    if (byteCount == 0U) return;
    if (!cachedRgba || cachedBytes != byteCount ||
        cachedWidth != c->w || cachedHeight != c->h) {
        unsigned char* replacement = (unsigned char*)realloc(cachedRgba,
                                                              byteCount);
        if (!replacement) {
            cacheValid = 0;
            draw_background(c, state);
            return;
        }
        cachedRgba = replacement;
        cachedBytes = byteCount;
        cachedWidth = c->w;
        cachedHeight = c->h;
        cacheValid = 0;
    }
    if (!cacheValid || cachedFrameBucket != frameBucket) {
        M12_ModernCanvas background = {cachedRgba, c->w, c->h};
        draw_background(&background, state);
        cachedFrameBucket = frameBucket;
        cacheValid = 1;
    }
    memcpy(c->rgba, cachedRgba, cachedBytes);
}

/* -------------------------------------------------------------------------- */
/* Font: compact, high-contrast 5x7 UI face (A-Z, 0-9, punctuation).  A small */
/* antialiased edge pass gives every start-menu view one calmer, less harsh    */
/* typographic treatment without requiring a platform font or font runtime.   */
/* -------------------------------------------------------------------------- */

typedef struct {
    char ch;
    unsigned char rows[7]; /* each byte: bit4 ... bit0 = leftmost ... rightmost */
} ModernGlyph;

static const ModernGlyph g_glyphs[] = {
    {' ', {0, 0, 0, 0, 0, 0, 0}},
    {'!', {4, 4, 4, 4, 4, 0, 4}},
    {'-', {0, 0, 0, 31, 0, 0, 0}},
    {'.', {0, 0, 0, 0, 0, 12, 12}},
    {',', {0, 0, 0, 0, 0, 12, 4}},
    {':', {0, 12, 12, 0, 12, 12, 0}},
    {'/', {1, 1, 2, 4, 8, 16, 16}},
    {'>', {16, 8, 4, 2, 4, 8, 16}},
    {'<', {1, 2, 4, 8, 4, 2, 1}},
    {'+', {0, 4, 4, 31, 4, 4, 0}},
    {'(', {6, 8, 16, 16, 16, 8, 6}},
    {')', {12, 2, 1, 1, 1, 2, 12}},
    {'[', {14, 8, 8, 8, 8, 8, 14}},
    {']', {14, 2, 2, 2, 2, 2, 14}},
    {'\'', {4, 4, 0, 0, 0, 0, 0}},
    {'"', {10, 10, 0, 0, 0, 0, 0}},
    {'%', {17, 18, 4, 4, 4, 9, 17}},
    {'#', {10, 10, 31, 10, 31, 10, 10}},
    {'0', {14, 17, 19, 21, 25, 17, 14}},
    {'1', {4, 12, 4, 4, 4, 4, 14}},
    {'2', {14, 17, 1, 2, 4, 8, 31}},
    {'3', {30, 1, 1, 14, 1, 1, 30}},
    {'4', {2, 6, 10, 18, 31, 2, 2}},
    {'5', {31, 16, 16, 30, 1, 1, 30}},
    {'6', {14, 16, 16, 30, 17, 17, 14}},
    {'7', {31, 1, 2, 4, 8, 8, 8}},
    {'8', {14, 17, 17, 14, 17, 17, 14}},
    {'9', {14, 17, 17, 15, 1, 1, 14}},
    {'A', {14, 17, 17, 31, 17, 17, 17}},
    {'B', {30, 17, 17, 30, 17, 17, 30}},
    {'C', {14, 17, 16, 16, 16, 17, 14}},
    {'D', {30, 17, 17, 17, 17, 17, 30}},
    {'E', {31, 16, 16, 30, 16, 16, 31}},
    {'F', {31, 16, 16, 30, 16, 16, 16}},
    {'G', {14, 17, 16, 23, 17, 17, 14}},
    {'H', {17, 17, 17, 31, 17, 17, 17}},
    {'I', {31, 4, 4, 4, 4, 4, 31}},
    {'J', {7, 2, 2, 2, 18, 18, 12}},
    {'K', {17, 18, 20, 24, 20, 18, 17}},
    {'L', {16, 16, 16, 16, 16, 16, 31}},
    {'M', {17, 27, 21, 21, 17, 17, 17}},
    {'N', {17, 25, 21, 19, 17, 17, 17}},
    {'O', {14, 17, 17, 17, 17, 17, 14}},
    {'P', {30, 17, 17, 30, 16, 16, 16}},
    {'Q', {14, 17, 17, 17, 21, 18, 13}},
    {'R', {30, 17, 17, 30, 20, 18, 17}},
    {'S', {15, 16, 16, 14, 1, 1, 30}},
    {'T', {31, 4, 4, 4, 4, 4, 4}},
    {'U', {17, 17, 17, 17, 17, 17, 14}},
    {'V', {17, 17, 17, 17, 17, 10, 4}},
    {'W', {17, 17, 17, 21, 21, 21, 10}},
    {'X', {17, 17, 10, 4, 10, 17, 17}},
    {'Y', {17, 17, 10, 4, 4, 4, 4}},
    {'Z', {31, 1, 2, 4, 8, 16, 31}}
};

static const ModernGlyph* find_glyph(char ch) {
    if (ch >= 'a' && ch <= 'z') {
        ch = (char)(ch - 'a' + 'A');
    }
    for (size_t i = 0; i < sizeof(g_glyphs) / sizeof(g_glyphs[0]); ++i) {
        if (g_glyphs[i].ch == ch) {
            return &g_glyphs[i];
        }
    }
    return &g_glyphs[0]; /* space */
}

static unsigned int utf8_next_codepoint(const char** p) {
    const unsigned char* s;
    unsigned int cp;
    if (!p || !*p || **p == '\0') return 0U;
    s = (const unsigned char*)*p;
    if (s[0] < 0x80U) {
        *p += 1;
        return (unsigned int)s[0];
    }
    if ((s[0] & 0xE0U) == 0xC0U && (s[1] & 0xC0U) == 0x80U) {
        cp = ((unsigned int)(s[0] & 0x1FU) << 6) | (unsigned int)(s[1] & 0x3FU);
        *p += 2;
        return cp;
    }
    if ((s[0] & 0xF0U) == 0xE0U && (s[1] & 0xC0U) == 0x80U && (s[2] & 0xC0U) == 0x80U) {
        cp = ((unsigned int)(s[0] & 0x0FU) << 12) |
             ((unsigned int)(s[1] & 0x3FU) << 6) |
             (unsigned int)(s[2] & 0x3FU);
        *p += 3;
        return cp;
    }
    if ((s[0] & 0xF8U) == 0xF0U && (s[1] & 0xC0U) == 0x80U &&
        (s[2] & 0xC0U) == 0x80U && (s[3] & 0xC0U) == 0x80U) {
        cp = ((unsigned int)(s[0] & 0x07U) << 18) |
             ((unsigned int)(s[1] & 0x3FU) << 12) |
             ((unsigned int)(s[2] & 0x3FU) << 6) |
             (unsigned int)(s[3] & 0x3FU);
        *p += 4;
        return cp;
    }
    *p += 1;
    return '?';
}

typedef struct {
    int scale;
    int tracking;       /* extra pixels between glyphs at unit scale (x scale) */
    int shadow;         /* 0 = off, positive = offset magnitude */
    M12_RGB color;
    M12_RGB shadowColor;
} ModernTextStyle;

static ModernTextStyle text_style_make(int scale, M12_RGB color, int shadow) {
    ModernTextStyle s;
    int baseScale = scale < 1 ? 1 : scale;
    s.scale = baseScale + M11_UIScale_GetFontScale() - 1;
    s.tracking = 1;
    s.shadow = shadow;
    s.color = color;
    s.shadowColor = COLOR_SHADOW();
    return s;
}

static int glyph_width_px(int scale, int tracking) {
    return (5 + tracking) * scale;
}

static int text_width_px(const char* s, const ModernTextStyle* st) {
    if (!s) return 0;
    int w = 0;
    const char* p = s;
    while (*p != '\0') {
        unsigned int cp = utf8_next_codepoint(&p);
        if (cp < 0x80U) {
            w += glyph_width_px(st->scale, st->tracking);
        } else {
            const M12_UnicodeGlyph* glyph = M12_FindUnicodeGlyph(cp);
            int gw = glyph ? (int)glyph->width : 8;
            w += (gw + st->tracking) * st->scale;
        }
    }
    w -= st->tracking * st->scale;
    if (w < 0) w = 0;
    return w;
}

/* Return the longest UTF-8 prefix that ends at a codepoint boundary. This is
 * used when bounding menu labels before measuring or inserting an ellipsis;
 * snprintf's byte limit alone can split a multibyte character. Invalid lead
 * bytes are kept as individual bytes so the renderer's existing replacement
 * behavior remains deterministic. */
static size_t utf8_prefix_boundary(const char* text, size_t maxBytes) {
    const char* p = text;
    size_t accepted = 0U;
    if (!text) return 0U;
    while (*p && accepted < maxBytes) {
        const char* next = p;
        size_t remaining = maxBytes - accepted;
        (void)utf8_next_codepoint(&next);
        if ((size_t)(next - p) > remaining) break;
        accepted += (size_t)(next - p);
        p = next;
    }
    return accepted;
}

/* A suffix byte count can also begin in a UTF-8 continuation byte. Move its
 * start forward to the next lead byte before appending it after an ellipsis. */
static size_t utf8_suffix_start(const char* text, size_t suffixBytes) {
    size_t length;
    size_t start;
    if (!text) return 0U;
    length = strlen(text);
    start = suffixBytes < length ? length - suffixBytes : 0U;
    while (start < length &&
           (((unsigned char)text[start] & 0xC0U) == 0x80U)) {
        ++start;
    }
    return start;
}

static void draw_glyph(M12_ModernCanvas* c, int x, int y,
                       const ModernGlyph* g, const ModernTextStyle* st) {
    int scale = st->scale;
    for (int row = 0; row < 7; ++row) {
        unsigned char bits = g->rows[row];
        for (int col = 0; col < 5; ++col) {
            int on = (bits >> (4 - col)) & 1;
            if (!on) continue;
            int px = x + col * scale;
            int py = y + row * scale;
            if (st->shadow > 0) {
                fill_rect(c,
                          px + st->shadow, py + st->shadow,
                          scale, scale,
                          st->shadowColor);
            }
            /* Feather only the outside edge.  This removes the jagged
             * all-or-nothing appearance of the original bitmap face while
             * preserving the exact glyph metrics used by every menu view. */
            blend_pixel(c, px - 1, py, st->color, 52);
            blend_pixel(c, px + scale, py, st->color, 52);
            blend_pixel(c, px, py - 1, st->color, 52);
            blend_pixel(c, px, py + scale, st->color, 52);
            fill_rect(c, px, py, scale, scale, st->color);
        }
    }
}

static void draw_unicode_glyph(M12_ModernCanvas* c, int x, int y,
                               unsigned int cp, const ModernTextStyle* st) {
    const M12_UnicodeGlyph* glyph = M12_FindUnicodeGlyph(cp);
    int scale = st->scale;
    if (!glyph) {
        fill_rect(c, x, y, 8 * scale, scale, st->color);
        fill_rect(c, x, y + 9 * scale, 8 * scale, scale, st->color);
        fill_rect(c, x, y, scale, 10 * scale, st->color);
        fill_rect(c, x + 7 * scale, y, scale, 10 * scale, st->color);
        return;
    }
    for (int row = 0; row < glyph->height; ++row) {
        uint16_t bits = glyph->rows[row];
        for (int col = 0; col < glyph->width; ++col) {
            if (!((bits >> (15 - col)) & 1U)) continue;
            int px = x + col * scale;
            int py = y + row * scale;
            if (st->shadow > 0) {
                fill_rect(c, px + st->shadow, py + st->shadow, scale, scale, st->shadowColor);
            }
            blend_pixel(c, px - 1, py, st->color, 52);
            blend_pixel(c, px + scale, py, st->color, 52);
            blend_pixel(c, px, py - 1, st->color, 52);
            blend_pixel(c, px, py + scale, st->color, 52);
            fill_rect(c, px, py, scale, scale, st->color);
        }
    }
}

static void draw_text(M12_ModernCanvas* c, int x, int y,
                      const char* s, const ModernTextStyle* st) {
    if (!s) return;
    int cursor = x;
    const char* p = s;
    while (*p != '\0') {
        unsigned int cp = utf8_next_codepoint(&p);
        if (cp < 0x80U) {
            const ModernGlyph* g = find_glyph((char)cp);
            draw_glyph(c, cursor, y, g, st);
            cursor += glyph_width_px(st->scale, st->tracking);
        } else {
            const M12_UnicodeGlyph* glyph = M12_FindUnicodeGlyph(cp);
            draw_unicode_glyph(c, cursor, y, cp, st);
            cursor += ((glyph ? (int)glyph->width : 8) + st->tracking) * st->scale;
        }
    }
}

static void draw_text_centered(M12_ModernCanvas* c, int cx, int y,
                               const char* s, const ModernTextStyle* st) {
    int w = text_width_px(s, st);
    draw_text(c, cx - w / 2, y, s, st);
}

static void draw_text_centered_fit(M12_ModernCanvas* c, int cx, int y,
                                   const char* s,
                                   const ModernTextStyle* st,
                                   int maxW) {
    char fitted[256];
    ModernTextStyle fitStyle;
    size_t sourceLen;
    size_t targetLen;
    if (!c || !st || maxW <= 0) {
        return;
    }
    fitStyle = *st;
    if (!s) {
        s = "";
    }
    sourceLen = strlen(s);
    if (sourceLen >= sizeof(fitted)) {
        sourceLen = sizeof(fitted) - 1U;
    }
    sourceLen = utf8_prefix_boundary(s, sourceLen);
    memcpy(fitted, s, sourceLen);
    fitted[sourceLen] = '\0';
    /* Preserve complete translated labels by reducing the bitmap face to
     * its minimum readable scale before adding an ellipsis. */
    while (fitStyle.scale > 1 && text_width_px(fitted, &fitStyle) > maxW) {
        --fitStyle.scale;
    }
    if (text_width_px(fitted, &fitStyle) <= maxW) {
        draw_text_centered(c, cx, y, fitted, &fitStyle);
        return;
    }
    targetLen = sourceLen;
    while (targetLen > 8U) {
        size_t front = utf8_prefix_boundary(s, (targetLen - 3U) / 2U);
        size_t back = targetLen - 3U - front;
        size_t suffixStart = utf8_suffix_start(s, back);
        snprintf(fitted,
                 sizeof(fitted),
                 "%.*s...%s",
                 (int)front,
                 s,
                 s + suffixStart);
        if (text_width_px(fitted, &fitStyle) <= maxW) {
            draw_text_centered(c, cx, y, fitted, &fitStyle);
            return;
        }
        --targetLen;
    }
    draw_text_centered(c, cx, y, "...", &fitStyle);
}

/* Use the same cached, language-aware Noto/system font as the game text when
 * it is available. Keep the deterministic bitmap face as the fallback for
 * builds without SDL_ttf or machines without a suitable font. */
static int draw_ttf_centered_fit(M12_ModernCanvas* c, int cx, int y,
                                 const char* text, int maxWidth,
                                 int fontSize, M12_RGB color) {
    int measuredWidth = 0;
    int size = M11_UIScale_Apply(fontSize);
    if (!c || !text || !text[0] || maxWidth <= 0) return 0;
    while (size >= 10) {
        if (m11_ttf_measure_string(text, size, &measuredWidth) &&
            measuredWidth <= maxWidth) {
            return m11_ttf_render_rgba_string(
                c->rgba, c->w, c->h, cx - measuredWidth / 2, y,
                text, size, color.r, color.g, color.b);
        }
        size -= 2;
    }
    return 0;
}

static void draw_text_gradient(M12_ModernCanvas* c, int x, int y, const char* s,
                               int scale, M12_RGB top, M12_RGB bot, M12_RGB shadow) {
    if (!s) return;
    ModernTextStyle sh = text_style_make(scale, shadow, 0);
    /* Shadow pass */
    for (int dy = 2; dy <= 4; ++dy) {
        ModernTextStyle ps = sh;
        ps.color = shadow;
        draw_text(c, x + dy, y + dy, s, &ps);
    }
    /* Gradient scan: draw each row of each glyph at a mixed colour. */
    int step = glyph_width_px(scale, 1);
    int rowTotal = 7 * scale - 1;
    for (int i = 0; s[i] != '\0'; ++i) {
        const ModernGlyph* g = find_glyph(s[i]);
        for (int row = 0; row < 7; ++row) {
            unsigned char bits = g->rows[row];
            for (int col = 0; col < 5; ++col) {
                int on = (bits >> (4 - col)) & 1;
                if (!on) continue;
                for (int py = 0; py < scale; ++py) {
                    int yy = row * scale + py;
                    M12_RGB c_ = mix_rgb(top, bot, yy, rowTotal);
                    fill_rect(c,
                              x + i * step + col * scale,
                              y + yy,
                              scale, 1,
                              c_);
                }
            }
        }
    }
}

/* -------------------------------------------------------------------------- */
/* Layout & panels                                                            */
/* -------------------------------------------------------------------------- */

static void draw_panel(M12_ModernCanvas* c, int x, int y, int w, int h,
                       M12_RGB fill, M12_RGB edge, int radius) {
    /* Drop shadow */
    for (int i = 1; i <= 10; ++i) {
        int alpha = 40 - i * 3;
        if (alpha <= 0) break;
        for (int xx = x + i; xx < x + w + i; ++xx) {
            blend_pixel(c, xx, y + h + i, COLOR_SHADOW(), alpha);
        }
        for (int yy = y + i; yy < y + h + i; ++yy) {
            blend_pixel(c, x + w + i, yy, COLOR_SHADOW(), alpha);
        }
    }
    fill_rounded_rect(c, x, y, w, h, radius, fill);
    /* Inner highlight along the top edge */
    for (int i = 0; i < w - 2 * radius - 2; ++i) {
        blend_pixel(c, x + radius + 1 + i, y + 1,
                    rgb(clamp_u8(fill.r + 38),
                        clamp_u8(fill.g + 32),
                        clamp_u8(fill.b + 52)), 160);
    }
    stroke_rounded_rect(c, x, y, w, h, radius, edge);
}

static void blend_rect(M12_ModernCanvas* c, int x, int y, int w, int h,
                       M12_RGB col, int alpha) {
    int yy;
    int xx;
    if (!c || w <= 0 || h <= 0 || alpha <= 0) {
        return;
    }
    for (yy = y; yy < y + h; ++yy) {
        for (xx = x; xx < x + w; ++xx) {
            blend_pixel(c, xx, yy, col, alpha);
        }
    }
}

/* -------------------------------------------------------------------------- */
/* Header: logo + title + mode badge                                          */
/* -------------------------------------------------------------------------- */

static const char* language_short(const M12_StartupMenuState* state) {
    int li = state && !state->languageExplicit
        ? M12_StartupMenu_GetLanguageCount() - 1
        : (state ? state->settings.languageIndex : 0);
    const char* code = M12_StartupMenu_GetLanguageCode(li);
    return code ? code : "EN";
}

static void draw_setting_row(M12_ModernCanvas* c, int x, int y, int w,
                             const char* label, const char* value,
                             int selected);

static int language_code_is(const char* code, const char* expected) {
    return code && expected && strcmp(code, expected) == 0;
}

static void draw_language_flag(M12_ModernCanvas* c, int x, int y, int w, int h,
                               const char* code) {
    M12_RGB white = rgb(232, 232, 226);
    M12_RGB red = rgb(196, 38, 42);
    M12_RGB blue = rgb(30, 66, 150);
    M12_RGB yellow = rgb(236, 196, 54);
    M12_RGB green = rgb(36, 138, 78);
    M12_RGB black = rgb(18, 18, 20);
    fill_rounded_rect(c, x, y, w, h, 4, white);
    stroke_rounded_rect(c, x, y, w, h, 4, rgb(72, 78, 96));
    if (language_code_is(code, "EN")) {
        /* Compact Union Jack marker for the English locale. */
        fill_rect(c, x + 2, y + 2, w - 4, h - 4, blue);
        fill_rect(c, x + 2, y + h / 2 - h / 7, w - 4, h / 3, white);
        fill_rect(c, x + w / 2 - w / 10, y + 2, w / 5, h - 4, white);
        fill_rect(c, x + 2, y + h / 2 - h / 14, w - 4, h / 7, red);
        fill_rect(c, x + w / 2 - w / 20, y + 2, w / 10, h - 4, red);
    } else if (language_code_is(code, "SV")) {
        fill_rect(c, x + 2, y + 2, w - 4, h - 4, blue);
        fill_rect(c, x + w / 3, y + 2, w / 7, h - 4, yellow);
        fill_rect(c, x + 2, y + h / 2 - h / 10, w - 4, h / 5, yellow);
    } else if (language_code_is(code, "FR") || language_code_is(code, "NL")) {
        if (language_code_is(code, "FR")) {
            fill_rect(c, x + 2, y + 2, (w - 4) / 3, h - 4, blue);
            fill_rect(c, x + 2 + 2 * ((w - 4) / 3), y + 2, (w - 4) / 3, h - 4, red);
        } else {
            fill_rect(c, x + 2, y + 2, w - 4, (h - 4) / 3, red);
            fill_rect(c, x + 2, y + 2 + 2 * ((h - 4) / 3), w - 4, (h - 4) / 3, blue);
        }
    } else if (language_code_is(code, "DE")) {
        fill_rect(c, x + 2, y + 2, w - 4, (h - 4) / 3, black);
        fill_rect(c, x + 2, y + 2 + (h - 4) / 3, w - 4, (h - 4) / 3, red);
        fill_rect(c, x + 2, y + 2 + 2 * ((h - 4) / 3), w - 4, (h - 4) / 3, yellow);
    } else if (language_code_is(code, "JA")) {
        int cx = x + w / 2;
        int cy = y + h / 2;
        int r = h / 4;
        for (int yy = -r; yy <= r; ++yy) {
            for (int xx = -r; xx <= r; ++xx) {
                if (xx * xx + yy * yy <= r * r) {
                    blend_pixel(c, cx + xx, cy + yy, red, 255);
                }
            }
        }
    } else if (language_code_is(code, "ZH")) {
        fill_rect(c, x + 2, y + 2, w - 4, h - 4, red);
        fill_rect(c, x + 8, y + 8, 8, 8, yellow);
        fill_rect(c, x + 20, y + 7, 4, 4, yellow);
        fill_rect(c, x + 25, y + 13, 4, 4, yellow);
    } else if (language_code_is(code, "CS") || language_code_is(code, "RU")) {
        fill_rect(c, x + 2, y + 2, w - 4, (h - 4) / 3, white);
        fill_rect(c, x + 2, y + 2 + (h - 4) / 3, w - 4, (h - 4) / 3, language_code_is(code, "CS") ? red : blue);
        fill_rect(c, x + 2, y + 2 + 2 * ((h - 4) / 3), w - 4, (h - 4) / 3, language_code_is(code, "CS") ? blue : red);
    } else if (language_code_is(code, "DA") || language_code_is(code, "NO")) {
        fill_rect(c, x + 2, y + 2, w - 4, h - 4, red);
        fill_rect(c, x + w / 3, y + 2, w / 8, h - 4, white);
        fill_rect(c, x + 2, y + h / 2 - h / 12, w - 4, h / 6, white);
        if (language_code_is(code, "NO")) {
            fill_rect(c, x + w / 3 + w / 28, y + 2, w / 18, h - 4, blue);
            fill_rect(c, x + 2, y + h / 2 - h / 24, w - 4, h / 12, blue);
        }
    } else if (language_code_is(code, "ES")) {
        fill_rect(c, x + 2, y + 2, w - 4, h - 4, yellow);
        fill_rect(c, x + 2, y + 2, w - 4, h / 4, red);
        fill_rect(c, x + 2, y + h - h / 4 - 2, w - 4, h / 4, red);
    } else if (language_code_is(code, "FI")) {
        fill_rect(c, x + w / 3, y + 2, w / 7, h - 4, blue);
        fill_rect(c, x + 2, y + h / 2 - h / 10, w - 4, h / 5, blue);
    } else if (language_code_is(code, "HU")) {
        fill_rect(c, x + 2, y + 2, w - 4, (h - 4) / 3, red);
        fill_rect(c, x + 2, y + 2 + 2 * ((h - 4) / 3), w - 4, (h - 4) / 3, green);
    } else if (language_code_is(code, "IT")) {
        fill_rect(c, x + 2, y + 2, (w - 4) / 3, h - 4, green);
        fill_rect(c, x + 2 + 2 * ((w - 4) / 3), y + 2, (w - 4) / 3, h - 4, red);
    } else if (language_code_is(code, "KO")) {
        fill_rect(c, x + w / 2 - 8, y + h / 2 - 8, 16, 8, red);
        fill_rect(c, x + w / 2 - 8, y + h / 2, 16, 8, blue);
    } else if (language_code_is(code, "PL")) {
        fill_rect(c, x + 2, y + h / 2, w - 4, h / 2 - 2, red);
    } else if (language_code_is(code, "PT")) {
        fill_rect(c, x + 2, y + 2, w - 4, h - 4, red);
        fill_rect(c, x + 2, y + 2, w / 3, h - 4, green);
        fill_rect(c, x + w / 3 - 3, y + h / 2 - 4, 8, 8, yellow);
    } else if (language_code_is(code, "TR")) {
        fill_rect(c, x + 2, y + 2, w - 4, h - 4, red);
        fill_rect(c, x + w / 2 - 10, y + h / 2 - 7, 10, 14, white);
    } else if (language_code_is(code, "ID")) {
        fill_rect(c, x + 2, y + 2, w - 4, (h - 4) / 2, red);
    } else {
        fill_rect(c, x + 2, y + 2, w - 4, h - 4, blue);
        fill_rect(c, x + 2, y + 2, w - 4, h / 3, red);
        fill_rect(c, x + 2, y + h - h / 3 - 2, w - 4, h / 3, white);
    }
}

static void draw_language_button(M12_ModernCanvas* c, int x, int y, int w,
                                 const M12_StartupMenuState* state,
                                 int selected) {
    int li = state && !state->languageExplicit
        ? M12_StartupMenu_GetLanguageCount() - 1
        : (state ? state->settings.languageIndex : 0);
    const char* code = M12_StartupMenu_GetLanguageCode(li);
    const char* name = M12_StartupMenu_GetLanguageName(li);
    char value[96];
    if (!code) code = "EN";
    if (!name) name = "ENGLISH";
    snprintf(value, sizeof(value), "%s  %s", code, name);
    draw_setting_row(c, x, y, w, fs_l10n_get(FS_STR_LANGUAGE), value, selected);
    draw_language_flag(c, x + w - 270, y + 11, 42, 28, code);
    ModernTextStyle arrow = text_style_make(2, selected ? COLOR_ACCENT_HI() : COLOR_TEXT_DIM(), 1);
    draw_text(c, x + w - 38, y + 16, state && state->languagePopupOpen ? "^" : "v", &arrow);
}

static void draw_language_popup(M12_ModernCanvas* c, const M12_StartupMenuState* state,
                                int x, int y) {
    int count = M12_StartupMenu_GetLanguageCount();
    int cols = 2;
    int pad = 18;
    int itemW = (632 - 2 * pad - 14) / 2;
    int itemH = 42;
    int itemGap = 8;
    int rows = (count + cols - 1) / cols;
    int panelW = 632;
    int panelH = pad * 2 + rows * itemH + (rows - 1) * itemGap;
    draw_panel(c, x, y, panelW, panelH, rgb(12, 14, 32), COLOR_ACCENT(), 12);
    for (int i = 0; i < count; ++i) {
        int col = i % cols;
        int row = i / cols;
        int ix = x + pad + col * (itemW + 14);
        int iy = y + pad + row * (itemH + itemGap);
        int active = state && i == (state->languagePopupOpen
                                        ? state->languagePopupSelectedIndex
                                        : (!state->languageExplicit
                                            ? count - 1
                                            : state->settings.languageIndex));
        const char* code = M12_StartupMenu_GetLanguageCode(i);
        const char* name = M12_StartupMenu_GetLanguageName(i);
        char label[96];
        M12_RGB fill = active ? rgb(38, 48, 94) : rgb(18, 22, 48);
        M12_RGB edge = active ? COLOR_ACCENT_HI() : COLOR_PANEL_EDGE();
        if (!code) code = "EN";
        if (!name) name = "ENGLISH";
        snprintf(label, sizeof(label), "%s  %s", code, name);
        fill_rounded_rect(c, ix, iy, itemW, itemH, 8, fill);
        stroke_rounded_rect(c, ix, iy, itemW, itemH, 8, edge);
        draw_language_flag(c, ix + 10, iy + 8, 36, 24, code);
        ModernTextStyle t = text_style_make(1, active ? COLOR_ACCENT_HI() : COLOR_TEXT(), 0);
        draw_text(c, ix + 58, iy + 15, label, &t);
    }
}

/* -------------------------------------------------------------------------- */
/* Asset / version status helpers                                             */
/* -------------------------------------------------------------------------- */

static const M12_AssetVersionStatus* pick_status(const M12_StartupMenuState* state,
                                                 int gameSlot) {
    if (!state || gameSlot < 0 || gameSlot >= M12_ASSET_GAME_COUNT) {
        return NULL;
    }
    const M12_AssetVersionStatus* matched = NULL;
    for (int i = 0; i < M12_ASSET_MAX_VERSIONS_PER_GAME; ++i) {
        const M12_AssetVersionStatus* v = &state->assetStatus.versions[gameSlot][i];
        if (!v->versionId) continue;
        if (v->matched) {
            matched = v;
            break;
        }
        if (!matched) matched = v;
    }
    return matched;
}

static int slot_for_game_id(const char* id) {
    if (!id) return -1;
    if (strcmp(id, "dm1") == 0) return 0;
    if (strcmp(id, "csb") == 0) return 1;
    if (strcmp(id, "dm2") == 0) return 2;
    if (strcmp(id, "nexus") == 0) return 3;
    if (strcmp(id, "theron") == 0) return 4;
    return -1;
}

static int game_supported(const char* id) {
    if (!id) return 0;
    return (strcmp(id, "dm1") == 0 ||
            strcmp(id, "csb") == 0 ||
            strcmp(id, "dm2") == 0 ||
            strcmp(id, "nexus") == 0 ||
            strcmp(id, "theron") == 0);
}

static const char* game_description(const char* id) {
    if (!id) return "Source-faithful runtime profile.";
    if (strcmp(id, "dm1") == 0) {
        return "The original real-time dungeon crawl, rebuilt around verified PC 3.4 data.";
    }
    if (strcmp(id, "csb") == 0) {
        return "A denser return to the dungeon with CSB boot, profile and viewport gates.";
    }
    if (strcmp(id, "dm2") == 0) {
        return "Skullkeep expands the formula with outdoor spaces, shops and broader systems.";
    }
    if (strcmp(id, "nexus") == 0) {
        return "Saturn Dungeon Master Nexus support, built from DMDF/DGN format evidence.";
    }
    if (strcmp(id, "theron") == 0) {
        return "Theron's Quest support, tracking Track 02 data availability and runtime handoff.";
    }
    return "Source-faithful runtime profile.";
}

static M12_RGB muted_rgb(M12_RGB c) {
    int avg = ((int)c.r + (int)c.g + (int)c.b) / 3;
    return rgb(clamp_u8(avg * 7 / 10 + 34),
               clamp_u8(avg * 7 / 10 + 34),
               clamp_u8(avg * 7 / 10 + 40));
}

static void draw_readme_logo_image(M12_ModernCanvas* c, int x, int y, int w, int h) {
    if (!c || w <= 0 || h <= 0) return;
    int drawW = w;
    int drawH = drawW * M12_README_LOGO_HEIGHT / M12_README_LOGO_WIDTH;
    if (drawH > h) {
        drawH = h;
        drawW = drawH * M12_README_LOGO_WIDTH / M12_README_LOGO_HEIGHT;
    }
    int dstX = x + (w - drawW) / 2;
    int dstY = y + (h - drawH) / 2;
    for (int yy = 0; yy < drawH; ++yy) {
        int sy = yy * M12_README_LOGO_HEIGHT / drawH;
        int py = dstY + yy;
        if (py < 0 || py >= c->h) continue;
        for (int xx = 0; xx < drawW; ++xx) {
            int sx = xx * M12_README_LOGO_WIDTH / drawW;
            int px = dstX + xx;
            if (px < 0 || px >= c->w) continue;
            const unsigned char* p = g_m12ReadmeLogoRgb + ((sy * M12_README_LOGO_WIDTH + sx) * 3);
            put_pixel(c, px, py, rgb(p[0], p[1], p[2]));
        }
    }
}

static int rail_round_clip_contains(int px, int py, int x, int y, int w, int h, int radius) {
    int left = x + radius;
    int right = x + w - 1 - radius;
    int top = y + radius;
    int bottom = y + h - 1 - radius;
    int dx = 0;
    int dy = 0;
    if (px >= left && px <= right) return 1;
    if (py >= top && py <= bottom) return 1;
    dx = px < left ? left - px : px - right;
    dy = py < top ? top - py : py - bottom;
    return dx * dx + dy * dy <= radius * radius;
}

static void draw_firestaff_rail_image(M12_ModernCanvas* c, int x, int y, int w, int h) {
    if (!c || w <= 0 || h <= 0) return;
    for (int yy = 0; yy < h; ++yy) {
        int sy = yy * M12_FIRESTAFF_RAIL_HEIGHT / h;
        int py = y + yy;
        if (py < 0 || py >= c->h) continue;
        for (int xx = 0; xx < w; ++xx) {
            int sx = xx * M12_FIRESTAFF_RAIL_WIDTH / w;
            int px = x + xx;
            const unsigned char* p;
            if (px < 0 || px >= c->w) continue;
            if (!rail_round_clip_contains(px, py, x, y, w, h, 20)) continue;
            p = g_m12FirestaffRailRgb + ((sy * M12_FIRESTAFF_RAIL_WIDTH + sx) * 3);
            put_pixel(c, px, py, rgb(p[0], p[1], p[2]));
        }
    }
}

static void draw_tall_firestaff_rail(M12_ModernCanvas* c, const M12_StartupMenuState* state,
                                     int x, int y, int w, int h) {
    unsigned int tick = state ? state->frameTick : 0U;
    int cx = x + w / 2;
    int titleY = y + 34;

    draw_panel(c, x, y, w, h, rgb(8, 7, 14), rgb(154, 86, 34), 22);
    draw_firestaff_rail_image(c, x + 3, y + 3, w - 6, h - 6);

    /* The base rail is generated bitmap art; this layer keeps the menu mark
     * subtly animated without making the naturalistic staff look synthetic. */
    for (int yy = y + 24; yy < y + h - 24; ++yy) {
        int rel = yy - y;
        int heatW = w - 134 - (rel % 7);
        int wave = (int)((tick * 3U + (unsigned int)rel * 5U) % 80U);
        if (wave > 40) wave = 80 - wave;
        for (int xx = cx - heatW / 2; xx < cx + heatW / 2; ++xx) {
            int dx = xx - cx;
            int dist = dx < 0 ? -dx : dx;
            int alpha = 20 - (dist * 28) / (heatW / 2 + 1);
            alpha += wave / 9;
            if (alpha <= 0) continue;
            blend_pixel(c, xx, yy,
                        rel < h / 2 ? rgb(170, 64, 20) : rgb(64, 30, 22),
                        alpha);
        }
    }

    for (int i = 0; i < 46; ++i) {
        int px = x + 38 + (int)((i * 71U + tick * (2U + (unsigned int)(i % 4))) % (unsigned int)(w - 76));
        int py = y + 176 + (int)((i * 139U + tick * (5U + (unsigned int)(i % 3))) % (unsigned int)(h - 292));
        int a = 34 + (i * 13) % 74;
        blend_pixel(c, px, py, rgb(255, 148, 50), a);
        blend_pixel(c, px + 1, py, rgb(255, 210, 108), a / 2);
    }

    /* FIRESTAFF is part of the animated mark, not a separate lower label. */
    {
        int scale = 5;
        const char* label = "FIRESTAFF";
        ModernTextStyle probe = text_style_make(scale, COLOR_ACCENT_HI(), 0);
        int tw = text_width_px(label, &probe);
        draw_text_gradient(c, cx - tw / 2, titleY, label, scale,
                           rgb(255, 238, 166), rgb(214, 96, 30), COLOR_SHADOW());
    }

    ModernTextStyle link = text_style_make(2, COLOR_TEXT_DIM(), 1);
    draw_text_centered(c, cx, y + h - 58, "GITHUB.COM/YEAGER/FIRESTAFF", &link);
    stroke_rounded_rect(c, x, y, w, h, 22, rgb(154, 86, 34));
}

static void draw_generated_card_art(M12_ModernCanvas* c,
                                    const M12_GeneratedCardArt* art,
                                    int x, int y, int w, int h,
                                    int disabled) {
    if (!c || !art || !art->rgb || art->width <= 0 || art->height <= 0 || w <= 0 || h <= 0) {
        return;
    }

    int drawW = w;
    int drawH = drawW * art->height / art->width;
    if (drawH > h) {
        drawH = h;
        drawW = drawH * art->width / art->height;
    }
    int dstX = x + (w - drawW) / 2;
    int dstY = y + (h - drawH) / 2;

    for (int yy = 0; yy < drawH; ++yy) {
        int sy = yy * art->height / drawH;
        int py = dstY + yy;
        if (py < 0 || py >= c->h) continue;
        for (int xx = 0; xx < drawW; ++xx) {
            int sx = xx * art->width / drawW;
            int px = dstX + xx;
            if (px < 0 || px >= c->w) continue;
            const unsigned char* p = art->rgb + ((sy * art->width + sx) * 3);
            M12_RGB col = rgb(p[0], p[1], p[2]);
            if (disabled) col = muted_rgb(col);
            put_pixel(c, px, py, col);
        }
    }
}

/* Platform-card hardware atlas ------------------------------------------------
 *
 * The atlas is a compact P6 PPM generated from the project's product-art
 * source.  PPM keeps this renderer independent from SDL_image, a PNG decoder,
 * or any other runtime dependency.  Its cells are deliberately source-owned
 * UI decoration: game media is never copied, decoded, or modified here. */
enum {
    M12_PLATFORM_ATLAS_WIDTH = 384,
    M12_PLATFORM_ATLAS_HEIGHT = 256,
    M12_PLATFORM_ATLAS_CELL_WIDTH = 128,
    M12_PLATFORM_ATLAS_CELL_HEIGHT = 128
};

static unsigned char* g_m12_platform_atlas_rgb;
static int g_m12_platform_atlas_tried;

static int m12_load_platform_atlas_file(const char* path) {
    FILE* file;
    char magic[3] = {0, 0, 0};
    int width = 0, height = 0, max_value = 0;
    unsigned char* bytes;
    size_t byte_count;
    if (!path || !*path || g_m12_platform_atlas_rgb) return g_m12_platform_atlas_rgb != NULL;
    file = fopen(path, "rb");
    if (!file) return 0;
    if (fscanf(file, "%2s %d %d %d", magic, &width, &height, &max_value) != 4 ||
        strcmp(magic, "P6") != 0 || width != M12_PLATFORM_ATLAS_WIDTH ||
        height != M12_PLATFORM_ATLAS_HEIGHT || max_value != 255 || fgetc(file) == EOF) {
        fclose(file);
        return 0;
    }
    byte_count = (size_t)width * (size_t)height * 3U;
    bytes = (unsigned char*)malloc(byte_count);
    if (!bytes || fread(bytes, 1, byte_count, file) != byte_count) {
        free(bytes);
        fclose(file);
        return 0;
    }
    fclose(file);
    g_m12_platform_atlas_rgb = bytes;
    return 1;
}

static const unsigned char* m12_platform_atlas(void) {
    if (!g_m12_platform_atlas_tried) {
        g_m12_platform_atlas_tried = 1;
        (void)m12_load_platform_atlas_file("assets/cards/platforms/platforms.ppm");
        (void)m12_load_platform_atlas_file("firestaff-platform-cards.ppm");
        (void)m12_load_platform_atlas_file("../Resources/firestaff-platform-cards.ppm");
        (void)m12_load_platform_atlas_file("/usr/share/firestaff/firestaff-platform-cards.ppm");
#ifdef FIRESTAFF_SOURCE_DIR
        (void)m12_load_platform_atlas_file(
            FIRESTAFF_SOURCE_DIR "/assets/cards/platforms/platforms.ppm");
#endif
    }
    return g_m12_platform_atlas_rgb;
}

static int m12_platform_atlas_cell(int architecture) {
    switch (architecture) {
        case M12_ARCH_FM_TOWNS: return 0;
        case M12_ARCH_PC:       return 1;
        case M12_ARCH_ATARI_ST: return 2;
        case M12_ARCH_AMIGA:    return 3;
        case M12_ARCH_SATURN:   return 4;
        case M12_ARCH_PCE:      return 5;
        default:                return -1;
    }
}

static void draw_platform_card_art(M12_ModernCanvas* c, int architecture,
                                   int x, int y, int w, int h, int disabled) {
    const unsigned char* atlas = m12_platform_atlas();
    int cell = m12_platform_atlas_cell(architecture);
    int draw_w, draw_h, dst_x, dst_y;
    if (!c || !atlas || cell < 0 || w <= 0 || h <= 0) return;
    draw_w = w;
    draw_h = draw_w * M12_PLATFORM_ATLAS_CELL_HEIGHT / M12_PLATFORM_ATLAS_CELL_WIDTH;
    if (draw_h > h) {
        draw_h = h;
        draw_w = draw_h * M12_PLATFORM_ATLAS_CELL_WIDTH / M12_PLATFORM_ATLAS_CELL_HEIGHT;
    }
    dst_x = x + (w - draw_w) / 2;
    dst_y = y + (h - draw_h) / 2;
    for (int yy = 0; yy < draw_h; ++yy) {
        int sy = (cell / 3) * M12_PLATFORM_ATLAS_CELL_HEIGHT +
                 yy * M12_PLATFORM_ATLAS_CELL_HEIGHT / draw_h;
        for (int xx = 0; xx < draw_w; ++xx) {
            int sx = (cell % 3) * M12_PLATFORM_ATLAS_CELL_WIDTH +
                     xx * M12_PLATFORM_ATLAS_CELL_WIDTH / draw_w;
            const unsigned char* pixel = atlas +
                (((size_t)sy * M12_PLATFORM_ATLAS_WIDTH + (size_t)sx) * 3U);
            M12_RGB color = rgb(pixel[0], pixel[1], pixel[2]);
            /* The atlas is photographed against near-black.  Let the menu
             * card's own gradient show through that backing instead. */
            if (color.r < 22 && color.g < 22 && color.b < 22) continue;
            if (disabled) color = muted_rgb(color);
            put_pixel(c, dst_x + xx, dst_y + yy, color);
        }
    }
}

static const M12_GeneratedCardArt* generated_card_art_for_game(const char* gameId) {
    /* The compiled Nexus card was procedural placeholder art.  Authentic
     * TITLE.CG is an atlas, not a proven M12 framebuffer, so keep this
     * launcher route source-locked until Saturn VDP2 placement is captured. */
    if (gameId && strcmp(gameId, "nexus") == 0) {
        return NULL;
    }
    return M12_GeneratedCardArt_Find(gameId);
}

static void draw_box_art_panel(M12_ModernCanvas* c,
                               const M12_StartupMenuState* state,
                               const char* gameId,
                               int slotIdx,
                               int x, int y, int w, int h,
                               int disabled) {
    M12_RGB top = rgb(80, 42, 24);
    M12_RGB bot = rgb(18, 16, 24);
    M12_RGB accent = COLOR_ACCENT();
    M12_RGB ink = rgb(10, 9, 12);
    if (slotIdx == 1) {
        top = rgb(84, 28, 30);
        bot = rgb(20, 10, 16);
        accent = rgb(230, 88, 78);
    } else if (slotIdx == 2) {
        top = rgb(24, 58, 86);
        bot = rgb(8, 18, 32);
        accent = rgb(118, 190, 230);
    } else if (slotIdx == 3) {
        top = rgb(42, 26, 86);
        bot = rgb(8, 10, 30);
        accent = rgb(188, 120, 255);
    }
    if (disabled) {
        top = muted_rgb(top);
        bot = muted_rgb(bot);
        accent = muted_rgb(accent);
        ink = rgb(42, 42, 48);
    }

    fill_rounded_rect(c, x, y, w, h, 10, rgb(8, 8, 14));
    fill_vgradient(c, x + 4, y + 4, w - 8, h - 8, top, bot);
    stroke_rounded_rect(c, x, y, w, h, 10, disabled ? rgb(118, 118, 126) : accent);
    fill_rect(c, x + 12, y + 12, w - 24, 3, disabled ? rgb(116, 116, 116) : COLOR_ACCENT_HI());

    const M12_GeneratedCardArt* generated = generated_card_art_for_game(gameId);
    if (generated) {
        draw_generated_card_art(c, generated, x + 8, y + 12, w - 16, h - 20, disabled);
    } else if (slotIdx == 0) {
        /* Dungeon arch + Firestaff silhouette. */
        fill_rect(c, x + w/2 - 34, y + 42, 68, h - 72, ink);
        fill_rect(c, x + w/2 - 24, y + 32, 48, 18, ink);
        for (int i = 0; i < 24; ++i) {
            fill_rect(c, x + w/2 - 24 + i, y + 32 - i/3, 48 - 2*i, 2, ink);
        }
        fill_rect(c, x + w/2 - 3, y + 30, 6, 82, accent);
        fill_rect(c, x + w/2 - 20, y + 70, 40, 7, accent);
        fill_rect(c, x + w/2 - 10, y + 22, 20, 12, COLOR_ACCENT_HI());
    } else if (slotIdx == 1) {
        /* Chaos eye. */
        fill_rect(c, x + 24, y + 46, w - 48, 56, rgb(210, 188, 150));
        fill_rect(c, x + 34, y + 56, w - 68, 36, accent);
        fill_rect(c, x + w/2 - 16, y + 60, 32, 28, ink);
        fill_rect(c, x + 20, y + 68, w - 40, 10, top);
    } else if (slotIdx == 2) {
        /* Skullkeep towers. */
        fill_rect(c, x + 24, y + 50, w - 48, h - 78, rgb(88, 92, 104));
        fill_rect(c, x + 34, y + 34, 28, h - 62, rgb(104, 110, 124));
        fill_rect(c, x + w - 62, y + 34, 28, h - 62, rgb(104, 110, 124));
        fill_rect(c, x + w/2 - 16, y + h - 54, 32, 42, ink);
        fill_rect(c, x + w - 44, y + 22, 18, 18, accent);
    } else if (slotIdx == 4) {
        /* Theron's Quest: handheld-era dungeon gate and moonlit tower. */
        for (int gy = y + 12; gy < y + h - 16; gy++) {
            int t = (gy - y) * 255 / h;
            fill_rect(c, x + 8, gy, w - 16, 1, rgb(14 + t / 18, 20 + t / 16, 24 + t / 10));
        }
        fill_rect(c, x + 26, y + h - 76, w - 52, 42, rgb(18, 28, 24));
        fill_rect(c, x + w / 2 - 42, y + 54, 84, h - 118, rgb(54, 58, 64));
        stroke_rounded_rect(c, x + w / 2 - 44, y + 52, 88, h - 114, 8, accent);
        fill_rect(c, x + w / 2 - 18, y + h - 80, 36, 46, ink);
        for (int a = 0; a < 42; ++a) {
            int yy = y + 34 + a;
            int ww = 74 - a;
            blend_pixel(c, x + 44 - ww / 2, yy, COLOR_ACCENT_HI(), 110 - a * 2);
            hline(c, x + 44 - ww / 2, yy, ww, rgb(210, 214, 190));
        }
        fill_rect(c, x + 42, y + h - 118, w - 84, 5, accent);
        for (int step = 0; step < 5; ++step) {
            fill_rect(c, x + w / 2 - 54 + step * 12, y + h - 108 + step * 10,
                      108 - step * 24, 5, rgb(76, 60, 42));
        }
    } else if (slotIdx == 3) {
        /* Nexus has no authenticated launcher-card framebuffer. TITLE.CG is
         * a Saturn character-generator atlas, not M12 card art; leave the
         * panel on its source-lock background until VDP2 placement capture. */
    } else {
        /* Unknown card slots remain a neutral panel, never an invented game
         * image. */
        for (int gy = y + 12; gy < y + h - 16; gy++) {
            int t = (gy - y) * 255 / h;
            M12_RGB bg = rgb(8 + t/20, 4 + t/30, 24 + t/8);
            if (disabled) bg = muted_rgb(bg);
            fill_rect(c, x + 8, gy, w - 16, 1, bg);
        }
        /* Saturn ring ellipse */
        for (int a = -40; a <= 40; a++) {
            int rx = x + w/2 + a;
            int ry1 = y + 36 + (a*a)/400;
            int ry2 = y + 40 + (a*a)/400;
            if (rx >= x+4 && rx < x+w-4) {
                blend_pixel(c, rx, ry1, accent, 180);
                blend_pixel(c, rx, ry2, accent, 120);
            }
        }
        /* Central monolith/obelisk */
        fill_rect(c, x + w/2 - 20, y + 44, 40, h - 84, rgb(18, 14, 32));
        stroke_rounded_rect(c, x + w/2 - 22, y + 42, 44, h - 80, 4, accent);
        /* Descending stairway lines inside monolith */
        for (int s = 0; s < 6; s++) {
            int sy = y + 56 + s * 14;
            int sw = 28 - s * 3;
            int sx = x + w/2 - sw/2;
            M12_RGB stair_c = rgb(60 - s*8, 50 - s*6, 80 - s*8);
            if (disabled) stair_c = muted_rgb(stair_c);
            fill_rect(c, sx, sy, sw, 4, stair_c);
        }
        /* Glowing runes on sides */
        for (int r = 0; r < 4; r++) {
            int ry = y + 50 + r * 22;
            blend_pixel(c, x + w/2 - 28, ry, COLOR_ACCENT_HI(), 200);
            blend_pixel(c, x + w/2 + 27, ry, COLOR_ACCENT_HI(), 200);
            blend_pixel(c, x + w/2 - 29, ry+1, accent, 140);
            blend_pixel(c, x + w/2 + 28, ry+1, accent, 140);
        }
        /* Kanji-style mark at top */
        fill_rect(c, x + w/2 - 6, y + 24, 12, 3, COLOR_ACCENT_HI());
        fill_rect(c, x + w/2 - 2, y + 20, 4, 10, COLOR_ACCENT_HI());
        /* Floor perspective lines */
        for (int fl = -3; fl <= 3; fl++) {
            int fx = x + w/2 + fl * 12;
            fill_rect(c, fx, y + h - 36, 2, 14, rgb(40, 34, 60));
        }
    }

    if (!generated) {
        ModernTextStyle lbl = text_style_make(2, disabled ? rgb(176,176,180) : COLOR_TEXT(), 1);
        const char* text = slotIdx == 0 ? "BOX ART" :
                           (slotIdx == 1 ? "CSB BOX ART" :
                            (slotIdx == 2 ? "DM2 BOX ART" :
                             (slotIdx == 3 ? "CAPTURE LOCKED" : "SOURCE ART")));
        draw_text_centered(c, x + w / 2, y + h - 28,
                           modern_tr(state, text), &lbl);
    }

    if (disabled) {
        for (int yy = y + 5; yy < y + h - 5; yy += 8) {
            for (int xx = x + 5; xx < x + w - 5; xx += 8) {
                blend_pixel(c, xx, yy, rgb(170, 170, 176), 120);
            }
        }
        fill_rounded_rect(c, x + 18, y + h / 2 - 18, w - 36, 36, 8, rgb(42, 42, 48));
        stroke_rounded_rect(c, x + 18, y + h / 2 - 18, w - 36, 36, 8, rgb(180, 180, 188));
        ModernTextStyle soon = text_style_make(2, rgb(220, 220, 224), 1);
        draw_text_centered(c, x + w / 2, y + h / 2 - 6,
                           modern_tr(state, "COMING SOON"), &soon);
    }
}

/* -------------------------------------------------------------------------- */
/* Card drawing                                                               */
/* -------------------------------------------------------------------------- */

/* Brightest VGA palette (DM/CSB PC 3.4). Duplicated here so the
 * modern renderer stays link-independent from the VGA palette table
 * used by the in-game renderer. Values match
 * G9010_auc_VgaPaletteBrightest_Compat at brightness level 0. */
static const unsigned char g_vgaBrightest[16][3] = {
    {0x00, 0x00, 0x00}, {0x4C, 0x4C, 0x4C}, {0x00, 0x80, 0x00}, {0x00, 0xCC, 0xCC},
    {0xCC, 0x33, 0x33}, {0x80, 0x00, 0x80}, {0xB0, 0x70, 0x30}, {0xCC, 0xCC, 0xCC},
    {0x70, 0x70, 0x70}, {0x33, 0x88, 0xFF}, {0x33, 0xFF, 0x66}, {0x66, 0xFF, 0xFF},
    {0xFF, 0x66, 0x66}, {0xFF, 0x66, 0xFF}, {0xFF, 0xFF, 0x66}, {0xFF, 0xFF, 0xFF}
};

/* Draw the selected creature thumbnail as a faded silhouette onto the
 * modern canvas so the background feels alive with art from the game
 * without stealing attention from the UI. Pixel value 0 is treated as
 * fully transparent; every other palette index is blended with the
 * caller-supplied tint at the supplied alpha. */
static void draw_creature_silhouette(M12_ModernCanvas* c,
                                     const M12_CreatureArtState* art,
                                     int dstX, int dstY,
                                     int dstW, int dstH,
                                     M12_RGB tint,
                                     int alphaMax) {
    if (!c || !art || !M12_CreatureArt_HasSelection(art)) return;
    if (dstW <= 0 || dstH <= 0) return;
    const M12_CreatureThumb* thumb = &art->creatures[art->selectedIndex];
    for (int y = 0; y < dstH; ++y) {
        int srcY = y * M12_CREATURE_THUMB_HEIGHT / dstH;
        int py = dstY + y;
        if (py < 0 || py >= c->h) continue;
        for (int x = 0; x < dstW; ++x) {
            int srcX = x * M12_CREATURE_THUMB_WIDTH / dstW;
            int px = dstX + x;
            if (px < 0 || px >= c->w) continue;
            unsigned char pi = thumb->pixels[srcY * M12_CREATURE_THUMB_WIDTH + srcX];
            if (pi == 0) continue;
            if (pi > 15) pi = (unsigned char)(pi & 0x0F);
            /* Combine original palette colour with the tint so it reads
             * as "atmospheric art" instead of a crisp sprite. */
            const unsigned char* base = g_vgaBrightest[pi];
            M12_RGB mixed = rgb(
                clamp_u8(((int)base[0] + tint.r) / 2),
                clamp_u8(((int)base[1] + tint.g) / 2),
                clamp_u8(((int)base[2] + tint.b) / 2));
            blend_pixel(c, px, py, mixed, alphaMax);
        }
    }
}

/* Pulse animation driven by state->frameTick. Returns a 0..255 modulation
 * factor that oscillates gently; used for selection glow breathing. */
static int pulse_modulation(unsigned int frameTick) {
    /* Triangle wave over a ~60-frame period. 0 at base, peaks at +80. */
    unsigned int phase = frameTick % 60U;
    int amp = (int)phase;
    if (amp > 30) amp = 60 - amp;
    return amp;
}

static void draw_card(M12_ModernCanvas* c,
                      const M12_StartupMenuState* state,
                      int slot,
                      int x, int y, int w, int h,
                      int selected) {
    const M12_MenuEntry* entry = &state->entries[slot];
    int isSettings = entry->kind == M12_MENU_ENTRY_SETTINGS;
    int isMuseum = entry->kind == M12_MENU_ENTRY_MUSEUM;

    /* Selected cards glow (pulse-modulated for a living feel). */
    int pulseBoost = selected ? pulse_modulation(state->frameTick) : 0;
    if (selected) {
        for (int i = 1; i <= 10; ++i) {
            int alpha = 110 - i * 9 + pulseBoost;
            if (alpha > 255) alpha = 255;
            M12_RGB glow = isSettings ? rgb(160, 180, 240) : (isMuseum ? rgb(230, 190, 110) : COLOR_ACCENT());
            for (int xx = x - i; xx < x + w + i; ++xx) {
                blend_pixel(c, xx, y - i, glow, alpha);
                blend_pixel(c, xx, y + h + i - 1, glow, alpha);
            }
            for (int yy = y - i; yy < y + h + i; ++yy) {
                blend_pixel(c, x - i, yy, glow, alpha);
                blend_pixel(c, x + w + i - 1, yy, glow, alpha);
            }
        }
    }

    M12_RGB fill = COLOR_PANEL_FILL();
    M12_RGB edge = selected ? (isSettings ? rgb(160, 180, 240) : (isMuseum ? rgb(230, 190, 110) : COLOR_ACCENT()))
                            : COLOR_PANEL_EDGE();
    /* Inner gradient */
    fill_vgradient(c, x, y, w, h,
                   rgb(fill.r + 6, fill.g + 6, fill.b + 16),
                   rgb(fill.r / 2, fill.g / 2, fill.b / 2 + 10));
    stroke_rounded_rect(c, x, y, w, h, 12, edge);

    /* Header band */
    M12_RGB bandTop = isSettings ? rgb(40, 50, 110) : (isMuseum ? rgb(78, 58, 28) : rgb(70, 40, 24));
    M12_RGB bandBot = isSettings ? rgb(24, 32, 78)  : (isMuseum ? rgb(44, 32, 18) : rgb(42, 26, 16));
    fill_vgradient(c, x + 2, y + 2, w - 4, 46, bandTop, bandBot);

    ModernTextStyle title = text_style_make(3, COLOR_TEXT(), 2);
    title.tracking = 1;
    const char* cardTitle = modern_tr(state,
                                      isSettings ? "FIRESTAFF" : entry->title);
    /* Fit even translated titles into the header at narrow window sizes. */
    while (title.scale > 1 && text_width_px(cardTitle, &title) > w - 32) {
        --title.scale;
    }
    if (entry->kind == M12_MENU_ENTRY_GAME && !game_supported(entry->gameId)) {
        title.color = rgb(174, 174, 182);
    }
    draw_text_centered_fit(c, x + w / 2, y + 12, cardTitle, &title, w - 32);

    if (isSettings) {
        const int settingsTextX = x + 16;
        const int settingsTextW = w - 104;
        const int settingsTextCenter = settingsTextX + settingsTextW / 2;
        draw_readme_logo_image(c, x + w - 80, y + 64, 64, 64);
        ModernTextStyle p = text_style_make(2, COLOR_TEXT_DIM(), 1);
        draw_text_centered_fit(c, settingsTextCenter, y + 66,
                               fs_l10n_get(FS_STR_SETTINGS), &p,
                               settingsTextW);
        draw_text_centered_fit(c, settingsTextCenter, y + 96,
                               modern_tr(state, "DISPLAY  CONTROLS  AUDIO"),
                               &p, settingsTextW);
        draw_text_centered_fit(c, settingsTextCenter, y + 126,
                               fs_l10n_get(FS_STR_LANGUAGE), &p,
                               settingsTextW);
        draw_text_centered_fit(c, settingsTextCenter, y + 170,
                               modern_tr(state, "THANKS TO CHRISTOPHE FONTANEL"),
                               &p, settingsTextW);
        draw_text_centered_fit(c, settingsTextCenter, y + 200,
                               modern_tr(state, "AND THE PRESERVATION PROJECTS"),
                               &p, settingsTextW);
        draw_text_centered_fit(c, settingsTextCenter, y + 230,
                               modern_tr(state, "DANIEL NYLANDER"), &p,
                               settingsTextW);

        static const char* grf[]   = {"V1", "V2.0", "V2.1", "V2.2"};
        ModernTextStyle v = text_style_make(2, COLOR_ACCENT(), 1);
        const char* lang = language_short(state);
        int gi = state->settings.graphicsIndex;
        if (gi < 0) gi = 0;
        if (gi > 3) gi = 3;
        draw_language_flag(c, x + 16, y + h - 94, 38, 26, lang);
        draw_text(c, x + 64, y + h - 90,  lang, &v);
        draw_text(c, x + 86, y + h - 92, grf[gi], &v);

        ModernTextStyle hint = text_style_make(1, COLOR_TEXT_FAINT(), 0);
        draw_text_centered_fit(c, x + w / 2, y + h - 32,
                               modern_tr(state, "OPEN FIRESTAFF SETTINGS AND CREDITS"),
                               &hint, w - 32);
        return;
    }

    if (isMuseum) {
        ModernTextStyle p = text_style_make(2, COLOR_TEXT_DIM(), 1);
        ModernTextStyle v = text_style_make(2, COLOR_ACCENT(), 1);
        draw_text_centered_fit(c, x + w / 2, y + 72,
                               modern_tr(state, "DUNGEON MASTER"), &p, w - 32);
        draw_text_centered_fit(c, x + w / 2, y + 108,
                               modern_tr(state, "CHAOS STRIKES BACK"), &p, w - 32);
        draw_text_centered_fit(c, x + w / 2, y + 144,
                               modern_tr(state, "DUNGEON MASTER II"), &p, w - 32);
        draw_text_centered_fit(c, x + w / 2, y + 180,
                               modern_tr(state, "CREDITS AND ARCHIVE"), &p, w - 32);
        draw_text_centered_fit(c, x + w / 2, y + 222,
                               modern_tr(state, "5 SECTIONS"), &v, w - 32);
        ModernTextStyle hint = text_style_make(1, COLOR_TEXT_FAINT(), 0);
        draw_text_centered_fit(c, x + w / 2, y + h - 32,
                               modern_tr(state, "PRESS ENTER TO OPEN THE LORE MUSEUM"),
                               &hint, w - 32);
        return;
    }

    if (entry->kind == M12_MENU_ENTRY_CSB_HINT_ORACLE ||
        entry->kind == M12_MENU_ENTRY_CSB_FMTOWNS_UTILITY) {
        ModernTextStyle p = text_style_make(2, COLOR_TEXT_DIM(), 1);
        ModernTextStyle hint = text_style_make(1, COLOR_TEXT_FAINT(), 0);
        const int isHint = entry->kind == M12_MENU_ENTRY_CSB_HINT_ORACLE;
        draw_text_centered_fit(c, x + w / 2, y + 74,
                  modern_tr(state, isHint ? "Browse the CSB hint oracle" :
                                           "Open the FM Towns utility disk"),
                  &p, w - 32);
        draw_text_centered_fit(c, x + w / 2, y + 108,
                  modern_tr(state, isHint ? "Search hints and puzzle clues" :
                                           "Manage CSB utility disk data"),
                  &p, w - 32);
        draw_text_centered_fit(c, x + w / 2, y + h - 32,
                               modern_tr(state, isHint ? "CSB REFERENCE" : "CSB FM TOWNS"),
                               &hint, w - 32);
        return;
    }

    /* Game card: status line under title, then version list. */
    int slotIdx = slot_for_game_id(entry->gameId);
    const M12_AssetVersionStatus* status = pick_status(state, slotIdx);
    M12_StartupBootReadiness boot = {0};
    M12_StartupLaunchGate gate = {0};
    int hasGate = M12_StartupMenu_GetLaunchGate(state, slot, &gate);

    M12_RGB statusColor;
    const char* statusLabel;
    if (hasGate && gate.handled) {
        boot = gate.boot;
    } else {
        (void)M12_StartupMenu_GetBootReadiness(state, slot, &boot);
    }
    if (hasGate && gate.handled && gate.canLaunch) {
        statusColor = COLOR_OK();
        statusLabel = gate.blockedLabel ? gate.blockedLabel : boot.statusLabel;
    } else if (hasGate && gate.handled && !gate.canLaunch) {
        statusColor = gate.rendererReady && gate.presentationReady && gate.versionReady
                          ? COLOR_BAD()
                          : COLOR_WARN();
        statusLabel = gate.blockedLabel ? gate.blockedLabel : boot.statusLabel;
    } else if (!game_supported(entry->gameId)) {
        statusColor = rgb(168, 168, 176);
        statusLabel = slotIdx == 3 ? "PLANNED" : "UNSUPPORTED";
    } else if (entry->available && status && status->matched) {
        statusColor = COLOR_OK();
        statusLabel = M12_StartupMenu_GetEntryLaunchStatusLabel(state, slot);
    } else if (status) {
        statusColor = COLOR_BAD();
        statusLabel = "DATA MISSING";
    } else {
        statusColor = COLOR_WARN();
        statusLabel = "NOT SCANNED";
    }

    /* Status pill */
    {
        int pillX = x + 16;
        int pillY = y + 56;
        int pillW = 180;
        int pillH = 22;
        fill_rounded_rect(c, pillX, pillY, pillW, pillH, 6, scale_rgb(statusColor, 90, 255));
        stroke_rounded_rect(c, pillX, pillY, pillW, pillH, 6, statusColor);
        ModernTextStyle s = text_style_make(1, statusColor, 0);
        draw_text_centered_fit(c, pillX + pillW / 2, pillY + 8,
                               statusLabel, &s, pillW - 12);
        if (boot.handled && boot.startupStepCount > 0) {
            char progress[96];
            const char* next = (hasGate && gate.handled)
                                   ? (gate.canLaunch ? gate.boot.activeProofLabel
                                                     : gate.blockedDetail)
                                   : (boot.activeProofLabel ? boot.activeProofLabel
                                                            : boot.nextStepLabel);
            ModernTextStyle p = text_style_make(1, COLOR_TEXT_FAINT(), 0);
            snprintf(progress,
                     sizeof(progress),
                     "%d/%d %s",
                     boot.startupStepReadyCount,
                     boot.startupStepCount,
                     next ? next : "BOOT");
            draw_text_centered_fit(c, pillX + pillW + 14 + (w - pillW - 42) / 2,
                                   pillY + 8, progress, &p, w - pillW - 42);
        }
    }

    /* Cover-first main cards: show the art large here. Version,
     * resolution, renderer, checksum and launch controls live in the
     * per-game detail menu after selection. */
    {
        int artX = x + 22;
        int artY = y + 84;
        int artW = w - 44;
        int artH = h - 150;
        if (artH < 180) artH = 180;
        draw_box_art_panel(c, state, entry->gameId, slotIdx, artX, artY,
                           artW, artH, !game_supported(entry->gameId));
    }

    (void)selected;
}

/* -------------------------------------------------------------------------- */
/* View drawing                                                               */
/* -------------------------------------------------------------------------- */

/* Top-left back button, visible on every non-main view. Coords must
 * match M12_HIT_BACK_* in menu_hit_m12.c. */
static void draw_back_button(M12_ModernCanvas* c,
                             const M12_StartupMenuState* state,
                             int highlight) {
    int x = 24;
    int y = 120;
    int w = 110;
    int h = 44;
    M12_RGB fill = highlight ? rgb(44, 38, 74) : rgb(22, 22, 46);
    M12_RGB edge = highlight ? COLOR_ACCENT_HI() : COLOR_PANEL_EDGE();
    fill_rounded_rect(c, x, y, w, h, 10, fill);
    stroke_rounded_rect(c, x, y, w, h, 10, edge);
    ModernTextStyle t = text_style_make(2, COLOR_TEXT(), 1);
    draw_text_centered_fit(c, x + w / 2, y + 14,
                           modern_tr(state, "< BACK"), &t, w - 16);
}

/* Launch button is now drawn inline by draw_game_options_view() for
 * correct positioning relative to the dynamic panel height. */

static void draw_footer(M12_ModernCanvas* c, const char* left, const char* right) {
    int h = 48;
    int y = c->h - h - 12;
    char version[32];
    fill_rounded_rect(c, 24, y, c->w - 48, h, 10, rgb(14, 14, 28));
    stroke_rounded_rect(c, 24, y, c->w - 48, h, 10, COLOR_PANEL_EDGE());
    ModernTextStyle t = text_style_make(2, COLOR_TEXT_DIM(), 1);
    snprintf(version, sizeof(version), "v%s", M12_Changelog_VersionString());
    draw_text(c, 48, y + 14, version, &t);
    if (left) draw_text_centered(c, c->w / 2, y + 14, left, &t);
    if (right) {
        int rw = text_width_px(right, &t);
        draw_text(c, c->w - 48 - rw, y + 14, right, &t);
    }
}

static void draw_data_dir(M12_ModernCanvas* c, const M12_StartupMenuState* state) {
    const char* dir = M12_StartupMenu_GetVisibleDataDir(state);
    if (!dir || dir[0] == '\0') dir = "UNSET";
    /* Elide extremely long paths to keep the footer label legible at
     * scale 2. Budget: ~72 glyphs for the full line, minus 10 for the
     * "DATA DIR  " prefix, gives ~62 usable characters. */
    char dirBuf[96];
    size_t dirLen = strlen(dir);
    if (dirLen > 62) {
        size_t head = 28;
        size_t tail = 62 - head - 3;
        memcpy(dirBuf, dir, head);
        dirBuf[head + 0] = '.';
        dirBuf[head + 1] = '.';
        dirBuf[head + 2] = '.';
        memcpy(dirBuf + head + 3, dir + dirLen - tail, tail);
        dirBuf[head + 3 + tail] = '\0';
    } else {
        snprintf(dirBuf, sizeof(dirBuf), "%s", dir);
    }
    char buf[128];
    snprintf(buf, sizeof(buf), "DATA DIR  %s", dirBuf);
    /* Uppercase for the retro-meets-modern look. */
    for (int i = 0; buf[i]; ++i) {
        if (buf[i] >= 'a' && buf[i] <= 'z') buf[i] = (char)(buf[i] - 'a' + 'A');
    }
    ModernTextStyle t = text_style_make(2, COLOR_TEXT_DIM(), 1);
    draw_text(c, 48, c->h - 86, buf, &t);
}

/* Scanning must not replace the front-door artwork: discovery happens while
 * the launcher is already useful.  Keep this compact status card above the
 * persistent data-directory and footer surfaces, centred at the bottom of
 * every menu view.  The only user-facing label is routed through the M12
 * locale catalogue, rather than leaking the scanner's internal task ids. */
static void draw_data_scan_overlay(M12_ModernCanvas* c,
                                   const M12_AssetScanProgress* progress,
                                   int languageIndex,
                                   int cancelRequested) {
    const char* label;
    const char* gameTitle;
    int panelW;
    int panelH = 96;
    int panelX;
    int panelY;
    int contentX;
    int contentW;
    int percent = 0;
    int barX;
    int barY;
    int barW;
    int fillW;
    char percentText[16];
    /* The scan is a blocking launcher transition, so make its status easy to
     * read at ordinary window sizes instead of reusing compact menu text. */
    ModernTextStyle percentStyle = text_style_make(
        c && c->w >= 960 ? 3 : 2, COLOR_TEXT(), 1);
    ModernTextStyle detail = text_style_make(
        c && c->w >= 960 ? 2 : 1, COLOR_TEXT_DIM(), 1);

    if (!c || !progress) {
        return;
    }
    if (progress->totalSteps > 0U) {
        percent = (int)((progress->completedSteps * 100U +
                         progress->currentStepPercent) /
                        progress->totalSteps);
    }
    if (percent < 0) percent = 0;
    if (percent > 100) percent = 100;

    panelW = c->w - 48;
    if (panelW > 560) panelW = 560;
    if (panelW < 240) panelW = c->w - 24;
    panelX = (c->w - panelW) / 2;
    contentX = panelX + 18;
    contentW = panelW - 36;
    /* Keep a restrained status strip in the lower part of the launcher,
     * leaving the game artwork visible while the scan runs. */
    panelY = (c->h * 72) / 100;
    if (panelY + panelH > c->h - 18) panelY = c->h - panelH - 18;
    if (panelY < 12) panelY = 12;
    label = M12_StartupMenu_TranslateForLocale(
        languageIndex,
        cancelRequested
            ? "CANCELLING DATA SCAN"
            : "SCANNING GAME DATA");
    gameTitle = progress->currentGameId[0]
        ? M12_StartupMenu_GameDisplayTitleForLocale(
              languageIndex, progress->currentGameId)
        : "";
    snprintf(percentText, sizeof(percentText), "%d%%", percent);

    fill_rect(c, panelX, panelY, panelW, panelH, rgb(20, 21, 23));
    fill_rect(c, panelX, panelY, panelW, 1, rgb(82, 84, 87));
    /* Keep the scan status compact and typographic. The measured TTF face is
     * used whenever the shared font renderer is available; the bitmap face
     * remains a deterministic fallback for minimal builds. */
    if (!draw_ttf_centered_fit(c,
                               contentX + (contentW - 88) / 2,
                               panelY + 12,
                               label,
                               contentW - 88,
                               c->w >= 960 ? 17 : 13,
                               COLOR_TEXT())) {
        ModernTextStyle status = text_style_make(
            c->w >= 960 ? 2 : 1, COLOR_TEXT(), 1);
        draw_text_centered_fit(c, contentX + (contentW - 88) / 2,
                               panelY + 14, label, &status, contentW - 88);
    }
    if (!draw_ttf_centered_fit(c, panelX + panelW - 18 - 28, panelY + 13,
                               percentText, 48,
                               c->w >= 960 ? 15 : 12, COLOR_TEXT())) {
        draw_text(c, panelX + panelW - 18 - 28, panelY + 15,
                           percentText, &percentStyle);
    }
    if (gameTitle[0]) {
        const char* task = M12_StartupMenu_ScanTaskDisplayForLocale(
            languageIndex, progress->currentTask);
        int titleWidth = 0;
        int titleSize = c->w >= 960 ? 13 : 11;
        int taskX = contentX;
        int titleDrawn = 0;
        if (m11_ttf_measure_string(gameTitle, M11_UIScale_Apply(titleSize),
                                   &titleWidth) && titleWidth > 0 &&
            titleWidth < contentW / 2) {
            titleDrawn = m11_ttf_render_rgba_string(
                c->rgba, c->w, c->h, contentX, panelY + 39, gameTitle,
                M11_UIScale_Apply(titleSize), COLOR_TEXT_DIM().r,
                COLOR_TEXT_DIM().g, COLOR_TEXT_DIM().b);
        }
        if (titleDrawn) {
            taskX = contentX + titleWidth + 14;
        } else {
            draw_text(c, contentX, panelY + 40, gameTitle, &detail);
            taskX = contentX + contentW / 2;
        }
        if (task && task[0]) {
            int taskMaxW = panelX + panelW - 18 - taskX;
            if (!draw_ttf_centered_fit(c, taskX + taskMaxW / 2,
                                       panelY + 40, task, taskMaxW,
                                       c->w >= 960 ? 12 : 10,
                                       COLOR_TEXT_DIM())) {
                ModernTextStyle taskStyle = text_style_make(
                    1, COLOR_TEXT_DIM(), 0);
                draw_text_centered_fit(c, taskX + taskMaxW / 2,
                                       panelY + 40, task, &taskStyle,
                                       taskMaxW);
            }
        }
    }
    barX = contentX;
    barY = panelY + 72;
    barW = contentW;
    fillW = (barW * percent) / 100;
    fill_rect(c, barX, barY, barW, 6, rgb(54, 56, 59));
    if (fillW > 0) {
        fill_rect(c, barX, barY, fillW, 6,
                  cancelRequested ? COLOR_WARN() : rgb(208, 210, 213));
    }
}

void M12_ModernMenu_RenderScanProgressLocalized(
    const M12_AssetScanProgress* progress,
    int languageIndex,
    unsigned char* rgba,
    int width,
    int height) {
    M12_ModernCanvas c;
    if (!progress || !rgba || width < 16 || height < 16) return;
    c.rgba = rgba;
    c.w = width;
    c.h = height;
    /* Keep first-run scanning quiet and readable. The animated, illustrated
     * menu background is useful behind navigation, but adds visual noise to
     * a progress-only screen. */
    fill_rect(&c, 0, 0, width, height, rgb(28, 30, 33));
    draw_data_scan_overlay(&c, progress, languageIndex,
                           progress->cancelRequested);
}

static void draw_main_view(M12_ModernCanvas* c, const M12_StartupMenuState* state) {
    /* Keep every launcher destination visible: five games, both CSB tools,
     * and Settings. Museum and Continue have dedicated controls in the rail. */
    int railX = 42;
    int railY = 40;
    int railW = 390;
    int railH = c->h - 132;
    int gridLeft = railX + railW + 44;
    int gridTop = 40;
    int gridBottom = c->h - 130;
    int entryCount = M12_StartupMenu_GetEntryCount();
    int settingsIndex = entryCount - 1;
    int museumIndex = -1;
    int gap = 18;
    int cols = 4;
    int rows = 2;
    int cardW = (c->w - gridLeft - 48 - gap * (cols - 1)) / cols;
    int cardH = (gridBottom - gridTop - gap * (rows - 1)) / rows;
    if (settingsIndex < 0) settingsIndex = 0;

    draw_tall_firestaff_rail(c, state, railX, railY, railW, railH);

    /* Museum of Lore stays in the rail; every other destination gets a card. */
    for (int i = 0; i < entryCount; ++i) {
        if (state->entries[i].kind == M12_MENU_ENTRY_MUSEUM) {
            museumIndex = i;
            break;
        }
    }
    if (museumIndex >= 0) {
        const int museumX = railX + 24;
        const int museumY = railY + railH - 106;
        const int museumW = railW - 48;
        const int museumH = 58;
        const int selected = state->selectedIndex == museumIndex;
        M12_RGB fill = selected ? rgb(45, 39, 77) : rgb(26, 24, 52);
        M12_RGB edge = selected ? COLOR_ACCENT() : COLOR_PANEL_EDGE();
        ModernTextStyle label = text_style_make(2,
            selected ? COLOR_ACCENT_HI() : COLOR_TEXT(), 1);
        fill_rounded_rect(c, museumX, museumY, museumW, museumH, 8, fill);
        stroke_rounded_rect(c, museumX, museumY, museumW, museumH, 8, edge);
        draw_text_centered_fit(c, museumX + museumW / 2, museumY + 19,
                               M12_StartupMenu_Translate(state, "MUSEUM OF LORE"),
                               &label, museumW - 30);
    }

    if (state->quickResumeAvailable) {
        const int resumeX = railX + 24;
        const int resumeY = railY + railH - 184;
        const int resumeW = railW - 48;
        const int resumeH = 58;
        const int selected = state->selectedIndex == -1;
        M12_RGB fill = selected ? rgb(45, 39, 77) : rgb(20, 27, 38);
        M12_RGB edge = selected ? COLOR_ACCENT() : COLOR_PANEL_EDGE();
        ModernTextStyle label = text_style_make(2,
            selected ? COLOR_ACCENT_HI() : COLOR_TEXT(), 1);
        fill_rounded_rect(c, resumeX, resumeY, resumeW, resumeH, 8, fill);
        stroke_rounded_rect(c, resumeX, resumeY, resumeW, resumeH, 8, edge);
        draw_text_centered_fit(c, resumeX + resumeW / 2, resumeY + 19,
                               modern_tr(state, "CONTINUE"), &label, resumeW - 30);
    }

    for (int i = 0; i < 8; ++i) {
        int entryIndex = i < 7 ? i : settingsIndex;
        int col = i % cols;
        int row = i / cols;
        int x = gridLeft + col * (cardW + gap);
        int y = gridTop + row * (cardH + gap);
        int selected = (state->selectedIndex == entryIndex);
        if (entryIndex >= 0 && entryIndex < entryCount) {
            draw_card(c, state, entryIndex, x, y, cardW, cardH, selected);
        }
    }

    /* Faded creature silhouette in the upper-right background so the
     * screen feels like a Dungeon Master front door without stealing
     * focus from the card grid. */
    if (M12_CreatureArt_HasSelection(&state->creatureArt)) {
        int cx = c->w - 460;
        int cy = 10;
        int cw = 420;
        int ch = 136;
        draw_creature_silhouette(c, &state->creatureArt,
                                 cx, cy, cw, ch,
                                 rgb(48, 32, 72), 70);
    }
}

static void draw_setting_row(M12_ModernCanvas* c, int x, int y, int w,
                             const char* label, const char* value,
                             int selected) {
    M12_RGB fill = selected ? rgb(36, 42, 84) : rgb(20, 22, 48);
    M12_RGB edge = selected ? COLOR_ACCENT() : COLOR_PANEL_EDGE();
    fill_rounded_rect(c, x, y, w, M12_MENU_ROW_MODERN_SETTINGS_HEIGHT, 10, fill);
    stroke_rounded_rect(c, x, y, w, M12_MENU_ROW_MODERN_SETTINGS_HEIGHT, 10, edge);
    ModernTextStyle L = text_style_make(2, COLOR_TEXT_DIM(), 1);
    ModernTextStyle V = text_style_make(2, selected ? COLOR_ACCENT_HI() : COLOR_TEXT(), 1);
    const int valueStart = x + (w * 55) / 100;
    const int arrowW = 30;
    const int valueX = valueStart + arrowW;
    const int valueW = x + w - 20 - arrowW - valueX;
    ModernTextStyle arrow = text_style_make(2,
        selected ? COLOR_ACCENT_HI() : COLOR_TEXT_DIM(), 1);

    /* Keep every label/value inside its half of a two-column row. */
    draw_text_centered_fit(c, x + 18 + (valueStart - x - 28) / 2,
                           y + 14, label, &L, valueStart - x - 28);
    draw_text(c, valueStart + 4, y + 14, "<", &arrow);
    draw_text_centered_fit(c, valueX + valueW / 2, y + 14, value, &V, valueW);
    draw_text(c, x + w - 20 - 12, y + 14, ">", &arrow);
}

static const char* modern_settings_tab_label(const M12_StartupMenuState* state,
                                             int tab) {
    static const char* labels[M12_SETTINGS_TAB_COUNT] = {
        "GAME", "GRAPHICS", "CONTROLS", "AUDIO", "ACCESSIBILITY", "ONLINE"
    };
    if (tab < 0 || tab >= M12_SETTINGS_TAB_COUNT) {
        tab = M12_SETTINGS_TAB_GAME;
    }
    return M12_StartupMenu_Translate(state, labels[tab]);
}

static const int* modern_settings_rows_for_tab(int tab, int* outCount) {
    return M12_StartupMenu_GetSettingsRowsForTab(tab, outCount);
}

/* Keep dense settings tabs inside the fixed 1080p panel.  Nine rows are the
 * first layout that would leave the intended breathing room at the bottom,
 * so longer catalogues flow top-to-bottom into a second column. */
static void modern_settings_row_rect(int visibleRow,
                                     int rowCount,
                                     int panelX,
                                     int panelY,
                                     int panelW,
                                     int* outX,
                                     int* outY,
                                     int* outW) {
    const int inset = 36;
    const int columnGap = 24;
    const int useTwoColumns = rowCount > 8;
    const int contentW = panelW - 2 * inset;
    const int columnW = useTwoColumns ? (contentW - columnGap) / 2 : contentW;
    const int rowsPerColumn = useTwoColumns ? (rowCount + 1) / 2 : rowCount;
    const int column = useTwoColumns ? visibleRow / rowsPerColumn : 0;
    const int rowInColumn = useTwoColumns ? visibleRow % rowsPerColumn : visibleRow;

    *outX = panelX + inset + column * (columnW + columnGap);
    *outY = panelY + inset + rowInColumn * M12_MENU_ROW_MODERN_SETTINGS_PITCH;
    *outW = columnW;
}

static void draw_modern_settings_tabs(M12_ModernCanvas* c,
                                      const M12_StartupMenuState* state) {
    int margin = c->w / 30;
    int tabY = 52;
    int tabH = M12_MENU_ROW_MODERN_TAB_HEIGHT;
    int tabW = (c->w - margin * 2) / M12_SETTINGS_TAB_COUNT;
    ModernTextStyle tabText = text_style_make(2, COLOR_TEXT_DIM(), 1);
    ModernTextStyle tabTextSel = text_style_make(2, COLOR_ACCENT_HI(), 1);
    int active = state ? state->settingsTabIndex : M12_SETTINGS_TAB_GAME;
    for (int i = 0; i < M12_SETTINGS_TAB_COUNT; ++i) {
        int x = margin + i * tabW;
        int selected = (i == active);
        fill_rounded_rect(c, x, tabY, tabW - 8, tabH, 8,
                          selected ? rgb(42, 38, 74) : rgb(16, 18, 38));
        stroke_rounded_rect(c, x, tabY, tabW - 8, tabH, 8,
                            selected ? COLOR_ACCENT() : COLOR_PANEL_EDGE());
        draw_text(c, x + 14, tabY + 9, modern_settings_tab_label(state, i),
                  selected ? &tabTextSel : &tabText);
    }
}

static void draw_settings_view(M12_ModernCanvas* c, const M12_StartupMenuState* state) {
    draw_back_button(c, state, 0);
    draw_modern_settings_tabs(c, state);
    ModernTextStyle h = text_style_make(4, COLOR_ACCENT(), 3);
    draw_text_centered_fit(c, (160 + c->w - 48) / 2, 130,
                           fs_l10n_get(FS_STR_SETTINGS), &h, c->w - 208);
    ModernTextStyle sub = text_style_make(2, COLOR_TEXT_DIM(), 1);
    draw_text_centered_fit(
        c, c->w / 2, 210,
        M12_StartupMenu_Translate(state,
                                  "CHANGES ARE PERSISTED IMMEDIATELY"),
        &sub, c->w - 96);

    int panelX = 96;
    int panelY = 260;
    int panelW = c->w - 2 * panelX;
    int panelH = 800;
    draw_panel(c, panelX, panelY, panelW, panelH,
               rgb(14, 16, 36), COLOR_PANEL_EDGE(), 18);

    int rowCount = 0;
    const int* rows = modern_settings_rows_for_tab(
        state ? state->settingsTabIndex : M12_SETTINGS_TAB_GAME, &rowCount);
    for (int i = 0; i < rowCount; ++i) {
        int row = rows[i];
        int rowX;
        int rowY;
        int rowW;
        modern_settings_row_rect(i, rowCount, panelX, panelY, panelW,
                                 &rowX, &rowY, &rowW);
        if (row == M12_STARTUP_SETTINGS_ROW_LANGUAGE) {
            draw_language_button(c, rowX, rowY, rowW, state,
                                 state->settingsSelectedIndex == row);
        } else {
            const char* label = M12_StartupMenu_GetSettingsLabel(state, row);
            const char* shown = M12_StartupMenu_GetSettingsValue(state, row);
            draw_setting_row(c, rowX, rowY, rowW, label, shown,
                             state->settingsSelectedIndex == row);
        }
    }
    if (state->languagePopupOpen) {
        draw_language_popup(c, state, panelX + panelW - 36 - 632,
                            panelY + 36 + 56);
    }
}

static const char *modern_extras_label(M12_ExtrasItem item)
{
    static const char *labels[M12_EXTRAS_COUNT] = {
        "MUSEUM OF LORE",
        "MANUAL / DOCS",
        "BESTIARY",
        "SPELL REFERENCE",
        "MAP VIEWER",
        "ITEM ENCYCLOPEDIA",
        "CHANGELOG",
        "SCREENSHOT GALLERY"
    };

    if (item < 0 || item >= M12_EXTRAS_COUNT) return "EXTRA";
    return labels[item];
}

static int modern_extras_available(M12_ExtrasItem item)
{
    return item == M12_EXTRAS_MUSEUM || item == M12_EXTRAS_MANUAL ||
           item == M12_EXTRAS_BESTIARY || item == M12_EXTRAS_ITEMS ||
           item == M12_EXTRAS_CHANGELOG || item == M12_EXTRAS_SCREENSHOTS;
}

/* Extras already has a source-of-truth input state in menu_startup_m12.c.
 * Keep this view a pure presentation of that state so mouse, keyboard and
 * controller input all keep using the same M12 command transitions. */
static void draw_extras_view(M12_ModernCanvas* c,
                             const M12_StartupMenuState* state)
{
    const int panelX = c->w / 20;
    const int panelY = c->h / 5 - 54;
    const int panelW = c->w / 2;
    const int rowY = c->h / 5;
    const int rowH = 26;
    ModernTextStyle heading = text_style_make(4, COLOR_ACCENT(), 2);
    ModernTextStyle hint = text_style_make(2, COLOR_TEXT_DIM(), 1);
    int item;

    draw_back_button(c, state, 0);
    draw_panel(c, panelX, panelY, panelW, 70 + M12_EXTRAS_COUNT * rowH,
               rgb(14, 16, 36), COLOR_PANEL_EDGE(), 16);
    draw_text(c, panelX + 26, panelY + 20,
              M12_StartupMenu_Translate(state, "EXTRAS"), &heading);
    draw_text(c, panelX + 28, panelY + 62,
              M12_StartupMenu_Translate(state, "EXPLORE FIRESTAFF"), &hint);
    for (item = 0; item < M12_EXTRAS_COUNT; ++item) {
        const int y = rowY + item * rowH;
        const int selected = state && (int)state->extrasSelected == item;
        const int available = modern_extras_available((M12_ExtrasItem)item);
        ModernTextStyle label = text_style_make(
            2, available ? (selected ? COLOR_ACCENT_HI() : COLOR_TEXT())
                         : COLOR_TEXT_FAINT(), 1);

        if (selected) {
            fill_rounded_rect(c, panelX + 20, y - 4, panelW - 40, rowH,
                              7, rgb(40, 38, 72));
            stroke_rounded_rect(c, panelX + 20, y - 4, panelW - 40, rowH,
                                7, COLOR_ACCENT());
        }
        draw_text(c, panelX + 40, y + 2,
                  M12_StartupMenu_Translate(state,
                                             modern_extras_label((M12_ExtrasItem)item)),
                  &label);
        if (!available) {
            ModernTextStyle unavailable = text_style_make(1, COLOR_TEXT_FAINT(), 1);
            draw_text(c, panelX + panelW - 130, y + 6,
                      M12_StartupMenu_Translate(state, "UNAVAILABLE"),
                      &unavailable);
        }
    }
}

typedef struct {
    const char* title;
    const char* subtitle;
    const char* pages[3][5];
    int pageCount;
} ModernMuseumCategory;

static const ModernMuseumCategory g_modernMuseumCategories[] = {
    {"DUNGEON MASTER", "THE ORIGINAL DUNGEON CRAWL",
     {{"1987 FTL GAMES", "CHAMPIONS ENTER THE DUNGEON", "FOUR PORTRAITS BECOME A PARTY", "THE FIRESTAFF IS THE CENTRAL RELIC", "REAL TIME PRESSURE DEFINES THE LEGEND"},
      {"KEY LORE THREADS", "LORD CHAOS SHATTERS ORDER", "THE GREY LORD IS DIVIDED", "RA RETURNS AS MASTER OF BALANCE", "THE DUNGEON IS BOTH TEST AND PRISON"},
      {"PRESERVATION NOTES", "PC AND ATARI ST LINEAGE MATTERS", "GRAPHICS DAT AND DUNGEON DAT ARE VERIFIED", "HASHED ORIGINAL DATA STAYS USER SUPPLIED", "FIRESTAFF RECORDS EVIDENCE NOT GUESSWORK"}}, 3},
    {"CHAOS STRIKES BACK", "THE CHAMPIONS RETURN",
     {{"EXPANSION AND SEQUEL DESIGN", "DUNGEON MASTER SYSTEMS BECOME DENSER", "THE CORBUM QUEST REPLACES SIMPLE DESCENT", "FOUR PATHS TEST MASTERY", "CSB REWARDS MAP MEMORY AND NERVE"},
      {"LORE SHAPE", "CHAOS STILL CASTS A LONG SHADOW", "THE PLAYER HUNTS CORBUM MATERIAL", "RETURNING CHAMPIONS FACE A HARDER MAZE", "THE WORLD FEELS OLDER AND LESS SAFE"},
      {"ARCHIVE STATUS", "CSBGRAPH DAT AND CSB DAT ARE TRACKED", "VERSION SLOTS USE HASH EVIDENCE", "LAUNCHER SHOWS READY ONLY WHEN MATCHED", "MUSEUM CONTENT STAYS STATIC AND BOUNDED"}}, 3},
    {"DUNGEON MASTER II", "THE LEGEND OUTSIDE THE FIRST DUNGEON",
     {{"THE SKULLKEEP ERA", "THE SERIES MOVES BEYOND THE ORIGINAL MAZE", "OUTDOOR AND SHOP SPACES EXPAND THE FORM", "MINIONS AND WEATHER CHANGE THE RHYTHM", "DM2 KEEPS THE PARTY SURVIVAL CORE"},
      {"LORE SHAPE", "TECHNOLOGY AND MAGIC SHARE THE STAGE", "THE WORLD IS BROADER THAN MOUNT ANAIAS", "THE PLAYER ASSEMBLES AND SURVIVES", "THE TONE IS STRANGER AND MORE MECHANICAL"},
      {"ARCHIVE STATUS", "DM2GRAPHICS DAT AND DM2DUNGEON DAT ARE TRACKED", "SUPPORTED VERSIONS CAN GROW OVER TIME", "CONTENT HERE IS A GUIDE NOT A DATA DUMP", "BINARY ASSETS REMAIN OUTSIDE THIS PASS"}}, 3},
    {"FIRESTAFF PROJECT", "ABOUT AND CREDITS",
     {{"PROJECT PURPOSE", "OPEN DUNGEON MASTER ENGINE", "DETERMINISTIC MODULAR MUSEUM GRADE", "ORIGINAL DATA IS VERIFIED NOT BUNDLED", "V1 PRESERVES BASELINE BEHAVIOUR"},
      {"CREDITS", "FTL GAMES AND SOFTWARE HEAVEN CREATED THE ORIGINALS", "DOUG BELL AND ANDY JAROS LED THE CLASSIC DESIGN", "CHRISTOPHE FONTANEL DOCUMENTED VITAL HISTORY", "FIRESTAFF BUILDS ON PRESERVATION RESEARCH"},
      {"PROJECT BOUNDARIES", "NO CLAIM OF OFFICIAL AFFILIATION", "USER SUPPLIED RETAIL DATA IS REQUIRED", "REGRESSION PROBES GUARD MENU STABILITY", "TRACKED TEXT STAYS ENGLISH IN THE REPO"}}, 3},
    {"TECHNICAL ARCHIVE", "SOURCE EVIDENCE AND VERIFICATION",
     {{"EVIDENCE MODEL", "KNOWN FILES ARE MATCHED BY HASH", "VERSION MATRICES STAY EXPLICIT", "RUNTIME PATHS REPORT MISSING DATA SAFELY", "NO SILENT FALLBACK TO UNKNOWN ORIGINALS"},
      {"STARTUP MENU", "KEYBOARD INPUT IS BOUNDED", "MOUSE HITS ROUTE THROUGH SHARED STATE", "UNKNOWN KEYS ARE NO OPS", "ESCAPE RETURNS BEFORE EXITING"},
      {"FUTURE MUSEUM WORK", "ADD MANUAL EXCERPT REFERENCES", "ADD INTERVIEW AND TIMELINE SOURCES", "ADD SMALL CURATED SCREEN PANELS", "KEEP LARGE ASSETS OUT UNTIL LICENSED"}}, 3}
};

static void draw_museum_view(M12_ModernCanvas* c, const M12_StartupMenuState* state) {
    enum { CAT_COUNT = (int)(sizeof(g_modernMuseumCategories) / sizeof(g_modernMuseumCategories[0])) };
    int cat = state->museumSelectedIndex;
    if (cat < 0) cat = 0;
    if (cat >= CAT_COUNT) cat = CAT_COUNT - 1;
    const ModernMuseumCategory* section = &g_modernMuseumCategories[cat];
    int page = state->museumPageIndex;
    if (page < 0) page = 0;
    if (page >= section->pageCount) page = section->pageCount - 1;

    draw_back_button(c, state, 0);
    ModernTextStyle h = text_style_make(4, COLOR_ACCENT(), 3);
    /* Keep the title clear of the back button and inside the drawable area.
     * The old fixed left edge made translated headings run into the button
     * on narrow windows and appear attached to it at desktop resolutions. */
    {
        const int headerLeft = 160;
        const int headerRight = c->w - 48;
        const int headerWidth = headerRight - headerLeft;
        const int headerCenter = headerLeft + headerWidth / 2;
        draw_text_centered_fit(c, headerCenter, 130,
                               modern_tr(state, "MUSEUM OF LORE"), &h,
                               headerWidth);
    }
    ModernTextStyle sub = text_style_make(2, COLOR_TEXT_DIM(), 1);
    draw_text_centered_fit(
        c, c->w / 2, 210,
        modern_tr(state,
                  "PRESERVATION NOTES, SERIES LORE, AND PROJECT CREDITS"),
        &sub, c->w - 96);

    int panelX = 96;
    int panelY = 260;
    int panelW = c->w - 2 * panelX;
    int panelH = 400;
    draw_panel(c, panelX, panelY, panelW, panelH,
               rgb(14, 16, 36), COLOR_PANEL_EDGE(), 18);

    int leftW = 330;
    ModernTextStyle label = text_style_make(1, COLOR_TEXT_FAINT(), 0);
    draw_text(c, panelX + 30, panelY + 28,
              modern_tr(state, "ARCHIVE SECTIONS"), &label);
    for (int i = 0; i < CAT_COUNT; ++i) {
        int y = panelY + 54 + i * 56;
        int selected = (i == cat);
        fill_rounded_rect(c, panelX + 24, y, leftW, 42, 10,
                          selected ? rgb(48, 40, 76) : rgb(22, 22, 46));
        stroke_rounded_rect(c, panelX + 24, y, leftW, 42, 10,
                            selected ? COLOR_ACCENT() : COLOR_PANEL_EDGE());
        ModernTextStyle row = text_style_make(2, selected ? COLOR_ACCENT_HI() : COLOR_TEXT_DIM(), 1);
        draw_text(c, panelX + 42, y + 13,
                  modern_tr(state, g_modernMuseumCategories[i].title), &row);
    }

    int contentX = panelX + leftW + 70;
    int contentW = panelW - leftW - 100;
    ModernTextStyle title = text_style_make(3, COLOR_TEXT(), 2);
    draw_text_centered_fit(c, contentX + contentW / 2, panelY + 34,
              modern_tr(state, section->title), &title, contentW);
    ModernTextStyle subtitle = text_style_make(2, COLOR_ACCENT(), 1);
    draw_text_centered_fit(c, contentX + contentW / 2, panelY + 78,
              modern_tr(state, section->subtitle), &subtitle, contentW);

    char pageLine[32];
    snprintf(pageLine, sizeof(pageLine), modern_tr(state, "PAGE %d/%d"),
             page + 1, section->pageCount);
    ModernTextStyle pageStyle = text_style_make(1, COLOR_TEXT_FAINT(), 0);
    draw_text(c, contentX + contentW - 120, panelY + 40, pageLine, &pageStyle);

    for (int i = 0; i < 5; ++i) {
        ModernTextStyle line = text_style_make(i == 0 ? 2 : 2,
                                               i == 0 ? COLOR_TEXT() : COLOR_TEXT_DIM(),
                                               1);
        draw_text_centered_fit(c, contentX + contentW / 2,
                  panelY + 132 + i * 40,
                  modern_tr(state, section->pages[page][i]), &line, contentW);
    }
}

static void draw_mode_choice_card(M12_ModernCanvas* c,
                                  const M12_StartupMenuState* state,
                                  int x, int y, int w, int h,
                                  const char* label,
                                  const char* line1,
                                  const char* line2,
                                  int active,
                                  M12_RGB accent) {
    M12_RGB fill = active ? scale_rgb(accent, 78, 255) : rgb(18, 20, 42);
    M12_RGB edge = active ? accent : COLOR_PANEL_EDGE();
    fill_rounded_rect(c, x, y, w, h, 14, fill);
    stroke_rounded_rect(c, x, y, w, h, 14, edge);
    if (active) {
        for (int i = 1; i <= 5; ++i) {
            int alpha = 74 - i * 10;
            for (int xx = x - i; xx < x + w + i; ++xx) {
                blend_pixel(c, xx, y - i, accent, alpha);
                blend_pixel(c, xx, y + h + i - 1, accent, alpha);
            }
            for (int yy = y - i; yy < y + h + i; ++yy) {
                blend_pixel(c, x - i, yy, accent, alpha);
                blend_pixel(c, x + w + i - 1, yy, accent, alpha);
            }
        }
    }
    ModernTextStyle title = text_style_make(4, active ? COLOR_ACCENT_HI() : COLOR_TEXT(), 2);
    draw_text_centered_fit(c, x + w / 2, y + 24,
                           modern_tr(state, label), &title, w - 32);
    ModernTextStyle detail = text_style_make(2, active ? COLOR_TEXT() : COLOR_TEXT_DIM(), 1);
    draw_text_centered_fit(c, x + w / 2, y + 88,
                           modern_tr(state, line1), &detail, w - 32);
    draw_text_centered_fit(c, x + w / 2, y + 120,
                           modern_tr(state, line2), &detail, w - 32);
}

static void draw_info_tile(M12_ModernCanvas* c,
                           const M12_StartupMenuState* state,
                           int x, int y, int w, int h,
                           const char* label,
                           const char* value,
                           int selected,
                           int muted) {
    M12_RGB fill = selected ? rgb(36, 42, 84) : rgb(18, 20, 42);
    M12_RGB edge = selected ? COLOR_ACCENT() : COLOR_PANEL_EDGE();
    if (muted) {
        fill = rgb(18, 18, 28);
        edge = rgb(74, 72, 86);
    }
    fill_rounded_rect(c, x, y, w, h, 10, fill);
    stroke_rounded_rect(c, x, y, w, h, 10, edge);
    ModernTextStyle lab = text_style_make(1, muted ? COLOR_TEXT_FAINT() : COLOR_TEXT_DIM(), 0);
    ModernTextStyle val = text_style_make(2, muted ? COLOR_TEXT_FAINT() : (selected ? COLOR_ACCENT_HI() : COLOR_TEXT()), 1);
    label = modern_tr(state, label);
    value = modern_tr(state, value);
    draw_text(c, x + 16, y + 14, label, &lab);
    if (value && value[0] != '\0') {
        int vw = text_width_px(value, &val);
        if (vw > w - 32) {
            val = text_style_make(1, muted ? COLOR_TEXT_FAINT() : (selected ? COLOR_ACCENT_HI() : COLOR_TEXT()), 0);
            vw = text_width_px(value, &val);
        }
        draw_text(c, x + w - 16 - vw, y + h - 28, value, &val);
    }
}

static void draw_game_card_flow(M12_ModernCanvas* c,
                                const M12_StartupMenuState* state,
                                const M12_MenuEntry* entry) {
    int stage = state->gameCardFlowStage;
    int selected = state->gameCardSelected;
    int rowX = 160, rowY = 280, gap = 24, cardW = 500, cardH = 250;
    ModernTextStyle title = text_style_make(4, COLOR_ACCENT(), 3);
    ModernTextStyle sub = text_style_make(2, COLOR_TEXT_DIM(), 1);
    draw_back_button(c, state, 0);
    draw_text(c, 160, 74, modern_tr(state, entry->title), &title);
    if (stage == 0) {
        int platforms[M12_ARCH_COUNT];
        int count = M12_StartupMenu_GetPlatformCardArchitectures(
            entry->gameId, platforms);
        draw_text(c, 160, 140, modern_tr(state, "CHOOSE PLATFORM"), &sub);
        for (int i = 0; i < count; ++i) {
            int col = i % 3, row = i / 3;
            int x = rowX + col * (cardW + gap), y = rowY + row * (cardH + gap);
            int ready = M12_AssetStatus_GameAvailable(
                            &state->assetStatus, entry->gameId) &&
                        M12_AssetStatus_GameHasMatchedArchitecture(
                            &state->assetStatus, entry->gameId, platforms[i]);
            draw_mode_choice_card(c, state, x, y, cardW, cardH, M12_Architecture_Label(platforms[i]),
                                  ready ? "GAME DATA VERIFIED" : "GAME DATA NOT FOUND",
                                  ready ? "SELECT TO CONTINUE" : "CANNOT START", i == selected,
                                  ready ? COLOR_V2() : rgb(96, 92, 104));
            draw_platform_card_art(c, platforms[i], x + cardW - 154, y + 54, 136, 172, !ready);
        }
        if (count == 0) {
            draw_text(c, 160, 260,
                      modern_tr(state, "NO SUPPORTED NATIVE PLATFORM"), &sub);
        }
    } else {
        static const char* const labels[] = {"ORIGINAL", "V2.1 UPSCALED", "CUSTOM"};
        static const char* const line1[] = {"V1 PRESERVATION", "V2.X IMPROVEMENTS", "FINE-TUNE SETTINGS"};
        static const char* const line2[] = {"START WITH ORIGINAL RULES", "START WITH MODERN PRESET", "OPEN DETAILED OPTIONS"};
        cardW = 480;
        rowX = 210;
        draw_text(c, 160, 140,
                  modern_tr(state, "CHOOSE PRESENTATION"), &sub);
        for (int i = 0; i < 3; ++i) {
            int x = rowX + i * (cardW + gap);
            draw_mode_choice_card(c, state, x, rowY, cardW, cardH, labels[i], line1[i], line2[i],
                                  i == selected, i == 0 ? COLOR_V1() : COLOR_V2());
        }
    }
}

static void draw_game_options_view(M12_ModernCanvas* c, const M12_StartupMenuState* state) {
    int entryCount;
    int slot;
    const M12_GameOptions* opts;
    const M12_MenuEntry* entry;
    if (!c || !state) return;
    entryCount = M12_StartupMenu_GetEntryCount();
    if (state->selectedIndex < 0 || state->selectedIndex >= entryCount) return;
    entry = &state->entries[state->selectedIndex];
    if (entry->kind != M12_MENU_ENTRY_GAME) return;
    slot = slot_for_game_id(entry->gameId);
    if (slot < 0 || slot >= M12_CONFIG_GAME_COUNT) return;
    opts = &state->gameOptions[slot];
    if (state->gameCardFlowStage == 0 || state->gameCardFlowStage == 1) {
        draw_game_card_flow(c, state, entry);
        return;
    }
    int mode = opts->presentationModeIndex;
    if (mode < 0) mode = 0;
    if (mode >= M12_PRESENTATION_MODE_COUNT) mode = M12_PRESENTATION_MODE_COUNT - 1;
    int isV1 = (mode == M12_PRESENTATION_V1_ORIGINAL);
    int isCustom = !isV1;
    M12_StartupLaunchGate presentationGate = {0};
    int hasPresentationGate = M12_StartupMenu_GetLaunchGate(
        state, state->selectedIndex, &presentationGate);
    int v22Fallback = mode == M12_PRESENTATION_V22_MODERN &&
                      hasPresentationGate &&
                      presentationGate.presentationFallback;

    /* Dim background so options panel is clearly on top */
    for (int y = 0; y < c->h; y++) {
        for (int x = 0; x < c->w; x++) {
            int idx = (y * c->w + x) * 4;
            unsigned char *p = c->rgba + idx;
            p[0] = p[0] / 3;
            p[1] = p[1] / 3;
            p[2] = p[2] / 3;
        }
    }

    draw_back_button(c, state, 0);
    ModernTextStyle h = text_style_make(4, COLOR_ACCENT(), 3);
    draw_text(c, 160, 74, modern_tr(state, entry->title), &h);
    ModernTextStyle sub = text_style_make(2, COLOR_TEXT_DIM(), 1);
    draw_text(c, 160, 132,
              modern_tr(state, game_description(entry->gameId)), &sub);

    int panelX = 96;
    int panelY = 190;
    int panelW = c->w - 2 * panelX;
    int panelH = 780;
    draw_panel(c, panelX, panelY, panelW, panelH,
               rgb(14, 16, 36), COLOR_PANEL_EDGE(), 18);

    static const char* aspects[] = {"ORIGINAL", "4:3", "16:9", "16:10", "32:9"};
    static const char* res[] = {"320X200", "640X400", "800X600", "1024X768", "1280X960"};
    static const char* speeds[] = {"SLOWER", "NORMAL", "FASTER"};
    static const char* renderer[] = {"AUTO", "SOFTWARE", "SDL", "OPENGL", "VULKAN"};
    static const char* windows[] = {"WINDOWED", "MAXIMIZED", "FULLSCREEN"};
    static const char* soundtracks[] = {"ORIGINAL", "REMASTERED", "CUSTOM"};

    const M12_AssetVersionStatus* ver = NULL;
    int vc = (int)M12_AssetStatus_GetVersionCount(entry->gameId);
    if (vc > 0) {
        int vi = opts->versionIndex;
        if (vi < 0) vi = 0;
        if (vi >= vc) vi = vc - 1;
        ver = &state->assetStatus.versions[slot][vi];
    }

    const char* verLabel = ver ? (ver->shortLabel ? ver->shortLabel
                                                   : (ver->label ? ver->label : "-"))
                                : "-";
    const char* patchLabel = "UNAVAILABLE";
    const char* langLabel  = M12_StartupMenu_GetLanguageName(opts->languageIndex);
    if (!langLabel) langLabel = "ENGLISH";
    const char* cheatsLabel = opts->cheatsEnabled ? "ON" : "OFF";
    const char* hotkeysLabel = M12_GameOptions_SpeedHotkeysEnabled(opts) ? "ON" : "OFF";
    int speedIdx = opts->gameSpeed;
    if (speedIdx < 0) speedIdx = 0;
    if (speedIdx > 2) speedIdx = 2;
    int aspIdx = opts->aspectRatio;
    if (aspIdx < 0) aspIdx = 0;
    if (aspIdx > 4) aspIdx = 4;
    int resIdx = opts->resolution;
    if (resIdx < 0) resIdx = 0;
    if (resIdx > 4) resIdx = 4;
    int rendererIdx = state->settings.rendererBackendIndex;
    if (rendererIdx < 0) rendererIdx = 0;
    if (rendererIdx > 4) rendererIdx = 4;
    int windowIdx = state->settings.windowModeIndex;
    if (windowIdx < 0) windowIdx = 0;
    if (windowIdx > 2) windowIdx = 2;
    int soundtrackIdx = state->settings.soundtrackMode;
    if (soundtrackIdx < 0) soundtrackIdx = 0;
    if (soundtrackIdx > 2) soundtrackIdx = 2;
    int selectedVersionHasData =
        M12_AssetStatus_GameAvailable(&state->assetStatus, entry->gameId) &&
        ver && ver->matched;
    if (selectedVersionHasData && opts->architectureIndex == M12_ARCH_AUTO) {
        selectedVersionHasData =
            M12_AssetStatus_FindFirstMatchedVersionForArchitecture(
                &state->assetStatus, entry->gameId, M12_ARCH_AUTO) ==
            opts->versionIndex;
    } else if (selectedVersionHasData) {
        selectedVersionHasData =
            M12_AssetStatus_GetVersionArchitecture(entry->gameId,
                                                  (size_t)opts->versionIndex) ==
                opts->architectureIndex &&
            M12_AssetStatus_FindFirstMatchedVersionForArchitecture(
                &state->assetStatus, entry->gameId,
                opts->architectureIndex) >= 0;
    }

    int rowX = panelX + 36;
    int rowW = panelW - 72;
    int sel = state->gameOptSelectedRow;
    int choiceY = panelY + 34;
    int choiceGap = 22;
    int choiceW = (rowW - choiceGap) / 2;
    int choiceH = 156;

    draw_mode_choice_card(c, state, rowX, choiceY, choiceW, choiceH,
                          "ORIGINAL",
                          "SOURCE-FAITHFUL RULES",
                          "LOCKED DISPLAY PARITY",
                          isV1, COLOR_V1());
    draw_mode_choice_card(c, state, rowX + choiceW + choiceGap, choiceY, choiceW, choiceH,
                          "CUSTOM",
                          "ENHANCED GRAPHICS",
                          "ADJUSTABLE DISPLAY",
                          isCustom, COLOR_V2());

    {
        int gridY = panelY + 220;
        int tileGap = 16;
        int cols = 4;
        int tileW = (rowW - tileGap * (cols - 1)) / cols;
        int tileH = 64;
        int x0 = rowX;
        int y0 = gridY;
        draw_info_tile(c, state, x0 + 0 * (tileW + tileGap), y0, tileW, tileH, "VERSION", verLabel,
                       sel == M12_GAME_OPT_ROW_VERSION, 0);
        draw_info_tile(c, state, x0 + 1 * (tileW + tileGap), y0, tileW, tileH, "ARCHITECTURE",
                       M12_Architecture_Label(opts->architectureIndex),
                       sel == M12_GAME_OPT_ROW_ARCHITECTURE, 0);
        draw_info_tile(c, state, x0 + 2 * (tileW + tileGap), y0, tileW, tileH, "PATCH", patchLabel,
                       sel == M12_GAME_OPT_ROW_PATCH, 1);
        draw_info_tile(c, state, x0 + 3 * (tileW + tileGap), y0, tileW, tileH, "LANGUAGE", langLabel,
                       sel == M12_GAME_OPT_ROW_LANGUAGE, 0);

        y0 += tileH + tileGap;
        draw_info_tile(c, state, x0 + 0 * (tileW + tileGap), y0, tileW, tileH, "CHEATS", cheatsLabel,
                       sel == M12_GAME_OPT_ROW_CHEATS, 0);
        draw_info_tile(c, state, x0 + 1 * (tileW + tileGap), y0, tileW, tileH, "SPEED", speeds[speedIdx],
                       sel == M12_GAME_OPT_ROW_SPEED, !opts->cheatsEnabled);
        draw_info_tile(c, state, x0 + 2 * (tileW + tileGap), y0, tileW, tileH, "SPEED HOTKEYS", hotkeysLabel,
                       0, !opts->cheatsEnabled);
        draw_info_tile(c, state, x0 + 3 * (tileW + tileGap), y0, tileW, tileH, "QUICK RESUME",
                       state->settings.quickResumeEnabled ? "ON" : "OFF", 0, 0);

        y0 += tileH + tileGap;
        draw_info_tile(c, state, x0 + 0 * (tileW + tileGap), y0, tileW, tileH, "ASPECT", aspects[aspIdx],
                       sel == M12_GAME_OPT_ROW_ASPECT, isV1);
        draw_info_tile(c, state, x0 + 1 * (tileW + tileGap), y0, tileW, tileH, "RESOLUTION", res[resIdx],
                       sel == M12_GAME_OPT_ROW_RESOLUTION, isV1);
        draw_info_tile(c, state, x0 + 2 * (tileW + tileGap), y0, tileW, tileH, "RENDERER", renderer[rendererIdx],
                       0, 0);
        draw_info_tile(c, state, x0 + 3 * (tileW + tileGap), y0, tileW, tileH, "WINDOW", windows[windowIdx],
                       0, 0);

        y0 += tileH + tileGap;
        draw_info_tile(c, state, x0 + 0 * (tileW + tileGap), y0, tileW, tileH, "MINIMAP",
                       state->settings.minimapEnabled ? "ON" : "OFF", 0, 0);
        draw_info_tile(c, state, x0 + 1 * (tileW + tileGap), y0, tileW, tileH, "AUTOMAP",
                       state->settings.autoMapEnabled ? "ON" : "OFF", 0, 0);
        draw_info_tile(c, state, x0 + 2 * (tileW + tileGap), y0, tileW, tileH, "COMBAT LOG",
                       state->settings.combatLogEnabled ? "ON" : "OFF", 0, 0);
        draw_info_tile(c, state, x0 + 3 * (tileW + tileGap), y0, tileW, tileH, "SOUNDTRACK",
                       soundtracks[soundtrackIdx], 0, 0);

        y0 += tileH + tileGap;
        {
            char amb[24];
            char ui[24];
            snprintf(amb, sizeof(amb), "%s %d%%",
                     modern_tr(state,
                               state->settings.ambientEnabled ? "ON" : "OFF"),
                     state->settings.ambientVolume);
            snprintf(ui, sizeof(ui), "%d%%", state->settings.uiScale);
            draw_info_tile(c, state, x0 + 0 * (tileW + tileGap), y0, tileW, tileH, "AMBIENT", amb, 0, 0);
            draw_info_tile(c, state, x0 + 1 * (tileW + tileGap), y0, tileW, tileH, "UI SCALE", ui, 0, 0);
            draw_info_tile(c, state, x0 + 2 * (tileW + tileGap), y0, tileW, tileH, "STREAMER",
                           state->settings.streamerMode ? "ON" : "OFF", 0, 0);
            draw_info_tile(c, state, x0 + 3 * (tileW + tileGap), y0, tileW, tileH, "CUSTOM MUSIC",
                           state->settings.customMusicPath[0] ? "SET" : "NONE", 0, 0);
        }

        y0 += tileH + tileGap;
        draw_info_tile(c, state, x0 + 0 * (tileW + tileGap), y0, tileW, tileH, "DATA",
                       selectedVersionHasData ? "VERIFIED" : "MISSING", 0,
                       selectedVersionHasData ? 0 : 1);
        draw_info_tile(c, state, x0 + 1 * (tileW + tileGap), y0, tileW, tileH, "SCREENSHOTS",
                       state->settings.screenshotPath[0] ? "CUSTOM" : "DEFAULT", 0, 0);
        draw_info_tile(c, state, x0 + 2 * (tileW + tileGap), y0, tileW, tileH, "AUDIO",
                       state->settings.audioMuted ? "MUTED" : "ON", 0, 0);
        draw_info_tile(c, state, x0 + 3 * (tileW + tileGap), y0, tileW, tileH, "STATUS",
                       v22Fallback
                           ? "V2.1 UPSCALED"
                           : (mode == M12_PRESENTATION_V22_MODERN
                                  ? "MODERN ACTIVE"
                                  : "READY"),
                       0,
                       0);
    }

    /* Launch button: centered horizontally, positioned below last visible row */
    {
        int btnW = 240;
        int btnH = 54;
        int btnX = panelX + (panelW - btnW) / 2;
        int btnY = panelY + panelH - btnH - 24;
        int highlight = state->gameOptSelectedRow >= M12_GAME_OPT_ROW_COUNT;
        int boost = highlight ? pulse_modulation(state->frameTick) : 0;
        M12_RGB btnFill = highlight
            ? rgb(clamp_u8(90 + boost), clamp_u8(60 + boost / 2), 24)
            : rgb(60, 42, 20);
        M12_RGB btnEdge = COLOR_ACCENT_HI();
        for (int i = 1; i <= 6; ++i) {
            int alpha = 80 - i * 10 + boost;
            if (alpha <= 0) continue;
            for (int xx = btnX - i; xx < btnX + btnW + i; ++xx) {
                blend_pixel(c, xx, btnY - i, COLOR_ACCENT(), alpha);
                blend_pixel(c, xx, btnY + btnH + i - 1, COLOR_ACCENT(), alpha);
            }
            for (int yy = btnY - i; yy < btnY + btnH + i; ++yy) {
                blend_pixel(c, btnX - i, yy, COLOR_ACCENT(), alpha);
                blend_pixel(c, btnX + btnW + i - 1, yy, COLOR_ACCENT(), alpha);
            }
        }
        fill_rounded_rect(c, btnX, btnY, btnW, btnH, 12, btnFill);
        stroke_rounded_rect(c, btnX, btnY, btnW, btnH, 12, btnEdge);
        ModernTextStyle t = text_style_make(3, COLOR_ACCENT_HI(), 2);
        const char* launch = modern_tr(state, "LAUNCH >");
        draw_text_centered_fit(c, btnX + btnW / 2, btnY + 12,
                               launch, &t, btnW - 32);
    }
}

static void dim_message_background(M12_ModernCanvas* c) {
    int y;
    int x;
    for (y = 0; y < c->h; y++) {
        for (x = 0; x < c->w; x++) {
            int idx = (y * c->w + x) * 4;
            unsigned char* p = c->rgba + idx;
            p[0] = p[0] / 3;
            p[1] = p[1] / 3;
            p[2] = p[2] / 3;
        }
    }
}

static void draw_missing_data_message_view(M12_ModernCanvas* c,
                                           const M12_StartupMenuState* state) {
    int panelW = 1060;
    int panelH = 500;
    int panelX = (c->w - panelW) / 2;
    int panelY = (c->h - panelH) / 2;
    const char* gameId = state->messageGameId[0] ? state->messageGameId : NULL;
    const M12_GeneratedCardArt* generated = generated_card_art_for_game(gameId);
    const char* line1 = modern_tr_optional(state, state->messageLine1);
    const char* line2 = modern_tr_optional(state, state->messageLine2);
    const char* line3 = modern_tr_optional(state, state->messageLine3);
    ModernTextStyle brand = text_style_make(3, COLOR_ACCENT_HI(), 2);
    ModernTextStyle title = text_style_make(3, rgb(248, 238, 218), 2);
    ModernTextStyle mid = text_style_make(2, COLOR_TEXT(), 1);
    ModernTextStyle sm = text_style_make(1, COLOR_TEXT_DIM(), 1);
    int okW = 120;
    int okH = 40;
    int okX = panelX + (panelW - okW) / 2;
    int okY = panelY + panelH - 70;

    draw_panel(c, panelX, panelY, panelW, panelH,
               rgb(16, 14, 28), COLOR_ACCENT(), 24);
    if (generated) {
        draw_generated_card_art(c, generated, panelX + 4, panelY + 4,
                                panelW - 8, panelH - 8, 0);
        blend_rect(c, panelX + 4, panelY + 4, panelW - 8, panelH - 8,
                   rgb(8, 8, 14), 194);
    }
    stroke_rounded_rect(c, panelX, panelY, panelW, panelH, 24, COLOR_ACCENT());

    draw_readme_logo_image(c, panelX + 54, panelY + 42, 106, 106);
    draw_text(c, panelX + 176, panelY + 54,
              modern_tr(state, "FIRESTAFF"), &brand);
    draw_text_centered_fit(c, panelX + panelW / 2, panelY + 136,
                           line1, &title, panelW - 150);

    fill_rounded_rect(c, panelX + 82, panelY + 212, panelW - 164, 72,
                      12, rgb(22, 20, 34));
    stroke_rounded_rect(c, panelX + 82, panelY + 212, panelW - 164, 72,
                        12, rgb(116, 78, 42));
    draw_text_centered_fit(c, panelX + panelW / 2, panelY + 238,
                           line2, &mid, panelW - 210);
    draw_text_centered_fit(c, panelX + panelW / 2, panelY + 322,
                           line3, &sm, panelW - 150);

    stroke_rounded_rect(c, okX, okY, okW, okH, 8, COLOR_ACCENT());
    {
        ModernTextStyle ok = text_style_make(2, COLOR_ACCENT(), 1);
        draw_text_centered(c, okX + okW / 2, okY + 12,
                           modern_tr(state, "OK"), &ok);
    }
}

static void draw_message_view(M12_ModernCanvas* c, const M12_StartupMenuState* state) {
    draw_back_button(c, state, 0);
    dim_message_background(c);
    if (state && state->messageIsMissingGameData) {
        draw_missing_data_message_view(c, state);
        return;
    }
    {
        int panelW = 840;
        int panelH = 320;
        int panelX = (c->w - panelW) / 2;
        int panelY = (c->h - panelH) / 2;
        ModernTextStyle big = text_style_make(3, COLOR_ACCENT(), 2);
        const char* line1 = modern_tr_optional(state, state->messageLine1);
        const char* line2 = modern_tr_optional(state, state->messageLine2);
        const char* line3 = modern_tr_optional(state, state->messageLine3);
        ModernTextStyle mid = text_style_make(2, COLOR_TEXT(), 1);
        ModernTextStyle sm = text_style_make(2, COLOR_TEXT_DIM(), 1);
        int okW = 108;
        int okH = 36;
        int okX = panelX + (panelW - okW) / 2;
        int okY = panelY + panelH - 64;
        int scanProgress = 0;
        draw_panel(c, panelX, panelY, panelW, panelH,
                   rgb(16, 14, 30), COLOR_ACCENT(), 20);
        draw_text_centered_fit(c, panelX + panelW / 2, panelY + 48,
                               line1, &big, panelW - 80);
        draw_text_centered_fit(c, panelX + panelW / 2, panelY + 140,
                               line2, &mid, panelW - 80);
        draw_text_centered_fit(c, panelX + panelW / 2, panelY + 220,
                               line3, &sm, panelW - 80);
        if (state->dataDirScanActive) {
            const M12_AssetScanProgress* progress = &state->dataDirScanProgress;
            int barX = panelX + 100;
            int barY = panelY + 178;
            int barW = panelW - 200;
            int barH = 18;
            int fillW;
            if (progress->totalSteps > 0U) {
                scanProgress = (int)((progress->completedSteps * 100U +
                                      progress->currentStepPercent) /
                                     progress->totalSteps);
            }
            if (scanProgress < 0) scanProgress = 0;
            if (scanProgress > 100) scanProgress = 100;
            fillW = (barW * scanProgress) / 100;
            fill_rounded_rect(c, barX, barY, barW, barH, 7, rgb(37, 35, 54));
            if (fillW > 0) {
                fill_rounded_rect(c, barX, barY, fillW, barH, 7,
                                  state->dataDirScanCancelRequested
                                      ? COLOR_WARN()
                                      : COLOR_ACCENT());
            }
            stroke_rounded_rect(c, barX, barY, barW, barH, 7, COLOR_PANEL_EDGE());
        }
        stroke_rounded_rect(c, okX, okY, okW, okH, 6, COLOR_ACCENT());
        {
            ModernTextStyle ok = text_style_make(2, COLOR_ACCENT(), 1);
            draw_text_centered(
                c, okX + okW / 2, okY + 10,
                modern_tr(state,
                          state->dataDirScanActive ? "CANCEL" : "OK"),
                &ok);
        }
    }
}

/* -------------------------------------------------------------------------- */
/* Original-faithful sparse V1 path                                           */
/* -------------------------------------------------------------------------- */

static int modern_is_original_sparse_path(const M12_StartupMenuState* state) {
    (void)state;
    /* V1 original constrains the game presentation, not Firestaff's
     * front-door launcher.  The sparse renderer made default V1 startup
     * look like the old placeholder menu and hid the branded logo/card art
     * Daniel explicitly added.  Keep the sparse code below as a legacy
     * fallback implementation, but never select it from the modern renderer;
     * main_loop_m11.c already provides FIRESTAFF_LEGACY_MENU for the
     * deliberate old-menu escape hatch. */
    return 0;
}

static void draw_sparse_background(M12_ModernCanvas* c) {
    fill_rect(c, 0, 0, c->w, c->h, rgb(0, 0, 0));
    for (int y = c->h / 2 - 20; y <= c->h / 2 + 20; ++y) {
        int alpha = 16 - abs(y - c->h / 2) / 2;
        if (alpha <= 0) continue;
        for (int x = c->w / 2 - 140; x <= c->w / 2 + 140; ++x) {
            blend_pixel(c, x, y, rgb(64, 64, 64), alpha);
        }
    }
}

static void draw_sparse_center_box_modern(M12_ModernCanvas* c,
                                          const M12_StartupMenuState* state,
                                          int boxW,
                                          int boxH,
                                          const char* line1,
                                          const char* line2,
                                          const char* line3,
                                          M12_RGB line1Color) {
    int x = (c->w - boxW) / 2;
    int y = (c->h - boxH) / 2;
    stroke_rounded_rect(c, x, y, boxW, boxH, 4, rgb(70, 70, 70));
    ModernTextStyle l1 = text_style_make(2, line1Color, 0);
    ModernTextStyle l2 = text_style_make(2, rgb(210, 210, 210), 0);
    ModernTextStyle l3 = text_style_make(2, rgb(120, 120, 120), 0);
    line1 = modern_tr(state, line1);
    line2 = modern_tr(state, line2);
    line3 = modern_tr(state, line3);
    if (line1[0]) draw_text_centered(c, c->w / 2, y + 18, line1, &l1);
    if (line2[0]) draw_text_centered(c, c->w / 2, y + 42, line2, &l2);
    if (line3[0]) draw_text_centered(c, c->w / 2, y + 66, line3, &l3);
    if (line1 && line1[0]) {
        int okW = 64;
        int okH = 22;
        int okX = c->w / 2 - okW / 2;
        int okY = y + boxH - 34;
        stroke_rounded_rect(c, okX, okY, okW, okH, 3, rgb(230, 210, 120));
        draw_text_centered(c, c->w / 2, okY + 5,
                           modern_tr(state, "OK"), &l1);
    }
}

static void draw_sparse_main_view_modern(M12_ModernCanvas* c, const M12_StartupMenuState* state) {
    int phase = (int)(state->frameTick / 16U);
    ModernTextStyle title = text_style_make(3, rgb(214, 214, 214), 0);
    ModernTextStyle sub = text_style_make(2, rgb(120, 120, 120), 0);
    ModernTextStyle rowSel = text_style_make(2, rgb(240, 240, 240), 0);
    ModernTextStyle row = text_style_make(2, rgb(126, 126, 126), 0);
    int centerX = c->w / 2;
    int baseY = c->h / 2 - 36;

    draw_text_centered(c, centerX, baseY,
                       modern_tr(state, "DUNGEON MASTER"), &title);
    if (phase >= 1) {
        draw_text_centered(c, centerX, baseY + 26,
                           modern_tr(state, "CHAOS STRIKES BACK"), &sub);
    }
    if (phase >= 2) {
        int rows = phase >= 3 ? M12_StartupMenu_GetEntryCount() : 2;
        for (int i = 0; i < rows; ++i) {
            int y = baseY + 62 + i * 22;
            ModernTextStyle* style = (i == state->selectedIndex) ? &rowSel : &row;
            if (i == state->selectedIndex) {
                draw_text(c, centerX - 160, y, ">", style);
            }
            draw_text(c, centerX - 132, y,
                      modern_tr(state, state->entries[i].title), style);
        }
    }
}

static void draw_sparse_view_modern(M12_ModernCanvas* c, const M12_StartupMenuState* state) {
    switch (state->view) {
        case M12_MENU_VIEW_SETTINGS: {
            char line2[96];
            char line3[96];
            const char* language = state && !state->languageExplicit
                ? M12_StartupMenu_GetLanguageCode(
                    M12_StartupMenu_GetLanguageCount() - 1)
                : M12_StartupMenu_GetLanguageCode(
                    state ? state->settings.languageIndex : 0);
            snprintf(line2, sizeof(line2), "%s  %s",
                     M12_StartupMenu_TranslateForLocale(
                         state ? state->settings.languageIndex : 0,
                         "LANGUAGE"),
                     language ? language : "EN");
            snprintf(line3, sizeof(line3), "GRAPHICS  V1 ORIGINAL");
            draw_sparse_center_box_modern(c, state, 420, 110, "SETTINGS",
                                          line2, line3, rgb(240, 240, 240));
            break;
        }
        case M12_MENU_VIEW_GAME_OPTIONS: {
            const M12_MenuEntry* entry = &state->entries[state->selectedIndex];
            draw_sparse_center_box_modern(c, state,
                                          520,
                                          110,
                                          entry->title,
                                          "PATCH  UNAVAILABLE",
                                          "ENTER LAUNCH   ESC BACK",
                                          rgb(240, 240, 240));
            break;
        }
        case M12_MENU_VIEW_MESSAGE: {
            M12_RGB line1Color = rgb(120, 210, 120);
            const M12_MenuEntry* entry = M12_StartupMenu_GetEntry(state, state->activatedIndex);
            if (entry && !entry->available) line1Color = rgb(210, 120, 120);
            draw_sparse_center_box_modern(
                c, state, 540, 120, state->messageLine1,
                state->messageLine2, state->messageLine3, line1Color);
            break;
        }
        case M12_MENU_VIEW_MUSEUM: {
            int cat = state->museumSelectedIndex;
            if (cat < 0) cat = 0;
            if (cat >= 5) cat = 4;
            draw_sparse_center_box_modern(c, state, 560, 120,
                                          g_modernMuseumCategories[cat].title,
                                          g_modernMuseumCategories[cat].pages[0][0],
                                          "ARROWS NAVIGATE   ESC BACK",
                                          rgb(240, 240, 240));
            break;
        }
        case M12_MENU_VIEW_MAIN:
        default:
            draw_sparse_main_view_modern(c, state);
            break;
    }
}

/* -------------------------------------------------------------------------- */
/* Entrypoint                                                                 */
/* -------------------------------------------------------------------------- */

int M12_ModernMenu_NativeWidth(void)  { return M12_MODERN_MENU_NATIVE_WIDTH; }
int M12_ModernMenu_NativeHeight(void) { return M12_MODERN_MENU_NATIVE_HEIGHT; }

void M12_ModernMenu_Render(const M12_StartupMenuState* state,
                           unsigned char* rgba,
                           int width,
                           int height) {
    if (!state || !rgba || width < 16 || height < 16) {
        return;
    }
    M11_UIScale_SetPercent(state->settings.uiScale);
    M12_ModernCanvas c = {rgba, width, height};
    if (modern_is_original_sparse_path(state)) {
        draw_sparse_background(&c);
        draw_sparse_view_modern(&c, state);
        /* The modern launcher is host UI; game frames use a separate render
         * path and retain their source-owned colours unchanged. */
        M11_Colorblind_ApplyRGBA(state->settings.colorblindMode,
                                 rgba, width, height);
        return;
    }
    draw_background_cached(&c, state);

    const char* footerLeft  = "UP DOWN MOVE    ENTER SELECT    ESC BACK";

    switch (state->view) {
        case M12_MENU_VIEW_SETTINGS:
            draw_settings_view(&c, state);
            footerLeft = "UP DOWN MOVE    LEFT RIGHT CYCLE    ESC BACK";
            break;
        case M12_MENU_VIEW_GAME_OPTIONS:
            draw_game_options_view(&c, state);
            footerLeft = "UP DOWN MOVE    LEFT RIGHT CYCLE    ENTER LAUNCH    ESC BACK";
            break;
        case M12_MENU_VIEW_MUSEUM:
            draw_museum_view(&c, state);
            footerLeft = "UP DOWN SECTIONS    LEFT RIGHT PAGE    ESC BACK";
            break;
        case M12_MENU_VIEW_MESSAGE:
            draw_message_view(&c, state);
            footerLeft = state->dataDirScanActive
                             ? "ENTER OR ESC CANCELS SCAN"
                             : "ENTER OR ESC RETURNS TO MENU";
            break;
        case M12_MENU_VIEW_MAIN:
            if (m12_get_nav_level() == M12_NAV_EXTRAS) {
                draw_extras_view(&c, state);
                footerLeft = "UP DOWN MOVE    ENTER OPEN    ESC BACK";
            } else {
                draw_main_view(&c, state);
            }
            break;
        default:
            draw_main_view(&c, state);
            break;
    }

    draw_data_dir(&c, state);
    draw_data_scan_overlay(&c,
                           state->dataDirScanActive
                               ? &state->dataDirScanProgress : NULL,
                           state->settings.languageIndex,
                           state->dataDirScanCancelRequested);
    const char* langStr = language_short(state);
    char modeHint[80];
    snprintf(modeHint, sizeof(modeHint), "LANG  %s", langStr);
    draw_footer(&c, footerLeft, modeHint);
    /* Apply accessibility remapping only to the host launcher surface. */
    M11_Colorblind_ApplyRGBA(state->settings.colorblindMode,
                             rgba, width, height);
}

int M12_ModernMenu_CountDistinctColors(const unsigned char* rgba,
                                       int width,
                                       int height,
                                       int capAfter) {
    if (!rgba || width <= 0 || height <= 0) {
        return 0;
    }
    /* 256 * 32 = 8192-bit bitmap for presence by top byte; fall back to
     * linear scan approach using a small hash set. Good enough for a
     * probe. */
    enum { HASH_SIZE = 32768 };
    unsigned int* seen = (unsigned int*)calloc(HASH_SIZE, sizeof(unsigned int));
    if (!seen) return -1;
    int distinct = 0;
    int total = width * height;
    for (int i = 0; i < total; ++i) {
        unsigned int key =
            ((unsigned int)rgba[i * 4 + 0]) |
            (((unsigned int)rgba[i * 4 + 1]) << 8) |
            (((unsigned int)rgba[i * 4 + 2]) << 16);
        /* Linear probing in the hash table, storing key+1 (0 means empty). */
        unsigned int h = ((key * 2654435761U) ^ (key >> 7)) & (HASH_SIZE - 1);
        while (seen[h] != 0 && seen[h] != key + 1) {
            h = (h + 1) & (HASH_SIZE - 1);
        }
        if (seen[h] == 0) {
            seen[h] = key + 1;
            distinct++;
            if (capAfter > 0 && distinct >= capAfter) {
                free(seen);
                return distinct;
            }
        }
    }
    free(seen);
    return distinct;
}
