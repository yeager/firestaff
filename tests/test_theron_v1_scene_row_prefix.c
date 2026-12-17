#include "theron_v1_scene_row_prefix.h"
#include "theron_v1_track02.h"
#include "theron_v1_scene_media_internal.h"
#ifdef NDEBUG
#undef NDEBUG
#endif
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
typedef struct { uint8_t banks[32][8192],ram[8192],mpr[8]; } Memory;
static uint8_t *at(Memory *m,uint16_t a)
{
    uint8_t b=m->mpr[a>>13];
    if (b==0xf8) return m->ram+(a&8191u);
    assert(b>=0x68 && b<0x88); return m->banks[b-0x68]+(a&8191u);
}
static uint8_t rd(void *p,uint16_t a) { return *at(p,a); }
static void wr(void *p,uint16_t a,uint8_t v) { *at(p,a)=v; }
static void map(void *p,unsigned n,uint8_t b) { assert(n<8); ((Memory *)p)->mpr[n]=b; }
static void map5(void *p,uint8_t b) { map(p,5,b); }
static int run(const char *path,const char *md5,bool jp)
{
    FILE *f=fopen(path,"rb"); if (!f || fseek(f,0,SEEK_END)) return 1;
    long n=ftell(f); if(n<=0 || fseek(f,0,SEEK_SET)) return 1;
    uint8_t *data=malloc((size_t)n); Memory *m=calloc(1,sizeof *m);
    assert(data && m && fread(data,1,(size_t)n,f)==(size_t)n); fclose(f);
    TheronV1SceneRowPrefixSource source;
    assert(theron_v1_scene_row_prefix_read(data,(size_t)n,md5,&source));
    for(unsigned i=0;i<32;++i)
        assert(scene_media_copy_user(data,(size_t)n,md5,(jp?0x81800u:0x82000u)+8192u*i,
            m->banks[i],8192));
    m->mpr[1]=0xf8; m->mpr[3]=0x6a; m->mpr[4]=0x6b; m->mpr[5]=0x70;
    m->mpr[6]=0x69;
    TheronV1BitmapBlockBus bus={m,rd,wr,map5};
    /* Real regional stream at bank $77:$6C86. */
    m->ram[0]=0x68; m->ram[0x9f]=0x0f; m->ram[0x9d]=0x10;
    m->ram[0xa0]=0x86; m->ram[0xa1]=0x6c;
    TheronV1SceneRowPrefix st={0}; TheronV1SceneRowPrefixCall call;
    assert(theron_v1_scene_row_prefix_begin(&source,&bus,map,0x69,false,&st,&call)==
        THERON_ROW_PREFIX_NEXT);
    assert(call.staged && call.pc==0xcd0a && call.source==(jp?0xa01c:0xaa1c) && m->mpr[5]==(jp?0x75:0x73));
    for(unsigned i=0;i<8;++i) assert(m->ram[0x82+i]==rd(m,(uint16_t)(call.source+i)));
    assert(m->ram[0x20]==(jp?9:2) && m->ram[0x9b]==1);
    memset(m->ram,0,sizeof m->ram); memset(&st,0,sizeof st);
    m->ram[0]=0x68; m->ram[0x9f]=0x0f; m->ram[0x9d]=0x10;
    m->ram[0xa0]=0; m->ram[0xa1]=0x23; m->ram[0x300]=4;
    m->ram[0x301]=0x12; m->ram[0x302]=3;
    assert(theron_v1_scene_row_prefix_begin(&source,&bus,map,0x69,false,&st,&call)==
        THERON_ROW_PREFIX_NEXT);
    assert(call.staged && call.pc==0xcd0a && call.source==0xb200 &&
        m->mpr[3]==0x77 && m->mpr[4]==0x78 && m->mpr[5]==0x75);
    assert(rd(m,0xccee)==0 && rd(m,0xccef)==0xb2);
    assert(!memcmp(m->ram+0x82,m->banks[0x0d]+0x1200,8));
    assert(call.pc==0xcd0a && m->ram[0x9b]==1 && m->ram[0x20]==9);
    memset(&st,0,sizeof st); m->ram[0x20]=0; m->ram[0x9d]=0x10;
    m->ram[0x300]=0x21; m->ram[0x301]=0x40;
    m->banks[0x0c][0x440]=1;
    for(unsigned i=0;i<8;++i) m->banks[0x0c][0x441+i]=(uint8_t)(0x90+i);
    assert(theron_v1_scene_row_prefix_begin(&source,&bus,map,0x69,false,&st,&call)==
        THERON_ROW_PREFIX_NEXT);
    assert(st.shared && call.staged && call.source==0x6441 &&
        !memcmp(m->ram+0x82,m->banks[0x0c]+0x441,8));
    assert(m->ram[0xa0]==0 && m->ram[0xa1]==0x23 && m->ram[0x20]==2 &&
        m->mpr[3]==0x77);
    memset(&st,0,sizeof st); m->ram[0x20]=0; m->ram[0x300]=0;
    assert(theron_v1_scene_row_prefix_begin(&source,&bus,map,0x69,false,&st,&call)==
        THERON_ROW_PREFIX_EMPTY && call.pc==0xcc90);
    memset(&st,0,sizeof st); m->ram[0x9d]=0;
    assert(theron_v1_scene_row_prefix_begin(&source,&bus,map,0x69,false,&st,&call)==
        THERON_ROW_PREFIX_NEXT && call.pc==0xcd0a);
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
    puts("PASS: direct row prefix"); return 0;
}
