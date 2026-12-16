#include "theron_v1_scene_palette_selector.h"
#include "theron_v1_scene_media_internal.h"

#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static void verify(const char *path, const char *md5, bool jp)
{
    FILE *f=fopen(path,"rb");
    assert(f && !fseek(f,0,SEEK_END));
    long length=ftell(f);
    assert(length>0 && !fseek(f,0,SEEK_SET));
    uint8_t *track=malloc((size_t)length);
    assert(track && fread(track,1,(size_t)length,f)==(size_t)length);
    fclose(f);
    TheronV1ScenePaletteSelectorSource source;
    assert(theron_v1_scene_palette_selector_read(track,(size_t)length,md5,&source));
    uint8_t offsets[14], table[9], bank[8192];
    size_t base=jp?0x81800u:0x82000u;
    assert(scene_media_copy_user(track,(size_t)length,md5,base+2*8192+0x28c,offsets,14));
    assert(scene_media_copy_user(track,(size_t)length,md5,base+2*8192+0x283,table,9));
    assert(scene_media_copy_user(track,(size_t)length,md5,base+12*8192,bank,sizeof bank));
    track[0]^=1;
    assert(!theron_v1_scene_palette_selector_read(track,(size_t)length,md5,&source));
    free(track);
    TheronV1ScenePaletteBank view={0x74,bank,sizeof bank};
    TheronV1SceneDirectionPrefix direction={0xff,0,0,0};
    assert(theron_v1_scene_direction_prefix(&source,2,0x68,&view,&direction)==
           THERON_DIRECTION_CONTINUE_4F83);
    size_t off=(jp?0x91du:0x8f1u)+2;
    assert(direction.direction_29==2 && direction.mpr3==0x74 &&
        direction.extent_2d==bank[off] && direction.extent_2e==bank[off+4]);
    assert(theron_v1_scene_direction_prefix(&source,2,0x68,NULL,&direction)==
           THERON_DIRECTION_UNCHANGED);
    assert(theron_v1_scene_direction_prefix(&source,4,0x68,&view,&direction)==
           THERON_DIRECTION_INVALID);
    uint8_t slots[8]={1,5,8,2,4,7,3,6}, b9=0,y=0;
    assert(theron_v1_scene_palette_selector_y(&source,slots,3,offsets,14,&b9,&y));
    assert(slots[0]==9 && slots[1]==7 && slots[7]==1 && b9==7 && y==8);
    uint8_t reverse[8]={1,5,8,2,4,7,3,6};
    assert(theron_v1_scene_palette_selector_y(&source,reverse,0xfd,offsets,14,&b9,&y));
    assert(b9==7 && y==6);
    uint8_t overflow[8]; memset(overflow,255,sizeof overflow);
    assert(theron_v1_scene_palette_selector_y(&source,overflow,0,offsets,14,&b9,&y));
    assert(overflow[0]==0 && b9==31 && y==8);
    uint8_t saved[8]; memcpy(saved,overflow,8);
    assert(!theron_v1_scene_palette_selector_y(&source,overflow,0xf2,offsets,14,&b9,&y));
    assert(!memcmp(saved,overflow,8));
    /* Feed the resulting Y to the existing owner with a controlled bank.
     * This tests the bridge, not a live US bank assignment. */
    TheronV1ScenePaletteOwnerSource owner;
    f=fopen(path,"rb"); assert(f && !fseek(f,0,SEEK_END));
    long n=ftell(f); assert(n>0 && !fseek(f,0,SEEK_SET));
    track=malloc((size_t)n); assert(track && fread(track,1,(size_t)n,f)==(size_t)n);
    fclose(f);
    assert(theron_v1_scene_palette_owner_read(track,(size_t)n,md5,&owner));
    free(track);
    uint8_t scratch[32], mpr=0, selected=255, counter=255;
    view.bank=0x76;
    assert(theron_v1_scene_base_index(&owner,0x68,y,table,9,&view,&mpr,
        &selected,scratch,&counter)==THERON_PALETTE_OWNER_DONE);
    assert(selected==table[8] && counter==0 && mpr==0x76);
}

int main(int argc, char **argv)
{
    if (argc != 3) return 77;
    bool jp = !strcmp(argv[2], THERON_TRACK02_MD5_JP_BIN) ||
              !strcmp(argv[2], THERON_TRACK02_MD5_JP_ISO);
    verify(argv[1], argv[2], jp);
    puts("PASS: authenticated regional palette projection");
    return 0;
}
