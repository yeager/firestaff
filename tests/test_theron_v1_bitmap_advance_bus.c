#include "theron_v1_bitmap_advance_bus.h"
#include "theron_v1_track02.h"
#include "theron_v1_scene_media_internal.h"
#ifdef NDEBUG
#undef NDEBUG
#endif
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
typedef struct { uint8_t bank[8192],ram[8192]; unsigned writes; } Memory;
static uint8_t rd(void *p,uint16_t a)
{
    Memory *m=p;
    if ((a>>13)==1) return m->ram[a&8191u];
    if ((a>>13)==5) return (uint8_t)(a&255u);
    assert((a>>13)==6); return m->bank[a&8191u];
}
static void wr(void *p,uint16_t a,uint8_t v)
{
    Memory *m=p; assert((a>>13)==1); m->ram[a&8191u]=v; ++m->writes;
}
static void map5(void *p,uint8_t bank) { (void)p; (void)bank; assert(0); }
typedef struct { unsigned n; uint16_t first,last; } Writes;
static void observe(void *p,uint16_t a,uint16_t v)
{
    Writes *w=p; (void)v; if (!w->n) w->first=a; w->last=a; ++w->n;
}
static int run(const char *path,const char *md5,bool jp)
{
    FILE *f=fopen(path,"rb"); if (!f || fseek(f,0,SEEK_END)) return 1;
    long n=ftell(f); if(n<=0 || fseek(f,0,SEEK_SET)) return 1;
    uint8_t *data=malloc((size_t)n); Memory *m=calloc(1,sizeof *m);
    assert(data && m && fread(data,1,(size_t)n,f)==(size_t)n); fclose(f);
    TheronV1BitmapAdvanceBusSource source;
    assert(theron_v1_bitmap_advance_bus_read(data,(size_t)n,md5,&source));
    assert(scene_media_copy_user(data,(size_t)n,md5,(jp?0x81800u:0x82000u)+8192u,m->bank,8192));
    TheronV1BitmapBlockBus bus={m,rd,wr,map5};
    Theron_V1_VdcDevice device;
    const unsigned cursors[]={0,199,200,255},steps[]={0,1,127,128,255};
    for(unsigned i=0;i<4;++i) for(unsigned j=0;j<5;++j) {
        memset(m->ram,0,sizeof m->ram);
        m->ram[0x20]=(uint8_t)cursors[i]; m->ram[0xa0]=0xf0; m->ram[0xa1]=0x23;
        m->ram[0x21]=0x10; m->ram[0x22]=0x10; m->ram[0x96]=(uint8_t)steps[j];
        m->ram[0x92]=7; /* $C721 must skip $CA98 even with $92 nonzero. */
        assert(theron_v1_bitmap_advance_bus_c721(&source,&bus,0x69,false));
        unsigned base=0x23f0u+(cursors[i]>=200?cursors[i]:0);
        int step=steps[j]<128?(int)steps[j]:(int)steps[j]-256;
        unsigned dest=(unsigned)(0x1010+step)&65535u;
        assert(m->ram[0x20]==(cursors[i]>=200?0:cursors[i]));
        assert((m->ram[0xa0]|((unsigned)m->ram[0xa1]<<8))==base);
        assert((m->ram[0x21]|((unsigned)m->ram[0x22]<<8))==dest);
    }
    for(unsigned masked=0;masked<2;++masked) for(unsigned rows=0;rows<=8;++rows) {
        memset(m->ram,0,sizeof m->ram);
        m->ram[0x21]=0x10; m->ram[0x22]=0x10;
        m->ram[0x94]=0x20; m->ram[0x92]=(uint8_t)rows; m->ram[0x9b]=(uint8_t)masked;
        theron_v1_vdc_device_init(&device); Writes w={0};
        theron_v1_vdc_device_set_vwr_observer(&device,observe,&w);
        assert(theron_v1_bitmap_advance_bus_c71a(&source,&bus,&device,0x69,false));
        assert(w.n==2u*rows);
        if(w.n) assert(w.first==0x1030u && w.last==0x1038u+rows-1u);
        assert(m->ram[0x21]==0x10 && m->ram[0x22]==0x10);
    }
    unsigned before=m->writes; m->ram[0x92]=9;
    assert(!theron_v1_bitmap_advance_bus_c71a(&source,&bus,&device,0x69,false));
    assert(!theron_v1_bitmap_advance_bus_c721(&source,&bus,0x68,false));
    assert(!theron_v1_bitmap_advance_bus_c721(&source,&bus,0x69,true));
    m->bank[0x71a]^=1;
    assert(!theron_v1_bitmap_advance_bus_c721(&source,&bus,0x69,false));
    assert(before==m->writes);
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
    puts("PASS: bitmap advance bus"); return 0;
}
