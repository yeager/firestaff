#include "csb_v1_atari_message_area.h"
#include <string.h>

static void advance_source_vblank(CSB_AtariMessageArea *a);

static void prepay_source_vblank(CSB_AtariMessageArea *a)
{
    /* ReDMCSB TEXT.C:1512-1529 F0045 waits while BASE.C's VBlank
     * interrupt scrolls C015. Keep each raster for host presentation,
     * while the logical screen reaches the source wait's final state. */
    if (!a->prepaid_vblanks) {
        memcpy(a->presented, a->screen, sizeof(a->screen));
        a->pending_head = 0;
        a->pending_count = 0;
    } else if (a->pending_count == CSB_ATARI_MESSAGE_PRESENTATION_FRAMES &&
               a->pending_head) {
        const unsigned remaining = a->pending_count - a->pending_head;
        memmove(a->pending, a->pending[a->pending_head],
                (size_t)remaining * sizeof(a->pending[0]));
        a->pending_head = 0;
        a->pending_count = remaining;
    }
    advance_source_vblank(a);
    if (a->pending_count < CSB_ATARI_MESSAGE_PRESENTATION_FRAMES) {
        uint8_t *packed = a->pending[a->pending_count++];
        const uint8_t *pixels = &a->screen[0][0];
        for (size_t i = 0; i < CSB_ATARI_MESSAGE_PACKED_FRAME_BYTES; ++i)
            packed[i] = (uint8_t)((pixels[i * 2u] << 4) |
                                  (pixels[i * 2u + 1u] & 15u));
    }
    ++a->prepaid_vblanks;
}

/* F0044 and F0045 wait for the source scroll and final injection. */
static void wait_for_scroll(CSB_AtariMessageArea *a)
{
    while (a->scrolling_lines >= 0 || a->scroll_pending) {
        prepay_source_vblank(a);
    }
}

void csb_atari_message_init(CSB_AtariMessageArea *a)
{
    if (!a) return;
    memset(a, 0, sizeof(*a));
    a->row = 3;
    a->scrolling_lines = -1;
}

static void new_row(CSB_AtariMessageArea *a)
{
    if (a->row == 3) {
        wait_for_scroll(a);
        memset(a->new_row, 0, sizeof(a->new_row));
        /* S20 F0045 starts the pixel scroll. G0355 is set by
         * F0046 after direct output, independently of this counter. */
        a->scrolling_lines = 0;
        for (int i = 0; i < 3; ++i) {
            a->expires[i] = a->expires[i + 1];
            a->expiry_valid[i] = a->expiry_valid[i + 1];
        }
        a->expiry_valid[3] = 0;
    } else {
        ++a->row;
    }
}

/* F0046: direct output is baseline row*7+177. F0040's glyph top
 * is baseline-4, i.e. 173+row*7. The staging baseline is 5. */
static void fragment(CSB_AtariMessageArea *a, const uint8_t *font,
    const char *s, size_t n, uint8_t color, uint32_t time)
{
    /* F0046 waits for the final injection if the seven shifts have
     * completed. Account for that source VBlank when the host delivers it. */
    if (a->scrolling_lines == -1 && a->scroll_pending) {
        prepay_source_vblank(a);
    }
    int staging = a->scrolling_lines >= 0;
    int top = staging ? 1 : a->row * 7 + 1;
    for (size_t i = 0; i < n; ++i) {
        unsigned ch = (unsigned char)s[i];
        for (unsigned y = 0; y < 6; ++y) {
            /* F0040's 0x07ff word mask replaces five pixels. The
             * sixth pixel is a spacer and remains untouched. */
            for (unsigned x = 0; x < 5; ++x) {
                size_t px = (size_t)a->column * 6u + i * 6u + x;
                if (px >= 320u || top + (int)y >= (staging ? 7 : 28))
                    continue;
                unsigned bit = ch * 8u + 3u + x;
                uint8_t value = (font[y * 128u + bit / 8u] &
                    (0x80u >> (bit % 8u))) ? color & 15u : 0u;
                if (staging) a->new_row[top + y][px] = value;
                else a->screen[top + y][px] = value;
            }
        }
    }
    a->column += (int)n;
    /* TEXT.C F0046 sets G0355 after direct output when the scroll
     * counter is -1. VBLANK.C then injects the staging row, even
     * when no pixel shifts were requested. */
    if (a->scrolling_lines == -1) a->scroll_pending = 1;
    a->expires[a->row] = time + 70u;
    a->expiry_valid[a->row] = 1;
}

int csb_atari_message_print(CSB_AtariMessageArea *a, const uint8_t *font,
    size_t size, const char *s, uint8_t color, uint32_t time)
{
    if (!a || !font || size != 768u || !s || a->row < 0 || a->row > 3 ||
        a->column < 0 || a->column > 107) return 0;
    /* F0047's source word buffer has 54 bytes. Validate before mutation. */
    size_t word = 0, length = 0;
    for (; s[length]; ++length) {
        unsigned ch = (unsigned char)s[length];
        if (length >= 511u || ch >= 127u) return 0;
        if (ch == ' ' || ch == '\n') word = 0;
        else if (++word > 53u) return 0;
    }
    for (size_t i = 0; i < length;) {
        if (s[i] == '\n') {
            ++i;
            if (a->column || a->row) {
                a->column = 0;
                new_row(a);
            }
        } else if (s[i] == ' ') {
            if (a->column != 53) fragment(a, font, s + i, 1, color, time);
            ++i;
        } else {
            size_t start = i;
            while (i < length && s[i] != ' ' && s[i] != '\n') ++i;
            size_t n = i - start;
            if ((size_t)a->column + n > 53u) {
                a->column = 2;
                new_row(a);
            }
            fragment(a, font, s + start, n, color, time);
        }
    }
    return 1;
}

int csb_atari_message_level(CSB_AtariMessageArea *a, const uint8_t *font,
    size_t size, const char *name, const char *skill, uint8_t color,
    uint32_t time)
{
    if (!a || !font || size != 768u || !name || !skill) return 0;
    return csb_atari_message_print(a, font, size, "\n", 0, time) &&
           csb_atari_message_print(a, font, size, name, color, time) &&
           csb_atari_message_print(a, font, size, " JUST GAINED A ", color, time) &&
           csb_atari_message_print(a, font, size, skill, color, time) &&
           csb_atari_message_print(a, font, size, " LEVEL!", color, time);
}

static void advance_source_vblank(CSB_AtariMessageArea *a)
{
    if (a->scrolling_lines >= 0) {
        memmove(a->screen[0], a->screen[1], 27u * 320u);
        int count = ++a->scrolling_lines;
        if (count == 7) a->scrolling_lines = -1;
        memcpy(a->screen[28 - count], a->new_row[0], (size_t)count * 320u);
    } else if (a->scroll_pending) {
        a->scroll_pending = 0;
        memcpy(a->screen[21], a->new_row[0], 7u * 320u);
    }
}

void csb_atari_message_vblank(CSB_AtariMessageArea *a)
{
    if (!a) return;
    if (a->prepaid_vblanks) {
        --a->prepaid_vblanks;
        if (a->pending_head < a->pending_count) {
            const uint8_t *packed = a->pending[a->pending_head++];
            uint8_t *pixels = &a->presented[0][0];
            for (size_t i = 0; i < CSB_ATARI_MESSAGE_PACKED_FRAME_BYTES; ++i) {
                pixels[i * 2u] = packed[i] >> 4;
                pixels[i * 2u + 1u] = packed[i] & 15u;
            }
        }
        return;
    }
    advance_source_vblank(a);
}

const uint8_t *csb_atari_message_presented(const CSB_AtariMessageArea *a)
{
    if (!a) return NULL;
    return a->prepaid_vblanks ? &a->presented[0][0] : &a->screen[0][0];
}

void csb_atari_message_expire(CSB_AtariMessageArea *a, uint32_t time)
{
    if (!a) return;
    for (int i = 0; i < 4; ++i) {
        if (a->expiry_valid[i] && a->expires[i] != UINT32_MAX &&
            a->expires[i] <= time) {
            /* TEXT.C F0044 waits for the scroll here (MEDIA173, S10EA to
             * S21E), so that the row is cleared where it ends up. Seen in
             * the Atari ST 2.1 program when a message pushes the rows up on
             * the tick that a row expires. */
            wait_for_scroll(a);
            memset(a->screen[i * 7], 0, 7u * 320u);
            a->expiry_valid[i] = 0;
        }
    }
}
