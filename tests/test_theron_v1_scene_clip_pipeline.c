#include "theron_v1_scene_clip_pipeline.h"
#include "../src/theron/theron_v1_scene_media_internal.h"

#ifdef NDEBUG
#undef NDEBUG
#endif
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static uint8_t rd(void *ctx,uint16_t a) { return ((uint8_t *)ctx)[a]; }
static void wr(void *ctx,uint16_t a,uint8_t v) { ((uint8_t *)ctx)[a]=v; }
static const char *field(const char *line,const char *name)
{
    const char *p=strstr(line,name); assert(p); return p+strlen(name);
}
static unsigned number(const char *line,const char *name)
{
    unsigned v; assert(sscanf(field(line,name),"%x",&v)==1); return v;
}
static unsigned nibble(char c)
{
    if (c>='0' && c<='9') return (unsigned)(c-'0');
    assert(c>='a' && c<='f'); return (unsigned)(c-'a'+10);
}
static void unhex(const char *p,uint8_t *out,unsigned n)
{
    for (unsigned i=0;i<n;++i) out[i]=(uint8_t)(16*nibble(p[2*i])+nibble(p[2*i+1]));
}

static void trace(const TheronV1SceneClipPipelineSource *s,const char *path,
                  const uint8_t *track,size_t size)
{
    FILE *f=fopen(path,"r"); assert(f);
    FILE *g=fopen(getenv("FIRESTAFF_THERON_CLIP_FINISH_TRACE"),"r"); assert(g);
    char before[2048],mid1[2048],mid2[2048],after[2048];
    char finish[2048],discard[2048];
    unsigned count=0;
    while (fgets(before,sizeof before,f)) {
        assert(fgets(mid1,sizeof mid1,f) && fgets(mid2,sizeof mid2,f) &&
               fgets(after,sizeof after,f));
        assert(number(before,"pc=")==0xc3a8 && number(mid1,"pc=")==0xc3d1 &&
               number(mid2,"pc=")==0xc3f6 && number(after,"pc=")==0xc1e5);
        uint8_t mem[65536]={0},expected[0x84],bounds[0x85],pair[2],desc[16];
        assert(fgets(finish,sizeof finish,g) && fgets(discard,sizeof discard,g) &&
               fgets(discard,sizeof discard,g));
        assert(number(finish,"frame=")==number(before,"frame=") &&
               number(finish,"pc=")==0xc3f8);
        unhex(field(finish,"zp="),mem+0x2000,256);
        unhex(field(finish,"bounds="),mem+0x271b,0x85);
        unhex(field(before,"zp="),mem+0x2020,0x84);
        unhex(field(before,"bounds="),mem+0x271b,0x11);
        unhex(field(before,"desc="),desc,sizeof desc);
        unsigned ptr=number(before,"ptr="); assert(ptr+sizeof desc<=sizeof mem);
        memcpy(mem+ptr,desc,sizeof desc);
        unsigned index=mem[0x279f];
        assert(scene_media_copy_user(track,size,THERON_TRACK02_MD5_JP_BIN,
            0x81800u+0x844u+index,pair,sizeof pair));
        memcpy(mem+0x4844u+index,pair,sizeof pair);
        TheronV1BitmapBlockBus bus={.context=mem,.read=rd,.write=wr};
        uint8_t a=0xff;
        assert(theron_v1_scene_clip_pipeline_run(s,&bus,(uint8_t)number(before,"y="),
            false,&a));
        assert(a==number(after,"a="));
        unhex(field(after,"zp="),expected,sizeof expected);
        unhex(field(after,"bounds="),bounds,0x11);
        assert(!memcmp(expected,mem+0x2020,sizeof expected));
        assert(!memcmp(bounds,mem+0x271b,0x11));
        ++count;
    }
    assert(!ferror(f) && !ferror(g) && !fgets(discard,sizeof discard,g));
    fclose(f); fclose(g); assert(count==12);
}

static int run(const char *path,const char *md5,int with_trace)
{
    FILE *f=fopen(path,"rb"); if (!f || fseek(f,0,SEEK_END)) return 1;
    long n=ftell(f); if (n<=0 || fseek(f,0,SEEK_SET)) return 1;
    uint8_t *data=malloc((size_t)n); if (!data) return 1;
    if (fread(data,1,(size_t)n,f)!=(size_t)n) { free(data); fclose(f); return 1; }
    fclose(f);
    TheronV1SceneClipPipelineSource s;
    assert(theron_v1_scene_clip_pipeline_read(data,(size_t)n,md5,&s));
    uint8_t mem[65536]={0},a=0x5a;
    TheronV1BitmapBlockBus bus={.context=mem,.read=rd,.write=wr};
    assert(!theron_v1_scene_clip_pipeline_run(&s,&bus,0,true,&a) && a==0x5a);
    if (with_trace) trace(&s,getenv("FIRESTAFF_THERON_CLIP_PREFIX_TRACE"),data,(size_t)n);
    free(data); return 0;
}

int main(int argc,char **argv)
{
    int with_trace=argc==2 && !strcmp(argv[1],"--trace");
    if (argc!=1 && !with_trace) return 2;
    if (with_trace && (!getenv("FIRESTAFF_THERON_CLIP_PREFIX_TRACE") ||
                       !getenv("FIRESTAFF_THERON_TRACK02_JP_RAW") ||
                       !getenv("FIRESTAFF_THERON_CLIP_FINISH_TRACE"))) return 77;
    const char *paths[]={getenv("FIRESTAFF_THERON_TRACK02_JP_RAW"),
        getenv("FIRESTAFF_THERON_TRACK02_JP_ISO"),getenv("FIRESTAFF_THERON_TRACK02_RAW"),
        getenv("FIRESTAFF_THERON_TRACK02_US_ISO")};
    const char *ids[]={THERON_TRACK02_MD5_JP_BIN,THERON_TRACK02_MD5_JP_ISO,
        THERON_TRACK02_MD5_US_BIN,THERON_TRACK02_MD5_US_ISO};
    unsigned count=0;
    for (unsigned i=0;i<(with_trace ? 1u : 4u);++i) if (paths[i]) {
        if (run(paths[i],ids[i],with_trace)) return 1;
        ++count;
    }
    if (!count) return 77;
    puts("PASS: source clip pipeline"); return 0;
}
