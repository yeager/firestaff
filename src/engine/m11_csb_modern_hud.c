#include "m11_csb_modern_hud.h"
#include "m11_modern_icon.h"
#include "m11_modern_item_pictures.h"

#include <stdlib.h>
#include <string.h>

enum { ICON = 16, CLEAR = 12, NOTES = 64, PICTURES = 48 };

/* Where the game last drew object icons. A note counts only while the page
 * still shows exactly its pixels, so old notes do no harm. */
typedef struct {
    int icon, x, y, grounded;
    uint8_t pixels[ICON * ICON], ground[ICON * ICON];
} IconNote;
static IconNote notes[NOTES];
static unsigned note_count, note_cursor;

void M11_CsbModernNoteIcon(const uint8_t *page, int width, int height, int icon, int x, int y)
{
    if (!page || width != 320 || height != 200 || x < 0 || y < 0 ||
        x > width - ICON || y > height - ICON) return;
    M11_ModernNoteIconOn(page + y * width + x, width, icon, x, y, NULL);
}

void M11_ModernNoteIconOn(const uint8_t *drawn, int stride, int icon, int x, int y,
    const uint8_t ground[256])
{
    unsigned i = 0;
    if (!drawn || x < 0 || y < 0 || x > 320 - ICON || y > 200 - ICON) return;
    while (i < note_count && (notes[i].x != x || notes[i].y != y)) ++i;
    if (i == note_count) {
        if (note_count < NOTES) ++note_count;
        else i = note_cursor++ % NOTES;
    }
    notes[i].icon = icon;
    notes[i].x = x;
    notes[i].y = y;
    notes[i].grounded = ground != NULL;
    if (ground) memcpy(notes[i].ground, ground, ICON * ICON);
    for (int row = 0; row < ICON; ++row)
        memcpy(notes[i].pixels + row * ICON, drawn + row * stride, ICON);
}

/* The color bank in which the page still shows the noted pixels, or -1. Atari
 * ST 2.1 moves its HUD to colors 16 to 31, which have a palette of their own. */
static int note_bank(const IconNote *note, const uint8_t *page)
{
    const uint8_t *at = page + note->y * 320 + note->x;
    const int bank = at[0] - note->pixels[0];
    if (bank != 0 && bank != 16) return -1;
    for (int i = 0; i < ICON * ICON; ++i)
        if (at[i / ICON * 320 + i % ICON] != note->pixels[i] + bank) return -1;
    return bank;
}

static const uint8_t *lit_picture(const uint8_t pixels[256], const uint8_t colors[256][3])
{
    typedef struct {
        int ready;
        uint8_t pixels[256], colors[256][3];
        uint8_t rgba[M11_MODERN_ICON_SIDE * M11_MODERN_ICON_SIDE * 4];
    } Picture;
    static Picture *pictures[PICTURES];
    static unsigned cursor;
    for (unsigned i = 0; i < PICTURES; ++i) {
        const Picture *p = pictures[i];
        if (p && p->ready && !memcmp(p->pixels, pixels, 256) &&
            !memcmp(p->colors, colors, sizeof(p->colors))) return p->rgba;
    }
    Picture **slot = &pictures[cursor++ % PICTURES];
    if (!*slot) *slot = malloc(sizeof(**slot));
    if (!*slot) return NULL;
    memcpy((*slot)->pixels, pixels, 256);
    memcpy((*slot)->colors, colors, sizeof((*slot)->colors));
    (*slot)->ready = m11_modern_icon_draw(pixels, CLEAR, colors, (*slot)->rgba);
    return (*slot)->ready ? (*slot)->rgba : NULL;
}

/* The colour under an icon, between the middles of its source pixels. */
static int ground_at(const uint8_t ground[ICON * ICON], const uint8_t colors[256][3],
    int x, int y, int scale, int c)
{
    const int u = 2 * x + 1 - scale, v = 2 * y + 1 - scale, one = 2 * scale;
    const int left = u < 0 ? 0 : u / one, top = v < 0 ? 0 : v / one;
    const int right = left < ICON - 1 && u >= 0 ? left + 1 : left;
    const int low = top < ICON - 1 && v >= 0 ? top + 1 : top;
    const int fx = u < 0 ? 0 : u % one, fy = v < 0 ? 0 : v % one;
#define AT(row, column) colors[ground[(row) * ICON + (column)]][c]
    return ((AT(top, left) * (one - fx) + AT(top, right) * fx) * (one - fy) +
            (AT(low, left) * (one - fx) + AT(low, right) * fx) * fy) / (one * one);
#undef AT
}

/* Cover the flat icons of an enlarged page with lit ones. Icons inside the
 * skipped viewport stay out. Marks the source pixels it covered. */
static void draw_icons(const uint8_t *page, const uint8_t colors[256][3],
    int viewportX, int viewportY, int skipViewport, int scale, uint8_t *rgba,
    uint8_t *covered)
{
    /* Enough samples that the picture does not glitter on a small screen. */
    const int side = ICON * scale, n = scale < 6 ? 12 / (scale < 2 ? 2 : scale) : 2;
    const size_t stride = (size_t)320 * (size_t)scale * 4u;
    uint8_t upper[256][3] = {{0}};
    memcpy(upper, colors + 16, 16 * 3);
    for (unsigned i = 0; i < note_count; ++i) {
        const IconNote *note = &notes[i];
        const uint8_t (*shades)[3] = colors;
        const uint8_t *picture;
        const int bank = note_bank(note, page);
        if (bank < 0) continue;
        if (bank) shades = (const uint8_t (*)[3])upper;
        if ((skipViewport && note->x + ICON > viewportX && note->x < viewportX + 224 &&
             note->y + ICON > viewportY && note->y < viewportY + 136) ||
            (!(picture = m11_modern_item_picture(note->icon)) &&
             (note->grounded || !(picture = lit_picture(note->pixels, shades))))) continue;
        for (int y = 0; y < side; ++y) {
            uint8_t *to = rgba + (size_t)(note->y * scale + y) * stride +
                (size_t)note->x * (size_t)scale * 4u;
            for (int x = 0; x < side; ++x, to += 4) {
                int sum[3] = {0}, alpha = 0;
                for (int k = 0; k < n * n; ++k) {
                    const int sx = (2 * n * x + 2 * (k % n) + 1) * M11_MODERN_ICON_SIDE / (2 * n * side);
                    const int sy = (2 * n * y + 2 * (k / n) + 1) * M11_MODERN_ICON_SIDE / (2 * n * side);
                    const uint8_t *from = picture + 4 * (sy * M11_MODERN_ICON_SIDE + sx);
                    for (int c = 0; c < 3; ++c) sum[c] += from[c] * from[3];
                    alpha += from[3];
                }
                for (int c = 0; c < 3; ++c) {
                    const int under = note->grounded ?
                        ground_at(note->ground, shades, x, y, scale, c) : shades[CLEAR][c];
                    to[c] = (uint8_t)((sum[c] + (n * n * 255 - alpha) * under) / (n * n * 255));
                }
                to[3] = 255;
            }
        }
        if (covered)
            for (int y = 0; y < ICON; ++y) memset(covered + (note->y + y) * 320 + note->x, 1, ICON);
    }
}

static int expand_palette(const uint8_t palette[256][3], uint8_t colors[256][3])
{
    if (!palette || !m11_modern_hud_smooth_enabled()) return 0;
    for (int i = 0; i < 256; ++i)
        for (int c = 0; c < 3; ++c) {
            const uint8_t v = palette[i][c];
            if (v > 63) return 0;
            colors[i][c] = (uint8_t)((v << 2) | (v >> 4));
        }
    return 1;
}

void M11_CsbModernForgetIcons(void)
{
    note_count = note_cursor = 0;
}

int M11_CsbModernDrawHud(const uint8_t *indexed, const uint8_t palette[256][3],
    int viewportX, int viewportY, int skipViewport, int scale, uint8_t *rgba)
{
    /* Whole pages and the dungeon HUD can alternate at different scales. Keep
     * a cache for each so neither discards the other. */
    static M11_ModernHudScaler scalers[2];
    uint8_t colors[256][3];
    if (!rgba || !expand_palette(palette, colors) ||
        !m11_modern_hud_draw_page(&scalers[skipViewport != 0], indexed,
            (const uint8_t (*)[3])colors, viewportX, viewportY, skipViewport, scale, rgba)) return 0;
    draw_icons(indexed, (const uint8_t (*)[3])colors, viewportX, viewportY, skipViewport,
               scale, rgba, NULL);
    return 1;
}

const uint8_t *M11_CsbModernHudStrips(const uint8_t *indexed,
    const uint8_t palette[256][3], int viewportY, const M11_HudRect strips[3],
    int scale)
{
    static M11_ModernHudScaler scaler;
    static uint8_t covered[320 * 200];
    uint8_t colors[256][3];
    if (!expand_palette(palette, colors)) return NULL;
    /* The scaler keeps its page, so let it restore what the icons covered. */
    if (scaler.source)
        for (int i = 0; i < 320 * 200; ++i)
            if (covered[i]) scaler.source[i] ^= 0xffu;
    memset(covered, 0, sizeof(covered));
    m11_modern_hud_scaler_set_strips(&scaler, strips);
    if (!m11_modern_hud_draw_page(&scaler, indexed, (const uint8_t (*)[3])colors,
            0, viewportY, 1, scale, NULL)) return NULL;
    draw_icons(indexed, (const uint8_t (*)[3])colors, 0, viewportY, 1, scale,
               scaler.rgba, covered);
    return scaler.rgba;
}
