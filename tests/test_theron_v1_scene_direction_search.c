#include "theron_v1_scene_direction_search.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>

static void check(const char *path,const char *md5,bool jp)
{
    FILE *f=fopen(path,"rb"); assert(f && !fseek(f,0,SEEK_END));
    long len=ftell(f); assert(len>0 && !fseek(f,0,SEEK_SET));
    uint8_t *raw=malloc((size_t)len); assert(raw && fread(raw,1,(size_t)len,f)==(size_t)len);
    fclose(f);
    TheronV1SceneSearchSource src={0};
    assert(theron_v1_scene_search_source_read(raw,(size_t)len,md5,&src));
    assert(src.ready && src.jp==jp);
    assert(!theron_v1_scene_search_source_read(raw,(size_t)len,"invalid",&src));
    free(raw);
    for (unsigned packed=0;packed<256u;++packed)
        for (unsigned coord=0;coord<256u;++coord) {
            TheronV1SceneSearchState s={7,99,(uint8_t)packed,(uint8_t)coord,0,0,0,0,0,0};
            assert(theron_v1_scene_search_begin(&src,&s)==THERON_SEARCH_CHECK);
            assert(s.aux_290e==0 && s.zp_ce==((packed&1u)*128u+coord/2u));
        }
    for (unsigned ce=0;ce<256u;++ce)
        for (unsigned cd=0;cd<256u;++cd) {
            TheronV1SceneSearchState s={7,99,(uint8_t)(ce>>7u),(uint8_t)(ce<<1u),0,0,0,0,0,0};
            assert(theron_v1_scene_search_begin(&src,&s)==THERON_SEARCH_CHECK);
            assert(s.zp_ce==ce);
            s.zp_cd=(uint8_t)cd;
            assert(theron_v1_scene_search_resume(&src,&s,THERON_SEARCH_NEGATIVE)==THERON_SEARCH_CHECK);
            assert(s.aux_290e==1);
            TheronV1SceneSearchRoute r=theron_v1_scene_search_resume(&src,&s,THERON_SEARCH_NONZERO);
            if (cd>=ce) {
                assert(r==THERON_SEARCH_ONE);
                assert(theron_v1_scene_search_resume(&src,&s,THERON_SEARCH_NONZERO)==THERON_SEARCH_INVALID);
            } else {
                assert(r==THERON_SEARCH_CHECK && s.aux_290e==19);
                assert(theron_v1_scene_search_resume(&src,&s,THERON_SEARCH_IS_ZERO)==THERON_SEARCH_CHECK);
                assert(s.aux_290e==18);
                s.zp_cd=(uint8_t)ce;
                assert(theron_v1_scene_search_resume(&src,&s,THERON_SEARCH_NONZERO)==THERON_SEARCH_CHECK);
                assert(s.stack_distance==0 && s.scratch_20cb==7 && s.scratch_20cc==18 && s.aux_290e==17);
                assert(theron_v1_scene_search_resume(&src,&s,THERON_SEARCH_NEGATIVE)==THERON_SEARCH_CHECK);
                assert(s.aux_290e==16);
                s.mode_290d=88; s.aux_290e=77;
                assert(theron_v1_scene_search_resume(&src,&s,THERON_SEARCH_IS_ZERO)==THERON_SEARCH_TAIL_CHECK);
                assert(s.mode_290d==7 && s.aux_290e==18);
                assert(theron_v1_scene_search_resume(&src,&s,THERON_SEARCH_NONZERO)==THERON_SEARCH_TAIL_RESULT);
            }
        }
    TheronV1SceneSearchState s={1,0,0,20,20,0,0,0,0,0};
    assert(theron_v1_scene_search_begin(&src,&s)==THERON_SEARCH_CHECK);
    assert(theron_v1_scene_search_resume(&src,&s,THERON_SEARCH_IS_ZERO)==THERON_SEARCH_ZERO);
    assert(theron_v1_scene_search_begin(&src,&s)==THERON_SEARCH_CHECK);
    s.zp_cd=5;
    assert(theron_v1_scene_search_resume(&src,&s,THERON_SEARCH_NONZERO)==THERON_SEARCH_CHECK);
    assert(theron_v1_scene_search_resume(&src,&s,THERON_SEARCH_NONZERO)==THERON_SEARCH_ONE);
    /* A smaller later distance returns one after recovering the prior stack byte. */
    assert(theron_v1_scene_search_begin(&src,&s)==THERON_SEARCH_CHECK);
    s.zp_cd=5;
    assert(theron_v1_scene_search_resume(&src,&s,THERON_SEARCH_NONZERO)==THERON_SEARCH_CHECK);
    s.zp_cd=15;
    assert(theron_v1_scene_search_resume(&src,&s,THERON_SEARCH_NONZERO)==THERON_SEARCH_CHECK);
    s.zp_cd=8;
    assert(theron_v1_scene_search_resume(&src,&s,THERON_SEARCH_NONZERO)==THERON_SEARCH_ONE);
    assert(s.zp_ce==5);
    /* Equal/larger distance restores the saved source pair and requests the tail. */
    assert(theron_v1_scene_search_begin(&src,&s)==THERON_SEARCH_CHECK);
    s.zp_cd=5;
    assert(theron_v1_scene_search_resume(&src,&s,THERON_SEARCH_NONZERO)==THERON_SEARCH_CHECK);
    s.zp_cd=15;
    assert(theron_v1_scene_search_resume(&src,&s,THERON_SEARCH_NONZERO)==THERON_SEARCH_CHECK);
    s.zp_cd=4;
    assert(theron_v1_scene_search_resume(&src,&s,THERON_SEARCH_NONZERO)==THERON_SEARCH_TAIL_CHECK);
    assert(s.zp_ce==5 && s.mode_290d==1 && s.aux_290e==19);
}
int main(int argc,char **argv)
{
    if (argc!=9) return 77;
    check(argv[1],argv[2],true); check(argv[3],argv[4],true);
    check(argv[5],argv[6],false); check(argv[7],argv[8],false);
    assert(theron_v1_scene_search_begin(NULL,NULL)==THERON_SEARCH_INVALID);
    puts("PASS: authenticated regional direction search boundaries");
    return 0;
}
