#include "csb_v1_f31j_message_area.h"
#include <stdio.h>
#include <string.h>
static int failures, reject;
static uint8_t pixels[33 * 224];
static void check(int ok, const char *what)
{
    if (!ok) { fprintf(stderr, "FAIL %s\n", what); ++failures; }
}
static int glyph(void *ctx, int jp, uint8_t lead, uint8_t trail, uint8_t bits[32])
{
    (void)ctx;
    if (reject) return 0;
    memset(bits, 0, 32);
    if (!jp && lead == ' ') return 1;
    if (jp && lead == 0x82 && trail == 0xa0) bits[1] = 0x40;
    else bits[0] = 0x80;
    return 1;
}
static void render(const CSB_F31JMessageArea *a)
{
    check(csb_f31j_message_render(a, pixels, 224, glyph, NULL, 0), "render");
}
int main(void)
{
    static CSB_F31JMessageArea a, saved;
    static const uint8_t ascii[] = {'A',0}, jp[] = {0x82,0xa0,0};
    static const uint8_t sa[] = {'\n','B',0}, sj[] = {'\n',0x82,0xa0,0};
    static const uint8_t mixed[] = {'A',0x82,0xa0,'B',0}, broken[] = {0x82,0};
    uint8_t word[41];
    csb_f31j_message_init(&a);
    check(a.row == 1 && a.column == 0, "F0043 cursor");
    check(csb_f31j_message_print(&a, ascii, sizeof(ascii), 4, 10), "direct ASCII print");
    render(&a);
    check(pixels[28*224] == 4 && pixels[17*224] == 0,
          "F0053 direct ASCII uses F0644 baseline minus four");
    csb_f31j_message_init(&a);
    check(csb_f31j_message_print(&a, ascii, sizeof(ascii), 4, 10), "ASCII print");
    check(csb_f31j_message_print(&a, jp, sizeof(jp), 7, 11), "SJIS print");
    render(&a);
    check(pixels[28*224] == 4 && pixels[17*224+6] == 0 && pixels[17*224+15] == 7 &&
          a.column == 22, "deferred font identity and cursor");
    saved = a; reject = 1;
    check(!csb_f31j_message_render(&a, pixels, 224, glyph, NULL, 0) &&
          !memcmp(&saved, &a, sizeof(a)) && pixels[28*224] == 0,
          "missing font does not alter source state");
    reject = 0;
    check(csb_f31j_message_render(&a, pixels, 224, glyph, NULL, 81) &&
          pixels[28*224] == 4 && !memcmp(&saved, &a, sizeof(a)),
          "presentation preserves source pixels until F0044");
    render(&a);
    check(pixels[28*224] == 4 && pixels[17*224+15] == 7,
          "font availability can change after printing");
    csb_f31j_message_expire(&a, 80); render(&a);
    check(pixels[28*224] == 4 && a.column == 22, "latest fragment extends expiry");
    csb_f31j_message_expire(&a, 81); render(&a);
    check(pixels[17*224+15] == 0 && a.column == 22 && a.row == 1,
          "expiry clears without moving cursor");
    csb_f31j_message_init(&a);
    check(csb_f31j_message_print(&a, ascii, sizeof(ascii), 4, 0), "initial row");
    csb_f31j_message_move(&a, 0, 0);
    check(csb_f31j_message_print(&a, ascii, sizeof(ascii), 5, 80),
          "print without implicit F0044");
    render(&a);
    check(pixels[28*224] == 4 && pixels[11*224] == 5,
          "F0047 preserves expired bitmap until game-loop clear");
    csb_f31j_message_expire(&a, 80); render(&a);
    check(pixels[28*224] == 0 && pixels[11*224] == 5, "explicit F0044");
    csb_f31j_message_init(&a);
    check(csb_f31j_message_print(&a, ascii, sizeof(ascii), 4, 0) &&
          csb_f31j_message_print(&a, sa, sizeof(sa), 5, 1), "scroll ASCII");
    render(&a);
    check(pixels[11*224] == 4 && pixels[27*224] == 5 && pixels[17*224] == 0 &&
          a.column == 6, "F0696 ASCII baseline");
    check(csb_f31j_message_print(&a, sj, sizeof(sj), 9, 2), "scroll SJIS");
    render(&a);
    check(pixels[10*224] == 5 && pixels[17*224+9] == 9 && a.column == 16,
          "F0696 Japanese baseline");
    csb_f31j_message_init(&a);
    {
        static const uint8_t spaces[] = {' ', 'A', ' ', 0};
        check(csb_f31j_message_print(&a, spaces, sizeof(spaces), 6, 3),
              "direct ASCII whitespace");
        render(&a);
        check((a.screen[28*224] & 0x80000000u) &&
              ((a.screen[28*224] >> 16) & 255u) == ' ' &&
              pixels[28*224] == 0 && pixels[28*224+6] == 6 && a.column == 18,
              "direct ASCII uses source baseline and opaque space cells");
    }
    csb_f31j_message_init(&a); csb_f31j_message_move(&a, 0, 0);
    check(csb_f31j_message_print(&a, mixed, sizeof(mixed), 3, 5), "mixed print");
    render(&a);
    check(pixels[0] == 3 && pixels[1] == 0 && pixels[8+9] == 3 &&
          pixels[24] == 3 && a.column == 32, "mixed fragment uses Japanese font");
    saved = a;
    check(!csb_f31j_message_print(&a, broken, sizeof(broken), 3, 4) &&
          !memcmp(&saved, &a, sizeof(a)), "truncated SJIS is atomic");
    csb_f31j_message_init(&a);
    memset(word, 'A', sizeof(word)); word[38] = 0;
    check(csb_f31j_message_print(&a, word, sizeof(word), 6, 0), "long word");
    render(&a);
    check(pixels[11*224] == 6 && pixels[27*224] == 6 && a.column == 6,
          "F0646 wraps before width 224");
    csb_f31j_message_init(&a);
    memset(word, 'A', 37);
    word[37] = 0x1b; word[38] = '|'; word[39] = 'B'; word[40] = 0;
    check(csb_f31j_message_print(&a, word, sizeof(word), 6, 0),
          "wrapped ESC fragment");
    check(((a.screen[27*224] >> 16) & 255u) == 'B' &&
          a.screen[17*224 + 8] == 0 && a.column == 18,
          "F0644 Japanese fragment skips F0952 control characters");
    csb_f31j_message_move(&a, 2, 0);
    check(a.row == 0 && a.column == 12, "F0042 cursor");
    csb_f31j_message_move(&a, 100, 1);
    check(a.column == 218 && a.row == 1, "F0042 clamps");
    /* F0045 shifts the second expiry to the first row. F0044 clears
     * only the row whose deadline has been reached (TEXT.C F0044–46). */
    {
        static const uint8_t second[] = {'\n','B',0};
        static const uint8_t third[] = {'\n','C',0};
        csb_f31j_message_init(&a);
        check(csb_f31j_message_print(&a, ascii, sizeof(ascii), 4, 100) &&
              csb_f31j_message_print(&a, second, sizeof(second), 5, 101) &&
              csb_f31j_message_print(&a, third, sizeof(third), 6, 102),
              "three source rows");
        render(&a);
        check(pixels[10*224] == 5 && pixels[27*224] == 6 &&
              a.expires[0] == 171 && a.expires[1] == 172 &&
              a.row == 1 && a.column == 6, "scroll shifts row and deadline");
        csb_f31j_message_expire(&a, 170); render(&a);
        check(pixels[10*224] == 5 && pixels[27*224] == 6, "before expiry");
        csb_f31j_message_expire(&a, 171); render(&a);
        check(pixels[10*224] == 0 && pixels[27*224] == 6 &&
              a.row == 1 && a.column == 6, "first row expires alone");
        csb_f31j_message_expire(&a, 172); render(&a);
        check(pixels[27*224] == 0 && a.row == 1 && a.column == 6,
              "second row expires without moving cursor");
    }
    /* F0646 drops an ASCII break space, but Japanese uses the zero-width
     * vertical bar. Both are chosen before the next glyph would reach 224. */
    {
        uint8_t latin[40], kana[31];
        memset(latin, 'A', 36); latin[36] = ' '; latin[37] = 'B'; latin[38] = 0;
        csb_f31j_message_init(&a);
        check(csb_f31j_message_print(&a, latin, sizeof(latin), 4, 200),
              "ASCII space wrap");
        render(&a);
        check(pixels[11*224] == 4 && pixels[27*224] == 4 &&
              ((a.screen[27*224] >> 16) & 255u) == 'B' && a.column == 6,
              "ASCII break excludes space and advances");
        memset(kana, 'A', 27); kana[27] = '|'; kana[28] = 0x82;
        kana[29] = 0xa0; kana[30] = 0;
        csb_f31j_message_init(&a);
        check(csb_f31j_message_print(&a, kana, sizeof(kana), 7, 201),
              "Japanese bar wrap");
        render(&a);
        check(pixels[11*224] == 7 &&
              ((a.screen[17*224] >> 16) & 255u) == 0x82 &&
              a.column == 16, "Japanese break excludes bar and advances");
    }
    /* F0044 treats -1 as inactive, even when game time reaches -1. */
    csb_f31j_message_init(&a);
    check(csb_f31j_message_print(&a, ascii, sizeof(ascii), 4, UINT32_MAX - 70u),
          "sentinel print");
    check(a.expires[1] == UINT32_MAX && !a.expiry_valid[1], "inactive sentinel");
    csb_f31j_message_expire(&a, UINT32_MAX);
    check(csb_f31j_message_render(&a, pixels, 224, glyph, NULL, UINT32_MAX) &&
          pixels[28*224] == 4, "sentinel remains visible");
    if (failures) return 1;
    puts("F31J C015 model: PASS"); return 0;
}
