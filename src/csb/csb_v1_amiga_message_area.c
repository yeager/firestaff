#include "csb_v1_amiga_message_area.h"
#include <string.h>

void csb_amiga_message_init(CSB_AmigaMessageArea *a)
{
    if (!a) return;
    memset(a, 0, sizeof(*a));
    a->row = CSB_AMIGA_MESSAGE_ROWS - 1;
    a->scrolling_lines = -1;
}

void csb_amiga_message_move(CSB_AmigaMessageArea *a, int column, int row)
{
    if (!a) return;
    if (column < 0) column = 0;
    if (row < 0) row = 0;
    if (row >= CSB_AMIGA_MESSAGE_ROWS) row = CSB_AMIGA_MESSAGE_ROWS - 1;
    a->column = column >= 53 ? CSB_AMIGA_MESSAGE_WIDTH - 6 : column * 6;
    a->row = row;
}

int csb_amiga_message_new_row(CSB_AmigaMessageArea *a)
{
    if (!a) return 0;
    if (a->row < CSB_AMIGA_MESSAGE_ROWS - 1) {
        ++a->row;
        /* Amiga F0045 leaves G0355 set here. F0046 waits for
         * the pending direct-output VBlank before printing again. */
        return 1;
    }
    if (a->scrolling_lines >= 0 || a->scroll_pending) return 0;
    memset(a->new_row, 0, sizeof(a->new_row));
    a->scrolling_lines = CSB_AMIGA_MESSAGE_LINE_HEIGHT - 1;
    /* F0045 starts the pixel scroll. Only direct F0046 output sets
     * G0355; the Amiga build does not set it here. */
    a->scroll_pending = 0;
    memmove(a->expires, a->expires + 1, 3 * sizeof(a->expires[0]));
    memmove(a->expiry_valid, a->expiry_valid + 1, 3 * sizeof(a->expiry_valid[0]));
    a->expires[3] = 0;
    a->expiry_valid[3] = 0;
    return 1;
}

void csb_amiga_message_fragment(CSB_AmigaMessageArea *a,
    const uint8_t (*glyphs)[6], size_t count, uint8_t color, uint32_t now)
{
    if (!a || (!glyphs && count)) return;
    for (size_t i = 0; i < count && i < CSB_AMIGA_MESSAGE_WIDTH / 6u; ++i)
      for (int y = 0; y < 6; ++y) {
        /* F0644 starts four pixels above its baseline. F0046 uses
         * baseline 5 for staging and row*7+4 for direct output. */
        int scrolling = a->scrolling_lines >= 0;
        int dy = scrolling ? y + 1 : a->row * 7 + y;
        uint8_t *dst = scrolling ? a->new_row[dy] : a->screen[dy];
        /* TEXT2.C F0644 clears and draws five pixels. The sixth
         * column is spacing and remains owned by the destination. */
        for (int x = 0; x < 5; ++x) {
            int dx = a->column + (int)i * 6 + x;
            if (dx >= 0 && dx < CSB_AMIGA_MESSAGE_WIDTH)
                dst[dx] = glyphs[i][y] & (0x80u >> x) ? color & 15u : 0u;
        }
    }
    /* TEXT.C F0046 sets G0355 after direct output when the scrolling
     * counter is -1. VBLANK.C consumes it by copying the staging row. */
    if (a->scrolling_lines == -1) a->scroll_pending = 1;
    a->expires[a->row] = now + 70u;
    /* G0360 uses -1 as the inactive-row sentinel. */
    a->expiry_valid[a->row] = a->expires[a->row] != UINT32_MAX;
}

void csb_amiga_message_advance(CSB_AmigaMessageArea *a, unsigned pixels)
{
    if (!a) return;
    if (pixels > (unsigned)(CSB_AMIGA_MESSAGE_WIDTH - a->column))
        a->column = CSB_AMIGA_MESSAGE_WIDTH;
    else a->column += (int)pixels;
}

void csb_amiga_message_vblank(CSB_AmigaMessageArea *a,
    int updates_allowed, int viewport_blitting)
{
    if (!a || !updates_allowed || viewport_blitting) return;
    /* VBLANK.C:212–254 shifts one pixel and copies the growing prefix
     * of the new row into the bottom. The last scanline is overwritten. */
    if (a->scrolling_lines >= 0) {
        int count = a->scrolling_lines;
        if (count >= CSB_AMIGA_MESSAGE_LINE_HEIGHT) return;
        memmove(a->screen[0], a->screen[1],
            (CSB_AMIGA_MESSAGE_HEIGHT - 1) * CSB_AMIGA_MESSAGE_WIDTH);
        memcpy(a->screen[CSB_AMIGA_MESSAGE_HEIGHT - (7 - count)],
            a->new_row, (size_t)(7 - count) * CSB_AMIGA_MESSAGE_WIDTH);
        --a->scrolling_lines;
    }
    /* VBLANK.C:256–274 has a separate pending-row copy after the shift. */
    if (a->scroll_pending) {
        memcpy(a->screen[CSB_AMIGA_MESSAGE_HEIGHT - 7], a->new_row,
            sizeof(a->new_row));
        a->scroll_pending = 0;
    }
}

unsigned csb_amiga_message_expire(CSB_AmigaMessageArea *a, uint32_t now)
{
    unsigned waited = 0;
    if (!a) return 0;
    for (int row = 0; row < CSB_AMIGA_MESSAGE_ROWS; ++row) {
        /* F0044 compares the signed long expiration with unsigned game
         * time, after excluding the -1 sentinel. */
        if (a->expiry_valid[row] && a->expires[row] != UINT32_MAX &&
            a->expires[row] <= now) {
            /* F0044 waits for F0045/F0046 to finish before clearing. */
            while (a->scrolling_lines >= 0 || a->scroll_pending) {
                csb_amiga_message_vblank(a, 1, 0);
                ++waited;
            }
            /* F0044 clears the six-pixel-high text zone, leaving its gap. */
            memset(a->screen[row * 7], 0, 6 * CSB_AMIGA_MESSAGE_WIDTH);
            a->expiry_valid[row] = 0;
        }
    }
    return waited;
}

static void csb_amiga_message_wait_row(CSB_AmigaMessageArea *a, unsigned *waited)
{
    while (!csb_amiga_message_new_row(a)) {
        csb_amiga_message_vblank(a, 1, 0);
        ++*waited;
    }
}

static void csb_amiga_message_font_fragment(CSB_AmigaMessageArea *a,
    const uint8_t *font, const char *text, size_t count, uint8_t color,
    uint32_t now, unsigned *waited)
{
    uint8_t glyphs[53][6];
    /* F0046 enables screen updates and waits for G0355 before direct
     * drawing. During a scroll it writes the separate new-row bitmap. */
    while (a->scrolling_lines == -1 && a->scroll_pending) {
        csb_amiga_message_vblank(a, 1, 0);
        ++*waited;
    }
    for (size_t i = 0; i < count; ++i) {
        unsigned ch = (unsigned char)text[i];
        for (unsigned y = 0; y < 6; ++y) {
            uint8_t bits = 0;
            for (unsigned x = 0; x < 5; ++x) {
                unsigned sx = ch * 8u + 3u + x;
                if (sx < 1024u && (font[y * 128u + sx / 8u] & (0x80u >> (sx % 8u))))
                    bits |= (uint8_t)(0x80u >> x);
            }
            glyphs[i][y] = bits;
        }
    }
    csb_amiga_message_fragment(a, (const uint8_t (*)[6])glyphs, count, color, now);
}

int csb_amiga_message_print(CSB_AmigaMessageArea *area,
    const uint8_t *font, size_t font_size, const char *text, uint8_t color,
    uint32_t now, unsigned *waited_vblanks)
{
    CSB_AmigaMessageArea next;
    unsigned waited = 0;
    size_t pos = 0, length = 0;
    if (!area || !font || font_size != 768u || !text || !waited_vblanks) return 0;
    while (length < 512u && text[length]) {
        if ((unsigned char)text[length] >= 128u) return 0;
        ++length;
    }
    if (length == 512u) return 0;
    next = *area;
    /* F0646 measures six pixels per character and breaks at the last
     * space. F0047 treats a line feed before printing the fragment. */
    while (pos < length) {
        size_t end = pos, space = (size_t)-1, count;
        int width = 0, available = CSB_AMIGA_MESSAGE_WIDTH - next.column;
        while (end < length && text[end] != '\n') {
            if (text[end] == ' ') space = end;
            if (width + 6 >= available) break;
            width += 6;
            ++end;
        }
        if (end < length && text[end] != '\n') {
            /* F0646 splits a long word at the first character that
             * cannot fit when it has seen no space. */
            size_t resume = end;
            if (space != (size_t)-1) {
                end = space;
                resume = space + 1u;
            }
            count = end - pos;
            csb_amiga_message_font_fragment(&next, font, text + pos, count, color, now, &waited);
            csb_amiga_message_wait_row(&next, &waited);
            next.column = 12;
            pos = resume;
        } else if (end < length) {
            count = end - pos;
            /* F0047 creates the row before printing the substring that
             * precedes a line feed, then resets the cursor column. */
            csb_amiga_message_wait_row(&next, &waited);
            csb_amiga_message_font_fragment(&next, font, text + pos, count, color, now, &waited);
            next.column = 0;
            pos = end + 1u;
        } else {
            count = end - pos;
            csb_amiga_message_font_fragment(&next, font, text + pos, count, color, now, &waited);
            csb_amiga_message_advance(&next, (unsigned)width);
            pos = end;
        }
    }
    *area = next;
    *waited_vblanks = waited;
    return 1;
}

/* ReDMCSB TEXT.C F0045–F0047/F0646, TEXT2.C F0644 and
 * DRAWMSGA.C F0696 (MEDIA F31E). */
static void fmtowns_en_flush(CSB_AmigaMessageArea *a)
{
    memmove(a->screen[0], a->screen[7], 20u * 320u);
    memset(a->screen[20], 0, 7u * 320u);
    memcpy(a->screen[21], a->new_row[0], 6u * 320u);
    a->scroll_pending = 0;
}

static void fmtowns_en_new_row(CSB_AmigaMessageArea *a)
{
    if (a->row < 3) {
        ++a->row;
        return;
    }
    /* F0045 updates an already pending row before clearing the staging
     * bitmap and starting another scroll. F0047 also updates at exit. */
    if (a->scroll_pending) fmtowns_en_flush(a);
    memset(a->new_row, 0, sizeof(a->new_row));
    a->scroll_pending = 1;
    memmove(a->expires, a->expires + 1, 3 * sizeof(a->expires[0]));
    memmove(a->expiry_valid, a->expiry_valid + 1, 3);
    a->expiry_valid[3] = 0;
}

static void fmtowns_en_fragment(CSB_AmigaMessageArea *a, const uint8_t *font,
    const char *text, size_t count, uint8_t color, uint32_t now)
{
    for (size_t i = 0; i < count; ++i) {
        unsigned ch = (unsigned char)text[i];
        for (unsigned y = 0; y < 6; ++y) {
            for (unsigned x = 0; x < 6; ++x) {
                size_t dx = (size_t)a->column + i * 6u + x;
                unsigned bit = ch * 8u + 3u + x;
                if (dx >= 320u || bit >= 1024u) continue;
                uint8_t value = (font[y * 128u + bit / 8u] &
                    (0x80u >> (bit % 8u))) ? color & 15u : 0u;
                if (a->scroll_pending) a->new_row[y][dx] = value;
                else a->screen[a->row * 7 + y][dx] = value;
            }
        }
    }
    a->expires[a->row] = now + 70u;
    a->expiry_valid[a->row] = a->expires[a->row] != UINT32_MAX;
}

int csb_fmtowns_en_message_print(CSB_AmigaMessageArea *a,
    const uint8_t *font, size_t font_size, const char *text, uint8_t color,
    uint32_t now)
{
    CSB_AmigaMessageArea next;
    size_t pos = 0, len = 0;
    if (!a || !font || font_size != 768u || !text ||
        a->row < 0 || a->row > 3 || a->column < 0 || a->column > 320 ||
        a->scrolling_lines != -1) return 0;
    while (len < 512u && text[len]) {
        if ((unsigned char)text[len] >= 128u) return 0;
        ++len;
    }
    if (len == 512u) return 0;
    next = *a;
    while (pos < len) {
        size_t end = pos, space = (size_t)-1;
        int width = 0, available = 320 - next.column;
        while (end < len && text[end] != '\n') {
            if (text[end] == ' ') space = end;
            if (width + 6 >= available) break;
            width += 6;
            ++end;
        }
        size_t resume = end;
        if (end < len && text[end] != '\n') {
            if (space != (size_t)-1) {
                end = space;
                resume = space + 1u;
            }
            width = (int)(end - pos) * 6;
        }
        /* TEXT.C F0047:1746–1768 examines the returned source index.
         * F0646 can consume a boundary space immediately before LF or NUL. */
        if (resume < len && text[resume] == '\n') {
            fmtowns_en_new_row(&next);
            fmtowns_en_fragment(&next, font, text + pos, end - pos, color, now);
            next.column = 0;
            pos = resume + 1u;
        } else if (resume < len) {
            fmtowns_en_fragment(&next, font, text + pos, end - pos, color, now);
            fmtowns_en_new_row(&next);
            next.column = 12;
            pos = resume;
        } else {
            fmtowns_en_fragment(&next, font, text + pos, end - pos, color, now);
            next.column += width;
            pos = resume;
        }
    }
    if (next.scroll_pending) {
        fmtowns_en_flush(&next);
        memset(next.new_row, 0, sizeof(next.new_row));
    }
    *a = next;
    return 1;
}
