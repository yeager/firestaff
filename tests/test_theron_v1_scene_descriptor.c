#include "theron_v1_scene_descriptor.h"
#include "../src/theron/theron_v1_scene_media_internal.h"

#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

typedef struct {
    uint8_t mem[65536], m3, m4;
    unsigned maps;
    const uint8_t *inline_after, *desc_after;
    uint16_t desc_ptr;
} Memory;

static uint8_t rd(void *ctx,uint16_t a) { return ((Memory *)ctx)->mem[a]; }
static void wr(void *ctx,uint16_t a,uint8_t v) { ((Memory *)ctx)->mem[a]=v; }
static void map(void *ctx,unsigned n,uint8_t bank)
{
    Memory *m=ctx;
    assert(n==3u+m->maps);
    if (n==3u) m->m3=bank;
    else {
        m->m4=bank;
        if (m->inline_after) {
            uint16_t ptr=m->mem[0x2001]|((unsigned)m->mem[0x2002]<<8);
            for (unsigned i=0;i<32;++i) m->mem[(uint16_t)(ptr+i)]=m->inline_after[i];
            for (unsigned i=0;i<8;++i) m->mem[(uint16_t)(m->desc_ptr+i)]=m->desc_after[i];
        }
    }
    ++m->maps;
}

static void branches(const TheronV1SceneDescriptorSource *s)
{
    Memory m={0};
    TheronV1BitmapBlockBus bus={.context=&m,.read=rd,.write=wr};
    TheronV1SceneDescriptorResult r;
    m.mem[0x2001]=0; m.mem[0x2002]=0x50;
    m.mem[0x2000]=0x10; m.mem[0x2007]=2; m.mem[0x2028]=0;
    m.mem[0x5003]=0x23; m.mem[0x5004]=0;
    m.mem[0x6000]=1; m.mem[0x6004]=5;
    m.mem[0x4842+16]=m.mem[0x4848+16]=0x88;
    assert(!theron_v1_scene_descriptor_decode(s,&bus,map,0,0x60,true,&r));
    assert(!m.maps);
    assert(theron_v1_scene_descriptor_decode(s,&bus,map,0,0x60,false,&r));
    assert(r.mpr3==0x33 && r.mpr4==0x34 && r.x==16 && r.y==5 && r.a==5);
    assert(m.mem[0x209f]==0x23 && m.mem[0x2027]==0 && m.mem[0x2026]==0x88);
    memset(&m,0,sizeof m);
    m.mem[0x2002]=0x50; m.mem[0x5003]=0x12; m.mem[0x5004]=1;
    m.mem[0x5005]=0; m.mem[0x5006]=0x60; m.mem[0x5007]=0x34;
    m.mem[0x6004]=7;
    assert(theron_v1_scene_descriptor_decode(s,&bus,map,0,0x61,false,&r));
    assert(m.mem[0x2027]==1 && m.mem[0x20a0]==0 && m.mem[0x20a1]==0x60 &&
           m.mem[0x209f]==0x34 && r.a==7);
    memset(&m,0,sizeof m);
    m.mem[0x2002]=0x50; m.mem[0x2028]=0x34;
    m.mem[0x5003]=0x56; m.mem[0x5004]=0xbd;
    m.mem[0x5005]=0x11; m.mem[0x5006]=0x22;
    m.mem[0x5007]=0xfe; m.mem[0x5008]=0x33;
    m.mem[0x6000]=9;
    assert(theron_v1_scene_descriptor_decode(s,&bus,map,0,0x60,false,&r));
    assert(m.mem[0x2027]==0x34 && m.mem[0x20a2]==0x11 && m.mem[0x20a3]==0x22);
    assert(m.mem[0x2722]==0xf0 && m.mem[0x2723]==0xff &&
           m.mem[0x272a]==0x33 && m.mem[0x272b]==9);
    memset(&m,0,sizeof m);
    m.mem[0x2002]=0x50; m.mem[0x2028]=0x34;
    m.mem[0x5003]=0x23; m.mem[0x5004]=0x80;
    assert(theron_v1_scene_descriptor_decode(s,&bus,map,0,0x60,false,&r));
    assert(m.mem[0x2027]==0x35);
}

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

static void trace(const TheronV1SceneDescriptorSource *s,const char *path)
{
    FILE *f=fopen(path,"r"); assert(f);
    char before[2048],after[2048]; unsigned count=0;
    while (fgets(before,sizeof before,f)) {
        assert(fgets(after,sizeof after,f));
        assert(number(before,"pc=")==0xc200 && number(after,"pc=")==0xc3a8);
        Memory m={0}; uint8_t in[32],out_inline[32],desc[8],expected[0xa4],bounds[0x85];
        unhex(field(before,"zp="),m.mem+0x2000,0xa4);
        unhex(field(before,"bounds="),m.mem+0x271b,0x85);
        unhex(field(before,"inline="),in,32);
        unhex(field(after,"inline="),out_inline,32);
        unhex(field(after,"xybytes="),desc,8);
        unhex(field(after,"zp="),expected,0xa4);
        unhex(field(after,"bounds="),bounds,0x85);
        uint16_t ptr=m.mem[0x2001]|((unsigned)m.mem[0x2002]<<8);
        for (unsigned i=0;i<32;++i) m.mem[(uint16_t)(ptr+i)]=in[i];
        unsigned ix=(m.mem[0x2007]<<3)&255u;
        m.mem[0x4842+ix]=(uint8_t)number(before,"table=");
        m.inline_after=out_inline; m.desc_after=desc;
        m.desc_ptr=expected[0xa0]|((unsigned)expected[0xa1]<<8);
        TheronV1BitmapBlockBus bus={.context=&m,.read=rd,.write=wr};
        TheronV1SceneDescriptorResult r;
        assert(theron_v1_scene_descriptor_decode(s,&bus,map,
            (uint8_t)number(before,"x="),(uint8_t)number(before,"y="),false,&r));
        assert(m.maps==2 && r.mpr3==number(after,"m3=") &&
               r.mpr4==number(after,"m4=") && r.a==number(after,"a=") &&
               r.x==number(after,"x=") && r.y==number(after,"y="));
        assert(!memcmp(expected,m.mem+0x2000,sizeof expected));
        assert(!memcmp(bounds,m.mem+0x271b,sizeof bounds));
        ++count;
    }
    assert(!ferror(f)); fclose(f); assert(count==12);
}

static int run(const char *path,const char *md5,int with_trace)
{
    FILE *f=fopen(path,"rb"); if (!f || fseek(f,0,SEEK_END)) return 1;
    long n=ftell(f); if (n<=0 || fseek(f,0,SEEK_SET)) return 1;
    uint8_t *data=malloc((size_t)n); if (!data) return 1;
    if (fread(data,1,(size_t)n,f)!=(size_t)n) { free(data); fclose(f); return 1; }
    fclose(f);
    TheronV1SceneDescriptorSource s,save;
    assert(theron_v1_scene_descriptor_source_read(data,(size_t)n,md5,&s));
    save=s; data[0]^=1;
    assert(!theron_v1_scene_descriptor_source_read(data,(size_t)n,md5,&s));
    assert(!memcmp(&s,&save,sizeof s));
    branches(&s);
    const char *t=getenv("FIRESTAFF_THERON_C200_TRACE");
    if (with_trace && t && s.jp) trace(&s,t);
    free(data); return 0;
}
int main(int argc,char **argv)
{
    int with_trace=argc==2 && !strcmp(argv[1],"--trace");
    if (argc!=1 && !with_trace) return 2;
    if (with_trace && (!getenv("FIRESTAFF_THERON_C200_TRACE") ||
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
    puts("PASS: source scene descriptor"); return 0;
}
