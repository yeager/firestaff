#include "theron_v1_scene_object_pipeline.h"
#include "theron_v1_track02.h"

#ifdef NDEBUG
#undef NDEBUG
#endif
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

typedef struct {
    uint8_t mem[65536], banks[2];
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

static void exercise(const TheronV1SceneObjectPipelineSource *s)
{
    Fixture f={0};
    TheronV1BitmapBlockBus bus={.context=&f,.read=rd,.write=wr};
    TheronV1SceneObjectDraw state={0};
    uint8_t mpr=0x70;
    uint16_t pc=0;
    f.mem[0xc39e]=0xf3; f.mem[0xc39f]=0x1d; f.mem[0xc3a0]=0x41;
    f.mem[0xc3a1]=0x62; f.mem[0xc3a2]=0x20; f.mem[0xc3a3]=0x20;
    f.mem[0x2001]=0x34; f.mem[0x2002]=0x12;
    f.mem[0x5001]=0; f.mem[0x5002]=0x60;
    f.mem[0x5003]=0x12; f.mem[0x5004]=0;
    f.mem[0x6000]=4; f.mem[0x6001]=10; f.mem[0x6002]=30;
    f.mem[0x6003]=10; f.mem[0x6004]=30; f.mem[0x6005]=3;
    f.mem[0x271e]=255;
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

int main(void)
{
    const char *paths[]={getenv("FIRESTAFF_THERON_TRACK02_JP_RAW"),
        getenv("FIRESTAFF_THERON_TRACK02_JP_ISO"),getenv("FIRESTAFF_THERON_TRACK02_RAW"),
        getenv("FIRESTAFF_THERON_TRACK02_US_ISO")};
    const char *ids[]={THERON_TRACK02_MD5_JP_BIN,THERON_TRACK02_MD5_JP_ISO,
        THERON_TRACK02_MD5_US_BIN,THERON_TRACK02_MD5_US_ISO};
    unsigned count=0;
    for (unsigned i=0;i<4;++i) if (paths[i]) {
        FILE *f=fopen(paths[i],"rb"); assert(f && !fseek(f,0,SEEK_END));
        long n=ftell(f); assert(n>0 && !fseek(f,0,SEEK_SET));
        uint8_t *data=malloc((size_t)n); assert(data);
        assert(fread(data,1,(size_t)n,f)==(size_t)n); fclose(f);
        TheronV1SceneObjectPipelineSource s,save;
        assert(theron_v1_scene_object_pipeline_read(data,(size_t)n,ids[i],&s));
        save=s; data[0]^=1;
        assert(!theron_v1_scene_object_pipeline_read(data,(size_t)n,ids[i],&s));
        assert(!memcmp(&s,&save,sizeof s));
        exercise(&s); free(data); ++count;
    }
    if (!count) return 77;
    puts("PASS: source object pipeline");
    return 0;
}
