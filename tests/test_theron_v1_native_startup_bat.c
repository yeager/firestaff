#include "theron_v1_native_startup_bat.h"
#include "theron_v1_startup_far_entry.h"
#include "theron_v1_startup_far_return.h"
#include "theron_v1_scene_media_internal.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

typedef struct {
    uint8_t main[THERON_COLD_BUS_MAIN_BYTES],cd[THERON_COLD_BUS_CD_BYTES],backup[2048];
    Theron_V1_VdcDevice vdc;
    TheronV1SceneColdMappedBus bus;
} Fixture;
static bool io_write(void *opaque,uint32_t address,uint8_t v)
{
    Fixture *f=opaque;
    if ((address>>13)!=0xff || (address&0x1fffu)>3u) return false;
    /* A false return from the VDC means no VRAM word committed. */
    (void)theron_v1_vdc_device_write(&f->vdc,(uint8_t)address,v,NULL);
    return true;
}
static uint8_t peek(void *p,uint16_t a)
{
    uint8_t v=0; Fixture *f=p;
    assert(theron_v1_scene_cold_bus_read(&f->bus,a,&v)); return v;
}
static void write_byte(void *p,uint16_t a,uint8_t v)
{
    Fixture *f=p; assert(theron_v1_scene_cold_bus_write(&f->bus,a,v));
}
static uint8_t read_byte(void *p,uint16_t a) { return peek(p,a); }
static void check(const char *path,const char *md5,bool jp)
{
    FILE *file=fopen(path,"rb"); assert(file && !fseek(file,0,SEEK_END));
    long len=ftell(file); assert(len>0 && !fseek(file,0,SEEK_SET));
    uint8_t *raw=malloc((size_t)len); assert(raw && fread(raw,1,(size_t)len,file)==(size_t)len);
    fclose(file);
    TheronV1StartupBatCallSource source={0}; TheronV1StartupFarSource far={0};
    TheronV1SceneBatInitSource table={0};
    assert(theron_v1_startup_bat_call_read(raw,(size_t)len,md5,&source));
    assert(theron_v1_startup_far_source_read(raw,(size_t)len,md5,&far));
    assert(theron_v1_scene_bat_init_read(raw,(size_t)len,md5,&table));
    Fixture *f=calloc(1,sizeof *f);
    Theron_V1_VdcDevice *reference=calloc(1,sizeof *reference);
    assert(f && reference);
    size_t base=jp?0x81800u:0x82000u;
    assert(scene_media_copy_user(raw,(size_t)len,md5,base,f->cd,8192));
    assert(scene_media_copy_user(raw,(size_t)len,md5,base+5u*8192u,f->cd+5u*8192u,8192));
    free(raw);
    uint8_t mpr[]={0xff,0xf8,0x68,0x85,0x86,0x87,0x6b,0};
    TheronV1SceneColdBusStorage storage={.main_ram=f->main,.main_size=sizeof f->main,
        .cd_ram=f->cd,.cd_size=sizeof f->cd,.backup_ram=f->backup,
        .backup_size=sizeof f->backup,.write_other=io_write,.other_context=f};
    assert(theron_v1_scene_cold_bus_bind(&f->bus,&storage,mpr,false));
    theron_v1_vdc_device_init(&f->vdc); theron_v1_vdc_device_init(reference);
    f->main[0]=0x68;
    f->main[0x1fe]=0x3f; f->main[0x1ff]=0x40; /* outer $403F */
    TheronV1HostCpuIrqBus irq={.context=f,.peek=peek,.read=read_byte,.write=write_byte};
    TheronV1SystemIrq1Cpu cpu={.core={.pc=0x41a7,.sp=0xfd,.p=0x04},.a=0xff};
    TheronV1StartupFarEntry entry={0};
    assert(theron_v1_startup_far_entry_step(&far,&entry,&cpu,f->bus.mpr,&irq)==THERON_START_FAR_STEP);
    unsigned limit=0;
    for(;;) {
        TheronV1StartupFarResult r=theron_v1_startup_far_entry_step(&far,&entry,&cpu,f->bus.mpr,&irq);
        assert(r!=THERON_START_FAR_INVALID && ++limit<100);
        if(r==THERON_START_FAR_CALLEE) break;
    }
    assert(cpu.core.pc==(jp?0xd868:0xd8a3) && f->bus.mpr[6]==0x6d);
    TheronV1ColdCpu c={cpu.core.pc,cpu.a,cpu.x,cpu.y,cpu.core.p,cpu.core.sp};
    unsigned waits=0,steps=0,cycles=0,seen_timing=0;
    const uint16_t bat_base=jp?0xd868u:0xd8a3u;
    uint16_t pc=c.pc; f->cd[5u*8192u+(pc&8191u)]^=1;
    assert(theron_v1_native_startup_bat_step(&source,&f->bus,&c,&cycles)==THERON_NATIVE_BAT_INVALID);
    assert(c.pc==pc); f->cd[5u*8192u+(pc&8191u)]^=1;
    for(;;) {
        uint16_t before=c.pc; uint8_t sp=c.sp;
        TheronV1NativeStartupBatResult r=theron_v1_native_startup_bat_step(&source,&f->bus,&c,&cycles);
        if(r==THERON_NATIVE_BAT_INVALID) fprintf(stderr,"invalid %04x sp=%02x step=%u\n",before,sp,steps);
        assert(r!=THERON_NATIVE_BAT_INVALID && cycles && ++steps<1000000u);
        /* PCE Fast opcode timing. Absolute VDC stores add one I/O
         * steal cycle, unlike the direct ST0/ST1/ST2 instructions. */
        switch ((uint16_t)(before-bat_base)) {
        case 0x66: case 0x68: case 0x6a: case 0x6c:
            assert(cycles==3); seen_timing|=1u; break;
        case 0x7a: case 0x7d: case 0x87: case 0x8c:
            assert(cycles==6); seen_timing|=2u; break;
        case 0x10: case 0x29:
            assert(cycles==7); seen_timing|=4u; break;
        case 0x02: case 0x07: case 0x2e: case 0x37:
            assert(cycles==8); seen_timing|=8u; break;
        case 0x14: case 0x16: case 0x18: case 0x1a: case 0x1c:
        case 0x1e: case 0x20: case 0x22: case 0x24: case 0x26:
        case 0x78: case 0x80:
            assert(cycles==4); seen_timing|=16u; break;
        default: break;
        }
        if(r==THERON_NATIVE_BAT_RESTORE) break;
        if(r==THERON_NATIVE_BAT_WAIT) {
            assert(c.pc==(jp?0x4526:0x452c)); ++waits;
            if(waits==1) {
                assert(theron_v1_scene_bat_init_main(reference,&table));
                assert(theron_v1_scene_bat_init_start_copy(reference));
            } else {
                assert(waits==2 && theron_v1_vdc_device_finish_dma(&f->vdc));
                assert(theron_v1_vdc_device_finish_dma(reference));
                assert(theron_v1_scene_bat_init_finish(reference,&table));
            }
            /* Test-only wait completion. Production supplies the timed IRQ wait. */
            ++c.sp; uint16_t lo=peek(f,(uint16_t)(0x2100u|c.sp));
            ++c.sp; uint16_t hi=peek(f,(uint16_t)(0x2100u|c.sp));
            c.pc=(uint16_t)((lo|(hi<<8))+1u);
        }
    }
    assert(seen_timing==31u);
    assert(waits==2 && c.pc==(jp?0x4622:0x4628));
    assert(!memcmp(f->vdc.vram,reference->vram,sizeof reference->vram));
    cpu.core.pc=c.pc; cpu.core.sp=c.sp; cpu.core.p=c.p;
    cpu.a=c.a; cpu.x=c.x; cpu.y=c.y;
    TheronV1StartupFarReturn ret;
    do { ret=theron_v1_startup_far_return_step(&far,0x6b,&cpu,f->bus.mpr,&irq);
         assert(ret!=THERON_START_FRET_INVALID); } while(ret==THERON_START_FRET_STEP);
    assert(cpu.core.pc==0x41ac && cpu.core.sp==0xfd && f->bus.mpr[6]==0x6b);
    free(reference); free(f);
}
int main(void)
{
    static const struct { const char *env,*md5; bool jp; } cases[]={
        {"FIRESTAFF_THERON_TRACK02_JP_RAW",THERON_TRACK02_MD5_JP_BIN,true},
        {"FIRESTAFF_THERON_TRACK02_JP_ISO",THERON_TRACK02_MD5_JP_ISO,true},
        {"FIRESTAFF_THERON_TRACK02_US_RAW",THERON_TRACK02_MD5_US_BIN,false},
        {"FIRESTAFF_THERON_TRACK02_US_ISO",THERON_TRACK02_MD5_US_ISO,false}
    };
    bool ran=false;
    for(unsigned i=0;i<4;i++) if(getenv(cases[i].env)) {
        check(getenv(cases[i].env),cases[i].md5,cases[i].jp); ran=true;
    }
    if(!ran) return 77;
    puts("PASS: authentic startup BAT, live far frame and VDC output");
    return 0;
}
