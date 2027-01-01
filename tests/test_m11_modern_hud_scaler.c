/* Source-independent checks of the Modern HUD contour scaler. */
#include "m11_modern_hud_scaler.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

enum { W = 40, H = 30, S = 6, OUT = W * S };
static uint8_t page[W * H], out[OUT * H * S * 4], again[OUT * H * S * 4];
static uint8_t palette[256][3];
static int failures;

#define CHECK(c) do { if (!(c)) { \
    fprintf(stderr, "line %d: %s\n", __LINE__, #c); ++failures; } } while (0)

static const uint8_t *at(const uint8_t *rgba, int x, int y)
{
    return rgba + ((size_t)y * OUT + (size_t)x) * 4u;
}

static int is(const uint8_t *p, int index)
{
    return !memcmp(p, palette[index], 3u) && p[3] == 255u;
}

static int draw(M11_ModernHudScaler *s, const M11_HudRect *part, int skip, uint8_t *rgba)
{
    return m11_modern_hud_scaler_draw(s, page, W, H,
        (const uint8_t (*)[3])palette, part, skip, S, rgba, OUT * 4u);
}

int main(void)
{
    M11_ModernHudScaler s = {0}, fresh = {0};
    const M11_HudRect hole = {0, 8, 16, 12};
    const uint8_t colors[4][3] = {{0, 0, 0}, {0, 204, 204}, {68, 68, 68}, {90, 90, 90}};
    memcpy(palette, colors, sizeof(colors));

    /* Flat areas stay exact. */
    CHECK(draw(&s, NULL, 0, out));
    for (int i = 0; i < OUT * H * S; ++i) if (!is(out + i * 4, 0)) { CHECK(0); break; }

    /* Straight frames keep their place and full strength along their axis. */
    for (int x = 4; x < 30; ++x) page[5 * W + x] = page[20 * W + x] = 1;
    for (int y = 5; y <= 20; ++y) page[y * W + 4] = page[y * W + 29] = 1;
    CHECK(draw(&s, NULL, 0, out));
    for (int x = 6 * S; x < 27 * S; ++x) {
        CHECK(is(at(out, x, 5 * S + S / 2), 1));
        CHECK(is(at(out, x, 4 * S), 0));
        CHECK(is(at(out, x, 7 * S), 0));
        if (failures) break;
    }

    /* A one-pixel diagonal stays connected at every cell corner. */
    for (int i = 0; i < 10; ++i) page[(8 + i) * W + 10 + i] = 1;
    CHECK(draw(&s, NULL, 0, out));
    for (int i = 1; i < 9; ++i)
        CHECK(at(out, (10 + i) * S, (8 + i) * S)[1] > 100);
    /* Its staircase is gone: the outer corner of a cell is background. */
    CHECK(is(at(out, 14 * S + S - 1, 12 * S), 0));

    /* Only cells around a change are redrawn, and the result equals a fresh
     * page. Palette edits follow the same rule. */
    page[25 * W + 35] = 1;
    CHECK(draw(&s, NULL, 0, out) && s.rendered == 25u);
    CHECK(draw(&fresh, NULL, 0, again) && !memcmp(out, again, sizeof(out)));
    CHECK(draw(&s, NULL, 0, out) && s.rendered == 0u);
    palette[1][0] = 40;
    CHECK(draw(&s, NULL, 0, out) && s.rendered > 0u && s.rendered < W * H);
    CHECK(draw(&fresh, NULL, 0, again) && !memcmp(out, again, sizeof(out)));

    /* The viewport never leaks into the HUD and is left alone on request. */
    CHECK(draw(&s, &hole, 1, out));
    memset(again, 0x5a, sizeof(again));
    for (int y = hole.y; y < hole.y + hole.height; ++y)
        memset(page + y * W, 3, (size_t)hole.width);
    CHECK(draw(&s, &hole, 1, again) && s.rendered == 0u);
    for (int y = 0; y < H * S; ++y) for (int x = 0; x < OUT; ++x) {
        int in = x < hole.width * S && y >= hole.y * S && y < (hole.y + hole.height) * S;
        const uint8_t *p = at(again, x, y);
        if (in ? p[0] != 0x5a || p[3] != 0x5a : memcmp(p, at(out, x, y), 4u) != 0) {
            CHECK(0);
            y = H * S;
            break;
        }
    }
    CHECK(draw(&s, &hole, 0, out));
    CHECK(is(at(out, 8 * S, 14 * S), 3));

    /* Close shades blend, distinct colors do not produce a wide ramp. */
    memset(page, 2, sizeof(page));
    for (int y = 0; y < H; ++y) memset(page + y * W + 20, 3, 20);
    CHECK(draw(&s, NULL, 0, out));
    int ramp = 0;
    for (int x = 18 * S; x < 22 * S; ++x) {
        int v = at(out, x, 15 * S)[0];
        CHECK(v >= 68 && v <= 90);
        ramp += v > 68 && v < 90;
    }
    CHECK(ramp >= 3);
    for (int y = 0; y < H; ++y) memset(page + y * W + 20, 1, 20);
    CHECK(draw(&s, NULL, 0, out));
    ramp = 0;
    for (int x = 18 * S; x < 22 * S; ++x)
        ramp += !is(at(out, x, 15 * S), 2) && !is(at(out, x, 15 * S), 1);
    CHECK(ramp <= 2);

    /* Strips shown apart on the display do not tint each other's edge. */
    {
        const M11_HudRect strips[3] = {{0, 0, 20, H}, {20, 0, 20, H}, {0, 0, 0, 0}};
        for (int y = 0; y < H; ++y) memset(page + y * W + 20, 3, 20);
        m11_modern_hud_scaler_set_strips(&s, strips);
        CHECK(draw(&s, NULL, 0, out));
        CHECK(is(at(out, 20 * S - 1, 15 * S), 2) && is(at(out, 20 * S, 15 * S), 3));
        m11_modern_hud_scaler_set_strips(&s, NULL);
        CHECK(draw(&s, NULL, 0, out) && !is(at(out, 20 * S - 1, 15 * S), 2));
    }

    /* A box greyed out with either half of the checker becomes one even,
     * darker color. The Atari ST blackens the other half. */
    for (int kept = 0; kept < 2; ++kept) {
        static uint8_t whole[320 * 200], big[320 * 4 * 200 * 4 * 4];
        M11_ModernHudScaler hud = {0};
        int uneven = 0;
        memset(whole, 0, sizeof(whole));
        for (int y = 124; y <= 168; ++y) for (int x = 233; x < 320; ++x)
            whole[y * 320 + x] = ((x ^ y) & 1) == kept;
        CHECK(m11_modern_hud_draw_page(&hud, whole, (const uint8_t (*)[3])palette,
            0, 33, 0, 4, big));
        for (int y = 130 * 4; y < 160 * 4; ++y) for (int x = 240 * 4; x < 310 * 4; ++x)
            uneven += big[(y * 1280 + x) * 4 + 1] != 204 * 3 / 5;
        CHECK(!uneven);
        m11_modern_hud_scaler_destroy(&hud);
    }

    CHECK(!m11_modern_hud_scaler_draw(&s, page, W, H, (const uint8_t (*)[3])palette,
        NULL, 0, 17, out, sizeof(out)));
    CHECK(!m11_modern_hud_scaler_draw(&s, page, W, H, (const uint8_t (*)[3])palette,
        NULL, 0, S, out, OUT * 4u - 1u));
    CHECK(!m11_modern_hud_scaler_draw(NULL, page, W, H, (const uint8_t (*)[3])palette,
        NULL, 0, S, out, OUT * 4u));
    m11_modern_hud_scaler_destroy(&s);
    m11_modern_hud_scaler_destroy(&fresh);
    if (failures) return 1;
    puts("m11_modern_hud_scaler: ok");
    return 0;
}
