#include "csb_v1_viewport_pc34_compat.h"
#include "dm1_v1_wall_ornament_pc34_compat.h"
#include "csb_v1_inscription_presentation.h"
#include "csb_v1_fmtowns_graphics_dat.h"
#include "dm1_v1_viewport_wall_ornament_ordinal_pc34_compat.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static int failures;
static void check(int condition, const char *message)
{
    if (!condition) { fprintf(stderr, "FAIL: %s\n", message); ++failures; }
}

static void put16(unsigned char *p, unsigned short v)
{ p[0] = (unsigned char)v; p[1] = (unsigned char)(v >> 8); }

static void put16_be(unsigned char *p, unsigned short v)
{ p[0] = (unsigned char)(v >> 8); p[1] = (unsigned char)v; }

static void make_floorpit_layout(unsigned char layout[140], int big_endian)
{
    void (*put)(unsigned char *, unsigned short) = big_endian ? put16_be : put16;
    memset(layout, 0, 140u);
    put(layout, 0xfc0du); put(layout + 2, 2u);
    put(layout + 4, 3u); put(layout + 6, 4u);
    put(layout + 8, 850u); put(layout + 10, 863u);
    put(layout + 12, 9u); put(layout + 14, 0u);
    put(layout + 16, 224u); put(layout + 18, 136u);
    put(layout + 20, 1u); put(layout + 22, 3u);
    put(layout + 24, 0u); put(layout + 26, 0u);
    put(layout + 28, 11u); put(layout + 30, 4u);
    put(layout + 32, 0u); put(layout + 34, 66u);
    put(layout + 36, 12u); put(layout + 38, 4u);
    put(layout + 40, 0u); put(layout + 42, 66u);
    put(layout + 44, 11u); put(layout + 46, 4u);
    put(layout + 48, 4u); put(layout + 50, 65u);
    put(layout + 52, 15u); put(layout + 54, 4u);
    put(layout + 56, (unsigned short)-1); put(layout + 58, 65u);
    put(layout + 60, 12u); put(layout + 62, 4u);
    put(layout + 64, (unsigned short)-4); put(layout + 66, 65u);
    put(layout + 68, 11u); put(layout + 70, 4u);
    put(layout + 72, (unsigned short)-1); put(layout + 74, 76u);
    put(layout + 76, 0u); put(layout + 78, 0u);
    put(layout + 84, 12u); put(layout + 86, 4u);
    put(layout + 88, 1u); put(layout + 90, 76u);
    put(layout + 76, 15u); put(layout + 78, 4u);
    put(layout + 80, 0u); put(layout + 82, 77u);
    put(layout + 92, 11u); put(layout + 94, 4u);
    put(layout + 96, (unsigned short)-3); put(layout + 98, 94u);
    put(layout + 100, 15u); put(layout + 102, 4u);
    put(layout + 104, 1u); put(layout + 106, 94u);
    put(layout + 108, 12u); put(layout + 110, 4u);
    put(layout + 112, 2u); put(layout + 114, 94u);
    put(layout + 116, 11u); put(layout + 118, 4u);
    put(layout + 120, (unsigned short)-4); put(layout + 122, 126u);
    put(layout + 124, 15u); put(layout + 126, 4u);
    put(layout + 128, 0u); put(layout + 130, 127u);
    put(layout + 132, 12u); put(layout + 134, 4u);
    put(layout + 136, 0u); put(layout + 138, 126u);
}

static void make_amiga_object_layout(unsigned char layout[556])
{
    memset(layout, 0, 556u);
    put16_be(layout, 0xfc0du);
    put16_be(layout + 2, 1u);
    put16_be(layout + 4, 2500u);
    put16_be(layout + 6, 2567u);
    /* F0635 type 0 centers a bitmap on the C2500 zone anchor. */
    put16_be(layout + 8, 0u);
    put16_be(layout + 10, 4u);
    put16_be(layout + 12, 112u);
    put16_be(layout + 14, 68u);
}

static void make_wall_text_fixture(CSB_V1_RuntimeProfile *runtime,
                                   CSB_V1_DungeonData *dungeon,
                                   unsigned char raw[128], int cell)
{
    unsigned short text_thing = (unsigned short)((cell << 14) | (2 << 10));
    memset(raw, 0, 128);
    memset(dungeon, 0, sizeof(*dungeon));
    csb_v1_runtime_init(runtime, NULL);
    dungeon->level_count = 1;
    dungeon->level_widths[0] = 3;
    dungeon->level_heights[0] = 3;
    dungeon->square_bytes = 1;
    dungeon->raw_data = raw;
    dungeon->raw_size = 128;
    dungeon->square_first_thing_base = 66;
    dungeon->square_first_thing_count = 1;
    dungeon->thing_data_bases[2] = 68;
    dungeon->thing_type_counts[2] = 1;
    dungeon->text_data_base = 96;
    dungeon->text_word_count = 3;
    raw[1] = 0x10; /* (0,1): wall plus source Thing list. */
    put16(raw + 60, 0);
    put16(raw + 66, text_thing);
    put16(raw + 68, 0xfffe);
    put16(raw + 70, 1); /* Atari visible bit, text offset zero. */
    put16(raw + 96, (unsigned short)((14 << 10) | (17 << 5) | 0));
    put16(raw + 98, (unsigned short)((2 << 10) | (11 << 5) | 4));
    put16(raw + 100, (unsigned short)((31 << 10) | (31 << 5) | 31));
    runtime->dungeon_handle = dungeon;
    runtime->current_level = 0;
    runtime->party_dir = 0;
    runtime->variant_id = CSB_V1_VARIANT_ST21_EN;
}

static int test_f31j_glyph(void *context, uint8_t lead, uint8_t trail,
                           uint8_t glyph[32])
{
    (void)context;
    if (!((lead == 0x82u && (trail == 0xa0u || trail == 0xa2u)) ||
          (lead == 0xeau && trail == 0xa1u) ||
          (lead == 'A' && trail == 0u))) return 0;
    memset(glyph, 0, 32u);
    glyph[0] = 0x80u;
    glyph[31] = 0x01u;
    return 1;
}

static void test_f31j_mixed_label(void)
{
    uint8_t pixels[64 * 32];
    const uint8_t mixed[] = {'A', 0x82, 0xa0, '|', 0x1b, 'A', 0};
    const uint8_t truncated[] = {'A', 0x82, 0};
    const uint8_t missing[] = {'A', 0x82, 0xa4, 0};
    memset(pixels, 7, sizeof(pixels));
    check(csb_v1_f31j_japanese_label_raster(mixed, sizeof(mixed),
        test_f31j_glyph, NULL, pixels, 64u, 64, 32, 32, 3, 1, 4, 0),
        "F31J mixed label accepts ANK, SJIS and zero-width controls");
    check(pixels[3 * 64 + 16] == 4 && pixels[3 * 64 + 24] == 4 &&
          pixels[3 * 64 + 40] == 4 && pixels[3 * 64 + 17] == 0 &&
          pixels[3 * 64 + 48] == 7 && pixels[18 * 64 + 39] == 4,
          "F31J mixed label uses 8/16/8 widths and opaque native colors");
    memset(pixels, 7, sizeof(pixels));
    check(!csb_v1_f31j_japanese_label_raster(truncated, sizeof(truncated),
        test_f31j_glyph, NULL, pixels, 64u, 64, 32, 0, 0, 0, 4, 0) &&
          pixels[0] == 7, "F31J truncated label remains unchanged");
    check(!csb_v1_f31j_japanese_label_raster(missing, sizeof(missing),
        test_f31j_glyph, NULL, pixels, 64u, 64, 32, 0, 0, 0, 4, 0) &&
          pixels[0] == 7, "F31J missing glyph remains unchanged");
}

static void test_f31j_scroll_label_viewport(void)
{
    static uint8_t screen[320 * 200];
    uint8_t text[31];
    for (size_t i = 0; i < 15; ++i) {
        text[2 * i] = 0x82u;
        text[2 * i + 1] = 0xa0u;
    }
    text[30] = 0;
    memset(screen, 7, sizeof(screen));
    check(csb_v1_f31j_scroll_label_raster(text, sizeof(text),
        test_f31j_glyph, NULL, screen, 320, 320, 200, 0, 33, 163, 30) &&
        screen[(33 + 15) * 320 + 43] == 0 &&
        screen[(33 + 15) * 320 + 223] == 15 &&
        screen[(33 + 15) * 320 + 224] == 7 &&
        screen[(33 + 30) * 320 + 282] == 7,
        "F31J scroll glyphs clip at the viewport rather than painting the HUD");
    memset(screen, 7, sizeof(screen));
    check(!csb_v1_f31j_scroll_label_raster(text, sizeof(text),
        test_f31j_glyph, NULL, screen, 320, 320, 200, 100, 33, 163, 30) &&
        screen[(33 + 15) * 320 + 143] == 7,
        "F31J scroll rejects a viewport outside the screen");
}


static void test_f31j_egb_inscription(void)
{
    test_f31j_mixed_label();
    test_f31j_scroll_label_viewport();
    uint8_t pixels[64 * 64];
    const uint8_t text[] = {0x82, 0xa0, 0x82, 0xa2, '\n', 0x82, 0xa0, 0};
    const uint8_t invalid[] = {0x82, 0xa0, 0x82, 0};
    const uint8_t mixed[] = {0x82, 0xa0, 'A', 0};
    int x[4] = {32, 32, 32, 32}, y[4] = {20, 40, 50, 60};
    memset(pixels, 7, sizeof(pixels));
    check(csb_v1_f31j_inscription_raster(text, sizeof(text), 94, x, y,
        test_f31j_glyph, NULL, NULL, 0u, pixels, 64u, 64, 64),
        "F31J EGB raster accepts complete Japanese lines");
    check(pixels[5 * 64 + 16] == 2 && pixels[5 * 64 + 32] == 2 &&
          pixels[6 * 64 + 17] == 15 && pixels[6 * 64 + 18] == 7 &&
          pixels[20 * 64 + 31] == 2 && pixels[25 * 64 + 24] == 2,
          "F31J F0107 shadow, foreground and transparent background");
    memset(pixels, 7, sizeof(pixels));
    check(!csb_v1_f31j_inscription_raster(invalid, sizeof(invalid), 94, x, y,
        test_f31j_glyph, NULL, NULL, 0u, pixels, 64u, 64, 64) && pixels[5 * 64 + 24] == 7,
        "F31J truncated glyph leaves viewport unchanged");
    check(csb_v1_f31j_inscription_raster(mixed, sizeof(mixed), 94, x, y,
        test_f31j_glyph, NULL, NULL, 0u, pixels, 64u, 64, 64) &&
          pixels[5 * 64 + 20] == 2 && pixels[5 * 64 + 36] == 2,
        "F31J mixed Japanese and ANK use 16- and 8-pixel glyphs");
    {
        uint8_t font[768] = {0};
        const uint8_t ascii[] = {'A', 'B', 0};
        font['A'] = 0x10u; /* M653 row zero, character A, bit 3. */
        memset(pixels, 7, sizeof(pixels));
        check(csb_v1_f31j_inscription_raster(ascii, sizeof(ascii), 94, x, y,
            NULL, NULL, font, sizeof(font), pixels, 64u, 64, 64) &&
              pixels[16 * 64 + 26] == 2 && pixels[16 * 64 + 27] == 13,
            "F31J ASCII rows use native M653 six-pixel cells");
    }
    {
        uint8_t font[768] = {0};
        const uint8_t ascii[] = "A\n\nA";
        const uint8_t japanese[] = {0x82, 0xa0, '\n', '\n', 0x82, 0xa2, 0};
        font['A'] = 0x10u;
        memset(pixels, 7, sizeof(pixels));
        check(csb_v1_f31j_inscription_raster(ascii, sizeof(ascii), 94,
            x, y, NULL, NULL, font, sizeof(font), pixels, 64u, 64, 64) &&
              pixels[16 * 64 + 29] == 2 && pixels[46 * 64 + 29] == 2 &&
              pixels[36 * 64 + 29] == 7,
            "F31J F0107 preserves empty ASCII inscription lines");
        memset(pixels, 7, sizeof(pixels));
        check(csb_v1_f31j_inscription_raster(japanese, sizeof(japanese), 94,
            x, y, test_f31j_glyph, NULL, NULL, 0u, pixels, 64u, 64, 64) &&
              pixels[5 * 64 + 24] == 2 && pixels[35 * 64 + 24] == 2 &&
              pixels[25 * 64 + 24] == 7,
            "F31J F0107 preserves empty Japanese inscription lines");
    }
    {
        uint8_t font[768] = {0};
        const uint8_t four_lines[] = "A\nA\nA\nA";
        font['A'] = 0x10u;
        memset(pixels, 7, sizeof(pixels));
        check(csb_v1_f31j_inscription_raster(four_lines, sizeof(four_lines),
            94, x, y, NULL, NULL, font, sizeof(font), pixels, 64u, 64, 64) &&
              pixels[16 * 64 + 29] == 2 &&
              pixels[36 * 64 + 29] == 2 &&
              pixels[46 * 64 + 29] == 2 &&
              pixels[56 * 64 + 29] == 7,
            "F31J F0107 draws only the first three inscription lines");
    }
    {
        uint8_t font[768] = {0};
        const uint8_t unbroken[] = "ABCDEFGHI";
        font['A'] = font['D'] = font['G'] = 0x10u;
        memset(pixels, 7, sizeof(pixels));
        check(csb_v1_f31j_inscription_raster(unbroken, sizeof(unbroken),
            19, x, y, NULL, NULL, font, sizeof(font), pixels, 64u, 64, 64) &&
            pixels[16 * 64 + 23] == 2 &&
            pixels[36 * 64 + 23] == 2 &&
            pixels[46 * 64 + 23] == 2,
            "F31J F0646 splits unbroken ASCII at the last fitting glyph");
    }
    {
        uint8_t font[768] = {0};
        const uint8_t leading_space[] = " ABCDEFGHI";
        font['A'] = font['D'] = 0x10u;
        memset(pixels, 7, sizeof(pixels));
        check(csb_v1_f31j_inscription_raster(leading_space, sizeof(leading_space),
            19, x, y, NULL, NULL, font, sizeof(font), pixels, 64u, 64, 64) &&
            pixels[16 * 64 + 29] == 7 &&
            pixels[36 * 64 + 23] == 2 &&
            pixels[46 * 64 + 23] == 2,
            "F31J F0646 consumes a leading space as an empty wrapped line");
    }
    {
        /* F31J F0952 uses EGB for EA A1. P31J's embedded G2216
         * pattern must never replace a missing FM Towns glyph. */
        const uint8_t special[] = {0xea, 0xa1, 0};
        memset(pixels, 7, sizeof(pixels));
        check(!csb_v1_f31j_inscription_raster(special, sizeof(special), 94,
                x, y, NULL, NULL, NULL, 0u, pixels, 64u, 64, 64) &&
              pixels[5 * 64 + 24] == 7,
              "F31J F0952 requires its native glyph provider for 7423");
        check(csb_v1_f31j_inscription_raster(special, sizeof(special), 94,
                x, y, test_f31j_glyph, NULL, NULL, 0u, pixels, 64u, 64, 64) &&
              pixels[5 * 64 + 24] == 2 && pixels[5 * 64 + 25] == 7,
              "F31J 7423 uses the supplied native font bits");
    }
    memset(pixels, 7, sizeof(pixels));
    x[0] = 0; y[0] = 0;
    check(csb_v1_f31j_inscription_raster(text, sizeof(text), 94, x, y,
        test_f31j_glyph, NULL, NULL, 0u, pixels, 64u, 64, 64),
        "F31J raster clips glyphs at viewport edge");
}

static void test_f31_front_pile_zones(void)
{
    /* C004 and C738..C741 from the F31 C696 layout graph. */
    unsigned char layout[48] = {0};
    put16(layout, 0xfc0d); put16(layout + 2, 2);
    put16(layout + 4, 4); put16(layout + 6, 4);
    put16(layout + 8, 738); put16(layout + 10, 741);
    put16(layout + 12, 1); put16(layout + 14, 3);
    put16(layout + 20, 9); put16(layout + 22, 4);
    put16(layout + 24, 88); put16(layout + 26, 21);
    put16(layout + 36, 3); put16(layout + 38, 738);
    put16(layout + 40, 111); put16(layout + 42, 135);
    /* C741 needs one more record. */
    {
        unsigned char full[56] = {0};
        memcpy(full, layout, sizeof(layout));
        put16(full + 44, 4); put16(full + 46, 738);
        put16(full + 48, 112); put16(full + 50, 135);
        check(csb_v1_media720_f0638_f31_front_pile_contains(full, 52, 24, 115) == 1 &&
              csb_v1_media720_f0638_f31_front_pile_contains(full, 52, 111, 135) == 1 &&
              csb_v1_media720_f0638_f31_front_pile_contains(full, 52, 112, 115) == 1 &&
              csb_v1_media720_f0638_f31_front_pile_contains(full, 52, 199, 135) == 1 &&
              csb_v1_media720_f0638_f31_front_pile_contains(full, 52, 23, 115) == 0 &&
              csb_v1_media720_f0638_f31_front_pile_contains(full, 52, 200, 135) == 0 &&
              csb_v1_media720_f0638_f31_front_pile_contains(full, 52, 112, 114) == 0,
              "F31 F0638 front pile zones use inclusive C740/C741 edges");
        check(csb_v1_media720_f0638_pile_cell_contains(full, 52, 0, 0, 24, 115) == 1 &&
              csb_v1_media720_f0638_pile_cell_contains(full, 52, 0, 1, 24, 115) == 0 &&
              csb_v1_media720_f0638_pile_cell_contains(full, 52, 0, 0, 112, 135) == 0 &&
              csb_v1_media720_f0638_pile_cell_contains(full, 52, 0, 1, 112, 135) == 1 &&
              csb_v1_media720_f0638_pile_cell_contains(full, 52, 0, 2, 112, 135) == -1,
              "F0377 F0638 selects the actual left or right drop cell");
        {
            unsigned char be[52];
            size_t j;
            for (j = 0; j < sizeof(be); j += 2) {
                be[j] = full[j + 1]; be[j + 1] = full[j];
            }
            check(csb_v1_media720_f0638_front_pile_contains(be, sizeof(be), 1, 24, 115) == 1 &&
                  csb_v1_media720_f0638_front_pile_contains(be, sizeof(be), 1, 199, 135) == 1 &&
                  csb_v1_media720_f0638_front_pile_contains(be, sizeof(be), 1, 200, 135) == 0 &&
                  csb_v1_media720_f0638_front_pile_contains(be, sizeof(be), 0, 24, 115) == -1,
                  "Amiga F0638 reads big-endian C696 and rejects wrong byte order");
        }
        {
            /* Native C739 is 72x26. C742/743 anchor top-left/right
             * at (112,114)/(111,114), immediately above C740/741. */
            unsigned char all[68] = {0};
            memcpy(all, full, 52);
            put16(all + 10, 743);
            put16(all + 28, 9); put16(all + 30, 4);
            put16(all + 32, 72); put16(all + 34, 26);
            put16(all + 52, 4); put16(all + 54, 739);
            put16(all + 56, 112); put16(all + 58, 114);
            put16(all + 60, 3); put16(all + 62, 739);
            put16(all + 64, 111); put16(all + 66, 114);
            check(csb_v1_media720_f0638_pile_cell_contains(all, sizeof(all), 0, 2, 112, 89) == 1 &&
                  csb_v1_media720_f0638_pile_cell_contains(all, sizeof(all), 0, 2, 183, 114) == 1 &&
                  csb_v1_media720_f0638_pile_cell_contains(all, sizeof(all), 0, 3, 40, 89) == 1 &&
                  csb_v1_media720_f0638_pile_cell_contains(all, sizeof(all), 0, 3, 111, 114) == 1 &&
                  csb_v1_media720_f0638_pile_cell_contains(all, sizeof(all), 0, 2, 111, 114) == 0 &&
                  csb_v1_media720_f0638_pile_cell_contains(all, sizeof(all), 0, 3, 111, 115) == 0 &&
                  csb_v1_media720_f0638_pile_cell_contains(all, sizeof(all), 0, 4, 111, 114) == -1,
                  "F0377 F0638 selects the two front-square pile cells");
        }
        put16(full + 46, 4);
        check(csb_v1_media720_f0638_f31_front_pile_contains(full, 52, 112, 115) == -1,
              "F31 F0638 rejects invalid pile parent");
    }
}

static void test_f31_fountain_receipt(void)
{
    CSB_V1_RuntimeProfile runtime;
    CSB_V1_DungeonData dungeon;
    CSB_V1_FmtownsFountainReceipt receipt;
    unsigned char raw[128];
    int owner, other, set = dm1_v1_wall_ornament_coord_set_index_pc34(35);
    int variant;
    for (variant = 0; variant < 2; ++variant) {
        make_wall_text_fixture(&runtime, &dungeon, raw, 2);
        runtime.variant_id = variant ? CSB_V1_VARIANT_FMTOWNS_JA :
                                       CSB_V1_VARIANT_FMTOWNS_EN;
        runtime.party_x = 0;
        runtime.party_y = 2;
        dungeon.thing_data_bases[3] = 72;
        dungeon.thing_type_counts[3] = 1;
        dungeon.map_wall_ornament_count[0] = 1;
        raw[9] = 35; /* F0173 maps local 1 to global fountain 35. */
        put16(raw + 66, (2u << 14) | (3u << 10));
        put16(raw + 72, 0xfffe); put16(raw + 76, 0x1000);
        memset(&receipt, 0, sizeof(receipt));
        csb_v1_fmtowns_fountain_receipt_capture(&receipt, &owner, &runtime,
            set, 14, 61, 54, 136, 81, 37);
        check(receipt.valid &&
              csb_v1_fmtowns_fountain_receipt_contains(&receipt, &owner, &runtime, 81, 37) &&
              csb_v1_fmtowns_fountain_receipt_contains(&receipt, &owner, &runtime, 141, 90) &&
              !csb_v1_fmtowns_fountain_receipt_contains(&receipt, &owner, &runtime, 142, 90) &&
              !csb_v1_fmtowns_fountain_receipt_contains(&receipt, &other, &runtime, 81, 37),
              "F31 F0377 C05 binds the drawn front fountain and exact edges");
        runtime.party_dir = 1;
        check(!csb_v1_fmtowns_fountain_receipt_contains(&receipt, &owner, &runtime, 81, 37),
              "F31 F0377 rejects a stale camera pose");
        runtime.party_dir = 0;
        raw[9] = 4;
        csb_v1_fmtowns_fountain_receipt_capture(&receipt, &owner, &runtime,
            set, 14, 61, 54, 136, 81, 37);
        check(!receipt.valid, "F31 F0377 rejects a different sensor ornament");
        raw[9] = 35;
        csb_v1_fmtowns_fountain_receipt_capture(&receipt, &owner, &runtime,
            set + 1, 14, 61, 54, 136, 81, 37);
        check(!receipt.valid, "F31 F0377 rejects a mismatched coordinate set");
        csb_v1_fmtowns_fountain_receipt_capture(&receipt, &owner, &runtime,
            set, 13, 61, 54, 136, 81, 37);
        check(!receipt.valid, "F31 F0377 ignores side-wall geometry");
    }
}

/* F31 layout696 C1953 has type 0, parent C004 and anchor (171,48).
 * GRAPHICS.DAT item 453 is 8x9. F0110 copies F0791's clipped
 * rectangle to C05, and F0377 tests it with inclusive endpoints. */
static void test_f31_door_button(void)
{
    unsigned char layout[24] = {0};
    put16(layout, 0xfc0d);
    put16(layout + 2, 1);
    put16(layout + 4, 1953);
    put16(layout + 6, 1953);
    put16(layout + 8, 0);
    put16(layout + 10, 4);
    put16(layout + 12, 171);
    put16(layout + 14, 48);
    for (int y = 41; y <= 54; ++y) {
        for (int x = 158; x <= 177; ++x) {
            int expected = x >= 167 && x <= 174 && y >= 43 && y <= 51;
            if (!!csb_v1_fmtowns_f0377_door_button_contains(
                    layout, sizeof(layout), x, y) != expected) {
                check(0, "F31 F0377 C05 matches native C1953 bitmap bounds");
                return;
            }
        }
    }
    {
        unsigned char be[sizeof(layout)];
        for (size_t i = 0; i < sizeof(layout); i += 2) {
            be[i] = layout[i + 1]; be[i + 1] = layout[i];
        }
        check(csb_v1_media720_f0377_door_button_contains(be, sizeof(be), 1, 167, 43) &&
              csb_v1_media720_f0377_door_button_contains(be, sizeof(be), 1, 174, 51) &&
              !csb_v1_media720_f0377_door_button_contains(be, sizeof(be), 1, 160, 44) &&
              !csb_v1_media720_f0377_door_button_contains(be, sizeof(be), 1, 175, 51) &&
              !csb_v1_media720_f0377_door_button_contains(be, sizeof(be), 0, 171, 48),
              "Amiga F0377 C05 uses big-endian C1953 native bounds");
    }
    check(!csb_v1_fmtowns_f0377_door_button_contains(NULL, 0, 171, 48),
          "F31 F0377 rejects missing layout");
    put16(layout + 10, 5);
    check(!csb_v1_fmtowns_f0377_door_button_contains(layout, sizeof(layout), 171, 48),
          "F31 F0377 rejects a different parent");
}

static void test_amiga_wall_knock(void)
{
    unsigned char layout[32] = {0};
    static const unsigned short words[] = {
        0xfc0d, 1, 744, 746, 9, 4, 80, 56, 2, 744, 111, 14, 1, 744, 112, 14
    };
    for (unsigned i = 0; i < sizeof(words) / sizeof(words[0]); ++i) {
        layout[2*i] = (unsigned char)(words[i] >> 8);
        layout[2*i+1] = (unsigned char)words[i];
    }
    check(csb_v1_media720_f0664_wall_knock_kind(layout, sizeof(layout), 1,
              0xc1, 0, 32, 14) == 2 &&
          csb_v1_media720_f0664_wall_knock_kind(layout, sizeof(layout), 1,
              0xc0, 0, 191, 69) == 1 &&
          csb_v1_media720_f0664_wall_knock_kind(layout, sizeof(layout), 1,
              0, 0, 112, 14) == 1 &&
          !csb_v1_media720_f0664_wall_knock_kind(layout, sizeof(layout), 1,
              0xc4, 0, 112, 14) &&
          !csb_v1_media720_f0664_wall_knock_kind(layout, sizeof(layout), 1,
              0xc1, 0, 192, 69) &&
          !csb_v1_media720_f0664_wall_knock_kind(layout, sizeof(layout), 0,
              0xc1, 0, 32, 14),
          "Amiga F0664 native big-endian wall and imaginary-wall zones");
}

static void test_f31_wall_knock(void)
{
    test_amiga_wall_knock();
    unsigned char layout[32] = {0};
    put16(layout, 0xfc0d); put16(layout + 2, 1);
    put16(layout + 4, 744); put16(layout + 6, 746);
    put16(layout + 8, 9); put16(layout + 10, 4);
    put16(layout + 12, 80); put16(layout + 14, 56);
    put16(layout + 16, 2); put16(layout + 18, 744);
    put16(layout + 20, 111); put16(layout + 22, 14);
    put16(layout + 24, 1); put16(layout + 26, 744);
    put16(layout + 28, 112); put16(layout + 30, 14);
    check(csb_v1_fmtowns_f0664_wall_knock_kind(layout, sizeof(layout),
              0xc1, 0, 32, 14) == 2 &&
          csb_v1_fmtowns_f0664_wall_knock_kind(layout, sizeof(layout),
              0xc1, 0, 191, 69) == 2,
          "F31 F0664 imaginary wall at inclusive C745/C746 edges");
    check(csb_v1_fmtowns_f0664_wall_knock_kind(layout, sizeof(layout),
              0x00, 0, 112, 14) == 1 &&
          csb_v1_fmtowns_f0664_wall_knock_kind(layout, sizeof(layout),
              0xc0, 0, 111, 69) == 1 &&
          !csb_v1_fmtowns_f0664_wall_knock_kind(layout, sizeof(layout),
              0xc5, 0, 112, 14) &&
          !csb_v1_fmtowns_f0664_wall_knock_kind(layout, sizeof(layout),
              0xc1, 1, 112, 14) &&
          !csb_v1_fmtowns_f0664_wall_knock_kind(layout, sizeof(layout),
              0x20, 0, 112, 14) &&
          !csb_v1_fmtowns_f0664_wall_knock_kind(layout, sizeof(layout),
              0xc1, 0, 31, 14) &&
          !csb_v1_fmtowns_f0664_wall_knock_kind(layout, sizeof(layout),
              0xc1, 0, 192, 69) &&
          !csb_v1_fmtowns_f0664_wall_knock_kind(layout, sizeof(layout),
              0xc1, 0, 112, 70),
          "F31 F0664 wall classification and click exclusions");
}

static void test_f31_floor_click_boxes(void)
{
    CSB_V1_F31FloorClickBox boxes[4] = {{0}};
    csb_v1_fmtowns_f0115_floor_click_add(&boxes[0], 100, 100, 4, 6);
    /* First object expands to x95..108, y96..106. */
    check(boxes[0].x == 95 && boxes[0].y == 96 &&
          boxes[0].width == 14 && boxes[0].height == 11 &&
          csb_v1_fmtowns_f0377_floor_click_target(boxes, 95, 96) == 0,
          "F31 F0115 expands the first small object click zone");
    csb_v1_fmtowns_f0115_floor_click_add(&boxes[0], 120, 110, 4, 6);
    csb_v1_fmtowns_f0115_floor_click_add(&boxes[2], 106, 100, 20, 20);
    check(csb_v1_fmtowns_f0377_floor_click_target(boxes, 115, 108) == 0 &&
          csb_v1_fmtowns_f0377_floor_click_target(boxes, 125, 119) == 2 &&
          csb_v1_fmtowns_f0377_floor_click_target(boxes, 126, 119) == -1,
          "F31 F0115 unions pile zones and F0377 tests cells in source order");
    csb_v1_fmtowns_f0115_floor_click_add(&boxes[1], -4, -4, 8, 8);
    check(boxes[1].x == -5 && boxes[1].y == -5 &&
          csb_v1_fmtowns_f0377_floor_click_target(boxes, 0, 0) == 1 &&
          csb_v1_fmtowns_f0377_floor_click_target(boxes, -1, 0) == -1,
          "F31 F0115 clips the bitmap before enlarging the click zone");
    /* MEDIA720 covers Amiga and F31. Drawing can publish the right cell
     * first, but F0377 still tests the left cell first in an overlap. */
    memset(boxes, 0, sizeof(boxes));
    csb_v1_fmtowns_f0115_floor_click_add(&boxes[1], 100, 100, 20, 20);
    csb_v1_fmtowns_f0115_floor_click_add(&boxes[0], 110, 110, 4, 6);
    check(csb_v1_fmtowns_f0377_floor_click_target(boxes, 108, 108) == 0 &&
          csb_v1_fmtowns_f0377_floor_click_target(boxes, 116, 115) == 0 &&
          csb_v1_fmtowns_f0377_floor_click_target(boxes, 119, 115) == 1,
          "MEDIA720 expanded click zones use source cell order, not draw order");
}

/* F31 C568 resolves a viewport-relative 9x9 music control. */
static void test_f31_music_button(void)
{
    unsigned char layout[24] = {0};
    CSB_V1_F31InventorySlotRectangle rect;
    put16(layout, 0xfc0d); put16(layout + 2, 1);
    put16(layout + 4, 567); put16(layout + 6, 568);
    put16(layout + 8, 9); put16(layout + 10, 4);
    put16(layout + 12, 9); put16(layout + 14, 9);
    put16(layout + 16, 1); put16(layout + 18, 567);
    put16(layout + 20, 168); put16(layout + 22, 3);
    check(csb_v1_fmtowns_music_button_rectangle(layout, sizeof(layout), &rect) &&
          rect.x == 168 && rect.y == 3 && rect.width == 9 && rect.height == 9,
          "F31 C568 music rectangle");
    put16(layout + 12, 10);
    check(!csb_v1_fmtowns_music_button_rectangle(layout, sizeof(layout), &rect),
          "F31 rejects mismatched music dimensions");
}

static void test_f0379_rest_center(void)
{
    unsigned char layout[8 + 4 * 8] = {0};
    int x, y;
    put16_be(layout, 0xfc0d); put16_be(layout + 2, 1);
    put16_be(layout + 4, 3); put16_be(layout + 6, 6);
    put16_be(layout + 8, 9); put16_be(layout + 12, 224); put16_be(layout + 14, 136);
    put16_be(layout + 16, 1); put16_be(layout + 18, 3);
    put16_be(layout + 24, 1); put16_be(layout + 26, 3);
    put16_be(layout + 32, 10); put16_be(layout + 34, 4);
    check(csb_v1_media720_f0379_rest_text_origin(layout, sizeof(layout), 1, 7, &x, &y)
          && x == 91 && y == 65, "F0379 WAKE UP uses centered C006");
    check(csb_v1_media720_f0379_rest_text_origin(layout, sizeof(layout), 1, 6, &x, &y)
          && x == 94 && y == 65, "F0379 even text width uses source rounding");
    check(csb_v1_media720_f0379_rest_japanese_origin(layout, sizeof(layout), 1, &x, &y)
          && x == 84 && y == 60, "F0379 Japanese text uses 56x16 source metrics");
    check(!csb_v1_media720_f0379_rest_text_origin(layout, sizeof(layout)-1, 1, 7, &x, &y),
          "F0379 rejects truncated layout");
}

static void test_f31j_wrapping_with_original_font(void)
{
    const char *root = getenv("FIRESTAFF_CSB_FMTOWNS_GAME_DATA_DIR");
    const char *home = getenv("HOME");
    char path[4096];
    FILE *file;
    uint8_t font[768], *graphics;
    uint8_t actual[64 * 64], expected[64 * 64];
    const uint8_t wrapped[] = " ABCDEF", plain[] = "ABCDEF";
    const int x[4] = {32, 32, 32, 32};
    const int y[4] = {20, 40, 60, 80}, shifted[4] = {40, 60, 80, 100};
    CSB_V1_FmtownsItemDecodeReceipt receipt;
    long length;
    if (root && *root)
        snprintf(path, sizeof(path), "%s/CJDATA/GRAPHICS.DAT", root);
    else if (home)
        snprintf(path, sizeof(path), "%s/.firestaff/data/csb/fmtowns_iso/CJDATA/GRAPHICS.DAT", home);
    else return;
    file = fopen(path, "rb");
    if (!file) { puts("SKIP: original F31J graphics unavailable"); return; }
    if (fseek(file, 0, SEEK_END) || (length = ftell(file)) <= 0 ||
        fseek(file, 0, SEEK_SET)) {
        fclose(file); check(0, "F31J original graphics length"); return;
    }
    graphics = malloc((size_t)length);
    if (!graphics) { fclose(file); check(0, "F31J graphics allocation"); return; }
    if (fread(graphics, 1, (size_t)length, file) != (size_t)length) {
        fclose(file); free(graphics); check(0, "F31J graphics read"); return;
    }
    fclose(file);
    if (!csb_v1_fmtowns_graphics_copy_raw_item(graphics, (size_t)length,
            695u, font, sizeof(font), &receipt) || !receipt.valid ||
            receipt.stream_byte_count != sizeof(font)) {
        free(graphics); check(0, "F31J original M653 font"); return;
    }
    free(graphics);
    memset(actual, 7, sizeof(actual));
    memset(expected, 7, sizeof(expected));
    check(csb_v1_f31j_inscription_raster(wrapped, sizeof(wrapped), 19,
              x, y, NULL, NULL, font, sizeof(font), actual, 64u, 64, 64) &&
          csb_v1_f31j_inscription_raster(plain, sizeof(plain), 19,
              x, shifted, NULL, NULL, font, sizeof(font), expected, 64u, 64, 64) &&
          !memcmp(actual, expected, sizeof(actual)),
          "F31J leading-space wrap preserves original M653 glyph pixels on subsequent rows");
}

int main(void)
{
    test_f31j_wrapping_with_original_font();
    {
        /* Minimal C696 records for F31 C017, including a clipped parent. */
        unsigned char layout[44] = {0};
        CSB_V1_F31HandNameGeometry geometry;
        put16(layout, 0xfc0d); put16(layout + 2, 2);
        put16(layout + 4, 1); put16(layout + 6, 2);
        put16(layout + 8, 16); put16(layout + 10, 17);
        put16(layout + 12, 9); put16(layout + 14, 0);
        put16(layout + 16, 320); put16(layout + 18, 200);
        put16(layout + 20, 1); put16(layout + 22, 1);
        put16(layout + 28, 9); put16(layout + 30, 2);
        put16(layout + 32, 87); put16(layout + 34, 6);
        put16(layout + 36, 1); put16(layout + 38, 16);
        put16(layout + 40, 233); put16(layout + 42, 33);
        check(csb_v1_media720_f31_hand_name_geometry(layout, sizeof(layout),
                  0, &geometry) && geometry.x == 233 && geometry.clear_y == 33 &&
              geometry.clear_width == 87 && geometry.clear_height == 6 &&
              geometry.japanese_y == 23, "F31J C017 clipped text baseline");
        put16(layout + 38, 2);
        check(!csb_v1_media720_f31_hand_name_geometry(layout, sizeof(layout),
                  0, &geometry), "F31J C017 rejects an unrelated parent");
    }
    test_f0379_rest_center();
    test_f31_music_button();
    test_f31_floor_click_boxes();
    test_f31_wall_knock();
    test_f31_door_button();
    {
        /* C696 status/name and inventory portrait anchors for champion 3. */
        unsigned char layout[8 + 33 * 8] = {0};
        CSB_V1_Media720DamageGeometry g;
        put16_be(layout, 0xfc0d); put16_be(layout + 2, 1);
        put16_be(layout + 4, 150); put16_be(layout + 6, 182);
        #define DAMAGE_REC(id,t,p,a,b) do { \
            unsigned char *q = layout + 8 + ((id) - 150) * 8; \
            put16_be(q,t); put16_be(q+2,p); put16_be(q+4,a); put16_be(q+6,b); \
        } while (0)
        DAMAGE_REC(150,9,0,67,29);
        DAMAGE_REC(154,1,150,207,0);
        DAMAGE_REC(158,9,154,43,7);
        DAMAGE_REC(162,1,158,0,0);
        DAMAGE_REC(170,10,162,0,0);
        DAMAGE_REC(174,9,154,32,29);
        DAMAGE_REC(178,1,174,7,0);
        DAMAGE_REC(182,10,178,0,0);
        #undef DAMAGE_REC
        check(csb_v1_media720_f0623_damage_geometry(
                  layout, sizeof(layout), 1, 3, -1, 1, &g) &&
              g.x == 207 && g.y == 0 && g.source_x == 1 &&
              g.width == 43 && g.height == 7 && g.text_x == 226 && g.text_y == 1,
              "F0623 clips the small damage surface to the native name zone");
        check(csb_v1_media720_f0623_damage_geometry(
                  layout, sizeof(layout), 1, 3, 3, 3, &g) &&
              g.x == 214 && g.y == 0 && g.source_x == 0 &&
              g.width == 32 && g.height == 29 && g.text_x == 221 && g.text_y == 12,
              "F0623 centers inventory damage in the native portrait zone");
        check(!csb_v1_media720_f0623_damage_geometry(
                  layout, sizeof(layout) - 1, 1, 3, 3, 3, &g) &&
              !csb_v1_media720_f0623_damage_geometry(
                  layout, sizeof(layout), 1, 3, 3, 0, &g),
              "F0623 rejects truncated layouts and empty damage");
    }
    {
        /* Native A31/A35 C696 C150..C206 bar hierarchy. */
        unsigned char layout[8 + 57 * 8] = {0};
        unsigned char *r = layout + 8;
        int x, y, w, h, filled;
        put16_be(layout, 0xfc0d); put16_be(layout + 2, 1);
        put16_be(layout + 4, 150); put16_be(layout + 6, 206);
        #define BAR_REC(id,t,p,a,b) do { \
            unsigned char *q = r + ((id) - 150) * 8; \
            put16_be(q,t); put16_be(q+2,p); put16_be(q+4,a); put16_be(q+6,b); \
        } while (0)
        BAR_REC(150,9,0,67,29);
        BAR_REC(154,1,150,207,0);
        BAR_REC(186,9,154,24,29);
        BAR_REC(190,1,186,43,0);
        BAR_REC(194,9,190,4,25);
        BAR_REC(198,7,194,5,26);
        BAR_REC(202,7,194,12,26);
        BAR_REC(206,7,194,19,26);
        #undef BAR_REC
        check(csb_v1_media720_f0287_bar(layout, sizeof(layout), 1,
                  3, 0, 50, 100, &x, &y, &w, &h, &filled) &&
              x == 253 && y == 2 && w == 4 && h == 25 && filled == 12,
              "F0287 resolves native bottom-centered half bar");
        check(csb_v1_media720_f0287_bar(layout, sizeof(layout), 1,
                  3, 1, 1, 1000, &x, &y, &w, &h, &filled) &&
              x == 260 && filled == 1, "F0287 minimum nonzero bar");
        check(csb_v1_media720_f0287_bar(layout, sizeof(layout), 1,
                  3, 2, 0, 100, &x, &y, &w, &h, &filled) &&
              x == 267 && filled == 0, "F0287 empty bar");
        check(csb_v1_media720_f0287_bar(layout, sizeof(layout), 1,
                  3, 2, 101, 100, &x, &y, &w, &h, &filled) &&
              filled == 25, "F0287 over maximum is full");
        check(!csb_v1_media720_f0287_bar(layout, sizeof(layout) - 1, 1,
                  3, 2, 1, 100, &x, &y, &w, &h, &filled),
              "F0287 rejects truncated layout");
    }
    test_f31_front_pile_zones();
    test_f31_fountain_receipt();
    test_f31j_egb_inscription();
    {
        /* Three C696 text anchors, including the historical C551/C552 order. */
        const uint8_t layout[] = {
            0x0d, 0xfc, 1, 0, 0x26, 2, 0x28, 2,
            1, 0, 4, 0, 55, 0, 120, 0,
            1, 0, 4, 0, 55, 0, 128, 0,
            1, 0, 4, 0, 55, 0, 135, 0
        };
        int x = 0, y = 0;
        check(csb_v1_media720_f0290_value_origin(
                  layout, sizeof(layout), 0, 1, &x, &y) &&
              x == 55 && y == 128,
              "F0290 resolves C551 stamina text baseline");
        check(csb_v1_media720_f0290_value_origin(
                  layout, sizeof(layout), 0, 2, &x, &y) &&
              x == 55 && y == 135,
              "F0290 resolves C552 mana text baseline");
        /* C550..552 are right/bottom anchored in both F31 editions.
         * C550=(95,116) resolves 41x5 at (55,112). */
        {
            uint8_t right[sizeof(layout)];
            memcpy(right, layout, sizeof(right));
            right[8] = 3; right[12] = 95; right[14] = 116;
            check(csb_v1_media720_f0290_value_origin(
                      right, sizeof(right), 0, 0, &x, &y) &&
                  x == 55 && y == 112, "F0290 right-anchored value");
        }
        check(!csb_v1_media720_f0290_value_origin(
                  layout, sizeof(layout), 0, 3, &x, &y),
              "F0290 rejects invalid value index");
    }
    CSB_V1_InscriptionPresentationPlan plan;
    unsigned char layout[52] = { 0x0d, 0xfc, 1, 0, 0xe8, 3, 0xeb, 3 };
    int x[4] = { 0, 0, 0, 0 };
    int y[4] = { 0, 0, 0, 0 };
    int i;
    int shift_x, shift_y;
    CSB_V1_RuntimeProfile runtime;
    CSB_V1_DungeonData dungeon;
    CSB_V1_WallAspectInscriptionReceipt receipt;
    unsigned char raw[128];
    unsigned char inventory_layout[260] = { 0 };
    unsigned char pit_layout[140], pit_layout_be[140];
    unsigned char amiga_object_layout[556];
    CSB_V1_F31InventorySlotRectangle rectangles[30];
    int pit_x = -1, pit_y = -1;
    int object_x = -1, object_y = -1;
    {
        const unsigned char packed[] = {
            'A', 0x1b, 'I', 'C', 'E', 'C', 'I', 'C', /* 1b,82,42,82 */
            'J', 'C', 0x81, 0 /* 92 */
        };
        unsigned char sjis[32], line[32];
        size_t sjis_size = 0u, at = 0u;
        CSB_V1_F31JPrintableSubstringReceipt f0646;
        check(csb_v1_f31j_unpack_f0168_text(
                  packed, sizeof(packed), sjis, sizeof(sjis), &sjis_size) &&
              sjis_size == 5u && sjis[0] == 0x1bu && sjis[1] == 0x82u &&
              sjis[2] == 0x42u && sjis[3] == 0x82u && sjis[4] == 0x92u,
              "F31J F0168 second pass restores source Shift-JIS bytes");
        check(csb_v1_f31j_f0646_printable_substring(
                  sjis, sjis_size + 1u, &at, 33, line, sizeof(line), &f0646) &&
              f0646.valid && f0646.pixel_width == 32 &&
              f0646.japanese_character_count == 2 &&
              f0646.ank_character_count == 0 && at == sjis_size,
              "F31J F0646 measures complete SJIS pairs and zero-width controls");
        {
            unsigned char unbroken[29];
            for (size_t n = 0; n < 14u; ++n) {
                unbroken[n * 2u] = 0x82u;
                unbroken[n * 2u + 1u] = 0xa0u;
            }
            unbroken[28] = 0u;
            at = 0u;
            check(csb_v1_f31j_f0646_printable_substring(
                      unbroken, sizeof(unbroken), &at, 224,
                      line, sizeof(line), &f0646) &&
                  at == 26u && f0646.pixel_width == 208 &&
                  f0646.japanese_character_count == 13 && line[26] == 0u,
                  "F31J F0646 splits unbroken JIS at the last fitting glyph");
            check(csb_v1_f31j_f0646_printable_substring(
                      unbroken, sizeof(unbroken), &at, 224,
                      line, sizeof(line), &f0646) &&
                  at == 28u && f0646.pixel_width == 16 &&
                  f0646.japanese_character_count == 1,
                  "F31J F0646 resumes at the next complete JIS glyph");
        }
        at = 0u;
        check(!csb_v1_f31j_f0646_printable_substring(
                  (const unsigned char *)"\x82", 1u, &at, 40,
                  line, sizeof(line), &f0646),
              "F31J F0646 rejects truncated Shift-JIS instead of inventing a glyph");
    }
    for (i = 0; i < 4; ++i) {
        unsigned char *record = layout + 8 + i * 8;
        record[0] = 7; record[2] = 4;
        record[4] = 112;
        record[6] = (unsigned char)(48 + i * 11);
    }
    layout[8 + 2 * 8 + 6] = 73;
    layout[8 + 3 * 8 + 6] = 85;
    check(csb_v1_inscription_media720_f0635_lines(
              layout, sizeof(layout), 0, x, y) &&
          x[0] == 112 && x[1] == 112 && x[2] == 112 && x[3] == 112 &&
          y[0] == 48 && y[1] == 59 && y[2] == 73 && y[3] == 85,
          "MEDIA720 F0639 ranges publish C1000..C1003 center anchors");
    for (int be = 0; be <= 1; ++be) {
        /* F31 C1500/C1501 have anchors -19 and 243; G379 is 96x9 in F31. COORD.C F0635
         * clips the bitmap, not the anchor, against C004. */
        unsigned char clipped[36] = {0};
        void (*put)(unsigned char *, unsigned short) = be ? put16_be : put16;
        int cx = 0, cy = 0;
        int (*origin)(const uint8_t *, size_t, int, int, int, int, int *, int *) =
            be ? csb_v1_media720_f0635_amiga_floor_ornament_origin
               : csb_v1_fmtowns_media720_floor_ornament_layout_origin;
        put(clipped, 0xfc0d); put(clipped + 2, 2);
        put(clipped + 4, 3); put(clipped + 6, 4);
        put(clipped + 8, 1500); put(clipped + 10, 1501);
        put(clipped + 12, 9); put(clipped + 16, 224); put(clipped + 18, 136);
        put(clipped + 20, 1); put(clipped + 22, 3);
        put(clipped + 28, 0); put(clipped + 30, 4);
        put(clipped + 32, (unsigned short)-19); put(clipped + 34, 69);
        /* Second range's next record is provided separately below. */
        {
            unsigned char both[44] = {0};
            memcpy(both, clipped, sizeof(clipped));
            put(both + 36, 0); put(both + 38, 4);
            put(both + 40, 243); put(both + 42, 69);
            check(origin(
                      both, sizeof(both), 379, 1500, 96, 9, &cx, &cy) &&
                  cx == -67 && cy == 64,
                  "F0635 retains a partially visible left-edge bitmap origin");
            check(origin(
                      both, sizeof(both), 379, 1501, 96, 9, &cx, &cy) &&
                  cx == 195 && cy == 64,
                  "F0635 retains a partially visible right-edge bitmap origin");
            check(!origin(
                      both, sizeof(both), 379, 1500, 16, 8, &cx, &cy),
                  "F0635 rejects a bitmap wholly outside the viewport");
        }
    }
    for (int be = 0; be <= 1; ++be) {
        unsigned char ceiling_layout[36] = {0};
        void (*put)(unsigned char *, unsigned short) = be ? put16_be : put16;
        put(ceiling_layout, 0xfc0d); put(ceiling_layout + 2, 2);
        put(ceiling_layout + 4, 3); put(ceiling_layout + 6, 4);
        put(ceiling_layout + 8, 871); put(ceiling_layout + 10, 871);
        put(ceiling_layout + 12, 9); put(ceiling_layout + 16, 224);
        put(ceiling_layout + 18, 136);
        put(ceiling_layout + 20, 1); put(ceiling_layout + 22, 3);
        put(ceiling_layout + 28, 15); put(ceiling_layout + 30, 4);
        check(csb_v1_media720_f0635_floorpit_origin(
                  ceiling_layout, sizeof(ceiling_layout), be, 871, 170, 4,
                  &pit_x, &pit_y) && pit_x == 27 && pit_y == 0,
              "F0112 C871 centers native D0C ceiling pit");
    }
    for (int be = 0; be <= 1; ++be) {
        unsigned char layout[52] = {0};
        void (*put)(unsigned char *, unsigned short) = be ? put16_be : put16;
        put(layout, 0xfc0d); put(layout + 2, 2);
        put(layout + 4, 3); put(layout + 6, 4);
        put(layout + 8, 870); put(layout + 10, 872);
        put(layout + 12, 9); put(layout + 16, 224); put(layout + 18, 136);
        put(layout + 20, 1); put(layout + 22, 3);
        put(layout + 28, 11); put(layout + 30, 4);
        put(layout + 36, 15); put(layout + 38, 4);
        put(layout + 44, 12); put(layout + 46, 4);
        check(csb_v1_media720_f0635_floorpit_origin(layout, sizeof(layout), be,
                  870, 16, 4, &pit_x, &pit_y) && pit_x == 0 && pit_y == 0,
              "F0112 C870 anchors native left ceiling pit");
        check(csb_v1_media720_f0635_floorpit_origin(layout, sizeof(layout), be,
                  872, 16, 4, &pit_x, &pit_y) && pit_x == 208 && pit_y == 0,
              "F0112 C872 anchors native right ceiling pit");
    }
    for (int be = 0; be <= 1; ++be) {
        unsigned char layout[36] = {0};
        void (*put)(unsigned char *, unsigned short) = be ? put16_be : put16;
        put(layout, 0xfc0d); put(layout + 2, 2);
        put(layout + 4, 3); put(layout + 6, 4);
        put(layout + 8, 868); put(layout + 10, 868);
        put(layout + 12, 9); put(layout + 16, 224); put(layout + 18, 136);
        put(layout + 20, 1); put(layout + 22, 3);
        put(layout + 28, 15); put(layout + 30, 4); put(layout + 34, 8);
        check(csb_v1_media720_f0635_floorpit_origin(layout, sizeof(layout), be,
                  868, 140, 9, &pit_x, &pit_y) && pit_x == 42 && pit_y == 8,
              "F0112 C868 centers native D1C ceiling pit");
    }
    for (int be = 0; be <= 1; ++be) {
        unsigned char layout[52] = {0};
        void (*put)(unsigned char *, unsigned short) = be ? put16_be : put16;
        put(layout, 0xfc0d); put(layout + 2, 2);
        put(layout + 4, 3); put(layout + 6, 4);
        put(layout + 8, 867); put(layout + 10, 869);
        put(layout + 12, 9); put(layout + 16, 224); put(layout + 18, 136);
        put(layout + 20, 1); put(layout + 22, 3);
        put(layout + 28, 11); put(layout + 30, 4); put(layout + 34, 8);
        put(layout + 36, 15); put(layout + 38, 4); put(layout + 42, 8);
        put(layout + 44, 12); put(layout + 46, 4); put(layout + 50, 8);
        check(csb_v1_media720_f0635_floorpit_origin(layout, sizeof(layout), be,
                  867, 52, 9, &pit_x, &pit_y) && pit_x == 0 && pit_y == 8,
              "F0112 C867 anchors native D1L ceiling pit");
        check(csb_v1_media720_f0635_floorpit_origin(layout, sizeof(layout), be,
                  869, 52, 9, &pit_x, &pit_y) && pit_x == 172 && pit_y == 8,
              "F0112 C869 anchors native D1R ceiling pit");
    }
    for (int be = 0; be <= 1; ++be) {
        unsigned char layout[36] = {0};
        void (*put)(unsigned char *, unsigned short) = be ? put16_be : put16;
        put(layout, 0xfc0d); put(layout + 2, 2);
        put(layout + 4, 3); put(layout + 6, 4);
        put(layout + 8, 865); put(layout + 10, 865);
        put(layout + 12, 9); put(layout + 16, 224); put(layout + 18, 136);
        put(layout + 20, 1); put(layout + 22, 3);
        put(layout + 28, 15); put(layout + 30, 4); put(layout + 34, 19);
        check(csb_v1_media720_f0635_floorpit_origin(layout, sizeof(layout), be,
                  865, 90, 5, &pit_x, &pit_y) && pit_x == 67 && pit_y == 19,
              "F0112 C865 centers native D2C ceiling pit");
    }
    for (int be = 0; be <= 1; ++be) {
        unsigned char layout[52] = {0};
        void (*put)(unsigned char *, unsigned short) = be ? put16_be : put16;
        put(layout, 0xfc0d); put(layout + 2, 2);
        put(layout + 4, 3); put(layout + 6, 4);
        put(layout + 8, 864); put(layout + 10, 866);
        put(layout + 12, 9); put(layout + 16, 224); put(layout + 18, 136);
        put(layout + 20, 1); put(layout + 22, 3);
        put(layout + 28, 11); put(layout + 30, 4); put(layout + 34, 19);
        put(layout + 44, 12); put(layout + 46, 4); put(layout + 50, 19);
        check(csb_v1_media720_f0635_floorpit_origin(layout, sizeof(layout), be,
                  864, 70, 5, &pit_x, &pit_y) && pit_x == 0 && pit_y == 19,
              "F0112 C864 places native D2L ceiling pit");
        check(csb_v1_media720_f0635_floorpit_origin(layout, sizeof(layout), be,
                  866, 70, 5, &pit_x, &pit_y) && pit_x == 154 && pit_y == 19,
              "F0112 C866 places native D2R ceiling pit");
    }
    make_floorpit_layout(pit_layout, 0);
    make_floorpit_layout(pit_layout_be, 1);
    {
        /* F0104/F0105 use C705/C706 for F31's D3L/R wall panels.
         * Exercise the same native resolver called by the viewport adapter. */
        unsigned char walls[44] = {0};
        put16(walls, 0xfc0d); put16(walls + 2, 2);
        put16(walls + 4, 3); put16(walls + 6, 4);
        put16(walls + 8, 705); put16(walls + 10, 706);
        put16(walls + 12, 9); put16(walls + 16, 224); put16(walls + 18, 136);
        put16(walls + 20, 1); put16(walls + 22, 3);
        put16(walls + 28, 1); put16(walls + 30, 4); put16(walls + 34, 66);
        put16(walls + 36, 2); put16(walls + 38, 4);
        put16(walls + 40, 223); put16(walls + 42, 66);
        check(csb_v1_fmtowns_media720_floorpit_layout_origin(
                  walls, sizeof(walls), 106, 705, 32, 20, &pit_x, &pit_y) &&
              pit_x == 0 && pit_y == 66, "F31 C705 resolves the D3L wall");
        check(csb_v1_fmtowns_media720_floorpit_layout_origin(
                  walls, sizeof(walls), 105, 706, 32, 20, &pit_x, &pit_y) &&
              pit_x == 192 && pit_y == 66, "F31 C706 resolves the D3R wall");
        check(!csb_v1_fmtowns_media720_floorpit_layout_origin(
                  walls, sizeof(walls), 105, 705, 32, 20, &pit_x, &pit_y),
              "F31 D3 wall graphics cannot be exchanged between zones");
    }
    check(csb_v1_media720_f0635_floorpit_origin(
              pit_layout, sizeof(pit_layout), 0, 850, 22, 10,
              &pit_x, &pit_y) && pit_x == 0 && pit_y == 66,
          "F31 little-endian C696 C850 places native C049 at D3L2 origin");
    check(csb_v1_media720_f0635_floorpit_origin(
              pit_layout, sizeof(pit_layout), 0, 851, 22, 10,
              &pit_x, &pit_y) && pit_x == 202 && pit_y == 66,
          "F31 little-endian C696 C851 right-aligns native C049 for F0105");
    check(csb_v1_media720_f0635_floorpit_origin(
              pit_layout, sizeof(pit_layout), 0, 855, 46, 22,
              &pit_x, &pit_y) && pit_x == -1 && pit_y == 76,
          "F31 little-endian C696 C855 clips native D2L pit at left edge");
    check(csb_v1_media720_f0635_floorpit_origin(
              pit_layout, sizeof(pit_layout), 0, 857, 46, 22,
              &pit_x, &pit_y) && pit_x == 179 && pit_y == 76,
          "F31 little-endian C696 C857 right-aligns native D2R pit");
    check(csb_v1_media720_f0635_floorpit_origin(
              pit_layout, sizeof(pit_layout), 0, 856, 22, 10,
              &pit_x, &pit_y) && pit_x == 101 && pit_y == 77,
          "F31 little-endian C696 C856 centers native D2C pit");
    check(csb_v1_media720_f0635_floorpit_origin(
              pit_layout, sizeof(pit_layout), 0, 858, 22, 10,
              &pit_x, &pit_y) && pit_x == -3 && pit_y == 94,
          "F31 little-endian C696 C858 clips native D1L pit");
    check(csb_v1_media720_f0635_floorpit_origin(
              pit_layout, sizeof(pit_layout), 0, 860, 22, 10,
              &pit_x, &pit_y) && pit_x == 204 && pit_y == 94,
          "F31 little-endian C696 C860 right-aligns native D1R pit");
    check(csb_v1_media720_f0635_floorpit_origin(
              pit_layout, sizeof(pit_layout), 0, 852, 78, 10,
              &pit_x, &pit_y) && pit_x == 4 && pit_y == 65,
          "F31 C696 C852 places native D3L pit");
    check(csb_v1_media720_f0635_floorpit_origin(
              pit_layout, sizeof(pit_layout), 0, 853, 64, 10,
              &pit_x, &pit_y) && pit_x == 79 && pit_y == 65,
          "F31 C696 C853 centers native D3C pit");
    check(csb_v1_media720_f0635_floorpit_origin(
              pit_layout, sizeof(pit_layout), 0, 854, 78, 10,
              &pit_x, &pit_y) && pit_x == 142 && pit_y == 65,
          "F31 C696 C854 right-aligns native D3R pit");
    check(csb_v1_media720_f0635_floorpit_origin(
              pit_layout, sizeof(pit_layout), 0, 859, 139, 24,
              &pit_x, &pit_y) && pit_x == 43 && pit_y == 94,
          "F31 C696 C859 centers native D1C pit");
    check(csb_v1_media720_f0635_floorpit_origin(
              pit_layout, sizeof(pit_layout), 0, 861, 24, 10,
              &pit_x, &pit_y) && pit_x == -4 && pit_y == 126,
          "F31 C696 C861 places native D0L pit");
    check(csb_v1_media720_f0635_floorpit_origin(
              pit_layout, sizeof(pit_layout), 0, 862, 170, 9,
              &pit_x, &pit_y) && pit_x == 27 && pit_y == 127,
          "F31 C696 C862 centers native D0C pit");
    check(csb_v1_media720_f0635_floorpit_origin(
              pit_layout, sizeof(pit_layout), 0, 863, 24, 10,
              &pit_x, &pit_y) && pit_x == 200 && pit_y == 126,
          "F31 C696 C863 right-aligns native D0R pit");
    check(csb_v1_media720_f0635_amiga_floorpit_origin(
              pit_layout_be, sizeof(pit_layout_be), 850, 22, 10,
              &pit_x, &pit_y) && pit_x == 0 && pit_y == 66,
          "Amiga C696 C850 keeps its big-endian D3L2 placement");
    check(csb_v1_media720_f0635_amiga_floorpit_origin(
              pit_layout_be, sizeof(pit_layout_be), 851, 22, 10,
              &pit_x, &pit_y) && pit_x == 202 && pit_y == 66,
          "Amiga C696 C851 keeps its big-endian F0105 placement");
    make_amiga_object_layout(amiga_object_layout);
    check(csb_v1_media720_f0635_amiga_object_origin(
              amiga_object_layout, sizeof(amiga_object_layout), 2500,
              20, 10, 3, -2, &object_x, &object_y) &&
          object_x == 105 && object_y == 61,
          "Amiga MEDIA720 C2500 resolves big-endian C696 anchor and pile shift");
    check(!csb_v1_media720_f0635_object_origin(
              amiga_object_layout, sizeof(amiga_object_layout), 2500,
              20, 10, 3, -2, &object_x, &object_y),
          "Amiga C2500 geometry rejects little-endian F31 interpretation");
    put16(inventory_layout, 0xfc0d);
    put16(inventory_layout + 2, 2);
    put16(inventory_layout + 4, 105); put16(inventory_layout + 6, 105);
    put16(inventory_layout + 8, 507); put16(inventory_layout + 10, 536);
    put16(inventory_layout + 12, 9); put16(inventory_layout + 14, 4);
    put16(inventory_layout + 16, 16); put16(inventory_layout + 18, 16);
    for (i = 0; i < 30; ++i) {
        unsigned char *record = inventory_layout + 20 + i * 8;
        put16(record, 1); put16(record + 2, 105);
        put16(record + 4, (unsigned short)(6 + i));
        put16(record + 6, (unsigned short)(16 + i));
    }
    check(csb_v1_media720_f0635_f31_inventory_rectangles(
              inventory_layout, sizeof(inventory_layout), 0, rectangles) &&
          rectangles[0].x == 6 && rectangles[0].y == 16 &&
          rectangles[29].x == 35 && rectangles[29].y == 45 &&
          rectangles[0].width == 16 && rectangles[29].height == 16,
          "F0639/F0635 parser resolves C507..C536 through C105");
    inventory_layout[22] = 104;
    check(!csb_v1_media720_f0635_f31_inventory_rectangles(
              inventory_layout, sizeof(inventory_layout), 0, rectangles),
          "F31 pointer parser rejects a non-C105 child instead of borrowing geometry");
    check(csb_v1_inscription_presentation_plan(CSB_V1_VARIANT_ST21_EN, &plan) &&
          plan.font_graphic == 120u && plan.fixed_geometry &&
          plan.line_y[0] == 48 && plan.line_y[3] == 86,
          "Atari MEDIA020 owns authentic M648 and G0203 geometry");
    check(csb_v1_inscription_presentation_plan(CSB_V1_VARIANT_AMIGA35_EN, &plan) &&
          plan.font_graphic == 258u && !plan.fixed_geometry,
          "Amiga MEDIA720 owns authentic M648 and F0635 geometry");
    check(csb_v1_inscription_presentation_plan(CSB_V1_VARIANT_FMTOWNS_EN, &plan) &&
          plan.font_graphic == 258u && !plan.fixed_geometry,
          "FM Towns English owns authentic MEDIA720 M648");
    check(!csb_v1_inscription_presentation_plan(CSB_V1_VARIANT_FMTOWNS_JA, &plan) &&
          !plan.valid,
          "FM Towns Japanese fails closed instead of borrowing M648");
    check(csb_v1_unreadable_inscription_shift(0, 1, 37, &shift_x, &shift_y) &&
          shift_x == 37 && shift_y == 5,
          "D3 side one-line plaque uses raster-width X and G0204 row zero");
    check(csb_v1_unreadable_inscription_shift(4, 3, 41, &shift_x, &shift_y) &&
          shift_x == 41 && shift_y == 20,
          "D3 front three-line plaque uses G0190 increment one");
    check(csb_v1_unreadable_inscription_shift(7, 2, 53, &shift_x, &shift_y) &&
          shift_x == 53 && shift_y == 12,
          "D2 side two-line plaque uses G0190 increment two");
    check(csb_v1_unreadable_inscription_shift(9, 3, 59, &shift_x, &shift_y) &&
          shift_x == 59 && shift_y == 27,
          "D2 front three-line plaque uses G0190 increment three");
    check(csb_v1_unreadable_inscription_shift(12, 2, 61, &shift_x, &shift_y) &&
          shift_x == 61 && shift_y == 22,
          "D1 side/front row uses G0190 increment four");
    check(!csb_v1_unreadable_inscription_shift(
              DM1_V1_VIEW_WALL_D1C_FRONT_PC34, 1, 53, &shift_x, &shift_y) &&
          shift_x == 0 && shift_y == 0,
          "M587 D1C front has no G0190 unreadable plaque entry");
    make_wall_text_fixture(&runtime, &dungeon, raw, 2);
    check(csb_v1_wall_aspect_inscription_receipt(
              &runtime, 0, 1, DM1_V1_VIEW_WALL_D1C_FRONT_PC34, &receipt) &&
          receipt.line_count == 1 && !receipt.unreadable_shift_x_is_raster_width &&
          receipt.unreadable_shift_y == 0,
          "M587 D1C front retains readable text without plaque shift");
    check(!csb_v1_unreadable_inscription_shift(7, 4, 53, &shift_x, &shift_y) &&
          shift_x == 0 && shift_y == 0,
          "four-line plaque does not set MASK0x4000 shifts");
    make_wall_text_fixture(&runtime, &dungeon, raw, 1);
    check(csb_v1_wall_aspect_inscription_receipt(
              &runtime, 0, 1, DM1_V1_VIEW_WALL_D2L_RIGHT_PC34, &receipt) &&
          receipt.wall_cell == 1 && receipt.line_count == 1 &&
          receipt.unreadable_shift_x_is_raster_width &&
          receipt.unreadable_shift_y == 5,
          "F0172 right-face C02 feeds the existing D2L F0107 plaque pass");
    check(!csb_v1_wall_aspect_inscription_receipt(
              &runtime, 0, 1, DM1_V1_VIEW_WALL_D2R_LEFT_PC34, &receipt),
          "opposite side view fails closed instead of borrowing the C02 face");
    raw[1] = 0xd0u; /* closed fake wall with the same visible text */
    check(csb_v1_wall_aspect_inscription_receipt(
              &runtime, 0, 1, DM1_V1_VIEW_WALL_D2L_RIGHT_PC34, &receipt),
          "F0172 processes explicit text on closed fake walls");
    raw[1] = 0xd4u; /* open fake wall becomes corridor */
    check(!csb_v1_wall_aspect_inscription_receipt(
              &runtime, 0, 1, DM1_V1_VIEW_WALL_D2L_RIGHT_PC34, &receipt),
          "F0172 open fake walls have no wall inscription");
    raw[1] = 0x10u;
    /* F0172 BUG0_76 keeps one G0290 text pointer per wall square.
     * A later visible C02 supplies the text for every marked face. */
    put16(raw + 68, (unsigned short)((2u << 14) | (2u << 10) | 1u));
    dungeon.thing_type_counts[2] = 2;
    put16(raw + 72, 0xfffeu);
    put16(raw + 74, 1u);
    check(csb_v1_wall_aspect_inscription_receipt(
              &runtime, 0, 1, DM1_V1_VIEW_WALL_D2L_RIGHT_PC34, &receipt) &&
          receipt.selected_text_thing == ((2u << 14) | (2u << 10) | 1u),
          "F0172 later visible text supplies G0290 for the earlier face");
    put16(raw + 74, 0u); /* Invisible text must not replace G0290. */
    check(csb_v1_wall_aspect_inscription_receipt(
              &runtime, 0, 1, DM1_V1_VIEW_WALL_D2L_RIGHT_PC34, &receipt) &&
          receipt.selected_text_thing == ((1u << 14) | (2u << 10)),
          "invisible text does not replace the G0290 pointer");
    /* A visible C02 with an immediate terminator still replaces G0290.
     * The previous text must not be repeated on the marked faces. */
    {
        CSB_V1_VisibleInscriptionReceipt front;
        make_wall_text_fixture(&runtime, &dungeon, raw, 2);
        runtime.party_x = 0;
        runtime.party_y = 2;
        put16(raw + 68, (unsigned short)((1u << 14) | (2u << 10) | 1u));
        dungeon.thing_type_counts[2] = 2;
        put16(raw + 72, 0xfffeu);
        put16(raw + 74, 9u); /* visible, text word offset one */
        put16(raw + 98, (unsigned short)(31u << 10));
        check(csb_v1_visible_front_inscription_receipt(&runtime, &front) &&
              front.selected_text_thing == ((1u << 14) | (2u << 10) | 1u) &&
              front.source_text[0] == '\0',
              "F0172 visible empty C02 replaces earlier front text");
        check(csb_v1_wall_aspect_inscription_receipt(
                  &runtime, 0, 1, DM1_V1_VIEW_WALL_D1C_FRONT_PC34, &receipt) &&
              receipt.selected_text_thing == ((1u << 14) | (2u << 10) | 1u) &&
              receipt.line_count == 1,
              "F0107 empty inscription retains one empty line");
    }
    /* Atari MEDIA020 excludes the back face before publishing G0290. */
    {
        CSB_V1_VisibleInscriptionReceipt front;
        const CSB_V1_VariantId variants[] = {
            CSB_V1_VARIANT_ST20_EN, CSB_V1_VARIANT_ST21_EN
        };
        make_wall_text_fixture(&runtime, &dungeon, raw, 2);
        runtime.party_x = 0;
        runtime.party_y = 2;
        put16(raw + 68, (unsigned short)((2u << 10) | 1u));
        dungeon.thing_type_counts[2] = 2;
        put16(raw + 72, 0xfffeu);
        put16(raw + 74, 1u);
        for (size_t i = 0; i < sizeof(variants) / sizeof(variants[0]); ++i) {
            const unsigned expected = 2u << 14;
            runtime.variant_id = variants[i];
            check(csb_v1_wall_aspect_inscription_receipt(
                      &runtime, 0, 1, DM1_V1_VIEW_WALL_D1C_FRONT_PC34, &receipt) &&
                  receipt.selected_text_thing == (expected | (2u << 10)),
                  "F0172 G0290 obeys edition-specific back-face visibility");
            check(csb_v1_visible_front_inscription_receipt(&runtime, &front) &&
                  front.selected_text_thing == (expected | (2u << 10)),
                  "F0107 front text uses the same edition-specific G0290");
        }
    }
    make_wall_text_fixture(&runtime, &dungeon, raw, 1);
    /* The front M648 overlay is gated by the final F0172 ordinal, not
     * merely by the presence of a visible C02 on the front face. */
    {
        CSB_V1_VisibleInscriptionReceipt front_receipt;
        make_wall_text_fixture(&runtime, &dungeon, raw, 2);
        runtime.party_x = 0;
        runtime.party_y = 2;
        put16(raw + 68, (unsigned short)((2u << 14) | (3u << 10)));
        dungeon.thing_data_bases[3] = 72;
        dungeon.thing_type_counts[3] = 1;
        dungeon.map_wall_ornament_count[0] = 1;
        put16(raw + 72, 0xfffeu);
        put16(raw + 76, 0u);
        check(!csb_v1_visible_front_inscription_receipt(&runtime, &front_receipt),
              "front zero sensor suppresses M648 despite visible text");
        put16(raw + 76, 0x1000u);
        check(!csb_v1_visible_front_inscription_receipt(&runtime, &front_receipt),
              "front ordinary ornament suppresses M648");
        put16(raw + 76, 0x2000u);
        check(csb_v1_visible_front_inscription_receipt(&runtime, &front_receipt) &&
              front_receipt.selected_text_thing == ((2u << 14) | (2u << 10)),
              "front sensor selecting the inscription retains M648 text");
        {
            int lines = 0;
            check(csb_v1_wall_aspect_inscription_ordinal_callback(
                      &runtime, 0, 1, DM1_V1_VIEW_WALL_D1C_FRONT_PC34,
                      &lines) == -1 && lines == 1,
                  "F0107 front sensor inscription dispatches text without a plaque");
        }
    }
    /* A C03 on the opposite face can select the inscription slot even
     * without a C02 on that face. F0172 keeps the square-wide G0290. */
    {
        int lines = 0;
        make_wall_text_fixture(&runtime, &dungeon, raw, 1);
        put16(raw + 68, (unsigned short)((2u << 14) | (3u << 10)));
        dungeon.thing_data_bases[3] = 72;
        dungeon.thing_type_counts[3] = 1;
        dungeon.map_wall_ornament_count[0] = 1;
        put16(raw + 72, 0xfffeu);
        put16(raw + 76, 0x2000u);
        check(csb_v1_wall_aspect_inscription_receipt(
                  &runtime, 0, 1, DM1_V1_VIEW_WALL_D1C_FRONT_PC34, &receipt) &&
              receipt.selected_text_thing == ((1u << 14) | (2u << 10)) &&
              receipt.line_count == 1,
              "F0172 cross-face sensor uses the square-wide C02 text");
        check(csb_v1_wall_aspect_inscription_ordinal_callback(
                  &runtime, 0, 1, DM1_V1_VIEW_WALL_D1C_FRONT_PC34,
                  &lines) == -1 && lines == 1,
              "F0107 dispatches readable cross-face sensor inscription");
        put16(raw + 76, 0x1000u);
        check(!csb_v1_wall_aspect_inscription_receipt(
                  &runtime, 0, 1, DM1_V1_VIEW_WALL_D1C_FRONT_PC34, &receipt),
              "ordinary sensor does not borrow text from another face");
        put16(raw + 76, 0x2000u);
        put16(raw + 70, 0u);
        check(!csb_v1_wall_aspect_inscription_receipt(
                  &runtime, 0, 1, DM1_V1_VIEW_WALL_D1C_FRONT_PC34, &receipt),
              "cross-face sensor without visible text has no inscription");
    }
    /* ReDMCSB F0171 random ornaments require the raw wall-side permission
     * bit. F0170 returns a map-local ordinal, which must then resolve through
     * the authenticated G0261 map table before F0107 selects a global M615. */
    raw[1] = 0x04u; /* map (0,1), east wall allows a random ornament */
    raw[9] = 4u;    /* local ornament zero maps to global wall ornament four */
    dungeon.map_wall_ornament_count[0] = 1;
    dungeon.map_random_wall_ornament_count[0] = 1;
    dungeon.map_levels[0] = 1; /* Height differs from the current map index. */
    dungeon.level_offsets[0] = 0;
    dungeon.ornament_random_seed = 60u; /* F0170 right-side result is ordinal one */
    runtime.variant_id = CSB_V1_VARIANT_AMIGA35_EN;
    check(csb_v1_wall_aspect_inscription_ordinal_callback(
              &runtime, 0, 1, DM1_V1_VIEW_WALL_D3L2_RIGHT_PC34,
              &shift_x) == 5 && shift_x == 0,
          "F0171 checks the allowed right wall and maps local ordinal to global M615 index");
    check(csb_v1_wall_aspect_inscription_ordinal_callback(
              &runtime, 0, 1, DM1_V1_VIEW_WALL_D3R2_LEFT_PC34,
              &shift_x) == 0 && shift_x == 0,
          "F0171 does not copy an east-wall ornament onto the opposite face");
    /* F0172 skips random decoration on closed fake walls for all seeds. */
    raw[1] = 0xc8u;
    runtime.party_dir = 3; /* right face is north (bit 3). */
    {
        int generated = 0;
        for (unsigned seed = 0; seed < 256; ++seed) {
            dungeon.ornament_random_seed = seed;
            if (csb_v1_wall_aspect_inscription_ordinal_callback(
                    &runtime, 0, 1, DM1_V1_VIEW_WALL_D3L2_RIGHT_PC34,
                    &shift_x) != 0) ++generated;
        }
        check(generated == 0,
              "F0172 closed fake walls do not generate random ornaments");
    }
    runtime.party_dir = 0;
    raw[1] = 0u;
    check(csb_v1_wall_aspect_inscription_ordinal_callback(
              &runtime, 0, 1, DM1_V1_VIEW_WALL_D3L2_RIGHT_PC34,
              &shift_x) == 0 && shift_x == 0,
          "F0171 emits no random ornament when the raw wall flag is clear");
    /* F0151 supplies a synthetic east-facing wall immediately west of a
     * corridor. F0171 still selects non-alcove ornaments on that wall. */
    make_wall_text_fixture(&runtime, &dungeon, raw, 1);
    raw[1] = 0x20u; /* (0,1) is a corridor. */
    raw[9] = 4u; /* Non-alcove global ornament. */
    dungeon.map_wall_ornament_count[0] = 1;
    dungeon.map_random_wall_ornament_count[0] = 1;
    dungeon.ornament_random_seed = 52u;
    check(csb_v1_wall_aspect_inscription_ordinal_callback(
              &runtime, -1, 1, DM1_V1_VIEW_WALL_D3L2_RIGHT_PC34,
              &shift_x) == 5,
          "F0151 synthetic boundary wall receives its F0171 ornament");
    raw[1] = 0u;
    check(csb_v1_wall_aspect_inscription_ordinal_callback(
              &runtime, -1, 1, DM1_V1_VIEW_WALL_D3L2_RIGHT_PC34,
              &shift_x) == 0,
          "F0151 boundary next to a wall has no random permission");
    raw[1] = 0x20u;
    raw[9] = 1u; /* Alcoves cannot occur outside the map. */
    check(csb_v1_wall_aspect_inscription_ordinal_callback(
              &runtime, -1, 1, DM1_V1_VIEW_WALL_D3L2_RIGHT_PC34,
              &shift_x) == 0,
          "F0171 suppresses a random alcove on a synthetic boundary wall");
    /* F0172's face-matched sensor assignment takes precedence over F0171,
     * even when its explicit C03 ordinal is zero. */
    make_wall_text_fixture(&runtime, &dungeon, raw, 1);
    raw[1] = 0x14u; /* wall-list present plus east-side random permission */
    put16(raw + 66, (unsigned short)((1u << 14) | (3u << 10)));
    put16(raw + 68, 0xfffeu);
    dungeon.thing_data_bases[3] = 72;
    dungeon.thing_type_counts[3] = 1;
    put16(raw + 72, 0xfffeu);
    dungeon.map_random_wall_ornament_count[0] = 1;
    dungeon.map_wall_ornament_count[0] = 0;
    check(csb_v1_wall_aspect_inscription_ordinal_callback(
              &runtime, 0, 1, DM1_V1_VIEW_WALL_D3L2_RIGHT_PC34,
              &shift_x) == 0 && shift_x == 0,
          "F0172 zero-ordinal sensor suppresses an otherwise allowed random ornament");
    /* F0172 processes all matching sensors, so the last assignment wins. */
    dungeon.thing_type_counts[3] = 2;
    dungeon.map_wall_ornament_count[0] = 1;
    raw[9] = 4u;
    put16(raw + 72, (unsigned short)((1u << 14) | (3u << 10) | 1u));
    put16(raw + 76, 0u);
    put16(raw + 80, 0xfffeu);
    put16(raw + 84, 0x1000u);
    check(csb_v1_wall_aspect_inscription_ordinal_callback(
              &runtime, 0, 1, DM1_V1_VIEW_WALL_D3L2_RIGHT_PC34,
              &shift_x) == 5,
          "F0172 later sensor overrides an earlier zero on the same face");
    put16(raw + 76, 0x1000u);
    put16(raw + 84, 0u);
    check(csb_v1_wall_aspect_inscription_ordinal_callback(
              &runtime, 0, 1, DM1_V1_VIEW_WALL_D3L2_RIGHT_PC34,
              &shift_x) == 0,
          "F0172 later zero sensor suppresses an earlier ornament");
    dungeon.thing_type_counts[3] = 1;
    put16(raw + 72, 0xfffeu);
    /* F0172 visits C02 text before C03 sensors. The later sensor owns the
     * face even when the visible text remains available to G0290. */
    make_wall_text_fixture(&runtime, &dungeon, raw, 1);
    put16(raw + 68, (unsigned short)((1u << 14) | (3u << 10)));
    dungeon.thing_data_bases[3] = 72;
    dungeon.thing_type_counts[3] = 1;
    dungeon.map_wall_ornament_count[0] = 1;
    raw[9] = 4u;
    put16(raw + 72, 0xfffeu);
    put16(raw + 76, 0u);
    check(csb_v1_wall_aspect_inscription_ordinal_callback(
              &runtime, 0, 1, DM1_V1_VIEW_WALL_D3L2_RIGHT_PC34,
              &shift_x) == 0 && shift_x == 0,
          "F0172 zero sensor overrides visible text on the same face");
    put16(raw + 76, 0x1000u);
    check(csb_v1_wall_aspect_inscription_ordinal_callback(
              &runtime, 0, 1, DM1_V1_VIEW_WALL_D3L2_RIGHT_PC34,
              &shift_x) == 5 && shift_x == 0,
          "F0172 sensor ornament replaces the visible text plaque");
    put16(raw + 76, 0x2000u); /* Map-local inscription slot after one ornament. */
    check(csb_v1_wall_aspect_inscription_ordinal_callback(
              &runtime, 0, 1, DM1_V1_VIEW_WALL_D3L2_RIGHT_PC34,
              &shift_x) == 1 && shift_x == 1,
          "sensor-selected inscription retains visible text line count for clipping");
    put16(raw + 76, 0x1000u); /* Ordinary wall ornament. */
    check(csb_v1_wall_aspect_inscription_ordinal_callback(
              &runtime, 0, 1, DM1_V1_VIEW_WALL_D3L2_RIGHT_PC34,
              &shift_x) == 5 && shift_x == 0,
          "sensor-selected ordinary ornament does not inherit text clipping");
    /* A sensor on one face must not trigger the square-wide legacy fallback
     * on another face, even when the map has no random ornaments. */
    dungeon.map_wall_ornament_count[0] = 1;
    dungeon.map_random_wall_ornament_count[0] = 0;
    put16(raw + 76, 0x1000u);
    check(csb_v1_wall_aspect_inscription_ordinal_callback(
              &runtime, 0, 1, DM1_V1_VIEW_WALL_D3R2_LEFT_PC34,
              &shift_x) == 0 && shift_x == 0,
          "F0172 leaves an unrelated wall face empty without legacy fallback");
    /* F31J has no G0204 side-plaque clipping in DUNVIEW.C MEDIA061.
     * The front still needs a line count to dispatch its text raster. */
    {
        int lines = -1;
        make_wall_text_fixture(&runtime, &dungeon, raw, 1);
        runtime.variant_id = CSB_V1_VARIANT_FMTOWNS_JA;
        put16(raw + 96, (unsigned short)((29u << 10) | 28u));
        put16(raw + 98, (unsigned short)((29u << 10) | (1u << 5) | 31u));
        check(csb_v1_wall_aspect_inscription_ordinal_callback(
                  &runtime, 0, 1, DM1_V1_VIEW_WALL_D3L2_RIGHT_PC34,
                  &lines) == 1 && lines == 0,
              "F31J side plaque retains full native height");
        put16(raw + 68, (unsigned short)((1u << 14) | (3u << 10)));
        dungeon.thing_data_bases[3] = 72;
        dungeon.thing_type_counts[3] = 1;
        dungeon.map_wall_ornament_count[0] = 1;
        put16(raw + 72, 0xfffeu);
        put16(raw + 76, 0x2000u);
        check(csb_v1_wall_aspect_inscription_ordinal_callback(
                  &runtime, 0, 1, DM1_V1_VIEW_WALL_D3L2_RIGHT_PC34,
                  &lines) == 1 && lines == 0,
              "F31J sensor-selected side plaque retains full native height");
        make_wall_text_fixture(&runtime, &dungeon, raw, 2);
        runtime.variant_id = CSB_V1_VARIANT_FMTOWNS_JA;
        put16(raw + 96, (unsigned short)((29u << 10) | 28u));
        put16(raw + 98, (unsigned short)((29u << 10) | (1u << 5) | 31u));
        check(csb_v1_wall_aspect_inscription_ordinal_callback(
                  &runtime, 0, 1, DM1_V1_VIEW_WALL_D1C_FRONT_PC34,
                  &lines) == -1 && lines > 0,
              "F31J front inscription still dispatches text");
    }
    /* F31J F0107 decodes C02 as a scroll before F0168's second pass.
     * Escape 29 emits lowercase a/b, and code 28 separates the lines. */
    {
        char decoded[16];
        make_wall_text_fixture(&runtime, &dungeon, raw, 1);
        runtime.variant_id = CSB_V1_VARIANT_FMTOWNS_JA;
        put16(raw + 96, (unsigned short)((29u << 10) | (0u << 5) | 28u));
        put16(raw + 98, (unsigned short)((29u << 10) | (1u << 5) | 31u));
        check(csb_v1_runtime_decode_visible_inscription_text_pc34(
                  &runtime, (2u << 10), decoded, sizeof(decoded)) &&
              strcmp(decoded, "a\nb") == 0,
              "F31J F0107 uses scroll separators before Japanese decoding");
    }
    {
        uint8_t glyphs[32];
        size_t size = 0u;
        make_wall_text_fixture(&runtime, &dungeon, raw, 1);
        runtime.variant_id = CSB_V1_VARIANT_FMTOWNS_EN;
        /* A, escape-30/0 (glyph 28), escape-30/6 (glyph 32),
         * escape-29/0 (ASCII a, glyph 97), line break, Z, end. */
        put16(raw + 96, (unsigned short)((0u << 10) | (30u << 5) | 0u));
        put16(raw + 98, (unsigned short)((30u << 10) | (6u << 5) | 29u));
        put16(raw + 100, (unsigned short)((0u << 10) | (28u << 5) | 25u));
        put16(raw + 102, (unsigned short)((31u << 10) | (31u << 5) | 31u));
        dungeon.text_word_count = 4;
        check(csb_v1_m648_decode_glyphs(&runtime, (2u << 10), glyphs,
                  sizeof(glyphs), &size) && size == 7u &&
              glyphs[0] == 0u && glyphs[1] == 28u && glyphs[2] == 32u &&
              glyphs[3] == 'a' && glyphs[4] == 0x80u && glyphs[5] == 25u,
              "F0107 M648 preserves native glyph zero and escaped symbols");
        runtime.party_x = 0;
        runtime.party_y = 2;
        put16(raw + 66, (unsigned short)((2u << 14) | (2u << 10)));
        {
            CSB_V1_VisibleInscriptionReceipt front;
            CSB_V1_WallAspectInscriptionReceipt face;
            check(csb_v1_visible_front_inscription_receipt(&runtime, &front) &&
                  csb_v1_wall_aspect_inscription_receipt(&runtime, 0, 1, 14, &face) &&
                  face.line_count == 2,
                  "F31E native symbols retain front and wall inscription selection");
            raw[1] = 0xd0u;
            check(csb_v1_visible_front_inscription_receipt(&runtime, &front),
                  "F0172 closed fake wall retains front inscription");
            raw[1] = 0xd4u;
            check(!csb_v1_visible_front_inscription_receipt(&runtime, &front),
                  "F0172 open fake wall has no front inscription");
            raw[1] = 0x10u;
        }
        /* The terminator is part of the receipt. */
        check(size == 7u && glyphs[6] == 0x81u,
              "F0168 terminates the native glyph sequence");
    }
    {
        static const CSB_V1_VariantId variants[] = {
            CSB_V1_VARIANT_ST20_EN, CSB_V1_VARIANT_ST21_EN,
            CSB_V1_VARIANT_AMIGA31_EN, CSB_V1_VARIANT_AMIGA31_MULTI,
            CSB_V1_VARIANT_AMIGA35_EN, CSB_V1_VARIANT_AMIGA35_MULTI
        };
        for (size_t i = 0u; i < sizeof(variants) / sizeof(variants[0]); ++i) {
            uint8_t glyphs[32];
            size_t size = 0u;
            CSB_V1_VisibleInscriptionReceipt front;
            CSB_V1_WallAspectInscriptionReceipt face;
            make_wall_text_fixture(&runtime, &dungeon, raw, 1);
            runtime.variant_id = variants[i];
            runtime.party_x = 0;
            runtime.party_y = 2;
            put16(raw + 66, (unsigned short)((2u << 14) | (2u << 10)));
            /* F0168 G0257 escape 30/2 expands THE + space.
             * Escape 30/0 selects native glyph 28, then a line break and A. */
            put16(raw + 96, (unsigned short)((30u << 10) | (2u << 5) | 30u));
            put16(raw + 98, (unsigned short)((0u << 10) | (28u << 5) | 0u));
            put16(raw + 100, (unsigned short)(31u << 10));
            dungeon.text_word_count = 3;
            check(csb_v1_m648_decode_glyphs(&runtime, (2u << 10), glyphs,
                      sizeof(glyphs), &size) && size == 8u &&
                  glyphs[0] == 19u && glyphs[1] == 7u && glyphs[2] == 4u &&
                  glyphs[3] == 26u && glyphs[4] == 28u &&
                  glyphs[5] == 0x80u && glyphs[6] == 0u && glyphs[7] == 0x81u,
                  "F0168 retains escaped words and native glyphs");
            check(csb_v1_visible_front_inscription_receipt(&runtime, &front) &&
                  strcmp(front.source_text, "THE ?\nA") == 0 &&
                  csb_v1_wall_aspect_inscription_receipt(&runtime, 0, 1, 14, &face) &&
                  face.line_count == 2,
                  "Escaped glyphs retain front and wall selection");
        }
    }
    {
        const uint8_t ascii[] = {'L','E','A','D',0,0x82};
        const uint8_t sjis[] = {0x82,0xa0,0};
        const uint8_t mixed[] = {'A',0x82,0xa0,0};
        const uint8_t escape[] = {0x1b,'A',0};
        check(!csb_v1_f31j_f0818_is_japanese(ascii, sizeof(ascii)) &&
              csb_v1_f31j_f0818_is_japanese(sjis, sizeof(sjis)) &&
              csb_v1_f31j_f0818_is_japanese(mixed, sizeof(mixed)) &&
              csb_v1_f31j_f0818_is_japanese(escape, sizeof(escape)),
              "F31J F0818 selects Japanese for high bits or leading ESC before NUL");
    }
    {
        const uint8_t rows[] = {'A','B','\n',0x82,0xa0,'\n',0};
        const uint8_t trailing[] = {'A','\n','B','\n','\n',0};
        CSB_V1_F31JScrollLine lines[4];
        size_t count = 0u;
        check(csb_v1_f31j_scroll_lines(rows, sizeof(rows), 87, lines, 4u, &count) &&
              count == 2u && lines[0].baseline_y == 87 + 16 - 16 &&
              lines[1].baseline_y == lines[0].baseline_y + 17 &&
              !lines[0].japanese && lines[1].japanese &&
              lines[1].offset == 3u && lines[1].length == 2u,
              "F31J F0341 uses 17px spacing and F0818 per line");
        check(csb_v1_f31j_scroll_lines(trailing, sizeof(trailing), 87, lines, 4u, &count) &&
              count == 3u && lines[0].baseline_y == 87,
              "F31J F0341 excludes the final blank line from centering");
        {
            const uint8_t terminal[] = {'A','\n',0};
            const uint8_t double_terminal[] = {'A','\n','\n',0};
            check(csb_v1_f31j_scroll_lines(terminal, sizeof(terminal), 87, lines, 4u, &count) &&
                  count == 1u && lines[0].baseline_y == 87,
                  "F31J F0341 centers a sole trailing separator as two lines");
            check(csb_v1_f31j_scroll_lines(double_terminal, sizeof(double_terminal), 87, lines, 4u, &count) &&
                  count == 2u && lines[0].baseline_y == 87,
                  "F31J F0341 counts a second terminal separator after clearing the first");
        }
        {
            const uint8_t one[] = {0x82,0xa0,'|',0x82,0xa2,0};
            const uint8_t three[] = {0x82,0xa0,'\n',0x82,0xa2,'\n','A',0};
            check(csb_v1_f31j_scroll_lines(one, sizeof(one), 87, lines, 4u, &count) &&
                  count == 1u && lines[0].japanese && lines[0].baseline_y == 95,
                  "F31J F0341 centers a single line with source rounding");
            check(csb_v1_f31j_scroll_lines(three, sizeof(three), 87, lines, 4u, &count) &&
                  count == 3u && lines[0].baseline_y == 78 &&
                  lines[2].baseline_y == 112,
                  "F31J F0341 centers three lines with source rounding");
        }
        check(!csb_v1_f31j_scroll_lines(rows, sizeof(rows) - 1u, 87, lines, 4u, &count),
              "F31J scroll layout rejects unterminated input");
    }
    {
        uint8_t out[64];
        static const uint8_t all[] = {
            '(',0x97,0x4c,0x93,0xc5,',',' ',0x94,0x6a,0x91,0xb9,' ',
            0x8e,0xf4,0x82,0xed,0x82,0xea,0x82,0xbd,')',0
        };
        check(csb_v1_f31j_object_attributes(1, 0x4300u, out, sizeof(out)) &&
              !memcmp(out, all, sizeof(all)), "F31J F0336 weapon attribute order");
        check(csb_v1_f31j_object_attributes(0, 0x0200u, out, sizeof(out)) &&
              out[0] == 0, "F31J F0336 armour ignores poison");
        {
            static const uint8_t armour[] = {
                '(',0x94,0x6a,0x91,0xb9,' ',0x8e,0xf4,0x82,0xed,0x82,0xea,0x82,0xbd,')',0
            };
            check(csb_v1_f31j_object_attributes(0, 0x2100u, out, sizeof(out)) &&
                  !memcmp(out, armour, sizeof(armour)),
                  "F31J F0336 armour reports broken then cursed");
            check(csb_v1_f31j_object_attributes(0, 0x4000u, out, sizeof(out)) &&
                  out[0] == 0, "F31J F0336 armour ignores unused bit");
        }
        check(!csb_v1_f31j_object_attributes(1, 0x4300u, out, 4u) &&
              out[0] == 0, "F31J F0336 rejects short buffer");
    }
    {
        uint8_t text[64] = "CREANAME / CREANAME";
        uint8_t empty[32] = "CREANAME";
        uint8_t short_text[9] = "CREANAME";
        check(csb_v1_f31e_creature_name_scroll(text, sizeof(text), 0) &&
              !strcmp((const char *)text, "GIANT SCORPION / GIANT SCORPION"),
              "F31E F0805 replaces every creature marker");
        check(csb_v1_f31e_creature_name_scroll(empty, sizeof(empty), -1) &&
              !strcmp((const char *)empty, "NO CREATURE"),
              "F31E F0805 uses the source empty-square name");
        check(!csb_v1_f31e_creature_name_scroll(short_text, sizeof(short_text), 0) &&
              !strcmp((const char *)short_text, "CREANAME") &&
              !csb_v1_f31e_creature_name_scroll(short_text, sizeof(short_text), 27),
              "F31E F0805 preserves text for invalid or oversized names");
    }
    {
        uint8_t text[64] = "CREANAME / CREANAME";
        uint8_t short_text[9] = "CREANAME";
        uint8_t empty[64] = "CREANAME";
        static const uint8_t expected[] = "\033GIANT\n\033SCORPION / \033GIANT\n\033SCORPION";
        static const uint8_t no_creature[] = {
            0xd3,0xdd,0xbd,0xc0,0xb0,0x82,0xcd,'\n',0x82,0xb1,0x82,0xb1,0x82,0xc9,
            '\n',0x82,0xa2,0x82,0xc8,0x82,0xa2,0
        };
        check(csb_v1_f31j_creature_name_scroll(text, sizeof(text), 0) &&
              !memcmp(text, expected, sizeof(expected)),
              "F31J F0805 replaces every marker with the source multiline name");
        check(csb_v1_f31j_creature_name_scroll(empty, sizeof(empty), -1) &&
              !memcmp(empty, no_creature, sizeof(no_creature)),
              "F31J F0805 uses Japanese no-creature text");
        {
            static const int types[] = {15, 18, 20, 21, 22};
            static const char *const expected_names[] = {
                "\033ARMOURED\nWORM", "\033DETH\nKNIGHT", "\033WATER\nELEMENTAL",
                "\033GREATER\nOITU", "\033VIPER\nDEMON"
            };
            for (size_t i = 0; i < sizeof(types) / sizeof(types[0]); ++i) {
                uint8_t name[64] = "CREANAME";
                check(csb_v1_f31j_creature_name_scroll(name, sizeof(name), types[i]) &&
                      !strcmp((const char *)name, expected_names[i]),
                      "F31J F0805 preserves the source font on second lines");
            }
        }
        check(!csb_v1_f31j_creature_name_scroll(short_text, sizeof(short_text), 0) &&
              !strcmp((const char *)short_text, "CREANAME"),
              "F31J F0805 preserves text when capacity is insufficient");
        check(!csb_v1_f31j_creature_name_scroll(short_text, sizeof(short_text), 27),
              "F31J F0805 rejects invalid creature type");
    }
    {
        /* Synthetic C553 center anchor, big-endian layout. F0952
         * measures ANK 8 + SJIS 16, with zero F31J spacing. */
        static const uint8_t layout[] = {
            0xfc,0x0d, 0,1, 0x02,0x29, 0x02,0x29,
            0,0, 0,4, 0,112, 0,68
        };
        /* C696 in both F31 editions has C553 type 4 at (3,7):
         * the Japanese raster starts at y=-8 and clips at the viewport. */
        static const uint8_t native_anchor[] = {
            0xfc,0x0d, 0,1, 0x02,0x29, 0x02,0x29,
            0,4, 0,4, 0,3, 0,7
        };
        static const uint8_t mixed[] = {'A',0xea,0xa1,0};
        static const uint8_t broken[] = {'A',0xea,0};
        static const uint8_t ascii[] = {'A',0};
        int x = -1, y = -1;
        check(csb_v1_media720_f0292_japanese_identity_origin(
                  layout, sizeof(layout), 1, mixed, sizeof(mixed), &x, &y) &&
              x == 100 && y == 60,
              "F31J F0292 resolves C553 using mixed ANK/SJIS dimensions");
        check(csb_v1_media720_f0292_japanese_identity_origin(
                  native_anchor, sizeof(native_anchor), 1, mixed, sizeof(mixed), &x, &y) &&
              x == 3 && y == -8,
              "F31J F0292 retains C553's partially clipped 16px glyph origin");
        {
            uint8_t viewport[64 * 8];
            static const uint8_t glyphs[] = {'A',0x82,0xa0,0};
            memset(viewport, 7, sizeof(viewport));
            check(csb_v1_f31j_japanese_label_raster(glyphs, sizeof(glyphs),
                      test_f31j_glyph, NULL, viewport, 64u, 32, 8,
                      x, y, 0, 4, 0) &&
                  viewport[3] == 0 && viewport[7 * 64 + 26] == 4 &&
                  viewport[32] == 7,
                  "F31J F0292 clips the native glyph at the viewport edge");
        }
        check(!csb_v1_media720_f0292_japanese_identity_origin(
                  layout, sizeof(layout), 1, broken, sizeof(broken), &x, &y) &&
              !csb_v1_media720_f0292_japanese_identity_origin(
                  layout, sizeof(layout), 1, ascii, sizeof(ascii), &x, &y),
              "F31J F0292 rejects truncated SJIS and leaves ASCII to M653");
    }
    {
        CSB_V1_F31FoodWaterLayout layout = {0};
        CSB_V1_F31FoodWaterBar bar;
        layout.bar_x[0] = 12; layout.bar_y[0] = 40;
        layout.bar_x[1] = 19; layout.bar_y[1] = 63;
        layout.bar_width = 60; layout.bar_height = 4;
        {
            for (int i = 0; i < 2; ++i) {
                check(csb_v1_media720_f0344_food_water_bar(
                          &layout, i, 512, 2, &bar) &&
                      bar.x == layout.bar_x[i] && bar.y == layout.bar_y[i] &&
                      bar.shadow_x == bar.x + 2 &&
                      bar.shadow_y == bar.y + 2 &&
                      bar.width == 30 && bar.height == 4 &&
                      bar.color == (i ? 14 : 5),
                      "F31 F0344 shadow shifts left and top");
            }
        }
        check(csb_v1_media720_f0344_food_water_bar(&layout, 0, 512, 1, &bar) &&
              bar.shadow_x == bar.x + 1 && bar.shadow_y == bar.y + 1 &&
              bar.width == 30 && bar.height == 4 &&
              !csb_v1_media720_f0344_food_water_bar(&layout, 0, 512, 0, &bar),
              "F31J F0344 uses its one-pixel G2097 offset");
        check(!csb_v1_media720_f0344_food_water_bar(
                  &layout, 0, -1024, 2, &bar) &&
              csb_v1_media720_f0344_food_water_bar(
                  &layout, 1, -513, 2, &bar) && bar.color == 8 &&
              csb_v1_media720_f0344_food_water_bar(
                  &layout, 0, -512, 2, &bar) && bar.color == 11 &&
              !csb_v1_media720_f0344_food_water_bar(
                  &layout, 2, 0, 2, &bar),
              "F31 F0344 empty bars, warning colors and invalid index");
    }
    {
        /* F31 C735 is type 15, parent C4. COORD.C F0635 first
         * centers against C3's viewport width, then the bitmap. */
        unsigned char layout[100] = {0};
        const int expected[9][2] = {
            {110,55},{0,0},{220,0},{220,110},{0,110},
            {110,0},{220,55},{110,110},{0,55}
        };
        put16(layout, 0xfc0d); put16(layout + 2, 2);
        put16(layout + 4, 3); put16(layout + 6, 4);
        put16(layout + 8, 10); put16(layout + 10, 18);
        put16(layout + 12, 9); put16(layout + 14, 0);
        put16(layout + 16, 224); put16(layout + 18, 136);
        put16(layout + 20, 1); put16(layout + 22, 3);
        for (int i = 0; i < 9; ++i) {
            int x = -999, y = -999;
            put16(layout + 28 + i * 8, 10 + i);
            put16(layout + 30 + i * 8, 4);
            check(csb_v1_media720_f0635_object_origin(
                      layout, sizeof(layout), 10 + i, 4, 26, 0, 0, &x, &y) &&
                  x == expected[i][0] && y == expected[i][1],
                  "F31 F0635 aligns parent-relative types 10 through 18");
        }
    }
    {
        /* C101 top=52, C560=(0,101,84,35), F0636 anchor=86.
         * F0341 adds six to its centered baseline and F0644 starts
         * four pixels above it. */
        check(csb_v1_f31e_scroll_line_top_pc34(86, 1, 0) == 86 &&
              csb_v1_f31e_scroll_line_top_pc34(86, 2, 0) == 82 &&
              csb_v1_f31e_scroll_line_top_pc34(86, 2, 1) == 89 &&
              csb_v1_f31e_scroll_line_top_pc34(86, 3, 0) == 79,
              "F31E F0341 centered scroll baselines");
        check(csb_v1_f31e_scroll_line_top_pc34(86, 0, 0) == -1 &&
              csb_v1_f31e_scroll_line_top_pc34(86, 2, 2) == -1,
              "F31E invalid scroll line rejected");
    }
    {
        check(csb_v1_f31e_scroll_glyph_pc34('A') == 1 &&
              csb_v1_f31e_scroll_glyph_pc34('Z') == 26 &&
              csb_v1_f31e_scroll_glyph_pc34('a') == 'a' &&
              csb_v1_f31e_scroll_glyph_pc34(0x7bu) == 27 &&
              csb_v1_f31e_scroll_glyph_pc34(0x7fu) == 31 &&
              csb_v1_f31e_scroll_glyph_pc34(0x80u) < 0 &&
              csb_v1_f31e_scroll_glyph_pc34(0x1bu) < 0,
              "F0340 maps the complete F0168 scroll glyph bank");
        check(csb_v1_f0341_scroll_center_lines("ONE") == 1 &&
              csb_v1_f0341_scroll_center_lines("ONE\n") == 2 &&
              csb_v1_f0341_scroll_center_lines("ONE\n\n") == 2 &&
              csb_v1_f0341_scroll_center_lines("ONE\nTWO\n\n") == 2 &&
              csb_v1_f0341_scroll_center_lines("ONE\n\nTWO") == 3,
              "F31E F0341 counts trailing blank lines for centering");
    }
    {
        /* TEXT2.C F0644 uses bottom + 1 - (6 - 1). C553 in the
         * retail F31 C696 is bottom-left (3,7), so the first glyph
         * row is y=3. F0645 measures five rows for F0635. */
        unsigned char layout[100] = {0};
        int x = -1, y = -1;
        put16(layout, 0xfc0d); put16(layout + 2, 2);
        put16(layout + 4, 3); put16(layout + 6, 4);
        put16(layout + 8, 547); put16(layout + 10, 555);
        put16(layout + 12, 9); put16(layout + 16, 224); put16(layout + 18, 136);
        put16(layout + 20, 1); put16(layout + 22, 3);
        for (int i = 0; i < 9; ++i) {
            unsigned off = 28u + 8u * (unsigned)i;
            put16(layout + off, 4); put16(layout + off + 2, 4);
            put16(layout + off + 4, 3); put16(layout + off + 6, 7);
        }
        check(csb_v1_media720_f0292_identity_origin(layout, sizeof(layout), 0, 7, &x, &y)
              && x == 3 && y == 3, "F0292 identity uses F0644 glyph top");
        check(csb_v1_media720_f0355_label_origin(layout, sizeof(layout), 0, 0, &x, &y)
              && x == 3 && y == 3, "F0355 label uses F0644 glyph top");
        check(csb_v1_media720_f0648_text_origin(layout, sizeof(layout), 0, 555, 10, &x, &y)
              && x == 3 && y == 3, "F0648 load uses F0644 glyph top");
    }
    {
        /* PANEL.C F0342 sets the F0335 baseline to 87 after F0335's
         * form feed resolves C556. Its bottom at y=59 is only used
         * for the initial cursor, and must not position the text. */
        unsigned char layout[52] = {0};
        int x = -1, y = -1;
        put16(layout, 0xfc0d); put16(layout + 2, 3);
        put16(layout + 4, 3); put16(layout + 6, 4);
        put16(layout + 8, 100); put16(layout + 10, 101);
        put16(layout + 12, 556); put16(layout + 14, 556);
        put16(layout + 16, 9); put16(layout + 20, 224); put16(layout + 22, 136);
        put16(layout + 24, 1); put16(layout + 26, 3);
        put16(layout + 32, 9); put16(layout + 34, 4);
        put16(layout + 36, 144); put16(layout + 38, 73);
        put16(layout + 40, 0); put16(layout + 42, 100);
        put16(layout + 44, 152); put16(layout + 46, 89);
        /* C556 follows the first four records. */
        unsigned char full[56] = {0};
        memcpy(full, layout, sizeof(layout));
        put16(full + 48, 4); put16(full + 50, 101);
        put16(full + 52, 28); put16(full + 54, 7);
        check(csb_v1_fmtowns_f0342_english_text_origin(full, sizeof(full), &x, &y)
              && x == 108 && y == 87, "F31E F0342 text baseline after name");
    }
    {
        /* TEXT.C F0649 and TEXT2.C F0644: C615..C618 are top-left
         * points. The five-row measurement precedes a six-row raster. */
        unsigned char layout[80] = {0};
        put16(layout, 0xfc0d); put16(layout + 2, 3);
        put16(layout + 4, 3); put16(layout + 6, 4);
        put16(layout + 8, 100); put16(layout + 10, 101);
        put16(layout + 12, 615); put16(layout + 14, 618);
        put16(layout + 16, 9); put16(layout + 20, 224); put16(layout + 22, 136);
        put16(layout + 24, 1); put16(layout + 26, 3);
        put16(layout + 32, 9); put16(layout + 34, 4);
        put16(layout + 36, 144); put16(layout + 38, 73);
        put16(layout + 40, 0); put16(layout + 42, 100);
        put16(layout + 44, 152); put16(layout + 46, 89);
        for (int j = 0; j < 4; ++j) {
            unsigned off = 48u + 8u * (unsigned)j;
            int x = -1, y = -1;
            put16(layout + off, 1); put16(layout + off + 2, 101);
            put16(layout + off + 4, 45 + (j & 1) * 70);
            put16(layout + off + 6, 8 + (j >> 1) * 51);
            check(csb_v1_media720_f0648_text_origin(layout, sizeof(layout), 0,
                      615 + j, 1u, &x, &y) &&
                  x == 125 + (j & 1) * 70 && y == 61 + (j >> 1) * 51,
                  "F0649 map symbol uses F0644 glyph top");
        }
    }
    for (int be = 0; be <= 1; ++be) {
        void (*put)(unsigned char *, unsigned short) = be ? put16_be : put16;
        static const int types[5] = {11, 12, 11, 15, 12};
        static const int dx[2][5] = {{0, 0, 14, 0, -14}, {0, 0, 13, 0, -16}};
        static const int dy[2][5] = {{25, 25, 26, 25, 26}, {25, 25, 28, 25, 28}};
        static const int widths[2][5] = {{63, 63, 63, 68, 63}, {75, 75, 75, 74, 75}};
        for (int down = 0; down < 2; ++down) {
            unsigned char layout[68] = {0};
            int first = down ? 813 : 800;
            put(layout, 0xfc0d); put(layout + 2, 2);
            put(layout + 4, 3); put(layout + 6, 4);
            put(layout + 8, first); put(layout + 10, first + 4);
            put(layout + 12, 9); put(layout + 16, 224); put(layout + 18, 136);
            put(layout + 20, 1); put(layout + 22, 3);
            for (int lane = 0; lane < 5; ++lane) {
                unsigned off = 28u + 8u * (unsigned)lane;
                int x = -1, y = -1;
                put(layout + off, types[lane]); put(layout + off + 2, 4);
                put(layout + off + 4, (unsigned short)dx[down][lane]);
                put(layout + off + 6, dy[down][lane]);
                check(csb_v1_media720_f0635_stairs_front_d3_origin(
                          layout, sizeof(layout), be, first + lane,
                          widths[down][lane], 45, &x, &y) &&
                      x == (types[lane] == 11 ? dx[down][lane] :
                            types[lane] == 12 ? 224 + dx[down][lane] - widths[down][lane] :
                            112 - ((widths[down][lane] + 1) >> 1)) &&
                      y == dy[down][lane],
                      "F0116..F0118 D3 front stair native origin");
            }
            put(layout + 28 + 2 * 8, 12);
            {
                int x, y;
                check(!csb_v1_media720_f0635_stairs_front_d3_origin(
                          layout, sizeof(layout), be, first + 2, 63, 45, &x, &y),
                      "D3 left stair rejects incorrect anchor type");
            }
        }
    }
    {
        /* ENTRANCE.C F0441: C011 is 14x39. F0635 selects one
         * 14x13 row at C435 or C436 before the switch delay. */
        unsigned char layout[44] = {0}, buttons[14 * 39], page[336 * 200];
        put16(layout, 0xfc0d); put16(layout + 2, 2);
        put16(layout + 4, 1); put16(layout + 6, 2);
        put16(layout + 8, 435); put16(layout + 10, 436);
        put16(layout + 12, 9); put16(layout + 16, 320); put16(layout + 18, 200);
        put16(layout + 20, 1); put16(layout + 22, 1);
        for (int i = 0; i < 2; ++i) {
            unsigned off = 28u + 8u * (unsigned)i;
            put16(layout + off, 1); put16(layout + off + 2, 2);
            put16(layout + off + 4, 243); put16(layout + off + 6, 46 + 32 * i);
        }
        for (unsigned i = 0; i < sizeof(buttons); ++i) buttons[i] = i & 15u;
        memset(page, 0xff, sizeof(page));
        for (int i = 0; i < 2; ++i) {
            int matches = csb_v1_fmtowns_entrance_button_blit(
                layout, sizeof(layout), buttons, 14, 39, i, page, sizeof(page));
            for (int y = 0; matches && y < 13; ++y)
                matches = memcmp(page + (46 + 32 * i + y) * 320 + 243,
                                 buttons + (13 * i + y) * 14, 14) == 0;
            check(matches, "F31 C435/C436 selects the native C011 row");
            check(page[(45 + 32 * i) * 320 + 243] == 0xff &&
                  page[(46 + 32 * i) * 320 + 242] == 0xff,
                  "F31 button stays within its native rectangle");
        }
        {
            unsigned char be_layout[sizeof(layout)];
            for (size_t j = 0; j < sizeof(layout); j += 2) {
                be_layout[j] = layout[j + 1];
                be_layout[j + 1] = layout[j];
            }
            memset(page, 0xff, sizeof(page));
            for (int i = 0; i < 2; ++i) {
                int matches = csb_v1_media720_entrance_button_blit(
                    be_layout, sizeof(be_layout), 1, buttons, 14, 26, i,
                    page, 320u, sizeof(page));
                for (int y = 0; matches && y < 13; ++y)
                    matches = memcmp(page + (46 + 32 * i + y) * 320 + 243,
                                     buttons + (13 * i + y) * 14, 14) == 0;
                check(matches && page[(46 + 32 * i) * 320 + 242] == 0xff,
                      "Amiga C435/C436 selects the big-endian C011 row");
            }
            memset(page, 0xff, sizeof(page));
            check(csb_v1_media720_entrance_button_blit(
                      be_layout, sizeof(be_layout), 1, buttons, 14, 26, 0,
                      page, 336u, sizeof(page)) &&
                  memcmp(page + 46 * 336 + 243, buttons, 14) == 0 &&
                  page[47 * 336 + 242] == 0xff && page[46 * 336 + 320] == 0xff,
                  "Amiga C011 respects a padded framebuffer stride");
            check(!csb_v1_media720_entrance_button_blit(
                      be_layout, sizeof(be_layout), 1, buttons, 14, 39, 0,
                      page, 320u, sizeof(page)),
                  "Amiga C011 rejects the F31 bitmap dimensions");
        }
        check(!csb_v1_fmtowns_entrance_button_blit(
                  layout, sizeof(layout), buttons, 14, 39, 2, page, sizeof(page)) &&
              !csb_v1_fmtowns_entrance_button_blit(
                  layout, sizeof(layout), buttons, 14, 39, 0, page, 320u * 200u - 1u) &&
              !csb_v1_fmtowns_entrance_button_blit(
                  layout, sizeof(layout) - 9, buttons, 14, 39, 0, page, sizeof(page)),
              "F31 button rejects invalid row and truncated buffers");
    }
    {
        /* C737, native A31/A35 big-endian C696, top-left at (80,29). */
        unsigned char layout[16] = {0};
        unsigned char atlas[260 * 87], viewport[230 * 136];
        unsigned char little_layout[16] = {0x0d, 0xfc, 1, 0, 0xe1, 2, 0xe1, 2,
                                           1, 0, 4, 0, 80, 0, 29, 0};
        put16_be(layout, 0xfc0d); put16_be(layout + 2, 1);
        put16_be(layout + 4, 737); put16_be(layout + 6, 737);
        put16_be(layout + 8, 1); put16_be(layout + 10, 4);
        put16_be(layout + 12, 80); put16_be(layout + 14, 29);
        memset(atlas, 1, sizeof(atlas)); memset(viewport, 7, sizeof(viewport));
        atlas[58 * 260 + 32] = 3; atlas[86 * 260 + 63] = 4;
        check(csb_v1_amiga_f0107_wall_portrait_blit(layout, sizeof(layout), 17,
                  atlas, 256, 87, 260, viewport, 224, 136, 230) == 2 &&
              viewport[29 * 230 + 80] == 3 && viewport[57 * 230 + 111] == 4 &&
              viewport[29 * 230 + 81] == 7,
              "Amiga F0107 selects C026 portrait with C01 transparency and native C737");
        check(!csb_v1_amiga_f0107_wall_portrait_blit(little_layout, sizeof(little_layout), 17,
                  atlas, 256, 87, 260, viewport, 224, 136, 230) &&
              !csb_v1_amiga_f0107_wall_portrait_blit(layout, sizeof(layout) - 1, 17,
                  atlas, 256, 87, 260, viewport, 224, 136, 230),
              "Amiga F0107 rejects F31 byte order and truncated C696");
    }
    if (failures) return 1;
    puts("CSB inscription presentation source plans: PASS");
    return 0;
}
