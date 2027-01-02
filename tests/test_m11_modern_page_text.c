/* Modern draws the letters of a page as strokes: found by their font, in any
 * color, with their shadow, and left alone where something looks otherwise. */
#include "m11_modern_hud_scaler.h"
#include "m11_modern_page_text.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

enum { W = 320, H = 200, S = 6 };
static int failures;
#define CHECK(x) do { if (!(x)) { ++failures; fprintf(stderr, "line %d: %s\n", __LINE__, #x); } } while (0)

/* Made for this test: a box, a slash and a cross. */
static const uint8_t shapes[3][6] = {
    {31, 17, 17, 17, 31, 0}, {1, 2, 4, 8, 16, 0}, {4, 4, 31, 4, 4, 0}};
static const uint8_t palette[256][3] = {{90, 90, 90}, {250, 200, 0}, {0, 0, 0}, {70, 90, 60}};

static void letter(uint8_t *page, int c, int x, int y, int color)
{
    for (int j = 0; j < 6; ++j) for (int i = 0; i < 5; ++i)
        if (shapes[c][j] >> (4 - i) & 1) page[(y + j) * W + x + i] = (uint8_t)color;
}

static const uint8_t *at(const uint8_t *rgba, double x, double y)
{
    return rgba + ((int)((y + 0.5) * S) * W * S + (int)((x + 0.5) * S)) * 4;
}

int main(void)
{
    static uint8_t font[M11_PAGE_FONT_BYTES], page[W * H], before[W * H], ink[W * H], tint[W * H];
    static uint8_t rgba[W * S * H * S * 4], again[W * S * H * S * 4];
    M11_ModernHudScaler scaler = {0}, fresh = {0};
#ifdef _WIN32
    _putenv_s("FIRESTAFF_ITEM_PICTURES", "");
#else
    setenv("FIRESTAFF_ITEM_PICTURES", "", 1);
#endif
    for (int c = 0; c < 3; ++c) for (int j = 0; j < 6; ++j) font[j * 128 + 65 + c] = shapes[c][j];

    /* Nothing is a letter before a font is known. */
    for (int c = 0; c < 3; ++c) letter(page, c, 20 + 6 * c, 180, 1);
    memcpy(before, page, sizeof(page));
    CHECK(m11_modern_page_text(page, palette, 0, 0, 0, 0, 0, ink, tint) == 0);
    CHECK(!memcmp(before, page, sizeof(page)));
    m11_modern_page_text_font(NULL);
    m11_modern_page_text_font(font);

    CHECK(m11_modern_page_text(page, palette, 0, 0, 0, 0, 0, ink, tint) == 3);
    CHECK(ink[180 * W + 20] == M11_INK_LETTER && tint[180 * W + 20] == 1);
    for (int i = 0; i < W * H; ++i) if (page[i]) { CHECK(!"ground left"); break; }

    /* The same place inside the skipped rectangle is left alone. */
    memcpy(page, before, sizeof(page));
    CHECK(m11_modern_page_text(page, palette, 0, 100, 224, 100, 0, ink, tint) == 0);

    /* One pixel too many makes it a drawing, not a line of letters. */
    memcpy(page, before, sizeof(page));
    page[182 * W + 22] = 1;
    CHECK(m11_modern_page_text(page, palette, 0, 0, 0, 0, 0, ink, tint) < 3);

    /* Strokes without a grid count only on the Japanese page, and only where
     * nothing solid is drawn. */
    memset(page, 2, sizeof(page));
    for (int i = 0; i < 12; ++i) page[172 * W + 30 + i] = page[(170 + i) * W + 36] = 1;
    memcpy(before, page, sizeof(page));
    CHECK(m11_modern_page_text(page, palette, 0, 31, 224, 136, 0, ink, tint) == 0);
    CHECK(m11_modern_page_text(page, palette, 0, 31, 224, 136, 1, ink, tint) == 23);
    CHECK(ink[172 * W + 30] == M11_INK_LETTER && page[172 * W + 30] == 2);
    memcpy(page, before, sizeof(page));
    for (int j = 0; j < 3; ++j) for (int i = 0; i < 3; ++i) page[(174 + j) * W + 100 + i] = 1;
    CHECK(m11_modern_page_text(page, palette, 0, 31, 224, 136, 1, ink, tint) == 0);

    /* A word goes, the bar below it stays and does not run into its place. */
    memset(page, 0, sizeof(page));
    memset(page + 110 * W, 1, W);
    for (int i = 0; i < 20; ++i) page[109 * W + 50 + i] = page[108 * W + 50 + i] = 1;
    m11_modern_page_text_erase(page, palette, 50, 108, 20, 2);
    CHECK(!page[108 * W + 55] && !page[109 * W + 55] && page[110 * W + 55] == 1);

    /* On uneven ground with a shadow: the slash becomes one straight line, and
     * the ground shows between the letters. */
    for (int y = 0; y < H; ++y) for (int x = 0; x < W; ++x) page[y * W + x] = (x * 7 + y * 5) % 11 < 4 ? 3 : 0;
    for (int c = 0; c < 3; ++c) {
        letter(page, c, 20 + 6 * c, 181, 2);
        letter(page, c, 21 + 6 * c, 181, 2);
    }
    for (int c = 0; c < 3; ++c) letter(page, c, 20 + 6 * c, 180, 1);
    memcpy(before, page, sizeof(page));
    CHECK(m11_modern_hud_draw_page(&scaler, page, palette, 0, 33, 0, S, rgba));
    CHECK(!memcmp(before, page, sizeof(page)));
    for (int k = 0; k <= 16; ++k) {
        const uint8_t *p = at(rgba, 30.0 - 0.25 * k, 180.0 + 0.25 * k);
        CHECK(p[0] == 250 && p[1] == 200 && p[2] == 0);
    }
    CHECK(at(rgba, 22.5, 185.3)[0] == 0);  /* Shadow under the box. */
    CHECK(at(rgba, 22.5, 182.5)[0] >= 70); /* Ground inside it. */

    /* A changed color or letter is drawn as on a fresh page. */
    letter(page, 2, 32, 180, 3);
    CHECK(m11_modern_hud_draw_page(&scaler, page, palette, 0, 33, 0, S, rgba));
    CHECK(m11_modern_hud_draw_page(&fresh, page, palette, 0, 33, 0, S, again));
    CHECK(!memcmp(rgba, again, sizeof(rgba)));

    m11_modern_hud_scaler_destroy(&scaler);
    m11_modern_hud_scaler_destroy(&fresh);
    if (failures) return 1;
    puts("m11_modern_page_text: ok");
    return 0;
}
