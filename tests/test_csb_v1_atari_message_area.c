#include "csb_v1_atari_message_area.h"
#ifdef NDEBUG
#undef NDEBUG
#endif
#include <assert.h>
#include <stdio.h>
#include <string.h>

/* Synthetic 1024x6 M653 font, with one distinct pixel in A and B. */
static void glyph_pixel(uint8_t font[768], unsigned ch, unsigned x, unsigned y)
{
    unsigned bit = ch * 8u + 3u + x;
    font[y * 128u + bit / 8u] |= (uint8_t)(0x80u >> (bit % 8u));
}

int main(void)
{
    CSB_AtariMessageArea a, before;
    uint8_t font[768] = {0};
    glyph_pixel(font, 'A', 0, 0);
    glyph_pixel(font, 'B', 4, 5);
    csb_atari_message_init(&a);
    assert(a.row == 3 && a.column == 0 && a.scrolling_lines == -1);
    /* F0045 starts scrolling; F0046 writes the staging row. */
    assert(csb_atari_message_print(&a, font, sizeof(font), "\nAB", 13, 10));
    assert(a.row == 3 && a.column == 2 && a.scrolling_lines == 0 && !a.scroll_pending);
    assert(a.new_row[1][0] == 13 && a.new_row[6][10] == 13);
    assert(a.screen[22][0] == 0 && a.expires[3] == 80);
    for (int i = 1; i <= 7; ++i) {
        csb_atari_message_vblank(&a);
        for (int y = 0; y < i; ++y)
            assert(!memcmp(a.screen[28-i+y], a.new_row[y], 320));
        assert(!a.scroll_pending);
        assert(a.scrolling_lines == (i == 7 ? -1 : i));
    }
    assert(a.screen[22][0] == 13 && a.screen[27][10] == 13);
    before = a;
    csb_atari_message_vblank(&a);
    assert(!a.scroll_pending && !memcmp(a.screen, before.screen, sizeof(a.screen)));
    /* Direct output sets G0355 without requesting shifts. The seven
     * scrolling blanks leave no extra injection to wait for. */
    csb_atari_message_init(&a);
    a.row = 0;
    assert(csb_atari_message_print(&a, font, sizeof(font), "A", 9, 20));
    assert(a.screen[1][0] == 9 && a.scroll_pending && a.scrolling_lines == -1);
    csb_atari_message_vblank(&a);
    assert(!a.scroll_pending && a.screen[1][0] == 9);
    csb_atari_message_init(&a);
    assert(csb_atari_message_print(&a, font, sizeof(font), "\nA", 9, 20));
    for (int i = 0; i < 7; ++i) csb_atari_message_vblank(&a);
    assert(a.scrolling_lines == -1 && !a.scroll_pending);
    assert(csb_atari_message_print(&a, font, sizeof(font), "B", 7, 20));
    assert(a.prepaid_vblanks == 0 && a.scroll_pending);
    assert(a.screen[27][10] == 7);
    csb_atari_message_vblank(&a);
    assert(!a.scroll_pending);
    /* F0040 clears only the five glyph pixels, leaving the sixth
     * pixel unchanged even if the following font byte has bit 7 set. */
    csb_atari_message_init(&a);
    a.row = 0;
    memset(a.screen, 3, sizeof(a.screen));
    font['B'] |= 0x80u;
    assert(csb_atari_message_print(&a, font, sizeof(font), "A", 9, 20));
    assert(a.screen[1][0] == 9 && a.screen[1][1] == 0 &&
           a.screen[1][4] == 0 && a.screen[1][5] == 3);
    font['B'] &= 0x7fu;
    /* F0047 wraps a word at 53, with the source's two-column indent. */
    csb_atari_message_init(&a);
    a.row = 1; a.column = 52;
    assert(csb_atari_message_print(&a, font, sizeof(font), "AB", 4, 30));
    assert(a.row == 2 && a.column == 4 && a.screen[15][12] == 4);
    csb_atari_message_expire(&a, 99);
    assert(a.screen[15][12] == 4);
    csb_atari_message_expire(&a, 100);
    assert(a.screen[15][12] == 0 && !a.expiry_valid[2]);
    before = a;
    assert(!csb_atari_message_print(&a, font, 767, "A", 0, 0));
    assert(!memcmp(&a, &before, sizeof(a)));
    assert(!csb_atari_message_print(&a, font, sizeof(font), "\xff", 0, 0));
    assert(!memcmp(&a, &before, sizeof(a)));
    assert(!csb_atari_message_print(&a, font, sizeof(font), "\x7f", 0, 0));
    assert(!memcmp(&a, &before, sizeof(a)));
    /* S20/S21 F0044 waits for the scroll, then clears the row where it
     * ends up. The host still shows the remaining source rasters. */
    csb_atari_message_init(&a);
    assert(csb_atari_message_print(&a, font, sizeof(font), "\nA", 9, 20));
    assert(csb_atari_message_print(&a, font, sizeof(font), "\nA", 7, 60));
    while (a.prepaid_vblanks) csb_atari_message_vblank(&a);
    csb_atari_message_vblank(&a);
    csb_atari_message_vblank(&a);
    assert(a.scrolling_lines == 2 && a.expiry_valid[2] && a.expires[2] == 90);
    csb_atari_message_expire(&a, 90);
    assert(a.scrolling_lines == -1 && !a.scroll_pending &&
           a.prepaid_vblanks == 5);
    assert(!a.expiry_valid[2] && a.expiry_valid[3]);
    assert(a.screen[15][0] == 0 && a.screen[22][0] == 7);
    csb_atari_message_init(&a);
    assert(csb_atari_message_print(&a, font, sizeof(font), "\nA", 9, 20));
    before = a;
    assert(csb_atari_message_print(&a, font, sizeof(font), "\nB", 7, 20));
    assert(a.prepaid_vblanks == 7 && a.scrolling_lines == 0 && !a.scroll_pending);
    /* F0045's synchronous wait keeps the source screen moving while F0047
     * prepares the next row. Host VBlanks display those seven rasters in
     * order without changing the already-computed logical end state. */
    assert(!memcmp(csb_atari_message_presented(&a), before.screen,
                   sizeof(before.screen)));
    for (int i = 0; i < 7; ++i) {
        csb_atari_message_vblank(&before);
        csb_atari_message_vblank(&a);
        assert(!memcmp(csb_atari_message_presented(&a), before.screen,
                       sizeof(before.screen)));
    }
    assert(a.prepaid_vblanks == 0);
    /* F0304's separate F0047 calls matter because F0046 waits at
     * fragment boundaries. Compare the helper with the source sequence. */
    csb_atari_message_init(&a);
    before = a;
    assert(csb_atari_message_level(&a, font, sizeof(font), "AB", "PRIEST", 11, 42));
    assert(csb_atari_message_print(&before, font, sizeof(font), "\n", 0, 42));
    assert(csb_atari_message_print(&before, font, sizeof(font), "AB", 11, 42));
    assert(csb_atari_message_print(&before, font, sizeof(font), " JUST GAINED A ", 11, 42));
    assert(csb_atari_message_print(&before, font, sizeof(font), "PRIEST", 11, 42));
    assert(csb_atari_message_print(&before, font, sizeof(font), " LEVEL!", 11, 42));
    assert(!memcmp(&a, &before, sizeof(a)));
    /* A burst longer than the bounded presentation cache still reaches
     * the source-logical result after every prepaid VBlank is consumed. */
    csb_atari_message_init(&a);
    for (int i = 0; i < 9; ++i)
        assert(csb_atari_message_print(&a, font, sizeof(font), "\nA", 9, 20));
    assert(a.prepaid_vblanks == 56u);
    assert(a.pending_count == CSB_ATARI_MESSAGE_PRESENTATION_FRAMES);
    for (int i = 0; i < 56; ++i) csb_atari_message_vblank(&a);
    assert(a.prepaid_vblanks == 0u);
    assert(!memcmp(csb_atari_message_presented(&a), a.screen,
                   sizeof(a.screen)));
    puts("CSB Atari C015 source-order tests passed");
    return 0;
}
