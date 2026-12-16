#include "theron_v1_scene_pose_dispatch.h"
#include "theron_v1_track02.h"

#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

typedef struct {
    uint8_t bytes[2][8192];
    unsigned reads;
} Banks;

static bool view(void *ctx,uint8_t bank,TheronV1SceneGroundBank *out)
{
    Banks *banks=ctx;
    if (!banks || (bank!=0x74u && bank!=0x75u)) return false;
    ++banks->reads;
    *out=(TheronV1SceneGroundBank){bank,banks->bytes[bank-0x74u],8192u};
    return true;
}

static void check(const char *path,const char *md5,bool jp,bool raw)
{
    FILE *f=fopen(path,"rb"); assert(f && !fseek(f,0,SEEK_END));
    long length=ftell(f); assert(length>0 && !fseek(f,0,SEEK_SET));
    uint8_t *media=malloc((size_t)length); assert(media);
    assert(fread(media,1,(size_t)length,f)==(size_t)length); fclose(f);
    Banks *banks=calloc(1,sizeof *banks); assert(banks);
    for (unsigned bank=0;bank<2;++bank) for (unsigned i=0;i<8192u;++i) {
        size_t off=(jp?0x81800u:0x82000u)+(12u+bank)*8192u+i;
        size_t pos=raw ? off/2048u*2352u+16u+off%2048u :
                         off-(jp?224u:225u)*2048u;
        assert(pos<(size_t)length); banks->bytes[bank][i]=media[pos];
    }
    TheronV1ScenePoseDispatchSource source,unused;
    assert(theron_v1_scene_pose_dispatch_read(media,(size_t)length,md5,&source));
    assert(!theron_v1_scene_pose_dispatch_read(media,(size_t)length,"wrong",&unused));
    TheronV1ScenePosePostcopyLive copy={{7,11,0xff,0xff},0x0c,0,0x68,false};
    TheronV1ScenePoseDirectionLive live={0};
    live.base_0000=0x68; live.mpr3=0x75;
    TheronV1ScenePoseDispatchResult out,saved;
    for (unsigned i=0;i<=8188u;++i) {
        live.pointer_3a=(uint16_t)(0x6000u+i);
        live.active_count_da=(uint8_t)(i%5u);
        live.directions.facing_3f=(uint8_t)(i%4u);
        live.directions.delta_8a=0x33; live.directions.zero_a9=0x44;
        for (unsigned j=0;j<4;++j) {
            live.directions.current[j]=(uint8_t)(i+j*63u);
            live.directions.previous[j]=(uint8_t)(i*3u+j);
        }
        TheronV1ScenePoseDirections expected=live.directions;
        uint16_t target;
        assert(theron_v1_scene_pose_continue_direction(&source.continuation,
            banks->bytes[0][i+3u],live.active_count_da,0x68,false,&expected,&target));
        memset(&out,0x55,sizeof out);
        assert(theron_v1_scene_pose_dispatch(&source,&copy,&live,view,banks,&out)==
            THERON_POSE_DISPATCH_DRAW);
        assert(out.postcopy.xy.x==7 && out.postcopy.xy.y==11 &&
               out.postcopy.mpr3==0x74 && out.draw_target==target &&
               !memcmp(&out.directions,&expected,sizeof expected));
    }
    /* The external call may change the live mapping and pointer. */
    copy.status_a5=1;
    unsigned reads=banks->reads;
    assert(theron_v1_scene_pose_dispatch(&source,&copy,NULL,view,banks,&out)==
        THERON_POSE_DISPATCH_CALL_C70C);
    assert(out.postcopy.call_argument==0x11 && out.postcopy.mpr3==0x74 &&
        banks->reads==reads);
    live.pointer_3a=0x607bu; live.mpr3=0x75;
    TheronV1ScenePoseDirections expected=live.directions;
    uint16_t target;
    assert(theron_v1_scene_pose_continue_direction(&source.continuation,
        banks->bytes[1][0x7eu],live.active_count_da,0x68,false,&expected,&target));
    assert(theron_v1_scene_pose_dispatch_resume(&source,&live,view,banks,&out));
    assert(out.draw_target==target && !memcmp(&out.directions,&expected,sizeof expected));
    memset(&out,0x55,sizeof out); saved=out;
    live.pointer_3a=0x7ffdu;
    assert(!theron_v1_scene_pose_dispatch_resume(&source,&live,view,banks,&out));
    live.pointer_3a=0x6000; live.mpr3=0x76;
    assert(!theron_v1_scene_pose_dispatch_resume(&source,&live,view,banks,&out));
    live.mpr3=0x74; live.active_count_da=5;
    assert(!theron_v1_scene_pose_dispatch_resume(&source,&live,view,banks,&out));
    live.active_count_da=0; live.decimal_mode=true;
    assert(!theron_v1_scene_pose_dispatch_resume(&source,&live,view,banks,&out));
    copy.status_a5=0;
    assert(theron_v1_scene_pose_dispatch(&source,&copy,&live,view,banks,&out)==
        THERON_POSE_DISPATCH_INVALID);
    assert(!memcmp(&out,&saved,sizeof out));
    copy.copy.gate_00ba=0;
    reads=banks->reads;
    assert(theron_v1_scene_pose_dispatch(&source,&copy,NULL,view,banks,&out)==
        THERON_POSE_DISPATCH_SKIP_C2DC && banks->reads==reads);
    free(banks); free(media);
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
    puts("PASS: authenticated post-copy direction dispatch");
    return 0;
}
