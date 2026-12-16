#include "theron_v1_scene_direction_select.h"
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
    TheronV1SceneDirectionSource source={0};
    assert(theron_v1_scene_direction_source_read(raw,(size_t)len,md5,&source));
    assert(source.ready && source.jp==jp);
    assert(!theron_v1_scene_direction_source_read(raw,(size_t)len,"invalid",&source));
    assert(source.ready && source.jp==jp);
    free(raw);
    for (unsigned input=0;input<256u;++input)
        for (unsigned v=0;v<256u;++v)
            for (unsigned aux=0;aux<256u;aux+=17u) {
                TheronV1SceneDirectionSelect s={(uint8_t)input,(uint8_t)v,
                    (uint8_t)(255u-v),(uint8_t)aux,0x55},e=s;
                TheronV1SceneDirectionSelection expected=THERON_SELECT_RECHECK;
                if (input&0x50u) {
                    unsigned selected=(input&0x40u)?255u-v:v;
                    expected=selected==255u?THERON_SELECT_RECHECK:
                        selected==0u?THERON_SELECT_IDLE:THERON_SELECT_MODE;
                } else if (input&0xa0u) {
                    e.aux_290e=(uint8_t)(aux+((input&0x80u)?-1:1));
                    e.zp_cb=e.aux_290e;
                    expected=THERON_SELECT_TURN_CHECK;
                }
                assert(theron_v1_scene_direction_select(&source,&s)==expected);
                assert(!memcmp(&s,&e,sizeof s));
            }
}
int main(int argc,char **argv)
{
    if (argc!=9) return 77;
    check(argv[1],argv[2],true); check(argv[3],argv[4],true);
    check(argv[5],argv[6],false); check(argv[7],argv[8],false);
    assert(theron_v1_scene_direction_select(NULL,NULL)==THERON_SELECT_INVALID);
    puts("PASS: authenticated regional selection and bounded direction cases");
    return 0;
}
