/* Lit Modern object icons. Synthetic artwork, no original media. */
#include "m11_csb_modern_cursor.h"
#include "m11_csb_modern_hud.h"
#include "m11_modern_icon.h"

#include <stdio.h>
#include <string.h>

enum { N = M11_MODERN_ICON_SIDE, UNIT = N / 16 };

static uint8_t rgba[N * N * 4], again[N * N * 4];

static const uint8_t *middle(int x, int y)
{
    return rgba + 4 * ((y * UNIT + UNIT / 2) * N + x * UNIT + UNIT / 2);
}

/* CSB notes the place of an icon and lights it there while the page shows
 * it, also when Atari ST 2.1 has moved the HUD to colors 16 to 31. */
static int csb_page(const uint8_t icon[256])
{
    enum { S = 4, X = 40, Y = 80, LINE = 320 * S * 4 };
    static uint8_t page[320 * 200], flat[200 * S * LINE], lit[200 * S * LINE];
    static uint8_t palette[256][3];
    int failed = 0;
    for (int i = 0; i < 32; i += 16) {
        palette[i + 1][0] = 55;
        memset(palette[i + 2], 40, 3);
        memset(palette[i + 12], 18, 3);
    }
    for (int bank = 0; bank <= 16; bank += 16) {
        const uint8_t (*colors)[3] = (const uint8_t (*)[3])palette;
        int inside = 0, outside = 0;
        memset(page, 12, sizeof(page));
        for (int y = 0; y < 16; ++y) memcpy(page + (Y + y) * 320 + X, icon + y * 16, 16);
        M11_CsbModernForgetIcons();
        M11_CsbModernNoteIcon(page, 320, 200, X, Y);
        for (int i = 0; i < 320 * 200; ++i) page[i] = (uint8_t)(page[i] + bank);
        if (!M11_CsbModernDrawHud(page, colors, 0, 33, 0, S, lit)) return 1;
        M11_CsbModernForgetIcons();
        if (!M11_CsbModernDrawHud(page, colors, 0, 33, 0, S, flat)) return 1;
        for (int y = 0; y < 200 * S; ++y) for (int x = 0; x < 320 * S; ++x) {
            if (!memcmp(lit + y * LINE + x * 4, flat + y * LINE + x * 4, 4)) continue;
            if (x >= X * S && x < (X + 16) * S && y >= Y * S && y < (Y + 16) * S) ++inside;
            else ++outside;
        }
        if (inside < 300 || outside) {
            fprintf(stderr, "bank %d: %d lit pixels, %d beside\n", bank, inside, outside);
            failed = 1;
        }
        /* Something else now covers a part of the icon: an old note is void. */
        M11_CsbModernNoteIcon(page, 320, 200, X, Y);
        page[(Y + 8) * 320 + X + 4] ^= 3;
        if (!M11_CsbModernDrawHud(page, colors, 0, 33, 0, S, lit)) return 1;
        M11_CsbModernForgetIcons();
        if (!M11_CsbModernDrawHud(page, colors, 0, 33, 0, S, flat)) return 1;
        if (memcmp(lit, flat, sizeof(lit))) {
            fputs("an outdated icon was drawn\n", stderr);
            failed = 1;
        }
    }
    return failed;
}

/* The carried object keeps its outline and its shadow, and only the object
 * of the last note is lit. */
static int csb_pointer(const uint8_t icon[256])
{
    enum { S = 4, SIDE = 18 * S };
    static uint8_t palette[256][3], lit[SIDE * SIDE * 4];
    uint8_t cursor[18 * 18];
    const uint8_t *image;
    palette[1][0] = 55;
    memset(palette[2], 40, 3);
    memset(cursor, M11_CSB_CURSOR_CLEAR, sizeof(cursor));
    for (int pass = 2; pass >= 0; pass -= 2)
        for (int i = 0; i < 256; ++i) if (icon[i] != 12)
            cursor[(i / 16 + pass) * 18 + i % 16 + pass] = pass ? 0 : icon[i];
    M11_CsbModernCursorNoteObject(icon);
    image = M11_CsbModernCursorImage(cursor, (const uint8_t (*)[3])palette, S);
    if (!image) return 1;
    memcpy(lit, image, sizeof(lit));
    for (int y = 0; y < 18; ++y) for (int x = 0; x < 18; ++x) {
        const int alpha = lit[((y * S + S / 2) * SIDE + x * S + S / 2) * 4 + 3];
        const int object = x < 16 && y < 16 && icon[y * 16 + x] != 12;
        const int shadow = x > 1 && y > 1 && icon[(y - 2) * 16 + x - 2] != 12;
        if (object ? alpha < 250 : shadow ? alpha < 60 || alpha > 200 : alpha > 60) {
            fprintf(stderr, "pointer at %d,%d: alpha %d\n", x, y, alpha);
            return 1;
        }
    }
    M11_CsbModernCursorNoteObject(NULL);
    cursor[17] = 1; /* Another picture, or the kept image comes back. */
    image = M11_CsbModernCursorImage(cursor, (const uint8_t (*)[3])palette, S);
    if (!image || !memcmp(image, lit, sizeof(lit))) return 1;
    return 0;
}

int main(void)
{
    static const uint8_t palette[256][3] = { [1] = {220, 0, 0}, [2] = {160, 160, 160},
                                             [12] = {73, 73, 73} };
    uint8_t icon[256];
    int failed = 0;
    memset(icon, 12, sizeof(icon));
    if (m11_modern_icon_draw(icon, 12, palette, rgba)) {
        fputs("an empty icon was drawn\n", stderr);
        failed = 1;
    }
    /* A red block with a gray part and, apart from it, a one-pixel rod. */
    for (int y = 3; y < 9; ++y)
        for (int x = 2; x < 10; ++x) icon[y * 16 + x] = x < 6 ? 1 : 2;
    for (int x = 1; x < 15; ++x) icon[13 * 16 + x] = 2;
    if (!m11_modern_icon_draw(icon, 12, palette, rgba)) return 1;
    for (int y = 0; y < 16; ++y)
        for (int x = 0; x < 16; ++x) {
            const uint8_t *pixel = middle(x, y);
            if (icon[y * 16 + x] == 12 ? pixel[3] != 0 : pixel[3] != 255) {
                fprintf(stderr, "outline at %d,%d: alpha %d\n", x, y, pixel[3]);
                failed = 1;
            }
        }
    if (middle(3, 6)[0] < 3 * middle(3, 6)[1] + 60 ||
        middle(8, 6)[0] > middle(8, 6)[1] + 12) {
        fputs("colors were lost\n", stderr);
        failed = 1;
    }
    /* The lamp is at the upper left. */
    if (middle(7, 3)[1] <= middle(7, 8)[1] + 20 || middle(2, 6)[0] <= middle(5, 6)[0] / 2) {
        fprintf(stderr, "no light from above: %d %d\n", middle(7, 3)[1], middle(7, 8)[1]);
        failed = 1;
    }
    if (!m11_modern_icon_draw(icon, 12, palette, again) || memcmp(rgba, again, sizeof(rgba))) {
        fputs("the same icon differs\n", stderr);
        failed = 1;
    }
    failed |= csb_page(icon);
    failed |= csb_pointer(icon);
    return failed;
}
