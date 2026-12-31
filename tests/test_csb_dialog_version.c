#include <stdio.h>
#include <string.h>
#include "../src/engine/m11_csb_dialog_version.h"

int main(void)
{
    static const struct {
        CSB_V1_VariantId id;
        const char *version;
    } cases[] = {
        {CSB_V1_VARIANT_ST20_EN, "V2.0"},
        {CSB_V1_VARIANT_ST21_EN, "V2.1"},
        {CSB_V1_VARIANT_AMIGA31_EN, "V3.1"},
        {CSB_V1_VARIANT_AMIGA31_MULTI, "V3.1"},
        {CSB_V1_VARIANT_FMTOWNS_EN, "V3.1"},
        {CSB_V1_VARIANT_FMTOWNS_JA, "V3.1"},
        {CSB_V1_VARIANT_AMIGA35_EN, "V3.5"},
        {CSB_V1_VARIANT_AMIGA35_MULTI, "V3.5"},
        {CSB_V1_VARIANT_REFERENCE_I34_EN, "V3.4"},
        {CSB_V1_VARIANT_REFERENCE_I34_MULTI, "V3.4"}
    };
    size_t i;
    for (i = 0; i < sizeof(cases) / sizeof(cases[0]); ++i) {
        const char *actual = m11_csb_dialog_version(cases[i].id);
        if (!actual || strcmp(actual, cases[i].version)) {
            fprintf(stderr, "CSB variant %d: expected %s, got %s\n",
                    (int)cases[i].id, cases[i].version, actual ? actual : "(none)");
            return 1;
        }
    }
    if (m11_csb_dialog_version(CSB_V1_VARIANT_UNKNOWN)) return 1;
    {
        M11_FontState font = {0};
        unsigned char frame[320 * 200];
        const char *version = "V2.1";
        font.loaded = 1;
        for (const char *p = version; *p; ++p)
            font.bitmap[(unsigned char)*p] = 0x10;
        memset(frame, 0xee, sizeof(frame));
        if (M11_CSB_DIALOG_BOX_GRAPHIC != 0 ||
            !m11_csb_draw_dialog_version(&font, frame, 320, 200, 0, 33,
                                         CSB_V1_VARIANT_ST21_EN)) return 1;
        for (int y = 0; y < 200; ++y) {
            for (int x = 0; x < 320; ++x) {
                unsigned char expected = 0xee;
                if (y >= 36 && y < 42 && x >= 192 && x < 216) {
                    int col = (x - 192) % 6;
                    expected = y == 36 && col == 0 ? 2 : 1;
                }
                if (frame[y * 320 + x] != expected) {
                    fprintf(stderr, "CSB dialog pixel mismatch at %d,%d\n", x, y);
                    return 1;
                }
            }
        }
    }
    {
        static const CSB_V1_VariantId amiga[] = {
            CSB_V1_VARIANT_AMIGA31_EN, CSB_V1_VARIANT_AMIGA31_MULTI,
            CSB_V1_VARIANT_AMIGA35_EN, CSB_V1_VARIANT_AMIGA35_MULTI
        };
        M11_FontState font = {0};
        unsigned char frame[320 * 200];
        font.loaded = 1;
        font.bitmap['V'] = font.bitmap['3'] = font.bitmap['.'] = 0x10;
        font.bitmap['1'] = font.bitmap['5'] = 0x10;
        for (size_t n = 0; n < sizeof(amiga) / sizeof(amiga[0]); ++n) {
            memset(frame, 0xee, sizeof(frame));
            if (!m11_csb_draw_dialog_version(&font, frame, 320, 200, 0, 33, amiga[n]))
                return 1;
            for (int y = 0; y < 200; ++y)
                for (int x = 0; x < 320; ++x) {
                    unsigned char expected = 0xee;
                    if (y >= 36 && y < 42 && x >= 192 && x < 216) {
                        int col = (x - 192) % 6;
                        if (col < 5) expected = y == 36 && col == 0 ? 2 : 1;
                    }
                    if (frame[y * 320 + x] != expected) {
                        fprintf(stderr, "Amiga dialog pixel mismatch at %d,%d\n", x, y);
                        return 1;
                    }
                }
        }
    }
    {
        M11_FontState font = {0};
        unsigned char frame[320 * 200];
        font.loaded = 1;
        font.bitmap['A'] = font.bitmap['B'] = font.bitmap['C'] = 0x10;
        for (int count = 1; count <= 4; ++count) {
            int top = count == 1 ? 80 : 63;
            memset(frame, 0xee, sizeof(frame));
            if (!m11_csb_draw_dialog_message(&font, frame, 320, 200,
                    0, 33, CSB_V1_VARIANT_AMIGA31_MULTI, count, "ABC", 0)) return 1;
            for (int y = 0; y < 200; ++y)
                for (int x = 0; x < 320; ++x) {
                    unsigned char expected = 0xee;
                    if (y >= top && y < top + 6 && x >= 103 && x < 120) {
                        int col = (x - 103) % 6;
                        if (col < 5) expected = y == top && col == 0 ? 11 : 5;
                    }
                    if (frame[y * 320 + x] != expected) {
                        fprintf(stderr, "Amiga message mismatch at %d,%d\n", x, y);
                        return 1;
                    }
                }
        }
        /* No break, an unsupported edition and a missing glyph are refused. */
        if (m11_csb_draw_dialog_message(&font, frame, 320, 200, 0, 33,
                CSB_V1_VARIANT_AMIGA35_EN, 3, "1234567890123456789012345678", 0) ||
            m11_csb_draw_dialog_message(&font, frame, 320, 200, 0, 33,
                CSB_V1_VARIANT_UNKNOWN, 3, "ABC", 0) ||
            m11_csb_draw_dialog_message(&font, frame, 320, 200, 0, 33,
                CSB_V1_VARIANT_ST21_EN, 3, "A\xc3\x85", 0)) return 1;
    }
    {
        /* Both CSB messages, as F0426 and F0646 split them. x is the first
         * column of the text and y the top row of its glyphs. */
        static const char disk[] = "PUT THE GAME SAVE DISK IN A:";
        static const char quit[] = "THE GAME IS NOT SAVED, IS IT OK TO QUIT?";
        static const struct {
            CSB_V1_VariantId variant;
            const char *text;
            int x1, y1, n1, x2, y2;
        } lines[] = {
            {CSB_V1_VARIANT_ST21_EN, disk, 29, 58, 28, 0, 0},
            {CSB_V1_VARIANT_ST20_EN, quit, 47, 50, 22, 62, 58},
            {CSB_V1_VARIANT_FMTOWNS_EN, disk, 46, 60, 22, 95, 68},
            {CSB_V1_VARIANT_AMIGA31_MULTI, quit, 28, 60, 28, 77, 68}
        };
        M11_FontState font = {0};
        unsigned char frame[320 * 200];
        font.loaded = 1;
        memset(font.bitmap, 0x1f, sizeof(font.bitmap));
        for (size_t i = 0; i < sizeof(lines) / sizeof(lines[0]); ++i) {
            int x, y, left[200], right[200];
            memset(frame, 0xee, sizeof(frame));
            if (!m11_csb_draw_dialog_message(&font, frame, 320, 200, 0, 33,
                    lines[i].variant, 3, lines[i].text, 1)) return 1;
            for (y = 0; y < 200; ++y) {
                left[y] = right[y] = -1;
                for (x = 0; x < 320; ++x)
                    if (frame[y * 320 + x] == 9) {
                        if (left[y] < 0) left[y] = x;
                        right[y] = x;
                    }
            }
            x = right[lines[i].y1] - left[lines[i].y1];
            if (left[lines[i].y1] != lines[i].x1 ||
                x != 6 * lines[i].n1 - 2 || left[lines[i].y1 - 1] >= 0 ||
                (lines[i].y2 && left[lines[i].y2] != lines[i].x2)) {
                fprintf(stderr, "message %zu: %d+%d and %d\n", i,
                        left[lines[i].y1], x, left[lines[i].y2]);
                return 1;
            }
        }
    }
    {
        M11_FontState font = {0};
        unsigned char frame[320 * 200];
        font.loaded = 1;
        font.bitmap['A'] = font.bitmap['B'] = 0x10;
        /* C463/C462 and the four-choice C464..C467 centers. */
        static const int centers[] = {112, 59, 166};
        for (size_t i = 0; i < sizeof(centers) / sizeof(centers[0]); ++i) {
            for (int focus = 0; focus <= 1; ++focus) {
                int left = centers[i] - 6, top = 33 + 73;
                memset(frame, 0xee, sizeof(frame));
                if (!m11_csb_draw_dialog_choice(&font, frame, 320, 200,
                    centers[i], top, i ? 86 : 192, CSB_V1_VARIANT_AMIGA35_EN,
                    "AB", focus)) return 1;
                for (int y = 0; y < 200; ++y)
                    for (int x = 0; x < 320; ++x) {
                        unsigned char expected = 0xee;
                        if (y >= top && y < top + 6 && x >= left && x < left + 11) {
                            int col = (x - left) % 6;
                            if (col < 5) expected = y == top && col == 0
                                ? (focus ? 11 : 9) : 5;
                        }
                        if (frame[y * 320 + x] != expected) {
                            fprintf(stderr, "Amiga choice mismatch at %d,%d\n", x, y);
                            return 1;
                        }
                    }
            }
        }
        if (!m11_csb_draw_dialog_choice(&font, frame, 320, 200, 112, 106,
                192, CSB_V1_VARIANT_ST21_EN, "AB", 0) ||
            m11_csb_draw_dialog_choice(&font, frame, 320, 200, 112, 106,
                192, CSB_V1_VARIANT_UNKNOWN, "AB", 0) ||
            m11_csb_draw_dialog_choice(&font, frame, 320, 200, 59, 106,
                86, CSB_V1_VARIANT_AMIGA31_EN, "123456789012345", 0)) return 1;
    }
    return 0;
}
