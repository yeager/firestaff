#include "theron_v1_scene_clip_prefix.h"
#include "../src/theron/theron_v1_scene_media_internal.h"

#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static uint8_t rd(void *ctx,uint16_t a) { return ((uint8_t *)ctx)[a]; }
static void wr(void *ctx,uint16_t a,uint8_t v) { ((uint8_t *)ctx)[a]=v; }

static void branches(const TheronV1SceneClipSource *s)
{
    uint8_t mem[65536]={0};
    TheronV1BitmapBlockBus bus={.context=mem,.read=rd,.write=wr};
    TheronV1SceneClipPrefixResult r;
    mem[0xc39e]=0xf3; mem[0xc39f]=0x1d; mem[0xc3a0]=0x41;
    mem[0xc3a1]=0x62; mem[0xc3a2]=0x20; mem[0xc3a3]=0x20;
    mem[0x411d]=0xab; mem[0x411e]=0xcd;
    assert(!theron_v1_scene_clip_prepare(s,&bus,true));
    assert(!mem[0x2062]);
    assert(theron_v1_scene_clip_prepare(s,&bus,false));
    for (unsigned i=0;i<32;++i) assert(mem[0x2062+i]==(i&1?0xcd:0xab));

    mem[0x20a0]=0; mem[0x20a1]=0x40; mem[0x4003]=0x1f;
    mem[0x2090]=10; mem[0x2722]=2; mem[0x271e]=13;
    assert(!theron_v1_scene_clip_prefix(s,&bus,3,true,&r));
    assert(theron_v1_scene_clip_prefix(s,&bus,3,false,&r));
    assert(r.action==THERON_CLIP_CONTINUE_C2D2 && r.a==12 && r.y==4);
    assert(mem[0x209d]==31 && mem[0x209c]==8 && mem[0x2090]==12);
    mem[0x2090]=10; mem[0x271e]=12;
    assert(theron_v1_scene_clip_prefix(s,&bus,3,false,&r));
    assert(r.action==THERON_CLIP_REJECT_RETURN && r.a==0 && mem[0x2090]==10);
    mem[0x2723]=0x80; mem[0x2090]=10; mem[0x2722]=2;
    assert(theron_v1_scene_clip_prefix(s,&bus,3,false,&r));
    assert(r.action==THERON_CLIP_CONTINUE_C2D2 && r.a==0 && mem[0x2023]==30);
    mem[0x2090]=250; mem[0x2722]=10;
    assert(theron_v1_scene_clip_prefix(s,&bus,3,false,&r));
    assert(r.action==THERON_CLIP_CONTINUE_C2D2 && r.a==4);
    mem[0x2027]=1; mem[0x2090]=3; mem[0x2091]=9;
    mem[0x2723]=0; mem[0x2722]=0; mem[0x271e]=255;
    assert(theron_v1_scene_clip_prefix(s,&bus,3,false,&r));
    assert(r.action==THERON_CLIP_CONTINUE_C2D2 &&
           mem[0x2090]==0xd6 && mem[0x2091]==0xdc);
}

static const char *field(const char *line,const char *name)
{
    const char *p=strstr(line,name);
    assert(p); return p+strlen(name);
}

static unsigned hexval(char c)
{
    if (c>='0' && c<='9') return (unsigned)(c-'0');
    assert(c>='a' && c<='f'); return (unsigned)(c-'a'+10);
}

static void unhex(const char *p,uint8_t *dest,unsigned n)
{
    for (unsigned i=0;i<n;++i) dest[i]=(uint8_t)(16*hexval(p[2*i])+hexval(p[2*i+1]));
}

static void trace(const TheronV1SceneClipSource *s,const char *path)
{
    FILE *f=fopen(path,"r"); assert(f);
    char line[2048]; uint8_t mem[65536]={0}, expected[0x84], desc[16];
    TheronV1BitmapBlockBus bus={.context=mem,.read=rd,.write=wr};
    unsigned stage=0, count=0, y=0;
    while (fgets(line,sizeof line,f)) {
        unsigned pc=0,a=0,x=0,yy=0,ptr=0;
        assert(sscanf(field(line,"pc="),"%x",&pc)==1);
        assert(sscanf(field(line,"a="),"%x",&a)==1);
        assert(sscanf(field(line,"x="),"%x",&x)==1);
        assert(sscanf(field(line,"y="),"%x",&yy)==1);
        assert(sscanf(field(line,"ptr="),"%x",&ptr)==1);
        if (!stage) {
            assert(pc==0xc3a8 && ptr<=0xfff0u);
            memset(mem,0,sizeof mem);
            unhex(field(line,"zp="),mem+0x2020,0x84);
            unhex(field(line,"bounds="),mem+0x271b,0x11);
            unhex(field(line,"desc="),desc,16);
            memcpy(mem+ptr,desc,16); y=yy; stage=1;
        } else if (stage==1) {
            assert(pc==0xc3d1);
            /* The next sample is the end of the first clipping decision. */
            stage=2;
        } else if (stage==2) {
            assert(pc==0xc3f6);
            TheronV1SceneClipPrefixResult r;
            assert(theron_v1_scene_clip_prefix(s,&bus,(uint8_t)y,false,&r));
            assert(r.action==THERON_CLIP_CONTINUE_C2D2 && r.a==a && r.x==x && r.y==yy);
            unhex(field(line,"zp="),expected,sizeof expected);
            /* At $C3F6 the STA $90 has not yet executed. */
            expected[0x90-0x20]=r.a;
            assert(!memcmp(expected,mem+0x2020,sizeof expected));
            ++count; stage=3;
        } else {
            assert(pc==0xc1e5); stage=0;
        }
    }
    assert(!ferror(f)); fclose(f);
    assert(count==12 && stage==0);
}

static int run(const char *path,const char *md5,int with_trace)
{
    FILE *f=fopen(path,"rb"); if (!f || fseek(f,0,SEEK_END)) return 1;
    long n=ftell(f); if (n<=0 || fseek(f,0,SEEK_SET)) return 1;
    uint8_t *data=malloc((size_t)n); if (!data) return 1;
    if (fread(data,1,(size_t)n,f)!=(size_t)n) { free(data); fclose(f); return 1; }
    fclose(f);
    TheronV1SceneClipSource s,save;
    assert(theron_v1_scene_clip_source_read(data,(size_t)n,md5,&s));
    save=s; data[0]^=1;
    assert(!theron_v1_scene_clip_source_read(data,(size_t)n,md5,&s));
    assert(!memcmp(&s,&save,sizeof s));
    branches(&s);
    const char *t=getenv("FIRESTAFF_THERON_CLIP_PREFIX_TRACE");
    if (with_trace && t && (!strcmp(md5,THERON_TRACK02_MD5_JP_BIN) ||
              !strcmp(md5,THERON_TRACK02_MD5_JP_ISO))) trace(&s,t);
    free(data); return 0;
}

int main(int argc, char **argv)
{
    int with_trace = argc == 2 && !strcmp(argv[1], "--trace");
    if (argc != 1 && !with_trace) return 2;
    if (with_trace && (!getenv("FIRESTAFF_THERON_CLIP_PREFIX_TRACE") ||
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
    puts("PASS: source clip prefix"); return 0;
}
