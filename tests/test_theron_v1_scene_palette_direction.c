#include "theron_v1_scene_palette_selector.h"
#include "theron_v1_track02.h"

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
    free(track);
    uint8_t bytes[8192]={0};
    TheronV1ScenePaletteBank bank={0x74,bytes,sizeof bytes};
    for (unsigned x=0;x<4;++x) {
        size_t tile=(jp?0xa91u:0xa65u)+2*x, ptr=(jp?0x971u:0x945u)+2*x;
        bytes[tile]=0x42; bytes[ptr]=0xf0; bytes[ptr+1]=0x17;
        TheronV1SceneDirectionPrefix prefix={0xff,0,0,0};
        assert(theron_v1_scene_direction_prefix(&source,(uint8_t)x,0x68,&bank,&prefix)==
               THERON_PALETTE_DIRECTION_CONTINUE_4F83);
        for (unsigned high=0;high<256;++high) {
            bytes[tile+1]=(uint8_t)high;
            TheronV1SceneDirectionContinuation out;
            assert(theron_v1_scene_direction_continue(&source,(uint8_t)x,&bank,&prefix,&out));
            unsigned reductions=high<128 ? 0u : (high-127u+31u)/32u;
            assert(out.low_2a==0x42 && out.offset_2b==(uint8_t)(high-32u*reductions) &&
                   out.bank_index_2c==12+reductions && out.x_doubled==2*x &&
                   out.pointer_3435==(uint16_t)(0x17f0u+(jp?0x6979u:0x694du)));
        }
        TheronV1SceneDirectionContinuation out={1,2,3,4,5};
        prefix.mpr3=0x75;
        assert(!theron_v1_scene_direction_continue(&source,(uint8_t)x,&bank,&prefix,&out));
        assert(out.pointer_3435==5);
    }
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
