#include "csb_v1_fmtowns_utility_render.h"

#include "csb_v1_fmtowns_graphics_dat.h"
#include "csb_v1_fmtowns_portrait.h"
#include "fmtowns_bios_host.h"
#include "fmtowns_tbios_shim.h"

#include <stdio.h>
#include <string.h>

enum {
    C00_BLACK = 0,
    C01_DARK_GRAY = 1,
    C02_LIGHT_GRAY = 2,
    C03_DARK_BROWN = 3,
    C08_RED = 8,
    C09_GOLD = 9,
    C12_DARKEST_GRAY = 12,
    C15_WHITE = 15,
    C06_FONT_GLYPHS = 70,
    C06_FONT_ROWS = 6,
    C06_FONT_BITS = 5
};

typedef struct C06_Box { int left, right, top, bottom; } C06_Box;

static size_t c06_text_length(const char *text, size_t maximum)
{
    size_t length = 0u;
    while (length < maximum && text[length] != '\0') ++length;
    return length;
}

static uint32_t fnv1a(const uint8_t *bytes, size_t count)
{
    uint32_t hash = 2166136261u;
    size_t index;
    for (index = 0u; index < count; ++index) {
        hash ^= bytes[index];
        hash *= 16777619u;
    }
    return hash;
}

static void fill(C06_Box box, uint8_t color, uint8_t *pixels)
{
    int x, y;
    if (box.left < 0) box.left = 0;
    if (box.top < 0) box.top = 0;
    if (box.right >= (int)CSB_V1_FMTOWNS_UTILITY_SCREEN_WIDTH)
        box.right = (int)CSB_V1_FMTOWNS_UTILITY_SCREEN_WIDTH - 1;
    if (box.bottom >= (int)CSB_V1_FMTOWNS_UTILITY_SCREEN_HEIGHT)
        box.bottom = (int)CSB_V1_FMTOWNS_UTILITY_SCREEN_HEIGHT - 1;
    for (y = box.top; y <= box.bottom; ++y)
        for (x = box.left; x <= box.right; ++x)
            pixels[(size_t)y * CSB_V1_FMTOWNS_UTILITY_SCREEN_WIDTH + x] = color;
}

/* CEDT006.C F7029/F7030 first shrinks the line box for a negative
 * width, then expands it by the absolute width. Fill strips occupy the
 * expanded area outside the line box. Scale is two on the F31J surface. */
static void draw_source_box(C06_Box box, int width, int scale,
                            uint8_t fill_color, uint8_t line_color,
                            uint8_t *pixels,
                            void (*paint)(C06_Box, uint8_t, uint8_t *))
{
    C06_Box outer;
    if (width < 0) {
        box.left -= width * scale;
        box.right += width * scale;
        box.top -= width * scale;
        box.bottom += width * scale;
        width = -width;
    }
    paint(box, line_color, pixels);
    if (!width) return;
    outer = (C06_Box){box.left - width * scale, box.right + width * scale,
                      box.top - width * scale, box.bottom + width * scale};
    paint((C06_Box){outer.left, box.left - 1, outer.top, outer.bottom}, fill_color, pixels);
    paint((C06_Box){box.right + 1, outer.right, outer.top, outer.bottom}, fill_color, pixels);
    paint((C06_Box){outer.left, outer.right, outer.top, box.top - 1}, fill_color, pixels);
    paint((C06_Box){outer.left, outer.right, box.bottom + 1, outer.bottom}, fill_color, pixels);
}

static void source_filled_box(C06_Box box, int width, uint8_t fill_color,
                              uint8_t line_color, uint8_t *pixels)
{
    draw_source_box(box, width, 1, fill_color, line_color, pixels, fill);
}

/* ReDMCSB CEDTTXT.C F7338: six rows in the 70-glyph C06 font. */
/* F7338 copies six pixels starting at bit 3 of each eight-bit
 * expanded glyph. The sixth pixel is bit 7 of the next glyph. F7337
 * leaves the 16-pixel row padding in the zero-initialized G7170 buffer
 * untouched, so the final glyph's sixth pixel is palette index zero. */
static uint8_t c06_font_pixel(const CSB_V1_FmtownsUtilityFontReceipt *font,
                               unsigned int row, uint8_t character,
                               unsigned int column, uint8_t foreground,
                               uint8_t background)
{
    size_t glyph = (size_t)character - 0x20u;
    size_t offset = (size_t)row * C06_FONT_GLYPHS + glyph;
    if (column < C06_FONT_BITS)
        return font->source_bytes[offset] & (0x10u >> column)
            ? foreground : background;
    if (glyph + 1u == C06_FONT_GLYPHS) return 0u;
    return font->source_bytes[offset + 1u] & 0x80u ? foreground : background;
}

static void text(const CSB_V1_FmtownsUtilityFontReceipt *font, int x, int y,
                 uint8_t foreground, uint8_t background,
                 const uint8_t *string, size_t max_bytes, uint8_t *pixels)
{
    size_t index;
    if (!font || !string) return;
    for (index = 0u; index < max_bytes && string[index] != 0u; ++index) {
        uint8_t character = string[index];
        int row, column;
        if (character < 0x20u || character >= 0x20u + C06_FONT_GLYPHS) {
            x += 6;
            continue;
        }
        for (row = 0; row < C06_FONT_ROWS; ++row) {
            for (column = 0; column <= C06_FONT_BITS; ++column) {
                C06_Box pixel = { x + column, x + column, y - 4 + row,
                                  y - 4 + row };
                fill(pixel, c06_font_pixel(font, (unsigned int)row, character,
                                           (unsigned int)column, foreground,
                                           background), pixels);
            }
        }
        x += 6;
    }
}

static const uint8_t *menu_label(const CSB_V1_FmtownsUtilityMenuReceipt *menu,
                                 unsigned int index, size_t *out_max)
{
    uint16_t offset;
    if (!menu || index >= CSB_V1_FMTOWNS_UTILITY_MENU_ACTION_COUNT) return NULL;
    offset = menu->label_offsets[index];
    if (offset >= menu->source_size) return NULL;
    if (out_max) *out_max = menu->source_size - offset;
    return menu->source_bytes + offset;
}

static void button(C06_Box box, const uint8_t *label, size_t label_max,
                   const CSB_V1_FmtownsUtilityFontReceipt *font,
                   uint8_t *pixels)
{
    size_t chars = 0u;
    while (chars < label_max && label[chars] != 0u) ++chars;
    source_filled_box(box, 2, C02_LIGHT_GRAY, C00_BLACK, pixels);
    text(font, (box.left + box.right) / 2 - (int)(chars * 6u) / 2,
         box.bottom - 2, C15_WHITE, C00_BLACK, label, chars, pixels);
}

/* F7072 calls F7030(G2256, -2, white, darkest gray). F7070 centers
 * each line at G7031 and advances by F7342's 13-pixel line height. */
static void c06_dialog_frame(uint8_t *pixels)
{
    /* F7072 passes G2256 to F7030 with width -2. */
    source_filled_box((C06_Box){62, 255, 48, 149}, -2, C15_WHITE, 12, pixels);
}

static void c06_dialog_title_ink(const CSB_V1_FmtownsUtilityFontReceipt *font,
                                 const uint8_t *title, size_t capacity,
                                 uint8_t color, uint8_t *pixels)
{
    size_t start = 0u;
    int baseline = 69;
    while (start < capacity && title[start]) {
        size_t end = start;
        while (end < capacity && title[end] && title[end] != '\n') ++end;
        if (end > start)
            text(font, 159 - (int)((end - start) * 6u) / 2, baseline,
                 color, 12, title + start, end - start, pixels);
        if (end == capacity || !title[end]) break;
        start = end + 1u;
        baseline += 13;
    }
}

static void c06_dialog_title(const CSB_V1_FmtownsUtilityFontReceipt *font,
                             const uint8_t *title, size_t capacity,
                             uint8_t *pixels)
{
    c06_dialog_title_ink(font, title, capacity, C15_WHITE, pixels);
}

static int c06_dialog_base(const CSB_V1_FmtownsUtilityHandoffReceipt *handoff,
                           const CSB_V1_FmtownsUtilityFontReceipt *font,
                           uint8_t *pixels, size_t pixel_capacity,
                           CSB_V1_FmtownsUtilityRenderReceipt *out_receipt)
{
    if (out_receipt) memset(out_receipt, 0, sizeof(*out_receipt));
    if (!handoff || !font || !pixels ||
        pixel_capacity < CSB_V1_FMTOWNS_UTILITY_SCREEN_PIXELS ||
        !handoff->valid || !handoff->static_art_verified || !font->valid ||
        handoff->language != CSB_FMTOWNS_SWITCH_ENGLISH ||
        font->language != CSB_FMTOWNS_SWITCH_ENGLISH) return 0;
    memset(pixels, C00_BLACK, CSB_V1_FMTOWNS_UTILITY_SCREEN_PIXELS);
    c06_dialog_frame(pixels);
    return 1;
}

static void c06_japanese_fill(C06_Box box, uint8_t color, uint8_t *pixels)
{
    int x, y;
    if (box.left < 0) box.left = 0;
    if (box.top < 0) box.top = 0;
    if (box.right >= (int)CSB_V1_FMTOWNS_UTILITY_JAPANESE_SCREEN_WIDTH)
        box.right = (int)CSB_V1_FMTOWNS_UTILITY_JAPANESE_SCREEN_WIDTH - 1;
    if (box.bottom >= (int)CSB_V1_FMTOWNS_UTILITY_JAPANESE_SCREEN_HEIGHT)
        box.bottom = (int)CSB_V1_FMTOWNS_UTILITY_JAPANESE_SCREEN_HEIGHT - 1;
    for (y = box.top; y <= box.bottom; ++y)
        for (x = box.left; x <= box.right; ++x)
            pixels[(size_t)y * CSB_V1_FMTOWNS_UTILITY_JAPANESE_SCREEN_WIDTH + x] = color;
}

static void c06_japanese_source_box(C06_Box box, int width, uint8_t fill_color,
                                    uint8_t line_color, uint8_t *pixels)
{
    draw_source_box(box, width, 2, fill_color, line_color, pixels, c06_japanese_fill);
}

/* F7342/F0952 use 8x16 ANK for single bytes and 16x16 for SJIS pairs.
 * The F31J C06 capture presents each logical pixel as a 2x2 block. */
static int c06_japanese_text(int x, int y, uint8_t foreground,
                             uint8_t background, const uint8_t *sjis,
                             size_t byte_count, uint8_t *pixels)
{
    size_t at;
    if (!sjis) return 0;
    for (at = 0u; at < byte_count;) {
        uint8_t glyph[32];
        size_t glyph_size = 0u;
        uint8_t glyph_width = 0u;
        uint8_t glyph_height = 0u;
        int row, column, width;
        uint8_t lead = sjis[at++];
        /* CEDT030.C F0952 returns zero width for these controls. */
        if (lead == 0x1bu || lead == 0x7cu) continue;
        if ((lead >= 0x81u && lead <= 0x9fu) ||
            (lead >= 0xe0u && lead <= 0xfcu)) {
            if (at >= byte_count ||
                fmtowns_bios_host_fetch_sjis_glyph_pc34(
                    lead, sjis[at++], glyph, sizeof(glyph), &glyph_size,
                    &glyph_width, &glyph_height) != FMTOWNS_BIOS_HOST_OK ||
                glyph_size != sizeof(glyph) || glyph_width != 16u ||
                glyph_height != 16u) return 0;
            width = 16;
        } else {
            if (fmtowns_bios_host_current_pc34() != fmtowns_tbios_shim_host_pc34() ||
                !fmtowns_tbios_shim_fetch_ank_glyph_pc34(lead, glyph)) return 0;
            width = 8;
        }
        for (row = 0; row < 16; ++row) {
            for (column = 0; column < width; ++column) {
                const uint8_t bits = glyph[(size_t)row * 2u + (unsigned)column / 8u];
                c06_japanese_fill((C06_Box){x + column * 2, x + column * 2 + 1,
                                             y + row * 2, y + row * 2 + 1},
                                  (bits & (uint8_t)(0x80u >> (column & 7)))
                                      ? foreground : background,
                                  pixels);
            }
        }
        x += width * 2;
    }
    return 1;
}

static int c06_japanese_button(C06_Box box, const uint8_t *sjis,
                               size_t byte_count, uint8_t *pixels)
{
    size_t at;
    const uint8_t *terminator;
    int width = 0;
    if (!sjis) return 0;
    /* F7072 centers the label before its terminator. The final choice
     * may be supplied as a bounded span that includes that terminator. */
    terminator = memchr(sjis, 0, byte_count);
    if (terminator) byte_count = (size_t)(terminator - sjis);
    for (at = 0u; at < byte_count;) {
        uint8_t lead = sjis[at++];
        if (lead == 0x1bu || lead == 0x7cu) continue;
        if ((lead >= 0x81u && lead <= 0x9fu) ||
            (lead >= 0xe0u && lead <= 0xfcu)) {
            if (at >= byte_count) return 0;
            ++at;
            width += 32;
        } else width += 16;
    }
    c06_japanese_source_box(box, 2, C02_LIGHT_GRAY, C00_BLACK, pixels);
    /* F7034 prints at bottom-2. F7339 places Japanese glyphs
     * 14 logical pixels above that baseline. */
    return c06_japanese_text(((box.left / 2 + box.right / 2) / 2) * 2 - width / 2,
                             box.bottom - 33, C15_WHITE, C00_BLACK,
                             sjis, byte_count, pixels);
}

int csb_v1_fmtowns_utility_render_japanese_game_source_dialog(
    const CSB_V1_FmtownsUtilityHandoffReceipt *handoff,
    uint8_t *pixels, size_t pixel_capacity,
    CSB_V1_FmtownsUtilityRenderReceipt *out_receipt)
{
    /* UTILJ P3 0x11990 and 0x116b4, G7085/G7065. ReDMCSB
     * CEDTINC4.C F7070/F7072 and CEDT030.C F7342 center mixed-width
     * text. Geometry follows the F31J C06 Tsugaru capture. */
    static const uint8_t title[] = {
        0x82,0xc7,0x82,0xcc,0xb9,0xde,0xb0,0xd1,0x82,0xf0,
        0x93,0xc7,0x8d,0x9e,0x82,0xb5,0x82,0xdc,0x82,0xb7,0x82,0xa9
    };
    static const uint8_t dungeon_master[] = {
        0xc0,0xde,0xdd,0xbc,0xde,0xae,0xdd,0xa5,0xcf,0xbd,0xc0,0xb0
    };
    static const uint8_t chaos_strikes_back[] = {
        0xb6,0xb5,0xbd,0x82,0xcc,0x8b,0x74,0x8f,0x50
    };
    static const uint8_t cancel[] = {
        0xb7,0xac,0xdd,0xbe,0xd9
    };
    CSB_V1_FmtownsUtilityRenderReceipt receipt;
    uint32_t source_hash = 2166136261u;
    const uint8_t *parts[] = { title, dungeon_master, chaos_strikes_back, cancel };
    const size_t sizes[] = { sizeof(title), sizeof(dungeon_master),
                             sizeof(chaos_strikes_back), sizeof(cancel) };
    size_t part;

    memset(&receipt, 0, sizeof(receipt));
    if (out_receipt) memset(out_receipt, 0, sizeof(*out_receipt));
    if (!handoff || !pixels ||
        pixel_capacity < CSB_V1_FMTOWNS_UTILITY_JAPANESE_SCREEN_PIXELS ||
        !handoff->valid || !handoff->static_art_verified ||
        handoff->language != CSB_FMTOWNS_SWITCH_JAPANESE ||
        !fmtowns_bios_host_current_pc34()) return 0;
    memset(pixels, C00_BLACK, CSB_V1_FMTOWNS_UTILITY_JAPANESE_SCREEN_PIXELS);
    c06_japanese_source_box((C06_Box){124,511,96,299}, -2,
                     C15_WHITE, C12_DARKEST_GRAY, pixels);
    if (!c06_japanese_text(142, 110, C15_WHITE, C12_DARKEST_GRAY,
                           title, sizeof(title), pixels) ||
        !c06_japanese_button((C06_Box){160, 475, 156, 191}, dungeon_master,
                              sizeof(dungeon_master), pixels) ||
        !c06_japanese_button((C06_Box){160, 475, 204, 239}, chaos_strikes_back,
                              sizeof(chaos_strikes_back), pixels) ||
        !c06_japanese_button((C06_Box){160, 475, 252, 287}, cancel,
                              sizeof(cancel), pixels)) return 0;
    for (part = 0u; part < sizeof(parts) / sizeof(parts[0]); ++part)
        source_hash = fnv1a(parts[part], sizes[part]) ^ (source_hash * 16777619u);
    receipt.valid = 1;
    receipt.language = CSB_FMTOWNS_SWITCH_JAPANESE;
    receipt.source_fnv1a = handoff->executable_fnv1a ^ source_hash;
    receipt.pixel_fnv1a = fnv1a(pixels,
                                CSB_V1_FMTOWNS_UTILITY_JAPANESE_SCREEN_PIXELS);
    receipt.source_evidence =
        "Original F31J C06 Tsugaru capture; FMT_FNT.ROM via "
        "Tsugaru TownsPhysicalMemory::KanjiROMAccess::FontROMCode";
    if (out_receipt) *out_receipt = receipt;
    return 1;
}

/* F7070 advances by F7342's 13-pixel ANK or 18-pixel Japanese
 * line height. F7339's Japanese baseline is 14 logical pixels below
 * the glyph top. The native F31J surface doubles logical coordinates. */
static int c06_japanese_dialog_title(const uint8_t *message, size_t size,
                                      uint8_t color, uint8_t *pixels)
{
    size_t start = 0u;
    int baseline = 69;
    while (start < size && message[start]) {
        size_t end = start;
        int width = 0, japanese = message[start] == 0x1bu;
        while (end < size && message[end] && message[end] != '\n') {
            uint8_t c = message[end++];
            japanese |= c >= 0x80u;
            if (c == 0x1bu || c == 0x7cu) continue;
            if ((c >= 0x81u && c <= 0x9fu) ||
                (c >= 0xe0u && c <= 0xfcu)) {
                if (end >= size || !message[end] || message[end] == '\n')
                    return 0;
                ++end;
                width += 32;
            } else width += 16;
        }
        if (end > start &&
            !c06_japanese_text(318 - width / 2, (baseline - 14) * 2,
                color, C12_DARKEST_GRAY, message + start, end - start, pixels))
            return 0;
        baseline += japanese ? 18 : 13;
        if (end >= size || !message[end]) break;
        start = end + 1u;
    }
    return 1;
}

/* F7338 uses the six-row C06 font for text without a Japanese byte.
 * Coordinates here remain in the logical 320x200 C06 space. */
static void c06_japanese_c06_font_text(
    const CSB_V1_FmtownsUtilityFontReceipt *font, int x, int baseline,
    uint8_t foreground, uint8_t background, const uint8_t *text_bytes,
    size_t count, uint8_t *pixels)
{
    size_t at;
    for (at = 0u; at < count; ++at) {
        unsigned int row, col;
        for (row = 0u; row < 6u; ++row) {
            for (col = 0u; col <= C06_FONT_BITS; ++col) {
                int px = (x+(int)at*6+(int)col)*2;
                int py = (baseline-4+(int)row)*2;
                c06_japanese_fill((C06_Box){px,px+1,py,py+1},
                    c06_font_pixel(font, row, text_bytes[at], col,
                                   foreground, background), pixels);
            }
        }
    }
}

/* F0818/F0952 choose one font for the entire string. Reject a truncated
 * Shift-JIS character before any pixels are modified. */
static int c06_japanese_source_text_info(const uint8_t *value, size_t capacity,
                                         size_t *length, int *japanese)
{
    size_t at;
    *japanese = 0;
    for (at = 0u; at < capacity && value[at]; ++at) {
        uint8_t c = value[at];
        if (c & 0x80u) *japanese = 1;
        if (c == 0x1bu || c == 0x7cu || c < 0x20u) return 0;
        if ((c >= 0x81u && c <= 0x9fu) || (c >= 0xe0u && c <= 0xfcu)) {
            if (++at >= capacity || value[at] < 0x40u || value[at] == 0x7fu ||
                value[at] > 0xfcu) return 0;
        }
    }
    if (at == capacity) return 0;
    if (!*japanese)
        for (size_t i = 0u; i < at; ++i)
            if (value[i] >= 0x20u + C06_FONT_GLYPHS) return 0;
    *length = at;
    return 1;
}

int csb_v1_fmtowns_utility_draw_japanese_editor_skills(
    const CSB_V1_FmtownsUtilityHandoffReceipt *handoff,
    const CSB_V1_FmtownsUtilityFontReceipt *font,
    const CSB_V1_FmtownsUtilitySkillLabelsReceipt *labels,
    const CSB_V1_PartyState *party, uint16_t selected_index,
    uint8_t *pixels, size_t pixel_capacity)
{
    char lines[4][24];
    unsigned int skill, count = 0u;
    const CSB_V1_Champion *champion;
    if (!handoff || !handoff->valid || !handoff->static_art_verified ||
        handoff->language != CSB_FMTOWNS_SWITCH_JAPANESE ||
        !font || !font->valid || font->language != CSB_FMTOWNS_SWITCH_JAPANESE ||
        !labels || !labels->valid || !party || party->ChampionCount < 1 ||
        party->ChampionCount > 4 || selected_index >= party->ChampionCount ||
        !pixels || pixel_capacity < CSB_V1_FMTOWNS_UTILITY_JAPANESE_SCREEN_PIXELS)
        return 0;
    champion = &party->Champions[selected_index];
    if (!champion->SkillExperienceValid) return 0;
    for (skill = 0u; skill < 4u; ++skill) {
        uint32_t experience = champion->SkillExperience[skill];
        unsigned int level = 0u;
        const uint8_t *base = labels->labels + skill*8u;
        const uint8_t *rank;
        int written;
        /* F7040 compares a signed long and halves it until below 500. */
        if (experience > INT32_MAX || base[7] != 0u) return 0;
        while (experience >= 500u) { experience >>= 1u; ++level; }
        if (!level) continue;
        --level;
        if (level >= 15u) return 0;
        rank = labels->labels + 32u + level*12u;
        if (rank[11] != 0u) return 0;
        written = snprintf(lines[count], sizeof(lines[count]), "%s %s",
                           (const char *)rank, (const char *)base);
        if (written < 0 || (size_t)written >= sizeof(lines[count])) return 0;
        for (int j = 0; j < written; ++j)
            if ((uint8_t)lines[count][j] < 0x20u ||
                (uint8_t)lines[count][j] >= 0x20u + C06_FONT_GLYPHS) return 0;
        ++count;
    }
    c06_japanese_fill((C06_Box){0,305,228,351}, C00_BLACK, pixels);
    for (skill = 0u; skill < count; ++skill)
        c06_japanese_c06_font_text(font, 17, 121+(int)skill*7, 13, C00_BLACK,
            (const uint8_t *)lines[skill], strlen(lines[skill]), pixels);
    return 1;
}

int csb_v1_fmtowns_utility_draw_japanese_editor_vitals(
    const CSB_V1_FmtownsUtilityHandoffReceipt *handoff,
    const CSB_V1_FmtownsUtilityFontReceipt *font,
    const CSB_V1_FmtownsUtilityVitalsReceipt *labels,
    const CSB_V1_PartyState *party, uint16_t selected_index,
    uint8_t *pixels, size_t pixel_capacity)
{
    const CSB_V1_Champion *champion;
    int values[3];
    char lines[3][32];
    unsigned int line;
    if (!handoff || !handoff->valid || !handoff->static_art_verified ||
        handoff->language != CSB_FMTOWNS_SWITCH_JAPANESE ||
        !font || !font->valid || font->language != CSB_FMTOWNS_SWITCH_JAPANESE ||
        !labels || !labels->valid || !party || party->ChampionCount < 1 ||
        party->ChampionCount > 4 || selected_index >= party->ChampionCount ||
        !pixels || pixel_capacity < CSB_V1_FMTOWNS_UTILITY_JAPANESE_SCREEN_PIXELS)
        return 0;
    champion = &party->Champions[selected_index];
    values[0] = champion->MaximumHealth;
    values[1] = champion->MaximumStamina / 10;
    values[2] = champion->MaximumMana;
    for (line = 0u; line < 3u; ++line) {
        const uint8_t *label = labels->labels + line*12u;
        int written;
        if (label[11] != 0u) return 0;
        for (size_t j = 0u; j < 11u; ++j)
            if (label[j] < 0x20u || label[j] >= 0x20u + C06_FONT_GLYPHS)
                return 0;
        written = snprintf(lines[line], sizeof(lines[line]), "%s %d",
                           (const char *)label, values[line]);
        if (written < 0 || (size_t)written >= sizeof(lines[line])) return 0;
    }
    for (line = 0u; line < 3u; ++line)
        c06_japanese_c06_font_text(font, 17, 154+(int)line*7, 13, C00_BLACK,
            (const uint8_t *)lines[line], strlen(lines[line]), pixels);
    return 1;
}

int csb_v1_fmtowns_utility_draw_japanese_editor_fields(
    const CSB_V1_FmtownsUtilityHandoffReceipt *handoff,
    const CSB_V1_FmtownsUtilityFontReceipt *font,
    const CSB_V1_PartyState *party, uint16_t selected_index,
    uint8_t *pixels, size_t pixel_capacity)
{
    static const C06_Box boxes[2] = {{15,59,87,95},{15,131,100,108}};
    static const uint8_t underscores[] = "___________________";
    const uint8_t *values[2];
    size_t lengths[2];
    int japanese[2];
    unsigned int field;
    if (!handoff || !handoff->valid || !handoff->static_art_verified ||
        handoff->language != CSB_FMTOWNS_SWITCH_JAPANESE ||
        !font || !font->valid || font->language != CSB_FMTOWNS_SWITCH_JAPANESE ||
        !party || party->ChampionCount < 1 || party->ChampionCount > 4 ||
        selected_index >= party->ChampionCount || !pixels ||
        pixel_capacity < CSB_V1_FMTOWNS_UTILITY_JAPANESE_SCREEN_PIXELS)
        return 0;
    values[0] = (const uint8_t *)party->Champions[selected_index].Name;
    values[1] = (const uint8_t *)party->Champions[selected_index].Title;
    for (field = 0u; field < 2u; ++field)
        if (!c06_japanese_source_text_info(values[field], field ? 20u : 8u,
                                            &lengths[field], &japanese[field]) ||
            (japanese[field] && !fmtowns_bios_host_current_pc34())) return 0;
    for (field = 0u; field < 2u; ++field) {
        C06_Box b = boxes[field];
        int x = b.left + 2, baseline = b.bottom - 2;
        size_t maximum = field ? 19u : 7u;
        c06_japanese_fill((C06_Box){b.left*2,b.right*2+1,b.top*2,b.bottom*2+1},
                          C01_DARK_GRAY, pixels);
        if (japanese[field]) {
            if (!c06_japanese_text(x*2,(baseline-14)*2,C09_GOLD,C01_DARK_GRAY,
                                    values[field],lengths[field],pixels)) return 0;
        } else {
            c06_japanese_c06_font_text(font,x,baseline,C09_GOLD,C01_DARK_GRAY,
                                        values[field],lengths[field],pixels);
        }
        c06_japanese_c06_font_text(font,x+(int)lengths[field]*6,baseline,
                                    C09_GOLD,C01_DARK_GRAY,underscores,
                                    maximum-lengths[field],pixels);
    }
    return 1;
}

int csb_v1_fmtowns_utility_draw_japanese_editor_roster(
    const CSB_V1_FmtownsUtilityHandoffReceipt *handoff,
    const CSB_V1_FmtownsUtilityFontReceipt *font,
    const CSB_V1_PartyState *party,
    const CSB_V1_FmtownsStartupPortraitReceipt *portraits,
    uint16_t selected_index, uint8_t *pixels, size_t pixel_capacity)
{
    static const int name_x[4] = {4,71,138,205};
    static const int portrait_x[4] = {11,78,145,211};
    uint8_t decoded[CSB_V1_MAX_CHAMPIONS][CSB_FMTOWNS_PORTRAIT_PIXEL_COUNT];
    size_t name_sizes[CSB_V1_MAX_CHAMPIONS] = {0};
    int japanese[CSB_V1_MAX_CHAMPIONS] = {0};
    unsigned int i, x, y;
    if (!handoff || !handoff->valid || !handoff->static_art_verified ||
        handoff->language != CSB_FMTOWNS_SWITCH_JAPANESE ||
        !font || !font->valid || font->language != CSB_FMTOWNS_SWITCH_JAPANESE ||
        !party || party->ChampionCount < 1 || party->ChampionCount > 4 ||
        selected_index >= party->ChampionCount || !portraits || !portraits->valid ||
        portraits->language != CSB_FMTOWNS_SWITCH_JAPANESE ||
        !pixels || pixel_capacity < CSB_V1_FMTOWNS_UTILITY_JAPANESE_SCREEN_PIXELS)
        return 0;
    for (i = 0u; i < (unsigned int)party->ChampionCount; ++i) {
        const uint8_t *name = (const uint8_t *)party->Champions[i].Name;
        size_t at;
        /* F0818 selects the Japanese path for a high bit or ESC.
         * Validate complete Shift-JIS pairs before drawing any row. */
        for (at = 0u; at < 8u && name[at]; ++at) {
            uint8_t c = name[at];
            if (c & 0x80u) japanese[i] = 1;
            if (c == 0x1bu || c == 0x7cu || c < 0x20u) return 0;
            if ((c >= 0x81u && c <= 0x9fu) || (c >= 0xe0u && c <= 0xfcu)) {
                if (++at >= 8u || name[at] < 0x40u || name[at] == 0x7fu ||
                    name[at] > 0xfcu) return 0;
            }
        }
        name_sizes[i] = at;
        if (japanese[i] && !fmtowns_bios_host_current_pc34()) return 0;
        if (!japanese[i])
            for (at = 0u; at < name_sizes[i]; ++at)
                if (name[at] >= 0x20u + C06_FONT_GLYPHS) return 0;
        if (name_sizes[i] == 8u || !csb_v1_fmtowns_portrait_decode_planar(
                portraits->source_bytes[i], CSB_V1_FMTOWNS_STARTUP_PORTRAIT_BYTES,
                decoded[i], sizeof(decoded[i]))) return 0;
    }
    for (i = 0u; i < (unsigned int)party->ChampionCount; ++i) {
        int left = name_x[i];
        const uint8_t *name = (const uint8_t *)party->Champions[i].Name;
        c06_japanese_fill((C06_Box){left*2, (left+44)*2+1, 6, 23},
                          C01_DARK_GRAY, pixels);
        /* F7338 uses the C06 5x6 font, six logical pixels per
         * character, with the baseline at logical y=9. */
        if (japanese[i]) {
            if (!c06_japanese_text((left+2)*2, (9-14)*2,
                    i == selected_index ? C09_GOLD : C15_WHITE,
                    C01_DARK_GRAY, name, name_sizes[i], pixels)) return 0;
        } else {
            c06_japanese_c06_font_text(font, left + 2, 9,
                i == selected_index ? C09_GOLD : C15_WHITE,
                C01_DARK_GRAY, name, name_sizes[i], pixels);
        }
        c06_japanese_source_box((C06_Box){portrait_x[i]*2,(portrait_x[i]+31)*2+1,28,85},
                         1, i == selected_index ? C15_WHITE : C00_BLACK,
                         C01_DARK_GRAY, pixels);
        for (y = 0u; y < 29u; ++y)
            for (x = 0u; x < 32u; ++x) {
                int px = (portrait_x[i]+(int)x)*2, py = (14+(int)y)*2;
                c06_japanese_fill((C06_Box){px,px+1,py,py+1}, decoded[i][y*32u+x], pixels);
            }
    }
    return 1;
}

int csb_v1_fmtowns_utility_draw_japanese_selected_portrait(
    const CSB_V1_FmtownsUtilityHandoffReceipt *handoff,
    const CSB_V1_FmtownsStartupPortraitReceipt *portraits,
    uint16_t selected_index, uint8_t *pixels, size_t pixel_capacity)
{
    uint8_t mirror[48u * 41u], portrait[CSB_FMTOWNS_PORTRAIT_PIXEL_COUNT];
    CSB_V1_FmtownsItemDecodeReceipt decoded;
    unsigned int x, y;
    if (!handoff || !handoff->valid || !handoff->static_art_verified ||
        handoff->language != CSB_FMTOWNS_SWITCH_JAPANESE ||
        !portraits || !portraits->valid ||
        portraits->language != CSB_FMTOWNS_SWITCH_JAPANESE ||
        selected_index >= CSB_V1_FMTOWNS_STARTUP_PORTRAIT_COUNT ||
        !pixels || pixel_capacity < CSB_V1_FMTOWNS_UTILITY_JAPANESE_SCREEN_PIXELS)
        return 0;
    memset(&decoded, 0, sizeof(decoded));
    if (!csb_v1_fmtowns_img2_decode(handoff->mirror_bitmap,
            CSB_V1_FMTOWNS_UTILITY_MIRROR_BITMAP_BYTES, 48u, 41u,
            mirror, sizeof(mirror), &decoded) || !decoded.valid ||
        decoded.stream_bytes_consumed != CSB_V1_FMTOWNS_UTILITY_MIRROR_BITMAP_BYTES ||
        !csb_v1_fmtowns_portrait_decode_planar(portraits->source_bytes[selected_index],
            CSB_V1_FMTOWNS_STARTUP_PORTRAIT_BYTES, portrait, sizeof(portrait)))
        return 0;
    /* F7040 uses G2276's 44x41 destination box with a 48-wide source.
     * Its second blit treats dark gray as transparent. */
    for (y = 0u; y < 41u; ++y)
        for (x = 0u; x < 44u; ++x)
            c06_japanese_fill((C06_Box){(77+(int)x)*2, (77+(int)x)*2+1,
                (56+(int)y)*2, (56+(int)y)*2+1}, mirror[y*48u+x], pixels);
    for (y = 0u; y < 29u; ++y)
        for (x = 0u; x < 32u; ++x) {
            uint8_t color = portrait[y*32u+x];
            if (color != C01_DARK_GRAY)
                c06_japanese_fill((C06_Box){(83+(int)x)*2, (83+(int)x)*2+1,
                    (62+(int)y)*2, (62+(int)y)*2+1}, color, pixels);
            c06_japanese_fill((C06_Box){(157+(int)x*3)*2, (159+(int)x*3)*2+1,
                (60+(int)y*3)*2, (62+(int)y*3)*2+1}, color, pixels);
        }
    return 1;
}

static C06_Box c06_japanese_scaled_box(C06_Box box)
{
    return (C06_Box){box.left * 2, box.right * 2 + 1,
                     box.top * 2, box.bottom * 2 + 1};
}

/* ReDMCSB CEDT006.C G2274 and DEFS.H C00..C15. F7036/F7044/F7046
 * use the palette entry, which differs from its selection ordinal. */
static const uint8_t c06_source_palette[16] = {
    0, 12, 1, 2, 13, 15, 3, 5, 10, 8, 9, 11, 7, 6, 4, 14
};

static void c06_draw_palette(uint8_t selected, uint8_t *pixels)
{
    unsigned int index;
    source_filled_box((C06_Box){284, 305, 41, 171}, 2,
                      C02_LIGHT_GRAY, C00_BLACK, pixels);
    for (index = 0u; index < 16u; ++index)
        fill((C06_Box){286, 303, 43 + (int)index * 8,
                       49 + (int)index * 8}, c06_source_palette[index], pixels);
    /* F7036 paints white strips inside the selected source-color swatch. */
    source_filled_box((C06_Box){286, 303, 43 + (int)selected * 8,
                               49 + (int)selected * 8}, 1,
                      C15_WHITE, c06_source_palette[selected], pixels);
}

int csb_v1_fmtowns_utility_palette_color(uint8_t index, uint8_t *out_color)
{
    if (!out_color || index >= 16u) return 0;
    *out_color = c06_source_palette[index];
    return 1;
}

int csb_v1_fmtowns_utility_stroke_pixel_at(
    int x, int y, int *out_pixel_x, int *out_pixel_y)
{
    int pixel_x, pixel_y;
    /* CEDT006.C F7045 subtracts the zoom origin and divides by 3
     * before checking bounds. Negative values -1 and -2 truncate to zero. */
    if (!out_pixel_x || !out_pixel_y || x < 155 || x > 252 ||
        y < 58 || y > 146) return 0;
    pixel_x = (x - 157) / 3;
    pixel_y = (y - 60) / 3;
    if (pixel_x < 0 || pixel_x >= 32 || pixel_y < 0 || pixel_y >= 29)
        return 0;
    *out_pixel_x = pixel_x;
    *out_pixel_y = pixel_y;
    return 1;
}

int csb_v1_fmtowns_utility_palette_index_at(int x, int y, uint8_t *out_index)
{
    /* ReDMCSB CEDTDATA.C G2272[6], G7024..G7026 and G7041. */
    if (!out_index || x < 286 || x > 303 || y < 43 || y > 169) return 0;
    *out_index = (uint8_t)((y - 43) / 8);
    return 1;
}

int csb_v1_fmtowns_utility_draw_japanese_editor_initial_panels(
    const CSB_V1_FmtownsUtilityHandoffReceipt *handoff,
    uint8_t *pixels, size_t pixel_capacity)
{
    /* CEDTDATA.C G2274, G2277/G2278, G7024..G7026 and G7041.
     * F7042 draws swatches 1..15 after F7036 selects swatch 0. */
    unsigned int index;
    if (!handoff || !handoff->valid || !handoff->static_art_verified ||
        handoff->language != CSB_FMTOWNS_SWITCH_JAPANESE || !pixels ||
        pixel_capacity < CSB_V1_FMTOWNS_UTILITY_JAPANESE_SCREEN_PIXELS)
        return 0;
    c06_japanese_source_box(c06_japanese_scaled_box((C06_Box){157,252,60,146}),
                     3, C03_DARK_BROWN, C00_BLACK, pixels);
    c06_japanese_source_box(c06_japanese_scaled_box((C06_Box){284,305,41,171}),
                     2, C02_LIGHT_GRAY, C00_BLACK, pixels);
    for (index = 1u; index < 16u; ++index) {
        int y = 43 + (int)index * 8;
        c06_japanese_fill(c06_japanese_scaled_box((C06_Box){286,303,y,y+6}),
                          c06_source_palette[index], pixels);
    }
    c06_japanese_source_box(c06_japanese_scaled_box((C06_Box){286,303,43,49}),
                     1, C15_WHITE, c06_source_palette[0], pixels);
    return 1;
}

int csb_v1_fmtowns_utility_draw_japanese_editor_buttons(
    const CSB_V1_FmtownsUtilityHandoffReceipt *handoff,
    const CSB_V1_FmtownsUtilityMenuReceipt *menu,
    uint8_t *pixels, size_t pixel_capacity)
{
    /* CEDTDATA.C G2272 indices 10, 11, 12, 7, 8, 16 for F7042.
     * Each inclusive logical rectangle expands to a 2x2 pixel grid. */
    static const C06_Box boxes[] = {
        {2,92,179,196}, {98,197,179,196}, {203,317,179,196},
        {156,196,154,171}, {213,253,154,171}, {266,317,6,23}
    };
    unsigned int index;
    if (!handoff || !handoff->valid || !handoff->static_art_verified ||
        handoff->language != CSB_FMTOWNS_SWITCH_JAPANESE ||
        !menu || !menu->valid || menu->language != CSB_FMTOWNS_SWITCH_JAPANESE ||
        !pixels || pixel_capacity < CSB_V1_FMTOWNS_UTILITY_JAPANESE_SCREEN_PIXELS ||
        !fmtowns_bios_host_current_pc34()) return 0;
    /* Validate every label before touching the destination. */
    for (index = 0u; index < 6u; ++index) {
        size_t offset = menu->label_offsets[index], at;
        if (offset >= menu->source_size || menu->source_size > sizeof(menu->source_bytes))
            return 0;
        for (at = offset; at < menu->source_size && menu->source_bytes[at]; ++at) {
            uint8_t c = menu->source_bytes[at];
            if ((c >= 0x81u && c <= 0x9fu) || (c >= 0xe0u && c <= 0xfcu)) {
                if (++at >= menu->source_size || !menu->source_bytes[at]) return 0;
            }
        }
        if (at == offset || at == menu->source_size) return 0;
    }
    for (index = 0u; index < 6u; ++index) {
        C06_Box b = {boxes[index].left * 2, boxes[index].right * 2 + 1,
                     boxes[index].top * 2, boxes[index].bottom * 2 + 1};
        size_t offset = menu->label_offsets[index], count = 0u;
        int width = 0;
        while (menu->source_bytes[offset + count]) {
            uint8_t c = menu->source_bytes[offset + count++];
            if ((c >= 0x81u && c <= 0x9fu) || (c >= 0xe0u && c <= 0xfcu)) {
                ++count;
                width += 32;
            } else width += 16;
        }
        /* F7034 calls F7030 with width 2. */
        c06_japanese_source_box(b, 2, C02_LIGHT_GRAY, C00_BLACK, pixels);
        /* F7034 centers F7342's measured text and prints at bottom-2. */
        if (!c06_japanese_text((b.left + b.right - 1 - width) / 2,
                (boxes[index].bottom - 2 - 14) * 2,
                C15_WHITE, C00_BLACK, menu->source_bytes + offset, count, pixels))
            return 0;
    }
    return 1;
}

int csb_v1_fmtowns_utility_render_japanese_editor(
    const CSB_V1_FmtownsUtilityHandoffReceipt *handoff,
    const CSB_V1_FmtownsUtilityMenuReceipt *menu,
    const CSB_V1_FmtownsUtilityFontReceipt *font,
    const CSB_V1_PartyState *party,
    const CSB_V1_FmtownsStartupPortraitReceipt *portraits,
    uint16_t selected_champion, uint8_t selected_color,
    int edit_field, uint8_t character_index, int cursor_visible,
    uint8_t *pixels, size_t pixel_capacity)
{
    CSB_V1_FmtownsUtilitySkillLabelsReceipt skills;
    CSB_V1_FmtownsUtilityVitalsReceipt vitals;
    uint8_t color;
    if (!pixels || pixel_capacity < CSB_V1_FMTOWNS_UTILITY_JAPANESE_SCREEN_PIXELS ||
        selected_color >= 16u || edit_field < -1 || edit_field > 1 ||
        (edit_field >= 0 && character_index > (edit_field ? 19u : 7u)) ||
        (cursor_visible != 0 && cursor_visible != 1) ||
        !csb_v1_fmtowns_utility_skill_labels_open(handoff, &skills) ||
        !csb_v1_fmtowns_utility_vitals_open(handoff, &vitals)) return 0;
    memset(pixels, C00_BLACK, CSB_V1_FMTOWNS_UTILITY_JAPANESE_SCREEN_PIXELS);
    if (!csb_v1_fmtowns_utility_draw_japanese_editor_buttons(handoff, menu, pixels, pixel_capacity) ||
        !csb_v1_fmtowns_utility_draw_japanese_editor_initial_panels(handoff, pixels, pixel_capacity) ||
        !csb_v1_fmtowns_utility_draw_japanese_editor_roster(handoff, font, party, portraits,
            selected_champion, pixels, pixel_capacity) ||
        !csb_v1_fmtowns_utility_draw_japanese_selected_portrait(handoff, portraits,
            selected_champion, pixels, pixel_capacity) ||
        !csb_v1_fmtowns_utility_draw_japanese_editor_fields(handoff, font, party,
            selected_champion, pixels, pixel_capacity) ||
        !csb_v1_fmtowns_utility_draw_japanese_editor_skills(handoff, font, &skills, party,
            selected_champion, pixels, pixel_capacity) ||
        !csb_v1_fmtowns_utility_draw_japanese_editor_vitals(handoff, font, &vitals, party,
            selected_champion, pixels, pixel_capacity)) return 0;
    if (selected_color != 0u) {
        /* F7036 restores the old swatch and highlights the selected one. */
        c06_japanese_source_box(c06_japanese_scaled_box((C06_Box){286,303,43,49}),
                                1, C00_BLACK, c06_source_palette[0], pixels);
        color = c06_source_palette[selected_color];
        c06_japanese_source_box(c06_japanese_scaled_box((C06_Box){286,303,
            43+(int)selected_color*8,49+(int)selected_color*8}), 1,
            C15_WHITE, color, pixels);
    }
    if (edit_field >= 0 && cursor_visible) {
        int x = (15 + 1 + (int)character_index*6)*2;
        int top = (edit_field ? 100 : 87)*2;
        int bottom = (edit_field ? 108 : 95)*2+1;
        c06_japanese_fill((C06_Box){x,x+1,top,bottom}, C15_WHITE, pixels);
    }
    return 1;
}

int csb_v1_fmtowns_utility_render_japanese_disk_prompt(
    const CSB_V1_FmtownsUtilityHandoffReceipt *handoff,
    const CSB_V1_FmtownsUtilityJapaneseDiskPrompt *prompt,
    uint8_t *pixels, size_t pixel_capacity)
{
    uint8_t message[sizeof(prompt->message)];
    uint8_t *device;
    if (!handoff || !handoff->valid || !handoff->static_art_verified ||
        handoff->language != CSB_FMTOWNS_SWITCH_JAPANESE ||
        !prompt || !prompt->valid || !pixels ||
        pixel_capacity < CSB_V1_FMTOWNS_UTILITY_JAPANESE_SCREEN_PIXELS ||
        !fmtowns_bios_host_current_pc34()) return 0;
    /* F7246 substitutes F7136's drive path into %DEVICE%.
     * G2282_[1] is A:\\ for the shared save drive. */
    memcpy(message, prompt->message, sizeof(message));
    if (!memchr(message, 0, sizeof(message))) return 0;
    device = (uint8_t *)strstr((char *)message, "%DEVICE%");
    if (!device) return 0;
    memcpy(device, "A:\\", 3);
    memmove(device + 3, device + 8,
            sizeof(message) - (size_t)(device - message) - 8u);
    if (prompt->choices[4] != '\n' || prompt->choices[10] != 0u) return 0;
    memset(pixels, C00_BLACK, CSB_V1_FMTOWNS_UTILITY_JAPANESE_SCREEN_PIXELS);
    c06_japanese_source_box((C06_Box){124,511,96,299}, -2,
                            C15_WHITE, C12_DARKEST_GRAY, pixels);
    return c06_japanese_dialog_title(message, sizeof(message), 11, pixels) &&
        c06_japanese_button((C06_Box){160,297,252,287}, prompt->choices, 4, pixels) &&
        c06_japanese_button((C06_Box){330,475,252,287}, prompt->choices + 5, 5, pixels);
}

int csb_v1_fmtowns_utility_invert_japanese_csb_choice(
    uint8_t *pixels, size_t pixel_capacity, int cancel)
{
    int x, y;
    int left = cancel ? 330 : 160;
    int right = cancel ? 475 : 297;
    if (!pixels || pixel_capacity < CSB_V1_FMTOWNS_UTILITY_JAPANESE_SCREEN_PIXELS ||
        (cancel != 0 && cancel != 1)) return 0;
    /* F7072/F7243/F7244 use F7248 and F0698 on the logical button box. The F31J
     * capture maps black to cyan and white to yellow in this box. */
    for (y = 252; y <= 287; ++y)
        for (x = left; x <= right; ++x)
            pixels[y * 640 + x] ^= 4u;
    return 1;
}

int csb_v1_fmtowns_utility_render_japanese_file_dialog(
    const CSB_V1_FmtownsUtilityHandoffReceipt *handoff,
    const CSB_V1_FmtownsUtilityJapaneseFileDialogReceipt *dialog,
    int save, uint8_t *pixels, size_t pixel_capacity)
{
    const uint8_t *title;
    size_t title_size, starts[3] = {0u, 0u, 0u}, lengths[3] = {0u, 0u, 0u};
    size_t at = 0u;
    unsigned int index;
    static const C06_Box buttons[] = {
        {160, 297, 202, 237}, {330, 475, 202, 237}, {246, 393, 252, 287}
    };
    if (!handoff || !handoff->valid || !handoff->static_art_verified ||
        handoff->language != CSB_FMTOWNS_SWITCH_JAPANESE ||
        !dialog || !dialog->valid || !pixels ||
        pixel_capacity < CSB_V1_FMTOWNS_UTILITY_JAPANESE_SCREEN_PIXELS ||
        !fmtowns_bios_host_current_pc34()) return 0;
    for (index = 0u; index < 3u; ++index) {
        starts[index] = at;
        while (at < sizeof(dialog->choices) && dialog->choices[at] &&
               dialog->choices[at] != '\n') ++at;
        if (at == sizeof(dialog->choices) || at == starts[index]) return 0;
        lengths[index] = at - starts[index];
        ++at;
    }
    title = save ? dialog->save_title : dialog->load_title;
    title_size = save ? sizeof(dialog->save_title) : sizeof(dialog->load_title);
    c06_japanese_source_box((C06_Box){124,511,96,299}, -2,
                     C15_WHITE, C12_DARKEST_GRAY, pixels);
    if (!c06_japanese_dialog_title(title, title_size, C15_WHITE, pixels))
        return 0;
    for (index = 0u; index < 3u; ++index)
        if (!c06_japanese_button(buttons[index], dialog->choices + starts[index],
                                  lengths[index], pixels)) return 0;
    return 1;
}

int csb_v1_fmtowns_utility_render_japanese_load_status(
    const CSB_V1_FmtownsUtilityHandoffReceipt *handoff,
    const CSB_V1_FmtownsUtilityLoadStatusReceipt *status, int damaged,
    uint8_t *pixels, size_t pixel_capacity,
    CSB_V1_FmtownsUtilityRenderReceipt *out_receipt)
{
    CSB_V1_FmtownsUtilityRenderReceipt receipt;
    memset(&receipt, 0, sizeof(receipt));
    if (out_receipt) memset(out_receipt, 0, sizeof(*out_receipt));
    if (!handoff || !handoff->valid || !handoff->static_art_verified ||
        handoff->language != CSB_FMTOWNS_SWITCH_JAPANESE ||
        !status || !status->valid || !pixels ||
        pixel_capacity < CSB_V1_FMTOWNS_UTILITY_JAPANESE_SCREEN_PIXELS ||
        !fmtowns_bios_host_current_pc34()) return 0;
    memset(pixels, C00_BLACK, CSB_V1_FMTOWNS_UTILITY_JAPANESE_SCREEN_PIXELS);
    c06_japanese_source_box((C06_Box){124,511,96,299}, -2,
                     C15_WHITE, C12_DARKEST_GRAY, pixels);
    if (!c06_japanese_dialog_title(damaged ? status->damaged : status->loading,
            damaged ? sizeof(status->damaged) : sizeof(status->loading),
            damaged ? 8u : C15_WHITE, pixels)) return 0;
    if (damaged &&
        !c06_japanese_button((C06_Box){160, 475, 252, 287},
                             status->ok, sizeof(status->ok) - 1u, pixels))
        return 0;
    if (damaged == 2) {
        /* F7248/F0698 inverts the selected button in the 4-bit surface. */
        for (size_t y = 252u; y <= 287u; ++y)
            for (size_t x = 160u; x <= 475u; ++x)
                pixels[y * CSB_V1_FMTOWNS_UTILITY_JAPANESE_SCREEN_WIDTH + x] ^= 15u;
    }
    receipt.valid = 1;
    receipt.language = CSB_FMTOWNS_SWITCH_JAPANESE;
    receipt.source_fnv1a = handoff->executable_fnv1a ^ status->source_fnv1a;
    receipt.pixel_fnv1a = fnv1a(pixels,
        CSB_V1_FMTOWNS_UTILITY_JAPANESE_SCREEN_PIXELS);
    receipt.source_evidence =
        "ReDMCSB CEDTINCD.C F7051 and CEDTINC4.C F7072/F7074; "
        "UTILJ.EXP G7071/G7082/G7060";
    if (out_receipt) *out_receipt = receipt;
    return 1;
}

int csb_v1_fmtowns_utility_render_english_csb_status(
    const CSB_V1_FmtownsUtilityHandoffReceipt *handoff,
    const CSB_V1_FmtownsUtilityFontReceipt *font,
    const CSB_V1_FmtownsUtilityMissingCsbReceipt *missing,
    const CSB_V1_FmtownsUtilityLoadStatusReceipt *status, int stage,
    uint8_t *pixels, size_t pixel_capacity,
    CSB_V1_FmtownsUtilityRenderReceipt *out_receipt)
{
    CSB_V1_FmtownsUtilityRenderReceipt receipt;
    if (stage < 1 || stage > 4 || (stage == 1 && (!missing || !missing->valid)) ||
        (stage != 1 && (!status || !status->valid)) ||
        !c06_dialog_base(handoff, font, pixels, pixel_capacity, &receipt)) return 0;
    if (stage == 1) {
        c06_dialog_title_ink(font, missing->message, sizeof(missing->message), C09_GOLD, pixels);
        button((C06_Box){80,148,128,136}, missing->choices, 5u, font, pixels);
        button((C06_Box){165,237,128,136}, missing->choices + 6u, 6u, font, pixels);
    } else {
        c06_dialog_title_ink(font, stage == 2 ? status->loading : status->damaged,
                         stage == 2 ? sizeof(status->loading) : sizeof(status->damaged),
                         stage == 2 ? C15_WHITE : C08_RED, pixels);
        if (stage >= 3)
            button((C06_Box){80,237,128,136}, status->ok, sizeof(status->ok), font, pixels);
        if (stage == 4) {
            int x, y;
            for (y = 128; y <= 136; ++y)
                for (x = 80; x <= 237; ++x)
                    pixels[y * 320 + x] ^= 15u;
        }
    }
    receipt.valid = 1;
    receipt.language = CSB_FMTOWNS_SWITCH_ENGLISH;
    receipt.source_fnv1a = handoff->executable_fnv1a ^ font->source_fnv1a ^
        (stage == 1 ? missing->source_fnv1a : status->source_fnv1a);
    receipt.pixel_fnv1a = fnv1a(pixels, CSB_V1_FMTOWNS_UTILITY_SCREEN_PIXELS);
    receipt.source_evidence = "ReDMCSB CEDTINCD.C F7051; CEDT016.C F7243/F7246/F7247; UTILE.EXP";
    if (out_receipt) *out_receipt = receipt;
    return 1;
}

int csb_v1_fmtowns_utility_render_japanese_missing_csb(
    const CSB_V1_FmtownsUtilityHandoffReceipt *handoff,
    const CSB_V1_FmtownsUtilityMissingCsbReceipt *missing,
    uint8_t *pixels, size_t pixel_capacity,
    CSB_V1_FmtownsUtilityRenderReceipt *out_receipt)
{
    CSB_V1_FmtownsUtilityRenderReceipt receipt;
    size_t split = 0u;
    memset(&receipt, 0, sizeof(receipt));
    if (out_receipt) memset(out_receipt, 0, sizeof(*out_receipt));
    if (!handoff || !handoff->valid || !handoff->static_art_verified ||
        handoff->language != CSB_FMTOWNS_SWITCH_JAPANESE ||
        !missing || !missing->valid || !pixels ||
        pixel_capacity < CSB_V1_FMTOWNS_UTILITY_JAPANESE_SCREEN_PIXELS ||
        !fmtowns_bios_host_current_pc34()) return 0;
    while (split < sizeof(missing->choices) &&
           missing->choices[split] != '\n' && missing->choices[split])
        ++split;
    if (split + 1u >= sizeof(missing->choices) || !missing->choices[split])
        return 0;
    memset(pixels, C00_BLACK, CSB_V1_FMTOWNS_UTILITY_JAPANESE_SCREEN_PIXELS);
    c06_japanese_source_box((C06_Box){124,511,96,299}, -2,
                     C15_WHITE, C12_DARKEST_GRAY, pixels);
    if (!c06_japanese_dialog_title(missing->message, sizeof(missing->message),
                                   C09_GOLD, pixels) ||
        !c06_japanese_button((C06_Box){160, 297, 252, 287},
                              missing->choices, split, pixels) ||
        !c06_japanese_button((C06_Box){330, 475, 252, 287},
                              missing->choices + split + 1u,
                              sizeof(missing->choices) - split - 1u,
                              pixels)) return 0;
    receipt.valid = 1;
    receipt.language = CSB_FMTOWNS_SWITCH_JAPANESE;
    receipt.source_fnv1a = handoff->executable_fnv1a ^ missing->source_fnv1a;
    receipt.pixel_fnv1a = fnv1a(pixels,
        CSB_V1_FMTOWNS_UTILITY_JAPANESE_SCREEN_PIXELS);
    receipt.source_evidence =
        "ReDMCSB CEDT016.C F7243/F7246/F7247; CEDTDATA.C "
        "G2241/G2242/G7062; UTILJ.EXP P3 verified strings";
    if (out_receipt) *out_receipt = receipt;
    return 1;
}

int csb_v1_fmtowns_utility_render_game_source_dialog(
    const CSB_V1_FmtownsUtilityHandoffReceipt *handoff,
    const CSB_V1_FmtownsUtilityGameSourceReceipt *game_source,
    const CSB_V1_FmtownsUtilityFontReceipt *font,
    uint8_t *pixels, size_t pixel_capacity,
    CSB_V1_FmtownsUtilityRenderReceipt *out_receipt)
{
    CSB_V1_FmtownsUtilityRenderReceipt receipt;

    memset(&receipt, 0, sizeof(receipt));
    if (!c06_dialog_base(handoff, font, pixels, pixel_capacity, &receipt) ||
        !game_source || !game_source->valid ||
        game_source->language != CSB_FMTOWNS_SWITCH_ENGLISH ||
        game_source->variant_id != handoff->variant_id)
        return 0;
    c06_dialog_title(font, game_source->title, sizeof(game_source->title), pixels);
    button((C06_Box){80, 237, 88, 96}, game_source->choices, 14u, font, pixels);
    button((C06_Box){80, 237, 108, 116}, game_source->choices + 15u, 18u,
           font, pixels);
    button((C06_Box){80, 237, 128, 136}, game_source->choices + 34u, 6u,
           font, pixels);
    receipt.valid = 1;
    receipt.language = CSB_FMTOWNS_SWITCH_ENGLISH;
    receipt.source_fnv1a = handoff->executable_fnv1a ^ font->source_fnv1a ^
                            game_source->source_fnv1a;
    receipt.pixel_fnv1a = fnv1a(pixels, CSB_V1_FMTOWNS_UTILITY_SCREEN_PIXELS);
    receipt.source_evidence =
        "Tsugaru F31J/TBIOS capture; ReDMCSB CEDTDATA.C G7085/G7065; "
        "CEDT005.C G2260";
    if (out_receipt) *out_receipt = receipt;
    return 1;
}

int csb_v1_fmtowns_utility_render_game_save_medium_dialog(
    const CSB_V1_FmtownsUtilityHandoffReceipt *handoff,
    const CSB_V1_FmtownsUtilityGameSourceReceipt *game_source,
    const CSB_V1_FmtownsUtilityFontReceipt *font,
    uint8_t *pixels, size_t pixel_capacity,
    CSB_V1_FmtownsUtilityRenderReceipt *out_receipt)
{
    CSB_V1_FmtownsUtilityRenderReceipt receipt;

    memset(&receipt, 0, sizeof(receipt));
    if (!c06_dialog_base(handoff, font, pixels, pixel_capacity, &receipt) ||
        !game_source || !game_source->valid ||
        game_source->language != CSB_FMTOWNS_SWITCH_ENGLISH ||
        game_source->variant_id != handoff->variant_id)
        return 0;
    /* F7244 case 2 has no choices. F7288 and F0451 select the
     * shared A: drive; F7136/F7122 substitute G2282_[1] ("A:\"). */
    {
        uint8_t prompt[37u];
        if (memcmp(game_source->save_prompt + 33u, "%DEVICE%", 8u) != 0)
            return 0;
        memcpy(prompt, game_source->save_prompt, 33u);
        prompt[33] = 'A';
        prompt[34] = ':';
        prompt[35] = '\\';
        prompt[36] = 0u;
        c06_dialog_title(font, prompt, sizeof(prompt), pixels);
    }
    receipt.valid = 1;
    receipt.language = CSB_FMTOWNS_SWITCH_ENGLISH;
    receipt.source_fnv1a = handoff->executable_fnv1a ^ font->source_fnv1a ^
                            game_source->source_fnv1a;
    receipt.pixel_fnv1a = fnv1a(pixels, CSB_V1_FMTOWNS_UTILITY_SCREEN_PIXELS);
    receipt.source_evidence =
        "Tsugaru F31J/TBIOS capture; F31E UTILE.EXP string table: "
        "GAME SAVE DISK / DISK IN %DEVICE%; CEDTDATA.C G7061/G2259";
    if (out_receipt) *out_receipt = receipt;
    return 1;
}

static void blit(const uint8_t *source, int width, int height, int x, int y,
                 int transparent, uint8_t *pixels)
{
    int source_x, source_y;
    for (source_y = 0; source_y < height; ++source_y) {
        for (source_x = 0; source_x < width; ++source_x) {
            uint8_t color = source[(size_t)source_y * width + source_x];
            if (color != transparent)
                fill((C06_Box){x + source_x, x + source_x, y + source_y,
                                y + source_y}, color, pixels);
        }
    }
}

static uint32_t portrait_catalog_hash(
    const CSB_V1_FmtownsUtilityPortraitCatalog *catalog)
{
    uint32_t hash = 2166136261u;
    uint16_t index;
    if (!catalog || !catalog->valid) return 0u;
    for (index = 0u; index < catalog->entry_count; ++index) {
        const CSB_V1_FmtownsUtilityPortraitCatalogEntry *entry =
            &catalog->entries[index];
        size_t i;
        for (i = 0u; i < sizeof(entry->filename) && entry->filename[i]; ++i) {
            hash ^= (uint8_t)entry->filename[i];
            hash *= 16777619u;
        }
        hash ^= entry->source_fnv1a;
        hash *= 16777619u;
        hash ^= entry->portrait.pixel_fnv1a;
        hash *= 16777619u;
    }
    return hash ? hash : 1u;
}

static int picker_box_contains(int left, int right, int top, int bottom,
                               int x, int y)
{
    return x >= left && x <= right && y >= top && y <= bottom;
}

/* ReDMCSB CEDT014.C F7193 removes non-trailing extensions.
 * CEDTINCF.C F7079 uppercases the displayed name. Keep the catalog
 * filename intact so it remains usable for file access. */
static void picker_display_name(const char *filename, size_t capacity,
                                uint8_t *display)
{
    size_t i;
    for (i = 0u; i + 1u < capacity && filename[i]; ++i) {
        unsigned char ch = (unsigned char)filename[i];
        if (ch == '.' && filename[i + 1u]) break;
        display[i] = (uint8_t)(ch >= 'a' && ch <= 'z' ? ch - 'a' + 'A' : ch);
    }
    display[i] = 0u;
}

int csb_v1_fmtowns_utility_file_picker_open(
    const CSB_V1_FmtownsUtilityPortraitCatalog *catalog,
    uint16_t initial_index,
    CSB_V1_FmtownsUtilityFilePicker *out_picker)
{
    uint32_t hash;
    if (!out_picker) return 0;
    memset(out_picker, 0, sizeof(*out_picker));
    hash = portrait_catalog_hash(catalog);
    if (!hash || (catalog->entry_count == 0u ? initial_index != 0u :
        (initial_index >= catalog->entry_count ||
         !catalog->entries[initial_index].portrait.valid))) return 0;
    out_picker->valid = 1;
    /* F7083 always resets FirstFileNameIndex before drawing the list. */
    out_picker->first_index = 0u;
    out_picker->selected_index = catalog->entry_count ? initial_index : UINT16_MAX;
    out_picker->catalog_fnv1a = hash;
    out_picker->catalog = catalog;
    out_picker->source_evidence =
        "ReDMCSB CEDT008.C F7083/F7084; CEDTDATA.C G2285/G7048/G7049";
    return 1;
}

int csb_v1_fmtowns_utility_file_picker_input(
    CSB_V1_FmtownsUtilityFilePicker *picker,
    int16_t source_x, int16_t source_y,
    int *out_command, int *out_catalog_index)
{
    int command = 0;
    int index = -1;
    int row;
    int japanese;
    if (out_command) *out_command = 0;
    if (out_catalog_index) *out_catalog_index = -1;
    if (!picker || !picker->valid || !picker->catalog ||
        picker->catalog_fnv1a != portrait_catalog_hash(picker->catalog)) return 0;
    /* G2285 uses wider, taller New Disk and Cancel boxes in F31J. */
    japanese = picker->catalog->language == CSB_FMTOWNS_SWITCH_JAPANESE;
    if (picker_box_contains(77, 129, 63, 135, source_x, source_y)) {
        command = CSB_V1_FMTOWNS_FILE_PICKER_FILE_LIST;
        row = ((int)source_y - 62) / 8; /* F7084's FileListTopOnScreen. */
        if (row < 0) row = 0;
        if (row > 8) row = 8;
        index = (int)picker->first_index + row;
        /* F7084 retries input for an empty row without returning a file
         * selection. In particular, a newly saved portrait disk may contain
         * only one name. */
        if (index >= (int)picker->catalog->entry_count) return 0;
        picker->selected_index = (uint16_t)index;
    } else if (japanese ? picker_box_contains(157, 247, 101, 118, source_x, source_y) :
                          picker_box_contains(165, 237, 106, 114, source_x, source_y)) {
        command = CSB_V1_FMTOWNS_FILE_PICKER_NEW_DISK;
    } else if (japanese ? picker_box_contains(157, 247, 126, 143, source_x, source_y) :
                          picker_box_contains(165, 237, 126, 134, source_x, source_y)) {
        command = CSB_V1_FMTOWNS_FILE_PICKER_CANCEL;
    } else if (picker_box_contains(135, 151, 63, 98, source_x, source_y)) {
        command = CSB_V1_FMTOWNS_FILE_PICKER_UP;
        if (picker->first_index > 0u) {
            picker->first_index--;
        }
    } else if (picker_box_contains(135, 151, 100, 135, source_x, source_y)) {
        command = CSB_V1_FMTOWNS_FILE_PICKER_DOWN;
        if ((unsigned int)picker->catalog->entry_count >
            (unsigned int)picker->first_index + 9u) {
            picker->first_index++;
        }
    } else {
        return 0;
    }
    if (out_command) *out_command = command;
    if (out_catalog_index) *out_catalog_index = index;
    return 1;
}

int csb_v1_fmtowns_utility_file_picker_hold_advance(
    CSB_V1_FmtownsUtilityFilePicker *picker, uint32_t elapsed_ms)
{
    uint64_t phase, ticks;
    uint16_t before;
    int command, index;
    if (!picker || !picker->valid ||
        (picker->hold_command != CSB_V1_FMTOWNS_FILE_PICKER_UP &&
         picker->hold_command != CSB_V1_FMTOWNS_FILE_PICKER_DOWN)) return 0;
    phase = (uint64_t)picker->hold_vblank_phase + (uint64_t)elapsed_ms * 60u;
    ticks = phase / 1000u;
    picker->hold_vblank_phase = (uint32_t)(phase % 1000u);
    before = picker->first_index;
    /* At most one list length of movement is possible before reaching
     * an edge. Avoid looping over a long suspended host interval. */
    if (!picker->catalog) return 0;
    if (ticks > picker->catalog->entry_count) ticks = picker->catalog->entry_count;
    while (ticks--) {
        uint16_t previous = picker->first_index;
        if (!csb_v1_fmtowns_utility_file_picker_input(
                picker, 140,
                picker->hold_command == CSB_V1_FMTOWNS_FILE_PICKER_UP ? 80 : 115,
                &command, &index) || previous == picker->first_index) break;
    }
    return before != picker->first_index;
}

int csb_v1_fmtowns_utility_render_japanese_file_picker(
    const CSB_V1_FmtownsUtilityHandoffReceipt *handoff,
    const CSB_V1_FmtownsUtilityFontReceipt *font,
    const CSB_V1_FmtownsUtilityFilePicker *picker,
    uint8_t *pixels, size_t pixel_capacity,
    CSB_V1_FmtownsUtilityRenderReceipt *out_receipt)
{
    /* CEDTDATA.C G7070/G7066/G7067, F31J Shift-JIS strings.
     * CEDTINC4.C F7070 uses F7342's 16-pixel Japanese glyphs and
     * 18-pixel line step. Coordinates on this surface are doubled. */
    static const uint8_t title1[] = {0x82,0xc7,0x82,0xcc,0x8f,0xd1,0x91,0x9c,0x89,0xe6,0x82,0xcc};
    static const uint8_t title2[] = {0x93,0xc7,0x8d,0x9e,0x82,0xc5,0x82,0xb7,0x82,0xa9,'?'};
    static const uint8_t new_disk[] = {0x90,0x56,0x82,0xb5,0x82,0xa2,0xc3,0xde,0xa8,0xbd,0xb8};
    static const uint8_t cancel[] = {0xb7,0xac,0xdd,0xbe,0xd9};
    uint8_t arrows[32u * 75u];
    CSB_V1_FmtownsItemDecodeReceipt decoded;
    uint32_t catalog_hash;
    unsigned int row;
    if (out_receipt) memset(out_receipt, 0, sizeof(*out_receipt));
    if (!handoff || !handoff->valid || !handoff->static_art_verified ||
        handoff->language != CSB_FMTOWNS_SWITCH_JAPANESE ||
        !handoff->file_picker_arrows_fnv1a ||
        !font || !font->valid || font->language != CSB_FMTOWNS_SWITCH_JAPANESE ||
        !picker || !picker->valid || !picker->catalog ||
        picker->catalog->language != CSB_FMTOWNS_SWITCH_JAPANESE ||
        picker->catalog_fnv1a != (catalog_hash = portrait_catalog_hash(picker->catalog)) ||
        !pixels || pixel_capacity < CSB_V1_FMTOWNS_UTILITY_JAPANESE_SCREEN_PIXELS ||
        !fmtowns_bios_host_current_pc34()) return 0;
    memset(&decoded, 0, sizeof(decoded));
    if (!csb_v1_fmtowns_img2_decode_strided(
            handoff->file_picker_arrows, CSB_V1_FMTOWNS_UTILITY_FILE_PICKER_ARROWS_BYTES,
            31u, 75u, 32u, arrows, sizeof(arrows), &decoded) ||
        !decoded.valid || decoded.stream_bytes_consumed !=
            CSB_V1_FMTOWNS_UTILITY_FILE_PICKER_ARROWS_STREAM_BYTES) return 0;
    memset(pixels, C00_BLACK, CSB_V1_FMTOWNS_UTILITY_JAPANESE_SCREEN_PIXELS);
    /* F7072 passes G2256 to F7030 with width -2. */
    c06_japanese_source_box(c06_japanese_scaled_box((C06_Box){62,255,48,149}),
                            -2, C15_WHITE, 12, pixels);
    /* F7070 centers each line at G7033=202, baseline G7034=66.
     * F7339 places the Japanese glyph top 14 logical pixels above it. */
    if (!c06_japanese_text(404 - 192 / 2, 104, C15_WHITE, 12,
                           title1, sizeof(title1), pixels) ||
        !c06_japanese_text(404 - 176 / 2, 140, C15_WHITE, 12,
                           title2, sizeof(title2), pixels)) return 0;
    c06_japanese_source_box(c06_japanese_scaled_box((C06_Box){77,129,63,135}),
                            1, C02_LIGHT_GRAY, C00_BLACK, pixels);
    for (row = 0u; row < 75u; ++row) {
        unsigned int col;
        /* G2284 is x=134..152. IMG2's decoded stride is 32,
         * but F7330 copies only the 19-pixel destination box. */
        for (col = 0u; col < 19u; ++col) {
            uint8_t color = arrows[row * 32u + col];
            if (color != C01_DARK_GRAY) {
                int x = (134 + (int)col) * 2, y = (62 + (int)row) * 2;
                c06_japanese_fill((C06_Box){x,x+1,y,y+1}, color, pixels);
            }
        }
    }
    /* F7034 centers using F7342's width. G7066 is 88 logical pixels
     * in F31J (three 16px pairs and five 8px ANK characters). */
    c06_japanese_source_box(c06_japanese_scaled_box((C06_Box){157,247,101,118}),
                            2, C02_LIGHT_GRAY, C00_BLACK, pixels);
    c06_japanese_source_box(c06_japanese_scaled_box((C06_Box){157,247,126,143}),
                            2, C02_LIGHT_GRAY, C00_BLACK, pixels);
    if (!c06_japanese_text(404 - 176 / 2, 204, C15_WHITE, C00_BLACK,
                           new_disk, sizeof(new_disk), pixels) ||
        !c06_japanese_text(404 - 80 / 2, 254, C15_WHITE, C00_BLACK,
                           cancel, sizeof(cancel), pixels)) return 0;
    /* F7080 writes the uppercase 8.3 names with the C06 font into the
     * logical list bitmap. Expand its pixels to the F31J surface. */
    c06_japanese_fill(c06_japanese_scaled_box((C06_Box){77,129,63,135}),
                      C00_BLACK, pixels);
    for (row = 0u; row < 9u; ++row) {
        uint16_t index = (uint16_t)(picker->first_index + row);
        uint8_t display[sizeof(picker->catalog->entries[0].filename)];
        size_t length = 0u;
        if (index >= picker->catalog->entry_count) break;
        picker_display_name(picker->catalog->entries[index].filename, sizeof(display), display);
        while (length < sizeof(display) && display[length]) {
            if (display[length] < 0x20u || display[length] >= 0x20u + C06_FONT_GLYPHS)
                return 0;
            ++length;
        }
        c06_japanese_c06_font_text(font, 80, 69 + (int)row * 8, C15_WHITE,
                                   C00_BLACK, display, length, pixels);
    }
    if (out_receipt) {
        out_receipt->valid = 1;
        out_receipt->language = CSB_FMTOWNS_SWITCH_JAPANESE;
        out_receipt->source_fnv1a = handoff->executable_fnv1a ^
                                    font->source_fnv1a ^ catalog_hash;
        out_receipt->pixel_fnv1a = fnv1a(pixels, CSB_V1_FMTOWNS_UTILITY_JAPANESE_SCREEN_PIXELS);
        out_receipt->file_picker_first_index = picker->first_index;
        out_receipt->file_picker_selected_index = picker->selected_index;
        out_receipt->source_evidence =
            "ReDMCSB CEDT008.C F7080/F7082; CEDTINC4.C F7070; "
            "CEDTDATA.C G2285/G7033/G7034/G7066/G7067/G7070";
    }
    return 1;
}

int csb_v1_fmtowns_utility_render_file_picker(
    const CSB_V1_FmtownsUtilityHandoffReceipt *handoff,
    const CSB_V1_FmtownsUtilityFontReceipt *font,
    const CSB_V1_FmtownsUtilityFilePicker *picker,
    uint8_t *pixels, size_t pixel_capacity,
    CSB_V1_FmtownsUtilityRenderReceipt *out_receipt)
{
    static const uint8_t title_first[] = "PLEASE SELECT";
    static const uint8_t title_second[] = "A PORTRAIT";
    static const uint8_t new_disk[] = "NEW DISK";
    static const uint8_t cancel[] = "CANCEL";
    uint8_t arrows[32u * 75u];
    CSB_V1_FmtownsItemDecodeReceipt decoded;
    uint32_t catalog_hash;
    uint16_t row;
    if (out_receipt) memset(out_receipt, 0, sizeof(*out_receipt));
    if (!handoff || !font || !picker || !pixels ||
        pixel_capacity < CSB_V1_FMTOWNS_UTILITY_SCREEN_PIXELS ||
        !handoff->valid || !handoff->static_art_verified ||
        !handoff->file_picker_arrows_fnv1a || !font->valid ||
        !picker->valid || !picker->catalog ||
        handoff->language != CSB_FMTOWNS_SWITCH_ENGLISH ||
        font->language != CSB_FMTOWNS_SWITCH_ENGLISH ||
        picker->catalog_fnv1a != (catalog_hash = portrait_catalog_hash(picker->catalog)))
        return 0;
    memset(&decoded, 0, sizeof(decoded));
    if (!csb_v1_fmtowns_img2_decode_strided(
            handoff->file_picker_arrows,
            CSB_V1_FMTOWNS_UTILITY_FILE_PICKER_ARROWS_BYTES,
            31u, 75u, 32u, arrows, sizeof(arrows), &decoded) ||
        !decoded.valid || decoded.stream_bytes_consumed !=
            CSB_V1_FMTOWNS_UTILITY_FILE_PICKER_ARROWS_STREAM_BYTES)
        return 0;

    memset(pixels, C00_BLACK, CSB_V1_FMTOWNS_UTILITY_SCREEN_PIXELS);
    /* F7072 expands G2256 by two before F7030 adds the white strips.
     * F7082 then draws G7070 via F7070.
     * This English title is split at the newline, centered at G7033, with
     * F7342's 13-pixel baseline step (CEDTDATA.C, CEDTINC4.C). */
    /* F7072/F7030 use G2256 with width -2. */
    source_filled_box((C06_Box){62, 255, 48, 149}, -2, C15_WHITE, 12, pixels);
    text(font, 202 - (int)((sizeof(title_first) - 1u) * 6u) / 2,
         66, C15_WHITE, 12, title_first, sizeof(title_first), pixels);
    text(font, 202 - (int)((sizeof(title_second) - 1u) * 6u) / 2,
         79, C15_WHITE, 12, title_second, sizeof(title_second), pixels);
    source_filled_box((C06_Box){77, 129, 63, 135}, 1, C02_LIGHT_GRAY, C00_BLACK, pixels);
    /* F7330 copies G2284's 19 columns from each 32-pixel source row. */
    for (row = 0u; row < 75u; ++row)
        blit(arrows + row * 32u, 19, 1, 134, 62 + row, C01_DARK_GRAY, pixels);
    button((C06_Box){165, 237, 106, 114}, new_disk, sizeof(new_disk) - 1u,
                  font, pixels);
    button((C06_Box){165, 237, 126, 134}, cancel, sizeof(cancel) - 1u,
                  font, pixels);
    /* F7080 clears its list bitmap and blits it without transparency over
     * the interior of F7030's box. */
    fill((C06_Box){77, 129, 63, 135}, C00_BLACK, pixels);
    for (row = 0u; row < 9u; ++row) {
        uint16_t index = (uint16_t)(picker->first_index + row);
        uint8_t display[sizeof(picker->catalog->entries[0].filename)];
        if (index >= picker->catalog->entry_count) break;
        /* F7080 passes G7051 (6) to F7341 in the bitmap whose
         * screen origin is y=63; F7338 places glyphs at baseline-4. */
        picker_display_name(picker->catalog->entries[index].filename,
                            sizeof(display), display);
        text(font, 80, 69 + (int)row * 8, C15_WHITE, C00_BLACK,
             display, sizeof(display), pixels);
    }
    /* F7083/F7080 draw the list without a selected row. F7084 inverts
     * the pressed box transiently and F7085 removes that inversion on
     * closing. The stored index is not a persistent visual selection. */
    if (out_receipt) {
        out_receipt->valid = 1;
        out_receipt->language = CSB_FMTOWNS_SWITCH_ENGLISH;
        out_receipt->source_fnv1a = handoff->executable_fnv1a ^
                                    font->source_fnv1a ^ catalog_hash;
        out_receipt->pixel_fnv1a = fnv1a(
            pixels, CSB_V1_FMTOWNS_UTILITY_SCREEN_PIXELS);
        out_receipt->file_picker_first_index = picker->first_index;
        out_receipt->file_picker_selected_index = picker->selected_index;
        out_receipt->source_evidence =
            "ReDMCSB CEDT008.C F7080/F7081/F7083/F7084; "
            "CEDTINCF.C F7082; CEDTDATA.C G2285/G2284/G7046-G7051";
    }
    return 1;
}

int csb_v1_fmtowns_utility_render_editor(
    const CSB_V1_FmtownsUtilityHandoffReceipt *handoff,
    const CSB_V1_FmtownsUtilityMenuReceipt *menu,
    const CSB_V1_FmtownsUtilityFontReceipt *font,
    const CSB_V1_PartyState *party,
    const CSB_V1_FmtownsStartupPortraitReceipt *portraits,
    uint16_t selected_champion_index, uint8_t selected_color_index,
    int edit_field, uint8_t edit_character_index, int text_cursor_visible,
    uint8_t *pixels, size_t pixel_capacity,
    CSB_V1_FmtownsUtilityRenderReceipt *out_receipt)
{
    static const C06_Box boxes[6] = {
        {2, 92, 186, 194}, {102, 192, 186, 194}, {202, 316, 186, 194},
        {156, 196, 159, 167}, {225, 253, 159, 167}, {288, 316, 5, 13}
    };
    static const C06_Box portrait_boxes[4] = {
        {11, 42, 14, 42}, {78, 109, 14, 42}, {145, 176, 14, 42}, {211, 242, 14, 42}
    };
    static const C06_Box name_boxes[4] = {
        {4, 48, 3, 11}, {71, 115, 3, 11}, {138, 182, 3, 11}, {205, 249, 3, 11}
    };
    static const C06_Box edit_boxes[2] = {
        {15, 59, 87, 95}, {15, 131, 100, 108}
    };
    uint8_t mirror[48u * 41u];
    uint8_t portrait[CSB_FMTOWNS_PORTRAIT_PIXEL_COUNT];
    uint8_t selected_portrait[CSB_FMTOWNS_PORTRAIT_PIXEL_COUNT];
    CSB_V1_FmtownsItemDecodeReceipt decoded;
    unsigned int index, champion_count;
    size_t max_bytes;
    const uint8_t *label;

    if (out_receipt) memset(out_receipt, 0, sizeof(*out_receipt));
    if (!handoff || !menu || !font || !party || !portraits || !pixels ||
        pixel_capacity < CSB_V1_FMTOWNS_UTILITY_SCREEN_PIXELS ||
        !handoff->valid || !handoff->static_art_verified || !menu->valid ||
        !font->valid || !portraits->valid ||
        handoff->language != CSB_FMTOWNS_SWITCH_ENGLISH ||
        menu->language != CSB_FMTOWNS_SWITCH_ENGLISH ||
        font->language != CSB_FMTOWNS_SWITCH_ENGLISH ||
        portraits->language != CSB_FMTOWNS_SWITCH_ENGLISH ||
        party->ChampionCount < 1 || party->ChampionCount > CSB_V1_MAX_CHAMPIONS)
        return 0;
    champion_count = (unsigned int)party->ChampionCount;
    if (selected_champion_index >= champion_count || selected_color_index > 15u ||
        edit_field < -1 || edit_field > 1 ||
        (text_cursor_visible != 0 && text_cursor_visible != 1))
        return 0;
    memset(&decoded, 0, sizeof(decoded));
    if (!csb_v1_fmtowns_img2_decode(handoff->mirror_bitmap,
                                    CSB_V1_FMTOWNS_UTILITY_MIRROR_BITMAP_BYTES,
                                    48u, 41u, mirror, sizeof(mirror), &decoded) ||
        !decoded.valid || decoded.stream_bytes_consumed !=
                         CSB_V1_FMTOWNS_UTILITY_MIRROR_BITMAP_BYTES ||
        !csb_v1_fmtowns_portrait_decode_planar(
            portraits->source_bytes[selected_champion_index],
            CSB_V1_FMTOWNS_STARTUP_PORTRAIT_BYTES, selected_portrait,
            sizeof(selected_portrait)))
        return 0;

    memset(pixels, C00_BLACK, CSB_V1_FMTOWNS_UTILITY_SCREEN_PIXELS);
    for (index = 0u; index < 6u; ++index) {
        label = menu_label(menu, index, &max_bytes);
        if (!label) return 0;
        button(boxes[index], label, max_bytes, font, pixels);
    }
    source_filled_box((C06_Box){157, 252, 60, 146}, 3, C03_DARK_BROWN, C00_BLACK, pixels);
    for (index = 0u; index < champion_count; ++index) {
        if (!csb_v1_fmtowns_portrait_decode_planar(portraits->source_bytes[index],
                                                   CSB_V1_FMTOWNS_STARTUP_PORTRAIT_BYTES,
                                                   portrait, sizeof(portrait))) return 0;
        fill(name_boxes[index], C01_DARK_GRAY, pixels);
        text(font, name_boxes[index].left + 2, 9,
             index == selected_champion_index ? C09_GOLD : C15_WHITE,
             C01_DARK_GRAY,
             (const uint8_t *)party->Champions[index].Name,
             CSB_V1_MAX_NAME_LEN, pixels);
        source_filled_box(portrait_boxes[index], 1,
                   index == selected_champion_index ? C15_WHITE : C00_BLACK,
                   C01_DARK_GRAY, pixels);
        blit(portrait, 32, 29, portrait_boxes[index].left,
             portrait_boxes[index].top, -1, pixels);
    }
    blit(mirror, 48, 41, 77, 56, -1, pixels);
    /* ReDMCSB CEDT006.C F7031/F7033 keeps the selected portrait distinct
     * from the top-row iteration.  Reusing the latter's scratch buffer here
     * made the zoom pane show the final champion whenever the party held
     * more than one original MINI.DAT portrait. */
    blit(selected_portrait, 32, 29, 83, 62, C01_DARK_GRAY, pixels);
    for (index = 0u; index < 32u; ++index) {
        unsigned int y;
        for (y = 0u; y < 29u; ++y) {
            uint8_t color = selected_portrait[y * 32u + index];
            fill((C06_Box){157 + (int)index * 3, 159 + (int)index * 3,
                            60 + (int)y * 3, 62 + (int)y * 3}, color, pixels);
        }
    }
    c06_draw_palette(selected_color_index, pixels);
    /* CEDT006.C F7038/F7027: source text fields and the one-pixel cursor.
     * The font and underscores are native F31 bytes, not host widgets. */
    for (index = 0u; index < 2u; ++index) {
        const uint8_t *value = (const uint8_t *)(index == 0u
            ? party->Champions[selected_champion_index].Name
            : party->Champions[selected_champion_index].Title);
        unsigned int maximum = index == 0u ? 7u : 19u;
        fill(edit_boxes[index], C01_DARK_GRAY, pixels);
        text(font, edit_boxes[index].left + 2, edit_boxes[index].bottom - 2,
             C09_GOLD, C01_DARK_GRAY, value, maximum, pixels);
        text(font, edit_boxes[index].left + 2 +
                    (int)c06_text_length((const char *)value, maximum) * 6,
             edit_boxes[index].bottom - 2, C09_GOLD, C01_DARK_GRAY,
             (const uint8_t *)"___________________" + (19u - maximum +
             c06_text_length((const char *)value, maximum)), maximum, pixels);
    }
    if (edit_field >= 0 && text_cursor_visible) {
        C06_Box cursor = edit_boxes[edit_field];
        cursor.left = cursor.right = cursor.left + 1 + (int)edit_character_index * 6;
        fill(cursor, C15_WHITE, pixels);
    }

    if (out_receipt) {
        out_receipt->valid = 1;
        out_receipt->language = CSB_FMTOWNS_SWITCH_ENGLISH;
        out_receipt->source_fnv1a = handoff->executable_fnv1a ^
                                    menu->source_fnv1a ^ font->source_fnv1a ^
                                    portraits->source_fnv1a;
        out_receipt->pixel_fnv1a = fnv1a(pixels,
                                         CSB_V1_FMTOWNS_UTILITY_SCREEN_PIXELS);
        out_receipt->rendered_champion_count = (uint16_t)champion_count;
        out_receipt->selected_champion_index = selected_champion_index;
        out_receipt->selected_color_index = selected_color_index;
        out_receipt->source_evidence =
            "ReDMCSB CEDT006.C F7030/F7031/F7032/F7033/F7034/F7042; "
            "CEDT018.C F0689; CEDT019.C F2124; CEDT030.C F7338";
    }
    return 1;
}

int csb_v1_fmtowns_utility_render_initial(
    const CSB_V1_FmtownsUtilityHandoffReceipt *handoff,
    const CSB_V1_FmtownsUtilityMenuReceipt *menu,
    const CSB_V1_FmtownsUtilityFontReceipt *font,
    const CSB_V1_PartyState *party,
    const CSB_V1_FmtownsStartupPortraitReceipt *portraits,
    uint8_t *pixels, size_t pixel_capacity,
    CSB_V1_FmtownsUtilityRenderReceipt *out_receipt)
{
    return csb_v1_fmtowns_utility_render_editor(
        handoff, menu, font, party, portraits, 0u, 0u, -1, 0u, 0, pixels,
        pixel_capacity, out_receipt);
}

int csb_v1_fmtowns_utility_render_save_dialog(
    const CSB_V1_FmtownsUtilityHandoffReceipt *handoff,
    const CSB_V1_FmtownsUtilityMenuReceipt *menu,
    const CSB_V1_FmtownsUtilityFontReceipt *font,
    const CSB_V1_PartyState *party,
    const CSB_V1_FmtownsStartupPortraitReceipt *portraits,
    uint16_t selected_champion_index, uint8_t selected_color_index,
    uint8_t *pixels, size_t pixel_capacity,
    CSB_V1_FmtownsUtilityRenderReceipt *out_receipt)
{
    static const uint8_t title[] = "YOU MAY SAVE EITHER\nTHE WHOLE GAME OR THE\nSELECTED CHAMPION'S PORTRAIT";
    static const uint8_t game[] = "GAME";
    static const uint8_t portrait[] = "PORTRAIT";
    static const uint8_t cancel[] = "CANCEL";
    CSB_V1_FmtownsUtilityRenderReceipt receipt;

    memset(&receipt, 0, sizeof(receipt));
    if (!csb_v1_fmtowns_utility_render_editor(
            handoff, menu, font, party, portraits, selected_champion_index,
            selected_color_index, -1, 0u, 0, pixels, pixel_capacity, &receipt)) return 0;
    /* CEDT001.C F7001 calls F7072 with G2254/G2261.  The dialog's text and
     * three labels are the original F31E CEDTDATA strings, rendered with
     * the verified F31 font; its button rectangles are G2261 exactly. */
    c06_dialog_frame(pixels);
    c06_dialog_title(font, title, sizeof(title), pixels);
    button((C06_Box){80, 148, 108, 116}, game, sizeof(game), font, pixels);
    button((C06_Box){165, 237, 108, 116}, portrait, sizeof(portrait), font,
           pixels);
    button((C06_Box){123, 196, 128, 136}, cancel, sizeof(cancel), font,
           pixels);
    receipt.pixel_fnv1a = fnv1a(pixels, CSB_V1_FMTOWNS_UTILITY_SCREEN_PIXELS);
    receipt.source_evidence =
        "ReDMCSB CEDT001.C F7001_SaveChampions; CEDTDATA.C G2261/G7069/G7064";
    if (out_receipt) *out_receipt = receipt;
    return 1;
}

int csb_v1_fmtowns_utility_render_load_dialog(
    const CSB_V1_FmtownsUtilityHandoffReceipt *handoff,
    const CSB_V1_FmtownsUtilityMenuReceipt *menu,
    const CSB_V1_FmtownsUtilityFontReceipt *font,
    const CSB_V1_PartyState *party,
    const CSB_V1_FmtownsStartupPortraitReceipt *portraits,
    uint16_t selected_champion_index, uint8_t selected_color_index,
    uint8_t *pixels, size_t pixel_capacity,
    CSB_V1_FmtownsUtilityRenderReceipt *out_receipt)
{
    static const uint8_t title[] = "YOU MAY LOAD EITHER\nA SAVED GAME OR\nA CHAMPION PORTRAIT";
    static const uint8_t game[] = "GAME";
    static const uint8_t portrait[] = "PORTRAIT";
    static const uint8_t cancel[] = "CANCEL";
    CSB_V1_FmtownsUtilityRenderReceipt receipt;

    memset(&receipt, 0, sizeof(receipt));
    if (!csb_v1_fmtowns_utility_render_editor(
            handoff, menu, font, party, portraits, selected_champion_index,
            selected_color_index, -1, 0u, 0, pixels, pixel_capacity, &receipt)) return 0;
    /* CEDT001.C F7004 calls F7072 with G2254/G2261.  Its only difference
     * from F7001 is G7068's three original F31E text lines. */
    c06_dialog_frame(pixels);
    c06_dialog_title(font, title, sizeof(title), pixels);
    button((C06_Box){80, 148, 108, 116}, game, sizeof(game), font, pixels);
    button((C06_Box){165, 237, 108, 116}, portrait, sizeof(portrait), font,
           pixels);
    button((C06_Box){123, 196, 128, 136}, cancel, sizeof(cancel), font,
           pixels);
    receipt.pixel_fnv1a = fnv1a(pixels, CSB_V1_FMTOWNS_UTILITY_SCREEN_PIXELS);
    receipt.source_evidence =
        "ReDMCSB CEDT001.C F7004_LoadChampions; CEDTDATA.C G2261/G7068/G7064";
    if (out_receipt) *out_receipt = receipt;
    return 1;
}
