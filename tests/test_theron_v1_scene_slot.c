#include "theron_v1_scene_slot.h"
#include "theron_v1_track02.h"

#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static void occupy(uint8_t *low, uint8_t *high, unsigned stage, unsigned dir)
{
    unsigned index = (4u*stage+dir)&255u;
    low[index] = 0xff;
    high[index] = 0x00;
}

int main(int argc, char **argv)
{
    FILE *f;
    long length;
    uint8_t *bytes, low[256], high[256];
    const char *md5;
    TheronV1SceneSlotSource source, unchanged;
    TheronV1SceneSlotSelection out, before;
    uint8_t desc[5] = {0,0,0,0x24,0x04};
    if (argc != 3 && argc != 4) return 2;
    bool us = argc == 4 && !strcmp(argv[3],"us");
    if (argc == 4 && !us && strcmp(argv[3],"jp")) return 2;
    md5 = !strcmp(argv[1],"iso") ? (us ? THERON_TRACK02_MD5_US_ISO : THERON_TRACK02_MD5_JP_ISO) :
          !strcmp(argv[1],"bin") ? (us ? THERON_TRACK02_MD5_US_BIN : THERON_TRACK02_MD5_JP_BIN) : NULL;
    if (!md5 || !(f = fopen(argv[2],"rb"))) return 2;
    if (fseek(f,0,SEEK_END) || (length = ftell(f)) <= 0 ||
        fseek(f,0,SEEK_SET)) { fclose(f); return 2; }
    bytes = malloc((size_t)length);
    if (!bytes || fread(bytes,1,(size_t)length,f) != (size_t)length) {
        free(bytes); fclose(f); return 2;
    }
    fclose(f);
    memset(&source,0xa5,sizeof source);
    unchanged=source;
    assert(!theron_v1_scene_slot_read(bytes,(size_t)length,
        us ? THERON_TRACK02_MD5_JP_BIN : THERON_TRACK02_MD5_US_BIN,&source));
    assert(!memcmp(&source,&unchanged,sizeof source));
    assert(theron_v1_scene_slot_read(bytes,(size_t)length,md5,&source));
    memset(low,0xff,sizeof low);
    memset(high,0xff,sizeof high);
    assert(theron_v1_scene_slot_select(&source,desc,5,1,13,low,high,256,&out)
           == THERON_SCENE_SLOT_SELECTED);
    assert(out.stage == 5 && out.index == 21 && out.next_cursor == 13);
    occupy(low,high,5,1);
    /* Stage 10 has mask $0004, and is tried before the cursor. */
    assert(theron_v1_scene_slot_select(&source,desc,5,1,13,low,high,256,&out)
           == THERON_SCENE_SLOT_SELECTED);
    assert(out.stage == 10 && out.index == 41 && out.next_cursor == 13);
    occupy(low,high,10,1);
    assert(theron_v1_scene_slot_select(&source,desc,5,1,13,low,high,256,&out)
           == THERON_SCENE_SLOT_SELECTED);
    assert(out.stage == 13 && out.index == 53 && out.next_cursor == 14);
    /* A free stage 10 is skipped when the descriptor has no matching mask. */
    memset(low,0xff,sizeof low);
    memset(high,0xff,sizeof high);
    desc[3] = 0x20;
    occupy(low,high,5,255);
    /* A non-FF low byte with FF high is also occupied. */
    low[(4u*255u+255u)&255u] = 0;
    assert(theron_v1_scene_slot_select(&source,desc,5,255,255,low,high,256,&out)
           == THERON_SCENE_SLOT_SELECTED);
    assert(out.stage == 0 && out.index == 255 && out.next_cursor == 1);
    /* All 64 distinct slots for a direction occupied, even across wrapping. */
    memset(low,0,sizeof low);
    memset(high,0xff,sizeof high);
    before = out;
    assert(theron_v1_scene_slot_select(&source,desc,5,2,13,low,high,256,&out)
           == THERON_SCENE_SLOT_EXHAUSTED);
    assert(!memcmp(&out,&before,sizeof out));
    assert(theron_v1_scene_slot_select(&source,desc,4,2,13,low,high,256,&out)
           == THERON_SCENE_SLOT_INVALID);
    assert(theron_v1_scene_slot_select(&source,desc,5,2,13,low,high,255,&out)
           == THERON_SCENE_SLOT_INVALID);
    assert(!memcmp(&out,&before,sizeof out));
    unchanged = source;
    bytes[(size_t)length / 2] ^= 1u;
    assert(!theron_v1_scene_slot_read(bytes,(size_t)length,md5,&source));
    assert(!memcmp(&source,&unchanged,sizeof source));
    free(bytes);
    return 0;
}
