/* Lit Modern object icons. Synthetic artwork, no original media. */
#include "m11_modern_icon.h"

#include <stdio.h>
#include <string.h>

enum { N = M11_MODERN_ICON_SIDE, UNIT = N / 16 };

static uint8_t rgba[N * N * 4], again[N * N * 4];

static const uint8_t *middle(int x, int y)
{
    return rgba + 4 * ((y * UNIT + UNIT / 2) * N + x * UNIT + UNIT / 2);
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
    return failed;
}
