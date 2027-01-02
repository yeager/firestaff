/* Pictures for fixed parts of the source page. The drawn pattern is invented;
 * the patterns of the game are only checked for their pictures. */
#include "m11_modern_hud_scaler.h"
#include "m11_modern_item_pictures.h"
#include "m11_modern_page_pictures.h"

#include <stdio.h>
#include <string.h>

enum { S = 4, LINE = 320 * S * 4, BYTES = 200 * S * LINE };
static uint8_t page[320 * 200], palette[256][3];
static uint8_t out[BYTES], again[BYTES];
static int failures;

#define CHECK(c) do { if (!(c)) { \
    fprintf(stderr, "line %d: %s\n", __LINE__, #c); ++failures; } } while (0)

static const struct {
    uint64_t pattern;
    const char *name;
    int x, y, width, height, groundX, groundY, inkX, inkY, inked, only;
} GAME[] = {
#include "m11_modern_page_patterns.inc"
};

static void put(int left, int top, uint8_t clear, uint8_t ink)
{
    for (int y = 0; y < 16; ++y) for (int x = 0; x < 16; ++x)
        page[(top + y) * 320 + left + x] = (x * x + 3 * y) % 5 < 2 ? ink : clear;
}

static int draw(M11_ModernHudScaler *s, int skip, uint8_t *to)
{
    return m11_modern_hud_draw_page(s, page, (const uint8_t (*)[3])palette, 0, 33, skip, S, to);
}

/* Both drawings have the same pixels outside a part's rectangle, but for two
 * source pixels beside it, which blend with what is under the picture. */
static int same_outside(const M11_PagePart *part)
{
    for (int y = 0; y < 200 * S; ++y) for (int x = 0; x < 320 * S; ++x) {
        if (part && x >= (part->x - 2) * S && x < (part->x + part->width + 2) * S &&
            y >= (part->y - 2) * S && y < (part->y + part->height + 2) * S) continue;
        if (memcmp(out + y * LINE + x * 4, again + y * LINE + x * 4, 4)) return 0;
    }
    return 1;
}

int main(void)
{
    M11_PagePart parts[M11_PAGE_PARTS];
    M11_ModernHudScaler s = {0}, fresh = {0};
    int x = 0, y = 0;
    for (int i = 0; i < 256; ++i) memset(palette[i], i * 20 % 256, 3);
    palette[5][0] = 200;

    for (size_t i = 0; i < sizeof(GAME) / sizeof(GAME[0]); ++i) {
        int width = 0, height = 0, solid = 0;
        if (GAME[i].inked == M11_PAGE_FLOW) continue;
        const uint8_t *rgba = m11_modern_page_picture(GAME[i].name, &width, &height);
        for (int k = 0; rgba && k < width * height; ++k) solid += rgba[4 * k + 3] > 40;
        if (!rgba || solid < width * height / 20) {
            fprintf(stderr, "picture %s is missing or empty\n", GAME[i].name);
            ++failures;
        }
        /* The same pattern twice is told apart by a color, tried first. */
        for (size_t j = 0; j < i; ++j)
            CHECK(GAME[i].pattern != GAME[j].pattern || (GAME[j].only && !GAME[i].only));
    }

    static const char *const OTHERS[] = {"page-champion-0", "page-champion-1", "page-champion-2",
        "page-champion-3", "page-squad-champion-0", "page-squad-champion-1", "page-squad-champion-2",
        "page-squad-champion-3", "page-squad-ground-0", "page-squad-ground-1", "page-squad-ground-2",
        "page-squad-ground-3", "page-squad-ground-4", "page-squad-ground-5",
        "page-squad-bubble-ready-high", "page-squad-bubble-ready-low", "page-squad-bubble-chosen-high",
        "page-squad-bubble-chosen-low", "page-squad-card-hand-high", "page-squad-card-hand-low",
        "page-squad-card-plain-high", "page-squad-card-plain-low"};
    for (size_t i = 0; i < sizeof(OTHERS) / sizeof(OTHERS[0]); ++i) {
        int width = 0, height = 0;
        CHECK(m11_modern_page_picture(OTHERS[i], &width, &height) && width >= 200 && height >= 150);
    }

    /* Found wherever it is, in any colors, also exchanged ones. */
    memset(page, 9, sizeof(page));
    put(0, 0, 1, 2);
    const uint64_t pattern = m11_modern_page_pattern(page, 320);
    static const int places[][2] = {{0, 0}, {304, 184}, {17, 100}, {250, 3}};
    for (int i = 0; i < 4; ++i) {
        memset(page, 9, sizeof(page));
        put(places[i][0], places[i][1], (uint8_t)(i & 1 ? 5 : 12), (uint8_t)(i & 1 ? 12 : 5));
        CHECK(m11_modern_page_search(page, pattern, &x, &y) && x == places[i][0] && y == places[i][1]);
        CHECK(m11_modern_page_parts(page, page, 0, 33, 0, parts) == 1);
        CHECK(parts[0].x == x + 1 && parts[0].y == y + 2 && parts[0].inked);
        CHECK(parts[0].ground == (i & 1 ? 5 : 12) && parts[0].ink == (i & 1 ? 12 : 5));
    }
    page[3 * 320 + 250] ^= 1; /* One other pixel, and it is something else. */
    CHECK(!m11_modern_page_search(page, pattern, &x, &y));
    CHECK(!m11_modern_page_parts(page, page, 0, 33, 0, parts));

    /* Inside the dungeon view nothing is replaced. */
    memset(page, 9, sizeof(page));
    put(100, 80, 12, 5);
    CHECK(m11_modern_page_parts(page, page, 0, 33, 0, parts) == 1);
    CHECK(!m11_modern_page_parts(page, page, 0, 33, 1, parts));

    /* The picture covers its rectangle only, comes back after a change beside
     * it, and gives way to the page's own pixels when the part goes. */
    CHECK(draw(&s, 0, out));
    page[0] = 3;
    page[82 * 320 + 99] = 3;
    CHECK(draw(&s, 0, out) && draw(&fresh, 0, again) && !memcmp(out, again, sizeof(out)));
    CHECK(m11_modern_page_parts(page, page, 0, 33, 0, parts) == 1);
    {
        /* The same page enlarged without the picture. */
        static uint8_t plain[320 * 200];
        const M11_HudRect view = {0, 33, 224, 136};
        M11_ModernHudScaler flat = {0};
        memcpy(plain, page, sizeof(plain));
        CHECK(m11_modern_hud_scaler_draw(&flat, plain, 320, 200, (const uint8_t (*)[3])palette,
            &view, 0, S, again, LINE));
        CHECK(same_outside(&parts[0]) && !same_outside(NULL));
        m11_modern_hud_scaler_destroy(&flat);
    }
    put(100, 80, 12, 12);
    m11_modern_hud_scaler_destroy(&fresh);
    CHECK(draw(&s, 0, out) && draw(&fresh, 0, again) && !memcmp(out, again, sizeof(out)));

    /* The dark shape on an attack button, also while the button is greyed out. */
    memset(page, 0, sizeof(page));
    for (int row = 86; row < 121; ++row) memset(page + row * 320 + 255, 4, 20);
    for (int row = 98; row < 106; ++row) memset(page + row * 320 + 262, 0, 6);
    m11_modern_page_note_shape(page, 320, 200, 33, 257, 95);
    CHECK(m11_modern_page_parts(page, page, 0, 33, 1, parts) == 1 && parts[0].ground == 4);
    CHECK(parts[0].x == 257 && parts[0].y == 95 && parts[0].inked == M11_PAGE_DARK);
    m11_modern_hud_scaler_destroy(&fresh);
    CHECK(draw(&fresh, 1, out));
    for (int row = 86; row < 121; ++row) for (int k = 255; k < 275; ++k)
        if ((row ^ k) & 1) page[row * 320 + k] = 0;
    CHECK(!m11_modern_page_parts(page, page, 0, 33, 1, parts));
    CHECK(draw(&fresh, 1, again));
    {
        const size_t corner = (size_t)(95 * S + 1) * LINE + (257 * S + 1) * 4;
        int darker = 0;
        for (int k = 0; k < 16 * S; ++k) darker += again[corner + (size_t)k * LINE] == out[corner] * 3 / 5;
        CHECK(out[corner] == palette[4][0] && darker > 12 * S);
    }
    page[100 * 320 + 258] = 7;
    CHECK(!m11_modern_page_parts(page, page, 0, 33, 1, parts));

    /* Dungeon Master II's party board: its ground, a champion and a corner. */
    {
        M11_PageSquad squad = {.x = 253, .y = 62, .ground = 2};
        const size_t shoulder = (size_t)((66 + 9) * S + S / 2) * LINE + (256 * S + S / 2) * 4;
        squad.champions[0].shown = squad.corners[0].shown = 1;
        squad.champions[0].x = 254;
        squad.champions[0].y = 65;
        squad.champions[0].cloth = 5;
        squad.corners[0].x = 229;
        squad.corners[0].y = 62;
        memset(page, 0, sizeof(page));
        page[70 * 320 + 260] = 3;
        m11_modern_page_note_squad(page, 320, &squad);
        CHECK(m11_modern_page_parts(page, page, 0, 40, 1, parts) == 4);
        CHECK(parts[0].x == 229 && parts[2].width == 43 && parts[3].over == 100 && parts[3].ink == 5);
        m11_modern_hud_scaler_destroy(&fresh);
        CHECK(draw(&fresh, 1, out));
        CHECK(out[shoulder] > out[shoulder + 1] * 3 / 2); /* In the color of the clothes. */
        /* Drawn again over what was there, it looks the same. */
        page[70 * 320 + 260] = 6;
        m11_modern_page_note_squad(page, 320, &squad);
        CHECK(draw(&fresh, 1, again) && !memcmp(out, again, sizeof(out)));
        squad.champions[0].faint = 1;
        m11_modern_page_note_squad(page, 320, &squad);
        m11_modern_hud_scaler_destroy(&fresh);
        CHECK(draw(&fresh, 1, again));
        CHECK(memcmp(again + shoulder, out + shoulder, 3) && !memcmp(again, out, 62 * S * LINE));
        /* Dark while the party sleeps, and known all the same. */
        static uint8_t light[sizeof(page)];
        memcpy(light, page, sizeof(page));
        memset(page + 120 * 320, 0, 80 * 320);
        put(260, 130, 12, 5);
        m11_modern_page_note_dimming(page, 320, 200, 0, 250, 125, 60, 40);
        for (int row = 62; row < 165; ++row) for (int k = 229; k < 310; ++k)
            if (!((row ^ k) & 1)) page[row * 320 + k] = 0;
        CHECK(m11_modern_page_parts(page, page, 0, 40, 1, parts) == 5);
        CHECK(parts[0].x == 261 && parts[0].greyed && parts[3].greyed && parts[4].greyed);
        page[140 * 320 + 300] = 3;
        CHECK(m11_modern_page_parts(page, page, 0, 40, 1, parts) == 4);
        memcpy(page, light, sizeof(page));
        page[70 * 320 + 260] = 4; /* Something else was drawn on the board. */
        CHECK(m11_modern_page_parts(page, page, 0, 40, 1, parts) == 2);
        page[70 * 320 + 230] = 4;
        CHECK(!m11_modern_page_parts(page, page, 0, 40, 1, parts));
        m11_modern_page_note_squad(page, 320, NULL);
    }

    /* The lines of a large picture become even: a coarse ring lies closer to
     * the circle it was drawn from than without. */
    {
        static uint8_t plain[320 * 200];
        const M11_HudRect view = {0, 33, 224, 136};
        M11_ModernHudScaler flat = {0};
        double error[2] = {0, 0};
        memset(page, 0, sizeof(page));
        for (int row = 60; row < 76; ++row) for (int column = 100; column < 116; ++column)
            page[row * 320 + column] = (row * row + 3 * column) % 7 < 3 ? 1 : 0;
        /* A ring of 2x1 pixels, 21 wide, around 140,90. */
        for (int row = 60; row < 120; ++row) for (int column = 110; column < 170; ++column) {
            const int dx = (column & ~1) + 1 - 140, dy = 2 * row + 1 - 180;
            if (4 * dx * dx + dy * dy < 4 * 21 * 21) page[row * 320 + column] = 5;
        }
        memcpy(plain, page, sizeof(plain));
        CHECK(m11_modern_page_parts(page, page, 0, 33, 0, parts) == 1 && parts[0].inked == M11_PAGE_FLOW);
        CHECK(draw(&s, 0, out));
        CHECK(m11_modern_hud_scaler_draw(&flat, plain, 320, 200, (const uint8_t (*)[3])palette,
            &view, 0, S, again, LINE));
        for (int k = 0; k < 2; ++k) for (int row = 60 * S; row < 120 * S; ++row) for (int column = 118 * S; column < 168 * S; ++column) {
            const double dx = (column + 0.5) / S - 140, dy = (row + 0.5) / S - 90;
            const int in = dx * dx + dy * dy < 21 * 21, seen = (k ? again : out)[row * LINE + column * 4] > 100;
            error[k] += in != seen;
        }
        if (error[0] > error[1] * 0.8) {
            fprintf(stderr, "ring: %g pixels off, %g without\n", error[0], error[1]);
            ++failures;
        }
        CHECK(same_outside(&parts[0]) && !same_outside(NULL));
        /* Nothing is drawn again while it stands, and a change is followed. */
        CHECK(draw(&s, 0, out) && s.rendered == 0);
        palette[5][1] ^= 64;
        page[90 * 320 + 140] = 0;
        m11_modern_hud_scaler_destroy(&fresh);
        CHECK(draw(&s, 0, out) && draw(&fresh, 0, again) && !memcmp(out, again, sizeof(out)));
        memset(page + 60 * 320, 0, 16 * 320);
        m11_modern_hud_scaler_destroy(&fresh);
        CHECK(!m11_modern_page_parts(page, page, 0, 33, 0, parts));
        CHECK(draw(&s, 0, out) && draw(&fresh, 0, again) && !memcmp(out, again, sizeof(out)));
        m11_modern_hud_scaler_destroy(&flat);
    }

    /* An inked picture takes the page's color, and keeps its clear corners. */
    {
        static const uint8_t grey[2][2][4] = {{{64, 64, 64, 255}, {0, 0, 0, 0}},
                                              {{128, 128, 128, 255}, {255, 255, 255, 255}}};
        const M11_PagePart part = {10, 10, 2, 2, 7, 5, 1, grey[0][0], 2, 2};
        memset(out, 0, sizeof(out));
        m11_modern_page_draw(&part, (const uint8_t (*)[3])palette, S, out);
        const uint8_t *at = out + 10 * S * LINE + 10 * S * 4;
        CHECK(at[0] == 100 && at[1] == palette[5][1] / 2 && at[3] == 255);
        CHECK(at[S * 4] == palette[7][0]);
        CHECK(at[S * LINE] == 200 && at[S * LINE + S * 4] == 255);
        CHECK(!at[2 * S * 4 + 3] && !at[2 * S * LINE + 3]);
    }
    m11_modern_hud_scaler_destroy(&s);
    m11_modern_hud_scaler_destroy(&fresh);
    if (failures) return 1;
    puts("m11_modern_page_pictures: ok");
    return 0;
}
