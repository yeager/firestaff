#include "csb_v1_amiga_message_area.h"
#include <stdio.h>
#include <string.h>

#define CHECK(expr) do { if (!(expr)) { \
    fprintf(stderr, "line %d: %s\n", __LINE__, #expr); return 1; \
} } while (0)

int main(void)
{
    CSB_AmigaMessageArea a, before;
    const uint8_t glyphs[2][6] = {
        {0x80, 0x40, 0x20, 0x10, 0x08, 0x04},
        {0xfc, 0x00, 0x84, 0x48, 0x30, 0x0c}
    };
    csb_amiga_message_init(&a);
    CHECK(a.row == 3 && a.scrolling_lines == -1 && !a.scroll_pending);
    memset(a.screen[25], 7, sizeof(a.screen[25]) * 2);
    csb_amiga_message_move(&a, 2, 0);
    csb_amiga_message_fragment(&a, glyphs, 2, 5, 10);
    CHECK(a.screen[0][12] == 5 && a.screen[0][13] == 0);
    CHECK(a.screen[1][13] == 5 && a.screen[0][18] == 5);
    CHECK(a.column == 12 && !a.scroll_pending && a.expires[0] == 80);
    csb_amiga_message_advance(&a, 12);
    CHECK(a.column == 24);
    csb_amiga_message_vblank(&a, 1, 0);
    CHECK(!a.scroll_pending && a.scrolling_lines == -1);
    CHECK(a.screen[25][0] == 7 && a.screen[26][319] == 7);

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

    /* A synthetic raw M653 proves source font addressing and ordered
     * same-tick messages without a host font or game media. */
    {
        uint8_t font[768] = {0};
        unsigned waited = 99;
        font[('A' * 8 + 3) / 8] = 0x10;
        font[128 + ('B' * 8 + 4) / 8] = 0x08;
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
        /* F0646 splits an overlong word even without a space. */
        {
            char word[61];
            memset(word, 'A', 60); word[60] = '\0';
            csb_amiga_message_init(&a);
            CHECK(csb_amiga_message_print(&a, font, sizeof(font), word, 3, 10, &waited));
            CHECK(waited == 0 && a.scrolling_lines == 6 && a.column == 54);
            csb_amiga_message_init(&a);
            CHECK(csb_amiga_message_print(&a, font, sizeof(font), "A\nB", 3, 10, &waited));
            CHECK(a.scrolling_lines == 6 && a.column == 6 && waited == 0);
        }
    }
    return 0;
}
