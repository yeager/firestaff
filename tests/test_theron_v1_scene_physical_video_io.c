#include "theron_v1_scene_physical_video_io.h"
#include "theron_v1_track02.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>

#define IO(x) ((UINT32_C(0xff)<<13)|(x))
static uint8_t main_ram[8192], cd_ram[THERON_COLD_BUS_CD_BYTES], backup[2048];
static Theron_V1_VdcDevice vdc;
static TheronV1VcePalettePorts vce;
static TheronV1VdcDisplayClock display;
static TheronV1SceneColdMappedBus cold;
static TheronV1ScenePhysicalVideoIo video;
static uint8_t control;
typedef struct { bool fail; unsigned reads,writes; uint32_t last; } Fallback;
static Fallback fallback;
static bool read_other(void *ctx,uint32_t a,uint8_t *v)
{
    Fallback *f=ctx; ++f->reads; f->last=a;
    if (f->fail) return false;
    *v=0x5a; return true;
}
static bool write_other(void *ctx,uint32_t a,uint8_t v)
{
    Fallback *f=ctx; (void)v; ++f->writes; f->last=a; return !f->fail;
}
static void init(void)
{
    theron_v1_vdc_device_init(&vdc); theron_v1_vce_palette_init(&vce);
    display=(TheronV1VdcDisplayClock){.device=&vdc};
    TheronV1SceneColdBusStorage storage={.main_ram=main_ram,.main_size=sizeof main_ram,
        .cd_ram=cd_ram,.cd_size=sizeof cd_ram,.backup_ram=backup,.backup_size=sizeof backup,
        .read_other=theron_v1_scene_physical_video_io_read,
        .write_other=theron_v1_scene_physical_video_io_write,.other_context=&video};
    uint8_t mpr[8]={0xff,0xf7,0x40};
    assert(theron_v1_scene_cold_bus_bind(&cold,&storage,mpr,false));
    assert(theron_v1_scene_physical_video_io_bind(&video,&cold,&display,&vce,
        &control,read_other,write_other,&fallback));
}
static void palette(const uint8_t *payload)
{
    assert(theron_v1_scene_cold_bus_write(&cold,0x402,0xe0));
    assert(theron_v1_scene_cold_bus_write(&cold,0x403,0));
    for(unsigned i=0;i<64;++i)
        assert(theron_v1_scene_cold_bus_write(&cold,0x404+(i&1u),payload[i]));
    assert(vce.address==0x100);
    for(unsigned i=0;i<32;++i)
        assert(vce.colors[0xe0+i]==(uint16_t)(payload[2*i]|((payload[2*i+1]&1u)<<8)));
    /* Read the same authentic palette bytes through every VCE mirror.
     * Each high-byte read advances the color address exactly once. */
    for(unsigned offset=0x404;offset<0x800;offset+=8) {
        uint8_t lo,hi;
        assert(theron_v1_scene_cold_bus_write(&cold,0x402,0xe0));
        assert(theron_v1_scene_cold_bus_write(&cold,0x403,0));
        assert(theron_v1_scene_cold_bus_read(&cold,offset,&lo) && lo==payload[0]);
        assert(vce.address==0xe0);
        assert(theron_v1_scene_cold_bus_read(&cold,offset+1,&hi) &&
            hi==(uint8_t)(0xfeu|(payload[1]&1u)));
        assert(vce.address==0xe1);
    }
}
static void unit(void)
{
    init(); uint8_t v;
    for(unsigned dot=0;dot<4;++dot) {
        assert(theron_v1_scene_cold_bus_write(&cold,0x400,(uint8_t)dot));
        for(unsigned offset=1;offset<0x400;offset+=4)
            assert(theron_v1_scene_cold_bus_read(&cold,offset,&v) &&
                v==(dot ? 0x40 : 0));
    }
    for(unsigned offset=0x400;offset<0x800;++offset) {
        if ((offset&7u)==4 || (offset&7u)==5) continue;
        assert(theron_v1_scene_cold_bus_read(&cold,offset,&v) && v==0xff);
    }
    assert(theron_v1_scene_cold_bus_write(&cold,0x400,0x84) && control==0x84);
    assert(theron_v1_scene_cold_bus_write(&cold,0x402,0xff));
    assert(theron_v1_scene_cold_bus_write(&cold,0x403,1));
    assert(theron_v1_scene_cold_bus_write(&cold,0x404,0xa5));
    assert(theron_v1_scene_cold_bus_write(&cold,0x405,1) && vce.address==0);
    assert(theron_v1_scene_cold_bus_write(&cold,0x402,0xff));
    assert(theron_v1_scene_cold_bus_write(&cold,0x403,1));
    assert(theron_v1_scene_cold_bus_read(&cold,0x404,&v) && v==0xa5);
    assert(theron_v1_scene_cold_bus_read(&cold,0x405,&v) && v==0xff && !vce.address);
    assert(theron_v1_scene_cold_bus_write(&cold,0,2));
    assert(theron_v1_scene_cold_bus_write(&cold,2,0x34));
    assert(theron_v1_scene_cold_bus_write(&cold,3,0x12));
    assert(vdc.vram[0]==0x34 && vdc.vram[1]==0x12);
    /* $0200/$0201 are VDC mirrors used by the source TIA. */
    assert(theron_v1_scene_cold_bus_write(&cold,0x200,0));
    assert(vdc.ports.selected==0);
    assert(theron_v1_scene_cold_bus_write(&cold,0x202,4));
    assert(theron_v1_scene_cold_bus_write(&cold,0x203,0));
    assert(theron_v1_scene_cold_bus_write(&cold,0x200,2));
    assert(theron_v1_scene_cold_bus_write(&cold,0x201,0xff));
    assert(theron_v1_scene_cold_bus_write(&cold,0x202,0x78));
    assert(theron_v1_scene_cold_bus_write(&cold,0x203,0x56));
    assert(vdc.vram[8]==0x78 && vdc.vram[9]==0x56);
    display.status=0x20; display.irq_asserted=true;
    assert(theron_v1_scene_cold_bus_read(&cold,0x200,&v) && v==0x20);
    assert(!display.status && !display.irq_asserted);
    assert(theron_v1_scene_cold_bus_write(&cold,0x2001,0x99));
    assert(theron_v1_scene_cold_bus_read(&cold,0x2001,&v) && v==0xff);
    assert(theron_v1_scene_cold_bus_write(&cold,0x1807,0x80) && cold.backup_enabled);
    assert(theron_v1_scene_cold_bus_write(&cold,0x1807,0) && cold.backup_enabled);
    assert(theron_v1_scene_cold_bus_write(&cold,0x2001,0x99));
    assert(theron_v1_scene_cold_bus_read(&cold,0x2001,&v) && v==0x99);
    fallback.fail=true;
    assert(!theron_v1_scene_cold_bus_read(&cold,0x1803,&v) && cold.backup_enabled);
    fallback.fail=false;
    assert(theron_v1_scene_cold_bus_read(&cold,0x1803,&v) && v==0x5a &&
        !cold.backup_enabled && fallback.last==IO(0x1803));
    assert(theron_v1_scene_cold_bus_read(&cold,0x2001,&v) && v==0xff);
    assert(theron_v1_scene_cold_bus_read(&cold,0x4000,&v) && fallback.last==0x80000);
    assert(theron_v1_scene_cold_bus_write(&cold,0x406,1) && fallback.last==0x80000); /* unused VCE port */
    assert(theron_v1_scene_physical_video_io_bind(&video,&cold,&display,&vce,&control,
        NULL,NULL,NULL));
    assert(!theron_v1_scene_cold_bus_read(&cold,0x1803,&v));
    assert(!theron_v1_scene_cold_bus_write(&cold,0x1806,0));
    assert(!theron_v1_scene_physical_video_io_read(&video,0x200000,&v));
}
static int region(const char *path,const char *md5,size_t size)
{
    if(!path) return 77;
    FILE *f=fopen(path,"rb"); if(!f) return 1;
    uint8_t *raw=malloc(size); assert(raw);
    assert(fread(raw,1,size,f)==size && fgetc(f)==EOF); fclose(f);
    Theron_Track02Stage2VcePalette receipt;
    assert(theron_v1_track02_read_stage2_vce_palette(raw,size,md5,&receipt)==
        THERON_TRACK02_SIGNAL_OK);
    free(raw); init(); palette(receipt.payload); return 0;
}
int main(void)
{
    unit();
    int jp=region(getenv("FIRESTAFF_THERON_TRACK02_JP_RAW"),THERON_TRACK02_MD5_JP_BIN,8102640u);
    int us=region(getenv("FIRESTAFF_THERON_TRACK02_RAW"),THERON_TRACK02_MD5_US_BIN,8104992u);
    if(jp==1 || us==1) return 1;
    puts("Scene physical video I/O passed"); return 0;
}
