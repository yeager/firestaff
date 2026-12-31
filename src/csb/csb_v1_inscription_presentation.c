#include "csb_v1_inscription_presentation.h"
#include "csb_v1_f0169_native.h"
#include "dm1_v1_wall_ornament_pc34_compat.h"

#include <stdlib.h>
#include <string.h>

#include "memory_dungeon_dat_pc34_compat.h"
#include "dm1_v1_viewport_wall_ornament_ordinal_pc34_compat.h"
#include "dm1_v1_random_ornament_pc34_compat.h"
#include "csb_v1_dungeon_loader_pc34_compat.h"
#include "csb_v1_dungeon_world_pc34_compat.h"
#include "csb_v1_fmtowns_graphics_dat.h"

/* ReDMCSB DUNGEON.C F0168, G0256/G0257. Keep glyph indices
 * separate from host text, since index 0 is a valid glyph and 28..35
 * include symbols that cannot be represented by the ASCII conversion. */
int csb_v1_m648_decode_glyphs(const CSB_V1_RuntimeProfile *runtime,
                               uint16_t text_thing, uint8_t *out,
                               size_t capacity, size_t *out_size)
{
    static const uint8_t symbols[33] = "abcdefghijklmnopqrstuvwx01234567";
    static const uint8_t words[10][4] = {
        {28,0,0,0}, {29,0,0,0}, {19,7,4,26}, {24,14,20,26},
        {30,0,0,0}, {31,0,0,0}, {32,0,0,0}, {33,0,0,0},
        {34,0,0,0}, {35,0,0,0}
    };
    const CSB_V1_DungeonData *d;
    const uint8_t *record;
    size_t used = 0u, word_index, code_index = 0u;
    uint16_t packed = 0u;
    int record_size = 0, escape = 0;
    if (out_size) *out_size = 0u;
    if (!runtime || !(d = runtime->dungeon_handle) || !d->raw_data ||
        !out || capacity < 2u || THING_GET_TYPE(text_thing) != THING_TYPE_TEXTSTRING)
        return 0;
    record = csb_v1_dungeon_get_thing_record(d, text_thing, NULL, NULL, &record_size);
    if (!record || record_size < 4 || !(record[2] & 1u) ||
        d->text_data_base < 0 || d->text_word_count <= 0 ||
        d->text_data_base > d->raw_size ||
        (size_t)d->text_word_count > ((size_t)d->raw_size - (size_t)d->text_data_base) / 2u)
        return 0;
    word_index = (size_t)(((unsigned)record[2] | ((unsigned)record[3] << 8)) >> 3) & 0x1fffu;
    while (word_index < (size_t)d->text_word_count) {
        unsigned code;
        if (code_index == 0u) {
            const uint8_t *p = d->raw_data + d->text_data_base + word_index * 2u;
            packed = (uint16_t)((unsigned)p[0] | ((unsigned)p[1] << 8));
        }
        code = (packed >> (10u - 5u * code_index)) & 31u;
        if (++code_index == 3u) { code_index = 0u; ++word_index; }
        if (escape) {
            const uint8_t *replacement = NULL;
            uint8_t symbol[2];
            if (escape == 29) { symbol[0] = symbols[code]; symbol[1] = 0; replacement = symbol; }
            else if (code < 10u) replacement = words[code];
            /* G0257 words 2 and 3 occupy all four bytes and have no
             * zero terminator. Other entries contain one glyph. */
            if (replacement) {
                size_t length = escape == 30 && (code == 2u || code == 3u) ? 4u : 1u;
                while (length--) {
                    if (used >= capacity - 1u) return 0;
                    out[used++] = *replacement++;
                }
            }
            escape = 0;
        } else if (code == 31u) {
            out[used++] = 0x81u;
            if (out_size) *out_size = used;
            return 1;
        } else if (code == 29u || code == 30u) {
            escape = (int)code;
        } else {
            if (used >= capacity - 1u) return 0;
            out[used++] = code == 28u ? 0x80u : (uint8_t)code;
        }
    }
    return 0;
}

static int csb_v1_inscription_decode_selected(
    const CSB_V1_RuntimeProfile *runtime, uint16_t thing, char text[256])
{
    uint8_t empty_glyphs[2];
    size_t empty_size = 0u;
    /* F0172 publishes every visible C02, even when F0168 immediately
     * encounters code 31. F0107 then draws an empty first line. */
    if (csb_v1_m648_decode_glyphs(runtime, thing, empty_glyphs,
            sizeof(empty_glyphs), &empty_size) && empty_size == 1u) {
        text[0] = '\0';
        return 1;
    }
    if (runtime->variant_id == CSB_V1_VARIANT_FMTOWNS_EN) {
        uint8_t glyphs[256];
        size_t size;
        if (!csb_v1_m648_decode_glyphs(runtime, thing, glyphs, sizeof(glyphs), &size))
            return 0;
        /* Host translations are optional. The native glyph stream remains
         * available when a symbol has no unambiguous ASCII representation. */
        if (!csb_v1_runtime_decode_visible_inscription_text_pc34(runtime, thing, text, 256))
            text[0] = 0;
        return size > 1u;
    }
    if (runtime->variant_id == CSB_V1_VARIANT_ST20_EN ||
        runtime->variant_id == CSB_V1_VARIANT_ST21_EN ||
        runtime->variant_id == CSB_V1_VARIANT_AMIGA31_EN ||
        runtime->variant_id == CSB_V1_VARIANT_AMIGA31_MULTI ||
        runtime->variant_id == CSB_V1_VARIANT_AMIGA35_EN ||
        runtime->variant_id == CSB_V1_VARIANT_AMIGA35_MULTI) {
        uint8_t glyphs[256];
        size_t size, used = 0u;
        if (!csb_v1_m648_decode_glyphs(runtime, thing, glyphs, sizeof(glyphs), &size))
            return 0;
        /* DUNGEON.C F0168/G0257 and DUNVIEW.C F0107 (MEDIA009, MEDIA720):
         * escaped symbols are native M648 indices. Keep a host key for
         * optional translation while retaining the separate glyph stream. */
        for (size_t i = 0u; i + 1u < size; ++i) {
            unsigned glyph = glyphs[i];
            if (used >= 255u) return 0;
            text[used++] = glyph < 26u ? (char)('A' + glyph) :
                glyph == 26u ? ' ' : glyph == 27u ? '.' :
                glyph == 0x80u ? '\n' :
                glyph >= 32u && glyph < 127u ? (char)glyph : '?';
        }
        text[used] = '\0';
        return used > 0u;
    }
    return csb_v1_runtime_decode_visible_inscription_text_pc34(runtime, thing, text, 256);
}

static int f31j_sjis_lead(uint8_t value)
{
    return (value >= 0x81u && value <= 0x9fu) ||
           (value >= 0xe0u && value <= 0xfcu);
}

static int f31j_sjis_trail(uint8_t value)
{
    return value >= 0x40u && value <= 0xfcu && value != 0x7fu;
}

int csb_v1_f31j_unpack_f0168_text(
    const uint8_t *first_pass, size_t first_pass_size,
    uint8_t *output, size_t output_capacity, size_t *out_size)
{
    size_t source = 0u, destination = 0u;
    if (out_size) *out_size = 0u;
    if (!first_pass || !output || output_capacity == 0u ||
        first_pass_size == 0u) return 0;
    /* DUNGEON.C F0168 preserves one literal prefix byte after a leading A. */
    if (first_pass[source] == 'A') {
        if (++source >= first_pass_size || destination + 1u >= output_capacity)
            return 0;
        output[destination++] = first_pass[source++];
    }
    while (source < first_pass_size && first_pass[source] != 0u) {
        uint8_t value = first_pass[source];
        if (value == 0x81u && source + 1u < first_pass_size &&
            first_pass[source + 1u] == 0u) break;
        if (value >= 'A' && value <= 'P') {
            uint8_t low;
            if (source + 1u >= first_pass_size ||
                (low = first_pass[source + 1u]) < 'A' || low > 'P') return 0;
            value = (uint8_t)(((value - 'A') << 4) | (low - 'A'));
            source += 2u;
        } else {
            ++source;
        }
        if (destination + 1u >= output_capacity) return 0;
        output[destination++] = value;
    }
    if (source >= first_pass_size || destination == 0u) return 0;
    output[destination] = 0u;
    if (out_size) *out_size = destination;
    return 1;
}

int csb_v1_f31j_scroll_lines(const uint8_t *text, size_t size, int anchor_y,
    CSB_V1_F31JScrollLine *lines, size_t capacity, size_t *out_count)
{
    size_t length = 0u, start = 0u, count = 0u, visual;
    int baseline;
    if (out_count) *out_count = 0u;
    if (!text || !size || !lines || !capacity || !out_count ||
        anchor_y < -1024 || anchor_y > 1024) return 0;
    while (length < size && text[length]) ++length;
    if (!length || length == size || length > 511u) return 0;
    visual = (size_t)csb_v1_f0341_scroll_center_lines((const char *)text);
    if (!visual) return 0;
    /* F0341 F31J: -(((17 * lines) - G2341 - 1) >> 1) + 16;
     * G2341 is zero. Keep the odd-line rounding from the source. */
    baseline = anchor_y - (int)((17u * visual - 1u) >> 1) + 16;
    while (start < length) {
        size_t end = start;
        if (count >= capacity) return 0;
        while (end < length && text[end] != '\n') ++end;
        lines[count].offset = start;
        lines[count].length = end - start;
        lines[count].baseline_y = baseline + (int)count * 17;
        lines[count].japanese = end > start &&
            csb_v1_f31j_f0818_is_japanese(text + start, end - start);
        ++count;
        start = end + 1u;
    }
    *out_count = count;
    return count != 0u;
}

int csb_v1_f31j_f0646_printable_substring(
    const uint8_t *source, size_t source_size, size_t *in_out_index,
    int max_width, uint8_t *output, size_t output_capacity,
    CSB_V1_F31JPrintableSubstringReceipt *out_receipt)
{
    size_t at, used = 0u, break_source = (size_t)-1, break_used = 0u;
    int width = 0, break_width = 0, ja = 0, ank = 0;
    int break_ja = 0, break_ank = 0, overflow = 0;
    if (out_receipt) memset(out_receipt, 0, sizeof(*out_receipt));
    if (!source || !in_out_index || !output || output_capacity == 0u ||
        *in_out_index >= source_size || max_width <= 0) return 0;
    at = *in_out_index;
    while (at < source_size) {
        uint8_t value = source[at];
        int glyph_width, bytes;
        if (value == 0u || value == '\n') break;
        if (value == '|') {
            ++at;
            break_source = at; break_used = used; break_width = width;
            break_ja = ja; break_ank = ank;
            continue;
        }
        if (value == 0x1bu || value == 0x7cu) {
            glyph_width = 0; bytes = 1;
        } else if (f31j_sjis_lead(value)) {
            if (at + 1u >= source_size || !f31j_sjis_trail(source[at + 1u]))
                return 0;
            glyph_width = 16; bytes = 2;
        } else {
            glyph_width = 8; bytes = 1;
        }
        /* Exact F0646 comparison: a glyph that reaches the limit waits for
         * the next row (width + accumulated >= available). */
        if (width + glyph_width >= max_width) { overflow = 1; break; }
        if (used + (size_t)bytes + 1u > output_capacity) return 0;
        output[used++] = source[at++];
        if (bytes == 2) { output[used++] = source[at++]; ++ja; }
        else if (glyph_width) ++ank;
        width += glyph_width;
    }
    if (overflow) {
        /* TEXT.C F0646, MEDIA593: when no '|' was encountered, the
         * common tail returns the current index and width. Otherwise
         * resume after the last explicit break. */
        if (break_source != (size_t)-1) {
            at = break_source; used = break_used; width = break_width;
            ja = break_ja; ank = break_ank;
        }
    }
    output[used] = 0u;
    if (used == 0u && width == 0 && at == *in_out_index) return 0;
    if (out_receipt) {
        out_receipt->valid = 1;
        out_receipt->source_begin = *in_out_index;
        out_receipt->source_end = at;
        out_receipt->output_size = used;
        out_receipt->pixel_width = width;
        out_receipt->japanese_character_count = ja;
        out_receipt->ank_character_count = ank;
        out_receipt->stopped_at_explicit_break =
            break_source != (size_t)-1 && at == break_source;
    }
    *in_out_index = at;
    return 1;
}

/* F0818 tests the remaining string for a high bit or a leading ESC. */
int csb_v1_f31j_f0818_is_japanese(const uint8_t *s, size_t size)
{
    size_t i;
    if (size && s[0] == 0x1bu) return 1;
    for (i = 0u; i < size && s[i]; ++i) if (s[i] & 0x80u) return 1;
    return 0;
}

/* F0646's ASCII branch uses six-pixel cells and breaks at spaces. */
static int f31j_ascii_substring(const uint8_t *text, size_t size, size_t *at,
    int limit, uint8_t row[256], CSB_V1_F31JPrintableSubstringReceipt *r)
{
    size_t start = *at, i = start, space = (size_t)-1;
    int width = 0, space_width = 0;
    while (i < size && text[i] && text[i] != '\n') {
        if (text[i] & 0x80u) return 0;
        if (text[i] == ' ') { space = i; space_width = width; }
        if (width + 6 >= limit) {
            /* TEXT.C F0646's F31 ASCII path falls through to the
             * current index and width if no space was encountered. */
            if (space != (size_t)-1) {
                i = space;
                width = space_width;
            }
            /* A leading space is a valid zero-width F0646 break.
             * Consume it so the next inscription line can be drawn. */
            if (i == start && space == (size_t)-1) return 0;
            memcpy(row, text + start, i - start);
            row[i - start] = 0u;
            r->output_size = i - start; r->pixel_width = width;
            *at = space == (size_t)-1 ? i : i + 1u;
            return 1;
        }
        width += 6; ++i;
    }
    if (i - start >= 256u || i == start) return 0;
    memcpy(row, text + start, i - start); row[i - start] = 0u;
    r->output_size = i - start; r->pixel_width = width; *at = i;
    return 1;
}

/* TEXT2.C F0644 and JAPANESE.C F0952: once F0818 selects
 * Japanese, even ASCII bytes use the 8x16 system ANK font. */
int csb_v1_f31j_japanese_label_raster(
    const uint8_t *text, size_t size, CSB_V1_F31JGlyphProvider provider,
    void *context, uint8_t *pixels, size_t stride, int width, int height,
    int x, int y, int centered, uint8_t foreground, uint8_t background)
{
    struct LabelGlyph { uint8_t bits[32]; int width; } glyphs[64];
    size_t i = 0u, count = 0u;
    int total = 0;
    if (!text || !size || size > 64u || !provider || !pixels ||
        width <= 0 || width > 32768 || height <= 0 || height > 32768 ||
        stride < (size_t)width || stride > (size_t)-1 / (size_t)height ||
        x < -2048 || x > 32768 || y < -16 || y > 32768) return 0;
    while (i < size && text[i]) {
        uint8_t lead = text[i++], trail = 0u;
        int w;
        if (lead == 0x1bu || lead == 0x7cu) continue;
        if (f31j_sjis_lead(lead)) {
            if (i >= size || !f31j_sjis_trail(text[i])) return 0;
            trail = text[i++]; w = 16;
        } else w = 8;
        if (count >= 64u || !provider(context, lead, trail, glyphs[count].bits))
            return 0;
        glyphs[count++].width = w;
        total += w;
    }
    if (i >= size || !count) return 0;
    if (centered) x -= total >> 1;
    for (i = 0u; i < count; ++i) {
        int row, col;
        for (row = 0; row < 16; ++row) for (col = 0; col < glyphs[i].width; ++col) {
            int px = x + col, py = y + row;
            if (px >= 0 && px < width && px < 320 &&
                py >= 0 && py < height && py < 200)
                pixels[(size_t)py * stride + (size_t)px] =
                    (glyphs[i].bits[row * 2 + col / 8] & (0x80u >> (col & 7)))
                        ? foreground : background;
        }
        x += glyphs[i].width;
    }
    return 1;
}

int csb_v1_f31j_scroll_label_raster(
    const uint8_t *text, size_t size, CSB_V1_F31JGlyphProvider provider,
    void *context, uint8_t *screen, size_t stride, int screen_width,
    int screen_height, int viewport_x, int viewport_y, int center_x,
    int baseline_y)
{
    /* PANEL.C F0340:796 and TEXT2.C F0644: the destination is
     * G0296, not the screen. F31J places the 16px glyph at Y - 15. */
    if (!screen || screen_width < 224 || screen_height < 136 ||
        stride < (size_t)screen_width ||
        stride > (size_t)-1 / (size_t)screen_height ||
        viewport_x < 0 || viewport_x > screen_width - 224 ||
        viewport_y < 0 || viewport_y > screen_height - 136 ||
        baseline_y < -1 || baseline_y > 32768) return 0;
    return csb_v1_f31j_japanese_label_raster(text, size, provider, context,
        screen + (size_t)viewport_y * stride + (size_t)viewport_x,
        stride, 224, 136, center_x, baseline_y - 15, 1, 0, 15);
}


int csb_v1_f31j_inscription_raster(
    const uint8_t *text, size_t text_size, int plaque_width,
    const int anchor_x[4], const int anchor_y[4],
    CSB_V1_F31JGlyphProvider glyph_provider, void *context,
    const uint8_t *interface_font, size_t interface_font_size,
    uint8_t *viewport, size_t stride, int width, int height)
{
    struct Glyph { int x, y, line, w, h, opaque; uint8_t bits[32]; } glyphs[256];
    size_t index = 0u, count = 0u;
    int line, japanese;
    if (!text || !text_size || text_size > 256u || !anchor_x || !anchor_y ||
        !viewport || width <= 0 || width > 32768 || height <= 0 || height > 32768 ||
        stride < (size_t)width || stride > (size_t)-1 / (size_t)height ||
        plaque_width <= 16 || plaque_width > 32768) return 0;
    japanese = csb_v1_f31j_f0818_is_japanese(text, text_size);
    for (line = 0; line < 3 && index < text_size && text[index]; ++line) {
        uint8_t row[256];
        CSB_V1_F31JPrintableSubstringReceipt r;
        size_t i = 0u;
        int x, row_japanese;
        /* F0107 consumes an empty LF as a line without calling F0644. */
        if (text[index] == '\n') { ++index; continue; }
        if (anchor_x[line] < 0 || anchor_x[line] > width ||
            anchor_y[line] < 0 || anchor_y[line] > height) return 0;
        memset(&r, 0, sizeof(r));
        if (japanese ? !csb_v1_f31j_f0646_printable_substring(text, text_size,
                &index, plaque_width, row, sizeof(row), &r)
                     : !f31j_ascii_substring(text, text_size, &index,
                plaque_width, row, &r)) return 0;
        /* F0107 F31J: F0635 type 7 centers and bottom-aligns the
         * 16px zone. The white F0644 pass is offset by one pixel. */
        x = anchor_x[line] - ((r.pixel_width + 1) >> 1);
        row_japanese = csb_v1_f31j_f0818_is_japanese(row, r.output_size);
        while (i < r.output_size) {
            uint8_t lead = row[i++], trail = 0u;
            struct Glyph *g;
            if (row_japanese && (lead == 0x1bu || lead == 0x7cu)) continue;
            if (count >= 256u) return 0;
            g = &glyphs[count]; memset(g, 0, sizeof(*g));
            g->x = x; g->line = line;
            if (row_japanese) {
                if (f31j_sjis_lead(lead)) {
                    if (i >= r.output_size || !f31j_sjis_trail(row[i])) return 0;
                    trail = row[i++]; g->w = 16;
                } else g->w = 8;
                if (!glyph_provider ||
                    !glyph_provider(context, lead, trail, g->bits)) {
                    return 0;
                }
                g->h = 16; g->y = anchor_y[line] - 15;
            } else {
                int y, col;
                if (!interface_font || interface_font_size != 768u || lead >= 128u)
                    return 0;
                g->w = 6; g->h = 6; g->y = anchor_y[line] - 4; g->opaque = 1;
                /* F0644 reads at character*8 + (8-G2082), width 6. */
                for (y = 0; y < 6; ++y) for (col = 0; col < 6; ++col) {
                    unsigned int bit = (unsigned int)lead * 8u + 3u + (unsigned int)col;
                    if (bit < 1024u &&
                        (interface_font[y * 128 + bit / 8u] & (0x80u >> (bit & 7u))))
                        g->bits[y * 2 + col / 8] |= (uint8_t)(0x80u >> (col & 7));
                }
            }
            x += g->w; ++count;
        }
        if (index < text_size && text[index] == '\n') ++index;
    }
    /* F0107 stops after C1002 even if more text remains. */
    if (!count || index >= text_size) return 0;
    /* DUNVIEW.C F0107 draws white at left+1/top+height, then C02
     * at left/bottom. F0644's Japanese branch is transparent, while
     * its M653 branch copies background 13 as well. */
    for (line = 0; line < 3; ++line) {
        for (int pass = 0; pass < 2; ++pass) {
            int shift = pass == 0 ? 1 : 0;
            for (size_t n = 0u; n < count; ++n) {
                int row, col;
                struct Glyph *g = &glyphs[n];
                if (g->line != line) continue;
                for (row = 0; row < g->h; ++row) for (col = 0; col < g->w; ++col) {
                    int x = g->x + col + shift, y = g->y + row + shift;
                    int ink = (g->bits[row * 2 + col / 8] & (0x80u >> (col & 7))) != 0;
                    if ((ink || g->opaque) && x >= 0 && x < width && y >= 0 && y < height)
                        viewport[(size_t)y * stride + (size_t)x] =
                            (uint8_t)(ink ? (pass == 0 ? 15 : 2) : 13);
                }
            }
        }
    }
    return 1;
}

static uint16_t layout_u16(const uint8_t *p, int be)
{ return be ? (uint16_t)((p[0] << 8) | p[1]) : (uint16_t)(p[0] | (p[1] << 8)); }

typedef struct CSB_V1_LayoutRecordView {
    uint16_t type;
    uint16_t parent;
    int16_t data1;
    int16_t data2;
} CSB_V1_LayoutRecordView;

static int layout_record(const uint8_t *layout, size_t size, int be,
                         uint16_t wanted, CSB_V1_LayoutRecordView *out)
{
    uint16_t ranges, r;
    size_t records;
    if (!layout || !out || size < 4 || layout_u16(layout, be) != 0xfc0du)
        return 0;
    ranges = layout_u16(layout + 2, be);
    if (!ranges || 4u + (size_t)ranges * 4u > size) return 0;
    records = 4u + (size_t)ranges * 4u;
    for (r = 0; r < ranges; ++r) {
        uint16_t first = layout_u16(layout + 4u + r * 4u, be);
        uint16_t last = layout_u16(layout + 6u + r * 4u, be);
        uint32_t idx;
        if (last < first) return 0;
        for (idx = first; idx <= last; ++idx, records += 8u) {
            if (records + 8u > size) return 0;
            if (idx == wanted) {
                out->type = layout_u16(layout + records, be);
                out->parent = layout_u16(layout + records + 2u, be);
                out->data1 = (int16_t)layout_u16(layout + records + 4u, be);
                out->data2 = (int16_t)layout_u16(layout + records + 6u, be);
                return 1;
            }
        }
    }
    return 0;
}

int csb_v1_media720_entrance_button_blit(const uint8_t *layout, size_t size, int big_endian,
    const uint8_t *buttons, int width, int height, int resume,
    uint8_t *screen, size_t screen_stride, size_t screen_size)
{
    CSB_V1_LayoutRecordView root, parent, point;
    int x, y;
    if (!buttons || !screen || width != 14 || height != (big_endian ? 26 : 39) ||
        (resume != 0 && resume != 1) || screen_stride < 320u || screen_stride > screen_size / 200u ||
        !layout_record(layout, size, big_endian, 1, &root) ||
        root.type != 9 || root.parent != 0 ||
        root.data1 != 320 || root.data2 != 200 ||
        !layout_record(layout, size, big_endian, 2, &parent) ||
        parent.type != 1 || parent.parent != 1 ||
        !layout_record(layout, size, big_endian, (uint16_t)(435 + resume), &point) ||
        point.type != 1 || point.parent != 2) return 0;
    x = parent.data1 + point.data1;
    y = parent.data2 + point.data2;
    if (x < 0 || y < 0 || x + 14 > 320 || y + 13 > 200) return 0;
    for (int row = 0; row < 13; ++row)
        memcpy(screen + (size_t)(y + row) * screen_stride + (size_t)x,
               buttons + (size_t)(resume * 13 + row) * 14u, 14u);
    return 1;
}

int csb_v1_fmtowns_entrance_button_blit(const uint8_t *layout, size_t size,
    const uint8_t *buttons, int width, int height, int resume,
    uint8_t *screen, size_t screen_size)
{
    return csb_v1_media720_entrance_button_blit(layout, size, 0, buttons,
        width, height, resume, screen, 320u, screen_size);
}

int csb_v1_fmtowns_entrance_primary_command_at_point(
    const uint8_t *layout, size_t size, int x, int y)
{
    static const struct { uint16_t point, box; int command; } zones[] = {
        {407, 406, 200}, {409, 408, 202}, {434, 433, 216}, {411, 410, 203}
    };
    CSB_V1_LayoutRecordView root, screen, box, point;
    size_t i;
    if (!layout_record(layout, size, 0, 1, &root) ||
        root.type != 9 || root.parent != 0 ||
        !layout_record(layout, size, 0, 2, &screen) ||
        screen.type != 1 || screen.parent != 1 ||
        screen.data1 != 0 || screen.data2 != 0 ||
        x < 0 || y < 0 || x >= root.data1 || y >= root.data2)
        return 0;
    /* ReDMCSB COMMAND.C:346-350 (G0445) maps C407 to C200 and
     * C409 to M566, C434 to C216 and C411 to M567. COORD.C:2115-2180,2451-2485
     * (F0635/F0637)
     * clips each point-anchored box to its parent.
     * F31E and F31J have different vertical positions and heights. */
    for (i = 0; i < sizeof(zones) / sizeof(zones[0]); ++i) {
        if (!layout_record(layout, size, 0, zones[i].box, &box) ||
            box.type != 9 || box.parent != 2 ||
            !layout_record(layout, size, 0, zones[i].point, &point) ||
            point.type != (zones[i].point == 411 ? 4 : 1) ||
            point.parent != zones[i].box)
            continue;
        /* C411 is anchored at the bottom left, unlike C407/C434. */
        int top = point.type == 4 ? (int)point.data2 - box.data2 + 1
                                  : point.data2;
        if (box.data1 > 0 && box.data2 > 0 &&
            x >= point.data1 && x < (int)point.data1 + box.data1 &&
            y >= top && y < top + box.data2)
            return zones[i].command;
    }
    return 0;
}

int csb_v1_media720_f31_hand_name_geometry(const uint8_t *layout, size_t size,
    int be, CSB_V1_F31HandNameGeometry *out)
{
    CSB_V1_LayoutRecordView root, screen, box, point;
    int width, height;
    if (!out || !layout_record(layout, size, be, 1, &root) ||
        root.type != 9 || root.parent != 0 ||
        !layout_record(layout, size, be, 2, &screen) ||
        screen.type != 1 || screen.parent != 1 ||
        !layout_record(layout, size, be, 16, &box) ||
        box.type != 9 || box.parent != 2 ||
        !layout_record(layout, size, be, 17, &point) ||
        point.type != 1 || point.parent != 16 ||
        screen.data1 != 0 || screen.data2 != 0 ||
        point.data1 < 0 || point.data2 < 0 ||
        point.data1 >= root.data1 || point.data2 >= root.data2)
        return 0;
    width = box.data1;
    height = box.data2;
    if (width > root.data1 - point.data1) width = root.data1 - point.data1;
    if (height > root.data2 - point.data2) height = root.data2 - point.data2;
    if (width <= 0 || height <= 0 || height > 16) return 0;
    /* COORD.C F0635 clips the measured bitmap to C016. TEXT2.C F0644
     * anchors a 16-row Japanese glyph at the clipped bottom minus 15. */
    out->x = point.data1;
    out->clear_y = point.data2;
    out->clear_width = width;
    out->clear_height = height;
    out->japanese_y = point.data2 + height - 16;
    return 1;
}

int csb_v1_media720_f0635_amiga_panel_anchor(
    const uint8_t *layout, size_t size, int zone, int required_type,
    int w, int h, int *x, int *y)
{
    CSB_V1_LayoutRecordView rec[3];
    int found[3] = {0};
    uint16_t ranges;
    size_t off;
    int ax, ay, be;
    if (!layout || size < 4 || !x || !y || w <= 0 || h <= 0 ||
        zone < 102 || zone > 32767) return 0;
    /* C696 uses the platform byte order. FM Towns and Amiga share
     * the C100/C101 panel alignment rules. */
    be = layout_u16(layout, 1) == 0xfc0d ? 1 : 0;
    if (layout_u16(layout, be) != 0xfc0d) return 0;
    ranges = layout_u16(layout + 2, be);
    if (!ranges || ranges > (size - 4) / 4) return 0;
    off = 4 + (size_t)ranges * 4;
    for (unsigned r = 0; r < ranges; ++r) {
        unsigned first = layout_u16(layout + 4 + 4*r, be);
        unsigned last = layout_u16(layout + 6 + 4*r, be);
        if (last < first || (size_t)(last-first+1) > (size-off)/8) return 0;
        for (unsigned n = first; n <= last; ++n, off += 8) {
            int k = n == 100 ? 0 : n == 101 ? 1 : n == (unsigned)zone ? 2 : -1;
            if (k < 0) continue;
            if (found[k]) return 0;
            found[k] = 1;
            rec[k].type = layout_u16(layout + off, be);
            rec[k].parent = layout_u16(layout + off + 2, be);
            rec[k].data1 = (int16_t)layout_u16(layout + off + 4, be);
            rec[k].data2 = (int16_t)layout_u16(layout + off + 6, be);
        }
    }
    if (!found[0] || !found[1] || !found[2] ||
        rec[0].type != 9 || rec[0].parent != 4 ||
        rec[0].data1 <= 0 || rec[0].data2 <= 0 ||
        rec[1].type != 0 || rec[1].parent != 100 || rec[2].parent != 101 ||
        (required_type >= 0 && rec[2].type != required_type)) return 0;
    ax = rec[1].data1 - ((rec[0].data1 + 1) >> 1) + rec[2].data1;
    ay = rec[1].data2 - ((rec[0].data2 + 1) >> 1) + rec[2].data2;
    switch (rec[2].type) {
    case 0: *x = ax - ((w+1)>>1); *y = ay - ((h+1)>>1); break;
    case 1: *x = ax; *y = ay; break;
    case 4: *x = ax; *y = ay - (h-1); break;
    case 8: *x = ax; *y = ay - ((h+1)>>1); break;
    default: return 0;
    }
    return *x >= 0 && *y >= 0 && (int64_t)*x + w <= 224 &&
           (int64_t)*y + h <= 136;
}

int csb_v1_media720_f0281_rename_origin(
    const uint8_t *layout, size_t size, int be, int title, int *out_x, int *out_y)
{
    CSB_V1_LayoutRecordView panel, zone;
    if (!out_x || !out_y ||
        !layout_record(layout, size, be, 101u, &panel) ||
        panel.type != 0u || panel.parent != 100u ||
        !layout_record(layout, size, be, title ? 575u : 574u, &zone) ||
        zone.type != 4u || zone.parent != 101u) return 0;
    /* F0636 resolves the one-pixel margin of the bottom-left anchor.
     * C101 is centered in the 224x136 viewport. */
    *out_x = panel.data1 - ((144 + 1) >> 1) + zone.data1;
    *out_y = panel.data2 - ((73 + 1) >> 1) + zone.data2;
    return *out_x >= 0 && *out_x < 224 && *out_y >= 0 && *out_y < 136;
}

int csb_v1_fmtowns_f0281_rename_origin(
    const uint8_t *layout, size_t size, int title, int *out_x, int *out_y)
{
    return csb_v1_media720_f0281_rename_origin(layout, size, 0, title,
                                               out_x, out_y);
}

int csb_v1_fmtowns_f0281_rename_command_at_point(
    const uint8_t *layout, size_t size, int x, int y)
{
    CSB_V1_LayoutRecordView dimensions, panel;
    int left, top, i;
    /* COMMAND.C G2045 uses C577/C579/C581 and C583..C613.
     * Their type-9 parents carry the actual button sizes. */
    if (!layout_record(layout, size, 0, 100, &dimensions) ||
        dimensions.type != 9 || dimensions.parent != 4 ||
        dimensions.data1 <= 0 || dimensions.data2 <= 0 ||
        !layout_record(layout, size, 0, 101, &panel) ||
        panel.type != 0 || panel.parent != 100) return 0;
    left = panel.data1 - ((dimensions.data1 + 1) >> 1);
    top = panel.data2 - ((dimensions.data2 + 1) >> 1);
    for (i = 0; i < 34; ++i) {
        CSB_V1_LayoutRecordView zone, parent;
        int zone_id = i == 0 ? 577 : i == 1 ? 579 : i == 2 ? 581 : 580 + i;
        int parent_id = i == 0 ? 576 : i == 1 ? 578 : i == 2 ? 580 : 582;
        int bx, by;
        if (!layout_record(layout, size, 0, (uint16_t)zone_id, &zone) ||
            zone.type != 1 || zone.parent != parent_id ||
            !layout_record(layout, size, 0, (uint16_t)parent_id, &parent) ||
            parent.type != 9 || parent.parent != 101 ||
            parent.data1 <= 0 || parent.data2 <= 0) return 0;
        bx = left + zone.data1;
        by = top + zone.data2;
        if (bx < 0 || by < 0 || bx + parent.data1 > 224 ||
            by + parent.data2 > 136) return 0;
        if (x >= bx && x < bx + parent.data1 &&
            y >= by && y < by + parent.data2) return 165 + i;
    }
    return 0;
}

static int f31_slot_rectangles(
    const uint8_t *layout, size_t size, int be,
    int first, int count, CSB_V1_F31InventorySlotRectangle *out_rectangles)
{
    CSB_V1_LayoutRecordView parent;
    int i;
    if (!out_rectangles ||
        !layout_record(layout, size, be, 105u, &parent) ||
        parent.type != 9u || parent.parent != 4u ||
        parent.data1 != 16 || parent.data2 != 16) return 0;
    for (i = 0; i < count; ++i) {
        CSB_V1_LayoutRecordView slot;
        if (!layout_record(layout, size, be, (uint16_t)(first + i), &slot) ||
            slot.type != 1u || slot.parent != 105u) return 0;
        out_rectangles[i].x = slot.data1;
        out_rectangles[i].y = slot.data2;
        out_rectangles[i].width = parent.data1;
        out_rectangles[i].height = parent.data2;
    }
    return 1;
}

int csb_v1_media720_f0635_f31_inventory_rectangles(
    const uint8_t *layout, size_t size, int be,
    CSB_V1_F31InventorySlotRectangle out_rectangles[30])
{
    return f31_slot_rectangles(layout, size, be, 507, 30, out_rectangles);
}

int csb_v1_media720_f0635_f31_face_rectangles(
    const uint8_t *layout, size_t size, int be,
    CSB_V1_F31InventorySlotRectangle out_rectangles[2])
{
    return f31_slot_rectangles(layout, size, be, 545, 2, out_rectangles);
}

int csb_v1_fmtowns_f0346_candidate_rectangles(
    const uint8_t *layout, size_t size,
    CSB_V1_F31InventorySlotRectangle out_rectangles[3])
{
    CSB_V1_LayoutRecordView dimensions, panel;
    static const int zones[3] = { 570, 571, 573 };
    static const int parents[3] = { 569, 569, 572 };
    int i, left, top;
    /* C101 is anchored at its center using C100's dimensions. Each
     * type-1 button is positioned in its type-9 parent's box. */
    if (!out_rectangles ||
        !layout_record(layout, size, 0, 100, &dimensions) ||
        dimensions.type != 9 || dimensions.parent != 4 ||
        !layout_record(layout, size, 0, 101, &panel) ||
        panel.type != 0 || panel.parent != 100 ||
        dimensions.data1 <= 0 || dimensions.data2 <= 0) return 0;
    left = panel.data1 - ((dimensions.data1 + 1) >> 1);
    top = panel.data2 - ((dimensions.data2 + 1) >> 1);
    for (i = 0; i < 3; ++i) {
        CSB_V1_LayoutRecordView zone, parent;
        int x, y;
        if (!layout_record(layout, size, 0, (uint16_t)zones[i], &zone) ||
            zone.type != 1 || zone.parent != parents[i] ||
            !layout_record(layout, size, 0, (uint16_t)parents[i], &parent) ||
            parent.type != 9 || parent.parent != 101 ||
            parent.data1 <= 0 || parent.data2 <= 0) return 0;
        x = left + zone.data1;
        y = top + zone.data2;
        if (x < 0 || y < 0 || x + parent.data1 > 224 ||
            y + parent.data2 > 136) return 0;
        out_rectangles[i].x = x;
        out_rectangles[i].y = y;
        out_rectangles[i].width = parent.data1;
        out_rectangles[i].height = parent.data2;
    }
    return 1;
}

/* COMMAND.C:413-415, G0449 on Amiga. C696 contains type-1
 * children of C561/C563/C565. C568/C141 is excluded by the source
 * MEDIA505 guard on A31/A35. C003 is the viewport coordinate space. */
int csb_v1_media720_amiga_inventory_button_rectangles(
    const uint8_t *layout, size_t size,
    CSB_V1_F31InventorySlotRectangle out_rectangles[3])
{
    static const int zones[3] = { 562, 564, 566 };
    CSB_V1_F31InventorySlotRectangle rects[3];
    int i;
    if (!out_rectangles) return 0;
    for (i = 0; i < 3; ++i) {
        CSB_V1_LayoutRecordView zone, parent;
        if (!layout_record(layout, size, 1, (uint16_t)zones[i], &zone) ||
            zone.type != 1 || zone.parent != zones[i] - 1 ||
            !layout_record(layout, size, 1, zone.parent, &parent) ||
            parent.type != 9 || parent.parent != 4 ||
            parent.data1 <= 0 || parent.data2 <= 0 ||
            zone.data1 < 0 || zone.data2 < 0 ||
            zone.data1 + parent.data1 > 224 ||
            zone.data2 + parent.data2 > 136) return 0;
        rects[i].x = zone.data1;
        rects[i].y = zone.data2;
        rects[i].width = parent.data1;
        rects[i].height = parent.data2;
    }
    memcpy(out_rectangles, rects, sizeof(rects));
    return 1;
}

int csb_v1_media720_amiga_inventory_button_command(
    const uint8_t *layout, size_t size, int x, int y)
{
    static const int commands[3] = { 140, 145, 11 };
    CSB_V1_F31InventorySlotRectangle rects[3];
    if (!csb_v1_media720_amiga_inventory_button_rectangles(layout, size, rects))
        return 0;
    for (int i = 0; i < 3; ++i) {
        if (x >= rects[i].x && x < rects[i].x + rects[i].width &&
            y >= rects[i].y && y < rects[i].y + rects[i].height)
            return commands[i];
    }
    return 0;
}

/* COORD.C G2002 and CHAMDRAW.C F0292 use C568 for the F31
 * music indicator. Resolve the same C003-relative rectangle as G0449. */
int csb_v1_fmtowns_music_button_rectangle(
    const uint8_t *layout, size_t size, CSB_V1_F31InventorySlotRectangle *out)
{
    CSB_V1_LayoutRecordView zone, parent;
    if (!out || !layout_record(layout, size, 0, 568, &zone) ||
        zone.type != 1 || zone.parent != 567 ||
        !layout_record(layout, size, 0, 567, &parent) ||
        parent.type != 9 || parent.parent != 4 ||
        parent.data1 != 9 || parent.data2 != 9 ||
        zone.data1 < 0 || zone.data2 < 0 ||
        zone.data1 + 9 > 224 || zone.data2 + 9 > 136) return 0;
    out->x = zone.data1;
    out->y = zone.data2;
    out->width = 9;
    out->height = 9;
    return 1;
}

int csb_v1_fmtowns_inventory_button_command(
    const uint8_t *layout, size_t size, int x, int y)
{
    static const int zones[4] = { 562, 564, 566, 568 };
    static const int commands[4] = { 140, 145, 11, 141 };
    int i;
    /* COMMAND.C G0449 resolves these type-1 children of type-9
     * dimensions in C003 viewport space. */
    for (i = 0; i < 4; ++i) {
        CSB_V1_LayoutRecordView zone, parent;
        if (!layout_record(layout, size, 0, (uint16_t)zones[i], &zone) ||
            zone.type != 1 || zone.parent != zones[i] - 1 ||
            !layout_record(layout, size, 0, zone.parent, &parent) ||
            parent.type != 9 || parent.parent != 4 ||
            parent.data1 <= 0 || parent.data2 <= 0) return 0;
        if (x >= zone.data1 && x < zone.data1 + parent.data1 &&
            y >= zone.data2 && y < zone.data2 + parent.data2)
            return commands[i];
    }
    return 0;
}

int csb_v1_media720_f0635_f31_chest_rectangles(
    const uint8_t *layout, size_t size, int be,
    CSB_V1_F31InventorySlotRectangle out_rectangles[8])
{
    CSB_V1_LayoutRecordView size_record, panel, parent;
    int i, left, top;
    /* COORD.C F0635:2225-2234, centered C101 panel plus C106 children. */
    if (!out_rectangles || !layout_record(layout, size, be, 100, &size_record) ||
        size_record.type != 9 || size_record.parent != 4 ||
        size_record.data1 <= 0 || size_record.data2 <= 0 ||
        !layout_record(layout, size, be, 101, &panel) || panel.type != 0 || panel.parent != 100 ||
        !layout_record(layout, size, be, 106, &parent) || parent.type != 9 || parent.parent != 101 ||
        parent.data1 != 16 || parent.data2 != 16) return 0;
    left = panel.data1 - ((size_record.data1 + 1) >> 1);
    top = panel.data2 - ((size_record.data2 + 1) >> 1);
    for (i = 0; i < 8; ++i) {
        CSB_V1_LayoutRecordView slot;
        if (!layout_record(layout, size, be, (uint16_t)(537 + i), &slot) ||
            slot.type != 1 || slot.parent != 106 ||
            slot.data1 < 0 || slot.data2 < 0 ||
            slot.data1 + parent.data1 > size_record.data1 ||
            slot.data2 + parent.data2 > size_record.data2) return 0;
        out_rectangles[i].x = left + slot.data1;
        out_rectangles[i].y = top + slot.data2;
        out_rectangles[i].width = parent.data1;
        out_rectangles[i].height = parent.data2;
    }
    return 1;
}

int csb_v1_inscription_media720_f0635_lines(
    const uint8_t *layout, size_t size, int be,
    int out_x[4], int out_y[4])
{
    uint16_t ranges, r;
    size_t records;
    int found = 0;
    if (!layout || !out_x || !out_y || size < 4 ||
        layout_u16(layout, be) != 0xfc0du)
        return 0;
    ranges = layout_u16(layout + 2, be);
    if (!ranges || 4u + (size_t)ranges * 4u > size) return 0;
    records = 4u + (size_t)ranges * 4u;
    for (r = 0; r < ranges; ++r) {
        uint16_t first = layout_u16(layout + 4u + r * 4u, be);
        uint16_t last = layout_u16(layout + 6u + r * 4u, be);
        uint32_t idx;
        if (last < first) return 0;
        for (idx = first; idx <= last; ++idx, records += 8u) {
            uint16_t type, parent;
            if (records + 8u > size) return 0;
            type = layout_u16(layout + records, be);
            parent = layout_u16(layout + records + 2u, be);
            if (idx >= 1000u && idx <= 1003u) {
                if (type != 7u || parent != 4u) return 0;
                out_x[idx - 1000u] = (int16_t)layout_u16(layout + records + 4u, be);
                out_y[idx - 1000u] = (int16_t)layout_u16(layout + records + 6u, be);
                ++found;
            }
        }
    }
    return found == 4;
}

static int media720_f0635_bitmap_anchor(
    const uint8_t *layout, size_t size, int be, int zone_index,
    int bitmap_width, int bitmap_height, int *out_x, int *out_y)
{
    uint16_t ranges, r;
    size_t records;
    int found = 0;
    int record_type = -1;
    int anchor_x = 0;
    int anchor_y = 0;

    if (!layout || !out_x || !out_y || size < 4u ||
        zone_index < 0 || zone_index > 32767 ||
        bitmap_width <= 0 || bitmap_height <= 0 ||
        layout_u16(layout, be) != 0xfc0du) return 0;
    ranges = layout_u16(layout + 2u, be);
    if (!ranges || 4u + (size_t)ranges * 4u > size) return 0;
    records = 4u + (size_t)ranges * 4u;
    for (r = 0; r < ranges; ++r) {
        const uint16_t first = layout_u16(layout + 4u + (size_t)r * 4u, be);
        const uint16_t last = layout_u16(layout + 6u + (size_t)r * 4u, be);
        uint32_t index;
        size_t record_count;
        if (last < first || last > 32767u) return 0;
        record_count = (size_t)last - first + 1u;
        if (record_count > (size - records) / 8u) return 0;
        for (index = first; index <= last; ++index, records += 8u) {
            uint16_t type, parent;
            type = layout_u16(layout + records, be);
            parent = layout_u16(layout + records + 2u, be);
            if ((int)index == zone_index) {
                if (found || parent != 4u || type > 18u || (type > 8u && type < 10u))
                    return 0;
                record_type = (int)type;
                anchor_x = (int)(int16_t)layout_u16(layout + records + 4u, be);
                anchor_y = (int)(int16_t)layout_u16(layout + records + 6u, be);
                found = 1;
            }
        }
    }
    if (!found) return 0;

    /* COORD.C F0635: types 10..18 first select the same alignment
     * point on the parent rectangle, then align the requested bitmap
     * against that point using type - 10. C4 is the viewport origin
     * in C3, whose dimensions supply the parent rectangle here. */
    if (record_type >= 10) {
        CSB_V1_LayoutRecordView viewport, root;
        int ax = 0, ay = 0;
        if (!layout_record(layout, size, be, 4u, &viewport) ||
            viewport.type != 1u || viewport.parent != 3u ||
            !layout_record(layout, size, be, 3u, &root) ||
            root.type != 9u || root.parent != 0u ||
            root.data1 != 224 || root.data2 != 136) return 0;
        record_type -= 10;
        switch (record_type) {
        case 0: ax = (root.data1 + 1) >> 1; ay = (root.data2 + 1) >> 1; break;
        case 1: break;
        case 2: ax = root.data1 - 1; break;
        case 3: ax = root.data1 - 1; ay = root.data2 - 1; break;
        case 4: ay = root.data2 - 1; break;
        case 5: ax = (root.data1 + 1) >> 1; break;
        case 6: ax = root.data1 - 1; ay = (root.data2 + 1) >> 1; break;
        case 7: ax = (root.data1 + 1) >> 1; ay = root.data2 - 1; break;
        case 8: ay = (root.data2 + 1) >> 1; break;
        }
        anchor_x += ax;
        anchor_y += ay;
    }
    /* Preserve each source edge/center alignment for the bitmap. */
    switch (record_type) {
        case 0:
            *out_x = anchor_x - ((bitmap_width + 1) >> 1);
            *out_y = anchor_y - ((bitmap_height + 1) >> 1);
            break;
        case 1:
            *out_x = anchor_x;
            *out_y = anchor_y;
            break;
        case 2:
            *out_x = anchor_x - (bitmap_width - 1);
            *out_y = anchor_y;
            break;
        case 3:
            *out_x = anchor_x - (bitmap_width - 1);
            *out_y = anchor_y - (bitmap_height - 1);
            break;
        case 4:
            *out_x = anchor_x;
            *out_y = anchor_y - (bitmap_height - 1);
            break;
        case 5:
            *out_x = anchor_x - ((bitmap_width + 1) >> 1);
            *out_y = anchor_y;
            break;
        case 6:
            *out_x = anchor_x - (bitmap_width - 1);
            *out_y = anchor_y - ((bitmap_height + 1) >> 1);
            break;
        case 7:
            *out_x = anchor_x - ((bitmap_width + 1) >> 1);
            *out_y = anchor_y - (bitmap_height - 1);
            break;
        case 8:
            *out_x = anchor_x;
            *out_y = anchor_y - ((bitmap_height + 1) >> 1);
            break;
        default:
            return 0;
    }
    /* COORD.C F0635 clips the positioned bitmap to the C004 viewport.
     * An anchor outside it can still place part of the bitmap inside.
     * Return the uncut origin so the rasterizer preserves source pixels. */
    if (*out_x >= 224 || *out_y >= 136 ||
        (int64_t)*out_x + bitmap_width <= 0 ||
        (int64_t)*out_y + bitmap_height <= 0) return 0;
    return 1;
}

int csb_v1_media720_f0354_portrait_origin(
    const uint8_t *layout, size_t size, int be, int champion_index,
    int *out_x, int *out_y)
{
    CSB_V1_LayoutRecordView base, status, portrait_size, portrait;
    if (!out_x || !out_y || champion_index < 0 || champion_index >= 4 ||
        !layout_record(layout, size, be, 150u, &base) ||
        base.type != 9u || base.parent != 0u ||
        base.data1 != 67 || base.data2 != 29 ||
        !layout_record(layout, size, be, (uint16_t)(151 + champion_index), &status) ||
        status.type != 1u || status.parent != 150u ||
        !layout_record(layout, size, be, (uint16_t)(171 + champion_index), &portrait_size) ||
        portrait_size.type != 9u || portrait_size.parent != 151u + champion_index ||
        portrait_size.data1 != 32 || portrait_size.data2 != 29 ||
        !layout_record(layout, size, be, (uint16_t)(175 + champion_index), &portrait) ||
        portrait.type != 1u || portrait.parent != 171u + champion_index)
        return 0;
    /* C175 is a top-left child of the 32x29 C171 size record.
     * C151 supplies the status box's screen origin. */
    *out_x = status.data1 + portrait.data1;
    *out_y = status.data2 + portrait.data2;
    return *out_x >= 0 && *out_y >= 0 && *out_x + 32 <= 320 && *out_y + 29 <= 200;
}

int csb_v1_media720_f0344_food_water_bar(
    const CSB_V1_F31FoodWaterLayout *layout, int bar, int amount,
    int shadow_offset, CSB_V1_F31FoodWaterBar *out)
{
    int percent, width;
    if (!layout || !out || bar < 0 || bar > 1 || layout->bar_width <= 0 ||
        layout->bar_width > 224 || layout->bar_height <= 0 ||
        (shadow_offset != 1 && shadow_offset != 2)) return 0;
    if (amount < -1024) amount = -1024;
    if (amount > 2048) amount = 2048;
    /* PANEL.C F0344:1541-1557 uses F0637's proportional zone.
     * F31 and Amiga boxes store left and top in slots 0 and 1,
     * so the shadow shifts both coordinates. */
    percent = ((amount + 1024) * 10000) / 3072;
    width = layout->bar_width * percent / 10000;
    if (width <= 0) return 0;
    out->x = layout->bar_x[bar];
    out->y = layout->bar_y[bar];
    out->width = width;
    out->height = layout->bar_height;
    /* COORD.C G2097:1797-1803 is 1 for F31J and 2 for F31E/Amiga. */
    out->shadow_x = out->x + shadow_offset;
    out->shadow_y = out->y + shadow_offset;
    out->color = amount < -512 ? 8 : amount < 0 ? 11 : bar == 0 ? 5 : 14;
    return 1;
}

int csb_v1_media720_f0345_food_water_layout(
    const uint8_t *layout, size_t size, int be,
    const int label_width[3], const int label_height[3],
    CSB_V1_F31FoodWaterLayout *out)
{
    CSB_V1_LayoutRecordView panel_size, panel, bar_size, zone;
    CSB_V1_F31FoodWaterLayout result;
    int i;
    if (!out || !label_width || !label_height ||
        !layout_record(layout, size, be, 100u, &panel_size) ||
        panel_size.type != 9u || panel_size.parent != 4u ||
        panel_size.data1 != 144 || panel_size.data2 != 73 ||
        !layout_record(layout, size, be, 101u, &panel) ||
        panel.type != 0u || panel.parent != 100u ||
        !layout_record(layout, size, be, 102u, &bar_size) ||
        bar_size.type != 9u || bar_size.parent != 101u ||
        bar_size.data1 <= 0 || bar_size.data2 <= 0) return 0;
    memset(&result, 0, sizeof(result));
    result.panel_x = panel.data1 - ((panel_size.data1 + 1) >> 1);
    result.panel_y = panel.data2 - ((panel_size.data2 + 1) >> 1);
    if (result.panel_x < 0 || result.panel_y < 0 ||
        result.panel_x + 144 > 224 || result.panel_y + 73 > 136) return 0;
    for (i = 0; i < 3; ++i) {
        /* F0345 does not request C032 when PoisonEventCount is zero. */
        if (i == 2 && label_width[i] == 0 && label_height[i] == 0) continue;
        if (label_width[i] <= 0 || label_height[i] <= 0 ||
            !layout_record(layout, size, be, (uint16_t)(500 + i), &zone) ||
            zone.type != 8u || zone.parent != 101u) return 0;
        /* Type 8 anchors the left edge and vertical midpoint. */
        result.label_x[i] = result.panel_x + zone.data1;
        result.label_y[i] = result.panel_y + zone.data2 -
                            ((label_height[i] + 1) >> 1);
        if (result.label_x[i] < 0 || result.label_y[i] < 0 ||
            result.label_x[i] + label_width[i] > 224 ||
            result.label_y[i] + label_height[i] > 136) return 0;
    }
    result.bar_width = bar_size.data1;
    result.bar_height = bar_size.data2;
    for (i = 0; i < 2; ++i) {
        if (!layout_record(layout, size, be, (uint16_t)(103 + i), &zone) ||
            zone.type != 8u || zone.parent != 102u) return 0;
        result.bar_x[i] = result.panel_x + zone.data1;
        result.bar_y[i] = result.panel_y + zone.data2 -
                          ((result.bar_height + 1) >> 1);
        if (result.bar_x[i] < 0 || result.bar_y[i] < 0 ||
            result.bar_x[i] + result.bar_width > 224 ||
            result.bar_y[i] + result.bar_height > 136) return 0;
    }
    *out = result;
    return 1;
}

int csb_v1_media720_f0287_bar(const uint8_t *layout, size_t size, int be,
    int champion, int bar, int current, int maximum,
    int *x, int *y, int *width, int *height, int *colored_height)
{
    CSB_V1_LayoutRecordView base, status, area_size, area, bar_size, zone;
    int bx, by, filled;
    if (!x || !y || !width || !height || !colored_height ||
        champion < 0 || champion >= 4 || bar < 0 || bar >= 3 ||
        !layout_record(layout, size, be, 150u, &base) ||
        base.type != 9u || base.parent != 0u ||
        base.data1 != 67 || base.data2 != 29 ||
        !layout_record(layout, size, be, (uint16_t)(151 + champion), &status) ||
        status.type != 1u || status.parent != 150u ||
        !layout_record(layout, size, be, (uint16_t)(183 + champion), &area_size) ||
        area_size.type != 9u || area_size.parent != 151u + champion ||
        area_size.data1 != 24 || area_size.data2 != 29 ||
        !layout_record(layout, size, be, (uint16_t)(187 + champion), &area) ||
        area.type != 1u || area.parent != 183u + champion ||
        !layout_record(layout, size, be, (uint16_t)(191 + champion), &bar_size) ||
        bar_size.type != 9u || bar_size.parent != 187u + champion ||
        bar_size.data1 != 4 || bar_size.data2 != 25 ||
        !layout_record(layout, size, be, (uint16_t)(195 + champion + 4 * bar), &zone) ||
        zone.type != 7u || zone.parent != 191u + champion) return 0;
    /* F0635 type 7 anchors the bitmap bottom center to the parent. */
    bx = status.data1 + area.data1 + zone.data1 - ((bar_size.data1 + 1) >> 1);
    by = status.data2 + area.data2 + zone.data2 - (bar_size.data2 - 1);
    if (bx < 0 || by < 0 || bx + bar_size.data1 > 320 ||
        by + bar_size.data2 > 200) return 0;
    filled = 0;
    if (current != 0) {
        if (current >= maximum) filled = bar_size.data2;
        else {
            /* F0287 uses integer division and a minimum of one pixel. */
            filled = maximum > 0 ? (int)((long long)bar_size.data2 * current / maximum) : 1;
            if (filled < 1) filled = 1;
        }
    }
    *x = bx; *y = by; *width = bar_size.data1;
    *height = bar_size.data2; *colored_height = filled;
    return 1;
}

/* CHAMDRAW.C F0623:688-699, COORD.C F0635 and TEXT.C F0650.
 * C167/C179 center the bitmap and text in C155/C171. C015 is 45x7
 * and is clipped to the 43x7 status name zone, preserving its source offset. */
int csb_v1_media720_f0623_damage_geometry(
    const uint8_t *layout, size_t size, int be, int champion_index,
    int inventory_champion, size_t text_length, CSB_V1_Media720DamageGeometry *out)
{
    CSB_V1_LayoutRecordView base, status, dimensions, origin, zone;
    int big, image_width, image_height, left, text_width, center_x, center_y;
    if (!out || champion_index < 0 || champion_index >= 4 ||
        inventory_champion < -1 || inventory_champion >= 4 ||
        text_length < 1u || text_length > 4u) return 0;
    big = champion_index == inventory_champion;
    image_width = big ? 32 : 45;
    image_height = big ? 29 : 7;
    if (!layout_record(layout, size, be, 150u, &base) ||
        base.type != 9u || base.parent != 0u || base.data1 != 67 || base.data2 != 29 ||
        !layout_record(layout, size, be, (uint16_t)(151 + champion_index), &status) ||
        status.type != 1u || status.parent != 150u ||
        status.data1 < 0 || status.data1 + base.data1 > 320 ||
        status.data2 < 0 || status.data2 + base.data2 > 200 ||
        !layout_record(layout, size, be, (uint16_t)((big ? 171 : 155) + champion_index), &dimensions) ||
        dimensions.type != 9u || dimensions.parent != 151u + (unsigned)champion_index ||
        dimensions.data1 != (big ? 32 : 43) || dimensions.data2 != image_height ||
        !layout_record(layout, size, be, (uint16_t)((big ? 175 : 159) + champion_index), &origin) ||
        origin.type != 1u || origin.parent != (big ? 171u : 155u) + (unsigned)champion_index ||
        origin.data1 != (big ? 7 : 0) || origin.data2 != 0 ||
        !layout_record(layout, size, be, (uint16_t)((big ? 179 : 167) + champion_index), &zone) ||
        zone.type != 10u || zone.parent != (big ? 175u : 159u) + (unsigned)champion_index ||
        zone.data1 != 0 || zone.data2 != 0) return 0;
    center_x = status.data1 + origin.data1 + ((dimensions.data1 + 1) >> 1);
    center_y = status.data2 + origin.data2 + ((dimensions.data2 + 1) >> 1);
    left = center_x - ((image_width + 1) >> 1);
    out->x = status.data1 + origin.data1;
    out->source_x = out->x - left;
    out->y = center_y - ((image_height + 1) >> 1);
    out->width = dimensions.data1;
    out->height = image_height;
    text_width = (int)text_length * 6 - 1;
    out->text_x = center_x - ((text_width + 1) >> 1);
    /* F0650 passes the inclusive bottom to F0644, which writes six rows. */
    out->text_y = center_y - ((5 + 1) >> 1) + (5 - 1) - 4;
    return out->source_x >= 0 && out->source_x + out->width <= image_width &&
           out->y >= 0 && out->y + out->height <= 200 &&
           out->text_x >= out->x && out->text_x + text_width <= out->x + out->width &&
           out->text_y >= out->y && out->text_y + 6 <= out->y + out->height;
}

/* ACTIDRAW.C F0386, COORD.C F0635/F0638. C011 is right
 * anchored in C010; C089+n is the 20x35 cell and C093+n centers
 * the 16x16 icon in that cell. */
int csb_v1_media720_f0386_action_icon_geometry(
    const uint8_t *layout, size_t size, int be, int champion_index,
    CSB_V1_Media720ActionIconGeometry *out)
{
    CSB_V1_LayoutRecordView surface, area, dimensions, cell, icon;
    int area_x;
    if (!out || champion_index < 0 || champion_index >= 4 ||
        !layout_record(layout, size, be, 10u, &surface) ||
        surface.type != 9u || surface.parent != 2u ||
        surface.data1 != 87 || surface.data2 != 45 ||
        !layout_record(layout, size, be, 11u, &area) ||
        area.type != 2u || area.parent != 10u || area.data1 != 319 || area.data2 != 77 ||
        !layout_record(layout, size, be, 88u, &dimensions) ||
        dimensions.type != 9u || dimensions.parent != 11u ||
        dimensions.data1 != 20 || dimensions.data2 != 35 ||
        !layout_record(layout, size, be, (uint16_t)(89 + champion_index), &cell) ||
        cell.type != 1u || cell.parent != 88u ||
        cell.data1 != 22 * champion_index || cell.data2 != 9 ||
        !layout_record(layout, size, be, (uint16_t)(93 + champion_index), &icon) ||
        icon.type != 10u || icon.parent != 89u + (unsigned)champion_index ||
        icon.data1 != 0 || icon.data2 != 0) return 0;
    area_x = area.data1 - surface.data1 + 1;
    out->x = area_x + cell.data1;
    out->y = area.data2 + cell.data2;
    out->width = dimensions.data1;
    out->height = dimensions.data2;
    out->icon_x = out->x + ((out->width + 1) >> 1) - 8;
    out->icon_y = out->y + ((out->height + 1) >> 1) - 8;
    return out->x >= 0 && out->x + out->width <= 320 &&
           out->y >= 0 && out->y + out->height <= 200;
}

int csb_v1_media720_f0292_status_name_origin(
    const uint8_t *layout, size_t size, int be, int champion_index,
    int *out_x, int *out_y)
{
    CSB_V1_LayoutRecordView base, status, clear_size, clear, text;
    if (!out_x || !out_y || champion_index < 0 || champion_index >= 4 ||
        !layout_record(layout, size, be, 150u, &base) ||
        base.type != 9u || base.parent != 0u ||
        base.data1 != 67 || base.data2 != 29 ||
        !layout_record(layout, size, be, (uint16_t)(151 + champion_index),
                       &status) ||
        status.type != 1u || status.parent != 150u ||
        !layout_record(layout, size, be, (uint16_t)(155 + champion_index),
                       &clear_size) ||
        clear_size.type != 9u || clear_size.parent != 151u + champion_index ||
        clear_size.data1 != 43 || clear_size.data2 != 7 ||
        !layout_record(layout, size, be, (uint16_t)(159 + champion_index),
                       &clear) ||
        clear.type != 1u || clear.parent != 155u + champion_index ||
        !layout_record(layout, size, be, (uint16_t)(163 + champion_index),
                       &text) ||
        text.type != 18u || text.parent != 159u + champion_index ||
        text.data1 != 1 || text.data2 != 0) return 0;
    /* F0635 type 18 anchors at the left edge and vertical midpoint of
     * C159. F0650 measures an ASCII glyph row as five pixels high, then
     * F0644 writes six rows from the resulting bottom coordinate. */
    *out_x = status.data1 + clear.data1 + text.data1;
    *out_y = status.data2 + clear.data2 +
             ((clear_size.data2 + 1) >> 1) - 3;
    return *out_x >= 0 && *out_x + 6 <= 320 &&
           *out_y >= 0 && *out_y + 6 <= 200;
}

/* PANEL.C F0341:984-1004 counts lines before centering. */
/* PANEL.C F0340 maps uppercase and the F0168 special glyphs. */
int csb_v1_f31e_scroll_glyph_pc34(unsigned char glyph)
{
    if (glyph < 0x20u || glyph > 0x7fu) return -1;
    if (glyph >= 'A' && glyph <= 'Z') return glyph - 64;
    if (glyph >= 0x7bu) return glyph - 96;
    return glyph;
}

int csb_v1_f0341_scroll_center_lines(const char *text)
{
    size_t length;
    int count = 1;
    if (!text || !(length = strlen(text)) || length > 511u) return 0;
    /* F0341 clears its first separator before examining the last two bytes. */
    const char *first = strchr(text, '\n');
    if (first) {
        const char *tail = first + 1;
        size_t remaining = strlen(tail);
        for (size_t i = 0; i < remaining; ++i)
            if (tail[i] == '\n') ++count;
        if (!remaining || tail[remaining - 1u] != '\n') ++count;
        else if (remaining >= 2u && tail[remaining - 2u] == '\n') --count;
    }
    return count;
}

/* PANEL.C F0341:1010-1029 computes the F31E baseline from
 * C560's one-pixel-margin anchor. TEXT2.C F0644:128-130 puts
 * the six-row cell at baseline + 1 - (6 - 1). */
int csb_v1_f31e_scroll_line_top_pc34(int anchor_y, int line_count, int line_index)
{
    if (line_count < 1 || line_count > 200 ||
        line_index < 0 || line_index >= line_count) return -1;
    return anchor_y - ((7 * line_count - 2) >> 1) + 2 + 7 * line_index;
}

int csb_v1_media720_f0292_identity_origin(
    const uint8_t *layout, size_t size, int be, size_t text_length,
    int *out_x, int *out_y)
{
    int x, y;
    /* TEXT.C F0645 measures 6*n-1 by 5 for the Latin font. F0648
     * resolves C553 and passes its bottom to the text printer. */
    if (!out_x || !out_y || !text_length || text_length > 28u ||
        !media720_f0635_bitmap_anchor(layout, size, be, 553,
            (int)text_length * 6 - 1, 5, &x, &y)) return 0;
    *out_x = x;
    *out_y = y;
    return 1;
}

int csb_v1_media720_f0292_japanese_identity_origin(
    const uint8_t *layout, size_t size, int be,
    const uint8_t *text, size_t text_size, int *out_x, int *out_y)
{
    size_t i = 0u;
    int width = 0, x, y;
    if (!text || !text_size || text_size > 30u || !out_x || !out_y ||
        !csb_v1_f31j_f0818_is_japanese(text, text_size)) return 0;
    while (i < text_size && text[i]) {
        uint8_t lead = text[i++];
        if (lead == 0x1bu || lead == 0x7cu) continue;
        if (f31j_sjis_lead(lead)) {
            if (i >= text_size || !f31j_sjis_trail(text[i])) return 0;
            ++i;
            width += 16;
        } else width += 8;
    }
    /* F0645 adds no interglyph spacing on F31J. F0644 writes
     * sixteen rows ending at the resolved bottom of the zone. */
    if (i >= text_size || !width ||
        !media720_f0635_bitmap_anchor(layout, size, be, 553, width, 16, &x, &y))
        return 0;
    *out_x = x;
    *out_y = y;
    return 1;
}

int csb_v1_media720_f0290_value_origin(
    const uint8_t *layout, size_t size, int be, int value_index,
    int *out_x, int *out_y)
{
    int x, y;
    if (!out_x || !out_y || value_index < 0 || value_index > 2 ||
        !media720_f0635_bitmap_anchor(layout, size, be, 550 + value_index,
                                     41, 5, &x, &y)) return 0;
    /* TEXT.C F0645 measures 7*6-1 pixels by 5 for F0289's
     * "nnn/nnn". F0644 writes six rows at bottom+1-(6-1),
     * which is the same top as the five-row F0635 measurement. */
    *out_x = x;
    *out_y = y;
    return 1;
}

int csb_v1_media720_f0351_text_origins(
    const uint8_t *layout, size_t size, int be,
    int *skill_x, int *skill_y, int *stat_x, int *stat_y)
{
    CSB_V1_LayoutRecordView root, viewport, panel_size, panel, skill, stat;
    int x, y;
    if (!skill_x || !skill_y || !stat_x || !stat_y ||
        !layout_record(layout, size, be, 3u, &root) ||
        root.type != 9u || root.parent != 0u ||
        !layout_record(layout, size, be, 4u, &viewport) ||
        viewport.type != 1u || viewport.parent != 3u ||
        !layout_record(layout, size, be, 100u, &panel_size) ||
        panel_size.type != 9u || panel_size.parent != 4u ||
        panel_size.data1 != 144 || panel_size.data2 != 73 ||
        !layout_record(layout, size, be, 101u, &panel) ||
        panel.type != 0u || panel.parent != 100u ||
        !layout_record(layout, size, be, 557u, &skill) ||
        skill.type != 4u || skill.parent != 101u ||
        !layout_record(layout, size, be, 559u, &stat) ||
        stat.type != 4u || stat.parent != 101u) return 0;
    /* COORD.C F0635/F0636: C101 is centered in C100 and C557/C559
     * anchor their top-left to C101's bottom-left with a one-pixel
     * coordinate request. F0052 receives the resulting Y directly. */
    x = viewport.data1 + panel.data1 - ((panel_size.data1 + 1) >> 1);
    y = viewport.data2 + panel.data2 - ((panel_size.data2 + 1) >> 1);
    if (x < 0 || y < 0 || x + panel_size.data1 > root.data1 ||
        y + panel_size.data2 > root.data2 ||
        skill.data1 < 0 || skill.data2 < 0 ||
        stat.data1 < 0 || stat.data2 < 0 ||
        skill.data1 >= panel_size.data1 || stat.data1 >= panel_size.data1 ||
        skill.data2 >= panel_size.data2 || stat.data2 >= panel_size.data2) return 0;
    *skill_x = x + skill.data1; *skill_y = y + skill.data2;
    *stat_x = x + stat.data1; *stat_y = y + stat.data2;
    return 1;
}

/* PANEL.C F0342 resets the F0335 cursor after printing the name.
 * F0335's form feed supplies C556's X; F0342 then sets Y to 87 in
 * F31E. This is the F0052 baseline, independent of C556's bottom. */
int csb_v1_fmtowns_f0342_english_text_origin(
    const uint8_t *layout, size_t size, int *out_x, int *out_y)
{
    CSB_V1_LayoutRecordView dimensions, panel, zone;
    int x;
    if (!out_x || !out_y ||
        !layout_record(layout, size, 0, 100u, &dimensions) ||
        dimensions.type != 9u || dimensions.parent != 4u ||
        dimensions.data1 != 144 || dimensions.data2 != 73 ||
        !layout_record(layout, size, 0, 101u, &panel) ||
        panel.type != 0u || panel.parent != 100u ||
        !layout_record(layout, size, 0, 556u, &zone) ||
        zone.type != 4u || zone.parent != 101u) return 0;
    x = panel.data1 - ((dimensions.data1 + 1) >> 1) + zone.data1;
    if (x < 0 || x >= 224) return 0;
    *out_x = x;
    *out_y = 87;
    return 1;
}

int csb_v1_media720_f0379_rest_text_origin(
    const uint8_t *layout, size_t size, int be, size_t length, int *x, int *y)
{
    /* COMMAND.C F0379 and TEXT.C F0649/F0645 use the centered C006
     * zone and the Latin 6*n-1 by 5 measurement. F0644 writes six rows. */
    CSB_V1_LayoutRecordView zone;
    if (!x || !y || !length || length > 37u ||
        !layout_record(layout, size, be, 6u, &zone) ||
        zone.type != 10u || zone.parent != 4u) return 0;
    return media720_f0635_bitmap_anchor(layout, size, be, 6,
                                        (int)length * 6 - 1, 5, x, y);
}

int csb_v1_media720_f0379_rest_japanese_origin(
    const uint8_t *layout, size_t size, int be, int *x, int *y)
{
    CSB_V1_LayoutRecordView zone;
    /* COMMAND.C F0379:2018 has three 16px Shift-JIS glyphs and
     * one 8px ANK glyph. F0645 measures 56x16 with no spacing. */
    if (!x || !y || !layout_record(layout, size, be, 6u, &zone) ||
        zone.type != 10u || zone.parent != 4u) return 0;
    return media720_f0635_bitmap_anchor(layout, size, be, 6, 56, 16, x, y);
}

int csb_v1_media720_f0648_text_origin(
    const uint8_t *layout, size_t size, int be, int zone,
    size_t text_length, int *out_x, int *out_y)
{
    int x, y;
    /* F0801/F0649 use the same F0645/F0644 metrics for the one-character
     * corner symbols. C615..C618 are top-left points in C101. */
    if (zone >= 615 && zone <= 618) {
        CSB_V1_LayoutRecordView dimensions, panel, point;
        if (!out_x || !out_y || text_length != 1u ||
            !layout_record(layout, size, be, 100u, &dimensions) ||
            dimensions.type != 9u || dimensions.parent != 4u ||
            dimensions.data1 != 144 || dimensions.data2 != 73 ||
            !layout_record(layout, size, be, 101u, &panel) ||
            panel.type != 0u || panel.parent != 100u ||
            !layout_record(layout, size, be, (uint16_t)zone, &point) ||
            point.type != 1u || point.parent != 101u) return 0;
        x = panel.data1 - ((dimensions.data1 + 1) >> 1) + point.data1;
        y = panel.data2 - ((dimensions.data2 + 1) >> 1) + point.data2 + 1;
        if (x < 0 || y < 0 || x + 6 > 224 || y + 6 > 136) return 0;
        *out_x = x; *out_y = y;
        return 1;
    }
    if (!out_x || !out_y || zone < 547 || zone > 555 ||
        !text_length || text_length > 28u ||
        !media720_f0635_bitmap_anchor(layout, size, be, zone,
            (int)text_length * 6 - 1, 5, &x, &y)) return 0;
    *out_x = x;
    *out_y = y;
    return 1;
}

int csb_v1_media720_f0355_label_origin(
    const uint8_t *layout, size_t size, int be, int label_index,
    int *out_x, int *out_y)
{
    static const int lengths[3] = { 6, 7, 4 }; /* HEALTH, STAMINA, MANA */
    int x, y;
    if (!out_x || !out_y || label_index < 0 || label_index > 2 ||
        !media720_f0635_bitmap_anchor(layout, size, be, 547 + label_index,
                                     lengths[label_index] * 6 - 1, 5,
                                     &x, &y)) return 0;
    *out_x = x;
    *out_y = y;
    return 1;
}

int csb_v1_inscription_media720_f0635_wall_ornament_anchor(
    const uint8_t *layout, size_t size, int be,
    int coordinate_set, int view_wall_index,
    int bitmap_width, int bitmap_height,
    int *out_x, int *out_y)
{
    if (coordinate_set < 0 || coordinate_set > 8 ||
        view_wall_index < 0 || view_wall_index >= 15) return 0;
    return media720_f0635_bitmap_anchor(
        layout, size, be, 1004 + coordinate_set * 15 + view_wall_index,
        bitmap_width, bitmap_height, out_x, out_y);
}

void csb_v1_fmtowns_fountain_receipt_capture(
    CSB_V1_FmtownsFountainReceipt *out, const void *owner,
    const CSB_V1_RuntimeProfile *runtime, int coordinate_set, int view_wall_index,
    int source_width, int source_height, int max_height, int x, int y)
{
    int map_x, map_y, lines = 0, ordinal;
    if (!out || view_wall_index != DM1_V1_VIEW_WALL_D1C_FRONT_PC34) return;
    memset(out, 0, sizeof(*out));
    if (!owner || !runtime || !runtime->dungeon_handle ||
        source_width <= 0 || source_height <= 0 ||
        csb_v1_dungeon_f0150_get_relative_location_pc34(
            runtime->party_dir, 1, 0, runtime->party_x, runtime->party_y,
            &map_x, &map_y) != 0) return;
    /* F0601 G0193 identifies global ornament 35. F0172 returns its
     * index plus one after applying sensor overrides. */
    ordinal = csb_v1_wall_aspect_inscription_ordinal_callback(
        (void *)runtime, map_x, map_y, view_wall_index, &lines);
    if (ordinal <= 0) return;
    out->owner = owner;
    out->dungeon = runtime->dungeon_handle;
    out->level = runtime->current_level;
    out->party_x = runtime->party_x;
    out->party_y = runtime->party_y;
    out->party_dir = runtime->party_dir;
    out->x = x;
    out->y = y;
    /* D1C is unscaled; F0635 may clip the source height. */
    out->width = source_width;
    out->height = max_height > 0 && max_height < source_height
        ? max_height : source_height;
    out->ornament_ordinal = ordinal;
    out->valid = ordinal == 36 &&
        coordinate_set == dm1_v1_wall_ornament_coord_set_index_pc34(35);
}

int csb_v1_media720_wall_ornament_hit(
    const CSB_V1_FmtownsFountainReceipt *r, const void *owner,
    const CSB_V1_RuntimeProfile *runtime, int x, int y)
{
    if (!r || !owner || !runtime || r->ornament_ordinal <= 0 ||
        r->owner != owner || r->dungeon != runtime->dungeon_handle ||
        r->level != runtime->current_level || r->party_x != runtime->party_x ||
        r->party_y != runtime->party_y || r->party_dir != runtime->party_dir)
        return 0;
    return x >= 0 && x < 224 && y >= 0 && y < 136 &&
        x >= r->x && x < r->x + r->width &&
        y >= r->y && y < r->y + r->height ? r->ornament_ordinal : -1;
}

int csb_v1_fmtowns_fountain_receipt_contains(
    const CSB_V1_FmtownsFountainReceipt *r, const void *owner,
    const CSB_V1_RuntimeProfile *runtime, int x, int y)
{
    return r && owner && runtime && r->valid && r->owner == owner &&
        r->dungeon == runtime->dungeon_handle &&
        r->level == runtime->current_level && r->party_x == runtime->party_x &&
        r->party_y == runtime->party_y && r->party_dir == runtime->party_dir &&
        x >= 0 && x < 224 && y >= 0 && y < 136 &&
        x >= r->x && x < r->x + r->width &&
        y >= r->y && y < r->y + r->height;
}

static int media720_front_pile_contains(
    const uint8_t *layout, size_t size, int big_endian, int cell, int x, int y)
{
    CSB_V1_LayoutRecordView zone, dimensions, viewport;
    int i, hit = 0;
    static const unsigned types[4] = {3, 4, 4, 3};
    if (cell < -1 || cell > 3 ||
        !layout_record(layout, size, big_endian, 4, &viewport) || viewport.type != 1)
        return -1;
    /* F0377/F0638 uses M642=740 plus the view cell. C740/741
     * are bottom-right/left, C742/743 bottom-left/right. Each takes
     * its dimensions from its own type-9 parent. */
    for (i = 0; i < (cell >= 2 ? 4 : 2); ++i) {
        int left, top, width, height;
        if (!layout_record(layout, size, big_endian, (uint16_t)(740 + i), &zone) ||
            zone.type != types[i] ||
            !layout_record(layout, size, big_endian, zone.parent, &dimensions) ||
            dimensions.type != 9 || dimensions.parent != 4 ||
            dimensions.data1 <= 0 || dimensions.data2 <= 0) return -1;
        width = dimensions.data1;
        height = dimensions.data2;
        left = zone.data1 - (types[i] == 3 ? width - 1 : 0);
        top = zone.data2 - (height - 1);
        if ((cell < 0 || cell == i) && x >= 0 && x < 224 && y >= 0 && y < 136 &&
            x >= left && x < left + width && y >= top && y < top + height)
            hit = 1;
    }
    return hit;
}

int csb_v1_media720_f0638_pile_cell_contains(
    const uint8_t *layout, size_t size, int big_endian, int cell, int x, int y)
{
    if (cell < 0 || cell > 3) return -1;
    return media720_front_pile_contains(layout, size, big_endian, cell, x, y);
}

int csb_v1_media720_f0638_front_pile_cell_contains(
    const uint8_t *layout, size_t size, int big_endian, int cell, int x, int y)
{
    if (cell < 0 || cell > 1) return -1;
    return csb_v1_media720_f0638_pile_cell_contains(
        layout, size, big_endian, cell, x, y);
}

int csb_v1_media720_f0638_front_pile_contains(
    const uint8_t *layout, size_t size, int big_endian, int x, int y)
{
    return media720_front_pile_contains(layout, size, big_endian, -1, x, y);
}

int csb_v1_media720_f0638_f31_front_pile_contains(
    const uint8_t *layout, size_t size, int x, int y)
{
    return csb_v1_media720_f0638_front_pile_contains(layout, size, 0, x, y);
}

int csb_v1_fmtowns_media720_wall_ornament_geometry(
    const uint8_t *layout, size_t layout_size,
    int coordinate_set, int view_wall_index,
    int source_width, int source_height, int max_height,
    int *out_source_x, int *out_source_y, int *out_scale_x32,
    int *out_scale_y32, int *out_x, int *out_y)
{
    int scale_x, scale_y, width, height;

    if (!layout || layout_size < 4u ||
        !out_source_x || !out_source_y || !out_scale_x32 || !out_scale_y32 ||
        !out_x || !out_y || coordinate_set < 0 || coordinate_set > 8 ||
        view_wall_index < 0 || view_wall_index >= 15 ||
        source_width <= 0 || source_width > 32768 ||
        source_height <= 0 || source_height > 32768) return 0;
    /* DUNVIEW.C F0107 MEDIA747/F31: outer D3 side views use C30/C14,
     * remaining D3 uses C14/C14, D2 uses C21/C21, and D1 uses
     * F1005 native without scaling. F0675 rounds
     * each scaled dimension independently before F0635 anchors C696. */
    scale_x = view_wall_index <= 1 ? 30 :
        (view_wall_index <= 6 ? 14 : (view_wall_index <= 11 ? 21 : 32));
    scale_y = view_wall_index <= 6 ? 14 : (view_wall_index <= 11 ? 21 : 32);
    width = (source_width * scale_x + (scale_x >> 1)) >> 5;
    height = (source_height * scale_y + (scale_y >> 1)) >> 5;
    if (width <= 0 || height <= 0) return 0;
    if (max_height > 0 && max_height < height) height = max_height;
    if (!csb_v1_inscription_media720_f0635_wall_ornament_anchor(
            layout, layout_size, 0, coordinate_set, view_wall_index,
            width, height, out_x, out_y)) return 0;
    *out_source_x = 0;
    *out_source_y = 0;
    *out_scale_x32 = scale_x;
    *out_scale_y32 = scale_y;
    return 1;
}

static void csb_v1_front_square(const CSB_V1_RuntimeProfile *runtime, int *x, int *y);

int csb_v1_front_wall_portrait_index(const CSB_V1_RuntimeProfile *runtime)
{
    const CSB_V1_DungeonData *dungeon;
    uint16_t thing;
    int x, y, raw, selected = -1, guard = 0;
    if (!runtime || !(dungeon = runtime->dungeon_handle) ||
        runtime->current_level < 0 || runtime->current_level >= dungeon->level_count)
        return -1;
    csb_v1_front_square(runtime, &x, &y);
    raw = csb_v1_dungeon_get_raw_square(dungeon, runtime->current_level, x, y);
    if (raw < 0 || ((raw >> 5) != 0 && !((raw >> 5) == 6 && !(raw & 4))))
        return -1;
    thing = (uint16_t)csb_v1_dungeon_get_first_thing(
        dungeon, runtime->current_level, x, y);
    while (thing != THING_ENDOFLIST && thing != THING_NONE && guard++ < 4096) {
        int type = THING_GET_TYPE(thing), size = 0;
        const uint8_t *record;
        if (type > THING_TYPE_SENSOR) break;
        record = csb_v1_dungeon_get_thing_record(dungeon, thing, NULL, NULL, &size);
        if (!record || size < 2) return -1;
        if (type == THING_TYPE_SENSOR && size >= 4) {
            unsigned data = (unsigned)record[2] | ((unsigned)record[3] << 8);
            const int atari = runtime->variant_id == CSB_V1_VARIANT_ST20_EN ||
                              runtime->variant_id == CSB_V1_VARIANT_ST21_EN;
            /* F0172 MEDIA020 ignores the back face (relative cell 0).
             * MEDIA720 F31 has no such guard. Later sensors replace earlier ones. */
            if ((data & 0x7fu) == 127u &&
                (!atari || ((((thing >> 14) - runtime->party_dir) & 3) != 0)))
                selected = (int)(data >> 7);
        }
        thing = csb_v1_dungeon_f0159_get_next_thing_pc34(dungeon, thing);
    }
    return guard >= 4096 ? -1 : selected;
}

int csb_v1_fmtowns_front_wall_portrait_index(const CSB_V1_RuntimeProfile *runtime)
{
    return csb_v1_front_wall_portrait_index(runtime);
}

static int f0107_wall_portrait_blit(
    int big_endian,
    const uint8_t *layout, size_t layout_size, int portrait_index,
    const uint8_t *atlas, int atlas_width, int atlas_height, int atlas_stride,
    uint8_t *viewport, int viewport_width, int viewport_height, int viewport_stride)
{
    int dx, dy, sx, sy, x, y, written = 0;
    if (!atlas || !viewport || portrait_index < 0 || portrait_index >= 24 ||
        atlas_width < 256 || atlas_height < 87 || atlas_stride < atlas_width ||
        viewport_width <= 0 || viewport_width > 224 || viewport_height <= 0 ||
        viewport_height > 136 || viewport_stride < viewport_width) return 0;
    if (!(big_endian
        ? csb_v1_media720_f0635_amiga_object_origin(layout, layout_size,
              737, 32, 29, 0, 0, &dx, &dy)
        : csb_v1_media720_f0635_object_origin(layout, layout_size,
              737, 32, 29, 0, 0, &dx, &dy))) return 0;
    sx = (portrait_index & 7) * 32;
    sy = (portrait_index >> 3) * 29;
    for (y = 0; y < 29; ++y) {
        for (x = 0; x < 32; ++x) {
            uint8_t pixel;
            if (dx + x < 0 || dx + x >= viewport_width ||
                dy + y < 0 || dy + y >= viewport_height) continue;
            pixel = atlas[(sy + y) * atlas_stride + sx + x];
            if (pixel == 1u) continue;
            viewport[(dy + y) * viewport_stride + dx + x] = pixel;
            ++written;
        }
    }
    return written;
}

int csb_v1_fmtowns_f0107_wall_portrait_blit(
    const uint8_t *layout, size_t layout_size, int portrait_index,
    const uint8_t *atlas, int atlas_width, int atlas_height, int atlas_stride,
    uint8_t *viewport, int viewport_width, int viewport_height, int viewport_stride)
{
    return f0107_wall_portrait_blit(0, layout, layout_size, portrait_index,
        atlas, atlas_width, atlas_height, atlas_stride,
        viewport, viewport_width, viewport_height, viewport_stride);
}

int csb_v1_amiga_f0107_wall_portrait_blit(
    const uint8_t *layout, size_t layout_size, int portrait_index,
    const uint8_t *atlas, int atlas_width, int atlas_height, int atlas_stride,
    uint8_t *viewport, int viewport_width, int viewport_height, int viewport_stride)
{
    return f0107_wall_portrait_blit(1, layout, layout_size, portrait_index,
        atlas, atlas_width, atlas_height, atlas_stride,
        viewport, viewport_width, viewport_height, viewport_stride);
}

int csb_v1_fmtowns_f0107_inscription_wall_patch(
    int variant_id, const uint8_t *layout, size_t layout_size,
    const uint8_t *wall, int wall_width, int wall_height, int wall_stride,
    uint8_t *viewport, int viewport_width, int viewport_height, int viewport_stride)
{
    int dx, dy, x, y, written = 0;
    /* DUNVIEW.C F0107 restores M712/C735 only in MEDIA562/718
     * (F31E), before the M648 text. F31J draws F0644 directly. */
    if (variant_id != CSB_V1_VARIANT_FMTOWNS_EN) return 0;
    if (!wall || !viewport || wall_width < 94 || wall_height < 54 ||
        wall_stride < wall_width || viewport_width <= 0 || viewport_width > 224 ||
        viewport_height <= 0 || viewport_height > 136 ||
        viewport_stride < viewport_width) return 0;
    /* COORD.C G2002 M712 (-53) is {2,0,90,28,4,26}. F0753 binds
     * G2107[C04_WALL_D1C]. F0104 draws into C735 with C10 transparent. */
    if (!csb_v1_media720_f0635_object_origin(layout, layout_size,
            735, 4, 26, 0, 0, &dx, &dy)) return 0;
    for (y = 0; y < 26; ++y) {
        for (x = 0; x < 4; ++x) {
            uint8_t pixel;
            if (dx + x < 0 || dx + x >= viewport_width ||
                dy + y < 0 || dy + y >= viewport_height) continue;
            pixel = wall[(28 + y) * wall_stride + 90 + x];
            if (pixel == 10u) continue;
            viewport[(dy + y) * viewport_stride + dx + x] = pixel;
            ++written;
        }
    }
    return written;
}

int csb_v1_media720_f0635_object_origin(
    const uint8_t *layout, size_t size, int zone_index,
    int bitmap_width, int bitmap_height, int shift_x, int shift_y,
    int *out_x, int *out_y)
{
    if (!media720_f0635_bitmap_anchor(
            layout, size, 0, zone_index, bitmap_width, bitmap_height,
            out_x, out_y)) return 0;
    /* F0791 seeds F0635's zone X/Y with G2154/G2155 when bit 0x8000 is
     * present. F0635 then applies the selected type/edge alignment. */
    *out_x += shift_x;
    *out_y += shift_y;
    return 1;
}

int csb_v1_media720_f0664_wall_knock_kind(
    const uint8_t *layout, size_t size, int big_endian, int square,
    int wall_ordinal, int x, int y)
{
    CSB_V1_LayoutRecordView parent, left, right;
    /* ReDMCSB CLIKVIEW.C F0377 checks C745/C746 after the C05
     * ornament lane. F0635 clips the two child zones to C004. */
    if (square < 0 || wall_ordinal != 0 ||
        !layout_record(layout, size, big_endian, 744, &parent) ||
        parent.type != 9 || parent.parent != 4 ||
        parent.data1 <= 0 || parent.data2 <= 0 ||
        !layout_record(layout, size, big_endian, 745, &left) ||
        !layout_record(layout, size, big_endian, 746, &right) ||
        left.type != 2 || right.type != 1 ||
        left.parent != 744 || right.parent != 744 ||
        left.data2 != right.data2 || left.data1 + 1 != right.data1 ||
        x < 0 || x >= 224 || y < 0 || y >= 136 ||
        x < left.data1 - parent.data1 + 1 ||
        x >= right.data1 + parent.data1 ||
        y < left.data2 || y >= left.data2 + parent.data2)
        return 0;
    if ((square >> 5) == 0) return 1;
    if ((square >> 5) == 6 && !(square & 4))
        return (square & 1) ? 2 : 1;
    return 0;
}

int csb_v1_fmtowns_f0664_wall_knock_kind(
    const uint8_t *layout, size_t size, int square, int wall_ordinal,
    int x, int y)
{
    return csb_v1_media720_f0664_wall_knock_kind(
        layout, size, 0, square, wall_ordinal, x, y);
}

int csb_v1_media720_f0377_door_button_contains(
    const uint8_t *layout, size_t size, int big_endian, int x, int y)
{
    int left, top;
    /* F31 GRAPHICS.DAT graphic 453 is 8x9 in both editions. F0110
     * F0791 resolves C1950 + D1C, then copies the clipped G2032 to C05.
     * F0377/F0798 use inclusive bounds in viewport coordinates. */
    return media720_f0635_bitmap_anchor(layout, size, big_endian, 1953, 8, 9,
                                        &left, &top) &&
        x >= 0 && x < 224 && y >= 0 && y < 136 &&
        x >= left && x < left + 8 && y >= top && y < top + 9;
}

int csb_v1_fmtowns_f0377_door_button_contains(
    const uint8_t *layout, size_t size, int x, int y)
{
    return csb_v1_media720_f0377_door_button_contains(layout, size, 0, x, y);
}

int csb_v1_media720_f0635_entrance_origin(
    const uint8_t *layout, size_t size, int be, int zone_index,
    int bitmap_width, int bitmap_height, int *out_x, int *out_y)
{
    CSB_V1_LayoutRecordView screen, canvas, parent, zone;
    int x, y;
    if (!out_x || !out_y || bitmap_width <= 0 || bitmap_height <= 0 ||
        (zone_index != 430 && zone_index != 431 && zone_index != 432) ||
        !layout_record(layout, size, be, 427, &screen) ||
        screen.type != 1 || screen.parent != 2 ||
        !layout_record(layout, size, be, 428, &canvas) ||
        canvas.type != 9 || canvas.parent != 0 ||
        !layout_record(layout, size, be, 429, &parent) ||
        parent.type != 1 || parent.parent != 428 ||
        !layout_record(layout, size, be, (uint16_t)zone_index, &zone) ||
        zone.parent != 429 ||
        zone.type != (zone_index == 430 ? 11 : zone_index == 431 ? 12 : 1))
        return 0;
    /* F0635 aligns C431 against C429's right edge. C432 is a
     * top-left zone. F0439 adds the C427 screen origin. */
    x = parent.data1 + zone.data1 +
        (zone.type == 12 ? canvas.data1 - bitmap_width : 0);
    y = parent.data2 + zone.data2;
    if (x < 0 || y < 0 || x + bitmap_width > canvas.data1 ||
        y + bitmap_height > canvas.data2) return 0;
    x += screen.data1;
    y += screen.data2;
    if (x < 0 || y < 0 || x + bitmap_width > 320 ||
        y + bitmap_height > 200) return 0;
    *out_x = x;
    *out_y = y;
    return 1;
}

int csb_v1_media720_f0635_amiga_entrance_origin(
    const uint8_t *layout, size_t size, int zone_index,
    int bitmap_width, int bitmap_height, int *out_x, int *out_y)
{
    if (zone_index != 430 && zone_index != 431) return 0;
    return csb_v1_media720_f0635_entrance_origin(layout, size, 1, zone_index,
        bitmap_width, bitmap_height, out_x, out_y);
}

int csb_v1_media720_f0635_amiga_object_origin(
    const uint8_t *layout, size_t size, int zone_index,
    int bitmap_width, int bitmap_height, int shift_x, int shift_y,
    int *out_x, int *out_y)
{
    if (!media720_f0635_bitmap_anchor(
            layout, size, 1, zone_index, bitmap_width, bitmap_height,
            out_x, out_y)) return 0;
    /* ReDMCSB F0791 seeds F0635 with the source pile offsets before applying
     * the selected C2500 edge/center alignment. */
    *out_x += shift_x;
    *out_y += shift_y;
    return 1;
}

static int media720_f0635_floorpit_or_stairs_origin(
    const uint8_t *layout, size_t size, int big_endian, int zone_index,
    int bitmap_width, int bitmap_height, int *out_x, int *out_y)
{
    CSB_V1_LayoutRecordView viewport, viewport_origin, pit_zone;
    int anchor_x, anchor_y, x, y;
    int record_type;

    if (!out_x || !out_y || bitmap_width <= 0 || bitmap_height <= 0 ||
        ((zone_index < 800 || zone_index > 804) &&
         !(zone_index >= 805 && zone_index <= 812) &&
         (zone_index < 813 || zone_index > 817) &&
         !(zone_index >= 818 && zone_index <= 825) &&
         zone_index != 850 && zone_index != 851 &&
         zone_index != 852 && zone_index != 853 && zone_index != 854 &&
         zone_index != 855 && zone_index != 856 && zone_index != 857 &&
         zone_index != 858 && zone_index != 859 && zone_index != 860 &&
         zone_index != 861 && zone_index != 862 && zone_index != 863 &&
         zone_index != 864 && zone_index != 865 && zone_index != 866 && zone_index != 867 && zone_index != 868 && zone_index != 869 && zone_index != 870 && zone_index != 871 && zone_index != 872) ||
        !layout_record(layout, size, big_endian, 3u, &viewport) ||
        viewport.type != 9u || viewport.parent != 0u ||
        viewport.data1 != 224 || viewport.data2 != 136 ||
        !layout_record(layout, size, big_endian, 4u, &viewport_origin) ||
        viewport_origin.type != 1u || viewport_origin.parent != 3u ||
        viewport_origin.data1 != 0 || viewport_origin.data2 != 0 ||
        !layout_record(layout, size, big_endian, (uint16_t)zone_index,
                       &pit_zone) ||
        pit_zone.parent != 4u ||
        ((zone_index == 805 || zone_index == 808 ||
          zone_index == 818 || zone_index == 821 ||
          zone_index == 800 || zone_index == 802 || zone_index == 813 || zone_index == 815 || zone_index == 811 || zone_index == 824 ||
          zone_index == 850 || zone_index == 852 || zone_index == 855 ||
          zone_index == 858 || zone_index == 861 || zone_index == 864 || zone_index == 867 || zone_index == 870) && pit_zone.type != 11u) ||
        ((zone_index == 807 || zone_index == 810 ||
          zone_index == 820 || zone_index == 823 ||
          zone_index == 801 || zone_index == 804 || zone_index == 814 || zone_index == 817 || zone_index == 812 || zone_index == 825 ||
          zone_index == 851 || zone_index == 854 || zone_index == 857 ||
          zone_index == 860 || zone_index == 863 || zone_index == 866 || zone_index == 869 || zone_index == 872) && pit_zone.type != 12u) ||
        ((zone_index == 806 || zone_index == 809 ||
          zone_index == 819 || zone_index == 822 || zone_index == 803 || zone_index == 816 ||
          zone_index == 853 || zone_index == 856 || zone_index == 859 ||
          zone_index == 862 || zone_index == 865 || zone_index == 868 || zone_index == 871) && pit_zone.type != 15u)) return 0;

    /* F0635 places the type-11/12/15 zone in C004's viewport-sized parent,
     * then applies its left/right/center alignment before viewport clipping. */
    record_type = (int)pit_zone.type - 10;
    anchor_x = viewport_origin.data1 + pit_zone.data1;
    anchor_y = viewport_origin.data2 + pit_zone.data2;
    if (pit_zone.type == 12u) anchor_x += viewport.data1 - 1;
    if (pit_zone.type == 15u) anchor_x += (viewport.data1 + 1) >> 1;
    switch (record_type) {
    case 1: x = anchor_x; break;
    case 2: x = anchor_x - (bitmap_width - 1); break;
    case 5: x = anchor_x - ((bitmap_width + 1) >> 1); break;
    default: return 0;
    }
    y = anchor_y;
    if (x >= viewport.data1 || y >= viewport.data2 ||
        x + bitmap_width <= 0 || y + bitmap_height <= 0) return 0;
    *out_x = x;
    *out_y = y;
    return 1;
}

int csb_v1_media720_f0635_floorpit_origin(
    const uint8_t *layout, size_t size, int big_endian, int zone_index,
    int bitmap_width, int bitmap_height, int *out_x, int *out_y)
{
    if ((zone_index < 850 || zone_index > 863) &&
        (zone_index < 864 || zone_index > 872)) return 0;
    return media720_f0635_floorpit_or_stairs_origin(
        layout, size, big_endian, zone_index, bitmap_width, bitmap_height,
        out_x, out_y);
}

/* F0676/F0677 use C800/C801 and C813/C814. F0116..F0118 use
 * C802..C804 and C815..C817 for the visible D3 front stairs. */
int csb_v1_media720_f0635_stairs_front_d3_origin(
    const uint8_t *layout, size_t size, int big_endian, int zone_index,
    int bitmap_width, int bitmap_height, int *out_x, int *out_y)
{
    if ((zone_index < 800 || zone_index > 804) &&
        (zone_index < 813 || zone_index > 817)) return 0;
    return media720_f0635_floorpit_or_stairs_origin(
        layout, size, big_endian, zone_index, bitmap_width, bitmap_height,
        out_x, out_y);
}

/* MEDIA720 F0118..F0124 D2/D1 front stair zones. */
int csb_v1_media720_f0635_stairs_front_d12_origin(
    const uint8_t *layout, size_t size, int big_endian, int zone_index,
    int bitmap_width, int bitmap_height, int *out_x, int *out_y)
{
    if (!((zone_index >= 805 && zone_index <= 812) ||
          (zone_index >= 818 && zone_index <= 825))) return 0;
    return media720_f0635_floorpit_or_stairs_origin(
        layout, size, big_endian, zone_index, bitmap_width, bitmap_height,
        out_x, out_y);
}

int csb_v1_fmtowns_media720_floorpit_layout_origin(
    const uint8_t *layout, size_t layout_size, int graphic_index,
    int zone_index, int bitmap_width, int bitmap_height, int *out_x, int *out_y)
{
    /* F31 F0104/F0105 places the wall bitmaps at C702..C717.
     * The native zones use C696 alignment, including the foreground
     * D0L/D0R walls. Keep this table separate from floor/pit tuples. */
    static const int wall_graphics[16] = {
        104,103,107,106,105,99,98,102,101,100,97,96,95,0,94,93
    };
    if (zone_index >= 702 && zone_index <= 717 &&
        graphic_index > 0 && wall_graphics[zone_index - 702] == graphic_index) {
        return csb_v1_media720_f0635_object_origin(
            layout, layout_size, zone_index, bitmap_width, bitmap_height,
            0, 0, out_x, out_y);
    }
    int tuple_valid =
        (graphic_index == 64 && (zone_index == 864 || zone_index == 866)) ||
        (graphic_index == 65 && zone_index == 865) ||
        (graphic_index == 66 && (zone_index == 867 || zone_index == 869)) ||
        (graphic_index == 67 && zone_index == 868) ||
        (graphic_index == 68 && (zone_index == 870 || zone_index == 872)) ||
        (graphic_index == 69 && zone_index == 871) ||
        (graphic_index == 49 && (zone_index == 850 || zone_index == 851)) ||
        ((graphic_index == 52 || graphic_index == 58) &&
         (zone_index == 855 || zone_index == 857)) ||
        ((graphic_index == 53 || graphic_index == 59) && zone_index == 856) ||
        ((graphic_index == 54 || graphic_index == 60) &&
         (zone_index == 858 || zone_index == 860)) ||
        ((graphic_index == 50) && (zone_index == 852 || zone_index == 854)) ||
        (graphic_index == 51 && zone_index == 853) ||
        ((graphic_index == 55 || graphic_index == 61) && zone_index == 859) ||
        ((graphic_index == 56 || graphic_index == 62) &&
         (zone_index == 861 || zone_index == 863)) ||
        ((graphic_index == 57 || graphic_index == 63) && zone_index == 862);

    if (!tuple_valid) return 0;
    return csb_v1_media720_f0635_floorpit_origin(layout, layout_size, 0,
        zone_index, bitmap_width, bitmap_height, out_x, out_y);
}

int csb_v1_fmtowns_media720_floorpit_origin(
    const uint8_t *graphics, size_t graphics_size, int graphic_index,
    int zone_index, int bitmap_width, int bitmap_height,
    int *out_x, int *out_y)
{
    const size_t table_offset = 4u + 696u * 2u;
    size_t layout_capacity;
    uint8_t *layout;
    CSB_V1_FmtownsItemDecodeReceipt receipt;
    int resolved;
    if (!graphics || graphics_size < table_offset + 2u || !out_x || !out_y)
        return 0;
    layout_capacity = (size_t)graphics[table_offset] |
        ((size_t)graphics[table_offset + 1u] << 8);
    if (!layout_capacity || layout_capacity > graphics_size) return 0;
    layout = (uint8_t *)malloc(layout_capacity);
    if (!layout) return 0;
    if (!csb_v1_fmtowns_graphics_copy_raw_item(
            graphics, graphics_size, 696u, layout, layout_capacity,
            &receipt) || !receipt.valid || !receipt.is_data_record ||
        receipt.stream_byte_count != layout_capacity) {
        free(layout);
        return 0;
    }
    resolved = csb_v1_fmtowns_media720_floorpit_layout_origin(
        layout, receipt.stream_byte_count, graphic_index, zone_index,
        bitmap_width, bitmap_height, out_x, out_y);
    free(layout);
    return resolved;
}

static int media720_f0635_floor_ornament_origin(
    const uint8_t *layout, size_t layout_size, int big_endian,
    int graphic_index, int zone_index, int bitmap_width, int bitmap_height,
    int *out_x, int *out_y)
{
    static const int increments[11] = { 0, 0, 0, 1, 0, 2, 3, 2, 4, 5, 4 };
    /* ReDMCSB DUNVIEW.C G0195, MEDIA720: selector-to-coordinate-set map. */
    static const int coordinate_sets[9] = { 0, 0, 0, 0, 0, 0, 0, 0, 0 };
    int relative_zone, view_index, coordinate_set, selector, source_delta;

    if (!layout || !out_x || !out_y || bitmap_width <= 0 ||
        bitmap_height <= 0 || graphic_index < 379 ||
        zone_index < 1500 || zone_index > 1532) return 0;
    relative_zone = zone_index - 1500;
    coordinate_set = relative_zone / 11;
    view_index = relative_zone % 11;
    if (coordinate_set >= 9 || view_index < 0 || view_index >= 11)
        return 0;
    if (graphic_index >= 379 && graphic_index <= 384) {
        /* ReDMCSB DEFS.H MEDIA720 M639/M749-M753 (379-384) and DUNVIEW.C
         * F0108:3960-4008: G0102[15] is not assigned by F0096, so its static
         * zero-initialized coordinate selector resolves C15 through set 0. */
        if (coordinate_set != 0 ||
            graphic_index != 379 + increments[view_index]) return 0;
    } else {
        source_delta = graphic_index - 385 - increments[view_index];
        if (source_delta < 0 || source_delta % 6 != 0) return 0;
        selector = source_delta / 6;
        if (selector < 0 || selector >= 9 ||
            coordinate_sets[selector] != coordinate_set) return 0;
    }
    return media720_f0635_bitmap_anchor(
        layout, layout_size, big_endian, zone_index,
        bitmap_width, bitmap_height, out_x, out_y);
}

int csb_v1_fmtowns_media720_floor_ornament_layout_origin(
    const uint8_t *layout, size_t layout_size, int graphic_index,
    int zone_index, int bitmap_width, int bitmap_height,
    int *out_x, int *out_y)
{
    return media720_f0635_floor_ornament_origin(
        layout, layout_size, 0, graphic_index, zone_index,
        bitmap_width, bitmap_height, out_x, out_y);
}

int csb_v1_fmtowns_media720_floor_ornament_origin(
    const uint8_t *graphics, size_t graphics_size, int graphic_index,
    int zone_index, int bitmap_width, int bitmap_height,
    int *out_x, int *out_y)
{
    const size_t table_offset = 4u + 696u * 2u;
    size_t layout_capacity;
    uint8_t *layout;
    CSB_V1_FmtownsItemDecodeReceipt receipt;
    int resolved;
    if (!graphics || graphics_size < table_offset + 2u || !out_x || !out_y)
        return 0;
    layout_capacity = (size_t)graphics[table_offset] |
        ((size_t)graphics[table_offset + 1u] << 8);
    if (!layout_capacity || layout_capacity > graphics_size) return 0;
    layout = (uint8_t *)malloc(layout_capacity);
    if (!layout) return 0;
    if (!csb_v1_fmtowns_graphics_copy_raw_item(
            graphics, graphics_size, 696u, layout, layout_capacity,
            &receipt) || !receipt.valid || !receipt.is_data_record ||
        receipt.stream_byte_count != layout_capacity) {
        free(layout);
        return 0;
    }
    resolved = csb_v1_fmtowns_media720_floor_ornament_layout_origin(
        layout, receipt.stream_byte_count, graphic_index, zone_index,
        bitmap_width, bitmap_height, out_x, out_y);
    free(layout);
    return resolved;
}

int csb_v1_media720_f0635_amiga_floor_ornament_origin(
    const uint8_t *layout, size_t size, int graphic_index, int zone_index,
    int bitmap_width, int bitmap_height, int *out_x, int *out_y)
{
    return media720_f0635_floor_ornament_origin(
        layout, size, 1, graphic_index, zone_index,
        bitmap_width, bitmap_height, out_x, out_y);
}

int csb_v1_media720_f0635_amiga_floorpit_origin(
    const uint8_t *layout, size_t size, int zone_index,
    int bitmap_width, int bitmap_height, int *out_x, int *out_y)
{
    return csb_v1_media720_f0635_floorpit_origin(
        layout, size, 1, zone_index, bitmap_width, bitmap_height,
        out_x, out_y);
}

static void csb_v1_front_square(const CSB_V1_RuntimeProfile *runtime,
                                int *x, int *y)
{
    static const int dx[4] = { 0, 1, 0, -1 };
    static const int dy[4] = { -1, 0, 1, 0 };
    *x = runtime->party_x + dx[runtime->party_dir & 3];
    *y = runtime->party_y + dy[runtime->party_dir & 3];
}

static int csb_v1_view_wall_cell(int view_wall_index, int party_dir)
{
    switch (view_wall_index) {
    case 0: case 2: case 7: case 12: /* RIGHT wall ordinal */
        return (party_dir + 1) & 3;
    case 1: case 3: case 8: case 13: /* LEFT wall ordinal */
        return (party_dir + 3) & 3;
    case 4: case 5: case 6: case 9: case 10: case 11: case 14:
        return (party_dir + 2) & 3;  /* FRONT wall ordinal */
    default:
        return -1;
    }
}

static int csb_v1_text_line_count(const char *text)
{
    int lines = 1;
    if (!text || !*text) return 0;
    while (*text) if (*text++ == '\n') ++lines;
    return lines > 4 ? 4 : lines;
}

int csb_v1_unreadable_inscription_shift(
    int view_wall_index, int line_count, int raster_width,
    int *out_shift_x, int *out_shift_y)
{
    static const unsigned char increment[14] = {
        0, 0, 0, 0, 1, 1, 1, 2, 2, 3, 3, 3, 4, 4
    };
    static const unsigned char g0204[15] = {
        5, 8, 13, 7, 13, 20, 5, 12, 19, 10, 17, 27, 11, 22, 33
    };
    int index;
    if (!out_shift_x || !out_shift_y) return 0;
    *out_shift_x = 0;
    *out_shift_y = 0;
    /* ReDMCSB DUNVIEW.C G0190 has 14 entries. M587 D1C front
     * uses its separate readable inscription path before the plaque pass. */
    if (view_wall_index < 0 || view_wall_index >= 14 ||
        line_count < 1 || line_count > 3 || raster_width <= 0) return 0;
    index = (int)increment[view_wall_index] * 3 + line_count - 1;
    if (index < 0 || index >= 15) return 0;
    *out_shift_x = raster_width;
    *out_shift_y = g0204[index];
    return 1;
}

int csb_v1_wall_aspect_inscription_receipt(
    const CSB_V1_RuntimeProfile *runtime, int map_x, int map_y,
    int view_wall_index, CSB_V1_WallAspectInscriptionReceipt *out)
{
    const CSB_V1_DungeonData *dungeon;
    uint16_t thing, selected = THING_NONE;
    int wall_cell, guard = 0, lines = 0, face_has_text = 0;
    int face_sensor_ordinal = -1;
    char decoded[256];
    if (!out) return 0;
    memset(out, 0, sizeof(*out));
    out->selected_text_thing = THING_NONE;
    if (!runtime || !(dungeon = runtime->dungeon_handle) ||
        runtime->current_level < 0 ||
        runtime->current_level >= dungeon->level_count ||
        view_wall_index < 0 || view_wall_index > 14)
        return 0;
    {
        int raw = csb_v1_dungeon_get_raw_square(
            dungeon, runtime->current_level, map_x, map_y);
        /* F0172 processes text and sensors on closed fake walls too. */
        if (raw < 0 || (((raw >> 5) & 7) != 0 &&
            !((((raw >> 5) & 7) == 6) && !(raw & 0x04)))) return 0;
    }
    wall_cell = csb_v1_view_wall_cell(view_wall_index, runtime->party_dir & 3);
    if (wall_cell < 0) return 0;
    thing = (uint16_t)csb_v1_dungeon_get_first_thing(
        dungeon, runtime->current_level, map_x, map_y);
    while (thing != THING_ENDOFLIST && thing != THING_NONE && guard++ < 64) {
        int type = THING_GET_TYPE(thing);
        if (type > 3) break; /* F0172 ordered text/sensor prefix. */
        if (type == THING_TYPE_TEXTSTRING &&
            csb_v1_inscription_decode_selected(runtime, thing, decoded)) {
            const int cell = (int)THING_GET_CELL(thing);
            const int reference_i34 =
                runtime->variant_id == CSB_V1_VARIANT_REFERENCE_I34_EN ||
                runtime->variant_id == CSB_V1_VARIANT_REFERENCE_I34_MULTI;
            const int atari = runtime->variant_id == CSB_V1_VARIANT_ST20_EN ||
                              runtime->variant_id == CSB_V1_VARIANT_ST21_EN;
            /* DUNGEON.C F0172 MEDIA020 skips relative cell zero before
             * updating either the face ordinal or G0290. */
            if (atari && ((cell - runtime->party_dir) & 3) == 0) {
                thing = csb_v1_runtime_next_thing(dungeon, thing);
                continue;
            }
            if (cell == wall_cell) face_has_text = 1;
            /* G0290 is a single square-wide text pointer. ReDMCSB updates
             * it for every visible C02, except I34 which updates only on
             * the front face (BUG0_76). The face ordinal remains separate. */
            if (!reference_i34 || ((cell - runtime->party_dir) & 3) == 2)
                selected = thing;
        } else if (type == THING_TYPE_SENSOR &&
                   (int)THING_GET_CELL(thing) == wall_cell) {
            const uint8_t *record;
            int size = 0;
            record = csb_v1_dungeon_get_thing_record(
                dungeon, thing, NULL, NULL, &size);
            if (record && size >= 6)
                face_sensor_ordinal =
                    ((unsigned)record[4] | ((unsigned)record[5] << 8)) >> 12;
        }
        thing = csb_v1_runtime_next_thing(dungeon, thing);
    }
    /* ReDMCSB DUNGEON.C F0172: C03 can select the inscription slot on
     * a different face from the C02 that supplied the square's G0290.
     * DUNVIEW.C F0107 then uses that text for the selected face. */
    if ((!face_has_text && face_sensor_ordinal !=
             dungeon->map_wall_ornament_count[runtime->current_level] + 1) ||
        selected == THING_NONE ||
        !csb_v1_inscription_decode_selected(runtime, selected, decoded)) return 0;
    if (runtime->variant_id == CSB_V1_VARIANT_FMTOWNS_EN) {
        uint8_t glyphs[256];
        size_t count = 0u;
        if (!csb_v1_m648_decode_glyphs(runtime, selected, glyphs,
                sizeof(glyphs), &count)) return 0;
        lines = 1;
        for (size_t i = 0u; i < count; ++i) if (glyphs[i] == 0x80u) ++lines;
        if (lines > 4) lines = 4;
    } else lines = decoded[0] ? csb_v1_text_line_count(decoded) : 1;
    if (lines < 1) return 0;
    out->valid = 1;
    out->view_wall_index = view_wall_index;
    out->wall_cell = wall_cell;
    out->map_x = map_x;
    out->map_y = map_y;
    out->selected_text_thing = selected;
    out->line_count = lines;
    /* F0107 handles M587 D1C front with M648 and a wall patch.
     * It never indexes G0190 or sets the unreadable-plaque shift. */
    if (lines < 4 && view_wall_index != DM1_V1_VIEW_WALL_D1C_FRONT_PC34) {
        int shift_x, shift_y;
        if (!csb_v1_unreadable_inscription_shift(
                view_wall_index, lines, 1, &shift_x, &shift_y)) {
            memset(out, 0, sizeof(*out));
            out->selected_text_thing = THING_NONE;
            return 0;
        }
        out->unreadable_shift_x_is_raster_width = 1;
        out->unreadable_shift_y = shift_y;
    }
    return 1;
}

int csb_v1_wall_aspect_inscription_ordinal_callback(
    void *user_data, int map_x, int map_y, int view_wall_index,
    int *out_inscription_line_count)
{
    static const int wall_flag_by_direction[4] = { 0x08, 0x04, 0x02, 0x01 };
    CSB_V1_WallAspectInscriptionReceipt receipt;
    const CSB_V1_RuntimeProfile *runtime =
        (const CSB_V1_RuntimeProfile *)user_data;
    const CSB_V1_DungeonData *dungeon;
    const int direction = runtime ? runtime->party_dir & 3 : 0;
    const int wall_cell = csb_v1_view_wall_cell(view_wall_index, direction);
    int raw_square;
    int thing;
    int safety = 0;

    if (out_inscription_line_count) *out_inscription_line_count = 0;
    if (!runtime || !(dungeon = runtime->dungeon_handle) ||
        runtime->current_level < 0 ||
        runtime->current_level >= dungeon->level_count || wall_cell < 0) {
        return -1;
    }
    /* F0172 assigns each matching sensor in list order. A later sensor on
     * the same face overrides the earlier one, including ordinal zero. */
    {
        int local_ordinal = -1;
        thing = csb_v1_dungeon_get_first_thing(
            dungeon, runtime->current_level, map_x, map_y);
        while (thing >= 0 && thing != CSB_THING_ENDOFLIST &&
               thing != CSB_THING_PARTY && safety++ < 4096) {
            const int type = CSB_THING_TYPE((uint16_t)thing);
            const uint8_t *record;
            int size = 0;
            if (type > CSB_THING_TYPE_SENSOR) break;
            if (type == CSB_THING_TYPE_SENSOR &&
                THING_GET_CELL((uint16_t)thing) == wall_cell &&
                (record = csb_v1_dungeon_get_thing_record(
                     dungeon, (uint16_t)thing, NULL, NULL, &size)) != NULL &&
                size >= 6) {
                const uint16_t flags = (uint16_t)record[4] |
                                       ((uint16_t)record[5] << 8);
                local_ordinal = (int)(flags >> 12);
            }
            thing = csb_v1_dungeon_f0159_get_next_thing_pc34(
                dungeon, (uint16_t)thing);
        }
        if (local_ordinal >= 0) {
            const int map_count = dungeon->map_wall_ornament_count[
                runtime->current_level];
            uint8_t global_index;
            if (local_ordinal == 0) return 0;
            if (local_ordinal == map_count + 1) {
                /* F0107 clips by the decoded text whenever the final local
                 * index is the inscription slot, including a C03 override.
                 * DUNVIEW.C:3610-3611, 3718-3720 jumps past the plaque
                 * after drawing the readable D1C inscription. */
                if (csb_v1_wall_aspect_inscription_receipt(
                        runtime, map_x, map_y, view_wall_index, &receipt)) {
                    if (out_inscription_line_count &&
                        (runtime->variant_id != CSB_V1_VARIANT_FMTOWNS_JA ||
                         view_wall_index == DM1_V1_VIEW_WALL_D1C_FRONT_PC34))
                        *out_inscription_line_count = receipt.line_count;
                    if (view_wall_index == DM1_V1_VIEW_WALL_D1C_FRONT_PC34)
                        return -1;
                }
                return 1;
            }
            if (local_ordinal <= map_count &&
                csb_v1_dungeon_get_wall_ornament_index(
                    dungeon, runtime->current_level, local_ordinal - 1,
                    &global_index)) return (int)global_index + 1;
            return -1;
        }
    }

    if (csb_v1_wall_aspect_inscription_receipt(
            runtime, map_x, map_y, view_wall_index, &receipt)) {
        /* F31J F0107 draws text only on the front face and does not
         * shorten the unreadable side plaque. The G0204 clipping block
         * is compiled for F31E, not F31J (DUNVIEW.C MEDIA061/MEDIA563). */
        if (out_inscription_line_count &&
            (runtime->variant_id != CSB_V1_VARIANT_FMTOWNS_JA ||
             view_wall_index == DM1_V1_VIEW_WALL_D1C_FRONT_PC34))
            *out_inscription_line_count = receipt.line_count;
        /* F0172 applies visible text before sensors. No matching sensor
         * remains at this point, so the text owns the wall ordinal. D1C
         * readable M648 replaces the unreadable M615 plaque. */
        if (view_wall_index == DM1_V1_VIEW_WALL_D1C_FRONT_PC34) return -1;
        return 1; /* M615 global index 0 is the unreadable plaque. */
    }

    /* ReDMCSB DUNGEON.C F0171 computes four distinct ordinals from the raw
     * wall-side bits before F0172 applies explicit Things. The old fallback
     * ignored these bits and treated a local ordinal as a global M615 index,
     * painting ornaments on unrelated wall faces. */
    /* F0151 synthesizes a wall with a face permission beside a boundary
     * corridor. F0171 then suppresses only out-of-map random alcoves. */
    raw_square = csb_v1_dungeon_f0151_get_square_pc34(
        dungeon, runtime->current_level, map_x, map_y);
    /* F0172 jumps directly to T0172010_ClosedFakeWall after setting
     * the wall aspect. MEDIA720 deliberately skips F0171 random
     * decoration on fake walls. Explicit text and sensors above still apply. */
    if (raw_square >= 0 && ((raw_square >> 5) & 7) == 6)
        return 0;
    /* A resolved empty face must suppress the legacy square-wide fallback.
     * F0171/F0172 leave that face at ordinal zero. */
    if (raw_square >= 0 && dungeon->square_bytes == 1 &&
        (dungeon->map_wall_ornament_count[runtime->current_level] >= 0 &&
         dungeon->map_wall_ornament_count[runtime->current_level] <= 16) &&
        dungeon->map_random_wall_ornament_count[runtime->current_level] <= 0)
        return 0;
    if (raw_square < 0 || dungeon->square_bytes != 1 ||
        dungeon->map_wall_ornament_count[runtime->current_level] < 0 ||
        dungeon->map_wall_ornament_count[runtime->current_level] > 16 ||
        dungeon->map_random_wall_ornament_count[runtime->current_level] <= 0) {
        return -1;
    }
    {
        int aspects[DM1_V1_SQUARE_ASPECT_COUNT_PC34] = { 0 };
        int alcove_local_indices[16];
        int alcove_count = 0;
        const int map_ordinal = (wall_cell - direction + 4) & 3;
        int selected_ordinal;
        int index;
        static const int alcove_global_indices[] = { 1, 2, 3 };

        /* Build the local-ordinal alcove list expected by the F0171 helper
         * from this map's authentic G0261 table and G0192 global IDs. */
        for (index = 0; index < dungeon->map_wall_ornament_count[
                                  runtime->current_level]; ++index) {
            uint8_t global_index;
            size_t alcove;
            if (!csb_v1_dungeon_get_wall_ornament_index(
                    dungeon, runtime->current_level, index, &global_index)) {
                return -1;
            }
            for (alcove = 0u;
                 alcove < sizeof(alcove_global_indices) /
                          sizeof(alcove_global_indices[0]); ++alcove) {
                if (global_index == alcove_global_indices[alcove]) {
                    alcove_local_indices[alcove_count++] = index;
                    break;
                }
            }
        }
        if (!dm1_v1_dungeon_set_random_wall_ornament_ordinals_pc34(
                aspects,
                (raw_square & wall_flag_by_direction[direction]) != 0,
                (raw_square & wall_flag_by_direction[(direction + 1) & 3]) != 0,
                (raw_square & wall_flag_by_direction[(direction + 2) & 3]) != 0,
                (raw_square & wall_flag_by_direction[(direction + 3) & 3]) != 0,
                dungeon->map_random_wall_ornament_count[
                    runtime->current_level],
                direction, map_x, map_y,
                runtime->current_level, /* G0272 is the map index, not its height. */
                dungeon->level_widths[runtime->current_level],
                dungeon->level_heights[runtime->current_level],
                dungeon->ornament_random_seed,
                alcove_local_indices, alcove_count)) {
            return -1;
        }
        switch (map_ordinal) {
        case 0: selected_ordinal = aspects[
                     DM1_V1_SQUARE_ASPECT_BACK_WALL_ORNAMENT_PC34]; break;
        case 1: selected_ordinal = aspects[
                     DM1_V1_SQUARE_ASPECT_RIGHT_WALL_ORNAMENT_PC34]; break;
        case 2: selected_ordinal = aspects[
                     DM1_V1_SQUARE_ASPECT_FRONT_WALL_ORNAMENT_PC34]; break;
        default: selected_ordinal = aspects[
                     DM1_V1_SQUARE_ASPECT_LEFT_WALL_ORNAMENT_PC34]; break;
        }
        /* ReDMCSB DUNGEON.C F0171 (lines 2437-2462) calls F0170
         * separately for each face. Aztec and Megamax
         * evaluate F0169 with 16-bit unsigned int intermediates. The
         * shared PC helper above uses 32-bit intermediates for F31. */
        if (runtime->variant_id == CSB_V1_VARIANT_AMIGA31_EN ||
            runtime->variant_id == CSB_V1_VARIANT_AMIGA31_MULTI ||
            runtime->variant_id == CSB_V1_VARIANT_AMIGA35_EN ||
            runtime->variant_id == CSB_V1_VARIANT_AMIGA35_MULTI ||
            runtime->variant_id == CSB_V1_VARIANT_ST20_EN ||
            runtime->variant_id == CSB_V1_VARIANT_ST21_EN) {
            const int count = dungeon->map_random_wall_ornament_count[
                runtime->current_level];
            const int allowed = raw_square & wall_flag_by_direction[wall_cell];
            const int source_y = (map_y + 1) * (wall_cell + 1);
            const unsigned index = csb_v1_f0169_native_index(
                (uint16_t)(2000 + map_x * 32 + source_y),
                (uint16_t)(3000 + runtime->current_level * 64 +
                    dungeon->level_widths[runtime->current_level] +
                    dungeon->level_heights[runtime->current_level]),
                dungeon->ornament_random_seed, 1);
            selected_ordinal = allowed && index < (unsigned)count
                ? (int)index + 1 : 0;
            if ((map_x < 0 || map_y < 0 ||
                 map_x >= dungeon->level_widths[runtime->current_level] ||
                 map_y >= dungeon->level_heights[runtime->current_level]) &&
                dm1_v1_dungeon_is_wall_ornament_an_alcove_pc34(
                    selected_ordinal - 1, alcove_local_indices, alcove_count))
                selected_ordinal = 0;
        }
        if (selected_ordinal <= 0 || selected_ordinal >
            dungeon->map_wall_ornament_count[runtime->current_level]) {
            return 0;
        }
        {
            uint8_t global_index;
            if (!csb_v1_dungeon_get_wall_ornament_index(
                    dungeon, runtime->current_level,
                    selected_ordinal - 1, &global_index)) return -1;
            return (int)global_index + 1;
        }
    }
}

int csb_v1_visible_front_inscription_receipt(
    const CSB_V1_RuntimeProfile *runtime,
    CSB_V1_VisibleInscriptionReceipt *out)
{
    const CSB_V1_DungeonData *dungeon;
    uint16_t thing;
    uint16_t selected = THING_NONE;
    int front = 0, x, y, guard = 0;
    if (!out) return 0;
    memset(out, 0, sizeof(*out));
    out->selected_text_thing = THING_NONE;
    if (!runtime || !(dungeon = runtime->dungeon_handle) ||
        runtime->current_level < 0 || runtime->current_level >= dungeon->level_count)
        return 0;
    csb_v1_front_square(runtime, &x, &y);
    {
        const int raw = csb_v1_dungeon_get_raw_square(
            dungeon, runtime->current_level, x, y);
        const int type = (raw >> 5) & 7;
        /* F0172 processes C02/C03 on closed fake walls via
         * T0172010_ClosedFakeWall, as on ordinary walls. */
        if (raw < 0 || (type != 0 && !(type == 6 && !(raw & 0x04))))
            return 0;
    }
    thing = (uint16_t)csb_v1_dungeon_get_first_thing(
        dungeon, runtime->current_level, x, y);
    while (thing != THING_ENDOFLIST && thing != THING_NONE && guard++ < 64) {
        int type = THING_GET_TYPE(thing);
        char decoded[256];
        if (type > 3) break; /* F0172's ordered text/sensor prefix. */
        if (type == THING_TYPE_TEXTSTRING &&
            csb_v1_inscription_decode_selected(runtime, thing, decoded)) {
            const int atari = runtime->variant_id == CSB_V1_VARIANT_ST20_EN ||
                              runtime->variant_id == CSB_V1_VARIANT_ST21_EN;
            /* DUNGEON.C F0172 MEDIA020 skips relative cell zero before
             * updating either the face ordinal or the G0290 text pointer. */
            if (atari && ((THING_GET_CELL(thing) - runtime->party_dir) & 3) == 0) {
                thing = csb_v1_runtime_next_thing(dungeon, thing);
                continue;
            }
            /* F0172 publishes G0290 for every visible C02 (BUG0_76). */
            selected = thing;
            if ((((int)THING_GET_CELL(thing) - runtime->party_dir) & 3) == 2)
                front = 1;
        } else if (type == THING_TYPE_SENSOR &&
                   ((((int)THING_GET_CELL(thing) - runtime->party_dir) & 3) == 2)) {
            const uint8_t *record;
            int size = 0;
            record = csb_v1_dungeon_get_thing_record(
                dungeon, thing, NULL, NULL, &size);
            if (record && size >= 6) {
                const unsigned ordinal =
                    ((unsigned)record[4] | ((unsigned)record[5] << 8)) >> 12;
                /* F0172 replaces the face ordinal with the sensor ordinal.
                 * F0107 draws M648 only for the final inscription slot. */
                front = ordinal == (unsigned)(
                    dungeon->map_wall_ornament_count[runtime->current_level] + 1);
            }
        }
        thing = csb_v1_runtime_next_thing(dungeon, thing);
    }
    if (!front || selected == THING_NONE ||
        !csb_v1_inscription_decode_selected(runtime, selected, out->source_text)) return 0;
    out->valid = 1;
    out->front_wall_has_inscription = 1;
    out->map_x = x;
    out->map_y = y;
    out->selected_text_thing = selected;
    return 1;
}

int csb_v1_inscription_presentation_plan(
    CSB_V1_VariantId variant,
    CSB_V1_InscriptionPresentationPlan *out)
{
    if (!out) return 0;
    memset(out, 0, sizeof(*out));
    out->glyph_width = 8;
    out->glyph_height = 8;
    out->transparent_colour = 10;
    out->line_y[0] = 48;
    out->line_y[1] = 59;
    out->line_y[2] = 75;
    out->line_y[3] = 86;
    switch (variant) {
        /* DEFS.H MEDIA720: A31/A35/F31 use M648=258.  English releases
         * consume the decoded C02 bytes as 8x8 cells in F0107. */
        case CSB_V1_VARIANT_AMIGA31_EN:
        case CSB_V1_VARIANT_AMIGA31_MULTI:
        case CSB_V1_VARIANT_AMIGA35_EN:
        case CSB_V1_VARIANT_AMIGA35_MULTI:
        case CSB_V1_VARIANT_FMTOWNS_EN:
            out->font_graphic = 258u;
            out->fixed_geometry = 0; /* F0635 zone geometry, source tables. */
            out->valid = 1;
            return 1;
        /* DEFS.H MEDIA020: F20E uses M648=120 and the original fixed
         * G0203 geometry. */
        case CSB_V1_VARIANT_ST_F20E:
            out->font_graphic = 120u;
            out->fixed_geometry = 1;
            out->valid = 1;
            return 1;
        /* S20/S21 are MEDIA020 as well. */
        case CSB_V1_VARIANT_ST20_EN:
        case CSB_V1_VARIANT_ST21_EN:
            out->font_graphic = 120u;
            out->fixed_geometry = 1;
            out->valid = 1;
            return 1;
        /* F31J uses F0644 and a Japanese font/substring pipeline, not M648.
         * Fail closed until that selected-media material is represented. */
        case CSB_V1_VARIANT_FMTOWNS_JA:
        default:
            return 0;
    }
}

/* F0336 visits POISONED, BROKEN and CURSED in ascending mask order.
 * F31J uses the source Shift-JIS strings and ASCII separators. */
int csb_v1_f31j_object_attributes(int kind, unsigned flags,
                                     uint8_t *out, size_t capacity)
{
    static const char *const labels[] = {
        "\x97\x4c\x93\xc5", "\x94\x6a\x91\xb9", "\x8e\xf4\x82\xed\x82\xea\x82\xbd",
        "\x90\x48\x97\x70"
    };
    unsigned present[3], count = 0u;
    size_t n = 0u;
    if (!out || !capacity) return 0;
    out[0] = 0;
    if (kind < 0) {
        if (flags & 1u) present[count++] = 3u;
    } else {
        if (kind == 1 && (flags & 0x0200u)) present[count++] = 0u;
        /* ARMOUR in DEFS.H stores Broken at bit 13. */
        if (flags & (kind == 1 ? 0x4000u : 0x2000u)) present[count++] = 1u;
        if (flags & 0x0100u) present[count++] = 2u;
    }
    if (!count) return 1;
    if (capacity < 3u) return 0;
    out[n++] = '(';
    for (unsigned i = 0; i < count; ++i) {
        size_t len = strlen(labels[present[i]]);
        size_t sep = i == 0 ? 0u : (count - i >= 2u ? 2u : 1u);
        if (n + sep + len + 2u > capacity) { out[0] = 0; return 0; }
        if (sep == 2u) out[n++] = ',';
        if (sep) out[n++] = ' ';
        memcpy(out + n, labels[present[i]], len); n += len;
    }
    out[n++] = ')'; out[n] = 0;
    return 1;
}

/* PANEL.C F0805 and DUNGEON.C G2214 (F31E). The English
 * edition substitutes a single ASCII name or NO CREATURE. */
int csb_v1_f31e_creature_name_scroll(uint8_t *text, size_t capacity, int creature_type)
{
    static const char *const names[27] = {
        "GIANT SCORPION", "SLIME DEVIL", "GIGGLER", "GAZER", "HELL HOUND",
        "RUSTER", "SCREAMER", "ROCKPILE", "RIVE", "STONE GOLEM", "MUMMY",
        "BLACK FLAME", "SKELETON", "COUATL", "MON VEXIRK", "ARMOURED WORM",
        "ANT MAN", "MUNCHER", "DETH KNIGHT", "ZYTAZ", "WATER ELEMENTAL",
        "GREATER OITU", "VIPER DEMON", "LORD CHAOS", "RED DRAGON",
        "LORD ORDER", "GREY LORD"
    };
    const char marker[] = "CREANAME";
    const char *name;
    size_t length = 0u, replacement, occurrences = 0u;
    if (!text || !capacity || creature_type < -1 || creature_type >= 27) return 0;
    while (length < capacity && text[length]) ++length;
    if (length == capacity) return 0;
    name = creature_type < 0 ? "NO CREATURE" : names[creature_type];
    replacement = strlen(name);
    for (size_t i = 0u; i + sizeof(marker) - 1u <= length; ) {
        if (!memcmp(text + i, marker, sizeof(marker) - 1u)) {
            ++occurrences; i += sizeof(marker) - 1u;
        } else ++i;
    }
    if (replacement > sizeof(marker) - 1u &&
        occurrences > (capacity - 1u - length) / (replacement - (sizeof(marker) - 1u)))
        return 0;
    for (size_t i = 0u; i + sizeof(marker) - 1u <= length; ) {
        if (memcmp(text + i, marker, sizeof(marker) - 1u)) { ++i; continue; }
        memmove(text + i + replacement, text + i + sizeof(marker) - 1u,
                length - i - (sizeof(marker) - 1u) + 1u);
        memcpy(text + i, name, replacement);
        length = length - (sizeof(marker) - 1u) + replacement;
        i += replacement;
    }
    return 1;
}

/* PANEL.C F0805 and DUNGEON.C G2214 (F31J). ESC selects the
 * Japanese ANK font for the English creature names. F0817 replaces every
 * placeholder, including names with embedded line breaks. */
int csb_v1_f31j_creature_name_scroll(uint8_t *text, size_t capacity, int creature_type)
{
    static const char *const names[27] = {
        "\033GIANT\n\033SCORPION", "\033SLIME\n\033DEVIL", "\033GIGGLER",
        "\033GAZER", "\033HELL\n\033HOUND", "\033RUSTER", "\033SCREAMER",
        "\033ROCKPILE", "\033RIVE", "\033STONE\n\033GOLEM", "\033MUMMY",
        "\033BLACK\n\033FLAME", "\033SKELETON", "\033COUATL", "\033MON VEXIRK",
        "\033ARMOURED\nWORM", "\033ANT MAN", "\033MUNCHER",
        "\033DETH\nKNIGHT", "\033ZYTAZ", "\033WATER\nELEMENTAL",
        "\033GREATER\nOITU", "\033VIPER\nDEMON", "\033LORD CHAOS",
        "\033RED DRAGON", "\033LORD ORDER", "\033GREY LORD"
    };
    static const uint8_t no_creature[] = {
        0xd3,0xdd,0xbd,0xc0,0xb0,0x82,0xcd,'\n',0x82,0xb1,0x82,0xb1,0x82,0xc9,
        '\n',0x82,0xa2,0x82,0xc8,0x82,0xa2,0
    };
    const char marker[] = "CREANAME";
    const uint8_t *name;
    size_t length = 0u, replacement, occurrences = 0u;
    if (!text || !capacity || creature_type >= 27) return 0;
    while (length < capacity && text[length]) ++length;
    if (length == capacity) return 0;
    name = creature_type < 0 ? no_creature : (const uint8_t *)names[creature_type];
    replacement = strlen((const char *)name);
    for (size_t i = 0u; i + sizeof(marker) - 1u <= length; ) {
        if (!memcmp(text + i, marker, sizeof(marker) - 1u)) {
            ++occurrences; i += sizeof(marker) - 1u;
        } else ++i;
    }
    if (replacement > sizeof(marker) - 1u &&
        occurrences > (capacity - 1u - length) / (replacement - (sizeof(marker) - 1u)))
        return 0;
    for (size_t i = 0u; i + sizeof(marker) - 1u <= length; ) {
        if (memcmp(text + i, marker, sizeof(marker) - 1u)) { ++i; continue; }
        memmove(text + i + replacement, text + i + sizeof(marker) - 1u,
                length - i - (sizeof(marker) - 1u) + 1u);
        memcpy(text + i, name, replacement);
        length = length - (sizeof(marker) - 1u) + replacement;
        i += replacement;
    }
    return 1;
}
