#include "theron_v1_track02.h"

#include "theron_v1_scene_pose_loop.h"

#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

typedef struct { uint8_t bytes[8192]; unsigned calls; bool fail; } Bank;
static bool view(void *ctx,uint8_t bank,TheronV1SceneGroundBank *out)
{
    Bank *b=ctx; ++b->calls;
    if (b->fail || bank!=0x74u) return false;
    *out=(TheronV1SceneGroundBank){bank,b->bytes,sizeof b->bytes};
    return true;
}
static void check(const char *path,const char *md5,bool jp,bool raw)
{
    FILE *f=fopen(path,"rb"); assert(f && !fseek(f,0,SEEK_END));
    long length=ftell(f); assert(length>0 && !fseek(f,0,SEEK_SET));
    uint8_t *media=malloc((size_t)length); assert(media);
    assert(fread(media,1,(size_t)length,f)==(size_t)length); fclose(f);
    TheronV1ScenePoseLoopSource source;
    assert(theron_v1_scene_pose_loop_read(media,(size_t)length,md5,&source));
    assert(!theron_v1_scene_pose_loop_read(media,16u,md5,&source));
    assert(!theron_v1_scene_pose_loop_read(media,(size_t)length,"invalid",&source));
    Bank *b=calloc(1,sizeof *b); assert(b);
    size_t off=(jp?0x81800u:0x82000u)+12u*8192u;
    for (unsigned i=0;i<8192u;++i,++off) {
        size_t pos=raw ? off/2048u*2352u+16u+off%2048u : off-(jp?224u:225u)*2048u;
        assert(pos<(size_t)length); b->bytes[i]=media[pos];
    }
    for (unsigned tile=0;tile<256u;++tile) {
        TheronV1ScenePoseLoopRoute expected=(tile&0xe0u)!=0xa0u ?
            THERON_POSE_LOOP_OTHER_C332 : !(tile&8u) ?
            THERON_POSE_LOOP_EXIT_C446 : THERON_POSE_LOOP_LOOKUP_502F;
        assert(theron_v1_scene_pose_loop_tile(&source,(uint8_t)tile)==expected);
    }
    const unsigned starts_jp[]={0x753b,0x75b7,0x774f,0x7793};
    const unsigned starts_us[]={0x750f,0x758b,0x7723,0x7767};
    const unsigned stride[]={4,6,4,8},count[]={31,68,17,0};
    TheronV1SceneRecordPoseState before={0};
    for (unsigned t=0;t<4u;++t) for (unsigned i=0;i<(t==3u?(jp?269u:275u):count[t]);++i) {
        uint16_t handle=(uint16_t)((t<<10u)|i);
        unsigned ptr=(jp?starts_jp[t]:starts_us[t])+i*stride[t];
        const uint8_t *record=b->bytes+ptr-0x6000u;
        unsigned type=(record[3]>>5u)&3u;
        for (unsigned ad=0;ad<6u;++ad) for (unsigned mask=0;mask<4u;++mask) {
            TheronV1ScenePoseLoopResult result;
            TheronV1ScenePoseLoopRoute expected=(type==1u && ad!=4u) ||
                (mask!=3u && !(type&mask)) ?
                THERON_POSE_LOOP_EXIT_C446 : THERON_POSE_LOOP_DECODE_C27A;
            assert(theron_v1_scene_pose_loop_after_lookup(&source,0xa8u,(uint8_t)ad,
                (uint8_t)mask,0x68u,handle,0x7fe8u,&before,view,b,&result)==expected);
            assert(result.handle_36==handle && result.pointer_3a==ptr &&
                result.mpr3==0x74u && result.bank_ae==12u &&
                result.counter_after_lookup==0x7fe8u && result.descriptor_type==type);
            if (expected==THERON_POSE_LOOP_DECODE_C27A) {
                assert(result.pose.x_00b4==(record[2]&31u));
                assert(result.pose.y_00b5==((record[2]>>5u)|((record[3]&3u)<<3u)));
                assert(result.pose.value_00b0==record[5]);
            } else assert(!result.pose.x_00b4 && !result.pose.y_00b5 &&
                          !result.pose.value_00b0 && !result.pose.repeat_00a6);
        }
    }
    TheronV1ScenePoseLoopResult result, saved;
    memset(&result,0x55,sizeof result); saved=result;
    unsigned calls=b->calls;
    assert(theron_v1_scene_pose_loop_after_lookup(&source,0xa0,4,1,0x68,0x400,0,
        &before,view,b,&result)==THERON_POSE_LOOP_INVALID);
    assert(b->calls==calls && !memcmp(&saved,&result,sizeof result));
    b->fail=true;
    assert(theron_v1_scene_pose_loop_after_lookup(&source,0xa8,4,1,0x68,0x400,0,
        &before,view,b,&result)==THERON_POSE_LOOP_INVALID);
    assert(!memcmp(&saved,&result,sizeof result));
    free(b); free(media);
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
    puts("PASS: authentic regional descriptor loop and lookup scratch");
    return 0;
}
