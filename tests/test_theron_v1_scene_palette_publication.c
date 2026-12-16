#include "theron_v1_scene_palette_publication.h"
#include "theron_v1_scene_palette_owner.h"
#include "theron_v1_scene_media_internal.h"

#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static void verify(const char *path, const char *md5, bool jp)
{
    FILE *f = fopen(path,"rb");
    assert(f && !fseek(f,0,SEEK_END));
    long length = ftell(f);
    assert(length > 0 && !fseek(f,0,SEEK_SET));
    uint8_t *track = malloc((size_t)length);
    assert(track && fread(track,1,(size_t)length,f) == (size_t)length);
    fclose(f);
    TheronV1SceneMainDisplaySource display_source;
    TheronV1ScenePaletteOwnerSource palette_source;
    assert(theron_v1_scene_main_display_read(track,(size_t)length,md5,&display_source));
    assert(theron_v1_scene_palette_owner_read(track,(size_t)length,md5,&palette_source));
    /* Supply a source-derived test bank. This does not assert US live
     * mapping or that this source copy remains unchanged during gameplay. */
    uint8_t bank[8192], scratch[32], table[9] = {5,4,4,3,2,2,1,1,0};
    size_t user = (jp ? 0x81800u : 0x82000u) + 14u * 8192u;
    assert(scene_media_copy_user(track,(size_t)length,md5,user,bank,sizeof bank));
    free(track);
    TheronV1ScenePaletteBank view = {0x76u,bank,sizeof bank};
    TheronV1SceneMainDisplay display = {0};
    TheronV1SceneMainDisplayRam ram = {0};
    TheronV1SceneIrqPalette queue = {0x1234,0x100,7};
    TheronV1VcePalettePorts vce;
    theron_v1_vce_palette_init(&vce);
    uint8_t mpr = 0, selected = 0;
    assert(theron_v1_scene_base_index(&palette_source,0x68,3,table,sizeof table,&view,
        &mpr,&selected,scratch,&ram.palette_2dfe) == THERON_PALETTE_OWNER_DONE);
    assert(selected == 3 && ram.palette_2dfe == 1 && !memcmp(scratch,bank+0xc57,32));
    assert(theron_v1_scene_main_display_begin(&display,&display_source,&ram,0x68) ==
           THERON_MAIN_DISPLAY_CALL_A097);
    assert(theron_v1_scene_main_display_after_a097(&display,&ram) == THERON_MAIN_DISPLAY_MERGE);
    ram.pending_27a0 = 0x40;
    assert(theron_v1_scene_palette_publish_begin(&display,&ram,&queue) ==
           THERON_PALETTE_PUBLISH_CLEAR_COUNTER);
    assert(ram.redraw_2926 == 0x40 && !ram.pending_27a0 && ram.palette_2dfe == 1);
    assert(queue.source == 0x28bc && !queue.destination && queue.count == 16);
    /* IRQ can service the queue before the source clears the counter. */
    assert(theron_v1_scene_irq_palette_flush(&queue,scratch,sizeof scratch,&vce));
    for (unsigned i=0; i<16; ++i)
        assert(vce.colors[i] == ((scratch[2*i] | (scratch[2*i+1]<<8)) & 0x1ffu));
    assert(theron_v1_scene_palette_publish_finish(&display,&ram) == THERON_PALETTE_PUBLISH_DONE);
    assert(!ram.palette_2dfe && !queue.count);
    assert(theron_v1_scene_palette_publish_finish(&display,&ram) == THERON_PALETTE_PUBLISH_INVALID);
    assert(theron_v1_scene_main_display_begin(&display,&display_source,&ram,0x68) ==
           THERON_MAIN_DISPLAY_CALL_A097);
    assert(theron_v1_scene_main_display_after_a097(&display,&ram) == THERON_MAIN_DISPLAY_MERGE);
    queue = (TheronV1SceneIrqPalette){0x1234,0x100,7};
    assert(theron_v1_scene_palette_publish_begin(&display,&ram,&queue) == THERON_PALETTE_PUBLISH_DONE);
    assert(queue.source == 0x1234 && queue.destination == 0x100 && queue.count == 7);
}

int main(int argc, char **argv)
{
    if (argc != 3) return 77;
    bool jp = !strcmp(argv[2], THERON_TRACK02_MD5_JP_BIN) ||
              !strcmp(argv[2], THERON_TRACK02_MD5_JP_ISO);
    verify(argv[1], argv[2], jp);
    puts("PASS: authenticated base palette publication and IRQ flush");
    return 0;
}
