#include "theron_v1_scene_render_slot_scan.h"
#include "theron_v1_track02.h"

#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

int main(int argc, char **argv)
{
    if (argc != 3) return 2;
    bool jp=!strcmp(argv[1],"jp-bin") || !strcmp(argv[1],"jp-iso");
    const char *md5 = !strcmp(argv[1],"jp-bin") ? THERON_TRACK02_MD5_JP_BIN :
                      !strcmp(argv[1],"jp-iso") ? THERON_TRACK02_MD5_JP_ISO :
                      !strcmp(argv[1],"us-bin") ? THERON_TRACK02_MD5_US_BIN :
                      !strcmp(argv[1],"us-iso") ? THERON_TRACK02_MD5_US_ISO : NULL;
    FILE *f;
    if (!md5 || !(f = fopen(argv[2],"rb"))) return 2;
    if (fseek(f,0,SEEK_END)) { fclose(f); return 2; }
    long length = ftell(f);
    if (length <= 0 || fseek(f,0,SEEK_SET)) { fclose(f); return 2; }
    uint8_t *track = malloc((size_t)length);
    if (!track || fread(track,1,(size_t)length,f) != (size_t)length) {
        free(track); fclose(f); return 2;
    }
    fclose(f);
    TheronV1SceneRenderSlotScanSource source;
    assert((jp ? theron_v1_scene_render_slot_scan_read_jp :
        theron_v1_scene_render_slot_scan_read_us)(track,(size_t)length,md5,&source));
    bool (*begin)(const TheronV1SceneRenderSlotScanSource *,uint8_t,uint8_t,
        uint8_t,uint8_t,uint8_t,TheronV1SceneRenderSlotScanStart *)=
        jp ? theron_v1_scene_render_slot_scan_begin_jp : theron_v1_scene_render_slot_scan_begin_us;
    TheronV1SceneRenderSlotScanResult (*next)(const TheronV1SceneRenderSlotScanSource *,
        uint8_t,uint8_t,const uint8_t *,size_t,TheronV1SceneRenderSlotScanItem *)=
        jp ? theron_v1_scene_render_slot_scan_next_jp : theron_v1_scene_render_slot_scan_next_us;
    assert(!(jp ? theron_v1_scene_render_slot_scan_begin_us :
        theron_v1_scene_render_slot_scan_begin_jp)(&source,1,1,0,0,1,&(TheronV1SceneRenderSlotScanStart){0}));
    TheronV1SceneRenderSlotScanStart start, before;
    assert(begin(&source,1,1,0,0,1,&start));
    assert(start.x == 1 && start.y == 0 && start.direction == 0 &&
           start.cursor == 0 && start.busy == 0);
    before = start;
    assert(!begin(&source,0,1,0,0,1,&start));
    assert(!begin(&source,1,0,0,0,1,&start));
    assert(!begin(&source,1,5,0,0,1,&start));
    assert(!begin(&source,1,1,0,0,4,&start));
    assert(!memcmp(&start,&before,sizeof start));
    /* Replay the three observed slot stores from cold JP. Other slots
     * are controlled empty input for this isolated scan test. */
    uint8_t ram[THERON_SCENE_RENDER_SLOT_RAM_SIZE];
    memset(ram,0xff,sizeof ram);
    static const uint16_t handles[] = {0xd808,0xd807,0xd806};
    for (unsigned i = 0; i < 3; ++i) {
        unsigned index = 4u*(3u+i);
        ram[index] = (uint8_t)handles[i];
        ram[0x78u+index] = (uint8_t)(handles[i] >> 8u);
    }
    uint8_t cursor = start.cursor;
    TheronV1SceneRenderSlotScanItem item, previous;
    for (unsigned i = 0; i < 3; ++i) {
        assert(next(&source,start.direction,
            cursor,ram,sizeof ram,&item) == THERON_RENDER_SCAN_ITEM);
        assert(item.stage == 3u+i && item.index == 4u*(3u+i) &&
               item.handle == handles[i] && item.next_cursor == 4u+i);
        cursor = item.next_cursor;
    }
    previous = item;
    assert(next(&source,0,cursor,ram,
        sizeof ram,&item) == THERON_RENDER_SCAN_END);
    assert(next(&source,4,cursor,ram,
        sizeof ram,&item) == THERON_RENDER_SCAN_INVALID);
    assert(next(&source,0,31,ram,
        sizeof ram,&item) == THERON_RENDER_SCAN_INVALID);
    assert(next(&source,0,0,ram,
        sizeof ram-1,&item) == THERON_RENDER_SCAN_INVALID);
    assert(!memcmp(&previous,&item,sizeof item));
    /* Only $FFFF is empty. */
    ram[0] = 0xfe;
    assert(next(&source,0,0,ram,
        sizeof ram,&item) == THERON_RENDER_SCAN_ITEM && item.handle == 0xfffe);
    track[0] ^= 1u;
    assert(!(jp ? theron_v1_scene_render_slot_scan_read_jp :
        theron_v1_scene_render_slot_scan_read_us)(track,(size_t)length,md5,&source));
    free(track);
    return 0;
}
