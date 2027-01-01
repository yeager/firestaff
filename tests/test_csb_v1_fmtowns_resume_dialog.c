#include "csb_v1_fmtowns_resume_dialog.h"
#include <stdlib.h>
#define assert(x) do { if (!(x)) { fprintf(stderr, "FAIL line %d: %s\n", __LINE__, #x); exit(1); } } while (0)
#include <stdio.h>
#include <string.h>
static int fake_glyph(void *context, uint8_t lead, uint8_t trail, uint8_t out[32])
{
    (void)context; (void)lead; (void)trail;
    memset(out, 0x80, 32);
    return 1;
}
static void check_ink_rows(const uint8_t *pixels, uint8_t ink, int first, int last)
{
    int x, y, min_y = 136, max_y = -1;
    for (y = 0; y < 136; ++y)
        for (x = 0; x < 224; ++x)
            if (pixels[y * 224 + x] == ink) {
                if (y < min_y) min_y = y;
                if (y > max_y) max_y = y;
            }
    assert(min_y == first && max_y == last);
}
static void render_test(void)
{
    uint8_t graphic[224 * 136], pixels[224 * 136], font[768];
    CSB_V1_FmtownsResumeDialogText text;
    memset(graphic, 4, sizeof(graphic));
    memset(font, 0, sizeof(font));
    memset(&text, 0, sizeof(text));
    strcpy((char *)text.missing, "MISSING");
    strcpy((char *)text.insert_disk, "INSERT");
    strcpy((char *)text.load, "LOAD");
    strcpy((char *)text.cancel, "CANCEL");

    graphic[52 * 224 + 102] = 7;
    assert(csb_v1_fmtowns_resume_dialog_render(&text, 0, graphic, sizeof(graphic),
        font, sizeof(font), fake_glyph, NULL, pixels, sizeof(pixels)));
    assert(pixels[89 * 224 + 102] == 7);
    assert(pixels[0] == 4);
    memcpy(text.ok, "\x1b" "OK", 4);
    assert(csb_v1_fmtowns_resume_dialog_render(&text, 1, graphic, sizeof(graphic),
        font, sizeof(font), fake_glyph, NULL, pixels, sizeof(pixels)));
    assert(!csb_v1_fmtowns_resume_dialog_render(&text, 0, graphic, sizeof(graphic) - 1,
        font, sizeof(font), fake_glyph, NULL, pixels, sizeof(pixels)));
    text.insert_disk[0] = 0xa6; text.insert_disk[1] = 0;
    text.missing[0] = 0xa6; text.missing[1] = '|'; text.missing[2] = 0x82;
    text.missing[3] = 0xa0; text.missing[4] = 0;
    assert(csb_v1_fmtowns_resume_dialog_render(&text, 0, graphic, sizeof(graphic),
        font, sizeof(font), fake_glyph, NULL, pixels, sizeof(pixels)));
    assert(!csb_v1_fmtowns_resume_dialog_render(&text, 0, graphic, sizeof(graphic),
        font, sizeof(font), NULL, NULL, pixels, sizeof(pixels)));

    /* F0427 selects C469 (188x73, top 12) for one choice and
     * C471 (188x36, top 14) for two. Use solid glyphs to expose
     * the measured text baselines independently of font artwork. */
    memset(&text, 0, sizeof(text));
    strcpy((char *)text.missing, "A");
    strcpy((char *)text.insert_disk, "B");
    strcpy((char *)text.load, "L");
    strcpy((char *)text.cancel, "C");
    strcpy((char *)text.ok, "O");
    memset(graphic, 4, sizeof(graphic));
    memset(font, 0xff, sizeof(font));
    assert(csb_v1_fmtowns_resume_dialog_render(&text, 1, graphic, sizeof(graphic),
        font, sizeof(font), fake_glyph, NULL, pixels, sizeof(pixels)));
    check_ink_rows(pixels, 11, 47, 52);
    assert(csb_v1_fmtowns_resume_dialog_render(&text, 0, graphic, sizeof(graphic),
        font, sizeof(font), fake_glyph, NULL, pixels, sizeof(pixels)));
    check_ink_rows(pixels, 11, 27, 32);
}
/* The Japanese save list prints 16-pixel letters in C471 and on its buttons. */
static void check_japanese_save_dialog(void)
{
    static uint8_t pixels[224 * 136];
    static const uint8_t message[] = "\xbe\xb0\xcc\xde|A:";
    static const uint8_t word[] = "\xbe\xb0";
    static const uint8_t broken[] = "\x8f";
    CSB_V1_FmtownsDialogLabel label = { word, 112, 76, 0 };
    int i, at;
    memset(pixels, 5, sizeof(pixels));
    assert(csb_v1_fmtowns_japanese_dialog_print(message, &label, 1u,
        fake_glyph, NULL, pixels, sizeof(pixels)));
    for (i = 0; i < 224 * 136; ++i)
        if (pixels[i] != 5) {
            at = i / 224;
            assert(pixels[i] == 9);
            assert((at >= 23 && at <= 38) || (at >= 68 && at <= 83));
        }
    label.selected = 1;
    assert(csb_v1_fmtowns_japanese_dialog_print(message, &label, 1u,
        fake_glyph, NULL, pixels, sizeof(pixels)));
    assert(memchr(pixels + 68 * 224, 11, 16 * 224) != NULL);
    label.text = broken;
    assert(!csb_v1_fmtowns_japanese_dialog_print(message, &label, 1u,
        fake_glyph, NULL, pixels, sizeof(pixels)));
    assert(!csb_v1_fmtowns_japanese_dialog_print(message, &label, 1u,
        fake_glyph, NULL, pixels, 10u));
}

int main(int argc, char **argv)
{
    check_japanese_save_dialog();
    CSB_V1_FmtownsGameHandoffReceipt game;
    CSB_V1_FmtownsResumeDialogText text;
    /* F31J repeats the missing notice on retry. The English prompt
     * contains both messages, while a damaged save has its own notice. */
    for (int attempt = 0; attempt < 2; ++attempt)
        assert(csb_v1_fmtowns_resume_dialog_failure_phase(0, 1) ==
               CSB_FMTOWNS_RESUME_MISSING_NOTICE);
    assert(csb_v1_fmtowns_resume_dialog_failure_phase(0, 0) ==
           CSB_FMTOWNS_RESUME_PROMPT);
    assert(csb_v1_fmtowns_resume_dialog_failure_phase(-1, 1) ==
           CSB_FMTOWNS_RESUME_DAMAGED_NOTICE);
    assert(csb_v1_fmtowns_resume_dialog_failure_phase(-1, 0) ==
           CSB_FMTOWNS_RESUME_DAMAGED_NOTICE);
    assert(csb_v1_fmtowns_resume_dialog_failure_phase(-2, 1) ==
           CSB_FMTOWNS_RESUME_CLOSED);
    /* Both F31 editions start with the screen dialog set (G0475/G0476). */
    assert(csb_v1_fmtowns_resume_dialog_choice(63, 101, 1, 0) == CSB_FMTOWNS_RESUME_RETRY);
    assert(csb_v1_fmtowns_resume_dialog_choice(254, 115, 1, 0) == CSB_FMTOWNS_RESUME_RETRY);
    assert(csb_v1_fmtowns_resume_dialog_choice(63, 138, 1, 0) == CSB_FMTOWNS_RESUME_CANCEL);
    assert(csb_v1_fmtowns_resume_dialog_choice(254, 152, 1, 0) == CSB_FMTOWNS_RESUME_CANCEL);
    assert(csb_v1_fmtowns_resume_dialog_choice(62, 101, 1, 0) == CSB_FMTOWNS_RESUME_NO_CHOICE);
    assert(csb_v1_fmtowns_resume_dialog_choice(255, 101, 1, 0) == CSB_FMTOWNS_RESUME_NO_CHOICE);
    assert(csb_v1_fmtowns_resume_dialog_choice(63, 100, 1, 0) == CSB_FMTOWNS_RESUME_NO_CHOICE);
    assert(csb_v1_fmtowns_resume_dialog_choice(63, 116, 1, 0) == CSB_FMTOWNS_RESUME_NO_CHOICE);
    assert(csb_v1_fmtowns_resume_dialog_choice(63, 137, 1, 0) == CSB_FMTOWNS_RESUME_NO_CHOICE);
    assert(csb_v1_fmtowns_resume_dialog_choice(63, 153, 1, 0) == CSB_FMTOWNS_RESUME_NO_CHOICE);
    assert(csb_v1_fmtowns_resume_dialog_choice(63, 101, 0, 0) == CSB_FMTOWNS_RESUME_NO_CHOICE);
    assert(csb_v1_fmtowns_resume_dialog_choice(63, 138, 1, 1) == CSB_FMTOWNS_RESUME_ACK);
    assert(csb_v1_fmtowns_resume_dialog_choice(254, 152, 1, 1) == CSB_FMTOWNS_RESUME_ACK);
    assert(csb_v1_fmtowns_resume_dialog_choice(100, 105, 1, 1) == CSB_FMTOWNS_RESUME_NO_CHOICE);
    render_test();
    memset(&game, 0, sizeof(game));
    assert(!csb_v1_fmtowns_resume_dialog_text_open(&game, &text));
    if (argc == 3) {
        FILE *file = fopen(argv[2], "rb");
        assert(file);
        assert(fseek(file, 0, SEEK_END) == 0);
        game.executable_size = (uint32_t)ftell(file);
        fclose(file);
        game.valid = game.executable_verified = game.language_matches_profile = 1;
        game.language = strcmp(argv[1], "ja") == 0 ? CSB_FMTOWNS_SWITCH_JAPANESE : CSB_FMTOWNS_SWITCH_ENGLISH;
        assert(strlen(argv[2]) < sizeof(game.executable_path));
        strcpy(game.executable_path, argv[2]);
        assert(csb_v1_fmtowns_resume_dialog_text_open(&game, &text));
        {
            uint8_t graphic[224 * 136] = {0}, pixels[224 * 136], font[768] = {0};
            assert(csb_v1_fmtowns_resume_dialog_render(&text, 0, graphic,
                sizeof(graphic), font, sizeof(font), fake_glyph, NULL,
                pixels, sizeof(pixels)));
            assert(text.damaged[0] && text.ok[0]);
            memcpy(text.missing, text.damaged, sizeof(text.damaged));
            assert(csb_v1_fmtowns_resume_dialog_render(&text, 1, graphic,
                sizeof(graphic), font, sizeof(font), fake_glyph, NULL,
                pixels, sizeof(pixels)));
            if (game.language == CSB_FMTOWNS_SWITCH_JAPANESE)
            {
                assert(csb_v1_fmtowns_resume_dialog_render(&text, 1, graphic,
                    sizeof(graphic), font, sizeof(font), fake_glyph, NULL,
                    pixels, sizeof(pixels)));
                /* The original F31J damaged-game text is a single
                 * Japanese-font line. Tsugaru places its ink at rows 40..55
                 * of the viewport, with the original C469 zone. */
                check_ink_rows(pixels, 11, 40, 55);
            }
        }
        game.executable_size = 100;
        assert(!csb_v1_fmtowns_resume_dialog_text_open(&game, &text));
        assert(text.missing[0] == 0);
    }
    puts("PASS");
    return 0;
}
