#include "theron_v1_scene_bitmap_loop.h"
#include "theron_v1_track02.h"
#include "theron_v1_scene_media_internal.h"
#ifdef NDEBUG
#undef NDEBUG
#endif
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
typedef struct { uint8_t banks[32][8192],ram[8192],mpr[8]; unsigned writes; } Memory;
static uint8_t *at(Memory *m,uint16_t a)
{
    uint8_t b=m->mpr[a>>13];
    if (b==0xf8) return m->ram+(a&8191u);
    assert(b>=0x68 && b<0x88); return m->banks[b-0x68]+(a&8191u);
}
static uint8_t rd(void *p,uint16_t a) { return *at(p,a); }
static void wr(void *p,uint16_t a,uint8_t v)
{ Memory *m=p; *at(m,a)=v; ++m->writes; }
static void map(void *p,unsigned n,uint8_t b)
{ assert(n==3 || n==5 || n==6); ((Memory *)p)->mpr[n]=b; }
static void map5(void *p,uint8_t b) { map(p,5,b); }
static int run(const char *path,const char *md5,bool jp)
{
    FILE *f=fopen(path,"rb"); if (!f || fseek(f,0,SEEK_END)) return 1;
    long n=ftell(f); if(n<=0 || fseek(f,0,SEEK_SET)) return 1;
    uint8_t *data=malloc((size_t)n); Memory *m=calloc(1,sizeof *m);
    assert(data && m && fread(data,1,(size_t)n,f)==(size_t)n); fclose(f);
    TheronV1SceneBitmapLoopSource source;
    assert(theron_v1_scene_bitmap_loop_read(data,(size_t)n,md5,&source));
    for(unsigned i=0;i<32;++i)
        assert(scene_media_copy_user(data,(size_t)n,md5,(jp?0x81800u:0x82000u)+8192u*i,
            m->banks[i],8192));
    m->mpr[1]=0xf8; m->mpr[2]=0x68; m->mpr[6]=0x69;
    TheronV1BitmapBlockBus bus={m,rd,wr,map5};
    Theron_V1_VdcDevice vdc;
    for(unsigned nonempty=0;nonempty<2;++nonempty) {
        memset(m->ram,0,sizeof m->ram);
        m->ram[0]=0x68; m->ram[0x8f]=1; m->ram[0x25]=1; m->ram[0x8e]=1;
        m->ram[0xa0]=0; m->ram[0xa1]=0x23; m->ram[0x21]=0; m->ram[0x22]=0x10;
        m->ram[0x96]=1; m->ram[0x81]=0x35; m->ram[0x300]=nonempty?0x40:0;
        TheronV1SceneBitmapLoop st;
        assert(theron_v1_scene_bitmap_loop_begin(&source,&bus,0x69,false,&st));
        theron_v1_vdc_device_init(&vdc);
        TheronV1SceneBitmapLoopResult result;
        assert(theron_v1_scene_bitmap_loop_step(&source,&bus,&vdc,map,0x69,false,&st,&result)
            ==THERON_BITMAP_LOOP_DONE);
        assert(result.row_called && result.caller_a==1 &&
            result.caller_y==(nonempty?0x35:1) && m->mpr[6]==0x69);
        assert(m->ram[0xd9]==result.caller_y && m->ram[8]==0);
        unsigned writes=m->writes;
        assert(theron_v1_scene_bitmap_loop_step(&source,&bus,&vdc,map,0x69,false,&st,&result)
            ==THERON_BITMAP_LOOP_INVALID && m->writes==writes);
    }
    TheronV1SceneBitmapLoop st; unsigned writes=m->writes;
    assert(!theron_v1_scene_bitmap_loop_begin(&source,&bus,0x68,false,&st));
    m->banks[1][0x515]^=1;
    assert(!theron_v1_scene_bitmap_loop_begin(&source,&bus,0x69,false,&st));
    assert(writes==m->writes);
    free(m); free(data); return 0;
}
int main(void)
{
    const char *paths[]={getenv("FIRESTAFF_THERON_TRACK02_JP_RAW"),
        getenv("FIRESTAFF_THERON_TRACK02_JP_ISO"),getenv("FIRESTAFF_THERON_TRACK02_RAW"),
        getenv("FIRESTAFF_THERON_TRACK02_US_ISO")};
    const char *ids[]={THERON_TRACK02_MD5_JP_BIN,THERON_TRACK02_MD5_JP_ISO,
        THERON_TRACK02_MD5_US_BIN,THERON_TRACK02_MD5_US_ISO};
    unsigned count=0;
    for(unsigned i=0;i<4;++i) if(paths[i]) {
        if(run(paths[i],ids[i],i<2)) return 1;
        ++count;
    }
    if(!count) return 77;
    puts("PASS: scene bitmap loop"); return 0;
}
