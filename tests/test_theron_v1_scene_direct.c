#include "theron_v1_scene_post_commands.h"
#include "theron_v1_scene_direct.h"
#include "theron_v1_host_vdc_bus.h"
#include "theron_v1_scene_plane.h"
#include "theron_v1_scene_row_prefix.h"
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
static void map(void *p,unsigned n,uint8_t v)
{ assert(n<8); ((Memory *)p)->mpr[n]=v; }
static void advance(void *p,unsigned n) { (void)p; (void)n; }
static TheronV1CpuIrqSample last(void *p,uint8_t flags)
{ (void)p; return (TheronV1CpuIrqSample){.previous_p=flags}; }
typedef struct { unsigned count; uint16_t address[16],word[16]; } VwrWrites;
static void observe_vwr(void *p,uint16_t address,uint16_t word)
{
    VwrWrites *w=p;
    assert(w->count<16);
    w->address[w->count]=address; w->word[w->count++]=word;
}
static int run(const char *path,const char *md5,bool jp)
{
    FILE *f=fopen(path,"rb"); if (!f || fseek(f,0,SEEK_END)) return 1;
    long n=ftell(f); if(n<=0 || fseek(f,0,SEEK_SET)) return 1;
    uint8_t *data=malloc((size_t)n); Memory *m=calloc(1,sizeof *m);
    assert(data && m && fread(data,1,(size_t)n,f)==(size_t)n); fclose(f);
    TheronV1ScenePostCommandsSource source;
    assert(theron_v1_scene_post_commands_read(data,(size_t)n,md5,&source));
    for(unsigned i=0;i<32;++i)
        assert(scene_media_copy_user(data,(size_t)n,md5,(jp?0x81800u:0x82000u)+8192u*i,
            m->banks[i],8192));
    m->mpr[1]=0xf8; m->mpr[2]=0x69; m->mpr[3]=0x6a; m->mpr[4]=0x6b;
    m->mpr[5]=0x70; m->mpr[6]=0x69;
    Theron_V1_VdcDevice device;
    theron_v1_vdc_device_init(&device);
    TheronV1VdcDisplayClock video={.device=&device};
    TheronV1HostCpuIrqBus raw={m,advance,rd,rd,wr,last};
    TheronV1HostVdcBus adapter;
    TheronV1HostCpuIrqBus cpu_bus;
    TheronV1BitmapBlockBus bus;
    assert(theron_v1_host_vdc_bus_bind(&adapter,m->mpr,&video,&raw,&cpu_bus));
    assert(theron_v1_host_vdc_bitmap_bind(&adapter,&bus));
    unsigned draws=0,returns=0;
    for(unsigned mode=0;mode<2;++mode) {
        memset(m->ram,0,sizeof m->ram);
        m->ram[0]=0x68; m->ram[1]=0x34; m->ram[2]=0x12;
        m->ram[0x47]=0xa0; m->ram[0x48]=0x0c; m->ram[0x71c]=1;
        m->ram[0x71e]=mode?224:0; m->ram[0x71b]=8;
        map(m,3,0x6a); map(m,4,0x6b);
        /* Controlled geometry at the live descriptor pointer selected by
           the authentic inline $12 bank. */
        static const uint8_t geometry[]={0,20,100,20,100,0};
        memcpy(m->banks[0x12]+((jp?0x7f5cu:0x7c4du)&8191u),geometry,sizeof geometry);
        TheronV1ScenePostCommands st={0}; TheronV1ScenePostCommandsCall call,next;
        assert(theron_v1_scene_post_commands_begin(&source,&bus,m->ram,sizeof m->ram,
            jp?0xb0ec:0xb16f,0x70,false,1,2,&st,&call)==THERON_POST_COMMANDS_DISPLAY);
        assert(theron_v1_scene_post_commands_display_begin(&source,&bus,m->ram,
            sizeof m->ram,&call,&st,&next));
        call=next;
        TheronV1ScenePostClipAction a=theron_v1_scene_post_commands_display_clip(
            &source,&bus,theron_v1_host_vdc_map_mpr,m->ram,sizeof m->ram,0x70,0x69,false,&call,&st,&next);
        assert(a!=THERON_POST_CLIP_INVALID && m->mpr[3]==0x7a && m->mpr[4]==0x7b);
        if(a==THERON_POST_CLIP_DRAW) {
            ++draws; assert(next.pc==0xc19c);
            TheronV1SceneDirectSource direct;
            assert(theron_v1_scene_direct_read(data,(size_t)n,md5,&direct));
            TheronV1SceneDirect ds={0}; TheronV1SceneDirectCall dc;
            TheronV1ScenePlaneSource plane;
            assert(theron_v1_scene_plane_read(data,(size_t)n,md5,&plane));
            m->ram[0x7a2]=0;
            TheronV1SceneDirectAction da=theron_v1_scene_direct_run_planes(
                &direct,&plane,&bus,theron_v1_host_vdc_map_mpr,0x70,0x69,false,st.display_saved_pointer,
                &ds,&dc);
            assert(da==THERON_DIRECT_ROWS && dc.pc==0xcc9b && ds.remaining==0);
            TheronV1SceneRowPrefixSource row;
            TheronV1SceneRowPrefix rs={0};
            TheronV1SceneRowPrefixCall rc;
            assert(theron_v1_scene_row_prefix_read(data,(size_t)n,md5,&row));
            assert(theron_v1_scene_row_prefix_begin(&row,&bus,theron_v1_host_vdc_map_mpr,0x69,false,
                &rs,&rc)==THERON_ROW_PREFIX_NEXT && rc.pc==0xcd0a);
            TheronV1SceneRowStagingSource staging;
            assert(theron_v1_scene_row_staging_read(data,(size_t)n,md5,&staging));
            /* A controlled empty stream exercises the source's $C721
             * handoff after the real direct prefix on the same bus. */
            m->ram[0xbe]=0; m->ram[0xbf]=0x23; m->ram[0xc0]=0;
            assert(theron_v1_scene_row_staging_begin(&staging,&bus,
                theron_v1_host_vdc_map_mpr,0x69,false)==THERON_ROW_STAGING_ADVANCE);
            assert(m->ram[0xc0]==1);
            /* Feed a real regional inline record through the same mapped
             * CPU/VDC bus. Its placement in RAM is controlled here. */
            unsigned offset=jp?0xc0cu:0xc2du;
            memcpy(m->ram+0x300,m->banks[15]+offset,41);
            m->ram[0xc0]=0; m->ram[0xc2]=0x1f; m->ram[0x9b]=0;
            m->ram[0x21]=0; m->ram[0x22]=0x10;
            m->ram[0x24]=0; m->ram[0x92]=0;
            assert(theron_v1_scene_row_staging_begin(&staging,&bus,
                theron_v1_host_vdc_map_mpr,0x69,false)==THERON_ROW_STAGING_VDC);
            VwrWrites writes={0};
            theron_v1_vdc_device_set_vwr_observer(&device,observe_vwr,&writes);
            assert(theron_v1_scene_row_staging_transfer(&staging,&bus,&device,0x69,false));
            assert(writes.count==16 && m->mpr[5]==0x69);
            for(unsigned i=0;i<16;++i) {
                unsigned half=i/8,x=i%8;
                uint8_t lo=m->banks[1][m->ram[0x62+16*half+x]];
                uint8_t hi=m->banks[1][m->ram[0x6a+16*half+x]];
                assert(writes.address[i]==0x1000+i &&
                    writes.word[i]==(uint16_t)(lo|((unsigned)hi<<8)));
            }
            theron_v1_vdc_device_set_vwr_observer(&device,NULL,NULL);
            /* The remaining row routine is caller-owned in this test. */
            map(m,5,0x72);
            assert(theron_v1_scene_direct_finish(&direct,&bus,m->ram,sizeof m->ram,
                0xc1d3,false,&ds,&dc)==THERON_DIRECT_RETURN);
            assert(m->mpr[5]==0x70 && dc.pc==(jp?0xb103:0xb186) &&
                m->ram[1]==0x34 && m->ram[2]==0x12);
        }
        else {
            ++returns; assert(next.pc==(jp?0xb103:0xb186));
            assert(m->ram[1]==0x34 && m->ram[2]==0x12 &&
                m->ram[0x727]==0 && m->ram[0x71b]==0xff);
        }
        assert(theron_v1_scene_post_commands_display_clip(&source,&bus,theron_v1_host_vdc_map_mpr,m->ram,
            sizeof m->ram,0x70,0x69,false,&call,&st,&next)==THERON_POST_CLIP_INVALID);
    }
    assert(draws==1 && returns==1);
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
    puts("PASS: direct renderer source composition"); return 0;
}
