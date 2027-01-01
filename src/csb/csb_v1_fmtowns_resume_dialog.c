#include "csb_v1_fmtowns_resume_dialog.h"
#include <stdio.h>
#include <string.h>
typedef struct { uint32_t offset; size_t size; uint32_t hash; } SourceString;
static uint32_t source_hash(const uint8_t *bytes, size_t count)
{
    uint32_t hash = 2166136261u;
    size_t i;
    for (i = 0; i < count; ++i) { hash ^= bytes[i]; hash *= 16777619u; }
    return hash;
}
static int read_source(const CSB_V1_FmtownsGameHandoffReceipt *game,
                       const SourceString *source, uint8_t *out, size_t capacity)
{
    FILE *file;
    int ok;
    if (!game || !source || !out || source->size > capacity ||
        source->offset > game->executable_size ||
        source->size > game->executable_size - source->offset) return 0;
    if (game->executable_bytes && game->executable_bytes_size == game->executable_size) {
        memcpy(out, game->executable_bytes + source->offset, source->size);
    } else {
        if (!game->executable_path[0] || !(file = fopen(game->executable_path, "rb"))) return 0;
        ok = fseek(file, (long)source->offset, SEEK_SET) == 0 &&
             fread(out, 1u, source->size, file) == source->size;
        fclose(file);
        if (!ok) return 0;
    }
    return out[source->size - 1u] == 0u && source_hash(out, source->size) == source->hash;
}
/* F0414 substitutes the shared A: drive for the tilde. */
static int name_drive(uint8_t *text, size_t capacity)
{
    size_t n = strlen((const char *)text);
    uint8_t *tilde = (uint8_t *)memchr(text, '~', n);
    if (!tilde || n + 2u > capacity) return 0;
    memmove(tilde + 2, tilde + 1, n - (size_t)(tilde - text));
    tilde[0] = 'A'; tilde[1] = ':';
    return 1;
}
CSB_V1_FmtownsResumePhase csb_v1_fmtowns_resume_dialog_failure_phase(
    int load_result, int japanese)
{
    /* F0435 repeats the missing-save message after a failed open.
     * The F31J capture presents it as a separate acknowledgement before
     * returning to the load prompt. A damaged save ends at its own notice. */
    if (load_result == -1) return CSB_FMTOWNS_RESUME_DAMAGED_NOTICE;
    if (load_result == 0)
        return japanese ? CSB_FMTOWNS_RESUME_MISSING_NOTICE
                        : CSB_FMTOWNS_RESUME_PROMPT;
    return CSB_FMTOWNS_RESUME_CLOSED;
}

int csb_v1_fmtowns_resume_dialog_text_open(
    const CSB_V1_FmtownsGameHandoffReceipt *game,
    CSB_V1_FmtownsResumeDialogText *out)
{
    /* ReDMCSB DIALOG.C G0539/G0548/G0556/G0561 and LOADSAVE.C F0435.
     * Offsets and hashes include the terminating NUL in CHTW. */
    static const SourceString english[] = {
        {162772u, 23u, 0x8fa0421du}, {162992u, 28u, 0xdf417b34u},
        {163192u, 16u, 0x4d8cd6a0u}, {163228u, 7u, 0x7bb5b9c1u},
        {163222u, 3u, 0xf60df1fdu}, {162968u, 21u, 0xf86f5258u}
    };
    static const SourceString japanese[] = {
        {163264u, 32u, 0x801fd76du}, {163464u, 31u, 0x39dec06du},
        {163676u, 20u, 0xb78c71a0u}, {163716u, 6u, 0xfe625c2cu},
        {163712u, 4u, 0x08ffedc4u}, {163448u, 16u, 0xce114ed4u}
    };
    const SourceString *source;
    if (!out) return 0;
    memset(out, 0, sizeof(*out));
    if (!game || !game->valid || !game->executable_verified ||
        !game->language_matches_profile) return 0;
    if (game->language == CSB_FMTOWNS_SWITCH_ENGLISH) source = english;
    else if (game->language == CSB_FMTOWNS_SWITCH_JAPANESE) { source = japanese; out->japanese = 1; }
    else return 0;
    if (!read_source(game, source, out->missing, sizeof(out->missing)) ||
        !read_source(game, source + 1, out->insert_disk, sizeof(out->insert_disk)) ||
        !read_source(game, source + 2, out->load, sizeof(out->load)) ||
        !read_source(game, source + 3, out->cancel, sizeof(out->cancel)) ||
        !read_source(game, source + 4, out->ok, sizeof(out->ok)) ||
        !read_source(game, source + 5, out->damaged, sizeof(out->damaged))) {
        memset(out, 0, sizeof(*out));
        return 0;
    }
    if (!name_drive(out->insert_disk, sizeof(out->insert_disk))) {
        memset(out, 0, sizeof(*out));
        return 0;
    }
    return 1;
}

int csb_v1_fmtowns_save_dialog_text_open(
    const CSB_V1_FmtownsGameHandoffReceipt *game,
    CSB_V1_FmtownsSaveDialogText *out)
{
    /* LOADSAVE.C G0548/G0561/G0557/G0558/G2240 in CHTWJ.EXP. */
    static const SourceString source[] = {
        {163464u, 31u, 0x39dec06du}, {163716u, 6u, 0xfe625c2cu},
        {163696u, 5u, 0xf5bd7e7bu}, {163704u, 5u, 0xbc1ebf37u},
        {163628u, 47u, 0xe28cbe94u}
    };
    if (!out) return 0;
    memset(out, 0, sizeof(*out));
    if (!game || !game->valid || !game->executable_verified ||
        !game->language_matches_profile ||
        game->language != CSB_FMTOWNS_SWITCH_JAPANESE) return 0;
    if (!read_source(game, source, out->insert_disk, sizeof(out->insert_disk)) ||
        !read_source(game, source + 1, out->cancel, sizeof(out->cancel)) ||
        !read_source(game, source + 2, out->save, sizeof(out->save)) ||
        !read_source(game, source + 3, out->quit, sizeof(out->quit)) ||
        !read_source(game, source + 4, out->not_saved, sizeof(out->not_saved)) ||
        !name_drive(out->insert_disk, sizeof(out->insert_disk))) {
        memset(out, 0, sizeof(*out));
        return 0;
    }
    return 1;
}
CSB_V1_FmtownsResumeChoice csb_v1_fmtowns_resume_dialog_choice(
    int screen_x, int screen_y, int left_button, int notice)
{
    /* F0435 runs before F0462 selects viewport dialogs. DIALOG.C:248
     * initializes G2062 to screen; F0424 selects G0476/G0475, whose
     * inclusive screen bounds are in COMMAND.C:1923-1926. */
    if (!left_button || screen_x < 63 || screen_x > 254)
        return CSB_FMTOWNS_RESUME_NO_CHOICE;
    if (notice)
        return screen_y >= 138 && screen_y <= 152
            ? CSB_FMTOWNS_RESUME_ACK : CSB_FMTOWNS_RESUME_NO_CHOICE;
    if (screen_y >= 101 && screen_y <= 115) return CSB_FMTOWNS_RESUME_RETRY;
    if (screen_y >= 138 && screen_y <= 152) return CSB_FMTOWNS_RESUME_CANCEL;
    return CSB_FMTOWNS_RESUME_NO_CHOICE;
}

enum { VIEW_W = 224, VIEW_H = 136 };
static int sjis_lead(uint8_t c)
{
    return (c >= 0x81u && c <= 0x9fu) || (c >= 0xe0u && c <= 0xfcu);
}
static int japanese(const uint8_t *s)
{
    if (*s == 0x1bu) return 1;
    while (*s) if (*s++ & 0x80u) return 1;
    return 0;
}
static int text_width(const uint8_t *s, int jp)
{
    int width = 0;
    while (*s) {
        uint8_t c = *s++;
        if (jp && (c == '|' || c == 0x1bu)) continue;
        if (jp && sjis_lead(c)) {
            if (!*s) return -1;
            ++s;
            width += 16;
        } else width += jp ? 8 : 6;
    }
    return width > 0 ? width - (jp ? 0 : 1) : 0;
}
static void put(uint8_t *p, int x, int y, uint8_t c)
{
    if (x >= 0 && x < VIEW_W && y >= 0 && y < VIEW_H)
        p[(size_t)y * VIEW_W + (size_t)x] = c;
}
static int print_text(uint8_t *p, const uint8_t *s, int x, int baseline,
                      int jp, uint8_t fg, uint8_t bg, const uint8_t *font,
                      CSB_V1_ResumeGlyph glyph, void *context)
{
    while (*s) {
        uint8_t c = *s++;
        int row, col;
        if (jp) {
            uint8_t bits[32], trail = 0;
            int w = 8;
            if (c == '|' || c == 0x1bu) continue;
            if (sjis_lead(c)) {
                if (!*s) return 0;
                trail = *s++; w = 16;
            }
            if (!glyph || !glyph(context, c, trail, bits)) return 0;
            for (row = 0; row < 16; ++row)
                for (col = 0; col < w; ++col)
                    put(p, x + col, baseline - 15 + row,
                        bits[row * 2 + col / 8] & (0x80u >> (col & 7)) ? fg : bg);
            x += w;
        } else {
            if (c >= 128u) return 0;
            for (row = 0; row < 6; ++row)
                for (col = 0; col < 6; ++col) {
                    int bit = (int)c * 8 + 3 + col;
                    uint8_t b = font[row * 128 + bit / 8];
                    put(p, x + col, baseline - 4 + row,
                        b & (0x80u >> (bit & 7)) ? fg : bg);
                }
            x += 6;
        }
    }
    return 1;
}
/* F0646's Japanese branch remembers the last | before the width limit.
 * Its English branch remembers the last space. */
static size_t first_line(const uint8_t *s, int jp, int limit, uint8_t out[40])
{
    size_t i = 0, n = 0, split = 0, split_n = 0;
    int width = 0;
    while (s[i] && s[i] != '\n') {
        uint8_t c = s[i];
        int w = jp ? (sjis_lead(c) ? 16 : 8) : 6;
        size_t bytes = jp && sjis_lead(c) ? 2u : 1u;
        if (jp && c == '|') { ++i; split = i; split_n = n; continue; }
        if (!jp && c == ' ') { split = i + 1u; split_n = n; }
        if (width + w >= limit || n + bytes >= 40u) {
            if (split) { i = split; n = split_n; }
            break;
        }
        if (bytes == 2u && !s[i + 1u]) break;
        memcpy(out + n, s + i, bytes);
        n += bytes; i += bytes; width += w;
    }
    out[n] = 0;
    return i;
}

int csb_v1_fmtowns_resume_dialog_render(
    const CSB_V1_FmtownsResumeDialogText *text, int notice,
    const uint8_t *graphic, size_t graphic_size,
    const uint8_t *font, size_t font_size, CSB_V1_ResumeGlyph glyph,
    void *context, uint8_t *viewport, size_t viewport_size)
{
    const uint8_t *messages[2];
    int widths[2], heights[2], lines[2], jp[2], total = 0, y, i, start = 0, end = 2;
    static const uint8_t version[] = { 'V', '3', '.', '1', 0 };
    if (!text || !graphic || graphic_size != VIEW_W * VIEW_H ||
        !font || font_size != 768u || !viewport ||
        viewport_size < VIEW_W * VIEW_H) return 0;
    if (!memchr(text->missing, 0, sizeof(text->missing)) ||
        !memchr(text->insert_disk, 0, sizeof(text->insert_disk)) ||
        !memchr(text->load, 0, sizeof(text->load)) ||
        !memchr(text->cancel, 0, sizeof(text->cancel))) return 0;
    if (notice && (!memchr(text->ok, 0, sizeof(text->ok)) || !text->ok[0])) return 0;
    memmove(viewport, graphic, VIEW_W * VIEW_H);
    /* F31J F0427 recursively presents the first message as a one-choice
     * dialog, then the second message as the two-choice dialog. */
    if (notice) {
        /* M621 source (0,14) 224x75 to C451 (0,51). Overlap
         * requires memmove, just as a temporary bitmap in F0427. */
        memmove(viewport + 51 * VIEW_W, viewport + 14 * VIEW_W, 75 * VIEW_W);
        end = 1;
    } else {
    /* F0427 F0658 copies M622's 21x37 patch from (102,52)
     * into C452 at (102,89). */
    for (i = 0; i < 37; ++i)
        memcpy(viewport + (89 + i) * VIEW_W + 102,
               viewport + (52 + i) * VIEW_W + 102, 21u);
    }
    if (!print_text(viewport, version, 192, 7, 0, 2, 1, font, glyph, context))
        return 0;
    messages[0] = text->missing; messages[1] = text->insert_disk;
    if (!notice && text->japanese) start = 1;
    for (i = start; i < end; ++i) {
        jp[i] = japanese(messages[i]);
        widths[i] = text_width(messages[i], jp[i]);
        if (widths[i] <= 0) return 0;
        heights[i] = jp[i] ? 16 : 5;
        lines[i] = widths[i] <= 165 ? 1 : 2;
        total += lines[i] * (heights[i] + (jp[i] ? 3 : 2));
    }
    /* DIALOG.C F0427 selects C469 for one choice and C471 for two.
     * C696 C469 is the 188x73 zone at y=12; C471 is 188x36 at y=14.
     * The baseline offset depends on the text font. */
    y = (notice ? 12 : 14) + (((notice ? 73 : 36) - (total - 2)) >> 1) +
        (jp[start] ? 15 : 5);
    for (i = start; i < end; ++i) {
        const uint8_t *remaining = messages[i];
        if (lines[i] == 2) {
            uint8_t line[40];
            size_t consumed = first_line(remaining, jp[i], widths[i] - (widths[i] >> 3) < 188 ? widths[i] - (widths[i] >> 3) : 188, line);
            int w = text_width(line, jp[i]);
            if (!consumed || w < 0 ||
                !print_text(viewport, line, (224 - w) >> 1, y, jp[i],
                            i ? 9 : 11, 5, font, glyph, context)) return 0;
            remaining += consumed;
            widths[i] -= w + (jp[i] ? 0 : 2);
            y += jp[i] ? 18 : 8;
        }
        if (!print_text(viewport, remaining, (224 - widths[i]) >> 1, y, jp[i],
                        i ? 9 : 11, 5, font, glyph, context)) return 0;
        y += jp[i] ? 18 : 8;
    }
    for (i = 0; i < (notice ? 1 : 2); ++i) {
        const uint8_t *label = notice ? text->ok : i ? text->cancel : text->load;
        int is_jp = japanese(label), w = text_width(label, is_jp);
        int h = is_jp ? 16 : 5;
        /* F0649 centers the string in C463/C462, each 192x17. */
        int x = 112 - ((w + 1) >> 1);
        int top = (notice || i ? 104 : 67) + 9 - ((h + 1) >> 1);
        if (w <= 0 || !print_text(viewport, label, x, top + h - 1,
                                  is_jp, 9, 5, font, glyph, context)) return 0;
    }
    return 1;
}

int csb_v1_fmtowns_japanese_dialog_print(
    const uint8_t *message, const CSB_V1_FmtownsDialogLabel *labels,
    size_t label_count, CSB_V1_ResumeGlyph glyph, void *context,
    uint8_t *viewport, size_t viewport_size)
{
    size_t i;
    int width, lines, limit, y;
    if (!message || !labels || !viewport || viewport_size < VIEW_W * VIEW_H)
        return 0;
    width = text_width(message, 1);
    if (width <= 0) return 0;
    lines = width <= 165 ? 1 : 2;
    /* F0427 centres the lines in C471, 188x36 at y=14. */
    y = 14 + ((36 - (lines * 19 - 2)) >> 1) + 15;
    if (lines == 2) {
        uint8_t line[40];
        size_t consumed;
        int w;
        limit = width - (width >> 3);
        consumed = first_line(message, 1, limit < 188 ? limit : 188, line);
        w = text_width(line, 1);
        if (!consumed || w <= 0 ||
            !print_text(viewport, line, (224 - w) >> 1, y, 1, 9, 5, NULL,
                        glyph, context)) return 0;
        message += consumed;
        width -= w;
        y += 18;
    }
    if (!print_text(viewport, message, (224 - width) >> 1, y, 1, 9, 5, NULL,
                    glyph, context)) return 0;
    for (i = 0; i < label_count; ++i) {
        width = text_width(labels[i].text, 1);
        if (width <= 0 ||
            !print_text(viewport, labels[i].text,
                        labels[i].center_x - ((width + 1) >> 1),
                        labels[i].center_y - 8 + 15, 1,
                        labels[i].selected ? 11 : 9, 5, NULL, glyph, context))
            return 0;
    }
    return 1;
}
