#include "theron_v1_native_scene_row_call.h"
#include "theron_v1_scene_row_callback.h"
#include "theron_v1_vdc_device.h"
#include "../src/theron/theron_v1_scene_media_internal.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

typedef struct {
    uint8_t ram[8192], cd[THERON_COLD_BUS_CD_BYTES], backup[2048];
    Theron_V1_VdcDevice vdc;
    TheronV1SceneColdMappedBus bus;
} Machine;
static bool io_read(void *ctx,uint32_t a,uint8_t *v)
{ Machine *m=ctx; return a>=0x1fe000 && a<0x1fe004 && theron_v1_vdc_device_read_vrr(&m->vdc,a&3u,v); }
static bool io_write(void *ctx,uint32_t a,uint8_t v)
{
    Machine *m=ctx;
    if (a<0x1fe000 || a>=0x1fe004) return false;
    (void)theron_v1_vdc_device_write(&m->vdc,a&3u,v,NULL); return true;
}
static void init(Machine *m,const uint8_t *data,size_t n,const char *md5,bool jp)
{
    memset(m,0,sizeof *m);
    size_t base=jp ? 0x81800u : 0x82000u;
    for (unsigned i=0;i<32;++i)
        assert(scene_media_copy_user(data,n,md5,base+8192u*i,m->cd+8192u*i,8192));
    TheronV1SceneColdBusStorage storage={.main_ram=m->ram,.main_size=sizeof m->ram,
        .cd_ram=m->cd,.cd_size=sizeof m->cd,.backup_ram=m->backup,
        .backup_size=sizeof m->backup,.read_other=io_read,.write_other=io_write,
        .other_context=m};
    const uint8_t mpr[]={0xff,0xf8,0x68,0x69,0x6a,0x6b,0x69,0};
    assert(theron_v1_scene_cold_bus_bind(&m->bus,&storage,mpr,false));
    theron_v1_vdc_device_init(&m->vdc);
}
static uint8_t flat_rd(void *ctx,uint16_t a)
{ uint8_t v; assert(theron_v1_scene_cold_bus_read(&((Machine *)ctx)->bus,a,&v)); return v; }
static void flat_wr(void *ctx,uint16_t a,uint8_t v)
{ assert(theron_v1_scene_cold_bus_write(&((Machine *)ctx)->bus,a,v)); }
static void map(void *ctx,unsigned p,uint8_t bank)
{ assert(theron_v1_scene_cold_bus_set_mpr(&((Machine *)ctx)->bus,p,bank)); }
static void unused_map5(void *ctx,uint8_t bank) { (void)ctx; (void)bank; assert(0); }
static void run(const uint8_t *data,size_t size,const char *md5,bool jp)
{
    TheronV1NativeSceneRowCallSource src; TheronV1SceneRowCallbackSource ref;
    assert(theron_v1_native_scene_row_call_read(data,size,md5,&src));
    assert(theron_v1_scene_row_callback_source_read(data,size,md5,&ref));
    Machine *a=malloc(sizeof *a),*b=malloc(sizeof *b); assert(a && b);
    init(a,data,size,md5,jp); init(b,data,size,md5,jp);
    const uint8_t vals[]={0,1,2,0x0e,0x7f,0xff};
    for (unsigned i=0;i<sizeof vals;++i) for (unsigned j=0;j<sizeof vals;++j) {
        memset(a->ram,0,sizeof a->ram); memset(b->ram,0,sizeof b->ram);
        theron_v1_vdc_device_init(&a->vdc); theron_v1_vdc_device_init(&b->vdc);
        a->bus.mpr[6]=b->bus.mpr[6]=0x69;
        a->ram[0]=b->ram[0]=0x68;
        a->ram[0xc4]=b->ram[0xc4]=2;
        TheronV1ColdCpu tile={.pc=0xc525,.sp=0xe0};
        unsigned tc=0;
        assert(theron_v1_native_scene_row_call_step(&src,&a->bus,&tile,&tc)==THERON_NATIVE_ROW_CALL_STEP && tc==6);
        assert(theron_v1_native_scene_row_call_step(&src,&a->bus,&tile,&tc)==THERON_NATIVE_ROW_CALL_TILE && tc==4);
        assert(tile.pc==0xc522 && a->ram[0xc4]==1);
        a->ram[0xc4]=b->ram[0xc4]=1;
        a->ram[0xeba+(jp?0:1)]=b->ram[0xeba+(jp?0:1)]=vals[i];
        a->ram[0xebb+(jp?0:1)]=b->ram[0xebb+(jp?0:1)]=vals[j];
        a->ram[0x7a+(jp?0:1)]=b->ram[0x7a+(jp?0:1)]=vals[j];
        a->ram[0x924]=b->ram[0x924]=i&1u;
        a->ram[0x922]=b->ram[0x922]=j&1u;
        TheronV1ColdCpu cpu={.pc=0xc525,.a=vals[i],.x=0,.y=vals[j],.sp=0xe0};
        TheronV1BitmapBlockBus flat={b,flat_rd,flat_wr,unused_map5};
        TheronV1SceneRowCallbackResult r;
        assert(theron_v1_scene_row_callback(&ref,&b->vdc,&flat,map,0x69,cpu.a,cpu.y,false,&r));
        unsigned cycles=0,steps=0; TheronV1NativeRowCallResult result;
        do {
            uint16_t pc=cpu.pc;
            result=theron_v1_native_scene_row_call_step(&src,&a->bus,&cpu,&cycles);
            if (result==THERON_NATIVE_ROW_CALL_INVALID)
                fprintf(stderr,"invalid %s case %u,%u pc=%04x sp=%02x\n",jp?"JP":"US",i,j,pc,cpu.sp);
            assert(result!=THERON_NATIVE_ROW_CALL_INVALID && cycles && ++steps<1000);
        } while (result==THERON_NATIVE_ROW_CALL_STEP);
        assert(result==THERON_NATIVE_ROW_CALL_RETURN && cpu.pc==0xc52e && cpu.sp==0xe0);
        assert(cpu.a==r.a && cpu.x==r.x && cpu.y==r.y && a->bus.mpr[6]==0x69);
        assert(!memcmp(a->vdc.vram,b->vdc.vram,sizeof a->vdc.vram));
        assert(a->ram[0x927]==b->ram[0x927]);
        assert(!memcmp(a->ram+0xe3a,b->ram+0xe3a,3));
        assert(!memcmp(a->ram+0xe7a,b->ram+0xe7a,3));
        assert(!memcmp(a->ram+0xeba,b->ram+0xeba,3));
    }
    free(a); free(b);
}
int main(void)
{
    const char *paths[]={getenv("FIRESTAFF_THERON_TRACK02_JP_RAW"),getenv("FIRESTAFF_THERON_TRACK02_RAW")};
    const char *ids[]={THERON_TRACK02_MD5_JP_BIN,THERON_TRACK02_MD5_US_BIN};
    unsigned count=0;
    for (unsigned i=0;i<2;++i) if (paths[i]) {
        FILE *f=fopen(paths[i],"rb"); assert(f && !fseek(f,0,SEEK_END));
        long n=ftell(f); assert(n>0 && !fseek(f,0,SEEK_SET));
        uint8_t *d=malloc((size_t)n); assert(d && fread(d,1,(size_t)n,f)==(size_t)n);
        fclose(f); run(d,(size_t)n,ids[i],i==0); free(d); ++count;
    }
    if (!count) { puts("SKIP: private Track 02 media not staged"); return 77; }
    puts("PASS: live scene row call versus source callback"); return 0;
}
