#include "theron_v1_dungeon_handoff.h"
#include "theron_dm1_campaign.h"
#include "asset_loader_m11.h"
#include "theron_v1_scene_jp_bios_glyph.h"
#include "theron_v1_track02.h"

#include <assert.h>
#include <stdio.h>
#include <stdlib.h>

static uint8_t *read_file(const char *path, size_t *size)
{
    FILE *file = fopen(path, "rb");
    assert(file && !fseek(file, 0, SEEK_END));
    long length = ftell(file);
    assert(length > 0 && !fseek(file, 0, SEEK_SET));
    uint8_t *bytes = malloc((size_t)length);
    assert(bytes && fread(bytes, 1, (size_t)length, file) == (size_t)length);
    fclose(file);
    *size = (size_t)length;
    return bytes;
}

int main(void)
{
    const char *track = getenv("FIRESTAFF_THERON_TRACK02_JP_RAW");
    const char *card_path = getenv("FIRESTAFF_THERON_SYSCARD3_RAW");
    if (!track || !card_path) return 77;

    size_t raw_size, card_size, user_size;
    uint8_t *raw = read_file(track, &raw_size);
    uint8_t *card = read_file(card_path, &card_size);
    uint8_t *user = NULL;
    assert(theron_v1_track02_raw_bytes_match_md5(raw, raw_size, THERON_TRACK02_MD5_JP_BIN));
    assert(theron_dm1_user_data_alloc(raw, raw_size, &user, &user_size));
    TheronDm1Disc disc;
    assert(theron_dm1_disc_open(user, user_size, &disc));
    TheronV1SceneJpBiosGlyphSource font;
    assert(theron_v1_scene_jp_bios_glyph_read(raw, raw_size, THERON_TRACK02_MD5_JP_BIN,
                                             card, card_size, &font));

    unsigned texts = 0, glyphs = 0;
    for (int dungeon = 0; dungeon < 7; dungeon++) {
        uint8_t *art = NULL;
        size_t art_size = 0;
        assert(theron_dm1_build_graphics(&disc, dungeon, &art, &art_size));
        M11_AssetLoader loader = {0};
        assert(M11_AssetLoader_InitFromBuffer(&loader, art, (long)art_size));
        const M11_AssetSlot *font_slot = M11_AssetLoader_Load(&loader, 258);
        const M11_AssetSlot *wall_slot = M11_AssetLoader_Load(&loader, 97);
        /* Japanese M648 is transparent. The System Card supplies the glyphs. */
        assert(font_slot && font_slot->pixels && font_slot->width == 288 && font_slot->height == 8);
        assert(wall_slot && wall_slot->pixels && wall_slot->width == 160 && wall_slot->height == 111);

        TheronDm1JpTextPool pool;
        assert(theron_dm1_jp_text_pool(&disc, dungeon, &pool));
        for (unsigned index = 0; index < pool.record_count; index++) {
            const uint8_t *text;
            size_t length;
            if (!theron_dm1_jp_text(&pool, index, &text, &length)) continue;
            texts++;
            for (size_t pos = 0; pos < length;) {
                uint8_t first = text[pos++], second = 0, rows[32];
                if (first == '\n') continue;
                if (first & 128) {
                    assert(pos < length && text[pos] != '\n');
                    second = text[pos++];
                }
                assert(theron_v1_scene_jp_bios_glyph(&font, first, second, 1, rows));
                glyphs++;
            }

            size_t starts[4], ends[4];
            int counts[4], lines = 0, maximum = 0;
            for (size_t pos = 0; pos < length;) {
                assert(lines < 4);
                starts[lines] = pos;
                while (pos < length && text[pos] != '\n') pos++;
                ends[lines] = pos;
                assert(theron_v1_scene_jp_bios_line_raster(&font, text + starts[lines],
                    pos - starts[lines], &counts[lines], NULL, 0, 0, 0, 0, 16, 15));
                if (counts[lines] > maximum) maximum = counts[lines];
                lines++;
                if (pos < length) pos++;
            }
            assert(maximum > 0);
            int scale = 224 / maximum;
            if (scale > 16) scale = 16;
            assert(scale >= 8);
            uint8_t surface[320 * 200] = {0};
            for (int line = 0; line < lines; line++) {
                int count = 0, x = 112 - counts[line] * scale / 2;
                int y = 68 - lines * 8 + line * 16;
                assert(theron_v1_scene_jp_bios_line_raster(&font, text + starts[line],
                    ends[line] - starts[line], &count, surface, 320, 200, x, y, scale, 15));
                assert(count == counts[line]);
            }
            unsigned written = 0;
            for (int y = 0; y < 200; y++) {
                for (int x = 0; x < 320; x++) {
                    if (surface[y * 320 + x]) {
                        assert(x < 224 && y < 136);
                        written++;
                    }
                }
            }
            assert(written > 0);
        }
        M11_AssetLoader_Shutdown(&loader);
        free(art);
    }
    assert(texts == 41 && glyphs == 457);
    printf("PASS %u native texts and %u glyphs\n", texts, glyphs);
    free(raw);
    free(card);
    free(user);
    return 0;
}
