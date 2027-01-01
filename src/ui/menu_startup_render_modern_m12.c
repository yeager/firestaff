/*
 * menu_startup_render_modern_m12.c
 *
 * Bounded M12 slice: modern, high-resolution, true-color startup menu.
 * See menu_startup_render_modern_m12.h for the strict scope rules.
 *
 * Style goals:
 *   - 1920x1080 HD canvas, 24-bit RGB.
 *   - Firestaff's own dungeon artwork, darkened, behind every view, with a
 *     plain warm gradient when the artwork file is not installed.
 *   - Dark stone panels with smooth rounded corners and bronze outlines;
 *     gold marks what is selected.
 *   - The embedded Alegreya faces for text (menu_text_m12.h), with the
 *     built-in bitmap letters as fallback.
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
#include "firestaff_l10n.h"
#include "menu_unicode_glyphs_m12.h"
#include "menu_row_metrics_m12.h"
#include "menu_text_m12.h"
#include "startup_intro_m12.h"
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
static M12_RGB COLOR_BG_TOP(void)      { return rgb(14, 11, 12); }
static M12_RGB COLOR_BG_BOTTOM(void)   { return rgb(40, 25, 17); }
static M12_RGB COLOR_PANEL_FILL(void)  { return rgb(20, 16, 15); }
static M12_RGB COLOR_PANEL_EDGE(void)  { return rgb(98, 76, 54); }
static M12_RGB COLOR_ROW_FILL(void)    { return rgb(34, 27, 24); }
static M12_RGB COLOR_ROW_SELECTED(void) { return rgb(72, 47, 26); }
static M12_RGB COLOR_TEXT(void)        { return rgb(240, 236, 225); }
static M12_RGB COLOR_TEXT_DIM(void)    { return rgb(190, 178, 164); }
static M12_RGB COLOR_TEXT_FAINT(void)  { return rgb(150, 136, 122); }
static M12_RGB COLOR_ACCENT(void)      { return rgb(232, 184, 88); }
static M12_RGB COLOR_ACCENT_HI(void)   { return rgb(255, 222, 148); }
static M12_RGB COLOR_OK(void)          { return rgb(120, 200, 130); }
static M12_RGB COLOR_WARN(void)        { return rgb(220, 170, 90); }
static M12_RGB COLOR_SHADOW(void)      { return rgb(5, 4, 4); }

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
static void hline_blend(M12_ModernCanvas* c, int x, int y, int w, M12_RGB col, int alpha) {
    for (int i = 0; i < w; ++i) blend_pixel(c, x + i, y, col, alpha);
}
static void vline_blend(M12_ModernCanvas* c, int x, int y, int h, M12_RGB col, int alpha) {
    for (int i = 0; i < h; ++i) blend_pixel(c, x, y + i, col, alpha);
}

static int isqrt_floor(int v) {
    int r = 0;
    while ((r + 1) * (r + 1) <= v) ++r;
    return r;
}

/* How much of pixel (px, py) lies inside a w x h rectangle with rounded
 * corners, 0..255. Distances are in sixteenths of a pixel. */
static int rounded_coverage(int px, int py, int w, int h, int radius) {
    int dx = 0;
    int dy = 0;
    int inside;
    if (px < 0 || py < 0 || px >= w || py >= h) return 0;
    if (px < radius) dx = radius * 16 - (px * 16 + 8);
    else if (px >= w - radius) dx = (px * 16 + 8) - (w - radius) * 16;
    if (py < radius) dy = radius * 16 - (py * 16 + 8);
    else if (py >= h - radius) dy = (py * 16 + 8) - (h - radius) * 16;
    if (dx <= 0 || dy <= 0) return 255;
    inside = radius * 16 - isqrt_floor(dx * dx + dy * dy) + 8;
    if (inside <= 0) return 0;
    if (inside >= 16) return 255;
    return inside * 255 / 16;
}

static int clamp_radius(int w, int h, int radius) {
    if (radius > w / 2) radius = w / 2;
    if (radius > h / 2) radius = h / 2;
    return radius < 0 ? 0 : radius;
}

static void blend_rounded_rect(M12_ModernCanvas* c, int x, int y, int w, int h,
                               int radius, M12_RGB col, int alpha) {
    radius = clamp_radius(w, h, radius);
    for (int yy = 0; yy < h; ++yy) {
        const int corner = yy < radius || yy >= h - radius;
        for (int xx = 0; xx < w; ++xx) {
            int a = alpha;
            if (corner && (xx < radius || xx >= w - radius)) {
                a = alpha * rounded_coverage(xx, yy, w, h, radius) / 255;
            }
            blend_pixel(c, x + xx, y + yy, col, a);
        }
    }
}

static void fill_rounded_rect(M12_ModernCanvas* c, int x, int y, int w, int h, int radius, M12_RGB col) {
    blend_rounded_rect(c, x, y, w, h, radius, col, 255);
}

static void stroke_rounded_rect(M12_ModernCanvas* c, int x, int y, int w, int h, int radius, M12_RGB col) {
    radius = clamp_radius(w, h, radius);
    hline(c, x + radius, y, w - 2 * radius, col);
    hline(c, x + radius, y + h - 1, w - 2 * radius, col);
    vline(c, x, y + radius, h - 2 * radius, col);
    vline(c, x + w - 1, y + radius, h - 2 * radius, col);
    for (int yy = 0; yy < radius; ++yy) {
        for (int xx = 0; xx < radius; ++xx) {
            const int a = rounded_coverage(xx, yy, w, h, radius) -
                          rounded_coverage(xx - 1, yy - 1, w - 2, h - 2, radius - 1);
            if (a <= 0) continue;
            blend_pixel(c, x + xx, y + yy, col, a);
            blend_pixel(c, x + w - 1 - xx, y + yy, col, a);
            blend_pixel(c, x + xx, y + h - 1 - yy, col, a);
            blend_pixel(c, x + w - 1 - xx, y + h - 1 - yy, col, a);
        }
    }
}

/* A thick outline with a soft glow outside it, for the selected control. */
static void draw_focus_ring(M12_ModernCanvas* c, int x, int y, int w, int h,
                            int radius, M12_RGB col, int boost) {
    for (int i = 9; i >= 1; --i) {
        const int alpha = (10 - i) * (9 + boost / 5);
        const int gw = w + 2 * i;
        const int gh = h + 2 * i;
        const int gr = clamp_radius(gw, gh, radius + i);
        hline_blend(c, x - i + gr, y - i, gw - 2 * gr, col, alpha);
        hline_blend(c, x - i + gr, y + h + i - 1, gw - 2 * gr, col, alpha);
        vline_blend(c, x - i, y - i + gr, gh - 2 * gr, col, alpha);
        vline_blend(c, x + w + i - 1, y - i + gr, gh - 2 * gr, col, alpha);
        for (int yy = 0; yy < gr; ++yy) {
            for (int xx = 0; xx < gr; ++xx) {
                const int cover = rounded_coverage(xx, yy, gw, gh, gr) -
                                  rounded_coverage(xx - 1, yy - 1, gw - 2, gh - 2, gr - 1);
                const int a = cover * alpha / 255;
                if (a <= 0) continue;
                blend_pixel(c, x - i + xx, y - i + yy, col, a);
                blend_pixel(c, x + w + i - 1 - xx, y - i + yy, col, a);
                blend_pixel(c, x - i + xx, y + h + i - 1 - yy, col, a);
                blend_pixel(c, x + w + i - 1 - xx, y + h + i - 1 - yy, col, a);
            }
        }
    }
    for (int i = 0; i < 3; ++i) {
        stroke_rounded_rect(c, x + i, y + i, w - 2 * i, h - 2 * i, radius - i, col);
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
/* Pictures                                                                   */
/* -------------------------------------------------------------------------- */

/* Smoothly scaled colour of an RGB picture at a position given in 1/256ths of
 * a source pixel. */
static M12_RGB sample_rgb(const unsigned char* rgb8, int width, int height,
                          int fx, int fy) {
    int x0;
    int y0;
    int tx;
    int ty;
    int out[3];
    if (fx < 0) fx = 0;
    if (fy < 0) fy = 0;
    if (fx > (width - 1) * 256) fx = (width - 1) * 256;
    if (fy > (height - 1) * 256) fy = (height - 1) * 256;
    x0 = fx >> 8;
    y0 = fy >> 8;
    tx = fx & 255;
    ty = fy & 255;
    {
        const int x1 = x0 + 1 < width ? x0 + 1 : x0;
        const int y1 = y0 + 1 < height ? y0 + 1 : y0;
        const unsigned char* a = rgb8 + ((size_t)y0 * (size_t)width + (size_t)x0) * 3U;
        const unsigned char* b = rgb8 + ((size_t)y0 * (size_t)width + (size_t)x1) * 3U;
        const unsigned char* d = rgb8 + ((size_t)y1 * (size_t)width + (size_t)x0) * 3U;
        const unsigned char* e = rgb8 + ((size_t)y1 * (size_t)width + (size_t)x1) * 3U;
        for (int k = 0; k < 3; ++k) {
            const int upper = a[k] * (256 - tx) + b[k] * tx;
            const int lower = d[k] * (256 - tx) + e[k] * tx;
            out[k] = (upper * (256 - ty) + lower * ty) >> 16;
        }
    }
    return rgb((unsigned char)out[0], (unsigned char)out[1], (unsigned char)out[2]);
}

/* Fill a rounded rectangle with a picture, cropping the picture to the
 * rectangle's proportions. brightness is in percent. */
static void draw_picture_cover(M12_ModernCanvas* c, const unsigned char* rgb8,
                               int width, int height, int x, int y, int w, int h,
                               int radius, int brightness, int greyed) {
    int cropW = width * 256;
    int cropH = height * 256;
    int offX;
    int offY;
    if (!rgb8 || w <= 0 || h <= 0) return;
    if (width * h > height * w) cropW = (int)((long long)height * 256 * w / h);
    else cropH = (int)((long long)width * 256 * h / w);
    offX = (width * 256 - cropW) / 2;
    offY = (height * 256 - cropH) / 2;
    radius = clamp_radius(w, h, radius);
    for (int yy = 0; yy < h; ++yy) {
        const int fy = offY + (int)((long long)(2 * yy + 1) * cropH / (2 * h)) - 128;
        for (int xx = 0; xx < w; ++xx) {
            const int fx = offX + (int)((long long)(2 * xx + 1) * cropW / (2 * w)) - 128;
            M12_RGB col = sample_rgb(rgb8, width, height, fx, fy);
            if (greyed) {
                const int grey = (col.r * 30 + col.g * 59 + col.b * 11) / 100;
                col = rgb((unsigned char)((col.r + grey * 3) / 4),
                          (unsigned char)((col.g + grey * 3) / 4),
                          (unsigned char)((col.b + grey * 3) / 4));
            }
            blend_pixel(c, x + xx, y + yy, scale_rgb(col, brightness, 100),
                        rounded_coverage(xx, yy, w, h, radius));
        }
    }
}

/* -------------------------------------------------------------------------- */
/* Background                                                                 */
/* -------------------------------------------------------------------------- */

static void draw_background(M12_ModernCanvas* c, const unsigned char* art) {
    if (!art) {
        fill_vgradient(c, 0, 0, c->w, c->h, COLOR_BG_TOP(), COLOR_BG_BOTTOM());
        return;
    }
    draw_picture_cover(c, art, M12_STARTUP_INTRO_WIDTH, M12_STARTUP_INTRO_HEIGHT,
                       0, 0, c->w, c->h, 0, 62, 0);
}

/* The backdrop does not move, so paint it once and copy it into each frame. */
static void draw_background_cached(M12_ModernCanvas* c) {
    static unsigned char* cachedRgba;
    static const unsigned char* cachedArt;
    static int cachedWidth;
    static int cachedHeight;
    const unsigned char* art = M12_StartupIntro_Background();
    const size_t byteCount = (size_t)c->w * (size_t)c->h * 4U;

    if (!cachedRgba || cachedArt != art ||
        cachedWidth != c->w || cachedHeight != c->h) {
        unsigned char* replacement = (unsigned char*)realloc(cachedRgba, byteCount);
        M12_ModernCanvas background;
        if (!replacement) {
            draw_background(c, art);
            return;
        }
        cachedRgba = replacement;
        cachedArt = art;
        cachedWidth = c->w;
        cachedHeight = c->h;
        background.rgba = cachedRgba;
        background.w = c->w;
        background.h = c->h;
        draw_background(&background, art);
    }
    memcpy(c->rgba, cachedRgba, byteCount);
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
    int box;            /* height of the line at 100 % interface scale */
    int cap;            /* capital height in pixels for the embedded faces */
    M12_TextFace face;
    M12_RGB color;
    M12_RGB shadowColor;
} ModernTextStyle;

enum { TEXT_MIN_CAP = 9 };

/* The bitmap scales are 7 pixels per step. The smallest step is raised a
 * little, because the smooth faces are too thin to read at 7. */
static int cap_for_scale(int scale) {
    static const int caps[] = {10, 10, 14, 20, 26, 32};
    if (scale < 0) scale = 0;
    return scale <= 5 ? caps[scale] : 32 + (scale - 5) * 7;
}

static ModernTextStyle text_style_make(int scale, M12_RGB color, int shadow) {
    ModernTextStyle s;
    int baseScale = scale < 1 ? 1 : scale;
    s.scale = baseScale + M11_UIScale_GetFontScale() - 1;
    s.box = baseScale * 7;
    s.cap = cap_for_scale(s.scale);
    s.face = baseScale >= 3 ? M12_TEXT_FACE_TITLE : M12_TEXT_FACE_TEXT;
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
    if (M12_MenuText_Measure(st->face, st->cap, s, &w)) return w;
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
    if (!s || !s[0]) return;
    {
        const unsigned char ink[3] = {st->color.r, st->color.g, st->color.b};
        const unsigned char dark[3] = {st->shadowColor.r, st->shadowColor.g,
                                       st->shadowColor.b};
        /* Larger interface scales grow around the middle of the line, so that
         * text stays centred in its row. */
        const int top = y + (st->box - st->cap) / 2;
        if (st->shadow > 0) {
            (void)M12_MenuText_Draw(c->rgba, c->w, c->h, x + 1, top + st->shadow,
                                    st->face, st->cap, s, dark, dark, 200);
        }
        if (M12_MenuText_Draw(c->rgba, c->w, c->h, x, top, st->face, st->cap, s,
                              ink, ink, 255)) {
            return;
        }
    }
    int cursor = x;
    const char* p = s;
    y += (st->box - st->scale * 7) / 2;
    while (*p != '\0') {
        unsigned int cp = utf8_next_codepoint(&p);
        if (cp < 0x80U) {
            const ModernGlyph* g = find_glyph((char)cp);
            draw_glyph(c, cursor, y, g, st);
            cursor += glyph_width_px(st->scale, st->tracking);
        } else {
            const M12_UnicodeGlyph* glyph = M12_FindUnicodeGlyph(cp);
            /* These letters are taller than the seven rows of the plain ones. */
            const int taller = (glyph ? (int)glyph->height : 10) - 7;
            draw_unicode_glyph(c, cursor,
                               y - (taller > 0 ? taller * st->scale / 2 : 0), cp,
                               st);
            cursor += ((glyph ? (int)glyph->width : 8) + st->tracking) * st->scale;
        }
    }
}

static void draw_text_centered(M12_ModernCanvas* c, int cx, int y,
                               const char* s, const ModernTextStyle* st) {
    int w = text_width_px(s, st);
    draw_text(c, cx - w / 2, y, s, st);
}

/* Make text no wider than maxW: first with smaller letters, then by cutting
 * out its middle. style is changed to the size that fits. */
static void fit_text(const char* s, ModernTextStyle* style, int maxW,
                     char* fitted, size_t fittedSize) {
    size_t sourceLen;
    size_t targetLen;
    int width = 0;
    if (!s) s = "";
    sourceLen = strlen(s);
    if (sourceLen >= fittedSize) sourceLen = fittedSize - 1U;
    sourceLen = utf8_prefix_boundary(s, sourceLen);
    memcpy(fitted, s, sourceLen);
    fitted[sourceLen] = '\0';
    if (M12_MenuText_Measure(style->face, style->cap, fitted, &width)) {
        while (style->cap > TEXT_MIN_CAP && text_width_px(fitted, style) > maxW) {
            --style->cap;
        }
    } else {
        while (style->scale > 1 && text_width_px(fitted, style) > maxW) {
            --style->scale;
        }
    }
    if (text_width_px(fitted, style) <= maxW) return;
    targetLen = sourceLen;
    while (targetLen > 8U) {
        size_t front = utf8_prefix_boundary(s, (targetLen - 3U) / 2U);
        size_t back = targetLen - 3U - front;
        size_t suffixStart = utf8_suffix_start(s, back);
        snprintf(fitted, fittedSize, "%.*s...%s", (int)front, s, s + suffixStart);
        if (text_width_px(fitted, style) <= maxW) return;
        --targetLen;
    }
    snprintf(fitted, fittedSize, "...");
}

static void draw_text_centered_fit(M12_ModernCanvas* c, int cx, int y,
                                   const char* s,
                                   const ModernTextStyle* st,
                                   int maxW) {
    char fitted[256];
    ModernTextStyle style;
    if (!c || !st || maxW <= 0) return;
    style = *st;
    fit_text(s, &style, maxW, fitted, sizeof(fitted));
    draw_text_centered(c, cx, y, fitted, &style);
}

static void draw_text_fit(M12_ModernCanvas* c, int x, int y, const char* s,
                          const ModernTextStyle* st, int maxW) {
    char fitted[256];
    ModernTextStyle style;
    if (!c || !st || maxW <= 0) return;
    style = *st;
    fit_text(s, &style, maxW, fitted, sizeof(fitted));
    draw_text(c, x, y, fitted, &style);
}

/* Split text into at most maxLines lines at its spaces. Returns the number of
 * lines; the last one holds whatever is left and may still need fitting. */
static int wrap_text(const char* s, const ModernTextStyle* st, int maxW,
                     char lines[][96], int maxLines) {
    int count = 0;
    while (s && *s && count < maxLines) {
        size_t taken = 0U;
        size_t length = strlen(s);
        if (length >= 96U) length = utf8_prefix_boundary(s, 95U);
        if (count + 1 < maxLines) {
            for (size_t i = 1U; i <= length; ++i) {
                if (s[i] != ' ' && s[i] != '\0') continue;
                memcpy(lines[count], s, i);
                lines[count][i] = '\0';
                if (taken > 0U && text_width_px(lines[count], st) > maxW) break;
                taken = i;
            }
        }
        if (taken == 0U) taken = length;
        memcpy(lines[count], s, taken);
        lines[count][taken] = '\0';
        ++count;
        s += taken;
        while (*s == ' ') ++s;
    }
    return count;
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
    {
        const unsigned char ink[3] = {color.r, color.g, color.b};
        int cap = size * 73 / 100;
        while (cap >= 7 && M12_MenuText_Measure(M12_TEXT_FACE_TEXT, cap, text,
                                                &measuredWidth)) {
            if (measuredWidth <= maxWidth) {
                return M12_MenuText_Draw(c->rgba, c->w, c->h,
                                         cx - measuredWidth / 2, y + size / 4,
                                         M12_TEXT_FACE_TEXT, cap, text, ink, ink,
                                         255);
            }
            --cap;
        }
    }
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
    {
        const unsigned char a[3] = {top.r, top.g, top.b};
        const unsigned char b[3] = {bot.r, bot.g, bot.b};
        ModernTextStyle dark = sh;
        int width = 0;
        if (M12_MenuText_Measure(sh.face, sh.cap, s, &width)) {
            draw_text(c, x + 2, y + 3, s, &dark);
            (void)M12_MenuText_Draw(c->rgba, c->w, c->h, x,
                                    y + (sh.box - sh.cap) / 2, sh.face,
                                    sh.cap, s, a, b, 255);
            return;
        }
    }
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

/* The one button shape used for every launcher button. */
static void draw_button(M12_ModernCanvas* c, int x, int y, int w, int h,
                        const char* label, int scale, int selected, int boost) {
    ModernTextStyle text = text_style_make(
        scale, selected ? COLOR_ACCENT_HI() : COLOR_TEXT(), 1);
    text.face = M12_TEXT_FACE_STRONG;
    fill_rounded_rect(c, x, y, w, h, 10,
                      selected ? COLOR_ROW_SELECTED() : COLOR_ROW_FILL());
    if (selected) {
        draw_focus_ring(c, x, y, w, h, 10, COLOR_ACCENT(), boost);
    } else {
        stroke_rounded_rect(c, x, y, w, h, 10, COLOR_PANEL_EDGE());
    }
    draw_text_centered_fit(c, x + w / 2, y + (h - text.box) / 2, label,
                           &text, w - 24);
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
    /* The flag stands where the code would be. */
    snprintf(value, sizeof(value), "%s", name);
    draw_setting_row(c, x, y, w, modern_tr(state, "LANGUAGE"), value, selected);
    draw_language_flag(c, x + (w * 55) / 100 + 34, y + 12, 39, 26, code);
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
    draw_panel(c, x, y, panelW, panelH, COLOR_PANEL_FILL(), COLOR_ACCENT(), 12);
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
        M12_RGB fill = active ? COLOR_ROW_SELECTED() : COLOR_ROW_FILL();
        M12_RGB edge = active ? COLOR_ACCENT_HI() : COLOR_PANEL_EDGE();
        if (!code) code = "EN";
        if (!name) name = "ENGLISH";
        if (strcmp(code, name) == 0) snprintf(label, sizeof(label), "%s", name);
        else snprintf(label, sizeof(label), "%s  %s", code, name);
        fill_rounded_rect(c, ix, iy, itemW, itemH, 8, fill);
        stroke_rounded_rect(c, ix, iy, itemW, itemH, 8, edge);
        draw_language_flag(c, ix + 10, iy + 8, 36, 24, code);
        ModernTextStyle t = text_style_make(2, active ? COLOR_ACCENT_HI() : COLOR_TEXT(), 0);
        draw_text_fit(c, ix + 58, iy + 14, label, &t, itemW - 70);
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

static const char* game_description(const char* id) {
    if (!id) return "";
    if (strcmp(id, "dm1") == 0) {
        return _("Four champions, one dungeon, and Lord Chaos at the bottom.");
    }
    if (strcmp(id, "csb") == 0) {
        return _("Lord Chaos returns with a harder dungeon for seasoned champions.");
    }
    if (strcmp(id, "dm2") == 0) {
        return _("Skullkeep adds open country, shops and changing weather.");
    }
    if (strcmp(id, "nexus") == 0) {
        return _("Dungeon Master in full 3D, made for the Sega Saturn.");
    }
    if (strcmp(id, "theron") == 0) {
        return _("Theron's quest through seven dungeons, made for the PC Engine CD.");
    }
    return "";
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

/* A card keeps its picture, shade and icon between frames, so they are painted
 * once and copied after that. key says what the picture shows. */
typedef struct {
    unsigned char* rgba;
    const void* backdrop;
    unsigned int key;
    int canvasW, canvasH, x, y, w, h;
} M12_CardSurface;

enum { M12_CARD_SURFACE_COUNT = 9 };
static M12_CardSurface g_cardSurfaces[M12_CARD_SURFACE_COUNT];

static int card_surface_fits(const M12_ModernCanvas* c, int slot,
                             int x, int y, int w, int h) {
    return slot >= 0 && slot < M12_CARD_SURFACE_COUNT && x >= 0 && y >= 0 &&
           w > 0 && h > 0 && x + w <= c->w && y + h <= c->h;
}

static int card_surface_restore(M12_ModernCanvas* c, int slot, unsigned int key,
                                int x, int y, int w, int h) {
    const M12_CardSurface* surface;
    if (!card_surface_fits(c, slot, x, y, w, h)) return 0;
    surface = &g_cardSurfaces[slot];
    if (!surface->rgba || surface->key != key ||
        surface->backdrop != M12_StartupIntro_Background() ||
        surface->canvasW != c->w || surface->canvasH != c->h ||
        surface->x != x || surface->y != y || surface->w != w || surface->h != h) {
        return 0;
    }
    for (int row = 0; row < h; ++row) {
        memcpy(c->rgba + ((size_t)(y + row) * (size_t)c->w + (size_t)x) * 4U,
               surface->rgba + (size_t)row * (size_t)w * 4U, (size_t)w * 4U);
    }
    return 1;
}

static void card_surface_keep(const M12_ModernCanvas* c, int slot,
                              unsigned int key, int x, int y, int w, int h) {
    M12_CardSurface* surface;
    unsigned char* pixels;
    if (!card_surface_fits(c, slot, x, y, w, h)) return;
    surface = &g_cardSurfaces[slot];
    pixels = (unsigned char*)realloc(surface->rgba, (size_t)w * (size_t)h * 4U);
    if (!pixels) return;
    for (int row = 0; row < h; ++row) {
        memcpy(pixels + (size_t)row * (size_t)w * 4U,
               c->rgba + ((size_t)(y + row) * (size_t)c->w + (size_t)x) * 4U,
               (size_t)w * 4U);
    }
    surface->rgba = pixels;
    surface->backdrop = M12_StartupIntro_Background();
    surface->key = key;
    surface->canvasW = c->w;
    surface->canvasH = c->h;
    surface->x = x;
    surface->y = y;
    surface->w = w;
    surface->h = h;
}

static void draw_tall_firestaff_rail(M12_ModernCanvas* c, const M12_StartupMenuState* state,
                                     int x, int y, int w, int h) {
    const unsigned int tick = state ? state->frameTick : 0U;
    const int cx = x + w / 2;

    if (!card_surface_restore(c, 8, 0U, x, y, w, h)) {
        draw_panel(c, x, y, w, h, COLOR_PANEL_FILL(), COLOR_PANEL_EDGE(), 18);
        draw_picture_cover(c, g_m12FirestaffRailRgb, M12_FIRESTAFF_RAIL_WIDTH,
                           M12_FIRESTAFF_RAIL_HEIGHT, x + 1, y + 1, w - 2, h - 2,
                           17, 100, 0);
        card_surface_keep(c, 8, 0U, x, y, w, h);
    }

    /* Sparks rise from the staff's flame and fade out. */
    for (int i = 0; i < 22; ++i) {
        const int life = 150 + (i * 37) % 90;
        const int age = (int)((tick + (unsigned int)(i * 53)) % (unsigned int)life);
        const int sway = (int)((tick / 3U + (unsigned int)(i * 29)) % 24U);
        const int px = cx - 44 + (i * 47) % 88 + (sway > 12 ? 24 - sway : sway) / 2;
        const int py = y + 262 - age;
        const int alpha = 190 - age * 190 / life;
        if (py < y + 92) continue;
        blend_pixel(c, px, py, rgb(255, 196, 96), alpha);
        blend_pixel(c, px + 1, py, rgb(255, 148, 50), alpha / 2);
        blend_pixel(c, px, py + 1, rgb(255, 148, 50), alpha / 2);
    }

    {
        const int scale = 5;
        const char* label = "FIRESTAFF";
        ModernTextStyle probe = text_style_make(scale, COLOR_ACCENT_HI(), 0);
        while (probe.cap > TEXT_MIN_CAP && text_width_px(label, &probe) > w - 40) {
            --probe.cap;
        }
        draw_text_gradient(c, cx - text_width_px(label, &probe) / 2, y + 34, label,
                           scale, rgb(255, 238, 166), rgb(226, 118, 42),
                           COLOR_SHADOW());
    }
    {
        ModernTextStyle link = text_style_make(1, COLOR_TEXT_FAINT(), 1);
        draw_text_centered_fit(c, cx, y + h - 32, "github.com/yeager/firestaff",
                               &link, w - 40);
    }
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

int M12_ModernMenu_LoadPlatformArt(const char* path) {
    return m12_load_platform_atlas_file(path);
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
    unsigned char cellRgb[M12_PLATFORM_ATLAS_CELL_WIDTH *
                          M12_PLATFORM_ATLAS_CELL_HEIGHT * 3];
    /* Every picture has a thin dark frame of its own; leave that out. */
    const int frame = 3;
    const int cellW = M12_PLATFORM_ATLAS_CELL_WIDTH - 2 * frame;
    const int cellH = M12_PLATFORM_ATLAS_CELL_HEIGHT - 2 * frame;
    int draw_w, draw_h, dst_x, dst_y;
    if (!c || !atlas || cell < 0 || w <= 0 || h <= 0) return;
    /* Copy the cell so that smoothing never mixes in its neighbours. */
    for (int row = 0; row < cellH; ++row) {
        memcpy(cellRgb + (size_t)row * (size_t)cellW * 3U,
               atlas + (((size_t)((cell / 3) * M12_PLATFORM_ATLAS_CELL_HEIGHT +
                                  frame + row) * M12_PLATFORM_ATLAS_WIDTH +
                         (size_t)((cell % 3) * M12_PLATFORM_ATLAS_CELL_WIDTH +
                                  frame)) * 3U),
               (size_t)cellW * 3U);
    }
    draw_w = w;
    draw_h = draw_w * cellH / cellW;
    if (draw_h > h) {
        draw_h = h;
        draw_w = draw_h * cellW / cellH;
    }
    dst_x = x + (w - draw_w) / 2;
    dst_y = y + (h - draw_h) / 2;
    for (int yy = 0; yy < draw_h; ++yy) {
        for (int xx = 0; xx < draw_w; ++xx) {
            M12_RGB color = sample_rgb(cellRgb, cellW, cellH,
                                       (2 * xx + 1) * cellW * 128 / draw_w - 128,
                                       (2 * yy + 1) * cellH * 128 / draw_h - 128);
            int light = color.r;
            if (color.g > light) light = color.g;
            if (color.b > light) light = color.b;
            /* The atlas is photographed against near-black.  Let the menu
             * card's own surface show through that backing instead. */
            if (light <= 20) continue;
            if (disabled) color = muted_rgb(color);
            blend_pixel(c, dst_x + xx, dst_y + yy, color,
                        light >= 44 ? 255 : (light - 20) * 255 / 24);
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

/* A soft light from the top of a card that has no full-size picture. */
static void draw_card_glow(M12_ModernCanvas* c, int x, int y, int w, int h,
                           M12_RGB light, int brightness) {
    const int reach = (w * w + h * h) / 3;
    for (int yy = 0; yy < h; ++yy) {
        for (int xx = 0; xx < w; ++xx) {
            const int dx = xx - w / 2;
            const int dy = yy - h * 2 / 5;
            const int d = dx * dx + dy * dy;
            if (d >= reach) continue;
            blend_pixel(c, x + xx, y + yy, light,
                        (reach - d) / (reach / 128) * brightness / 100 *
                            rounded_coverage(xx, yy, w, h, 14) / 255);
        }
    }
}

/* Fill a game's card with its picture. Nexus and Theron's Quest have no launcher
 * picture of their own, so their cards show the console they were made for. */
static void draw_card_art(M12_ModernCanvas* c,
                          const M12_StartupMenuState* state,
                          const char* gameId,
                          int slotIdx,
                          int x, int y, int w, int h,
                          int brightness,
                          int greyed) {
    const M12_GeneratedCardArt* generated = generated_card_art_for_game(gameId);
    fill_rounded_rect(c, x, y, w, h, 14, COLOR_ROW_FILL());
    if (generated) {
        draw_picture_cover(c, generated->rgb, generated->width, generated->height,
                           x, y, w, h, 14, brightness, greyed);
        return;
    } else if (slotIdx == 3) {
        /* TITLE.CG is a Saturn character-generator atlas, not card art. Nothing
         * from the game is shown here until its real placement is captured. */
        draw_card_glow(c, x, y, w, h, rgb(92, 66, 148), brightness);
        draw_platform_card_art(c, M12_ARCH_SATURN, x + 18, y + 40, w - 36,
                               h - 190, greyed);
        if (!m12_platform_atlas()) {
            ModernTextStyle locked = text_style_make(2, COLOR_TEXT_DIM(), 1);
            draw_text_centered_fit(c, x + w / 2, y + h / 3,
                                   modern_tr(state, "CAPTURE LOCKED"), &locked,
                                   w - 32);
        }
    } else if (slotIdx == 4) {
        draw_card_glow(c, x, y, w, h, rgb(44, 110, 96), brightness);
        draw_platform_card_art(c, M12_ARCH_PCE, x + 18, y + 40, w - 36, h - 190,
                               greyed);
    }
}

/* -------------------------------------------------------------------------- */
/* Card drawing                                                               */
/* -------------------------------------------------------------------------- */

/* Pulse animation driven by state->frameTick. Returns a 0..255 modulation
 * factor that oscillates gently; used for selection glow breathing. */
static int pulse_modulation(unsigned int frameTick) {
    /* Triangle wave over a ~60-frame period. 0 at base, peaks at +80. */
    unsigned int phase = frameTick % 60U;
    int amp = (int)phase;
    if (amp > 30) amp = 60 - amp;
    return amp;
}

/* Darken the lower part of a card so that text stays readable on a picture. */
static void draw_card_shade(M12_ModernCanvas* c, int x, int y, int w, int h) {
    const int start = h * 45 / 100;
    for (int yy = start; yy < h; ++yy) {
        const int t = (yy - start) * 255 / (h - start);
        const int alpha = t * 2 > 235 ? 235 : t * 2;
        for (int xx = 0; xx < w; ++xx) {
            blend_pixel(c, x + xx, y + yy, rgb(8, 6, 6),
                        alpha * rounded_coverage(xx, yy, w, h, 14) / 255);
        }
    }
}

/* Split a title over at most three lines of even length, so that no short word
 * such as "II" ends up alone. A dash that separates two halves becomes the line
 * break itself. */
static int wrap_title(const char* text, const ModernTextStyle* st, int maxW,
                      char lines[][96]) {
    static const char dash[] = " \xE2\x80\x94 ";
    const char* cut = strstr(text, dash);
    int best = maxW;
    int count;
    if (cut && (size_t)(cut - text) < 96U &&
        text_width_px(text, st) > maxW) {
        char half[96];
        memcpy(half, text, (size_t)(cut - text));
        half[cut - text] = '\0';
        count = wrap_text(half, st, maxW, lines, 2);
        return count + wrap_text(cut + sizeof(dash) - 1U, st, maxW,
                                 lines + count, 3 - count);
    }
    count = wrap_text(text, st, maxW, lines, 3);
    if (count < 2) return count;
    for (int width = maxW - 8; width > maxW / 3; width -= 8) {
        int fits = wrap_text(text, st, width, lines, 3) == count;
        for (int i = 0; fits && i < count; ++i) {
            fits = text_width_px(lines[i], st) <= width;
        }
        if (!fits) break;
        best = width;
    }
    return wrap_text(text, st, best, lines, 3);
}

/* The card title sits at the bottom of every card, on up to three lines. */
static void draw_card_title(M12_ModernCanvas* c, const char* text, int x, int y,
                           int w, int bottom, int selected) {
    char lines[3][96];
    ModernTextStyle title = text_style_make(
        3, selected ? COLOR_ACCENT_HI() : COLOR_TEXT(), 2);
    const int pitch = title.scale * 7 + 11;
    int count;
    int top;
    count = wrap_title(text, &title, w - 40, lines);
    top = bottom - count * pitch;
    if (top < y + 20) top = y + 20;
    for (int i = 0; i < count; ++i) {
        draw_text_fit(c, x + 20, top + i * pitch, lines[i], &title, w - 40);
    }
}

static void draw_card_status(M12_ModernCanvas* c, int x, int y, int w,
                             const char* text, M12_RGB color) {
    ModernTextStyle style = text_style_make(2, color, 1);
    fill_rounded_rect(c, x, y + 2, 10, 10, 5, color);
    draw_text_fit(c, x + 20, y, text, &style, w - 20);
}

static void draw_floppy_icon(M12_ModernCanvas* c, int x, int y, int size) {
    const int u = size / 16;
    fill_rounded_rect(c, x, y, size, size, u, rgb(186, 146, 92));
    fill_rect(c, x + 4 * u, y, 8 * u, 6 * u, rgb(226, 218, 204));
    fill_rect(c, x + 9 * u, y + u, 2 * u, 4 * u, rgb(70, 54, 44));
    fill_rect(c, x + 2 * u, y + 8 * u, 12 * u, 8 * u, rgb(240, 232, 214));
    for (int i = 0; i < 3; ++i) {
        fill_rect(c, x + 4 * u, y + (10 + 2 * i) * u, 8 * u, u / 2 + 1,
                  rgb(150, 120, 92));
    }
}

static void draw_oracle_icon(M12_ModernCanvas* c, int x, int y, int size) {
    ModernTextStyle mark = text_style_make(5, rgb(44, 28, 20), 0);
    fill_rounded_rect(c, x, y, size, size, size / 2, rgb(96, 62, 34));
    fill_rounded_rect(c, x + 5, y + 5, size - 10, size - 10, size / 2,
                      COLOR_ACCENT());
    draw_text_centered(c, x + size / 2, y + (size - mark.box) / 2, "?",
                       &mark);
}

static void draw_card(M12_ModernCanvas* c,
                      const M12_StartupMenuState* state,
                      int slot,
                      int x, int y, int w, int h,
                      int selected) {
    const M12_MenuEntry* entry = &state->entries[slot];
    const int brightness = selected ? 112 : 82;
    const int boost = selected ? pulse_modulation(state->frameTick) : 0;
    const int textX = x + 20;
    const int textW = w - 40;
    const int lineY = y + h - 38;

    if (entry->kind == M12_MENU_ENTRY_SETTINGS) {
        static const char* const modes[] = {"V1", "V2.0", "V2.1", "V2.2"};
        ModernTextStyle line = text_style_make(2, COLOR_TEXT_DIM(), 1);
        ModernTextStyle thanks = text_style_make(1, COLOR_TEXT_FAINT(), 1);
        const int language = state->languageExplicit
            ? state->settings.languageIndex
            : M12_StartupMenu_GetLanguageCount() - 1;
        const char* name = M12_StartupMenu_GetLanguageName(language);
        int mode = state->settings.graphicsIndex;
        const unsigned int key = (unsigned int)brightness;
        if (mode < 0) mode = 0;
        if (mode > 3) mode = 3;
        if (!card_surface_restore(c, 7, key, x, y, w, h)) {
            fill_rounded_rect(c, x, y, w, h, 14, rgb(16, 12, 10));
            draw_picture_cover(c, g_m12ReadmeLogoRgb, M12_README_LOGO_WIDTH,
                               M12_README_LOGO_HEIGHT, x, y, w, w, 14,
                               brightness, 0);
            draw_card_shade(c, x, y, w, h);
            card_surface_keep(c, 7, key, x, y, w, h);
        }
        draw_card_title(c, modern_tr(state, "SETTINGS"), x, y, w, lineY - 110,
                        selected);
        draw_text_fit(c, textX, lineY - 100,
                      modern_tr(state, "DISPLAY  CONTROLS  AUDIO"), &line, textW);
        draw_language_flag(c, textX, lineY - 75, 36, 24, language_short(state));
        draw_text_fit(c, textX + 48, lineY - 70, name ? name : "ENGLISH", &line,
                      textW - 48 - 64);
        draw_text(c, x + w - 20 - text_width_px(modes[mode], &line), lineY - 70,
                  modes[mode], &line);
        draw_text_fit(c, textX, lineY - 32,
                      modern_tr(state, "THANKS TO CHRISTOPHE FONTANEL"), &thanks,
                      textW);
        draw_text_fit(c, textX, lineY - 12,
                      modern_tr(state, "AND THE PRESERVATION PROJECTS"), &thanks,
                      textW);
        draw_text_fit(c, textX, lineY + 8, modern_tr(state, "DANIEL NYLANDER"),
                      &thanks, textW);
    } else if (entry->kind == M12_MENU_ENTRY_GAME) {
        const int slotIdx = slot_for_game_id(entry->gameId);
        const M12_AssetVersionStatus* status = pick_status(state, slotIdx);
        M12_StartupLaunchGate gate = {0};
        const int hasGate = M12_StartupMenu_GetLaunchGate(state, slot, &gate) &&
                            gate.handled;
        const int found = entry->available && status && status->matched;
        const char* label = "READY";
        const char* detail = NULL;
        M12_RGB color = COLOR_OK();
        if (hasGate && !gate.canLaunch) {
            /* Say what the player can do something about. The gate's own labels
             * are kept for the cases that are not plain missing files. */
            color = COLOR_WARN();
            label = gate.blockedLabel ? gate.blockedLabel : gate.boot.statusLabel;
            if (!found && gate.boot.statusLabel &&
                strcmp(gate.boot.statusLabel, "DATA MISSING") == 0) {
                label = _("GAME DATA NOT FOUND");
            } else {
                detail = gate.blockedDetail;
            }
        } else if (!hasGate && !found) {
            color = COLOR_WARN();
            label = _("GAME DATA NOT FOUND");
        }
        {
            const int greyed = color.r != COLOR_OK().r;
            const unsigned int key =
                (unsigned int)brightness | (greyed ? 0x100U : 0U) |
                (m12_platform_atlas() ? 0x200U : 0U) |
                ((unsigned int)state->settings.languageIndex << 10);
            if (!card_surface_restore(c, slotIdx, key, x, y, w, h)) {
                draw_card_art(c, state, entry->gameId, slotIdx, x, y, w, h,
                              brightness, greyed);
                draw_card_shade(c, x, y, w, h);
                card_surface_keep(c, slotIdx, key, x, y, w, h);
            }
        }
        draw_card_title(c, modern_tr(state, entry->title), x, y, w,
                              detail ? lineY - 24 : lineY - 6, selected);
        draw_card_status(c, textX, detail ? lineY - 20 : lineY, textW,
                         modern_tr_optional(state, label), color);
        if (detail) {
            ModernTextStyle fineText = text_style_make(1, COLOR_TEXT_DIM(), 1);
            draw_text_fit(c, textX + 20, lineY + 6, modern_tr(state, detail),
                          &fineText, textW - 20);
        }
    } else {
        const int isOracle = entry->kind == M12_MENU_ENTRY_CSB_HINT_ORACLE;
        const char* line1 = isOracle ? _("Browse the CSB hint oracle")
                                     : _("Open the FM Towns utility disk");
        const char* line2 = isOracle ? _("Search hints and puzzle clues")
                                     : _("Manage CSB utility disk data");
        ModernTextStyle line = text_style_make(2, COLOR_TEXT_DIM(), 1);
        if (!card_surface_restore(c, 5 + isOracle, (unsigned int)brightness, x, y,
                                  w, h)) {
            draw_card_art(c, state, "csb", 1, x, y, w, h, brightness * 45 / 100, 0);
            draw_card_shade(c, x, y, w, h);
            if (isOracle) draw_oracle_icon(c, x + w / 2 - 48, y + 72, 96);
            else draw_floppy_icon(c, x + w / 2 - 48, y + 72, 96);
            card_surface_keep(c, 5 + isOracle, (unsigned int)brightness, x, y, w, h);
        }
        draw_card_title(c, modern_tr(state, entry->title), x, y, w,
                              lineY - 34, selected);
        draw_text_fit(c, textX, lineY - 26, modern_tr(state, line1), &line, textW);
        draw_text_fit(c, textX, lineY, modern_tr(state, line2), &line, textW);
    }

    if (selected) draw_focus_ring(c, x, y, w, h, 14, COLOR_ACCENT(), boost);
    else stroke_rounded_rect(c, x, y, w, h, 14, COLOR_PANEL_EDGE());
}

/* -------------------------------------------------------------------------- */
/* View drawing                                                               */
/* -------------------------------------------------------------------------- */

/* Top-left back button, visible on every non-main view. Coords must
 * match M12_HIT_BACK_* in menu_hit_m12.c. */
static void draw_back_button(M12_ModernCanvas* c,
                             const M12_StartupMenuState* state,
                             int highlight) {
    draw_button(c, 24, 120, 110, 44, modern_tr(state, "< BACK"), 2, highlight, 0);
}

/* View title, to the right of the back button. */
static void draw_view_title(M12_ModernCanvas* c, int y, const char* title,
                            const char* subtitle) {
    ModernTextStyle heading = text_style_make(4, COLOR_ACCENT(), 2);
    ModernTextStyle sub = text_style_make(2, COLOR_TEXT_DIM(), 1);
    draw_text_fit(c, 160, y, title, &heading, c->w - 160 - 96);
    if (subtitle) draw_text_fit(c, 160, y + 48, subtitle, &sub, c->w - 160 - 96);
}

/* One entry of the footer's key guide: the key on a small cap, then what it
 * does. action NULL ends the list. */
typedef struct {
    const char* key;
    const char* action;
} M12_KeyHint;

static int draw_key_hints(M12_ModernCanvas* c, const M12_StartupMenuState* state,
                          const M12_KeyHint* hints, int x, int y, int visible) {
    ModernTextStyle key = text_style_make(1, COLOR_TEXT(), 0);
    ModernTextStyle action = text_style_make(2, COLOR_TEXT_DIM(), 1);
    int cursor = x;
    key.face = M12_TEXT_FACE_STRONG;
    key.cap += 2;
    for (int i = 0; hints[i].action; ++i) {
        const char* label = modern_tr(state, hints[i].action);
        const int keyW = text_width_px(hints[i].key, &key) + 18;
        if (i > 0) cursor += 30;
        if (visible) {
            fill_rounded_rect(c, cursor, y - 7, keyW, 28, 6, COLOR_ROW_SELECTED());
            stroke_rounded_rect(c, cursor, y - 7, keyW, 28, 6, COLOR_PANEL_EDGE());
            draw_text(c, cursor + 9, y + 3, hints[i].key, &key);
            draw_text(c, cursor + keyW + 10, y, label, &action);
        }
        cursor += keyW + 10 + text_width_px(label, &action);
    }
    return cursor - x;
}

static void draw_footer(M12_ModernCanvas* c, const M12_StartupMenuState* state,
                        const M12_KeyHint* hints) {
    const int h = 48;
    const int y = c->h - h - 12;
    const char* code = language_short(state);
    const char* dir = M12_StartupMenu_GetVisibleDataDir(state);
    char version[32];
    char folder[320];
    ModernTextStyle t = text_style_make(2, COLOR_TEXT_DIM(), 1);
    int hintsW;
    int hintsX;
    fill_rounded_rect(c, 24, y, c->w - 48, h, 10, COLOR_PANEL_FILL());
    stroke_rounded_rect(c, 24, y, c->w - 48, h, 10, COLOR_PANEL_EDGE());
    snprintf(version, sizeof(version), "v%s", M12_Changelog_VersionString());
    draw_text(c, 48, y + 17, version, &t);

    hintsW = draw_key_hints(c, state, hints, 0, y + 17, 0);
    hintsX = (c->w - hintsW) / 2;
    (void)draw_key_hints(c, state, hints, hintsX, y + 17, 1);

    draw_language_flag(c, c->w - 48 - 36, y + 12, 36, 24, code);
    draw_text(c, c->w - 48 - 48 - text_width_px(code, &t), y + 17, code, &t);

    /* The folder keeps its own upper and lower case: on most systems that is
     * part of the path. */
    snprintf(folder, sizeof(folder), "%s  %s", modern_tr(state, "DATA DIR"),
             dir && dir[0] ? dir : modern_tr(state, "NONE"));
    {
        ModernTextStyle fineText = text_style_make(1, COLOR_TEXT_FAINT(), 1);
        draw_text_fit(c, 48, y - 24, folder, &fineText, c->w - 96);
    }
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

    fill_rounded_rect(c, panelX, panelY, panelW, panelH, 12, COLOR_PANEL_FILL());
    stroke_rounded_rect(c, panelX, panelY, panelW, panelH, 12, COLOR_PANEL_EDGE());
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
        int titleSize = c->w >= 960 ? 13 : 11;
        int titleW = (contentW - 12) / 2;
        int taskX = contentX + titleW + 12;
        int taskW = contentW - titleW - 12;
        int titleDrawn = draw_ttf_centered_fit(
            c, contentX + titleW / 2, panelY + 40, gameTitle,
            titleW, titleSize, COLOR_TEXT_DIM());
        if (!titleDrawn) {
            draw_text_centered_fit(c, contentX + titleW / 2,
                                   panelY + 40, gameTitle, &detail,
                                   titleW);
        }
        if (task && task[0]) {
            if (!draw_ttf_centered_fit(c, taskX + taskW / 2,
                                       panelY + 40, task, taskW,
                                       c->w >= 960 ? 12 : 10,
                                       COLOR_TEXT_DIM())) {
                ModernTextStyle taskStyle = text_style_make(
                    1, COLOR_TEXT_DIM(), 0);
                draw_text_centered_fit(c, taskX + taskW / 2,
                                       panelY + 40, task, &taskStyle,
                                       taskW);
            }
        }
    }
    barX = contentX;
    barY = panelY + 72;
    barW = contentW;
    fillW = (barW * percent) / 100;
    fill_rounded_rect(c, barX, barY, barW, 6, 3, rgb(58, 46, 38));
    if (fillW > 0) {
        fill_rounded_rect(c, barX, barY, fillW, 6, 3,
                          cancelRequested ? COLOR_WARN() : COLOR_ACCENT());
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
    fill_rect(&c, 0, 0, width, height, rgb(18, 14, 12));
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
    {
        const int pulse = pulse_modulation(state->frameTick);
        if (museumIndex >= 0) {
            const int selected = state->selectedIndex == museumIndex;
            draw_button(c, railX + 24, railY + railH - 106, railW - 48, 58,
                        M12_StartupMenu_Translate(state, "MUSEUM OF LORE"), 2,
                        selected, pulse);
        }
        if (state->quickResumeAvailable) {
            draw_button(c, railX + 24, railY + railH - 184, railW - 48, 58,
                        modern_tr(state, "CONTINUE"), 2,
                        state->selectedIndex == -1, pulse);
        }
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

}

static void draw_setting_row(M12_ModernCanvas* c, int x, int y, int w,
                             const char* label, const char* value,
                             int selected) {
    M12_RGB fill = selected ? COLOR_ROW_SELECTED() : COLOR_ROW_FILL();
    M12_RGB edge = selected ? COLOR_ACCENT() : COLOR_PANEL_EDGE();
    fill_rounded_rect(c, x, y, w, M12_MENU_ROW_MODERN_SETTINGS_HEIGHT, 10, fill);
    stroke_rounded_rect(c, x, y, w, M12_MENU_ROW_MODERN_SETTINGS_HEIGHT, 10, edge);
    ModernTextStyle L = text_style_make(2, selected ? COLOR_TEXT() : COLOR_TEXT_DIM(), 1);
    ModernTextStyle V = text_style_make(2, selected ? COLOR_ACCENT_HI() : COLOR_TEXT(), 1);
    const int valueStart = x + (w * 55) / 100;
    const int arrowW = 30;
    const int valueX = valueStart + arrowW;
    const int valueW = x + w - 20 - arrowW - valueX;
    ModernTextStyle arrow = text_style_make(2,
        selected ? COLOR_ACCENT_HI() : COLOR_TEXT_DIM(), 1);

    /* Keep every label/value inside its half of a two-column row. */
    draw_text_fit(c, x + 20, y + 18, label, &L, valueStart - x - 32);
    draw_text(c, valueStart + 4, y + 18, "<", &arrow);
    draw_text_centered_fit(c, valueX + valueW / 2, y + 18, value, &V, valueW);
    draw_text(c, x + w - 20 - 12, y + 18, ">", &arrow);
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
    tabText.face = M12_TEXT_FACE_STRONG;
    tabTextSel.face = M12_TEXT_FACE_STRONG;
    int active = state ? state->settingsTabIndex : M12_SETTINGS_TAB_GAME;
    for (int i = 0; i < M12_SETTINGS_TAB_COUNT; ++i) {
        int x = margin + i * tabW;
        int selected = (i == active);
        fill_rounded_rect(c, x, tabY, tabW - 8, tabH, 8,
                          selected ? COLOR_ROW_SELECTED() : COLOR_ROW_FILL());
        stroke_rounded_rect(c, x, tabY, tabW - 8, tabH, 8,
                            selected ? COLOR_ACCENT() : COLOR_PANEL_EDGE());
        draw_text_centered_fit(c, x + (tabW - 8) / 2, tabY + 10,
                               modern_settings_tab_label(state, i),
                               selected ? &tabTextSel : &tabText, tabW - 32);
    }
}

static void draw_settings_view(M12_ModernCanvas* c, const M12_StartupMenuState* state) {
    draw_back_button(c, state, 0);
    draw_modern_settings_tabs(c, state);
    draw_view_title(c, 128, modern_tr(state, "SETTINGS"),
                    M12_StartupMenu_Translate(
                        state, "CHANGES ARE PERSISTED IMMEDIATELY"));

    int panelX = 96;
    int panelY = 260;
    int panelW = c->w - 2 * panelX;
    int rowCount = 0;
    const int* rows = modern_settings_rows_for_tab(
        state ? state->settingsTabIndex : M12_SETTINGS_TAB_GAME, &rowCount);
    int panelH = 2 * 36 - (M12_MENU_ROW_MODERN_SETTINGS_PITCH -
                           M12_MENU_ROW_MODERN_SETTINGS_HEIGHT) +
                 (rowCount > 8 ? (rowCount + 1) / 2 : rowCount) *
                     M12_MENU_ROW_MODERN_SETTINGS_PITCH;
    draw_panel(c, panelX, panelY, panelW, panelH,
               COLOR_PANEL_FILL(), COLOR_PANEL_EDGE(), 18);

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
               COLOR_PANEL_FILL(), COLOR_PANEL_EDGE(), 16);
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
                              7, COLOR_ROW_SELECTED());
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
    draw_view_title(c, 128, modern_tr(state, "MUSEUM OF LORE"),
                    modern_tr(state,
                              "PRESERVATION NOTES, SERIES LORE, AND PROJECT CREDITS"));

    int panelX = 96;
    int panelY = 260;
    int panelW = c->w - 2 * panelX;
    int panelH = 400;
    draw_panel(c, panelX, panelY, panelW, panelH,
               COLOR_PANEL_FILL(), COLOR_PANEL_EDGE(), 18);

    int leftW = 330;
    ModernTextStyle label = text_style_make(1, COLOR_TEXT_FAINT(), 0);
    draw_text(c, panelX + 30, panelY + 28,
              modern_tr(state, "ARCHIVE SECTIONS"), &label);
    for (int i = 0; i < CAT_COUNT; ++i) {
        int y = panelY + 54 + i * 56;
        int selected = (i == cat);
        fill_rounded_rect(c, panelX + 24, y, leftW, 42, 10,
                          selected ? COLOR_ROW_SELECTED() : COLOR_ROW_FILL());
        stroke_rounded_rect(c, panelX + 24, y, leftW, 42, 10,
                            selected ? COLOR_ACCENT() : COLOR_PANEL_EDGE());
        ModernTextStyle row = text_style_make(2, selected ? COLOR_ACCENT_HI() : COLOR_TEXT_DIM(), 1);
        draw_text_fit(c, panelX + 42, y + 14,
                      modern_tr(state, g_modernMuseumCategories[i].title), &row,
                      leftW - 36);
    }

    int contentX = panelX + leftW + 70;
    int contentW = panelW - leftW - 100;
    ModernTextStyle title = text_style_make(3, COLOR_TEXT(), 2);
    draw_text_fit(c, contentX, panelY + 34,
                  modern_tr(state, section->title), &title, contentW - 140);
    ModernTextStyle subtitle = text_style_make(2, COLOR_ACCENT(), 1);
    draw_text_fit(c, contentX, panelY + 78,
                  modern_tr(state, section->subtitle), &subtitle, contentW);

    char pageLine[32];
    snprintf(pageLine, sizeof(pageLine), modern_tr(state, "PAGE %d/%d"),
             page + 1, section->pageCount);
    ModernTextStyle pageStyle = text_style_make(1, COLOR_TEXT_FAINT(), 0);
    draw_text(c, contentX + contentW - text_width_px(pageLine, &pageStyle),
              panelY + 40, pageLine, &pageStyle);

    for (int i = 0; i < 5; ++i) {
        ModernTextStyle line = text_style_make(i == 0 ? 2 : 2,
                                               i == 0 ? COLOR_TEXT() : COLOR_TEXT_DIM(),
                                               1);
        draw_text_fit(c, contentX, panelY + 140 + i * 40,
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
                                  M12_RGB accent,
                                  int pictureW) {
    const int textW = w - 32 - pictureW;
    const int centre = x + 16 + textW / 2;
    M12_RGB fill = active ? scale_rgb(accent, 78, 255) : COLOR_ROW_FILL();
    M12_RGB edge = active ? accent : COLOR_PANEL_EDGE();
    fill_rounded_rect(c, x, y, w, h, 14, fill);
    if (active) draw_focus_ring(c, x, y, w, h, 14, accent, 0);
    else stroke_rounded_rect(c, x, y, w, h, 14, edge);
    ModernTextStyle title = text_style_make(4, active ? COLOR_ACCENT_HI() : COLOR_TEXT(), 2);
    draw_text_centered_fit(c, centre, y + 24,
                           modern_tr(state, label), &title, textW);
    ModernTextStyle detail = text_style_make(2, active ? COLOR_TEXT() : COLOR_TEXT_DIM(), 1);
    draw_text_centered_fit(c, centre, y + 88,
                           modern_tr(state, line1), &detail, textW);
    draw_text_centered_fit(c, centre, y + 120,
                           modern_tr(state, line2), &detail, textW);
}

static void draw_info_tile(M12_ModernCanvas* c,
                           const M12_StartupMenuState* state,
                           int x, int y, int w, int h,
                           const char* label,
                           const char* value,
                           int selected,
                           int muted) {
    M12_RGB fill = selected ? COLOR_ROW_SELECTED() : COLOR_ROW_FILL();
    M12_RGB edge = selected ? COLOR_ACCENT() : COLOR_PANEL_EDGE();
    if (muted) {
        fill = rgb(26, 22, 20);
        edge = rgb(66, 56, 48);
    }
    fill_rounded_rect(c, x, y, w, h, 10, fill);
    stroke_rounded_rect(c, x, y, w, h, 10, edge);
    ModernTextStyle lab = text_style_make(1, muted ? COLOR_TEXT_FAINT() : COLOR_TEXT_DIM(), 0);
    ModernTextStyle val = text_style_make(2, muted ? COLOR_TEXT_FAINT() : (selected ? COLOR_ACCENT_HI() : COLOR_TEXT()), 1);
    label = modern_tr(state, label);
    value = modern_tr(state, value);
    draw_text_fit(c, x + 16, y + 12, label, &lab, w - 32);
    if (value && value[0] != '\0') {
        draw_text_fit(c, x + 16, y + h - 28, value, &val, w - 32);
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
    draw_text_fit(c, 160, 126, modern_tr(state, entry->title), &title, c->w - 256);
    if (stage == 0) {
        int platforms[M12_ARCH_COUNT];
        int count = M12_StartupMenu_GetPlatformCardArchitectures(
            entry->gameId, platforms);
        draw_text(c, 160, 178, modern_tr(state, "CHOOSE PLATFORM"), &sub);
        for (int i = 0; i < count; ++i) {
            int col = i % 3, row = i / 3;
            int x = rowX + col * (cardW + gap), y = rowY + row * (cardH + gap);
            int ready = M12_AssetStatus_GameAvailable(
                            &state->assetStatus, entry->gameId) &&
                        M12_AssetStatus_GameHasMatchedArchitecture(
                            &state->assetStatus, entry->gameId, platforms[i]);
            draw_mode_choice_card(c, state, x, y, cardW, cardH, M12_Architecture_Label(platforms[i]),
                                  ready ? _("GAME DATA VERIFIED") : _("GAME DATA NOT FOUND"),
                                  ready ? _("SELECT TO CONTINUE") : _("CANNOT START"), i == selected,
                                  ready ? COLOR_ACCENT() : rgb(150, 128, 104), 150);
            draw_platform_card_art(c, platforms[i], x + cardW - 166,
                                   y + (cardH - 150) / 2, 150, 150, !ready);
        }
        if (count == 0) {
            draw_text(c, 160, 260,
                      modern_tr(state, "NO SUPPORTED NATIVE PLATFORM"), &sub);
        }
    } else {
        static const char* const labels[] = {"ORIGINAL", "V2.1 UPSCALED", "CUSTOM"};
        static const char* const line1[] = {_("V1 PRESERVATION"), _("V2.X IMPROVEMENTS"), _("FINE-TUNE SETTINGS")};
        static const char* const line2[] = {_("START WITH ORIGINAL RULES"), _("START WITH MODERN PRESET"), _("OPEN DETAILED OPTIONS")};
        cardW = 480;
        rowX = 210;
        draw_text(c, 160, 178,
                  modern_tr(state, "CHOOSE PRESENTATION"), &sub);
        for (int i = 0; i < 3; ++i) {
            int x = rowX + i * (cardW + gap);
            draw_mode_choice_card(c, state, x, rowY, cardW, cardH, labels[i], line1[i], line2[i],
                                  i == selected, COLOR_ACCENT(), 0);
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
              modern_tr_optional(state, game_description(entry->gameId)), &sub);

    int panelX = 96;
    int panelY = 190;
    int panelW = c->w - 2 * panelX;
    int panelH = 780;
    draw_panel(c, panelX, panelY, panelW, panelH,
               COLOR_PANEL_FILL(), COLOR_PANEL_EDGE(), 18);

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
                          _("SOURCE-FAITHFUL RULES"),
                          _("LOCKED DISPLAY PARITY"),
                          isV1, COLOR_ACCENT(), 0);
    draw_mode_choice_card(c, state, rowX + choiceW + choiceGap, choiceY, choiceW, choiceH,
                          "CUSTOM",
                          _("ENHANCED GRAPHICS"),
                          _("ADJUSTABLE DISPLAY"),
                          isCustom, COLOR_ACCENT(), 0);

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
                       opts->architectureIndex == M12_ARCH_AUTO
                           ? _("AUTO")
                           : M12_Architecture_Label(opts->architectureIndex),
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
        draw_info_tile(c, state, x0 + 2 * (tileW + tileGap), y0, tileW, tileH, _("SPEED HOTKEYS"), hotkeysLabel,
                       0, !opts->cheatsEnabled);
        draw_info_tile(c, state, x0 + 3 * (tileW + tileGap), y0, tileW, tileH, "QUICK RESUME",
                       state->settings.quickResumeEnabled ? "ON" : "OFF", 0, 0);

        y0 += tileH + tileGap;
        draw_info_tile(c, state, x0 + 0 * (tileW + tileGap), y0, tileW, tileH, _("ASPECT"), M12_AspectRatio_Label(opts->aspectRatio),
                       sel == M12_GAME_OPT_ROW_ASPECT, isV1);
        draw_info_tile(c, state, x0 + 1 * (tileW + tileGap), y0, tileW, tileH, "RESOLUTION", M12_Resolution_Label(opts->resolution),
                       sel == M12_GAME_OPT_ROW_RESOLUTION, isV1);
        draw_info_tile(c, state, x0 + 2 * (tileW + tileGap), y0, tileW, tileH, "RENDERER", renderer[rendererIdx],
                       0, 0);
        draw_info_tile(c, state, x0 + 3 * (tileW + tileGap), y0, tileW, tileH, _("WINDOW"), windows[windowIdx],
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
            draw_info_tile(c, state, x0 + 0 * (tileW + tileGap), y0, tileW, tileH, _("AMBIENT"), amb, 0, 0);
            draw_info_tile(c, state, x0 + 1 * (tileW + tileGap), y0, tileW, tileH, "UI SCALE", ui, 0, 0);
            draw_info_tile(c, state, x0 + 2 * (tileW + tileGap), y0, tileW, tileH, _("STREAMER"),
                           state->settings.streamerMode ? "ON" : "OFF", 0, 0);
            draw_info_tile(c, state, x0 + 3 * (tileW + tileGap), y0, tileW, tileH, "CUSTOM MUSIC",
                           state->settings.customMusicPath[0] ? _("SET") : _("NONE"), 0, 0);
        }

        y0 += tileH + tileGap;
        draw_info_tile(c, state, x0 + 0 * (tileW + tileGap), y0, tileW, tileH, "DATA",
                       selectedVersionHasData ? _("VERIFIED") : _("MISSING"), 0,
                       selectedVersionHasData ? 0 : 1);
        draw_info_tile(c, state, x0 + 1 * (tileW + tileGap), y0, tileW, tileH, "SCREENSHOTS",
                       state->settings.screenshotPath[0] ? "CUSTOM" : _("DEFAULT"), 0, 0);
        draw_info_tile(c, state, x0 + 2 * (tileW + tileGap), y0, tileW, tileH, "AUDIO",
                       state->settings.audioMuted ? _("MUTED") : "ON", 0, 0);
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
        draw_button(c, btnX, btnY, btnW, btnH, modern_tr(state, "LAUNCH >"), 3,
                    highlight, boost);
    }
}

static void draw_save_browser_view(M12_ModernCanvas* c,
                                   const M12_StartupMenuState* state) {
    const M12_SaveBrowserState* saves = &state->saveBrowser;
    const int rowW = M12_MENU_MODERN_SAVES_W;
    const int panelH = 72 + M12_MENU_MODERN_SAVES_ROWS *
                                M12_MENU_MODERN_SAVES_PITCH;
    draw_back_button(c, state, 0);
    draw_view_title(c, 100, modern_tr(state, "SAVE BROWSER"), NULL);
    {
        /* Which keys work depends on the selected save. */
        ModernTextStyle keys = text_style_make(2, COLOR_TEXT_DIM(), 1);
        draw_text_fit(c, 160, 148, M12_StartupMenu_SaveBrowserFooterText(state),
                      &keys, c->w - 256);
    }
    draw_panel(c, 96, M12_MENU_MODERN_SAVES_Y - 36, c->w - 192, panelH,
               COLOR_PANEL_FILL(), COLOR_PANEL_EDGE(), 18);
    for (int i = 0; i < M12_MENU_MODERN_SAVES_ROWS; ++i) {
        const int index = saves->scrollOffset + i;
        const int y = M12_MENU_MODERN_SAVES_Y + i * M12_MENU_MODERN_SAVES_PITCH;
        const int selected = index == saves->selectedIndex;
        const M12_SaveBrowserEntry* entry;
        ModernTextStyle name = text_style_make(
            2, selected ? COLOR_ACCENT_HI() : COLOR_TEXT(), 1);
        ModernTextStyle party = text_style_make(2, COLOR_TEXT_DIM(), 1);
        if (index < 0 || index >= saves->entryCount) break;
        entry = &saves->entries[index];
        fill_rounded_rect(c, M12_MENU_MODERN_SAVES_X, y, rowW,
                          M12_MENU_MODERN_SAVES_ROW_H, 10,
                          selected ? COLOR_ROW_SELECTED() : COLOR_ROW_FILL());
        stroke_rounded_rect(c, M12_MENU_MODERN_SAVES_X, y, rowW,
                            M12_MENU_MODERN_SAVES_ROW_H, 10,
                            selected ? COLOR_ACCENT() : COLOR_PANEL_EDGE());
        draw_text_fit(c, M12_MENU_MODERN_SAVES_X + 20, y + 18,
                      entry->label[0] ? entry->label : entry->filename, &name,
                      rowW * 3 / 5 - 40);
        draw_text_fit(c, M12_MENU_MODERN_SAVES_X + rowW * 3 / 5, y + 18,
                      entry->champions, &party, rowW * 2 / 5 - 20);
    }
    if (saves->entryCount <= 0) {
        ModernTextStyle empty = text_style_make(3, COLOR_TEXT_DIM(), 1);
        draw_text_centered_fit(c, c->w / 2, M12_MENU_MODERN_SAVES_Y + panelH / 2 - 60,
                               modern_tr(state, "NO SAVES FOUND"), &empty, rowW);
    }
}

static void draw_changelog_view(M12_ModernCanvas* c,
                                const M12_StartupMenuState* state) {
    const int count = M12_Changelog_LineCount();
    const int first = state->changelog.scrollOffset;
    char version[48];
    char position[32];
    ModernTextStyle line = text_style_make(2, COLOR_TEXT(), 1);
    ModernTextStyle place = text_style_make(2, COLOR_TEXT_DIM(), 1);
    snprintf(version, sizeof(version), "v%s", M12_Changelog_VersionString());
    snprintf(position, sizeof(position), "%d / %d", count > 0 ? first + 1 : 0, count);
    draw_back_button(c, state, 0);
    draw_view_title(c, 126, modern_tr(state, "CHANGELOG"), version);
    draw_panel(c, 96, 260, c->w - 192, 72 + M12_CHANGELOG_VISIBLE_LINES * 40,
               COLOR_PANEL_FILL(), COLOR_PANEL_EDGE(), 18);
    for (int i = 0; i < M12_CHANGELOG_VISIBLE_LINES && first + i < count; ++i) {
        const char* text = M12_Changelog_GetLine(first + i);
        if (!text) break;
        draw_text_fit(c, 132, 296 + i * 40, text, &line, c->w - 264 - 140);
    }
    draw_text(c, c->w - 132 - text_width_px(position, &place), 296, position,
              &place);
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
               COLOR_PANEL_FILL(), COLOR_ACCENT(), 24);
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
                      12, COLOR_ROW_FILL());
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
                   COLOR_PANEL_FILL(), COLOR_ACCENT(), 20);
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
            fill_rounded_rect(c, barX, barY, barW, barH, 7, rgb(48, 38, 33));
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
    draw_background_cached(&c);

    static const M12_KeyHint mainHints[] = {
        {"\xE2\x86\x91 \xE2\x86\x93", _("MOVE")}, {"ENTER", _("SELECT")}, {"ESC", _("QUIT")},
        {NULL, NULL}};
    static const M12_KeyHint extrasHints[] = {
        {"\xE2\x86\x91 \xE2\x86\x93", _("MOVE")}, {"ENTER", _("SELECT")}, {"ESC", _("BACK")},
        {NULL, NULL}};
    static const M12_KeyHint settingsHints[] = {
        {"\xE2\x86\x91 \xE2\x86\x93", _("MOVE")}, {"\xE2\x86\x90 \xE2\x86\x92", _("SWITCH TAB")},
        {"ENTER", _("CHANGE")}, {"ESC", _("BACK")}, {NULL, NULL}};
    static const M12_KeyHint cardHints[] = {
        {"\xE2\x86\x90 \xE2\x86\x92", _("MOVE")}, {"ENTER", _("SELECT")}, {"ESC", _("BACK")},
        {NULL, NULL}};
    static const M12_KeyHint optionHints[] = {
        {"\xE2\x86\x91 \xE2\x86\x93", _("MOVE")}, {"\xE2\x86\x90 \xE2\x86\x92", _("CHANGE")},
        {"ENTER", _("SELECT")}, {"ESC", _("BACK")}, {NULL, NULL}};
    static const M12_KeyHint museumHints[] = {
        {"\xE2\x86\x91 \xE2\x86\x93", _("MOVE")}, {"\xE2\x86\x90 \xE2\x86\x92", _("TURN PAGE")},
        {"ESC", _("BACK")}, {NULL, NULL}};
    static const M12_KeyHint messageHints[] = {{"ENTER", _("OK")}, {NULL, NULL}};
    static const M12_KeyHint scanHints[] = {{"ESC", _("CANCEL")}, {NULL, NULL}};
    const M12_KeyHint* hints = mainHints;

    switch (state->view) {
        case M12_MENU_VIEW_SETTINGS:
            draw_settings_view(&c, state);
            hints = settingsHints;
            break;
        case M12_MENU_VIEW_GAME_OPTIONS:
            draw_game_options_view(&c, state);
            hints = state->gameCardFlowStage == 0 || state->gameCardFlowStage == 1
                        ? cardHints : optionHints;
            break;
        case M12_MENU_VIEW_MUSEUM:
            draw_museum_view(&c, state);
            hints = museumHints;
            break;
        case M12_MENU_VIEW_MESSAGE:
            draw_message_view(&c, state);
            hints = state->dataDirScanActive ? scanHints : messageHints;
            break;
        case M12_MENU_VIEW_SAVE_BROWSER:
            draw_save_browser_view(&c, state);
            hints = extrasHints;
            break;
        case M12_MENU_VIEW_CHANGELOG:
            draw_changelog_view(&c, state);
            hints = museumHints;
            break;
        case M12_MENU_VIEW_MAIN:
            if (m12_get_nav_level() == M12_NAV_EXTRAS) {
                draw_extras_view(&c, state);
                hints = extrasHints;
            } else {
                draw_main_view(&c, state);
            }
            break;
        default:
            draw_main_view(&c, state);
            break;
    }

    draw_footer(&c, state, hints);
    draw_data_scan_overlay(&c,
                           state->dataDirScanActive
                               ? &state->dataDirScanProgress : NULL,
                           state->settings.languageIndex,
                           state->dataDirScanCancelRequested);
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
