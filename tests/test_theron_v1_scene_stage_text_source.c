#include "theron_v1_scene_stage_text_source.h"
#include "theron_v1_scene_stage_text.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

int main(int argc, char **argv)
{
    if (argc != 3 && argc != 4) return 77;
    bool jp = argc == 4 && !strcmp(argv[3], "JP");
    if (argc == 4 && !jp && strcmp(argv[3], "US")) return 1;
    if (argc == 3) jp = !strcmp(argv[2], "b7afb338ad31be1025b53f9aff12d73a") ||
                        !strcmp(argv[2], "62a39bbf43415c9739c41c2481080a49");
    FILE *f = fopen(argv[1], "rb");
    assert(f && !fseek(f, 0, SEEK_END));
    long length = ftell(f);
    assert(length > 0 && !fseek(f, 0, SEEK_SET));
    uint8_t *raw = malloc((size_t)length);
    assert(raw && fread(raw, 1, (size_t)length, f) == (size_t)length);
    fclose(f);
    TheronV1SceneStageTextSource source, untouched;
    TheronV1SceneSurfaces surfaces;
    assert(theron_v1_scene_stage_text_source_read(raw, (size_t)length, argv[2], &source));
    assert(theron_v1_scene_read_surfaces(raw, (size_t)length, argv[2], &surfaces));
    TheronV1CompactFont font;
    static Theron_V1_VdcDevice actual, expected, before;
    assert(theron_v1_compact_font_read(raw, (size_t)length, argv[2], &font));
    theron_v1_vdc_device_init(&actual);
    theron_v1_vdc_device_init(&expected);
    before = actual;
    /* The cold JP capture supplies these live text bytes. */
    static const uint8_t text[] = "THERON";
    TheronV1SceneStageTextCursor first;
    assert(theron_v1_scene_stage_text_cursor(&source, &surfaces, 0, &first));
    assert(!theron_v1_scene_stage_text_draw(&actual, &source, &surfaces, &font,
                                           4, text, sizeof text));
    assert(!memcmp(&actual, &before, sizeof actual));
    assert(theron_v1_scene_stage_text_to_vdc(&expected, &font, text, sizeof text,
        first.tile_word, first.row_stride, first.x_offset, first.y_offset, first.color));
    assert(theron_v1_scene_stage_text_draw(&actual, &source, &surfaces, &font,
                                           0, text, sizeof text));
    assert(!memcmp(actual.vram, expected.vram, sizeof actual.vram));
    static const uint16_t auxiliary[] = {0x2d34, 0x2d48, 0x2d5c, 0x2d70};
    static const uint8_t xs[] = {0x0b, 0x19, 0x27, 0x35};
    for (unsigned i = 0; i < 4; ++i) {
        TheronV1SceneStageTextCursor cursor;
        assert(theron_v1_scene_stage_text_cursor(&source, &surfaces, (uint8_t)i, &cursor));
        assert(cursor.text_pointer == 0x2d14u + 8u*i + (jp ? 0u : 1u));
        assert(cursor.auxiliary_pointer == auxiliary[i] + (jp ? 0u : 1u));
        assert(cursor.x_offset == (xs[i] & 7u) && cursor.y_offset == 2);
        assert(cursor.color == 8 && cursor.advance == 6);
        if (jp && i == 0) {
            assert(cursor.tile_word == 0x5210 && cursor.row_stride == 0xc0);
            /* These are the $A2B6 cursor values from the cold JP trace. */
        }
    }
    TheronV1SceneStageTextCursor cursor, prior;
    memset(&cursor, 0xa5, sizeof cursor); prior = cursor;
    assert(!theron_v1_scene_stage_text_cursor(&source, &surfaces, 4, &cursor));
    assert(!memcmp(&cursor, &prior, sizeof cursor));
    untouched = source;
    raw[0] ^= 1u;
    assert(!theron_v1_scene_stage_text_source_read(raw, (size_t)length, argv[2], &source));
    assert(!memcmp(&source, &untouched, sizeof source));
    free(raw);
    puts("PASS: authenticated stage text pointer and cursor");
    return 0;
}
