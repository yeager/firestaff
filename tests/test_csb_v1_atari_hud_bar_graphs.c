#include "csb_v1_atari_hud_bar_graphs.h"

#include <stdio.h>
#include <string.h>

enum { WIDTH = 320, HEIGHT = 200 };

static int expect_pixel(const uint8_t *pixels, int x, int y,
                        uint8_t expected, const char *name)
{
    const uint8_t actual = pixels[y * WIDTH + x];
    if (actual == expected) return 1;
    fprintf(stderr, "%s: pixel(%d,%d)=%u expected %u\n",
            name, x, y, actual, expected);
    return 0;
}

int main(void)
{
    /* F0040's five-pixel mask must leave column six intact. */
    {
        uint8_t glyphs[768] = {0};
        uint8_t frame[WIDTH * HEIGHT];
        memset(frame, 9, sizeof(frame));
        glyphs[65] = 0x11u;
        csb_v1_atari_hud_draw_char(frame, WIDTH, glyphs, 12, 14, 65u, 13u, 12u);
        if (!expect_pixel(frame, 12, 14, 13u, "glyph foreground") ||
            !expect_pixel(frame, 13, 14, 12u, "opaque background") ||
            !expect_pixel(frame, 16, 14, 13u, "last glyph pixel") ||
            !expect_pixel(frame, 17, 14, 9u, "spacer preserved") ||
            !expect_pixel(frame, 17, 19, 9u, "spacer last row") ||
            !expect_pixel(frame, 18, 14, 9u, "next cell untouched")) return 6;
    }

    /* Padded framebuffers keep their row padding and use the supplied stride. */
    {
        uint8_t glyphs[768] = {0};
        uint8_t frame[(WIDTH + 8) * HEIGHT];
        memset(frame, 9, sizeof(frame));
        glyphs[65] = 0x10u;
        csb_v1_atari_hud_draw_char(frame, WIDTH + 8, glyphs,
                                   0, 1, 65u, 13u, 12u);
        if (frame[WIDTH + 8] != 13u || frame[WIDTH] != 9u ||
            frame[WIDTH + 8 + 5] != 9u) return 7;
    }

    CSB_V1_AtariFoodWaterBar food_bar;
    if (!csb_v1_atari_food_water_bar(-1024, 5u, &food_bar) ||
        food_bar.width != 1 || food_bar.color != 8u ||
        !csb_v1_atari_food_water_bar(-513, 5u, &food_bar) ||
        food_bar.width != 16 || food_bar.color != 8u ||
        !csb_v1_atari_food_water_bar(-512, 5u, &food_bar) ||
        food_bar.width != 17 || food_bar.color != 11u ||
        !csb_v1_atari_food_water_bar(-1, 5u, &food_bar) ||
        food_bar.width != 32 || food_bar.color != 11u ||
        !csb_v1_atari_food_water_bar(0, 14u, &food_bar) ||
        food_bar.width != 33 || food_bar.color != 14u ||
        !csb_v1_atari_food_water_bar(2048, 14u, &food_bar) ||
        food_bar.width != 96 || food_bar.color != 14u ||
        csb_v1_atari_food_water_bar(-1025, 5u, &food_bar) ||
        csb_v1_atari_food_water_bar(2049, 5u, &food_bar)) return 5;

    uint8_t pixels[WIDTH * HEIGHT];
    CSB_V1_AtariHudChampionBars champions[4];

    memset(pixels, 3, sizeof(pixels));
    memset(champions, 0, sizeof(champions));
    champions[0].present = 1;
    champions[0].statistics_enabled = 1;
    champions[0].current[0] = 50u;
    champions[0].maximum[0] = 100u;
    champions[0].current[1] = 100u; /* stamina: F0287's second computed height */
    champions[0].maximum[1] = 100u;
    champions[0].current[2] = 0u; /* mana: F0287's third computed height */
    champions[0].maximum[2] = 100u;
    if (!csb_v1_atari_hud_draw_bar_graphs(pixels, sizeof(pixels), champions))
        return 1;
    /* G0056 health offset 16 and G0055 masks place the bar at x=46..49. */
    if (!expect_pixel(pixels, 46, 2, 12u, "health empty top") ||
        !expect_pixel(pixels, 46, 13, 12u, "health empty mid") ||
        !expect_pixel(pixels, 46, 14, 7u, "health filled boundary") ||
        !expect_pixel(pixels, 46, 26, 7u, "health filled bottom") ||
        !expect_pixel(pixels, 53, 2, 7u, "stamina full") ||
        !expect_pixel(pixels, 53, 26, 7u, "stamina full bottom") ||
        !expect_pixel(pixels, 60, 2, 12u, "mana empty") ||
        !expect_pixel(pixels, 60, 26, 12u, "mana zero") ||
        !expect_pixel(pixels, 40, 2, 3u, "outside G0055 remains untouched"))
        return 2;

    memset(pixels, 3, sizeof(pixels));
    champions[0].statistics_enabled = 0;
    if (!csb_v1_atari_hud_draw_bar_graphs(pixels, sizeof(pixels), champions) ||
        pixels[46 + WIDTH * 2] != 3u) return 3;

    champions[0].statistics_enabled = 1;
    champions[0].current[0] = 1u;
    champions[0].maximum[0] = 0u;
    memset(pixels, 3, sizeof(pixels));
    if (csb_v1_atari_hud_draw_bar_graphs(pixels, sizeof(pixels), champions) ||
        pixels[46 + WIDTH * 2] != 3u) return 4;
    /* F0287 truncates the fixed point ratio before rounding. Mana
     * saturates before division, including a zero maximum. */
    champions[0].current[0] = 50u;
    champions[0].maximum[0] = 100u;
    champions[0].current[1] = 985u;
    champions[0].maximum[1] = 1026u;
    champions[0].current[2] = 1u;
    champions[0].maximum[2] = 0u;
    if (!csb_v1_atari_hud_draw_bar_graphs(pixels, sizeof(pixels), champions) ||
        !expect_pixel(pixels, 53, 2, 12u, "stamina fixed point top") ||
        !expect_pixel(pixels, 53, 3, 7u, "stamina fixed point fill") ||
        !expect_pixel(pixels, 60, 2, 7u, "mana saturates before division"))
        return 8;
    /* ReDMCSB CHAMDRAW.C F0287 tests each signed current value > 0.
     * A negative value must not wrap to a full bar at the renderer boundary. */
    for (unsigned stat = 0; stat < 3; ++stat) {
        champions[0].current[stat] = -1;
        champions[0].maximum[stat] = 100;
    }
    memset(pixels, 3, sizeof(pixels));
    if (!csb_v1_atari_hud_draw_bar_graphs(pixels, sizeof(pixels), champions) ||
        !expect_pixel(pixels, 46, 26, 12u, "negative health empty") ||
        !expect_pixel(pixels, 53, 26, 12u, "negative stamina empty") ||
        !expect_pixel(pixels, 60, 26, 12u, "negative mana empty")) return 11;
    /* A later invalid champion must leave even earlier bars untouched. */
    memset(pixels, 3, sizeof(pixels));
    champions[3].present = 1;
    champions[3].statistics_enabled = 1;
    champions[3].current[0] = 1;
    champions[3].maximum[0] = 0;
    if (csb_v1_atari_hud_draw_bar_graphs(pixels, sizeof(pixels), champions))
        return 9;
    for (size_t i = 0; i < sizeof(pixels); ++i)
        if (pixels[i] != 3u) return 10;
    /* F0393 selected caster 1: selected [247,291] x [42,49],
     * living caster 0 [233,244], caster 3 [308,319]. F0006
     * toggles only the third Atari bitplane, preserving other bits. */
    memset(pixels, 9, sizeof(pixels));
    if (!csb_v1_atari_hud_highlight_spell_tabs(
            pixels, sizeof(pixels), 1, (1u << 0) | (1u << 1) | (1u << 3)))
        return 5;
    if (!expect_pixel(pixels, 233, 42, 13, "living tab") ||
        !expect_pixel(pixels, 244, 48, 13, "living tab edge") ||
        !expect_pixel(pixels, 245, 48, 9, "tab gap") ||
        !expect_pixel(pixels, 247, 49, 13, "selected tab bottom") ||
        !expect_pixel(pixels, 291, 49, 13, "selected tab right") ||
        !expect_pixel(pixels, 294, 42, 9, "dead tab") ||
        !expect_pixel(pixels, 319, 48, 13, "last living tab") ||
        !expect_pixel(pixels, 319, 49, 9, "unselected bottom"))
        return 6;
    if (csb_v1_atari_hud_highlight_spell_tabs(pixels, sizeof(pixels), 4, 15u) ||
        csb_v1_atari_hud_highlight_spell_tabs(pixels, 10, 0, 1u)) return 7;
    /* F0394 copies only the interior scanlines of C011 rows 1 and 2.
     * Every other pixel remains owned by C009 or the surrounding HUD. */
    {
        uint8_t strip[96 * 36];
        for (size_t i = 0; i < sizeof(strip); ++i) strip[i] = (uint8_t)(i % 251u);
        memset(pixels, 0xaau, sizeof(pixels));
        if (csb_v1_atari_hud_copy_spell_strip_rows(
                pixels, sizeof(pixels), strip, sizeof(strip)-1u, 96, 36) ||
            pixels[51 * WIDTH + 224] != 0xaau) return 12;
        if (!csb_v1_atari_hud_copy_spell_strip_rows(
                pixels, sizeof(pixels), strip, sizeof(strip), 96, 36)) return 13;
        for (int y = 0; y < HEIGHT; ++y) for (int x = 0; x < WIDTH; ++x) {
            int copied = x >= 224 && ((y >= 51 && y <= 61) ||
                                      (y >= 63 && y <= 73));
            uint8_t expected = copied ? strip[(y - 38) * 96 + x - 224] : 0xaau;
            if (pixels[y * WIDTH + x] != expected) return 14;
        }
    }
    puts("PASS: Atari F0287 bar graph masks, heights, colors and admission");
    return 0;
}
