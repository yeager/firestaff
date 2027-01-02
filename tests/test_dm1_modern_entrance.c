/* Source-independent checks of the painted entrance and title of DM1 Modern.
 * The pages here are made up: a dark pair of doors in a sandstone wall. */
#include "dm1_modern_entrance.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

enum { W=320, H=200, S=3, ROW=W*S*4, BYTES=ROW*H*S };
static uint8_t closed[W*H], screen[W*H], palette[256][3], title[W*H], other[W*H];
static int failures;

#define CHECK(c) do { if (!(c)) { \
    fprintf(stderr, "line %d: %s\n", __LINE__, #c); ++failures; } } while (0)

static long light(const uint8_t *rgba, int x, int y, int w, int h)
{
    long sum = 0;
    for (int j = y * S; j < (y + h) * S; ++j) for (int i = x * S; i < (x + w) * S; ++i)
        for (int c = 0; c < 3; ++c) sum += rgba[j * ROW + i * 4 + c];
    return sum / ((long)w * h * S * S * 3);
}

/* Whether a part of two pictures is the same, with the second one moved. */
static int same(const uint8_t *a, const uint8_t *b, int x, int y, int w, int h, int from)
{
    for (int j = y * S; j < (y + h) * S; ++j)
        if (memcmp(a + j * ROW + x * S * 4, b + j * ROW + from * S * 4, (size_t)w * S * 4u)) return 0;
    return 1;
}

int main(void)
{
    static const uint8_t colors[6][3] = {
        {0, 0, 0}, {73, 73, 73}, {146, 73, 0}, {182, 146, 109}, {0, 182, 0}, {255, 0, 0}};
    Dm1ModernEntrance e = {0};
    Dm1ModernEntranceDoors d = {33, 161, 105, 233, 0};
    uint8_t *shut = malloc(BYTES), *moved = malloc(BYTES), *again = malloc(BYTES);
    if (!shut || !moved || !again) return 1;
    memcpy(palette, colors, sizeof(colors));
    memset(screen, 3, sizeof(screen));
    for (int y = 150; y < 190; ++y) memset(screen + y * W + 270, 4, 40);
    memcpy(closed, screen, sizeof(closed));
    for (int y = 33; y < 194; ++y) memset(closed + y * W, 0, 233);
    for (int y = 40; y < 190; ++y) closed[y * W + 20] = closed[y * W + 21] = 2;
    /* A plate of dots, as on the original doors. */
    for (int y = 60; y < 120; y += 2) for (int x = 130 + (y / 2 & 1); x < 200; x += 2) closed[y * W + x] = 1;
    for (int y = 130; y < 140; ++y) memset(closed + y * W + 150, 5, 10);

    CHECK(dm1_modern_entrance_draw(&e, closed, screen, (const uint8_t (*)[3])palette, &d, 256, S, shut));
    /* Iron is dark, bronze and plates lighter, leaves are green, rubies red. */
    CHECK(light(shut, 60, 60, 30, 30) < 50);
    CHECK(light(shut, 20, 60, 2, 60) > light(shut, 60, 60, 30, 30) + 30);
    CHECK(light(shut, 140, 70, 50, 40) > light(shut, 60, 60, 30, 30) + 4);
    CHECK(light(shut, 240, 60, 60, 60) > 80);
    {
        const uint8_t *leaf = shut + 170 * S * ROW + 290 * S * 4, *ruby = shut + 135 * S * ROW + 155 * S * 4;
        CHECK(leaf[1] > leaf[0] && leaf[1] > leaf[2]);
        CHECK(ruby[0] > 100 && ruby[1] < ruby[0] / 2);
    }
    /* Open doors are the same doors moved, and the wall stays as it is. */
    d.moved = 40;
    CHECK(dm1_modern_entrance_draw(&e, closed, screen, (const uint8_t (*)[3])palette, &d, 256, S, moved));
    CHECK(same(moved, shut, 0, 33, 65, 161, 40));
    CHECK(same(moved, shut, 145, 33, 88, 161, 105));
    CHECK(same(moved, shut, 233, 0, 87, 200, 233));
    CHECK(same(moved, shut, 0, 0, 320, 33, 0));
    CHECK(!same(moved, shut, 70, 33, 70, 161, 70));
    /* The corridor is lit by the torch and dark at its end. */
    CHECK(light(moved, 72, 180, 60, 10) > light(moved, 90, 75, 40, 20) + 25);
    d.moved = 200;
    CHECK(dm1_modern_entrance_draw(&e, closed, screen, (const uint8_t (*)[3])palette, &d, 256, S, moved));
    CHECK(!same(moved, shut, 0, 33, 40, 161, 0));
    /* A fade ends in black, and nothing depends on what was drawn before. */
    d.moved = 0;
    CHECK(dm1_modern_entrance_draw(&e, closed, screen, (const uint8_t (*)[3])palette, &d, 0, S, moved));
    CHECK(light(moved, 0, 0, 320, 200) == 0 && moved[3] == 255);
    dm1_modern_entrance_free(&e);
    CHECK(dm1_modern_entrance_draw(&e, closed, screen, (const uint8_t (*)[3])palette, &d, 256, S, again));
    CHECK(!memcmp(shut, again, BYTES));
    CHECK(!dm1_modern_entrance_draw(&e, closed, screen, (const uint8_t (*)[3])palette, &d, 256, 1, again));
    CHECK(!dm1_modern_entrance_draw(&e, NULL, screen, (const uint8_t (*)[3])palette, &d, 256, S, again));
    d.right = 400;
    CHECK(!dm1_modern_entrance_draw(&e, closed, screen, (const uint8_t (*)[3])palette, &d, 256, S, again));
    dm1_modern_entrance_free(&e);

    /* A title: flat parts keep their color, slanted edges get shades between,
     * and a changed part looks as if the whole page were drawn anew. */
    {
        enum { T = DM1_TITLE_SCALE };
        const size_t bytes = (size_t)W * H * T * T * 4u;
        uint8_t *a = malloc(bytes), *b = malloc(bytes);
        int between = 0;
        if (!a || !b) return 1;
        for (int y = 0; y < H; ++y) for (int x = 0; x < W; ++x) title[y * W + x] = (uint8_t)(x + y / 3 < 150 ? 5 : 0);
        memcpy(other, title, sizeof(other));
        for (int y = 80; y < 100; ++y) memset(title + y * W + 200, 2, 30);
        dm1_modern_title_draw(other, (const uint8_t (*)[3])palette, a);
        CHECK(a[0] == 255 && a[1] == 0 && a[3] == 255);
        for (int x = 0; x < W * T; ++x) {
            const int red = a[((size_t)100 * T * W * T + x) * 4u];
            between += red > 40 && red < 215;
        }
        CHECK(between >= 2 && between <= 12);
        dm1_modern_title_draw(title, (const uint8_t (*)[3])palette, a);
        palette[200][0] = 1;
        dm1_modern_title_draw(title, (const uint8_t (*)[3])palette, b);
        CHECK(!memcmp(a, b, bytes));
        /* A film: two shades of gray in speckles become one, the edge to red
         * stays sharp, and a changed part again looks as a new page. */
        palette[201][0] = palette[201][1] = palette[201][2] = 90;
        palette[202][0] = palette[202][1] = palette[202][2] = 120;
        for (int y = 0; y < H; ++y) for (int x = 0; x < W; ++x)
            other[y * W + x] = x < 100 ? 5 : (uint8_t)(201 + ((x * 7 + y * 13 + x * y) % 5 < 2));
        dm1_modern_film_draw(other, (const uint8_t (*)[3])palette, a);
        int least = 255, most = 0;
        for (int y = 60 * T; y < 140 * T; ++y) for (int x = 110 * T; x < 300 * T; ++x) {
            const int v = a[((size_t)y * W * T + x) * 4u];
            least = v < least ? v : least;
            most = v > most ? v : most;
        }
        CHECK(least > 90 && most < 120 && most - least < 15);
        {
            const uint8_t *row = a + (size_t)100 * T * W * T * 4u;
            CHECK(row[(98 * T) * 4 + 1] < 12 && row[(102 * T) * 4 + 1] > 90);
        }
        for (int y = 80; y < 100; ++y) memset(other + y * W + 200, 2, 30);
        dm1_modern_film_draw(other, (const uint8_t (*)[3])palette, a);
        palette[200][0] = 2;
        dm1_modern_film_draw(other, (const uint8_t (*)[3])palette, b);
        CHECK(!memcmp(a, b, bytes));
        free(a);
        free(b);
    }
    free(shut);
    free(moved);
    free(again);
    if (failures) return 1;
    puts("painted entrance and title: ok");
    return 0;
}
