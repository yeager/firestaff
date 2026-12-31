#include "theron_v1_dungeon_handoff.h"
#include "theron_dm1_shell.h"
#include "theron_v1_track02.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>

static uint8_t *read_file(const char *path, size_t *size) {
    FILE *f = fopen(path, "rb");
    assert(f && !fseek(f, 0, SEEK_END));
    long length = ftell(f);
    assert(length > 0 && !fseek(f, 0, SEEK_SET));
    uint8_t *bytes = malloc((size_t)length);
    assert(bytes && fread(bytes, 1, (size_t)length, f) == (size_t)length);
    fclose(f);
    *size = (size_t)length;
    return bytes;
}

int main(void) {
    const char *paths[] = {getenv("FIRESTAFF_THERON_TRACK02_US_RAW"),
                           getenv("FIRESTAFF_THERON_TRACK02_JP_RAW")};
    const char *card_path = getenv("FIRESTAFF_THERON_SYSCARD3_RAW");
    if (!paths[0] || !paths[1] || !card_path) return 77;
    size_t card_size;
    uint8_t *card = read_file(card_path, &card_size);
    for (int region = 0; region < 2; region++) {
        size_t raw_size, user_size;
        uint8_t *raw = read_file(paths[region], &raw_size), *user = NULL;
        const char *md5 = region ? THERON_TRACK02_MD5_JP_BIN : THERON_TRACK02_MD5_US_BIN;
        assert(theron_v1_track02_raw_bytes_match_md5(raw, raw_size, md5));
        assert(theron_dm1_user_data_alloc(raw, raw_size, &user, &user_size));
        TheronDm1Disc disc;
        assert(theron_dm1_disc_open(user, user_size, &disc));
        assert(disc.edition == (region ? THERON_DM1_EDITION_JP : THERON_DM1_EDITION_US));
        TheronDm1Shell *shell = theron_dm1_shell_create(&disc);
        assert(shell);
        TheronV1SceneJpBiosGlyphSource font;
        if (region) {
            assert(theron_v1_scene_jp_bios_glyph_read(raw, raw_size, md5, card, card_size, &font));
            assert(theron_dm1_shell_set_jp_font(shell, &font));
        }
        /* The original map cursor visits dungeons in this order. */
        static const int order[] = {0, 2, 5, 1, 4, 3, 6};
        for (int dungeon = 0; dungeon < 7; dungeon++) {
            uint8_t save[THERON_DM1_SAVE_SIZE] = {0};
            /* Mark the other dungeons complete to expose this destination. */
            save[0] = dungeon ? (uint8_t)(0x7f & ~(1u << dungeon)) : 0;
            if (dungeon == 6) save[0] = 0x3f;
            theron_dm1_shell_set_save(shell, save);
            theron_dm1_shell_start(shell, THERON_DM1_SHELL_QUEST_ITEM, dungeon);
            int cursor = 0;
            while (order[cursor] != dungeon) cursor++;
            TheronDm1ShellStatus status = THERON_DM1_SHELL_RUNNING;
            for (int frame = 0; frame < 10000 && status == THERON_DM1_SHELL_RUNNING; frame++) {
                unsigned held;
                if (frame < 700) held = frame % 30 < 2 ? THERON_DM1_BUTTON_I : 0;
                else if (frame < 700 + cursor * 60)
                    held = (frame - 700) % 60 < 2 ? THERON_DM1_BUTTON_DOWN : 0;
                else held = (frame - 700 - cursor * 60) % 30 < 2 ? THERON_DM1_BUTTON_I : 0;
                status = theron_dm1_shell_tick(shell, held);
                assert(!theron_dm1_shell_unknown_command(shell));
            }
            assert(status == THERON_DM1_SHELL_START_DUNGEON);
            assert(theron_dm1_shell_dungeon(shell) == dungeon);
        }
        theron_dm1_shell_destroy(shell);
        free(user);
        free(raw);
    }
    free(card);
    puts("PASS: seven original map destinations in both regions");
    return 0;
}
