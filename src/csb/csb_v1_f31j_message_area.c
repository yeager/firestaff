#include "csb_v1_f31j_message_area.h"
#include <string.h>

/* ReDMCSB TEXT.C F0042–F0047/F0646/F0818, TEXT2.C F0644 and
 * DRAWMSGA.C F0696, MEDIA F31J. F0043 starts on the bottom row.
 * F0044 clears expired 16px zones without moving the cursor. */
void csb_f31j_message_init(CSB_F31JMessageArea *a)
{
    if (!a) return;
    memset(a, 0, sizeof(*a));
    a->row = 1;
    a->initialized = 1;
}

void csb_f31j_message_move(CSB_F31JMessageArea *a, int column, int row)
{
    if (!a) return;
    if (column < 0) column = 0;
    a->column = column > 36 ? 218 : column * 6;
    a->row = row < 0 ? 0 : row > 1 ? 1 : row;
}

void csb_f31j_message_expire(CSB_F31JMessageArea *a, uint32_t now)
{
    if (!a) return;
    for (int r = 0; r < 2; ++r) {
        if (a->expiry_valid[r] && a->expires[r] != UINT32_MAX &&
            a->expires[r] <= now) {
            for (int y = 0; y < 16; ++y)
                memset(a->screen + (r * 17 + y) * 224, 0, 224 * sizeof(a->screen[0]));
            a->expiry_valid[r] = 0;
        }
    }
}

/* F0696 scrolls by 17 and copies the first 16 rows of the new-row
 * bitmap to the bottom 16 rows of C015. */
static void flush(CSB_F31JMessageArea *a, const uint32_t *buffer)
{
    memmove(a->screen, a->screen + 17 * 224, 16 * 224 * sizeof(a->screen[0]));
    memset(a->screen + 16 * 224, 0, 17 * 224 * sizeof(a->screen[0]));
    memcpy(a->screen + 17 * 224, buffer, 16 * 224 * sizeof(a->screen[0]));
}

static void new_row(CSB_F31JMessageArea *a, uint32_t *buffer, int *pending)
{
    if (a->row == 1) {
        if (*pending) flush(a, buffer);
        memset(buffer, 0, 17 * 224 * sizeof(*buffer));
        *pending = 1;
        a->expires[0] = a->expires[1];
        a->expiry_valid[0] = a->expiry_valid[1];
        a->expiry_valid[1] = 0;
    } else {
        ++a->row;
        *pending = 0;
    }
}

static int japanese(const uint8_t *p, size_t n)
{
    if (n && p[0] == 0x1b) return 1;
    for (size_t i = 0; i < n && p[i]; ++i) if (p[i] & 0x80) return 1;
    return 0;
}

static int lead_byte(uint8_t c)
{
    return (c >= 0x81 && c <= 0x9f) || (c >= 0xe0 && c <= 0xfc);
}

/* F0646 selects its measuring font from the entire input string.
 * Japanese '|' is a break opportunity, omitted from the output. */
static int substring(const uint8_t *p, size_t n, size_t *at, int limit,
                     uint8_t out[512], size_t *used, int *measured)
{
    size_t i = *at, count = 0, break_at = (size_t)-1, break_count = 0;
    int width = 0, break_width = 0, jp = japanese(p, n);
    while (i < n && p[i] && p[i] != '\n') {
        uint8_t c = p[i];
        int bytes = jp && lead_byte(c) ? 2 : 1;
        int w = jp ? (c == 0x1b ? 0 : bytes == 2 ? 16 : 8) : 6;
        if (jp && c == '|') {
            break_at = ++i; break_count = count; break_width = width;
            continue;
        }
        if (!jp && c == ' ') {
            break_at = i + 1; break_count = count; break_width = width;
        }
        if (bytes == 2 && (i + 1 >= n || !p[i + 1] || p[i + 1] == '\n'))
            return 0;
        if (width + w >= limit) {
            if (break_at != (size_t)-1) {
                i = break_at; count = break_count; width = break_width;
            }
            break;
        }
        if (count + (size_t)bytes >= 512) return 0;
        out[count++] = p[i++];
        if (bytes == 2) out[count++] = p[i++];
        width += w;
    }
    out[count] = 0; *used = count; *measured = width; *at = i;
    return 1;
}

/* F0046 uses F0818 again on the resulting fragment, independently of
 * F0646's measurement. F0644's baseline differs for M653 and F0952. */
static int fragment(CSB_F31JMessageArea *a, const uint8_t *p, size_t n,
                    uint8_t color, uint32_t now, uint32_t *buffer, int pending)
{
    int jp = japanese(p, n), x = a->column;
    /* TEXT.C F0046 uses C015.top + row*17 + (Japanese ? 15 : 4)
     * for direct output, and 17-2-(Japanese ? 0 : 1) for the
     * new-row bitmap. TEXT2.C F0644 places ASCII at baseline-4
     * and Japanese at baseline-15. */
    /* F0046 -> F0053 -> F0644 uses the same baseline for both fonts.
     * The six-row M653 font starts four pixels above that baseline,
     * while the sixteen-row Japanese font starts fifteen above it. */
    int y = pending ? (jp ? 0 : 10) : a->row * 17 + (jp ? 0 : 11);
    uint32_t *dst = pending ? buffer : a->screen;
    int h = pending ? 17 : 33;
    for (size_t i = 0; i < n && p[i]; ) {
        uint8_t c = p[i++], trail = 0;
        int w = jp ? 8 : 6, gh = jp ? 16 : 6;
        /* F0952 gives both ESC and '|' zero width when F0644 selects
         * Japanese for a fragment, even if F0646 measured it as ANK. */
        if (jp && (c == 0x1b || c == '|')) continue;
        if (jp && lead_byte(c)) {
            if (i >= n || !p[i]) return 0;
            trail = p[i++]; w = 16;
        }
        for (int r = 0; r < gh; ++r) for (int col = 0; col < w; ++col) {
            int dx = x + col, dy = y + r;
            if (dx >= 0 && dx < 224 && dy >= 0 && dy < h) {
                /* Retain glyph identity and local coordinates, including
                 * opaque background pixels. No font or ROM is needed here. */
                dst[dy * 224 + dx] = 0x80000000u |
                    ((uint32_t)(color & 15) << 25) | ((uint32_t)jp << 24) |
                    ((uint32_t)c << 16) | ((uint32_t)trail << 8) |
                    ((uint32_t)r << 4) | (uint32_t)col;
            }
        }
        x += w;
    }
    a->expires[a->row] = now + 70;
    /* F0044 reserves -1 for an inactive expiration row. */
    a->expiry_valid[a->row] = a->expires[a->row] != UINT32_MAX;
    return 1;
}

int csb_f31j_message_print(CSB_F31JMessageArea *a, const uint8_t *text,
    size_t size, uint8_t color, uint32_t now)
{
    CSB_F31JMessageArea next;
    uint32_t buffer[17 * 224];
    int pending = 0;
    size_t len = 0, at = 0;
    if (!a || !text || !size || size > 4096) return 0;
    while (len < size && text[len]) ++len;
    if (len == size || !len) return 0;
    next = *a;
    /* F0047 prints into the current bitmap. GAMELOOP.C calls F0044
     * separately; printing must not clear rows before that call. */
    while (at < len) {
        uint8_t part[512];
        size_t used, old = at;
        int measured;
        if (!substring(text, len + 1, &at, 224 - next.column,
                       part, &used, &measured)) return 0;
        if (text[at] == '\n') {
            new_row(&next, buffer, &pending);
            if (!fragment(&next, part, used, color, now, buffer, pending)) return 0;
            next.column = 0; ++at;
        } else if (text[at]) {
            if (!fragment(&next, part, used, color, now, buffer, pending)) return 0;
            new_row(&next, buffer, &pending); next.column = 0;
            if (at == old && measured == 0 && next.column == a->column) return 0;
        } else {
            if (!fragment(&next, part, used, color, now, buffer, pending)) return 0;
            next.column += measured;
        }
    }
    if (pending) flush(&next, buffer);
    *a = next;
    return 1;
}

int csb_f31j_message_render(const CSB_F31JMessageArea *a, uint8_t *pixels,
    size_t stride, CSB_F31JMessageGlyph glyph, void *context, uint32_t now)
{
    struct CacheEntry { uint32_t key; uint8_t bits[32]; int valid, available; };
    struct CacheEntry cache[128] = {{0}};
    int complete = 1;
    (void)now; /* The source bitmap changes only when F0044 runs. */
    if (!a || !pixels || !glyph || stride < 224 ||
        stride > (size_t)-1 / 33) return 0;
    for (int y = 0; y < 33; ++y) for (int x = 0; x < 224; ++x) {
        uint32_t token = a->screen[y * 224 + x];
        uint8_t value = 0;
        if (token & 0x80000000u) {
            uint32_t key = (token >> 8) & 0x1ffffu;
            struct CacheEntry *entry = &cache[(key ^ (key >> 7)) & 127u];
            int row = (int)((token >> 4) & 15u), col = (int)(token & 15u);
            int jp = (int)((key >> 16) & 1u);
            if (!entry->valid || entry->key != key) {
                entry->key = key; entry->valid = 1;
                entry->available = glyph(context, jp, (uint8_t)(key >> 8),
                    (uint8_t)key, entry->bits);
            }
            if (!entry->available) complete = 0;
            else {
                int bit = jp ? entry->bits[row * 2 + col / 8] : entry->bits[row];
                if (bit & (0x80 >> (col & 7))) value = (uint8_t)((token >> 25) & 15u);
            }
        }
        pixels[(size_t)y * stride + (size_t)x] = value;
    }
    return complete;
}
