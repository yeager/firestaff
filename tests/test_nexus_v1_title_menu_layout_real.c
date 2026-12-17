#include "nexus_v1_title_menu_layout.h"
#include "firestaff_x68k_media_receipt.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

int main(void)
{
    const char *path = getenv("FIRESTAFF_NEXUS_JAPANESE_DM_BIN");
    static uint8_t dm[555144];
    static const int label_x[] = {129, 128, 109};
    static const int label_y[] = {153, 165, 177};
    static const int marker_x[] = {104, 104, 85};
    static const int marker_y[] = {144, 156, 168};
    static const int marker_right[] = {191, 191, 211};
    static const int label_width[] = {64, 64, 104};
    Nexus_V1_TitleMenuLayoutSprite sprites[5], saved[5];
    char sha[65];
    FILE *f;
    unsigned row, frame;
    size_t i, n;
    if (!path) return 77;
    f = fopen(path, "rb");
    if (!f) return 1;
    n = fread(dm, 1, sizeof(dm), f);
    if (n != sizeof(dm) || fgetc(f) != EOF) { fclose(f); return 1; }
    fclose(f);
    if (firestaff_x68k_media_receipt_sha256_hex(dm, sizeof(dm), sha, sizeof(sha)) ||
        strcmp(sha, "3bbca125e0bfb486897e4926541e7c31adbff010d01a9b0c736637f432aad124"))
        return 1;
    {
        /* Frame boundaries observed in the continuous Ymir command trace. */
        static const int starts[] = {
            7980,7982,7985,7987,7990,7992,7995,7997,
            8000,8002,8005,8007,8010,8012,8015,8017
        };
        Nexus_V1_TitleMenuMarkerClock clock = {1, 4};
        int frame;
        size_t step = 0, image, palette;
        for (frame = 7980; frame < 8020; ++frame) {
            if (step + 1 < sizeof(starts)/sizeof(starts[0]) &&
                frame == starts[step + 1]) ++step;
            if (clock.frame != (1U + step) % 15U ||
                !nexus_v1_title_menu_marker_span(clock.frame, &image, &palette) ||
                image != 0xb76U + clock.frame * 0x150U || palette + 32U != image ||
                !nexus_v1_title_menu_marker_advance(&clock, 2)) return 1;
        }
        clock.frame = 14; clock.timer = 1;
        if (!nexus_v1_title_menu_marker_advance(&clock, 2) ||
            clock.frame != 0 || clock.timer != 4 ||
            nexus_v1_title_menu_marker_advance(&clock, 6) ||
            clock.frame != 0 || clock.timer != 4 ||
            nexus_v1_title_menu_marker_span(15, &image, &palette)) return 1;
    }
    for (row = 0; row < 3; ++row) {
        for (frame = 0; frame < NEXUS_V1_TITLE_MENU_MARKER_FRAMES; ++frame) {
            if (!nexus_v1_title_menu_layout(dm, sizeof(dm), row, frame, sprites, 5))
                return 1;
            n = 0;
            for (i = 0; i < 3; ++i) {
                if (i == row) {
                    const Nexus_V1_TitleMenuLayoutSprite *a = &sprites[n++];
                    const Nexus_V1_TitleMenuLayoutSprite *b = &sprites[n++];
                    if (a->sprite_id != 0x336 + frame || b->sprite_id != a->sprite_id ||
                        a->x != marker_x[i] || b->x != marker_right[i] ||
                        a->y != marker_y[i] || b->y != marker_y[i] ||
                        a->width != 24 || a->height != 24 ||
                        a->control_flags != 0 || b->control_flags != 0x10)
                        return 1;
                }
                if (sprites[n].sprite_id != 0x330 + 2*i ||
                    sprites[n].x != label_x[i] || sprites[n].y != label_y[i] ||
                    sprites[n].width != label_width[i] || sprites[n].height != 8 ||
                    sprites[n].control_flags != 0) return 1;
                ++n;
            }
            if (n != 5) return 1;
        }
    }
    memcpy(saved, sprites, sizeof(saved));
    if (nexus_v1_title_menu_layout(dm, sizeof(dm), 3, 0, sprites, 5) ||
        nexus_v1_title_menu_layout(dm, sizeof(dm), 0, 15, sprites, 5) ||
        nexus_v1_title_menu_layout(dm, sizeof(dm), 0, 0, sprites, 4) ||
        memcmp(saved, sprites, sizeof(saved))) return 1;
    dm[0] ^= 1;
    if (nexus_v1_title_menu_layout(dm, sizeof(dm), 0, 0, sprites, 5) ||
        memcmp(saved, sprites, sizeof(saved))) return 1;
    puts("PASS: Japanese DM.BIN menu layout, three selections and 15 marker frames");
    return 0;
}
