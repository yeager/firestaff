#include "theron_v1_scene_turn_validate.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static TheronV1SceneTurnRoute expected(unsigned cb,unsigned a,unsigned b)
{
    unsigned v=(cb&128u)?a:b;
    return v==255u?THERON_TURN_RECHECK:v==0u?THERON_TURN_IDLE:THERON_TURN_MODE;
}

static void check(const char *path,const char *md5,bool jp)
{
    FILE *f=fopen(path,"rb"); assert(f && !fseek(f,0,SEEK_END));
    long len=ftell(f); assert(len>0 && !fseek(f,0,SEEK_SET));
    uint8_t *raw=malloc((size_t)len); assert(raw && fread(raw,1,(size_t)len,f)==(size_t)len);
    fclose(f);
    TheronV1SceneTurnSource src={0};
    assert(theron_v1_scene_turn_source_read(raw,(size_t)len,md5,&src));
    assert(src.ready && src.jp==jp);
    assert(!theron_v1_scene_turn_source_read(raw,(size_t)len,"invalid",&src));
    free(raw);
    for (unsigned cb=0;cb<256u;++cb)
        for (unsigned v=0;v<256u;++v) {
            TheronV1SceneTurnState s={(uint8_t)cb,0,0x42,0x55,(uint8_t)v,(uint8_t)(255u-v)},e=s;
            e.zp_cb=(uint8_t)cb;
            assert(theron_v1_scene_turn_begin(&src,&s)==expected(cb,v,255u-v));
            assert(!memcmp(&s,&e,sizeof s));
            s.mode_290d=e.mode_290d=1;
            assert(theron_v1_scene_turn_begin(&src,&s)==THERON_TURN_NEEDS_CHECK);
            assert(!memcmp(&s,&e,sizeof s));
            for (unsigned c=0;c<3u;++c) {
                TheronV1SceneTurnState post=s,w=e;
                TheronV1SceneTurnRoute route;
                if (c==0) route=THERON_TURN_RETRY;
                else if (c==1) route=THERON_TURN_RETURN;
                else {
                    w.aux_290e=w.saved_2910;
                    route=expected(cb,v,255u-v);
                }
                assert(theron_v1_scene_turn_finish(&src,&post,(TheronV1SceneTurnCheck)c)==route);
                assert(!memcmp(&post,&w,sizeof post));
            }
        }
}
int main(int argc,char **argv)
{
    if (argc!=9) return 77;
    check(argv[1],argv[2],true); check(argv[3],argv[4],true);
    check(argv[5],argv[6],false); check(argv[7],argv[8],false);
    assert(theron_v1_scene_turn_begin(NULL,NULL)==THERON_TURN_INVALID);
    assert(theron_v1_scene_turn_finish(NULL,NULL,THERON_CHECK_ZERO)==THERON_TURN_INVALID);
    puts("PASS: authentic regional turn validation and bounded branches");
    return 0;
}
