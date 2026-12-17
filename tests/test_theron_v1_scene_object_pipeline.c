#include "theron_v1_scene_object_pipeline.h"
#include "theron_v1_scene_object_render.h"
#include "theron_v1_track02.h"
#include "../src/theron/theron_v1_scene_media_internal.h"

#ifdef NDEBUG
#undef NDEBUG
#endif
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

typedef struct {
    uint8_t mem[65536], banks[2], mpr5;
    unsigned maps;
} Fixture;

static uint8_t rd(void *ctx,uint16_t a) { return ((Fixture *)ctx)->mem[a]; }
static void wr(void *ctx,uint16_t a,uint8_t v) { ((Fixture *)ctx)->mem[a]=v; }
static void map(void *ctx,unsigned n,uint8_t bank)
{
    Fixture *f=ctx;
    assert(n==3u+f->maps && f->maps<2);
    f->banks[f->maps++]=bank;
}

static void map5(void *ctx,uint8_t bank) { ((Fixture *)ctx)->mpr5=bank; }

static void initialize(Fixture *f)
{
    f->mem[0xc39e]=0xf3; f->mem[0xc39f]=0x1d; f->mem[0xc3a0]=0x41;
    f->mem[0xc3a1]=0x62; f->mem[0xc3a2]=0x20; f->mem[0xc3a3]=0x20;
    f->mem[0x2001]=0x34; f->mem[0x2002]=0x12;
    f->mem[0x5001]=0; f->mem[0x5002]=0x60;
    f->mem[0x5003]=0x12; f->mem[0x5004]=0;
    f->mem[0x6000]=4; f->mem[0x6001]=10; f->mem[0x6002]=30;
    f->mem[0x6003]=10; f->mem[0x6004]=30; f->mem[0x6005]=3;
    f->mem[0x271e]=255;
}

static void render_exercise(const TheronV1SceneObjectRenderSource *s)
{
    Fixture f={0}; initialize(&f); f.mpr5=0x70;
    TheronV1BitmapBlockBus bus={.context=&f,.read=rd,.write=wr,.map_mpr5=map5};
    TheronV1SceneObjectRender state={0};
    uint16_t pc=0;
    assert(theron_v1_scene_object_render_begin(s,&bus,map,0x5000,f.mpr5,true,
        &state,&pc)==THERON_OBJECT_RENDER_INVALID);
    assert(!state.object.pending && !f.maps);
    assert(theron_v1_scene_object_render_begin(s,&bus,map,0x5000,f.mpr5,false,
        &state,&pc)==THERON_OBJECT_RENDER_TILE);
    assert(state.object.awaiting_draw && state.bitmap.active);
    /* Instruction-derived empty tile and one-row fixture. */
    f.mem[0x2020]=0x40; f.mem[0x20a0]=0; f.mem[0x20a1]=0x60;
    f.mem[0x6040]=0; f.mem[0x2092]=0; f.mem[0x2024]=0;
    f.mem[0x2021]=0; f.mem[0x2022]=1; f.mem[0x2094]=0;
    f.mem[0x2095]=0; f.mem[0x2096]=0x10;
    f.mem[0x20c4]=1; f.mem[0x208e]=1; f.mem[0x2097]=0;
    Theron_V1_VdcDevice vdc;
    theron_v1_vdc_device_init(&vdc);
    assert(theron_v1_scene_object_render_tile(s,&vdc,&bus,map,false,&state)==
        THERON_OBJECT_RENDER_ROW_CALL);
    assert(theron_v1_scene_object_render_tile(s,&vdc,&bus,map,false,&state)==
        THERON_OBJECT_RENDER_INVALID);
    /* The source row callback is caller-owned. */
    f.mpr5=0x83;
    assert(theron_v1_scene_object_render_row_resume(s,&bus,false,&state,&pc)==
        THERON_OBJECT_RENDER_RETURN);
    assert(f.mpr5==0x70 && pc==0x5008 && !state.object.pending);
}

static void exercise(const TheronV1SceneObjectPipelineSource *s)
{
    Fixture f={0};
    TheronV1BitmapBlockBus bus={.context=&f,.read=rd,.write=wr};
    TheronV1SceneObjectDraw state={0};
    uint8_t mpr=0x70;
    uint16_t pc=0;
    initialize(&f);
    assert(theron_v1_scene_object_pipeline_begin(s,&bus,map,0x5000,true,
        &state,&mpr,&pc)==THERON_OBJECT_DRAW_INVALID);
    assert(!state.pending && !f.maps && f.mem[0x2001]==0x34);
    TheronV1SceneObjectDrawRoute route=theron_v1_scene_object_pipeline_begin(
        s,&bus,map,0x5000,false,&state,&mpr,&pc);
    assert(f.maps==2 && f.banks[0]==0x12 && f.banks[1]==0x13);
    assert(route==THERON_OBJECT_DRAW_CALL_C515);
    assert(pc==0xc515 && state.pending && state.awaiting_draw);
    mpr=0x83;
    assert(theron_v1_scene_object_draw_after_draw(&bus,&state,&mpr,&pc)==
        THERON_OBJECT_DRAW_RETURN);
    assert(mpr==0x70 && pc==0x5008 && !state.pending);
    assert(f.mem[0x2001]==0x34 && f.mem[0x2002]==0x12);
}

typedef struct {
    Fixture fixture;
    uint8_t inline_bytes[32], descriptor[16], table_value;
    uint16_t pointer;
} TraceFixture;

static unsigned number(const char *line,const char *name)
{
    const char *p=strstr(line,name); unsigned value;
    assert(p && sscanf(p+strlen(name),"%x",&value)==1);
    return value;
}
static void unhex(const char *line,const char *name,uint8_t *out,unsigned count)
{
    const char *p=strstr(line,name); assert(p); p+=strlen(name);
    for (unsigned i=0;i<count;++i) {
        unsigned value;
        assert(sscanf(p+2*i,"%2x",&value)==1);
        out[i]=(uint8_t)value;
    }
}
static void trace_map(void *ctx,unsigned n,uint8_t bank)
{
    TraceFixture *t=ctx;
    map(&t->fixture,n,bank);
    if (n==4) {
        uint8_t *m=t->fixture.mem;
        uint16_t ptr=m[0x2001]|((unsigned)m[0x2002]<<8);
        for (unsigned i=0;i<32;++i) m[(uint16_t)(ptr+i)]=t->inline_bytes[i];
        for (unsigned i=0;i<16;++i) m[(uint16_t)(t->pointer+i)]=t->descriptor[i];
        unsigned index=(m[0x2007]<<3)&255u;
        m[0x4842+index]=t->table_value;
    }
}

static void trace(const TheronV1SceneObjectPipelineSource *s,
                  const uint8_t *track,size_t size,const char *md5)
{
    FILE *c=fopen(getenv("FIRESTAFF_THERON_C200_TRACE"),"r");
    FILE *p=fopen(getenv("FIRESTAFF_THERON_CLIP_PREFIX_TRACE"),"r");
    FILE *g=fopen(getenv("FIRESTAFF_THERON_CLIP_FINISH_TRACE"),"r");
    assert(c && p && g);
    char before[2048],after[2048],prefix[2048],discard[2048],finish[2048],ret[2048];
    unsigned count=0;
    while (fgets(before,sizeof before,c)) {
        assert(fgets(after,sizeof after,c) && fgets(prefix,sizeof prefix,p) &&
               fgets(discard,sizeof discard,p) && fgets(discard,sizeof discard,p) &&
               fgets(discard,sizeof discard,p) && fgets(finish,sizeof finish,g) &&
               fgets(discard,sizeof discard,g) && fgets(ret,sizeof ret,g));
        assert(number(before,"pc=")==0xc200 && number(after,"pc=")==0xc3a8 &&
               number(prefix,"pc=")==0xc3a8 && number(finish,"pc=")==0xc3f8 &&
               number(ret,"pc=")==0xc1e5);
        assert(number(before,"frame=")==number(prefix,"frame=") &&
               number(before,"frame=")==number(finish,"frame="));
        TraceFixture t={0};
        uint8_t *m=t.fixture.mem,expected[256],bounds[0x85],pair[2];
        unhex(finish,"zp=",m+0x2000,256);
        unhex(before,"zp=",m+0x2000,0xa4);
        unhex(before,"bounds=",m+0x271b,0x85);
        unhex(after,"inline=",t.inline_bytes,32);
        unhex(prefix,"desc=",t.descriptor,16);
        t.pointer=(uint16_t)number(prefix,"ptr=");
        t.table_value=(uint8_t)number(before,"table=");
        uint16_t caller=m[0x2001]|((unsigned)m[0x2002]<<8);
        for (unsigned i=0;i<32;++i) m[(uint16_t)(caller+i)]=t.inline_bytes[i];
        m[0x2001]=0x34; m[0x2002]=0x12;
        m[0xc39e]=0xf3; m[0xc39f]=0x1d; m[0xc3a0]=0x41;
        m[0xc3a1]=0x62; m[0xc3a2]=0x20; m[0xc3a3]=0x20;
        m[0x411d]=m[0x2062]; m[0x411e]=m[0x2063];
        unsigned index=(unsigned)number(after,"m3=");
        (void)index;
        /* The finish table is addressed by the descriptor's $279F. */
        uint8_t after_zp[0xa4],after_bounds[0x85];
        unhex(after,"zp=",after_zp,sizeof after_zp);
        unhex(after,"bounds=",after_bounds,sizeof after_bounds);
        index=after_bounds[0x279f-0x271b];
        assert(scene_media_copy_user(track,size,md5,0x81800u+0x844u+index,pair,2));
        m[0x4844+index]=pair[0]; m[0x4845+index]=pair[1];
        TheronV1BitmapBlockBus bus={.context=&t,.read=rd,.write=wr};
        TheronV1SceneObjectDraw state={0};
        uint8_t mpr=(uint8_t)number(before,"m5=");
        uint16_t pc=0;
        assert(theron_v1_scene_object_pipeline_begin(s,&bus,trace_map,caller,false,
            &state,&mpr,&pc)==THERON_OBJECT_DRAW_CALL_C515);
        assert(pc==0xc515 && t.fixture.maps==2 &&
               t.fixture.banks[0]==number(after,"m3=") &&
               t.fixture.banks[1]==number(after,"m4="));
        unhex(ret,"zp=",expected,sizeof expected);
        unhex(ret,"bounds=",bounds,sizeof bounds);
        for (unsigned j=0;j<256;++j) if (expected[j]!=m[0x2000+j])
            fprintf(stderr,"sample %u zp %02x source %02x native %02x\n",
                    count,j,expected[j],m[0x2000+j]);
        assert(!memcmp(expected,m+0x2000,sizeof expected));
        assert(!memcmp(bounds,m+0x271b,sizeof bounds));
        ++count;
    }
    assert(!ferror(c) && !ferror(p) && !ferror(g) && count==12);
    fclose(c); fclose(p); fclose(g);
}

int main(int argc,char **argv)
{
    int with_trace=argc==2 && !strcmp(argv[1],"--trace");
    if (argc!=1 && !with_trace) return 2;
    if (with_trace && (!getenv("FIRESTAFF_THERON_C200_TRACE") ||
        !getenv("FIRESTAFF_THERON_CLIP_PREFIX_TRACE") ||
        !getenv("FIRESTAFF_THERON_CLIP_FINISH_TRACE") ||
        !getenv("FIRESTAFF_THERON_TRACK02_JP_RAW"))) return 77;
    const char *paths[]={getenv("FIRESTAFF_THERON_TRACK02_JP_RAW"),
        getenv("FIRESTAFF_THERON_TRACK02_JP_ISO"),getenv("FIRESTAFF_THERON_TRACK02_RAW"),
        getenv("FIRESTAFF_THERON_TRACK02_US_ISO")};
    const char *ids[]={THERON_TRACK02_MD5_JP_BIN,THERON_TRACK02_MD5_JP_ISO,
        THERON_TRACK02_MD5_US_BIN,THERON_TRACK02_MD5_US_ISO};
    unsigned count=0;
    for (unsigned i=0;i<(with_trace ? 1u : 4u);++i) if (paths[i]) {
        FILE *f=fopen(paths[i],"rb"); assert(f && !fseek(f,0,SEEK_END));
        long n=ftell(f); assert(n>0 && !fseek(f,0,SEEK_SET));
        uint8_t *data=malloc((size_t)n); assert(data);
        assert(fread(data,1,(size_t)n,f)==(size_t)n); fclose(f);
        TheronV1SceneObjectPipelineSource s,save;
        assert(theron_v1_scene_object_pipeline_read(data,(size_t)n,ids[i],&s));
        save=s; data[0]^=1;
        assert(!theron_v1_scene_object_pipeline_read(data,(size_t)n,ids[i],&s));
        assert(!memcmp(&s,&save,sizeof s));
        data[0]^=1;
        TheronV1SceneObjectRenderSource render;
        assert(theron_v1_scene_object_render_read(data,(size_t)n,ids[i],&render));
        render_exercise(&render);
        exercise(&s);
        if (with_trace) trace(&s,data,(size_t)n,ids[i]);
        free(data); ++count;
    }
    if (!count) return 77;
    puts("PASS: source object pipeline");
    return 0;
}
