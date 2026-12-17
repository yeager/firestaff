#include "theron_v1_scene_plane.h"
#include "theron_v1_track02.h"
#include "theron_v1_scene_media_internal.h"
#ifdef NDEBUG
#undef NDEBUG
#endif
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
typedef struct { uint8_t banks[32][8192],ram[8192],mpr[8],maps[4]; unsigned count; } Memory;
static uint8_t *at(Memory *m,uint16_t a)
{
    uint8_t b=m->mpr[a>>13];
    if (b==0xf8) return m->ram+(a&8191u);
    assert(b>=0x68 && b<0x88); return m->banks[b-0x68]+(a&8191u);
}
static uint8_t rd(void *p,uint16_t a) { return *at(p,a); }
static void wr(void *p,uint16_t a,uint8_t v) { *at(p,a)=v; }
static void map(void *p,unsigned n,uint8_t b)
{
    Memory *m=p; assert(n==3u || n==4u); assert(m->count<4u);
    m->maps[m->count++]=(uint8_t)n; m->mpr[n]=b;
}
static void map5(void *p,uint8_t b) { ((Memory *)p)->mpr[5]=b; }
static int run(const char *path,const char *md5,bool jp)
{
    FILE *f=fopen(path,"rb"); if (!f || fseek(f,0,SEEK_END)) return 1;
    long n=ftell(f); if(n<=0 || fseek(f,0,SEEK_SET)) return 1;
    uint8_t *data=malloc((size_t)n); Memory *m=calloc(1,sizeof *m);
    assert(data && m && fread(data,1,(size_t)n,f)==(size_t)n); fclose(f);
    TheronV1ScenePlaneSource source;
    assert(theron_v1_scene_plane_read(data,(size_t)n,md5,&source));
    for(unsigned i=0;i<32;++i)
        assert(scene_media_copy_user(data,(size_t)n,md5,(jp?0x81800u:0x82000u)+8192u*i,
            m->banks[i],8192));
    m->mpr[1]=0xf8; m->mpr[3]=0x6a; m->mpr[4]=0x6b; m->mpr[5]=0x70;
    m->mpr[6]=0x69;
    TheronV1BitmapBlockBus bus={m,rd,wr,map5}; TheronV1ScenePlaneResult r;
    m->ram[0]=0x68; m->ram[0xc1]=0x0f; m->ram[0xc3]=4; m->ram[0xc0]=6;
    m->ram[0xbe]=0x86; m->ram[0xbf]=0x6c;
    assert(theron_v1_scene_plane_execute(&source,&bus,map,0x69,false,&r));
    assert(m->count==2 && m->maps[0]==3 && m->maps[1]==4 &&
        m->mpr[3]==0x77 && m->mpr[4]==0x78 && r.pc==0xcb81 && r.x==0 && !r.carry);
    /* Authentic regional descriptor bytes at $77:$6C86. */
    assert(r.y==(jp?34:48) && r.a==(jp?0xff:47) && m->ram[0x9e]==(jp?0xff:0x12));
    assert(m->ram[0xc0]==r.y && m->ram[0xbe]==0x86 && m->ram[0xbf]==0x6c);
    m->count=0; m->ram[0xbe]=0xf0; m->ram[0xbf]=0x23; m->ram[0xc0]=0xc4;
    /* Four zero bytes at $24B4..$24B7 force the page carry. */
    assert(theron_v1_scene_plane_execute(&source,&bus,map,0x69,false,&r));
    assert(r.y==0 && r.a==0xb8 && r.carry==1 && m->ram[0xbe]==0xb8 && m->ram[0xbf]==0x24);
    m->count=0; m->ram[0xbe]=0; m->ram[0xbf]=0x23; m->ram[0xc0]=0;
    m->ram[0x300]=0; m->ram[0x301]=0x20; m->ram[0x303]=0x20;
    m->ram[0x305]=0x20;
    assert(theron_v1_scene_plane_execute(&source,&bus,map,0x69,false,&r));
    assert(r.y==7 && r.a==0x20 && m->ram[0x9e]==0x20 && !r.carry);
    m->count=0; memset(m->ram+0x300,0,0x100); m->ram[0xc0]=0xfa; m->ram[0xc3]=0; m->ram[0x3fa]=1;
    /* $FA + table[1] carries; the two INA instructions preserve that carry
       for ADC $C3. Four records end at cursor 7. */
    assert(theron_v1_scene_plane_execute(&source,&bus,map,0x69,false,&r));
    assert(r.y==7 && r.a==0 && !r.carry && m->ram[0x9e]==1);
    m->count=0;
    assert(!theron_v1_scene_plane_execute(&source,&bus,map,0x69,true,&r) && !m->count);
    m->banks[1][0xbf9]^=1;
    assert(!theron_v1_scene_plane_execute(&source,&bus,map,0x69,false,&r) && !m->count);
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
    puts("PASS: direct plane cursor"); return 0;
}
