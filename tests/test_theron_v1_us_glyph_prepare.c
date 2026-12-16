#include "theron_v1_us_glyph_prepare.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static void check_font(const TheronV1CompactFont *font)
{
    TheronV1UsGlyphPrepared out, before;
    for (unsigned index = 0; index < THERON_V1_COMPACT_FONT_COUNT; ++index)
        for (unsigned shift = 0; shift < 8; ++shift) {
            assert(theron_v1_us_glyph_prepare(font, (uint8_t)index,
                                               (uint8_t)shift, &out));
            for (unsigned y = 0; y < THERON_V1_US_GLYPH_ROWS; ++y) {
                unsigned row = font->rows[index][y];
                assert(out.main[y] == row >> shift);
                assert(out.spill[y] == (shift ? (row << (8 - shift)) & 255u : 0));
            }
        }
    memset(&out, 0xa5, sizeof out);
    before = out;
    assert(!theron_v1_us_glyph_prepare(font, 120, 0, &out));
    assert(!theron_v1_us_glyph_prepare(font, 255, 0, &out));
    assert(!theron_v1_us_glyph_prepare(font, 0, 8, &out));
    assert(!theron_v1_us_glyph_prepare(NULL, 0, 0, &out));
    assert(!theron_v1_us_glyph_prepare(font, 0, 0, NULL));
    assert(!memcmp(&out, &before, sizeof out));
}

int main(int argc, char **argv)
{
    TheronV1CompactFont font = {0}, before;
    if (argc == 3) {
        FILE *f = fopen(argv[1], "rb");
        assert(f && !fseek(f, 0, SEEK_END));
        long length = ftell(f);
        assert(length > 0 && !fseek(f, 0, SEEK_SET));
        uint8_t *raw = malloc((size_t)length);
        assert(raw && fread(raw, 1, (size_t)length, f) == (size_t)length);
        fclose(f);
        assert(theron_v1_compact_font_read(raw, (size_t)length, argv[2], &font));
        size_t user = !strcmp(argv[2], "b7afb338ad31be1025b53f9aff12d73a")
            ? 0x99800u : 0x9a000u;
        size_t offset = user / 2048u * 2352u + 16u;
        assert(font.ready && !memcmp(font.rows, raw + offset, sizeof font.rows));
        before = font;
        raw[0] ^= 1;
        assert(!theron_v1_compact_font_read(raw, (size_t)length, argv[2], &font));
        assert(!memcmp(&font, &before, sizeof font));
        free(raw);
    } else {
        assert(argc == 1);
        /* Arbitrary bytes exercise the shift operation without media. */
        for (unsigned i = 0; i < sizeof font.rows; ++i)
            ((uint8_t *)font.rows)[i] = (uint8_t)(i * 73u);
        font.ready = true;
    }
    check_font(&font);
    puts("PASS: US compact glyph preparation");
    return 0;
}
