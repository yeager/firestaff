/* Lit Modern object icons. Synthetic artwork, no original media. */
#include "m11_csb_modern_cursor.h"
#include "m11_csb_modern_hud.h"
#include "m11_modern_icon.h"
#include "m11_modern_item_pictures.h"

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
        M11_CsbModernNoteIcon(page, 320, 200, -1, X, Y);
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
        M11_CsbModernNoteIcon(page, 320, 200, -1, X, Y);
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
    M11_CsbModernCursorNoteObject(-1, icon);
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
    M11_CsbModernCursorNoteObject(-1, NULL);
    cursor[17] = 1; /* Another picture, or the kept image comes back. */
    image = M11_CsbModernCursorImage(cursor, (const uint8_t (*)[3])palette, S);
    if (!image || !memcmp(image, lit, sizeof(lit))) return 1;
    return 0;
}

/* Every object has a picture of its own, which the page and the pointer show
 * in the place of the lit icon. */
static int item_pictures(const uint8_t icon[256])
{
    enum { S = 4, X = 40, Y = 80, LINE = 320 * S * 4 };
    static uint8_t page[320 * 200], lit[2][200 * S * LINE], palette[256][3];
    uint8_t cursor[18 * 18];
    int failed = 0;
    for (int i = 0; i < M11_MODERN_ITEM_PICTURES; ++i) {
        const int unused = i == 29 || (i >= 148 && i <= 150) || (i >= 164 && i <= 166) || i == 199;
        const uint8_t *picture = m11_modern_item_picture(i);
        int solid = 0;
        for (int k = 0; picture && k < N * N; ++k) solid += picture[4 * k + 3] > 200;
        if (unused ? picture != NULL : !picture || solid < N * N / 100) {
            fprintf(stderr, "picture %d: %d opaque pixels\n", i, solid);
            failed = 1;
        }
        for (int j = 0; picture && j < i; ++j) {
            const uint8_t *other = m11_modern_item_picture(j);
            /* Both kinds of bones share one icon. */
            if (other && !(j == 147 && i == 198) && !memcmp(other, picture, N * N * 4)) {
                fprintf(stderr, "pictures %d and %d are the same\n", j, i);
                failed = 1;
            }
        }
    }
    memset(page, 12, sizeof(page));
    memset(palette[2], 40, 3);
    for (int y = 0; y < 16; ++y) memcpy(page + (Y + y) * 320 + X, icon + y * 16, 16);
    memset(cursor, M11_CSB_CURSOR_CLEAR, sizeof(cursor));
    for (int pass = 2; pass >= 0; pass -= 2)
        for (int i = 0; i < 256; ++i) if (icon[i] != 12)
            cursor[(i / 16 + pass) * 18 + i % 16 + pass] = pass ? 0 : icon[i];
    static uint8_t held[2][18 * S * 18 * S * 4];
    for (int k = 0; k < 2; ++k) {
        M11_CsbModernForgetIcons();
        M11_CsbModernNoteIcon(page, 320, 200, k ? 33 : -1, X, Y);
        if (!M11_CsbModernDrawHud(page, (const uint8_t (*)[3])palette, 0, 33, 0, S, lit[k])) return 1;
        M11_CsbModernCursorNoteObject(k ? 33 : -1, icon);
        const uint8_t *image = M11_CsbModernCursorImage(cursor, (const uint8_t (*)[3])palette, S);
        if (!image) return 1;
        memcpy(held[k], image, sizeof(held[k]));
    }
    if (!memcmp(lit[0], lit[1], sizeof(lit[0])) || !memcmp(held[0], held[1], sizeof(held[0]))) {
        fputs("the picture is not shown\n", stderr);
        failed = 1;
    }
    M11_CsbModernForgetIcons();
    M11_CsbModernCursorNoteObject(-1, NULL);
    return failed;
}

/* Dungeon Master II: what looks as in Dungeon Master shares its picture, a
 * frame without a picture shows the one before it, and the ground round the
 * object keeps its own colours. */
static int dm2_pictures(void)
{
    enum { S = 4, LINE = 320 * S * 4, X = 30, Y = 60 };
    static uint8_t page[320 * 200], shown[200 * S * LINE], palette[256][3];
    static uint8_t pointer[18 * S * 18 * S * 4];
    uint8_t ground[256], mask[18 * 18] = { [40] = 1 }, pixels[18 * 18] = { [40] = 255 };
    const int axe = m11_modern_dm2_item_number(16, 19, 24), map = m11_modern_dm2_item_number(20, 11, 24);
    const uint8_t *picture = m11_modern_item_picture(axe), *image;
    int failed = 0, same = 1;
    if (!picture || !m11_modern_item_picture(map) ||
        m11_modern_dm2_item_number(15, 0, 24) != -1 || m11_modern_dm2_item_number(22, 0, 24) != -1 ||
        m11_modern_dm2_item_number(16, 0, 23) != -1 ||
        m11_modern_item_picture(m11_modern_dm2_item_number(16, 34, 24)) != m11_modern_item_picture(58) ||
        m11_modern_item_picture(m11_modern_dm2_item_number(16, 19, 29)) != picture ||
        m11_modern_item_picture(m11_modern_dm2_item_number(21, 42, 24))) {
        fputs("DM2 pictures are mixed up\n", stderr);
        return 1;
    }
    /* What only Theron's Quest has. */
    static const int theron[8] = { 41, 110, 124, 140, 141, 142, 146, 194 };
    for (int i = 0; i < 8; ++i) {
        const uint8_t *own = m11_modern_item_picture(M11_MODERN_THERON_ITEM + theron[i]);
        if (!own || own == m11_modern_item_picture(theron[i])) {
            fprintf(stderr, "no picture of Theron's thing %d\n", theron[i]);
            return 1;
        }
    }
    if (m11_modern_item_picture(M11_MODERN_THERON_ITEM)) return 1;
    for (int i = 0; i < 256; ++i) ground[i] = (uint8_t)(i / 16 < 8 ? 3 : 4);
    memset(palette[3], 10, 3);
    memset(palette[4], 50, 3);
    for (int y = 0; y < 16; ++y) memset(page + (Y + y) * 320 + X, 7, 16);
    M11_CsbModernForgetIcons();
    M11_ModernNoteIconOn(page + Y * 320 + X, 320, axe, X, Y, ground);
    if (!M11_CsbModernDrawHud(page, (const uint8_t (*)[3])palette, 0, 33, 0, S, shown)) return 1;
    /* The upper left and lower right corners of the axe's picture are empty. */
    if (picture[3] || picture[N * N * 4 - 1] ||
        shown[(Y * S + 1) * LINE + (X * S + 1) * 4] != 40 ||
        shown[((Y + 16) * S - 2) * LINE + ((X + 16) * S - 2) * 4] != 203) {
        fputs("the ground round an object changed\n", stderr);
        failed = 1;
    }
    M11_CsbModernForgetIcons();
    if (!(image = M11_ModernPointerPicture(axe, pixels, mask, (const uint8_t (*)[3])palette, S))) return 1;
    memcpy(pointer, image, sizeof(pointer));
    palette[255][0] = 63;
    if (!(image = M11_ModernPointerPicture(-1, pixels, mask, (const uint8_t (*)[3])palette, S))) return 1;
    for (size_t i = 0; i < sizeof(pointer); ++i) same &= pointer[i] == image[i];
    /* Colour 255 is white in Dungeon Master II, not empty. */
    if (same || image[((2 * S + 2) * 18 * S + 4 * S + 2) * 4 + 3] < 250) {
        fputs("the pointer shows the wrong object\n", stderr);
        failed = 1;
    }
    return failed;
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
    failed |= item_pictures(icon);
    failed |= dm2_pictures();
    return failed;
}
