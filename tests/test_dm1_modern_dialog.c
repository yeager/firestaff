/* Checks of the surfaces of DM1 Modern's save dialogs on a made-up page:
 * a gray plate, a brown button in a black gap, glints at its corners, letters. */
#include "dm1_modern_dialog.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

enum { W = 320, H = 200 };
static uint8_t page[W * H], clean[W * H];
static int failures;

#define CHECK(c) do { if (!(c)) { \
    fprintf(stderr, "line %d: %s\n", __LINE__, #c); ++failures; } } while (0)

static void box(int x, int y, int w, int h, int color)
{
    for (int j = y; j < y + h; ++j) memset(page + j * W + x, color, (size_t)w);
}

static void paint(uint8_t *rgba, int scale, const uint8_t colors[16][3])
{
    for (int y = 0; y < H * scale; ++y) for (int x = 0; x < W * scale; ++x) {
        uint8_t *p = rgba + ((size_t)y * W * (size_t)scale + (size_t)x) * 4u;
        memcpy(p, colors[clean[(y / scale) * W + x / scale] & 15], 3);
        p[3] = 255;
    }
}

int main(void)
{
    static const uint8_t colors[16][3] = {
        [1] = {109, 109, 109}, [2] = {146, 146, 146}, [5] = {146, 73, 0},
        [11] = {255, 255, 0}, [12] = {73, 73, 73}, [13] = {182, 182, 182},
        [15] = {255, 255, 255}};
    const int scale = 4;
    const size_t bytes = (size_t)W * H * 16u * 4u;
    uint8_t *before = malloc(bytes), *after = malloc(bytes), *again = malloc(bytes);
    if (!before || !after || !again) return 1;

    box(0, 33, 224, 136, 1);
    box(10, 95, 204, 26, 0);
    box(13, 98, 198, 20, 5);
    box(60, 105, 30, 2, 15);
    box(60, 110, 30, 2, 11);
    box(20, 40, 180, 1, 2);      /* a long lit edge away from the gap */
    page[120 * W + 10] = 2;      /* glints at two corners */
    page[120 * W + 11] = 13;
    page[95 * W + 213] = 13;
    page[50 * W + 50] = 13;      /* a lone light pixel on the plate */
    page[95 * W + 300] = 13;     /* beside the dialog */

    dm1_modern_dialog_clean(page, clean);
    CHECK(clean[120 * W + 10] == 0);
    CHECK(clean[120 * W + 11] == 12);
    CHECK(clean[95 * W + 213] == 12);
    CHECK(clean[50 * W + 50] == 13);
    CHECK(clean[95 * W + 300] == 13);
    CHECK(!memcmp(clean + 40 * W, page + 40 * W, W));
    CHECK(!memcmp(clean + 105 * W, page + 105 * W, W * 8));

    paint(before, scale, colors);
    memcpy(after, before, bytes);
    dm1_modern_dialog_finish(clean, after, scale);
    memcpy(again, before, bytes);
    dm1_modern_dialog_finish(clean, again, scale);
    CHECK(!memcmp(after, again, bytes));

    long plate = 0, board = 0;
    int plateLow = 255, plateHigh = 0;
    for (int y = 0; y < H * scale; ++y) for (int x = 0; x < W * scale; ++x) {
        const size_t at = ((size_t)y * W * (size_t)scale + (size_t)x) * 4u;
        const uint8_t *a = after + at, *b = before + at;
        const int px = x / scale, py = y / scale, color = clean[py * W + px] & 15;
        if (px >= 224 || py < 33 || py >= 169 || color == 0) {
            if (memcmp(a, b, 4)) { CHECK(!"the rest of the page stays"); goto done; }
            continue;
        }
        if (a[3] != 255) { CHECK(!"opaque"); goto done; }
        if (color == 15 || color == 11)   /* letters stay as bright */
            for (int c = 0; c < 2; ++c) if (a[c] < 240) { CHECK(!"letters"); goto done; }
        if (color == 1) {
            plate += abs(a[0] - a[2]);
            if (a[1] < plateLow) plateLow = a[1];
            if (a[1] > plateHigh) plateHigh = a[1];
        }
        if (color == 5) board += a[0] - a[2];
    }
done:
    CHECK(plateHigh - plateLow > 25);          /* not one flat gray */
    CHECK(plate < 224L * 136 * 16 * 14);       /* and still gray */
    CHECK(board > 198L * 20 * 16 * 30);        /* wood stays brown */

    {   /* The widest pictures draw the page about ten times as large. */
        const int big = 10;
        uint8_t *large = calloc((size_t)W * H * 100u, 4u);
        if (!large) return 1;
        paint(large, big, colors);
        const clock_t start = clock();
        dm1_modern_dialog_finish(clean, large, big);
        printf("ten times as large: %.0f ms\n",
               (double)(clock() - start) * 1000.0 / CLOCKS_PER_SEC);
        /* A changed dialog is painted anew, and the first one comes back. */
        page[106 * W + 100] = clean[106 * W + 100] = 15;
        paint(again, scale, colors);
        dm1_modern_dialog_finish(clean, again, scale);
        CHECK(memcmp(after, again, bytes));
        page[106 * W + 100] = clean[106 * W + 100] = 5;
        paint(again, scale, colors);
        dm1_modern_dialog_finish(clean, again, scale);
        CHECK(!memcmp(after, again, bytes));
        free(large);
    }
    free(before); free(after); free(again);
    if (failures) return 1;
    puts("PASS dm1_modern_dialog");
    return 0;
}
