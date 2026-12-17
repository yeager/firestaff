#include "theron_v1_scene_object_entry.h"
#include "theron_v1_startup_runtime_entry.h"
#include "../src/theron/theron_v1_scene_media_internal.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

typedef struct { uint8_t banks[32][8192],ram[8192],mpr[8]; } Memory;
static uint8_t *at(Memory *m,uint16_t a)
{
    unsigned bank=m->mpr[a>>13];
    if (bank==0xf8) return m->ram+(a&8191u);
    assert(bank>=0x68 && bank<=0x87);
    return m->banks[bank-0x68]+(a&8191u);
}
static uint8_t rd(void *ctx,uint16_t a) { return *at(ctx,a); }
static void wr(void *ctx,uint16_t a,uint8_t v) { *at(ctx,a)=v; }
static void map(void *ctx,unsigned n,uint8_t bank)
{ assert(n==3 || n==4); ((Memory *)ctx)->mpr[n]=bank; }
static void map5(void *ctx,uint8_t bank) { ((Memory *)ctx)->mpr[5]=bank; }
static const char *field(const char *l,const char *k)
{ const char *p=strstr(l,k); assert(p); return p+strlen(k); }
static unsigned num(const char *l,const char *k)
{ unsigned v; assert(sscanf(field(l,k),"%x",&v)==1); return v; }
static unsigned nib(char c)
{ if (c>='0' && c<='9') return (unsigned)(c-'0'); assert(c>='a' && c<='f'); return (unsigned)(c-'a'+10); }
static void unhex(const char *p,uint8_t *out,size_t n)
{ for (size_t i=0;i<n;++i) out[i]=(uint8_t)(16*nib(p[2*i])+nib(p[2*i+1])); }
static void seed(Memory *m,const Memory *image,const char *l)
{
    memcpy(m,image,sizeof *m);
    m->mpr[1]=0xf8;
    static const char *keys[]={"m2=","m3=","m4=","m5=","m6="};
    for (unsigned i=2;i<=6;++i) m->mpr[i]=(uint8_t)num(l,keys[i-2]);
    unhex(field(l,"ram="),m->ram,sizeof m->ram);
    uint8_t patch[2]; unhex(field(l,"patch="),patch,2);
    *at(m,0xc39f)=patch[0]; *at(m,0xc3a0)=patch[1];
}
static void compare(Memory *m,const char *l)
{
    uint8_t expected[8192],patch[2];
    unhex(field(l,"ram="),expected,sizeof expected);
    unhex(field(l,"patch="),patch,2);
    /* CPU-owned stack changes are outside the projection. */
    memcpy(expected+0x100,m->ram+0x100,0x100);
    for (unsigned i=0;i<8192;++i) if (expected[i]!=m->ram[i])
        fprintf(stderr,"pc=%04x RAM %04x source=%02x native=%02x\n",
            num(l,"pc="),i+0x2000,expected[i],m->ram[i]);
    assert(!memcmp(expected,m->ram,sizeof expected));
    assert(*at(m,0xc39f)==patch[0] && *at(m,0xc3a0)==patch[1]);
    assert(m->mpr[3]==num(l,"m3=") && m->mpr[4]==num(l,"m4=") &&
           m->mpr[5]==num(l,"m5=") && m->mpr[6]==num(l,"m6="));
}
static void trace(const TheronV1SceneObjectEntrySource *s,
    const Theron_V1_World *world,const char *path,const uint8_t *track,size_t size,
    const char *md5)
{
    Memory *image=calloc(1,sizeof *image),*m=malloc(sizeof *m),*ref=malloc(sizeof *ref);
    assert(image && m && ref);
    for (unsigned i=0;i<32;++i)
        assert(scene_media_copy_user(track,size,md5,0x81800u+8192u*i,image->banks[i],8192));
    FILE *f=fopen(path,"r"); assert(f);
    char *line=malloc(20000); assert(line);
    char *before=calloc(1,20000),*c1df=calloc(1,20000),*c200=calloc(1,20000),
         *c515=calloc(1,20000);
    assert(before && c1df && c200 && c515);
    unsigned calls=0;
    while (fgets(line,20000,f)) {
        assert(strlen(line)<19999 || feof(f));
        unsigned pc=num(line,"pc=");
        if (pc==0xb29f || pc==0xb368 || pc==0xb431) strcpy(before,line);
        else if (pc==0xc1df) strcpy(c1df,line);
        else if (pc==0xc200) strcpy(c200,line);
        else if (pc==0xc515) {
            strcpy(c515,line);
            unsigned caller=num(before,"pc=");
            assert(caller==num(line,"caller=") && *c1df && *c200);
            TheronV1SceneTileSetup setup={0};
            setup.gate.index=caller==0xb29f ? 5 : caller==0xb368 ? 6 : 7;
            setup.gate.draw_entry=(uint16_t)caller;
            seed(m,image,before);
            TheronV1BitmapBlockBus bus={m,rd,wr,map5};
            TheronV1SceneObjectEntry result;
            uint16_t next=0;
            assert(theron_v1_scene_object_entry_begin(s,&setup,world,m->ram,sizeof m->ram,
                &bus,map,0x70,0x69,false,&result,&next)==THERON_OBJECT_ENTRY_TILE);
            assert(next==0xc522 && result.render.bitmap.active);
            /* Independently project the entry and compare source boundaries. */
            seed(ref,image,before);
            TheronV1SceneObjectCall call;
            assert(theron_v1_scene_object_call_begin(&s->call,&setup,world,0x70,
                ref->ram,sizeof ref->ram,&call));
            compare(ref,c1df);
            TheronV1BitmapBlockBus rb={ref,rd,wr,map5};
            TheronV1SceneObjectDraw draw;
            uint8_t x,y;
            assert(theron_v1_scene_object_draw_begin(&s->render.object.draw,&rb,
                (uint16_t)(call.call_pc+2),false,&draw,&x,&y)==THERON_OBJECT_DRAW_CALL_C39E);
            assert(x==num(c200,"x=") && y==num(c200,"y="));
            assert(theron_v1_scene_clip_prepare(&s->render.object.clip.prefix,&rb,false));
            compare(ref,c200);
            seed(ref,image,before);
            assert(theron_v1_scene_object_call_begin(&s->call,&setup,world,0x70,
                ref->ram,sizeof ref->ram,&call));
            uint8_t mpr5=0x70;
            assert(theron_v1_scene_object_pipeline_begin(&s->render.object,&rb,map,
                (uint16_t)(call.call_pc+2),false,&draw,&mpr5,&next)==THERON_OBJECT_DRAW_CALL_C515);
            compare(ref,c515);
            /* C515 is the source boundary. Replay its separately verified
             * bitmap setup on the captured state to compare the composed result. */
            seed(ref,image,c515);
            TheronV1SceneBitmapState bitmap;
            assert(theron_v1_scene_bitmap_begin(&s->render.bitmap,&rb,false,&bitmap));
            memcpy(ref->ram+0x100,m->ram+0x100,0x100);
            assert(!memcmp(ref->ram,m->ram,sizeof m->ram));
            assert(bitmap.active && bitmap.row_destination==result.render.bitmap.row_destination);
            assert(ref->mpr[3]==m->mpr[3] && ref->mpr[4]==m->mpr[4] && ref->mpr[5]==m->mpr[5]);
            /* Nonzero $47 skips the draw after the coordinate stores. */
            seed(m,image,before); m->ram[0x47]=1;
            assert(theron_v1_scene_object_entry_begin(s,&setup,world,m->ram,sizeof m->ram,
                &bus,map,0x70,0x69,false,&result,&next)==THERON_OBJECT_ENTRY_SKIP);
            assert(next==(caller==0xb29f ? 0xb2d2 : caller==0xb368 ? 0xb39b : 0xb44e));
            ++calls;
        }
    }
    assert(!ferror(f)); fclose(f); free(line); free(before); free(c1df); free(c200);
    free(c515); free(ref); free(m); free(image); assert(calls==6);
}
static int run(const char *path,const char *md5,bool jp,bool with_trace)
{
    FILE *f=fopen(path,"rb"); if (!f || fseek(f,0,SEEK_END)) return 1;
    long n=ftell(f); if (n<=0 || fseek(f,0,SEEK_SET)) return 1;
    uint8_t *data=malloc((size_t)n); assert(data);
    assert(fread(data,1,(size_t)n,f)==(size_t)n); fclose(f);
    TheronV1SceneObjectEntrySource s,save;
    assert(theron_v1_scene_object_entry_read(data,(size_t)n,md5,&s));
    save=s; data[0]^=1;
    assert(!theron_v1_scene_object_entry_read(data,(size_t)n,md5,&s));
    assert(!memcmp(&s,&save,sizeof s)); data[0]^=1;
    if (with_trace && jp) {
        Theron_V1_World *world=calloc(1,sizeof *world); assert(world);
        theron_v1_world_init(world);
        assert(theron_v1_startup_runtime_load_initial_level_verified_only(world,
            data,(size_t)n,md5,THERON_DUNGEON_1_AKUTUBA,NULL,0));
        trace(&s,world,getenv("FIRESTAFF_THERON_OBJECT_ENTRY_TRACE"),data,(size_t)n,md5);
        free(world);
    }
    free(data); return 0;
}
int main(int argc,char **argv)
{
    bool with_trace=argc==2 && !strcmp(argv[1],"--trace");
    if (argc!=1 && !with_trace) return 2;
    if (with_trace && (!getenv("FIRESTAFF_THERON_OBJECT_ENTRY_TRACE") ||
                       !getenv("FIRESTAFF_THERON_TRACK02_JP_RAW"))) return 77;
    const char *paths[]={getenv("FIRESTAFF_THERON_TRACK02_JP_RAW"),
        getenv("FIRESTAFF_THERON_TRACK02_JP_ISO"),getenv("FIRESTAFF_THERON_TRACK02_RAW"),
        getenv("FIRESTAFF_THERON_TRACK02_US_ISO")};
    const char *ids[]={THERON_TRACK02_MD5_JP_BIN,THERON_TRACK02_MD5_JP_ISO,
        THERON_TRACK02_MD5_US_BIN,THERON_TRACK02_MD5_US_ISO};
    unsigned n=0;
    for (unsigned i=0;i<4;++i) if (paths[i]) {
        if (run(paths[i],ids[i],i<2,with_trace && i==0)) return 1;
        ++n;
    }
    if (!n) return 77;
    puts("PASS: source-selected scene object entry"); return 0;
}
