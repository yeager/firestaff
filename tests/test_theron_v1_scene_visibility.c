#include "theron_v1_scene_visibility.h"
#include "theron_v1_track02.h"
#ifdef NDEBUG
#undef NDEBUG
#endif
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static void check(const char *path, const char *md5)
{
    FILE *f=fopen(path,"rb");
    assert(f && !fseek(f,0,SEEK_END));
    long length=ftell(f);
    assert(length>0 && !fseek(f,0,SEEK_SET));
    uint8_t *media=malloc((size_t)length);
    assert(media && fread(media,1,(size_t)length,f)==(size_t)length);
    fclose(f);
    TheronV1SceneVisibilitySource source={0};
    assert(!theron_v1_scene_visibility_read(media,16,md5,&source));
    assert(!theron_v1_scene_visibility_read(media,(size_t)length,"invalid",&source));
    assert(theron_v1_scene_visibility_read(media,(size_t)length,md5,&source));
    TheronV1SceneStageSlot slots[4]={{0}};
    TheronV1SceneVisibilityStart result, saved;
    slots[0].direction=2; slots[0].bound_2977=1;
    slots[1].direction=0; slots[1].bound_297b=0x80;
    slots[2].direction=2; slots[2].bound_2977=0;
    slots[3].direction=3; slots[3].bound_2977=8;
    assert(theron_v1_scene_visibility_start(&source,0xffff,2,3,2,3,slots,3,&result));
    assert(result.ba==2 && result.bb==0 && result.b8==3 && result.b9==0 &&
           result.b6==2 && result.b7==3 && result.aa==0 && result.ad==0xfe);
    assert(result.ae[0]==1 && result.ae[1]==0 && result.ae[2]==3 && result.ae[3]==0);
    saved=result;
    assert(!theron_v1_scene_visibility_start(&source,0xfffe,2,3,2,3,slots,3,&result));
    assert(!theron_v1_scene_visibility_start(&source,0xffff,2,3,2,3,slots,5,&result));
    assert(!memcmp(&result,&saved,sizeof result));
    /* JP frame 4647 at $C79B. Stage 0 has direction 1 and bounds $00AF.
     * Other slots are inactive because the live count is one. */
    memset(slots,0,sizeof slots);
    slots[0].direction=1; slots[0].bound_2977=0xaf;
    assert(theron_v1_scene_visibility_start(&source,0xffff,2,3,2,3,slots,1,&result));
    assert(result.ae[0]==0 && result.ae[1]==2 && result.ae[2]==0 && result.ae[3]==0);
    uint8_t ac=0x77;
    assert(theron_v1_scene_visibility_neighbor(&source,2,3,2,3,&ac)==THERON_VIS_SAMPLE_C852 && ac==0);
    assert(theron_v1_scene_visibility_neighbor(&source,3,3,2,3,&ac)==THERON_VIS_ADJACENT_C7F4 && ac==1);
    assert(theron_v1_scene_visibility_neighbor(&source,2,2,2,3,&ac)==THERON_VIS_ADJACENT_C7F4 && ac==0);
    ac=0x77;
    assert(theron_v1_scene_visibility_neighbor(&source,0,0,0x80,0,&ac)==THERON_VIS_SAMPLE_C852 && ac==0x77);
    /* Source arithmetic tests the sign of the byte subtraction, then
     * adds the two magnitudes modulo 256. Include wraparound. */
    for (unsigned x=0;x<256;++x) for (unsigned y=0;y<256;++y) {
        uint8_t dx=(uint8_t)x, dy=(uint8_t)y;
        if (dx&128u) dx=(uint8_t)(256u-dx);
        if (dy&128u) dy=(uint8_t)(256u-dy);
        TheronV1SceneVisibilityRoute route=theron_v1_scene_visibility_neighbor(
            &source,(uint8_t)x,(uint8_t)y,0,0,&ac);
        assert(ac==dx);
        assert(route==((uint8_t)(dx+dy)==1 ? THERON_VIS_ADJACENT_C7F4 : THERON_VIS_SAMPLE_C852));
    }
    const uint8_t b2[4]={1,2,3,4};
    TheronV1SceneVisibilityResume resume={0}, before=resume;
    assert(!theron_v1_scene_visibility_resume(&source,0,2,3,b2,&resume));
    assert(!memcmp(&resume,&before,sizeof resume));
    assert(theron_v1_scene_visibility_resume(&source,1,255,3,b2,&resume));
    assert(resume.a9==255 && resume.bb==0 && resume.a8==3 &&
           resume.b9==3 && !resume.aa && !memcmp(resume.ae,b2,4));
    media[0]^=1;
    assert(!theron_v1_scene_visibility_read(media,(size_t)length,md5,&source));
    free(media);
}
static unsigned value(const char *line,const char *key)
{
    const char *p=strstr(line,key); unsigned v;
    assert(p && sscanf(p+strlen(key),"%x",&v)==1); return v;
}
static void bytes(const char *line,const char *key,uint8_t *out,unsigned n)
{
    const char *p=strstr(line,key); assert(p); p+=strlen(key);
    for (unsigned i=0;i<n;++i) {
        unsigned v; assert(sscanf(p+2*i,"%2x",&v)==1); out[i]=(uint8_t)v;
    }
}
static void trace(const char *path)
{
    FILE *f=fopen(path,"r"); assert(f);
    char line[1024]; TheronV1SceneStageSlot slots[4]={{0}};
    TheronV1SceneVisibilitySource source={0};
    /* The source default AE bytes are supplied by the authenticated reader
     * in check(); this trace uses the same source. */
    const char *media_path=getenv("FIRESTAFF_THERON_TRACK02_JP_RAW");
    assert(media_path);
    FILE *media=fopen(media_path,"rb"); assert(media && !fseek(media,0,SEEK_END));
    long length=ftell(media); assert(length>0 && !fseek(media,0,SEEK_SET));
    uint8_t *data=malloc((size_t)length); assert(data);
    assert(fread(data,1,(size_t)length,media)==(size_t)length); fclose(media);
    assert(theron_v1_scene_visibility_read(data,(size_t)length,
        THERON_TRACK02_MD5_JP_BIN,&source)); free(data);
    unsigned starts=0,neighbors=0,returns=0;
    TheronV1SceneVisibilityStart start={0};
    while (fgets(line,sizeof line,f)) {
        unsigned pc=value(line,"pc=");
        if (pc==0xc789) {
            uint8_t directions[4],bounds[8];
            bytes(line,"directions=",directions,4); bytes(line,"bounds=",bounds,8);
            for (unsigned i=0;i<4;++i) {
                slots[i].direction=directions[i];
                slots[i].bound_2977=bounds[i]; slots[i].bound_297b=bounds[i+4];
            }
            TheronV1SceneVisibilityStart r;
            assert(theron_v1_scene_visibility_start(&source,(uint16_t)value(line,"handle="),
                (uint8_t)value(line,"x="),(uint8_t)value(line,"y="),
                (uint8_t)value(line,"b6="),(uint8_t)value(line,"b7="),
                slots,(uint8_t)value(line,"count="),&r));
            assert(r.ba==value(line,"ba=") && r.b8==value(line,"b8=") &&
                   r.b6==value(line,"b6=") && r.b7==value(line,"b7=") &&
                   r.aa==value(line,"aa="));
            start=r; ++starts;
        } else if (pc==0xc79b && value(line,"x=")==4) {
            uint8_t ae[4]; bytes(line,"ae=",ae,4);
            assert(start.ad==value(line,"ad=") && !memcmp(start.ae,ae,4));
        } else if (pc==0xc7d4) {
            uint8_t ac=0;
            assert(theron_v1_scene_visibility_neighbor(&source,(uint8_t)value(line,"ba="),
                (uint8_t)value(line,"b8="),(uint8_t)value(line,"b6="),
                (uint8_t)value(line,"b7="),&ac)==THERON_VIS_SAMPLE_C852);
            ++neighbors;
        } else if (pc==0xc8e9) {
            uint8_t b2[4]={0}; TheronV1SceneVisibilityResume result;
            assert(value(line,"a=")==0 && !value(line,"aa="));
            assert(!theron_v1_scene_visibility_resume(&source,0,0,0,b2,&result));
            ++returns;
        }
    }
    assert(!ferror(f)); fclose(f);
    assert(starts==1 && neighbors==1 && returns==1);
}

int main(int argc,char **argv)
{
    if (argc==2 && !strcmp(argv[1],"--trace")) {
        const char *path=getenv("FIRESTAFF_THERON_VISIBILITY_TRACE");
        if (!path || !getenv("FIRESTAFF_THERON_TRACK02_JP_RAW")) return 77;
        trace(path); return 0;
    }
    if (argc!=1) return 2;
    static const struct { const char *env,*md5; } variants[]={
        {"FIRESTAFF_THERON_TRACK02_JP_RAW",THERON_TRACK02_MD5_JP_BIN},
        {"FIRESTAFF_THERON_TRACK02_JP_ISO",THERON_TRACK02_MD5_JP_ISO},
        {"FIRESTAFF_THERON_TRACK02_RAW",THERON_TRACK02_MD5_US_BIN},
        {"FIRESTAFF_THERON_TRACK02_US_ISO",THERON_TRACK02_MD5_US_ISO}
    };
    bool ran=false;
    for (unsigned i=0;i<sizeof variants/sizeof variants[0];++i) {
        const char *p=getenv(variants[i].env);
        if (p) { check(p,variants[i].md5); ran=true; }
    }
    if (!ran) return 77;
    puts("PASS: authenticated visibility initialization and neighbor gate");
    return 0;
}
