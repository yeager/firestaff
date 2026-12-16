#include "theron_v1_scene_direction_mode.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static void check(const char *path,const char *md5,bool jp)
{
    FILE *f=fopen(path,"rb"); assert(f && !fseek(f,0,SEEK_END));
    long len=ftell(f); assert(len>0 && !fseek(f,0,SEEK_SET));
    uint8_t *raw=malloc((size_t)len); assert(raw && fread(raw,1,(size_t)len,f)==(size_t)len);
    fclose(f);
    TheronV1SceneModeSource src={0};
    assert(theron_v1_scene_mode_source_read(raw,(size_t)len,md5,&src));
    assert(src.ready && src.jp==jp);
    assert(!theron_v1_scene_mode_source_read(raw,(size_t)len,"invalid",&src));
    free(raw);
    static const uint8_t rows[16]={255,0,1,2,3,255,4,255,5,6,255,255,7,255,255,255};
    static const uint8_t indexes[8]={2,3,3,0,3,1,1,1};
    assert(!memcmp(src.direction_to_row,rows,sizeof rows));
    assert(!memcmp(src.row_to_index,indexes,sizeof indexes));
    for (unsigned mode=0;mode<256u;++mode)
        for (unsigned input=0;input<256u;++input) {
            TheronV1SceneModeState s={0x12,0x34,0x56,0x78,(uint8_t)input},e=s;
            TheronV1SceneModeRoute r=theron_v1_scene_mode_begin(&src,&s,(uint8_t)mode);
            if (!mode || mode==255u) assert(r==THERON_MODE_INVALID);
            else if (mode==5u) assert(r==THERON_MODE_DEFER_FIVE);
            else {
                e.mode_290d=(uint8_t)mode;
                assert(r==THERON_MODE_CHECK);
                uint8_t index=0xaa;
                assert(theron_v1_scene_mode_finish(&src,&s,false,&index)==THERON_MODE_RETURN);
                assert(index==0xaa && !memcmp(&s,&e,sizeof s));
                unsigned row=rows[input>>4u];
                e.saved_290f=(uint8_t)mode; e.saved_2910=0x34;
                r=theron_v1_scene_mode_finish(&src,&s,true,&index);
                if (row==255u) assert(r==THERON_MODE_FALLBACK && index==3u);
                else assert(r==THERON_MODE_FIRST_INDEX && index==indexes[row]);
            }
            assert(!memcmp(&s,&e,sizeof s));
        }
}
int main(int argc,char **argv)
{
    if (argc!=9) return 77;
    check(argv[1],argv[2],true); check(argv[3],argv[4],true);
    check(argv[5],argv[6],false); check(argv[7],argv[8],false);
    puts("PASS: authentic regional mode dispatch and direction tables");
    return 0;
}
