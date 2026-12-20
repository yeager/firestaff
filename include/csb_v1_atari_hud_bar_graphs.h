#ifndef CSB_V1_ATARI_HUD_BAR_GRAPHS_H
#define CSB_V1_ATARI_HUD_BAR_GRAPHS_H

#include <stddef.h>
#include <stdint.h>

typedef struct CSB_V1_AtariHudChampionBars {
    int16_t current[3]; /* ReDMCSB CHAMDRAW.C F0287 draw order: health, stamina, mana */
    int16_t maximum[3];
    int statistics_enabled; /* F0292 MASK0x0100_STATISTICS */
    int present;
} CSB_V1_AtariHudChampionBars;

/* Apply the original Atari ST F0287 bar bitmasks to a 320x200 indexed frame.
 * G0055/G0056 values are the Atari MEDIA009 source tables from DATA.C. */
int csb_v1_atari_hud_draw_bar_graphs(
    uint8_t *framebuffer, size_t framebuffer_size,
    const CSB_V1_AtariHudChampionBars champions[4]);

/* ReDMCSB CASTER.C F0394 copies the second and third C011 rows
 * to C013, excluding the first scanline of each 96x12 row. */
int csb_v1_atari_hud_copy_spell_strip_rows(
    uint8_t *framebuffer, size_t framebuffer_size,
    const uint8_t *strip, size_t strip_size, int width, int height);

/* ReDMCSB SPELDRAW.C F0393 and BASE.C F0006: the Atari highlight
 * inverts only bit 2 of each indexed pixel in the caster tab rectangles. */
int csb_v1_atari_hud_highlight_spell_tabs(
    uint8_t *framebuffer, size_t framebuffer_size, int caster,
    unsigned living_champion_mask);

/* Atari TEXT.C F0040 replaces five glyph pixels per row. The sixth
 * column is a spacer and remains unchanged even with an opaque background. */
void csb_v1_atari_hud_draw_char(uint8_t *framebuffer, int stride, const uint8_t *font,
                                int x, int y, uint8_t ch,
                                uint8_t foreground, uint8_t background);

/* Atari MEDIA009 PANEL.C F0343/F0344, inclusive rectangle widths. */
typedef struct CSB_V1_AtariFoodWaterBar {
    int width;
    uint8_t color;
} CSB_V1_AtariFoodWaterBar;
int csb_v1_atari_food_water_bar(int amount, uint8_t normal_color,
                                CSB_V1_AtariFoodWaterBar *out);

#endif
