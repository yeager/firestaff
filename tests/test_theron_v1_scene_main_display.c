#include "theron_v1_scene_main_display.h"
#include "theron_v1_scene_irq_display_source.h"

#include <assert.h>
#include <stdio.h>
#include <stdlib.h>

int main(int argc, char **argv)
{
    if (argc != 3) return 77;
    FILE *f = fopen(argv[1], "rb");
    assert(f && !fseek(f, 0, SEEK_END));
    long length = ftell(f);
    assert(length > 0 && !fseek(f, 0, SEEK_SET));
    uint8_t *track = malloc((size_t)length);
    assert(track && fread(track, 1, (size_t)length, f) == (size_t)length);
    fclose(f);
    TheronV1SceneMainDisplaySource source;
    assert(theron_v1_scene_main_display_read(track, (size_t)length, argv[2], &source));
    track[0] ^= 1u;
    assert(!theron_v1_scene_main_display_read(track, (size_t)length, argv[2], &source));
    free(track);

    TheronV1SceneMainDisplay state = {0};
    TheronV1SceneMainDisplayRam ram = {0};
    ram.zp05 = 255; ram.zp06 = 1; ram.redraw_2926 = 0x80;
    assert(theron_v1_scene_main_display_begin(&state, &source, &ram, 0xfc) ==
           THERON_MAIN_DISPLAY_CALL_A097 && ram.mpr5 == 4);
    assert(theron_v1_scene_main_display_merge(&state, &ram) == THERON_MAIN_DISPLAY_INVALID);
    assert(theron_v1_scene_main_display_after_a097(&state, &ram) == THERON_MAIN_DISPLAY_MERGE);
    assert(!ram.zp05 && ram.zp06 == 2 && ram.irq_enabled);
    /* An IRQ or other source work may change these before the merge. */
    ram.pending_27a0 = 0x45; ram.palette_2dfe = 1;
    assert(theron_v1_scene_main_display_merge(&state, &ram) ==
           THERON_MAIN_DISPLAY_CALL_4398);
    assert(ram.redraw_2926 == 0xc5 && !ram.pending_27a0 && ram.palette_2dfe == 1);
    TheronV1SceneIrqPalette queue = {0};
    theron_v1_scene_irq_palette_init(&queue);
    assert(queue.source == 0x28bc && !queue.destination && queue.count == 16);
    assert(theron_v1_scene_main_display_after_4398(&state, &ram) ==
           THERON_MAIN_DISPLAY_DONE && !ram.palette_2dfe);
    assert(theron_v1_scene_main_display_begin(&state, &source, &ram, 0) ==
           THERON_MAIN_DISPLAY_CALL_A097);
    assert(theron_v1_scene_main_display_after_a097(&state, &ram) == THERON_MAIN_DISPLAY_MERGE);
    assert(theron_v1_scene_main_display_merge(&state, &ram) == THERON_MAIN_DISPLAY_DONE);
    assert(theron_v1_scene_main_display_after_4398(&state, &ram) == THERON_MAIN_DISPLAY_INVALID);
    puts("PASS: authenticated main display continuation");
    return 0;
}
