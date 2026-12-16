#include "theron_v1_track02.h"

#include "theron_v1_scene_pose_continue.h"

#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static void check(const char *path,const char *md5,bool jp,bool raw)
{
    FILE *f=fopen(path,"rb"); assert(f && !fseek(f,0,SEEK_END));
    long length=ftell(f); assert(length>0 && !fseek(f,0,SEEK_SET));
    uint8_t *media=malloc((size_t)length); assert(media);
    assert(fread(media,1,(size_t)length,f)==(size_t)length); fclose(f);
    TheronV1ScenePoseContinueSource source;
    assert(theron_v1_scene_pose_continue_read(media,(size_t)length,md5,&source));
    assert(source.jp==jp);
    assert(!theron_v1_scene_pose_continue_read(media,16u,md5,&source));
    assert(!theron_v1_scene_pose_continue_read(media,(size_t)length,"invalid",&source));
    size_t off=(jp?0x81800u:0x82000u)+12u*8192u+
               ((jp?0x75b7u:0x758bu)&8191u)+3u;
    size_t pos=raw ? off/2048u*2352u+16u+off%2048u : off-(jp?224u:225u)*2048u;
    assert(pos<(size_t)length);
    uint8_t record3=media[pos];
    assert(record3==0x74u);
    TheronV1ScenePoseDirections state={
        .facing_3f=1,.delta_8a=0x55,.zero_a9=0x77,
        .current={0,1,2,3},.previous={3,2,1,0}
    };
    uint16_t target=0;
    assert(theron_v1_scene_pose_continue_direction(&source,record3,4,0x68,false,&state,&target));
    assert(target==(jp?0xdbfau:0xdc0du) && state.facing_3f==1u &&
           state.delta_8a==0x55u && state.zero_a9==0u);
    /* Exhaustive direction arithmetic, including carry between the two ADCs.
     * These boundary fixtures are CPU inputs, not invented game assets. */
    for (unsigned byte=0;byte<256u;++byte) for (unsigned old=0;old<4u;++old)
        for (unsigned count=0;count<=4u;++count) {
            TheronV1ScenePoseDirections before={
                .facing_3f=(uint8_t)old,.delta_8a=0x55,.zero_a9=0x77,
                .current={0,3,253,255},.previous={3,2,255,1}
            };
            state=before;
            assert(theron_v1_scene_pose_continue_direction(&source,(uint8_t)byte,
                        (uint8_t)count,0x68,false,&state,&target));
            unsigned next=(byte>>2u)&3u;
            if (!(byte&16u)) next=(next+old)&3u;
            assert(state.facing_3f==next && state.zero_a9==0u);
            unsigned delta=(next+4u-old)&3u;
            assert(state.delta_8a==(next==old?0x55u:delta));
            for (unsigned i=0;i<4u;++i) {
                unsigned sum=before.current[i]+delta;
                unsigned cur=(next!=old && i<count)?sum&3u:before.current[i];
                unsigned prev=(next!=old && i<count)?
                    (before.previous[i]+delta+(sum>>8u))&3u:before.previous[i];
                assert(state.current[i]==cur && state.previous[i]==prev);
            }
        }
    state=(TheronV1ScenePoseDirections){.facing_3f=4};
    TheronV1ScenePoseDirections saved=state; target=0x1234;
    assert(!theron_v1_scene_pose_continue_direction(&source,0,1,0x68,false,&state,&target));
    assert(!memcmp(&state,&saved,sizeof state) && target==0x1234);
    state.facing_3f=1; saved=state;
    assert(!theron_v1_scene_pose_continue_direction(&source,0,5,0x68,false,&state,&target));
    assert(!theron_v1_scene_pose_continue_direction(&source,0,1,0x68,true,&state,&target));
    assert(!theron_v1_scene_pose_continue_direction(&source,0,1,0x69,false,&state,&target));
    assert(!memcmp(&state,&saved,sizeof state) && target==0x1234);
    for (unsigned n=0;n<65536u;++n) {
        uint16_t counter=(uint16_t)n;
        assert(theron_v1_scene_pose_continue_resume(&source,1,&counter)==THERON_POSE_CONTINUE_EXIT);
        assert(counter==n);
        uint16_t expected=(uint16_t)(n-1u);
        assert(theron_v1_scene_pose_continue_resume(&source,0,&counter)==
            (expected?THERON_POSE_CONTINUE_SCAN:THERON_POSE_CONTINUE_EXIT));
        assert(counter==expected);
    }
    free(media);
}
int main(void)
{
    static const struct { const char *env,*md5; bool jp,raw; } variants[]={
        {"FIRESTAFF_THERON_TRACK02_JP_RAW",THERON_TRACK02_MD5_JP_BIN,true,true},
        {"FIRESTAFF_THERON_TRACK02_JP_ISO",THERON_TRACK02_MD5_JP_ISO,true,false},
        {"FIRESTAFF_THERON_TRACK02_US_RAW",THERON_TRACK02_MD5_US_BIN,false,true},
        {"FIRESTAFF_THERON_TRACK02_US_ISO",THERON_TRACK02_MD5_US_ISO,false,false}
    };
    bool ran=false;
    for (unsigned i=0;i<4;++i) {
        const char *path=getenv(variants[i].env);
        if (!path) continue;
        check(path,variants[i].md5,variants[i].jp,variants[i].raw);
        ran=true;
    }
    if (!ran) return 77;
    puts("PASS: authentic regional post-copy direction and bounded chain continuation");
    return 0;
}
