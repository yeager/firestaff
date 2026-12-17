#include "theron_v1_scene_ground_handler.h"
#include "theron_v1_track02.h"
#include "theron_v1_scene_media_internal.h"
#ifdef NDEBUG
#undef NDEBUG
#endif
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
typedef struct { uint8_t bank[32][8192],ram[8192],mpr[8]; } Mem;
static uint8_t *at(Mem *m,uint16_t a)
{
    uint8_t b=m->mpr[a>>13];
    if (b==0xf8) return m->ram+(a&8191u);
    if (!(b>=0x68 && b<0x88)) fprintf(stderr,"unmapped %04x bank %02x\n",a,b);
    assert(b>=0x68 && b<0x88);
    return m->bank[b-0x68]+(a&8191u);
}
static uint8_t rd(void *p,uint16_t a) { return *at(p,a); }
static void wr(void *p,uint16_t a,uint8_t v) { *at(p,a)=v; }
static void map(void *p,unsigned n,uint8_t v) { ((Mem *)p)->mpr[n]=v; }
static void map5(void *p,uint8_t v) { map(p,5,v); }
static void observe(void *p,uint16_t a,uint16_t w)
{ (void)a; (void)w; ++*(unsigned *)p; }
static int run(const char *path,const char *md5,bool jp)
{
    FILE *f=fopen(path,"rb"); if (!f || fseek(f,0,SEEK_END)) return 1;
    long n=ftell(f); if (n<=0 || fseek(f,0,SEEK_SET)) return 1;
    uint8_t *data=malloc((size_t)n); Mem *m=calloc(1,sizeof *m);
    assert(data && m && fread(data,1,(size_t)n,f)==(size_t)n); fclose(f);
    TheronV1SceneGroundHandlerSource source;
    assert(theron_v1_scene_ground_handler_read(data,(size_t)n,md5,&source));
    assert(source.jp==jp);
    for (unsigned i=0;i<32;++i)
        assert(scene_media_copy_user(data,(size_t)n,md5,
            (jp?0x81800u:0x82000u)+8192u*i,m->bank[i],8192u));
    m->mpr[1]=0xf8; m->mpr[2]=0x69; m->mpr[3]=0x6a;
    m->mpr[4]=0x6b; m->mpr[5]=0x70; m->mpr[6]=0x69;
    TheronV1BitmapBlockBus bus={m,rd,wr,map5};
    TheronV1SceneGroundHandler state={0}; uint16_t pc=0;
    uint16_t clear=jp?0xb29c:0xb31f, first=jp?0xb120:0xb1a3;
    m->ram[0x47]=0x60;
    assert(theron_v1_scene_ground_handler_begin(&source,&bus,map,clear,0x70,false,
        &state,&pc)==THERON_GROUND_HANDLER_RETURN);
    assert(pc==clear+2u && !m->ram[0x47]);
    assert(theron_v1_scene_ground_handler_begin(&source,&bus,map,0xb104,0x70,false,
        &state,&pc)==THERON_GROUND_HANDLER_UNSUPPORTED);
    /* The controlled live bounds reject the C1DF clip. Check the actual
     * source return and both conditional branches, including the second call. */
    for (unsigned mask=0;mask<=4;mask+=4) {
        memset(m->ram,0,sizeof m->ram); m->ram[0x48]=(uint8_t)mask;
        m->ram[0x28]=0; m->ram[0x00]=0x68;
        TheronV1SceneGroundHandlerAction a=theron_v1_scene_ground_handler_begin(
            &source,&bus,map,(uint16_t)(first+8u),0x70,false,&state,&pc);
        assert(a==THERON_GROUND_HANDLER_RETURN);
        assert(pc==first+29u);
        assert(!state.pending);
        m->mpr[3]=0x6a; m->mpr[4]=0x6b;
    }
    /* $A61D immediate $FFFE, with source-owned scratch and counter. */
    memset(m->ram,0,sizeof m->ram);
    uint16_t b104=jp?0xb104:0xb187, b13e=jp?0xb13e:0xb1c1;
    assert(theron_v1_scene_ground_handler_begin_xy(&source,&bus,map,b104,0x70,
        false,0x12,0x34,&state,&pc)==THERON_GROUND_HANDLER_UNSUPPORTED);
    m->ram[0]=0x68; m->ram[0x4b]=0xfe; m->ram[0x4c]=0xff; m->ram[0x71c]=0xff;
    assert(theron_v1_scene_ground_handler_begin_xy(&source,&bus,map,b13e,0x70,
        false,0x12,0x34,&state,&pc)==THERON_GROUND_HANDLER_RETURN);
    assert(state.return_a==4 && state.return_x==0x21 && state.return_y==3);
    assert(pc==b13e+9u && m->ram[0x57]==0x12 && m->ram[0x58]==0x34 &&
        m->ram[0x52]==1 && m->ram[3]==(uint8_t)(b13e+6u) &&
        m->ram[4]==(uint8_t)((b13e+6u)>>8) && !m->ram[0x71c]);
    /* Clip the $B104 draw, then exercise the separate $51=0 return. */
    m->ram[0x71e]=0;
    assert(theron_v1_scene_ground_handler_begin_xy(&source,&bus,map,b104,0x70,
        false,0x56,0x78,&state,&pc)==THERON_GROUND_HANDLER_CONTINUE);
    assert(pc==(jp?0xb111u:0xb194u));
    m->ram[0x51]=1;
    assert(theron_v1_scene_ground_handler_continue_b104(&source,&bus,map,0x70,
        false,0x23,&state,&pc)==THERON_GROUND_HANDLER_UNSUPPORTED);
    m->ram[0x51]=0; m->ram[0x71f]=0x55;
    assert(theron_v1_scene_ground_handler_continue_b104(&source,&bus,map,0x70,
        false,0x23,&state,&pc)==THERON_GROUND_HANDLER_RETURN);
    assert(state.return_a==4 && state.return_x==0x49 && state.return_y==3);
    assert(pc==(jp?0xb11fu:0xb1a2u) && m->ram[0x57]==0 && m->ram[0x58]==0x23 &&
        m->ram[0x52]==1 && m->ram[0x71c]==1 && m->ram[0x71b]==0xff &&
        m->ram[0x71f]==(jp?0:0x55));
    /* Controlled bounds admit the real inline descriptors. Exercise the
     * renderer's first tile against the live VDC observer. */
    for (unsigned route=0;route<3;++route) {
        memset(m->ram,0,sizeof m->ram);
        m->mpr[3]=0x6a; m->mpr[4]=0x6b; m->mpr[5]=0x70;
        m->ram[0]=0x68; m->ram[7]=1; m->ram[0x71e]=224;
        m->ram[0x71b]=8; m->ram[0x71c]=8;
        m->ram[0x48]=route==1?4:0;
        TheronV1SceneGroundHandlerAction visible=theron_v1_scene_ground_handler_begin(
            &source,&bus,map,(uint16_t)(first+(route?8u:0u)),0x70,false,&state,&pc);
        if (route) {
            assert(visible==THERON_GROUND_HANDLER_DRAW ||
                   visible==THERON_GROUND_HANDLER_RETURN);
            if (visible==THERON_GROUND_HANDLER_RETURN) {
                assert(pc==first+29u); continue;
            }
        }
        assert(visible==THERON_GROUND_HANDLER_DRAW && pc==0xc522u);
        assert(state.expected_pc==(route==0 ? first+7u :
                                    route==1 ? first+21u : first+29u));
        assert(theron_v1_scene_ground_handler_resume(&source,&bus,map,0x70,false,
            0,&state,&pc)==THERON_GROUND_HANDLER_INVALID);
    }
    bool rendered=false;
    for (unsigned index=0;index<16u && !rendered;++index) {
        memset(m->ram,0,sizeof m->ram);
        m->mpr[2]=0x69; m->mpr[3]=0x6a; m->mpr[4]=0x6b; m->mpr[5]=0x70;
        m->ram[0]=0x68; m->ram[7]=(uint8_t)index; m->ram[0x71e]=224;
        m->ram[0x71b]=8; m->ram[0x71c]=8;
        if (theron_v1_scene_ground_handler_begin(&source,&bus,map,first,0x70,
            false,&state,&pc)!=THERON_GROUND_HANDLER_DRAW) continue;
        Theron_V1_VdcDevice *vdc=malloc(sizeof *vdc); assert(vdc);
        unsigned writes=0; theron_v1_vdc_device_init(vdc);
        theron_v1_vdc_device_set_vwr_observer(vdc,observe,&writes);
        TheronV1SceneObjectRenderAction tile=theron_v1_scene_object_render_tile(
            &source.render,vdc,&bus,map,false,&state.render);
        rendered=tile!=THERON_OBJECT_RENDER_INVALID && writes>0;
        free(vdc);
    }
    assert(rendered);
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
        if(run(paths[i],ids[i],i<2)) return 1;
        ++count;
    }
    if (!count) return 77;
    puts("PASS: source ground handlers"); return 0;
}
