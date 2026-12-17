#include "theron_v1_scene_ground_lookup_bridge.h"
#include "theron_v1_track02.h"
#include "theron_v1_scene_media_internal.h"
#ifdef NDEBUG
#undef NDEBUG
#endif
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
typedef struct {
    uint8_t banks[32][8192],ram[8192],mpr[8],log[32];
    unsigned count;
} Memory;
static uint8_t *at(Memory *m,uint16_t a)
{
    uint8_t bank=m->mpr[a>>13];
    if (bank==0xf8) return m->ram+(a&8191u);
    assert(bank>=0x68 && bank<0x88);
    return m->banks[bank-0x68]+(a&8191u);
}
static bool view(void *p,uint8_t bank,TheronV1SceneGroundBank *out)
{
    Memory *m=p;
    if (bank<0x68 || bank>=0x88) return false;
    *out=(TheronV1SceneGroundBank){bank,m->banks[bank-0x68],8192}; return true;
}
static uint8_t rd(void *p,uint16_t a) { return *at(p,a); }
static void wr(void *p,uint16_t a,uint8_t v) { *at(p,a)=v; }
static void map(void *p,unsigned n,uint8_t bank)
{
    Memory *m=p; assert(n<8); m->mpr[n]=bank;
    if (n==3) { assert(m->count<sizeof m->log); m->log[m->count++]=bank; }
}
static void map5(void *p,uint8_t bank) { map(p,5,bank); }
static void observe(void *p,uint16_t address,uint16_t word)
{ (void)address; (void)word; ++*(unsigned *)p; }
static int run(const char *path,const char *md5,bool jp)
{
    FILE *f=fopen(path,"rb"); if (!f || fseek(f,0,SEEK_END)) return 1;
    long n=ftell(f); if (n<=0 || fseek(f,0,SEEK_SET)) return 1;
    uint8_t *data=malloc((size_t)n); Memory *m=calloc(1,sizeof *m);
    assert(data && m && fread(data,1,(size_t)n,f)==(size_t)n); fclose(f);
    TheronV1SceneGroundLookupBridgeSource source;
    assert(theron_v1_scene_ground_lookup_bridge_read(data,(size_t)n,md5,&source));
    for (unsigned i=0;i<32;++i)
        assert(scene_media_copy_user(data,(size_t)n,md5,(jp?0x81800u:0x82000u)+8192u*i,
                                     m->banks[i],8192));
    unsigned tab=jp?0x9e3u:0x9b7u, type=5, index=0;
    uint8_t *table=m->banks[12];
    uint16_t start=(uint16_t)(table[tab+0x10u+type]|(unsigned)table[tab+0x20u+type]<<8);
    uint8_t stride=table[tab+type], bank=(uint8_t)(0x68u+table[tab+0x30u+type]);
    uint16_t ptr=0;
    for (;index<1024;++index) {
        ptr=(uint16_t)(start+index*stride);
        if (bank>=0x68 && bank<0x88 && ptr>=0x6000 && ptr<=0x7ffe) break;
    }
    assert(index<1024);
    uint16_t handle=(uint16_t)(0x4000u|(type<<10)|index);
    uint8_t *record=m->banks[bank-0x68]+ptr-0x6000;
    record[0]=0xfe; record[1]=0xff;
    m->mpr[1]=0xf8; m->mpr[2]=0x69; m->mpr[3]=0x6a;
    m->mpr[4]=0x6b; m->mpr[5]=0x70; m->mpr[6]=0x69;
    TheronV1BitmapBlockBus bus={m,rd,wr,map5};
    for (unsigned route=0;route<2;++route) {
        memset(m->ram,0,sizeof m->ram); m->count=0;
        m->ram[0]=0x68; m->ram[1]=0x34; m->ram[2]=0x12;
        m->ram[0x4b]=(uint8_t)handle; m->ram[0x4c]=(uint8_t)(handle>>8);
        m->mpr[3]=0x6a; m->mpr[4]=0x6b; m->mpr[5]=0x70;
        TheronV1SceneGroundLookupBridge st={0}; uint16_t pc=0;
        uint16_t handler=route?(jp?0xb104:0xb187):(jp?0xb13e:0xb1c1);
        assert(theron_v1_scene_ground_lookup_bridge_begin(&source,&bus,map,m->ram,
            sizeof m->ram,handler,0x70,false,1,0,&st,&pc)==THERON_LOOKUP_BRIDGE_SCAN);
        assert(pc==(jp?0xa63f:0xa64d) && m->ram[0x57]==0 && m->ram[0x58]==0);
        TheronV1SceneGroundLookupBridgeAction action=theron_v1_scene_ground_lookup_bridge_step(
            &source,&bus,map,m->ram,sizeof m->ram,view,m,0x70,false,&st,&pc);
        assert(m->count>=2 && m->log[0]==0x74 && m->log[1]==bank);
        if (!route) {
            assert(action==THERON_LOOKUP_BRIDGE_RETURN && pc==handler+9u &&
                m->ram[0x71c]==1 && m->ram[1]==0x34 && m->ram[2]==0x12);
        } else {
            assert(action==THERON_LOOKUP_BRIDGE_CONTINUE && pc==(jp?0xb111:0xb194));
            assert(theron_v1_scene_ground_lookup_bridge_continue(&source,&bus,map,m->ram,
                sizeof m->ram,0x70,false,1,&st,&pc)==THERON_LOOKUP_BRIDGE_SCAN);
            TheronV1SceneGroundLookupBridgeAction second;
            unsigned steps=0;
            do {
                second=theron_v1_scene_ground_lookup_bridge_step(&source,&bus,map,m->ram,
                    sizeof m->ram,view,m,0x70,false,&st,&pc);
                assert(++steps<=3u);
            } while (second==THERON_LOOKUP_BRIDGE_SCAN);
            assert(second==THERON_LOOKUP_BRIDGE_RETURN);
            assert(pc==(jp?0xb11f:0xb1a2) && m->ram[0x71c]==1 &&
                m->ram[1]==0x34 && m->ram[2]==0x12);
        }
    }
    /* The source-selected $B104 descriptor can reach actual VDC writes. */
    bool rendered=false;
    for (unsigned index_value=0;index_value<16u && !rendered;++index_value) {
        memset(m->ram,0,sizeof m->ram); m->count=0;
        m->ram[0]=0x68; m->ram[7]=(uint8_t)index_value;
        m->ram[0x4b]=(uint8_t)handle; m->ram[0x4c]=(uint8_t)(handle>>8);
        m->ram[0x71e]=224; m->ram[0x71b]=8; m->ram[0x71c]=8;
        m->mpr[2]=0x69; m->mpr[3]=0x6a; m->mpr[4]=0x6b; m->mpr[5]=0x70;
        TheronV1SceneGroundLookupBridge draw_state={0}; uint16_t draw_pc=0;
        TheronV1SceneGroundLookupBridgeAction begin_action=theron_v1_scene_ground_lookup_bridge_begin(
            &source,&bus,map,m->ram,sizeof m->ram,jp?0xb104:0xb187,0x70,false,1,0,
            &draw_state,&draw_pc);
        assert(begin_action==THERON_LOOKUP_BRIDGE_SCAN);
        TheronV1SceneGroundLookupBridgeAction action=theron_v1_scene_ground_lookup_bridge_step(
            &source,&bus,map,m->ram,sizeof m->ram,view,m,0x70,false,&draw_state,&draw_pc);
        if (action!=THERON_LOOKUP_BRIDGE_DRAW) continue;
        Theron_V1_VdcDevice *vdc=malloc(sizeof *vdc); assert(vdc);
        unsigned writes=0; theron_v1_vdc_device_init(vdc);
        theron_v1_vdc_device_set_vwr_observer(vdc,observe,&writes);
        TheronV1SceneObjectRenderAction tile=theron_v1_scene_object_render_tile(
            &source.handler.render,vdc,&bus,map,false,&draw_state.render);
        rendered=tile!=THERON_OBJECT_RENDER_INVALID && writes>0;
        free(vdc);
    }
    assert(rendered);
    /* A979 remains external when its selection matches. */
    memset(m->ram,0,sizeof m->ram); m->ram[0]=0x68; m->mpr[5]=0x70;
    m->ram[0x4b]=(uint8_t)handle; m->ram[0x4c]=(uint8_t)((handle>>8)&0x3f);
    TheronV1SceneGroundLookupBridge st={0}; uint16_t pc=0;
    assert(theron_v1_scene_ground_lookup_bridge_begin(&source,&bus,map,m->ram,
        sizeof m->ram,jp?0xb13e:0xb1c1,0x70,false,1,0,&st,&pc)==THERON_LOOKUP_BRIDGE_SCAN);
    assert(theron_v1_scene_ground_lookup_bridge_step(&source,&bus,map,m->ram,sizeof m->ram,
        view,m,0x70,false,&st,&pc)==THERON_LOOKUP_BRIDGE_EXTERNAL);
    assert(pc==(jp?0xa63f:0xa64d));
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
    for (unsigned i=0;i<4;++i) if(paths[i]) {
        if (run(paths[i],ids[i],i<2)) return 1;
        ++count;
    }
    if (!count) return 77;
    puts("PASS: bounded ground lookup bridge"); return 0;
}
