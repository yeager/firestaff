#include "theron_v1_scene_pose_postcopy.h"
#include "theron_v1_track02.h"

#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static void check(const char *path,const char *md5)
{
    FILE *f=fopen(path,"rb"); assert(f && !fseek(f,0,SEEK_END));
    long length=ftell(f); assert(length>0 && !fseek(f,0,SEEK_SET));
    uint8_t *media=malloc((size_t)length); assert(media);
    assert(fread(media,1,(size_t)length,f)==(size_t)length); fclose(f);
    TheronV1ScenePosePostcopySource source;
    assert(theron_v1_scene_pose_postcopy_read(media,(size_t)length,md5,&source));
    assert(!theron_v1_scene_pose_postcopy_read(media,(size_t)length,"wrong",&source));
    TheronV1ScenePosePostcopyLive live={{7,11,0xff,0xff},0x0c,0,0x68,false};
    TheronV1ScenePosePostcopyResult result,saved;
    assert(theron_v1_scene_pose_postcopy(&source,&live,&result)==
        THERON_POSE_POSTCOPY_CONTINUE_C2C4);
    assert(result.xy.x==7 && result.xy.y==11 && result.mpr3==0x74);
    live.status_a5=0x80;
    assert(theron_v1_scene_pose_postcopy(&source,&live,&result)==
        THERON_POSE_POSTCOPY_CALL_C70C);
    assert(result.xy.x==7 && result.xy.y==11 && result.mpr3==0x74 &&
        result.call_argument==0x11);
    live.bank_ae=0xf0;
    assert(theron_v1_scene_pose_postcopy(&source,&live,&result)==
        THERON_POSE_POSTCOPY_CALL_C70C && result.mpr3==0x58);
    memset(&result,0x55,sizeof result); saved=result;
    live.decimal_mode=true;
    assert(theron_v1_scene_pose_postcopy(&source,&live,&result)==
        THERON_POSE_POSTCOPY_INVALID && !memcmp(&result,&saved,sizeof result));
    live.decimal_mode=false; live.base_0000=0x69;
    assert(theron_v1_scene_pose_postcopy(&source,&live,&result)==
        THERON_POSE_POSTCOPY_INVALID && !memcmp(&result,&saved,sizeof result));
    live.copy.gate_00bb=0xfe;
    assert(theron_v1_scene_pose_postcopy(&source,&live,&result)==
        THERON_POSE_POSTCOPY_SKIP_C2DC);
    live.copy.gate_00bb=0xff; live.copy.gate_00ba=0xfe;
    assert(theron_v1_scene_pose_postcopy(&source,&live,&result)==
        THERON_POSE_POSTCOPY_SKIP_C2DC);
    free(media);
}

int main(void)
{
    static const struct { const char *env,*md5; } variants[]={
        {"FIRESTAFF_THERON_TRACK02_JP_RAW",THERON_TRACK02_MD5_JP_BIN},
        {"FIRESTAFF_THERON_TRACK02_JP_ISO",THERON_TRACK02_MD5_JP_ISO},
        {"FIRESTAFF_THERON_TRACK02_US_RAW",THERON_TRACK02_MD5_US_BIN},
        {"FIRESTAFF_THERON_TRACK02_US_ISO",THERON_TRACK02_MD5_US_ISO}
    };
    bool ran=false;
    for (unsigned i=0;i<4;++i) {
        const char *path=getenv(variants[i].env);
        if (!path) continue;
        check(path,variants[i].md5);
        ran=true;
    }
    if (!ran) return 77;
    puts("PASS: authenticated post-copy dispatch, mapping and gate");
    return 0;
}
