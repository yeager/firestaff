#include "theron_v1_boot_scene_cold_shadows_jp.h"
#include "theron_v1_track02.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static unsigned draws;
bool theron_v1_boot_scene_draw_c807_jp(const Theron_V1_BootProfile *profile,
    const Theron_V1_World *world,const TheronV1BootSceneRuntime *runtime,
    Theron_V1_VdcDevice *vdc,uint8_t mode,uint8_t bb,uint8_t *prev,
    uint8_t flags[6],uint8_t dir,const uint8_t rows[16])
{
    (void)profile; (void)world; (void)runtime; (void)vdc;
    assert(mode==1 && bb==0 && *prev==0xff && dir==0 && !rows[0]);
    assert(rows[1]==0xa5);
    ++draws; *prev=0; flags[0]&=0x7f;
    return true;
}

static void test(const char *path,const char *md5)
{
    FILE *f=fopen(path,"rb"); assert(f && !fseek(f,0,SEEK_END));
    long len=ftell(f); assert(len>0 && !fseek(f,0,SEEK_SET));
    uint8_t *media=malloc((size_t)len); assert(media);
    assert(fread(media,1,(size_t)len,f)==(size_t)len); fclose(f);
    TheronV1SceneColdShadowsSource source;
    assert(theron_v1_scene_cold_shadows_read_jp(media,(size_t)len,md5,&source));
    media[0]^=1;
    assert(!theron_v1_scene_cold_shadows_read_jp(media,(size_t)len,md5,&source));
    free(media);
    TheronV1SceneColdShadows s;
    memset(&s,0xa5,sizeof s);
    assert(theron_v1_scene_cold_shadows_start_jp(&source,&s));
    assert(s.previous_stage==0xff && s.direction[0]==0xa5 && s.rows[0]==0xa5);
    assert(!theron_v1_scene_cold_shadows_stage_jp(&source,&s,4));
    uint8_t flags[6]={0xff,1,2,3,4,5};
    unsigned n=draws;
    assert(!theron_v1_boot_scene_cold_draw_jp(&source,NULL,NULL,NULL,NULL,&s,flags,1,0));
    assert(theron_v1_scene_cold_shadows_stage_jp(&source,&s,0));
    assert(theron_v1_boot_scene_cold_draw_jp(&source,NULL,NULL,NULL,NULL,&s,flags,1,0));
    assert(draws==n+1 && s.previous_stage==0 && s.direction[0]==0 &&
        s.rows[0]==0 && s.direction[1]==0xa5 && s.rows[1]==0xa5 && flags[0]==0x7f);
    assert(!theron_v1_boot_scene_cold_draw_jp(&source,NULL,NULL,NULL,NULL,&s,flags,1,0));
    assert(draws==n+1);
    assert(theron_v1_scene_cold_shadows_stage_jp(&source,&s,3));
    assert(!s.direction[3] && !s.rows[3] && s.rows[2]==0xa5);
}

int main(void)
{
    const char *raw=getenv("FIRESTAFF_THERON_TRACK02_JP_RAW");
    const char *iso=getenv("FIRESTAFF_THERON_TRACK02_JP_ISO");
    if (!raw && !iso) return 77;
    if (raw) test(raw,THERON_TRACK02_MD5_JP_BIN);
    if (iso) test(iso,THERON_TRACK02_MD5_JP_ISO);
    puts("PASS: authenticated cold draw shadows and dispatch");
    return 0;
}
