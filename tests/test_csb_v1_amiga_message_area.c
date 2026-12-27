#include "csb_v1_amiga_message_area.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define CHECK(expr) do { if (!(expr)) { \
    fprintf(stderr, "line %d: %s\n", __LINE__, #expr); return 1; \
} } while (0)

static unsigned read_be16(const uint8_t *p)
{
    return ((unsigned)p[0] << 8) | p[1];
}

/* Optional original-media check. The input is read only and never copied. */
static int check_original_font(const char *path)
{
    FILE *file = fopen(path, "rb");
    CSB_AmigaMessageArea area;
    uint8_t *data;
    long length;
    unsigned count;
    size_t offset;
    CHECK(file && fseek(file, 0, SEEK_END) == 0);
    length = ftell(file);
    CHECK(length >= 4 && length <= 2 * 1024 * 1024);
    CHECK(fseek(file, 0, SEEK_SET) == 0);
    data = malloc((size_t)length);
    CHECK(data && fread(data, 1, (size_t)length, file) == (size_t)length);
    CHECK(fclose(file) == 0);
    CHECK(read_be16(data) == 0x8001u);
    count = read_be16(data + 2);
    CHECK(count > 695u && count <= 800u && 4u + count * 8u <= (size_t)length);
    CHECK(read_be16(data + 4u + 695u * 2u) == 768u);
    CHECK(read_be16(data + 4u + count * 2u + 695u * 2u) == 768u);
    offset = 4u + count * 8u;
    for (unsigned i = 0; i < 695u; ++i)
        offset += read_be16(data + 4u + i * 2u);
    CHECK(offset <= (size_t)length && 768u <= (size_t)length - offset);
    const uint8_t *font = data + offset;
    csb_amiga_message_init(&area);
    for (unsigned ch = 32; ch <= 126; ++ch) {
        char text[2] = {(char)ch, 0};
        unsigned waited = 0;
        csb_amiga_message_move(&area, 0, 0);
        CHECK(csb_amiga_message_print(&area, font, 768u, text, 5, 10, &waited));
        CHECK(waited == 0 && area.scroll_pending && area.scrolling_lines == -1);
        for (unsigned y = 0; y < 6; ++y)
            for (unsigned x = 0; x < 5; ++x) {
                unsigned bit = ch * 8u + 3u + x;
                unsigned expected = font[y * 128u + bit / 8u] &
                    (0x80u >> (bit % 8u)) ? 5u : 0u;
                CHECK(area.screen[y][x] == expected);
            }
        csb_amiga_message_vblank(&area, 1, 0);
        CHECK(!area.scroll_pending);
    }
    csb_amiga_message_init(&area);
    csb_amiga_message_move(&area, 51, 0);
    unsigned waited = 0;
    CHECK(csb_amiga_message_print(&area, font, 768u, "AA \n", 5, 10, &waited));
    CHECK(area.row == 1 && area.column == 0 && waited == 0);
    for (unsigned y = 0; y < 6; ++y)
        for (unsigned x = 0; x < 5; ++x) {
            unsigned bit = 'A' * 8u + 3u + x;
            unsigned expected = font[y * 128u + bit / 8u] &
                (0x80u >> (bit % 8u)) ? 5u : 0u;
            CHECK(area.screen[y][306 + x] == 0);
            CHECK(area.screen[7 + y][306 + x] == expected);
            CHECK(area.screen[7 + y][312 + x] == expected);
        }
    /* A33 TEXT.C F0047:1745-1756 prints the empty prefix after LF. */
    csb_amiga_message_init(&area);
    csb_amiga_message_move(&area, 0, 0);
    waited = 0;
    CHECK(csb_amiga_message_print(&area, font, 768u, "\n", 5, 10, &waited));
    CHECK(area.row == 1 && area.column == 0 && waited == 0);
    CHECK(area.scroll_pending && area.expires[1] == 80);
    for (unsigned y = 0; y < 6; ++y)
        for (unsigned x = 0; x < 320; ++x)
            CHECK(area.screen[7 + y][x] == 0);
    /* A33 TEXT.C F0045:1512-1570 scrolls the bottom row for LF. */
    csb_amiga_message_init(&area);
    csb_amiga_message_move(&area, 51, 3);
    waited = 0;
    CHECK(csb_amiga_message_print(&area, font, 768u, "AA \n", 5, 10, &waited));
    CHECK(area.row == 3 && area.column == 0 && area.scrolling_lines == 6);
    CHECK(waited == 0);
    for (unsigned y = 0; y < 6; ++y)
        for (unsigned x = 0; x < 5; ++x) {
            unsigned bit = 'A' * 8u + 3u + x;
            unsigned expected = font[y * 128u + bit / 8u] &
                (0x80u >> (bit % 8u)) ? 5u : 0u;
            CHECK(area.new_row[y + 1][306 + x] == expected);
            CHECK(area.new_row[y + 1][312 + x] == expected);
        }
    free(data);
    return 0;
}

int main(void)
{
    CSB_AmigaMessageArea a, before;
    const uint8_t glyphs[2][6] = {
        {0x80, 0x40, 0x20, 0x10, 0x08, 0x04},
        {0xfc, 0x00, 0x84, 0x48, 0x30, 0x0c}
    };
    {
        /* F31E F0047 creates the row before printing the substring
         * preceding a line feed. F0696 copies the staged row immediately. */
        uint8_t font[768] = {0};
        unsigned bit = (unsigned)'A' * 8u + 3u;
        font[bit / 8u] = (uint8_t)(0x80u >> (bit % 8u));
        csb_amiga_message_init(&a);
        a.screen[7][10] = 9;
        CHECK(csb_fmtowns_en_message_print(&a, font, sizeof(font), "\nA", 5, 10));
        CHECK(a.screen[0][10] == 9 && a.screen[21][0] == 5);
        CHECK(a.scrolling_lines == -1 && !a.scroll_pending);
        CHECK(a.expiry_valid[3] && a.expires[3] == 80);
        before = a;
        CHECK(!csb_fmtowns_en_message_print(&a, font, sizeof(font) - 1, "A", 5, 10));
        CHECK(memcmp(&a, &before, sizeof(a)) == 0);
        csb_amiga_message_expire(&a, 80);
        CHECK(a.screen[21][0] == 0 && !a.expiry_valid[3]);
        csb_amiga_message_init(&a);
        csb_amiga_message_move(&a, 0, 0);
        CHECK(csb_fmtowns_en_message_print(&a, font, sizeof(font), "A\nA", 5, 10));
        CHECK(a.screen[7][0] == 5 && a.screen[7][6] == 0);
        CHECK(a.row == 1 && a.column == 6);

        /* F0045 flushes the previous pending row and clears the staging
         * bitmap before each subsequent line feed in one F0047 call. */
        bit = (unsigned)'B' * 8u + 4u;
        font[bit / 8u] |= (uint8_t)(0x80u >> (bit % 8u));
        csb_amiga_message_init(&a);
        CHECK(csb_fmtowns_en_message_print(&a, font, sizeof(font), "AA\nB\n", 5, 10));
        CHECK(a.screen[14][0] == 5 && a.screen[14][6] == 5);
        CHECK(a.screen[21][0] == 0 && a.screen[21][1] == 5 &&
              a.screen[21][6] == 0 && !a.scroll_pending);

        /* F0646 can return an empty fragment when a previous call
         * left only two pixels on the row. F0047 then wraps and retries. */
        {
            char full[54];
            memset(full, 'A', 53);
            full[53] = '\0';
            csb_amiga_message_init(&a);
            csb_amiga_message_move(&a, 0, 0);
            CHECK(csb_fmtowns_en_message_print(&a, font, sizeof(font), full, 5, 10));
            CHECK(a.column == 318 && a.row == 0);
            CHECK(csb_fmtowns_en_message_print(&a, font, sizeof(font), "B", 5, 10));
            CHECK(a.column == 18 && a.row == 1 && a.screen[7][13] == 5);
        }
        /* F0646 consumes the boundary space. F0047 then sees LF or NUL
         * at the returned index, with different row and cursor effects. */
        {
            char full[56];
            memset(full, 'A', 53);
            full[53] = ' '; full[54] = '\n'; full[55] = '\0';
            csb_amiga_message_init(&a);
            csb_amiga_message_move(&a, 0, 0);
            CHECK(csb_fmtowns_en_message_print(&a, font, sizeof(font), full, 5, 10));
            CHECK(a.row == 1 && a.column == 0 && a.screen[7][0] == 5 &&
                  a.screen[0][0] == 0 && a.screen[7][312] == 5);
            full[54] = '\0';
            csb_amiga_message_init(&a);
            csb_amiga_message_move(&a, 0, 0);
            CHECK(csb_fmtowns_en_message_print(&a, font, sizeof(font), full, 5, 10));
            CHECK(a.row == 0 && a.column == 318 && a.screen[0][0] == 5 &&
                  a.screen[7][0] == 0);
        }
    }
    csb_amiga_message_init(&a);
    CHECK(a.row == 3 && a.scrolling_lines == -1 && !a.scroll_pending);
    memset(a.screen[25], 7, sizeof(a.screen[25]) * 2);
    csb_amiga_message_move(&a, 2, 0);
    csb_amiga_message_fragment(&a, glyphs, 2, 5, 10);
    CHECK(a.screen[0][12] == 5 && a.screen[0][13] == 0);
    CHECK(a.screen[1][13] == 5 && a.screen[0][18] == 5);
    CHECK(a.column == 12 && a.scroll_pending && a.expires[0] == 80);
    csb_amiga_message_advance(&a, 12);
    CHECK(a.column == 24);
    csb_amiga_message_vblank(&a, 1, 0);
    CHECK(!a.scroll_pending && a.scrolling_lines == -1);
    CHECK(a.screen[25][0] == 0 && a.screen[26][319] == 0);

    /* F0045 at the bottom stages a row and shifts the expiry records. */
    csb_amiga_message_move(&a, 0, 3);
    a.expires[1] = 50; a.expiry_valid[1] = 1;
    CHECK(csb_amiga_message_new_row(&a));

    CHECK(a.scrolling_lines == 6 && !a.scroll_pending);
    CHECK(a.expires[0] == 50 && a.expiry_valid[0]);
    csb_amiga_message_fragment(&a, glyphs, 2, 9, 20);
    CHECK(a.new_row[1][0] == 9 && a.new_row[2][1] == 9);
    CHECK(a.expires[3] == 90 && a.expiry_valid[3]);
    before = a;
    CHECK(!csb_amiga_message_new_row(&a));
    csb_amiga_message_vblank(&a, 0, 0);
    csb_amiga_message_vblank(&a, 1, 1);
    CHECK(memcmp(&a, &before, sizeof(a)) == 0);
    csb_amiga_message_vblank(&a, 1, 0);
    CHECK(a.scrolling_lines == 5 && !a.scroll_pending);
    CHECK(memcmp(a.screen[26], a.new_row, 320) == 0);
    before = a;
    csb_amiga_message_vblank(&a, 1, 0);
    CHECK(a.scrolling_lines == 4);
    CHECK(memcmp(a.screen[0], before.screen[1], 25 * 320) == 0);
    CHECK(memcmp(a.screen[25], a.new_row, 2 * 320) == 0);
    for (int i = 0; i < 5; ++i) csb_amiga_message_vblank(&a, 1, 0);
    CHECK(a.scrolling_lines == -1);
    CHECK(memcmp(a.screen[20], a.new_row, sizeof(a.new_row)) == 0);
    CHECK(csb_amiga_message_new_row(&a));
    /* A31/A35 F0042 moves the cursor without changing the scroll flag. */
    csb_amiga_message_move(&a, 99, -1);
    CHECK(a.column == 314 && a.row == 0 && !a.scroll_pending &&
          a.scrolling_lines == 6);

    /* F0044 uses an unsigned comparison, including at the clock wrap. */
    csb_amiga_message_init(&a);
    memset(a.screen, 7, sizeof(a.screen));
    a.expires[0] = UINT32_MAX - 2u; a.expiry_valid[0] = 1;
    a.expires[1] = 3; a.expiry_valid[1] = 1;
    csb_amiga_message_expire(&a, UINT32_MAX - 3u);
    CHECK(a.screen[0][0] == 7 && a.screen[7][0] == 0);
    csb_amiga_message_expire(&a, 0);
    CHECK(a.expiry_valid[0] && !a.expiry_valid[1]);
    CHECK(a.screen[0][0] == 7 && a.screen[6][0] == 7 && a.screen[7][0] == 0);
    csb_amiga_message_expire(&a, UINT32_MAX - 2u);
    CHECK(!a.expiry_valid[0] && a.screen[0][0] == 0 && a.screen[6][0] == 7);
    csb_amiga_message_expire(&a, 3);
    CHECK(!a.expiry_valid[1] && a.screen[7][0] == 0 && a.screen[13][0] == 7);
    csb_amiga_message_init(&a);
    CHECK(csb_amiga_message_new_row(&a));
    a.expiry_valid[0] = 1; a.expires[0] = 10;
    CHECK(csb_amiga_message_expire(&a, 10) == 7);
    CHECK(a.scrolling_lines == -1 && !a.expiry_valid[0]);

    /* F0644 uses a rotated 0x07ff mask: five pixels are replaced,
     * while the sixth pixel is untouched even across word boundaries.
     * The next glyph's high bit must not leak into the spacing column. */
    {
        uint8_t font[768] = {0};
        unsigned waited = 0;
        font[(unsigned)'A'] = 0x1fu;
        font[(unsigned)'A' + 1u] = 0x80u;
        csb_amiga_message_init(&a);
        memset(a.screen, 7, sizeof(a.screen));
        csb_amiga_message_move(&a, 2, 0); /* x=12, crosses a word */
        CHECK(csb_amiga_message_print(&a, font, sizeof(font), "A", 3, 10, &waited));
        for (unsigned x = 12; x < 17; ++x) CHECK(a.screen[0][x] == 3);
        CHECK(a.screen[0][17] == 7);
        CHECK(a.screen[0][18] == 7);
        csb_amiga_message_init(&a);
        CHECK(csb_amiga_message_new_row(&a));
        memset(a.new_row, 7, sizeof(a.new_row));
        csb_amiga_message_move(&a, 2, 3);
        CHECK(csb_amiga_message_print(&a, font, sizeof(font), "A", 3, 10, &waited));
        CHECK(a.new_row[1][12] == 3 && a.new_row[1][16] == 3);
        CHECK(a.new_row[1][17] == 7 && a.new_row[1][18] == 7);
    }

    /* A synthetic raw M653 proves source font addressing and ordered
     * same-tick messages without a host font or game media. */
    {
        uint8_t font[768] = {0};
        unsigned waited = 99;
        font[('A' * 8 + 3) / 8] = 0x10;
        font[128 + ('B' * 8 + 4) / 8] = 0x08;
        csb_amiga_message_init(&a);
        a.row = 0;
        CHECK(csb_amiga_message_print(&a, font, sizeof(font), "A", 3, 10, &waited));
        CHECK(waited == 0 && a.scroll_pending && a.scrolling_lines == -1);
        csb_amiga_message_advance(&a, 6);
        CHECK(csb_amiga_message_print(&a, font, sizeof(font), "B", 5, 10, &waited));
        CHECK(waited == 1 && a.scroll_pending && a.screen[0][0] == 3);
        csb_amiga_message_init(&a);
        CHECK(csb_amiga_message_print(&a, font, sizeof(font), "\nA", 3, 10, &waited));
        CHECK(waited == 0 && a.new_row[1][0] == 3);
        CHECK(csb_amiga_message_print(&a, font, sizeof(font), "\nB", 5, 10, &waited));
        CHECK(waited == 7 && a.new_row[2][1] == 5);
        before = a;
        CHECK(!csb_amiga_message_print(&a, font, sizeof(font) - 1, "A", 3, 10, &waited));
        CHECK(memcmp(&a, &before, sizeof(a)) == 0);
        CHECK(!csb_amiga_message_print(&a, font, sizeof(font), "\200", 3, 10, &waited));
        CHECK(memcmp(&a, &before, sizeof(a)) == 0);
        /* F0045 advances a non-bottom row without clearing G0355.
         * F0046 waits for the prior direct fragment before drawing the
         * wrapped continuation. */
        csb_amiga_message_init(&a);
        a.row = 0;
        a.column = 300;
        CHECK(csb_amiga_message_print(&a, font, sizeof(font), "AA AA", 3, 10, &waited));
        CHECK(waited == 1 && a.row == 1 && a.column == 24);
        CHECK(a.screen[0][300] == 3 && a.screen[7][12] == 3);
        /* A boundary space can consume the last byte before NUL or LF. */
        csb_amiga_message_init(&a);
        csb_amiga_message_move(&a, 51, 0);
        CHECK(csb_amiga_message_print(&a, font, sizeof(font), "AA ", 3, 10, &waited));
        CHECK(a.row == 0 && a.column == 318 && waited == 0);
        csb_amiga_message_init(&a);
        csb_amiga_message_move(&a, 51, 0);
        CHECK(csb_amiga_message_print(&a, font, sizeof(font), "AA \n", 3, 10, &waited));
        CHECK(a.row == 1 && a.column == 0 && waited == 0);
        CHECK(a.screen[0][306] == 0 && a.screen[7][306] == 3);
        /* F0646 splits an overlong word even without a space. */
        {
            char word[61];
            memset(word, 'A', 60); word[60] = '\0';
            csb_amiga_message_init(&a);
            CHECK(csb_amiga_message_print(&a, font, sizeof(font), word, 3, 10, &waited));
            CHECK(waited == 1 && a.scrolling_lines == 6 && a.column == 54);
            csb_amiga_message_init(&a);
            CHECK(csb_amiga_message_print(&a, font, sizeof(font), "A\nB", 3, 10, &waited));
            CHECK(a.scrolling_lines == 6 && a.column == 6 && waited == 0);
        }
    }
    if (getenv("FIRESTAFF_CSB_AMIGA_GRAPHICS"))
        CHECK(check_original_font(getenv("FIRESTAFF_CSB_AMIGA_GRAPHICS")) == 0);
    return 0;
}
