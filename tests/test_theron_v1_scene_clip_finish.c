#include "theron_v1_scene_clip_finish.h"
#include "../src/theron/theron_v1_scene_media_internal.h"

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
static void trace(const TheronV1SceneClipFinishSource *s,const char *path,
                  const uint8_t *track,size_t size,const char *md5)
{
    FILE *f=fopen(path,"r"); assert(f);
    char before[2048],after[2048],ret[2048];
    unsigned count=0;
    while (fgets(before,sizeof before,f)) {
        assert(fgets(after,sizeof after,f) && fgets(ret,sizeof ret,f));
        assert(number(before,"pc=")==0xc3f8 && number(after,"pc=")==0xc4a8 &&
               number(ret,"pc=")==0xc1e5 && number(ret,"a=")==1);
        uint8_t mem[65536]={0},expected[256],bounds[0x85],pair[2],patch[8],patch_after[8];
        static const unsigned dst[]={0xc715,0xc716,0xc874,0xc875,0xc718,0xc719,0xca0c,0xca0d};
        unhex(field(before,"zp="),mem+0x2000,256);
        unhex(field(before,"bounds="),mem+0x271b,0x85);
        unhex(field(before,"patch="),patch,8);
        for (unsigned i=0;i<8;++i) mem[dst[i]]=patch[i];
        unsigned index=mem[0x279f], addr=0x4844+index;
        /* MPR2=$68 remains fixed from $C200 through $C4A8 on the cold route. */
        assert(scene_media_copy_user(track,size,md5,0x81800u+0x844u+index,pair,2));
        mem[addr]=pair[0]; mem[addr+1]=pair[1];
        TheronV1BitmapBlockBus bus={.context=mem,.read=rd,.write=wr};
        TheronV1SceneClipFinishAction action;
        assert(theron_v1_scene_clip_finish(s,&bus,false,&action));
        assert(action==THERON_CLIP_FINISH_DRAW);
        unhex(field(after,"zp="),expected,256);
        unhex(field(after,"bounds="),bounds,0x85);
        unhex(field(after,"patch="),patch_after,8);
        for (unsigned i=0;i<256;++i) if (expected[i]!=mem[0x2000+i])
            fprintf(stderr,"sample %u zp %02x source %02x native %02x\n",count,i,expected[i],mem[0x2000+i]);
        assert(!memcmp(expected,mem+0x2000,256));
        assert(!memcmp(bounds,mem+0x271b,0x85));
        for (unsigned i=0;i<8;++i) assert(mem[dst[i]]==patch_after[i]);
        ++count;
    }
    assert(!ferror(f)); fclose(f); assert(count==12);
}
static void branches(const TheronV1SceneClipFinishSource *s)
{
    uint8_t mem[65536]={0};
    TheronV1BitmapBlockBus bus={.context=mem,.read=rd,.write=wr};
    TheronV1SceneClipFinishAction action=THERON_CLIP_FINISH_DRAW;
    assert(!theron_v1_scene_clip_finish(s,&bus,true,&action));
    assert(action==THERON_CLIP_FINISH_DRAW && !mem[0x2091]);
    mem[0x2723]=0x80; /* $C2D2 rejects without carry. */
    assert(theron_v1_scene_clip_finish(s,&bus,false,&action));
    assert(action==THERON_CLIP_FINISH_REJECT);
    memset(mem,0,sizeof mem);
    mem[0x2091]=10; mem[0x271e]=5; /* $C321 clips right below left. */
    mem[0x2090]=5;
    assert(theron_v1_scene_clip_finish(s,&bus,false,&action));
    assert(action==THERON_CLIP_FINISH_REJECT);
    memset(mem,0,sizeof mem);
    mem[0x2724]=0x80; /* $C2EB rejects its high endpoint. */
    assert(theron_v1_scene_clip_finish(s,&bus,false,&action));
    assert(action==THERON_CLIP_FINISH_REJECT);
}
static int run(const char *path,const char *md5,int with_trace)
{
    FILE *f=fopen(path,"rb"); if (!f || fseek(f,0,SEEK_END)) return 1;
    long n=ftell(f); if (n<=0 || fseek(f,0,SEEK_SET)) return 1;
    uint8_t *data=malloc((size_t)n); if (!data) return 1;
    if (fread(data,1,(size_t)n,f)!=(size_t)n) { free(data); fclose(f); return 1; }
    fclose(f);
    TheronV1SceneClipFinishSource s,save;
    assert(theron_v1_scene_clip_finish_source_read(data,(size_t)n,md5,&s));
    save=s; data[0]^=1;
    assert(!theron_v1_scene_clip_finish_source_read(data,(size_t)n,md5,&s));
    assert(!memcmp(&s,&save,sizeof s));
    branches(&s);
    const char *t=getenv("FIRESTAFF_THERON_CLIP_FINISH_TRACE");
    if (with_trace && t && s.jp) trace(&s,t,data,(size_t)n,md5);
    free(data); return 0;
}
int main(int argc,char **argv)
{
    int with_trace=argc==2 && !strcmp(argv[1],"--trace");
    if (argc!=1 && !with_trace) return 2;
    if (with_trace && (!getenv("FIRESTAFF_THERON_CLIP_FINISH_TRACE") ||
                       !getenv("FIRESTAFF_THERON_TRACK02_JP_RAW"))) return 77;
    const char *paths[]={getenv("FIRESTAFF_THERON_TRACK02_JP_RAW"),
        getenv("FIRESTAFF_THERON_TRACK02_JP_ISO"),getenv("FIRESTAFF_THERON_TRACK02_RAW"),
        getenv("FIRESTAFF_THERON_TRACK02_US_ISO")};
    const char *ids[]={THERON_TRACK02_MD5_JP_BIN,THERON_TRACK02_MD5_JP_ISO,
        THERON_TRACK02_MD5_US_BIN,THERON_TRACK02_MD5_US_ISO};
    unsigned n=0;
    for (unsigned i=0;i<(with_trace ? 1u : 4u);++i) if (paths[i]) {
        if (run(paths[i],ids[i],with_trace)) return 1;
        ++n;
    }
    if (!n) { puts("SKIP: private Track 02 media not staged"); return 77; }
    puts("PASS: source clip finish"); return 0;
}
