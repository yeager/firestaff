#include "csb_v1_atari_hud_bar_graphs.h"

#include <string.h>

enum { SCREEN_WIDTH = 320, SCREEN_HEIGHT = 200, BAR_TOP = 2, BAR_ROWS = 25 };

/* ReDMCSB DATA.C G0055/G0056, MEDIA009 Atari ST. Index order is the order
 * F0287 computes heights: health, stamina, mana. Each mask word covers one
 * 16-pixel planar group; the second word is the adjacent group at +8 bytes. */
static const uint16_t k_masks[4][3][2] = {
    {{0x0003u, 0xc000u}, {0x0780u, 0x0000u}, {0x000fu, 0x0000u}},
    {{0x1e00u, 0x0000u}, {0x003cu, 0x0000u}, {0x7800u, 0x0000u}},
    {{0x00f0u, 0x0000u}, {0x0001u, 0xe000u}, {0x03c0u, 0x0000u}},
    {{0x0007u, 0x8000u}, {0x0f00u, 0x0000u}, {0x001eu, 0x0000u}}
};

static const uint16_t k_byte_offsets[4][3] = {
    {16u, 24u, 24u}, {56u, 56u, 64u},
    {88u, 88u, 96u}, {120u, 128u, 128u}
};

static const uint8_t k_champion_colors[4] = {7u, 11u, 8u, 14u};

static int bar_height(int16_t current, int16_t maximum, unsigned *out)
{
    uint32_t scaled;
    if (!out || (current > 0 && maximum <= 0)) return 0;
    if (current <= 0) {
        *out = 0u;
        return 1;
    }
    /* F0287 truncates the division in 10-bit fixed point first, then
     * rounds the resulting fractional bits upward. */
    scaled = (((uint32_t)current << 10) * BAR_ROWS) / maximum;
    *out = (unsigned)((scaled + 1023u) >> 10);
    if (*out > BAR_ROWS) *out = BAR_ROWS;
    return 1;
}

static void draw_mask_word(uint8_t *framebuffer, unsigned x_group,
                           uint16_t mask, unsigned y, uint8_t color)
{
    unsigned bit;
    for (bit = 0u; bit < 16u; ++bit) {
        if ((mask & (uint16_t)(0x8000u >> bit)) != 0u) {
            const unsigned x = x_group * 16u + bit;
            if (x < SCREEN_WIDTH && y < SCREEN_HEIGHT)
                framebuffer[(size_t)y * SCREEN_WIDTH + x] = color;
        }
    }
}

int csb_v1_atari_hud_draw_bar_graphs(
    uint8_t *framebuffer, size_t framebuffer_size,
    const CSB_V1_AtariHudChampionBars champions[4])
{
    unsigned heights[4][3];
    unsigned enabled = 0u;
    unsigned champion;

    if (!framebuffer || framebuffer_size < SCREEN_WIDTH * SCREEN_HEIGHT ||
        !champions) return 0;
    /* Validate every bar before touching the destination. This preserves
     * atomic failure without copying the complete framebuffer onto the stack. */
    for (champion = 0u; champion < 4u; ++champion) {
        unsigned stat;
        if (!champions[champion].present ||
            !champions[champion].statistics_enabled) continue;
        enabled |= 1u << champion;
        for (stat = 0u; stat < 3u; ++stat) {
            if (stat == 2u && champions[champion].current[stat] > 0 &&
                champions[champion].current[stat] >
                    champions[champion].maximum[stat]) {
                heights[champion][stat] = BAR_ROWS;
            } else if (!bar_height(champions[champion].current[stat],
                                   champions[champion].maximum[stat],
                                   &heights[champion][stat])) {
                return 0;
            }
        }
    }
    for (champion = 0u; champion < 4u; ++champion) {
        unsigned stat;
        if (!(enabled & (1u << champion))) continue;
        for (stat = 0u; stat < 3u; ++stat) {
            unsigned mask_part;
            unsigned row;
            const unsigned x_group = k_byte_offsets[champion][stat] / 8u;
            for (row = 0u; row < BAR_ROWS; ++row) {
                const unsigned source_line = BAR_ROWS - 1u - row;
                const uint8_t color = heights[champion][stat] > source_line
                    ? k_champion_colors[champion] : 12u;
                for (mask_part = 0u; mask_part < 2u; ++mask_part) {
                    draw_mask_word(framebuffer, x_group + mask_part,
                                   k_masks[champion][stat][mask_part],
                                   BAR_TOP + row, color);
                }
            }
        }
    }
    return 1;
}

int csb_v1_atari_hud_copy_spell_strip_rows(
    uint8_t *framebuffer, size_t framebuffer_size,
    const uint8_t *strip, size_t strip_size, int width, int height)
{
    /* ReDMCSB CASTER.C F0394: 8112 and 10032 are the starts of
     * screen rows 50 and 62 at x=224 in the 160-byte planar screen.
     * Each loop increments both pointers before copying 11 lines. */
    if (!framebuffer || framebuffer_size < SCREEN_WIDTH * SCREEN_HEIGHT ||
        !strip || width != 96 || height != 36 || strip_size < 96u * 36u)
        return 0;
    for (unsigned row = 1u; row <= 2u; ++row) {
        for (unsigned line = 1u; line < 12u; ++line) {
            unsigned y = 38u + row * 12u + line;
            memcpy(framebuffer + y * SCREEN_WIDTH + 224u,
                   strip + (row * 12u + line) * 96u, 96u);
        }
    }
    return 1;
}

int csb_v1_atari_hud_highlight_spell_tabs(
    uint8_t *framebuffer, size_t framebuffer_size, int caster,
    unsigned living_champion_mask)
{
    if (!framebuffer || framebuffer_size < SCREEN_WIDTH * SCREEN_HEIGHT ||
        caster < 0 || caster >= 4) return 0;
    for (int index = 0; index < 4; ++index) {
        int left = 233 + 14 * index;
        int right;
        if (index != caster && !(living_champion_mask & (1u << index))) continue;
        if (index > caster) left += 33;
        right = index == caster ? left + 44 : left + 11;
        for (int y = 42; y <= (index == caster ? 49 : 48); ++y)
            for (int x = left; x <= right; ++x)
                framebuffer[y * SCREEN_WIDTH + x] ^= 4u;
    }
    return 1;
}

/* F0344 adds 1024, limits the full bar to 3071, then shifts by 5.
 * F0343 includes both endpoints, so its rectangle is width + 1 pixels. */
int csb_v1_atari_food_water_bar(int amount, uint8_t normal_color,
                                CSB_V1_AtariFoodWaterBar *out)
{
    int scaled;
    if (!out || amount < -1024 || amount > 2048) return 0;
    scaled = amount + 1024;
    if (scaled == 3072) scaled = 3071;
    out->width = (scaled >> 5) + 1;
    out->color = amount < -512 ? 8u : amount < 0 ? 11u : normal_color;
    return 1;
}

/* ReDMCSB TEXT.C F0040:498-541 uses a five-pixel mask and advances
 * six pixels. Its mask preserves the spacer, including for opaque text.
 * The original 1024x6 font has 128 byte-aligned glyphs per row. */
void csb_v1_atari_hud_draw_char(uint8_t *framebuffer, int stride, const uint8_t *font,
                                int x, int y, uint8_t ch,
                                uint8_t foreground, uint8_t background)
{
    if (!framebuffer || stride < SCREEN_WIDTH || !font || ch >= 128u) return;
    for (int row = 0; row < 6; ++row) {
        for (int col = 0; col < 5; ++col) {
            int px = x + col, py = y + row;
            unsigned bit = (unsigned)ch * 8u + 3u + (unsigned)col;
            if (px < 0 || px >= SCREEN_WIDTH || py < 0 || py >= SCREEN_HEIGHT)
                continue;
            framebuffer[(size_t)py * (size_t)stride + (size_t)px] =
                (font[row * 128 + bit / 8u] & (0x80u >> (bit % 8u))) ?
                foreground : background;
        }
    }
}
