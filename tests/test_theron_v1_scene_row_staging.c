#include "theron_v1_scene_row_staging.h"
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
typedef struct { unsigned n; uint16_t address[32],word[32]; } Writes;
static void observe(void *p,uint16_t address,uint16_t word)
{
    Writes *w=p; assert(w->n<32); w->address[w->n]=address; w->word[w->n++]=word;
}
static int run(const char *path,const char *md5,bool jp)
{
    FILE *f=fopen(path,"rb"); if (!f || fseek(f,0,SEEK_END)) return 1;
    long n=ftell(f); if(n<=0 || fseek(f,0,SEEK_SET)) return 1;
    uint8_t *data=malloc((size_t)n); Memory *m=calloc(1,sizeof *m);
    assert(data && m && fread(data,1,(size_t)n,f)==(size_t)n); fclose(f);
    TheronV1SceneRowStagingSource source;
    assert(theron_v1_scene_row_staging_read(data,(size_t)n,md5,&source));
    for(unsigned i=0;i<32;++i)
        assert(scene_media_copy_user(data,(size_t)n,md5,(jp?0x81800u:0x82000u)+8192u*i,
            m->banks[i],8192));
    m->mpr[1]=0xf8; m->mpr[6]=0x69;
    TheronV1BitmapBlockBus bus={m,rd,wr,map5};
    /* Authenticated regional stream records, not generated bitmap bytes.
     * Both records carry five inline blocks. */
    unsigned offset=jp?0xc0cu:0xc2du;
    m->ram[0]=0x68; m->ram[0xc1]=0x0f; m->ram[0xc2]=0x1f;
    m->ram[0xbe]=(uint8_t)offset; m->ram[0xbf]=(uint8_t)((0x6000u+offset)>>8);
    assert(m->banks[15][offset]==0x1f);
    assert(theron_v1_scene_row_staging_begin(&source,&bus,map,0x69,false)==THERON_ROW_STAGING_VDC);
    assert(m->ram[0xc0]==41 && m->ram[0x9b]==1 && m->ram[0x9e]==0);
    for(unsigned x=0;x<8;++x) {
        uint8_t mask=m->banks[15][offset+1+x];
        assert(m->ram[0x82+x]==mask);
        for(unsigned j=0;j<4;++j)
            assert(m->ram[0x62+8*j+x]==(uint8_t)(m->banks[15][offset+9+8*j+x] & (uint8_t)~mask));
    }
    /* $C6C3 maps the normal bitmap bank and the existing masked
     * transfer commits the staged real indices to VDC. */
    m->ram[0x21]=0; m->ram[0x22]=0x10;
    Theron_V1_VdcDevice device; Writes writes={0};
    theron_v1_vdc_device_init(&device);
    theron_v1_vdc_device_set_vwr_observer(&device,observe,&writes);
    assert(theron_v1_scene_row_staging_transfer(&source,&bus,&device,0x69,false));
    assert(m->mpr[5]==0x69 && writes.n==16);
    for(unsigned i=0;i<16;++i) {
        unsigned half=i/8, x=i%8;
        uint8_t lo=m->banks[1][m->ram[0x62+16*half+x]];
        uint8_t hi=m->banks[1][m->ram[0x6a+16*half+x]];
        assert(writes.address[i]==0x1000+i && writes.word[i]==(uint16_t)(lo|((unsigned)hi<<8)));
    }
    memset(m->ram,0,sizeof m->ram);
    m->ram[0]=0x68; m->ram[0xc1]=0x0f; m->ram[0xc2]=0x1f;
    m->ram[0xbe]=0; m->ram[0xbf]=0x23;
    m->ram[0x300]=0x1f;
    for(unsigned i=0;i<40;++i) m->ram[0x301+i]=(uint8_t)(i+1);
    assert(theron_v1_scene_row_staging_begin(&source,&bus,map,0x69,false)==THERON_ROW_STAGING_VDC);
    assert(m->mpr[3]==0x77 && m->mpr[4]==0x78 && m->ram[0xc0]==41 &&
        m->ram[0x9b]==1 && m->ram[0x9e]==0 && m->ram[0x15]==0x23);
    for(unsigned x=0;x<8;++x) {
        uint8_t mask=(uint8_t)(x+1);
        assert(m->ram[0x82+x]==mask);
        for(unsigned j=0;j<4;++j)
            assert(m->ram[0x62+8*j+x]==(uint8_t)((9+8*j+x)&(uint8_t)~mask));
    }
    /* Existing mask is intersected with the next mask. */
    memset(m->ram+0x82,0xf0,8); m->ram[0xc0]=0; m->ram[0xc2]=0x10;
    assert(theron_v1_scene_row_staging_begin(&source,&bus,map,0x69,false)==THERON_ROW_STAGING_VDC);
    for(unsigned x=0;x<8;++x) assert(m->ram[0x82+x]==(uint8_t)(0xf0&(x+1)));
    /* The zero record hands off to $C721 without changing the cursor base. */
    m->ram[0xc0]=0; m->ram[0x300]=0;
    assert(theron_v1_scene_row_staging_begin(&source,&bus,map,0x69,false)==THERON_ROW_STAGING_ADVANCE);
    assert(m->ram[0xc0]==1 && m->ram[0x9e]==0);
    /* Shared record restores $BE/$BF and caller cursor. */
    m->ram[0xc0]=0; m->ram[0x300]=0x21; m->ram[0x301]=0x40;
    m->ram[0xc2]=1;
    for(unsigned x=0;x<8;++x) m->banks[0x0c][0x440+x]=(uint8_t)(0xa0+x);
    m->ram[0x9b]=0;
    assert(theron_v1_scene_row_staging_begin(&source,&bus,map,0x69,false)==THERON_ROW_STAGING_VDC);
    assert(m->ram[0xbe]==0 && m->ram[0xbf]==0x23 && m->ram[0xc0]==2 && m->mpr[3]==0x74);
    for(unsigned x=0;x<8;++x) assert(m->ram[0x62+x]==(uint8_t)(0xa0+x));
    /* Real regional source bytes, indirect block reference. */
    m->ram[0xc0]=0; m->ram[0xc2]=1; m->ram[0x300]=2;
    m->ram[0x301]=0x12; m->ram[0x302]=3; m->ram[0x9b]=0;
    assert(theron_v1_scene_row_staging_begin(&source,&bus,map,0x69,false)==THERON_ROW_STAGING_VDC);
    assert(m->mpr[5]==0x75 && m->ram[0xc0]==1 && m->ram[0x14]==0x12);
    assert(!memcmp(m->ram+0x62,m->banks[0x0d]+0x1200,8));
    /* Reject wrong mapping and modified source before any writes. */
    uint8_t old=m->ram[0xc0];
    assert(theron_v1_scene_row_staging_begin(&source,&bus,map,0x68,false)==THERON_ROW_STAGING_INVALID);
    assert(m->ram[0xc0]==old);
    m->banks[1][0xd0a]^=1;
    assert(theron_v1_scene_row_staging_begin(&source,&bus,map,0x69,false)==THERON_ROW_STAGING_INVALID);
    assert(m->ram[0xc0]==old);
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
    puts("PASS: direct row staging"); return 0;
}
