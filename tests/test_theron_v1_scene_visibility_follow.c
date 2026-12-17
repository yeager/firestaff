#include "theron_v1_scene_visibility_follow.h"
#include "theron_v1_scene_visibility_sample.h"
#include "theron_v1_track02.h"
#ifdef NDEBUG
#undef NDEBUG
#endif
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

typedef struct {
    const uint8_t *media;
    size_t size;
    bool jp,iso,fail,short_view;
    uint8_t loaded[24], bytes[24][8192];
} Banks;

static bool view(void *context,uint8_t bank,TheronV1SceneGroundBank *out)
{
    Banks *b=context;
    if (b->fail || bank<0x68u || bank>0x7fu) return false;
    size_t user=(b->jp ? 0x81800u : 0x82000u)+(bank-0x68u)*8192u;
    unsigned slot=bank-0x68u;
    uint8_t *dest=b->bytes[slot];
    if (!b->loaded[slot]) {
        for (size_t i=0;i<8192u;++i) {
            size_t pos=user+i;
            pos=b->iso ? pos-(b->jp ? 224u : 225u)*2048u :
                pos/2048u*2352u+16u+pos%2048u;
            if (pos>=b->size) return false;
            dest[i]=b->media[pos];
        }
        b->loaded[slot]=1;
    }
    *out=(TheronV1SceneGroundBank){bank,dest,b->short_view ? 1u : 8192u};
    return true;
}

static void check(const char *path,const char *md5,bool jp,bool iso)
{
    FILE *f=fopen(path,"rb");
    assert(f && !fseek(f,0,SEEK_END));
    long length=ftell(f);
    assert(length>0 && !fseek(f,0,SEEK_SET));
    uint8_t *media=malloc((size_t)length);
    assert(media && fread(media,1,(size_t)length,f)==(size_t)length);
    fclose(f);
    TheronV1SceneVisibilityFollowSource source={0};
    assert(!theron_v1_scene_visibility_follow_read(media,16,md5,&source));
    assert(!theron_v1_scene_visibility_follow_read(media,(size_t)length,"invalid",&source));
    assert(theron_v1_scene_visibility_follow_read(media,(size_t)length,md5,&source));
    Banks *banks=calloc(1,sizeof *banks);
    assert(banks);
    banks->media=media; banks->size=(size_t)length; banks->jp=jp; banks->iso=iso;
    TheronV1SceneVisibilitySampleSource sample;
    assert(theron_v1_scene_visibility_sample_read(media,(size_t)length,md5,&sample));
    TheronV1SceneVisibilityStep step,step_saved;
    assert(theron_v1_scene_visibility_step(&source,0x0401,0x68,view,banks,&step)==
           THERON_VIS_STEP_REENTER);
    assert(step.follow.next_handle==0x0c05);
    assert(theron_v1_scene_visibility_step(&source,step.follow.next_handle,0x68,
           view,banks,&step)==THERON_VIS_STEP_REENTER);
    assert(step.follow.next_handle==0xfffe);
    assert(theron_v1_scene_visibility_step(&source,step.follow.next_handle,0x68,
           view,banks,&step)==THERON_VIS_STEP_FINISH);
    assert(theron_v1_scene_visibility_step(&source,0x3800,0x68,view,banks,&step)==
           THERON_VIS_STEP_DESCRIPTOR);
    step_saved=step;
    assert(theron_v1_scene_visibility_step(&source,0x0401,0x67,view,banks,&step)==
           THERON_VIS_STEP_INVALID);
    assert(!memcmp(&step,&step_saved,sizeof step));
    TheronV1SceneVisibilityFollow result, saved;
    TheronV1SceneVisibilitySample route;
    assert(theron_v1_scene_visibility_sample_handle(&sample,0x0401,&route)==
           THERON_VIS_SAMPLE_FOLLOW_C8C0);
    assert(theron_v1_scene_visibility_follow(&source,route.saved_a6,0x68,view,banks,&result));
    assert(theron_v1_scene_visibility_sample_handle(&sample,result.next_handle,&route)==
           THERON_VIS_SAMPLE_FOLLOW_C8C0);
    assert(theron_v1_scene_visibility_follow(&source,route.saved_a6,0x68,view,banks,&result));
    assert(theron_v1_scene_visibility_sample_handle(&sample,result.next_handle,&route)==
           THERON_VIS_SAMPLE_FINISH_C8CC);
    assert(theron_v1_scene_visibility_follow(&source,0x0401,0x68,view,banks,&result));
    assert(result.restored_handle==0x0401 && result.type==1 &&
        result.bank_3c==12 && result.mpr3==0x74 &&
        result.pointer_3a==(jp ? 0x75bdu : 0x7591u) &&
        result.next_handle==0x0c05);
    assert(theron_v1_scene_visibility_follow(&source,result.next_handle,0x68,view,banks,&result));
    assert(result.type==3 && result.mpr3==0x74 &&
        result.pointer_3a==(jp ? 0x77bbu : 0x778fu) &&
        result.next_handle==0xfffe);
    /* Independent existing ground scan agrees on the same source records. */
    for (unsigned type=0;type<4;++type) for (unsigned i=0;i<32;++i) {
        uint16_t handle=(uint16_t)((type<<10u)|i);
        TheronV1SceneGroundScan scan={handle,0x68,0x74,true};
        TheronV1SceneGroundScanStep step;
        assert(theron_v1_scene_ground_scan_step(&scan,&source.ground,view,banks,&step)==
               THERON_GROUND_SCAN_FOLLOW);
        assert(theron_v1_scene_visibility_follow(&source,handle,0x68,view,banks,&result));
        assert(result.pointer_3a==step.pointer && result.mpr3==step.bank &&
               result.next_handle==step.next_handle);
    }
    /* Check every possible handle against the actual regional table bytes.
     * Unsupported windows and banks must fail without changing the result. */
    TheronV1SceneGroundBank table;
    assert(view(banks,0x74,&table));
    unsigned t=jp ? 0x9e3u : 0x9b7u;
    for (unsigned h=0;h<65536u;++h) {
        unsigned type=(h>>10u)&15u;
        uint16_t start=(uint16_t)(table.bytes[t+0x10u+type] |
            (unsigned)table.bytes[t+0x20u+type]<<8u);
        uint16_t ptr=(uint16_t)(start+(h&0x3ffu)*table.bytes[t+type]);
        uint8_t bank=(uint8_t)(0x68u+table.bytes[t+0x30u+type]);
        bool valid=h!=0xfffeu && ptr>=0x6000u && ptr<=0x7ffeu &&
                   bank>=0x68u && bank<=0x7fu;
        TheronV1SceneVisibilityFollow actual={0},before=actual;
        assert(theron_v1_scene_visibility_follow(&source,(uint16_t)h,0x68,
               view,banks,&actual)==valid);
        if (!valid) { assert(!memcmp(&actual,&before,sizeof actual)); continue; }
        TheronV1SceneGroundBank record;
        assert(view(banks,bank,&record));
        unsigned offset=ptr-0x6000u;
        assert(actual.restored_handle==h && actual.type==type &&
               actual.pointer_3a==ptr && actual.mpr3==bank &&
               actual.next_handle==(uint16_t)(record.bytes[offset] |
                   (unsigned)record.bytes[offset+1u]<<8u));
    }
    saved=result;
    assert(!theron_v1_scene_visibility_follow(&source,0xfffe,0x68,view,banks,&result));
    assert(!theron_v1_scene_visibility_follow(&source,0x0401,0x67,view,banks,&result));
    banks->fail=true;
    assert(!theron_v1_scene_visibility_follow(&source,0x0401,0x68,view,banks,&result));
    banks->fail=false; banks->short_view=true;
    assert(!theron_v1_scene_visibility_follow(&source,0x0401,0x68,view,banks,&result));
    assert(!memcmp(&result,&saved,sizeof result));
    media[0]^=1;
    assert(!theron_v1_scene_visibility_follow_read(media,(size_t)length,md5,&source));
    free(banks); free(media);
}
int main(void)
{
    static const struct { const char *env,*md5; bool jp,iso; } variants[]={
        {"FIRESTAFF_THERON_TRACK02_JP_RAW",THERON_TRACK02_MD5_JP_BIN,true,false},
        {"FIRESTAFF_THERON_TRACK02_JP_ISO",THERON_TRACK02_MD5_JP_ISO,true,true},
        {"FIRESTAFF_THERON_TRACK02_RAW",THERON_TRACK02_MD5_US_BIN,false,false},
        {"FIRESTAFF_THERON_TRACK02_US_ISO",THERON_TRACK02_MD5_US_ISO,false,true}
    };
    bool ran=false;
    for (unsigned i=0;i<sizeof variants/sizeof variants[0];++i) {
        const char *path=getenv(variants[i].env);
        if (path) { check(path,variants[i].md5,variants[i].jp,variants[i].iso); ran=true; }
    }
    if (!ran) return 77;
    puts("PASS: authenticated visibility record follow");
    return 0;
}
