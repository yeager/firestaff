#include "theron_v1_native_cold_stage2.h"
#include "theron_v1_native_bm_coordinator.h"
#include "theron_v1_scene_cold_bank87.h"
#include "theron_v1_track02.h"
#include "theron_v1_scene_physical_pad.h"
#include "theron_v1_vdc_device.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static bool scan(void *ctx,TheronV1HostScanEvent event,unsigned line,int flags)
{ (void)event; (void)line; (void)flags; ++*(unsigned *)ctx; return true; }
static bool scan_fail(void *ctx,TheronV1HostScanEvent event,unsigned line,int flags)
{ (void)ctx; (void)event; (void)line; (void)flags; return false; }
static bool read_io(void *ctx,uint32_t addr,uint8_t *v)
{ (void)ctx; if (addr==0x1ff800u) { *v=0xc0; return true; } if (addr==0x1ff802u) { *v=0xff; return true; } if (addr==0x1ff803u) { *v=0; return true; } return false; }
static bool write_io(void *ctx,uint32_t addr,uint8_t v)
{ (void)ctx; (void)v; return addr==0x1ff801u || addr==0x1ff800u || addr==0x1ff802u || addr==0x1ff807u; }
static bool speed(void *ctx,bool high) { (void)ctx; (void)high; return true; }
static bool speed_probe(void *ctx,bool high)
{
    unsigned *count=ctx;
    assert(*count<2 && high==(*count==1));
    ++*count; return true;
}
static void check(const char *path,const char *md5,bool bm_case,bool cd_case)
{
    FILE *f=fopen(path,"rb"); assert(f);
    assert(!fseek(f,0,SEEK_END)); long size=ftell(f); assert(size>0);
    rewind(f); uint8_t *track=malloc((size_t)size); assert(track);
    assert(fread(track,1,(size_t)size,f)==(size_t)size); fclose(f);
    TheronV1SceneColdBootstrap boot;
    assert(theron_v1_scene_cold_bootstrap_read(track,(size_t)size,md5,&boot)); free(track);
    uint8_t *ram=calloc(1,8192),*cd=calloc(1,262144),backup[2048]={0};
    Theron_V1_VdcDevice *vdc=calloc(1,sizeof *vdc); assert(ram && cd && vdc);
    TheronV1ScenePhysicalPad pad;
    theron_v1_scene_physical_pad_bind(&pad,0,read_io,write_io,NULL);
    TheronV1SceneColdBusStorage storage={ram,8192,cd,262144,backup,sizeof backup,NULL,0,
        theron_v1_scene_physical_pad_read,theron_v1_scene_physical_pad_write,&pad};
    uint8_t mpr[]={0xff,0xf8,0x80,0x81,0x82,0x83,0x84,0};
    TheronV1ColdCpu cpu={0x4002,0x51,0x23,0x45,0xc0,0x01};
    Theron_V1_BootProfile *profile=calloc(1,sizeof *profile);
    TheronV1NativeColdStage2 *native=calloc(1,sizeof *native); assert(profile && native);
    profile->assets_verified=1; memcpy(profile->graphics_md5,md5,33);
    profile->scene_cold_bootstrap=boot;
    memcpy(cd+24u*8192u,boot.bytes,sizeof boot.bytes);
    theron_v1_vdc_device_init(vdc);
    TheronV1VdcDisplayClock display={0}; assert(theron_v1_vdc_display_frame_begin(&display,vdc));
    uint8_t control=0; unsigned events=0;
    TheronV1VcePalettePorts vce={0}; theron_v1_vce_palette_init(&vce);
    TheronV1AdpcmSchedule audio={0}; assert(theron_v1_adpcm_schedule_init(&audio,44100));
    cd[24u*8192u+2u]^=1;
    assert(!theron_v1_native_cold_stage2_bind(native,profile,&storage,mpr,&cpu,&display,
        &vce,&control,&audio,0,0,scan,&events,THERON_CPU_CLOCK_HIGH,speed,NULL));
    cd[24u*8192u+2u]^=1;
    assert(theron_v1_native_cold_stage2_bind(native,profile,&storage,mpr,&cpu,&display,
        &vce,&control,&audio,0,0,scan,&events,THERON_CPU_CLOCK_HIGH,speed,NULL));
    assert(!memcmp(cd+24u*8192u,boot.bytes,sizeof boot.bytes));
    TheronV1ColdStage2Timed *timed=&native->stage2;
    TheronV1SceneColdHost *host=&native->runtime.host;
    TheronV1HostLineClock *line=&native->runtime.line;
    assert(timed->host==host && timed->audio==&native->runtime.audio && timed->audio->line==line);
    if (bm_case && cd_case) {
        host->cpu.pc=0x40fa; host->cpu.sp=0xfd;
        ram[0x1fe]=0x4f; ram[0x1ff]=0x40;
        memcpy(backup,"HUBM",4); backup[4]=0; backup[5]=0x88;
        backup[6]=0x10; backup[7]=0x80;
        ram[0xf3]=0x27; ram[0xf7]=3;
        TheronV1ColdStage2TimedResult r=THERON_STAGE2_TIMED_STEP;
        for (unsigned i=0;i<32 && host->cpu.pc!=0x42e0 && r==THERON_STAGE2_TIMED_STEP;i++)
            r=theron_v1_cold_stage2_timed_step(timed,THERON_CPU_CLOCK_HIGH,8);
        assert(r==THERON_STAGE2_TIMED_STEP && host->cpu.pc==0x42e0);
        uint64_t target=261u*1365u+1350u, consumed=0;
        assert(theron_v1_host_audio_clock_advance(&native->runtime.audio,
            target-line->master.elapsed_master,262,&consumed)==THERON_V1_CLOCK_BRIDGE_ADVANCED);
        assert(theron_v1_cold_stage2_timed_step(timed,THERON_CPU_CLOCK_HIGH,1)==THERON_STAGE2_TIMED_FRAME);
        assert(host->cpu.pc==0xe057 && timed->service_wait && host->waiting && timed->pending_master);
        assert(theron_v1_cold_stage2_timed_next_frame(timed));
        assert(theron_v1_cold_stage2_timed_drain(timed,8)==THERON_STAGE2_TIMED_READY);
        r=THERON_STAGE2_TIMED_SERVICE;
        assert(r==THERON_STAGE2_TIMED_SERVICE && host->cpu.pc==0xe057 &&
            timed->startup_call_active && host->waiting && timed->service_wait);
        unsigned speeds=0;
        assert(theron_v1_cold_stage2_timed_startup_service_begin(timed,speed_probe,&speeds)==
            THERON_STAGE2_TIMED_WAIT && speeds==2 && timed->startup_service_active);
        assert(theron_v1_cold_stage2_timed_step(timed,THERON_CPU_CLOCK_HIGH,8)==
            THERON_STAGE2_TIMED_BLOCKED);
        uint64_t used=0,elapsed=line->master.elapsed_master;
        assert(theron_v1_cold_stage2_timed_service_advance(timed,100,8,&used)==
            THERON_STAGE2_TIMED_READY && used==100 && line->master.elapsed_master==elapsed+100);
        display.status=0x20;
        assert(theron_v1_cold_stage2_timed_startup_service_poll(timed)==THERON_STAGE2_TIMED_WAIT);
        display.status=0;
        assert(theron_v1_cold_stage2_timed_startup_service_poll(timed)==THERON_STAGE2_TIMED_WAIT);
        display.status=0x20;
        assert(theron_v1_cold_stage2_timed_startup_service_poll(timed)==THERON_STAGE2_TIMED_READY);
        assert(host->cpu.pc==0x42e3 && host->cpu.a==1 && !host->waiting &&
            !timed->service_wait && !timed->startup_service_active);
        r=THERON_STAGE2_TIMED_STEP;
        for (unsigned i=0;i<16 && r==THERON_STAGE2_TIMED_STEP && host->cpu.pc!=0x413f;i++)
            r=theron_v1_cold_stage2_timed_step(timed,THERON_CPU_CLOCK_HIGH,8);
        assert(r==THERON_STAGE2_TIMED_STEP && host->cpu.pc==0x413f);
        for (unsigned i=0;i<32 && r==THERON_STAGE2_TIMED_STEP;i++)
            r=theron_v1_cold_stage2_timed_step(timed,THERON_CPU_CLOCK_HIGH,8);
        assert(r==THERON_STAGE2_TIMED_SERVICE && host->cpu.pc==0xe04b);
        speeds=0;
        assert(theron_v1_cold_stage2_timed_startup_service_begin(timed,speed_probe,&speeds)==
            THERON_STAGE2_TIMED_WAIT);
        display.status=0;
        assert(theron_v1_cold_stage2_timed_startup_service_poll(timed)==THERON_STAGE2_TIMED_WAIT);
        display.status=0x20;
        assert(theron_v1_cold_stage2_timed_startup_service_poll(timed)==THERON_STAGE2_TIMED_READY);
        r=THERON_STAGE2_TIMED_STEP;
        for (unsigned i=0;i<40 && r==THERON_STAGE2_TIMED_STEP;i++)
            r=theron_v1_cold_stage2_timed_step(timed,THERON_CPU_CLOCK_HIGH,8);
        assert(r==THERON_STAGE2_TIMED_SERVICE && host->cpu.pc==0xe051);
        /* Exercise the unformatted backup signature failure path. */
        backup[0]=0; speeds=0;
        assert(theron_v1_cold_stage2_timed_startup_service_begin(timed,speed_probe,&speeds)==
            THERON_STAGE2_TIMED_WAIT);
        display.status=0;
        assert(theron_v1_cold_stage2_timed_startup_service_poll(timed)==THERON_STAGE2_TIMED_WAIT);
        display.status=0x20;
        assert(theron_v1_cold_stage2_timed_startup_service_poll(timed)==THERON_STAGE2_TIMED_READY);
        assert(host->cpu.pc==0x41ab && host->cpu.a==0xff);
        assert(theron_v1_cold_stage2_timed_step(timed,THERON_CPU_CLOCK_HIGH,8)==THERON_STAGE2_TIMED_STEP);
        assert(host->cpu.pc==0x4142);
        assert(theron_v1_cold_stage2_timed_step(timed,THERON_CPU_CLOCK_HIGH,8)==THERON_STAGE2_TIMED_STEP);
        assert(host->cpu.pc==0x4050 && !timed->startup_call_active && host->cpu.sp==0xff);
        /* Controlled branch entry after the preceding live RTS. */
        host->cpu.pc=0x4125; host->cpu.sp=0xfd;
        ram[0x1fe]=0x4f; ram[0x1ff]=0x40;
        backup[0]='H'; timed->startup_call_active=true;
        r=THERON_STAGE2_TIMED_STEP;
        for (unsigned i=0;i<8 && r==THERON_STAGE2_TIMED_STEP;i++)
            r=theron_v1_cold_stage2_timed_step(timed,THERON_CPU_CLOCK_HIGH,8);
        assert(r==THERON_STAGE2_TIMED_SERVICE && host->cpu.pc==0xe04b);
        speeds=0;
        assert(theron_v1_cold_stage2_timed_startup_service_begin(timed,speed_probe,&speeds)==
            THERON_STAGE2_TIMED_WAIT);
        display.status=0;
        assert(theron_v1_cold_stage2_timed_startup_service_poll(timed)==THERON_STAGE2_TIMED_WAIT);
        display.status=0x20;
        assert(theron_v1_cold_stage2_timed_startup_service_poll(timed)==THERON_STAGE2_TIMED_READY);
        r=THERON_STAGE2_TIMED_STEP;
        for (unsigned i=0;i<8 && host->cpu.pc!=0x4128 && r==THERON_STAGE2_TIMED_STEP;i++)
            r=theron_v1_cold_stage2_timed_step(timed,THERON_CPU_CLOCK_HIGH,8);
        assert(r==THERON_STAGE2_TIMED_STEP && host->cpu.pc==0x4128);
        assert(theron_v1_cold_stage2_timed_step(timed,THERON_CPU_CLOCK_HIGH,8)==THERON_STAGE2_TIMED_STEP);
        assert(host->cpu.pc==0x413f);
        host->cpu.pc=0x4128; host->cpu.p|=0x80;
        assert(theron_v1_cold_stage2_timed_step(timed,THERON_CPU_CLOCK_HIGH,8)==THERON_STAGE2_TIMED_STEP);
        assert(host->cpu.pc==0x412a);
        assert(theron_v1_scene_cold_bus_write(&host->bus,0x475b,3));
        assert(theron_v1_scene_cold_bus_write(&host->bus,0x476c,0x12));
        assert(theron_v1_scene_cold_bus_write(&host->bus,0x476d,0x34));
        r=THERON_STAGE2_TIMED_STEP;
        for (unsigned i=0;i<20 && host->cpu.pc!=0x45c7 && r==THERON_STAGE2_TIMED_STEP;i++)
            r=theron_v1_cold_stage2_timed_step(timed,THERON_CPU_CLOCK_HIGH,8);
        assert(r==THERON_STAGE2_TIMED_STEP && host->cpu.pc==0x45c7);
        uint8_t v=0;
        assert(theron_v1_scene_cold_bus_read(&host->bus,0x4762,&v) && v==0x12);
        assert(theron_v1_scene_cold_bus_read(&host->bus,0x4763,&v) && v==0x34);
        assert(theron_v1_scene_cold_bus_read(&host->bus,0x475b,&v) && v==4);
        assert(host->cpu.sp==0xfb);
        uint8_t expected[4];
        for (unsigned j=0;j<4;j++)
            assert(theron_v1_scene_cold_bus_read(&host->bus,(uint16_t)(0x463cu+j),&expected[j]));
        r=THERON_STAGE2_TIMED_STEP;
        for (unsigned j=0;j<40 && host->cpu.pc!=0x45cb && r==THERON_STAGE2_TIMED_STEP;j++)
            r=theron_v1_cold_stage2_timed_step(timed,THERON_CPU_CLOCK_HIGH,8);
        assert(r==THERON_STAGE2_TIMED_STEP && host->cpu.pc==0x45cb && host->cpu.sp==0xfb);
        static const uint16_t destinations[]={0x4768,0x4769,0x4748,0x4749};
        for (unsigned j=0;j<4;j++)
            assert(theron_v1_scene_cold_bus_read(&host->bus,destinations[j],&v) && v==expected[j]);
        uint8_t region=0;
        assert(theron_v1_scene_cold_bus_read(&host->bus,0x45c5,&region));
        uint16_t boundary=0x47d1;
        r=THERON_STAGE2_TIMED_STEP;
        for (unsigned j=0;j<64 && host->cpu.pc!=boundary && r==THERON_STAGE2_TIMED_STEP;j++)
            r=theron_v1_cold_stage2_timed_step(timed,THERON_CPU_CLOCK_HIGH,8);
        assert(r==THERON_STAGE2_TIMED_STEP && host->cpu.pc==boundary && host->cpu.sp==0xf7);
        assert(theron_v1_scene_cold_bus_read(&host->bus,0x4746,&v) && v==0x0f);
        assert(theron_v1_scene_cold_bus_read(&host->bus,0x4747,&v) && v==0x0c);
        assert(theron_v1_scene_cold_bus_read(&host->bus,0x4751,&v) && v==2);
        uint8_t first=0,second=0;
        uint8_t ptrlo=0,ptrhi=0;
        assert(theron_v1_scene_cold_bus_read(&host->bus,0x2000,&ptrlo));
        assert(theron_v1_scene_cold_bus_read(&host->bus,0x2001,&ptrhi));
        uint16_t pointer=(uint16_t)((uint16_t)ptrhi<<8|ptrlo);
        assert(theron_v1_scene_cold_bus_read(&host->bus,pointer,&first));
        assert(theron_v1_scene_cold_bus_read(&host->bus,(uint16_t)(pointer+1u),&second));
        assert(ram[0xf8]==(region==0xbc ? first : second));
        if (region!=0xbc) assert(ram[0xf9]==first);
        /* Exercise both comparison outcomes using the live argument bytes. */
        assert(theron_v1_scene_cold_bus_write(&host->bus,0x20f8,region==0xbc ? 4 : 0x4f));
        assert(theron_v1_scene_cold_bus_write(&host->bus,0x20f9,0x81));
        r=THERON_STAGE2_TIMED_STEP;
        for (unsigned j=0;j<20 && host->cpu.pc!=(region==0xbc ? 0x484d : 0x4865) && r==THERON_STAGE2_TIMED_STEP;j++)
            r=theron_v1_cold_stage2_timed_step(timed,THERON_CPU_CLOCK_HIGH,8);
        assert(r==THERON_STAGE2_TIMED_STEP && host->cpu.pc==(region==0xbc ? 0x484d : 0x4865));
        uint8_t ptr_a=0,ptr_b=0;
        assert(theron_v1_scene_cold_bus_read(&host->bus,0x4748,&ptr_a));
        assert(theron_v1_scene_cold_bus_read(&host->bus,0x4749,&ptr_b));
        r=THERON_STAGE2_TIMED_STEP;
        for (unsigned j=0;j<40 && host->cpu.pc!=(region==0xbc ? 0x4b2f : 0x4b94) && r==THERON_STAGE2_TIMED_STEP;j++)
            r=theron_v1_cold_stage2_timed_step(timed,THERON_CPU_CLOCK_HIGH,8);
        assert(r==THERON_STAGE2_TIMED_STEP && host->cpu.pc==(region==0xbc ? 0x4b2f : 0x4b94));
        assert(theron_v1_scene_cold_bus_read(&host->bus,0x4752,&v) && v==(uint8_t)(ptr_a-1u));
        assert(theron_v1_scene_cold_bus_read(&host->bus,0x4753,&v) && v==ptr_b);
        assert(theron_v1_scene_cold_bus_read(&host->bus,0x4754,&v) && v==1);
        assert(theron_v1_scene_cold_bus_read(&host->bus,0x4755,&v) && v==(region==0xbc ? 1 : 2));
        /* The delay preserves all registers and its caller's stack. */
        assert(theron_v1_scene_cold_bus_write(&host->bus,0x4757,1));
        TheronV1ColdCpu before_delay=host->cpu;
        r=THERON_STAGE2_TIMED_STEP;
        for (unsigned j=0;j<64 && host->cpu.pc!=(region==0xbc ? 0x4b32 : 0x4b97) && r==THERON_STAGE2_TIMED_STEP;j++)
            r=theron_v1_cold_stage2_timed_step(timed,THERON_CPU_CLOCK_HIGH,8);
        assert(r==THERON_STAGE2_TIMED_STEP && host->cpu.pc==(region==0xbc ? 0x4b32 : 0x4b97));
        assert(host->cpu.sp==before_delay.sp && host->cpu.a==before_delay.a &&
            host->cpu.x==before_delay.x && host->cpu.y==before_delay.y);
        /* Idle pad repeats the actual wait. A live pressed key exits it. */
        r=THERON_STAGE2_TIMED_STEP;
        for (unsigned j=0;j<800 && host->cpu.pc!=(region==0xbc ? 0x4b2f : 0x4b94) &&
            r==THERON_STAGE2_TIMED_STEP;j++)
            r=theron_v1_cold_stage2_timed_step(timed,THERON_CPU_CLOCK_HIGH,8);
        assert(r==THERON_STAGE2_TIMED_STEP && host->cpu.pc==(region==0xbc ? 0x4b2f : 0x4b94));
        assert(theron_v1_scene_cold_bus_read(&host->bus,0x2228,&v) && v==0);
        pad.held=1;
        r=THERON_STAGE2_TIMED_STEP;
        for (unsigned j=0;j<800 && host->cpu.pc!=(region==0xbc ? 0x4923 : 0x494b) &&
            r==THERON_STAGE2_TIMED_STEP;j++)
            r=theron_v1_cold_stage2_timed_step(timed,THERON_CPU_CLOCK_HIGH,8);
        assert(r==THERON_STAGE2_TIMED_STEP && host->cpu.pc==(region==0xbc ? 0x4923 : 0x494b));
        assert(theron_v1_scene_cold_bus_read(&host->bus,0x2228,&v) && v==1);
        assert(theron_v1_scene_cold_bus_read(&host->bus,0x222c,&v) && v==1);
        /* The second wait repeats while held, and returns on release. */
        r=THERON_STAGE2_TIMED_STEP;
        for (unsigned j=0;j<800 && host->cpu.pc!=(region==0xbc ? 0x4b3b : 0x4ba0) &&
            r==THERON_STAGE2_TIMED_STEP;j++)
            r=theron_v1_cold_stage2_timed_step(timed,THERON_CPU_CLOCK_HIGH,8);
        assert(r==THERON_STAGE2_TIMED_STEP && host->cpu.pc==(region==0xbc ? 0x4b3b : 0x4ba0));
        pad.held=0;
        r=THERON_STAGE2_TIMED_STEP;
        for (unsigned j=0;j<800 && host->cpu.pc!=(region==0xbc ? 0x4926 : 0x494e) &&
            r==THERON_STAGE2_TIMED_STEP;j++)
            r=theron_v1_cold_stage2_timed_step(timed,THERON_CPU_CLOCK_HIGH,8);
        assert(r==THERON_STAGE2_TIMED_STEP && host->cpu.pc==(region==0xbc ? 0x4926 : 0x494e));
        uint8_t saved_lo=0,saved_hi=0;
        assert(theron_v1_scene_cold_bus_read(&host->bus,0x474c,&saved_lo));
        assert(theron_v1_scene_cold_bus_read(&host->bus,0x474d,&saved_hi));
        r=THERON_STAGE2_TIMED_STEP;
        for (unsigned j=0;j<12 && host->cpu.pc!=(region==0xbc ? 0x4850 : 0x4868) &&
            r==THERON_STAGE2_TIMED_STEP;j++)
            r=theron_v1_cold_stage2_timed_step(timed,THERON_CPU_CLOCK_HIGH,8);
        assert(r==THERON_STAGE2_TIMED_STEP && host->cpu.pc==(region==0xbc ? 0x4850 : 0x4868));
        assert(theron_v1_scene_cold_bus_read(&host->bus,0x474c,&v) && v==saved_lo);
        assert(theron_v1_scene_cold_bus_read(&host->bus,0x474d,&v) && v==saved_hi);
        uint8_t ptr_lo=0,ptr_hi=0;
        assert(theron_v1_scene_cold_bus_read(&host->bus,0x2000,&ptr_lo));
        assert(theron_v1_scene_cold_bus_read(&host->bus,0x2001,&ptr_hi));
        r=THERON_STAGE2_TIMED_STEP;
        for (unsigned j=0;j<20 && host->cpu.pc!=0x47d4 && r==THERON_STAGE2_TIMED_STEP;j++)
            r=theron_v1_cold_stage2_timed_step(timed,THERON_CPU_CLOCK_HIGH,8);
        assert(r==THERON_STAGE2_TIMED_STEP && host->cpu.pc==0x47d4 && !(host->cpu.p&1u));
        uint16_t post_pointer=(uint16_t)(((uint16_t)ptr_hi<<8)|ptr_lo);
        post_pointer=(uint16_t)(post_pointer+(region==0xbc ? 1u : 2u));
        assert(theron_v1_scene_cold_bus_read(&host->bus,0x2000,&v) && v==(uint8_t)post_pointer);
        assert(theron_v1_scene_cold_bus_read(&host->bus,0x2001,&v) && v==(uint8_t)(post_pointer>>8));
        assert(theron_v1_scene_cold_bus_read(&host->bus,0x2228,&v) && v==0);
        assert(theron_v1_scene_cold_bus_write(&host->bus,0x20f8,1));
        host->cpu.pc=0x47d1; host->cpu.sp=0xf7; r=THERON_STAGE2_TIMED_STEP;
        for (unsigned j=0;j<24 && host->cpu.pc!=0x47dc && r==THERON_STAGE2_TIMED_STEP;j++)
            r=theron_v1_cold_stage2_timed_step(timed,THERON_CPU_CLOCK_HIGH,8);
        assert(r==THERON_STAGE2_TIMED_STEP && host->cpu.pc==0x47dc && host->cpu.sp==0xf7);
        assert(theron_v1_scene_cold_bus_write(&host->bus,0x20f8,region==0xbc ? 1 : 0x8f));
        assert(theron_v1_scene_cold_bus_write(&host->bus,0x20f9,0x81));
        r=THERON_STAGE2_TIMED_STEP;
        for (unsigned j=0;j<20 && host->cpu.pc!=(region==0xbc ? 0x483e : 0x4850) && r==THERON_STAGE2_TIMED_STEP;j++)
            r=theron_v1_cold_stage2_timed_step(timed,THERON_CPU_CLOCK_HIGH,8);
        assert(r==THERON_STAGE2_TIMED_STEP && host->cpu.pc==(region==0xbc ? 0x483e : 0x4850));
        uint8_t before_lo=0,before_hi=0;
        assert(theron_v1_scene_cold_bus_read(&host->bus,0x2000,&before_lo));
        assert(theron_v1_scene_cold_bus_read(&host->bus,0x2001,&before_hi));
        assert(theron_v1_scene_cold_bus_write(&host->bus,region==0xbc ? 0x4872 : 0x4896,0xff));
        host->cpu.pc=0x47dc; host->cpu.sp=0xf7;
        assert(theron_v1_scene_cold_bus_write(&host->bus,0x20f8,region==0xbc ? 2 : 0x4e));
        r=THERON_STAGE2_TIMED_STEP;
        for (unsigned j=0;j<40 && host->cpu.pc!=0x47e4 && r==THERON_STAGE2_TIMED_STEP;j++)
            r=theron_v1_cold_stage2_timed_step(timed,THERON_CPU_CLOCK_HIGH,8);
        assert(r==THERON_STAGE2_TIMED_STEP && host->cpu.pc==0x47e4);
        uint8_t after_lo=0,after_hi=0,stz=1;
        assert(theron_v1_scene_cold_bus_read(&host->bus,0x2000,&after_lo));
        assert(theron_v1_scene_cold_bus_read(&host->bus,0x2001,&after_hi));
        assert(theron_v1_scene_cold_bus_read(&host->bus,region==0xbc ? 0x4872 : 0x4896,&stz) && stz==0);
        uint16_t before=(uint16_t)((uint16_t)before_hi<<8|before_lo);
        uint16_t after=(uint16_t)((uint16_t)after_hi<<8|after_lo);
        assert(after==(uint16_t)(before+(region==0xbc ? 1u : 2u)));
        /* Carry into the source pointer high byte. */
        assert(theron_v1_scene_cold_bus_write(&host->bus,0x2000,0xff));
        assert(theron_v1_scene_cold_bus_write(&host->bus,0x2001,0x12));
        host->cpu.pc=0x47e1; host->cpu.sp=0xf7; r=THERON_STAGE2_TIMED_STEP;
        for (unsigned j=0;j<40 && host->cpu.pc!=0x47e4 && r==THERON_STAGE2_TIMED_STEP;j++)
            r=theron_v1_cold_stage2_timed_step(timed,THERON_CPU_CLOCK_HIGH,8);
        assert(r==THERON_STAGE2_TIMED_STEP && host->cpu.pc==0x47e4);
        assert(theron_v1_scene_cold_bus_read(&host->bus,0x2000,&after_lo));
        assert(theron_v1_scene_cold_bus_read(&host->bus,0x2001,&after_hi));
        assert(after_hi==0x13 && after_lo==(region==0xbc ? 0 : 1));
        assert(theron_v1_cold_stage2_timed_step(timed,THERON_CPU_CLOCK_HIGH,8)==THERON_STAGE2_TIMED_STEP);
        assert(host->cpu.pc==0x47cf && !(host->cpu.p&1u));
        /* The carry path checks the live marker, then advances the pointer. */
        assert(theron_v1_scene_cold_bus_write(&host->bus,0x20f8,region==0xbc ? 3 : 0x50));
        assert(theron_v1_scene_cold_bus_write(&host->bus,0x20f9,0x81));
        assert(theron_v1_scene_cold_bus_write(&host->bus,0x2000,0xff));
        assert(theron_v1_scene_cold_bus_write(&host->bus,0x2001,0x12));
        host->cpu.pc=0x47e4; host->cpu.p|=1u; host->cpu.sp=0xf7;
        r=THERON_STAGE2_TIMED_STEP;
        for (unsigned j=0;j<20 && host->cpu.pc!=0x47e9 && r==THERON_STAGE2_TIMED_STEP;j++)
            r=theron_v1_cold_stage2_timed_step(timed,THERON_CPU_CLOCK_HIGH,8);
        assert(r==THERON_STAGE2_TIMED_STEP && host->cpu.pc==0x47e9 && host->cpu.sp==0xf7);
        assert(!(host->cpu.p&1u));
        assert(theron_v1_scene_cold_bus_read(&host->bus,0x2000,&v) && v==(region==0xbc ? 0 : 1));
        assert(theron_v1_scene_cold_bus_read(&host->bus,0x2001,&v) && v==0x13);
        assert(theron_v1_scene_cold_bus_read(&host->bus,region==0xbc ? 0x4872 : 0x4896,&v) && v==0xff);
        /* A mismatching marker returns carry set without advancing. */
        assert(theron_v1_scene_cold_bus_write(&host->bus,0x20f8,0));
        host->cpu.pc=0x47e4; host->cpu.p|=1u; host->cpu.sp=0xf7;
        r=THERON_STAGE2_TIMED_STEP;
        for (unsigned j=0;j<12 && host->cpu.pc!=0x47e9 && r==THERON_STAGE2_TIMED_STEP;j++)
            r=theron_v1_cold_stage2_timed_step(timed,THERON_CPU_CLOCK_HIGH,8);
        assert(r==THERON_STAGE2_TIMED_STEP && host->cpu.pc==0x47e9 && (host->cpu.p&1u));
        /* A failed marker invokes the next graphics operation only when
         * the live counter is nonzero. */
        assert(theron_v1_scene_cold_bus_write(&host->bus,0x4757,0x36));
        r=THERON_STAGE2_TIMED_STEP;
        for (unsigned j=0;j<12 && host->cpu.pc!=0x4783 && r==THERON_STAGE2_TIMED_STEP;j++)
            r=theron_v1_cold_stage2_timed_step(timed,THERON_CPU_CLOCK_HIGH,8);
        assert(r==THERON_STAGE2_TIMED_STEP && host->cpu.pc==0x4783 && host->cpu.sp==0xf4);
        assert(theron_v1_scene_cold_bus_read(&host->bus,0x4757,&v) && v==0x0a);
        assert(theron_v1_scene_cold_bus_read(&host->bus,0x21f7,&v) && v==0x36);
        assert(theron_v1_scene_cold_bus_read(&host->bus,0x21f6,&v) && v==0x47);
        assert(theron_v1_scene_cold_bus_read(&host->bus,0x21f5,&v) && v==0xfb);
        r=THERON_STAGE2_TIMED_STEP;
        for (unsigned j=0;j<1000 && host->cpu.pc!=(region==0xbc ? 0x4973 : 0x499b) &&
            r==THERON_STAGE2_TIMED_STEP;j++)
            r=theron_v1_cold_stage2_timed_step(timed,THERON_CPU_CLOCK_HIGH,8);
        assert(r==THERON_STAGE2_TIMED_STEP && host->cpu.pc==(region==0xbc ? 0x4973 : 0x499b));
        assert(theron_v1_scene_cold_bus_read(&host->bus,0x4757,&v) && v==0x36);
        assert(host->cpu.sp==0xef);
        assert(theron_v1_scene_cold_bus_write(&host->bus,0x476c,0x20));
        assert(theron_v1_scene_cold_bus_write(&host->bus,0x476d,0x70));
        r=THERON_STAGE2_TIMED_STEP;
        for (unsigned j=0;j<20 && host->cpu.pc!=(region==0xbc ? 0x4990 : 0x49b8) &&
            r==THERON_STAGE2_TIMED_STEP;j++)
            r=theron_v1_cold_stage2_timed_step(timed,THERON_CPU_CLOCK_HIGH,8);
        assert(r==THERON_STAGE2_TIMED_STEP && host->cpu.pc==(region==0xbc ? 0x4990 : 0x49b8));
        assert(host->cpu.sp==0xed);
        assert(theron_v1_scene_cold_bus_write(&host->bus,0x476a,0x00));
        assert(theron_v1_scene_cold_bus_write(&host->bus,0x476b,0x23));
        assert(theron_v1_scene_cold_bus_write(&host->bus,0x474e,0x5a));
        for (unsigned j=0;j<4;j++)
            assert(theron_v1_scene_cold_bus_write(&host->bus,(uint16_t)(0x2300u+j),0xa5));
        assert(theron_v1_scene_cold_bus_write(&host->bus,0x20ff,0x5a));
        r=THERON_STAGE2_TIMED_STEP;
        for (unsigned j=0;j<50 && host->cpu.pc!=(region==0xbc ? 0x49db : 0x4a37) &&
            r==THERON_STAGE2_TIMED_STEP;j++)
            r=theron_v1_cold_stage2_timed_step(timed,THERON_CPU_CLOCK_HIGH,8);
        assert(r==THERON_STAGE2_TIMED_STEP && host->cpu.pc==(region==0xbc ? 0x49db : 0x4a37));
        for (unsigned j=0;j<4;j++)
            assert(theron_v1_scene_cold_bus_read(&host->bus,(uint16_t)(0x2300u+j),&v) && v==(region==0xbc ? 0xa5 : 0));
        assert(theron_v1_scene_cold_bus_read(&host->bus,0x20fa,&v) && v==(region==0xbc ? 0 : 4));
        assert(theron_v1_scene_cold_bus_read(&host->bus,0x20fb,&v) && v==0x23);
        if (region==0xbc) assert(theron_v1_scene_cold_bus_write(&host->bus,0x20f8,0x23));
        uint8_t call_sp=host->cpu.sp;
        assert(theron_v1_cold_stage2_timed_step(timed,THERON_CPU_CLOCK_HIGH,8)==THERON_STAGE2_TIMED_STEP);
        assert(host->cpu.pc==(region==0xbc ? 0x4bae : 0xe060));
        assert(host->cpu.sp==(uint8_t)(call_sp-2u));
        assert(theron_v1_scene_cold_bus_read(&host->bus,(uint16_t)(0x2100u|call_sp),&v) &&
            v==(region==0xbc ? 0x49 : 0x4a));
        assert(theron_v1_scene_cold_bus_read(&host->bus,(uint16_t)(0x2100u|(uint8_t)(call_sp-1u)),&v) &&
            v==(region==0xbc ? 0xdd : 0x39));
        if (region!=0xbc) {
            assert(theron_v1_cold_stage2_timed_step(timed,THERON_CPU_CLOCK_HIGH,8)==THERON_STAGE2_TIMED_STEP);
            assert(host->cpu.pc==0xf124);
            uint8_t bios_sp=host->cpu.sp;
            assert(theron_v1_cold_stage2_timed_step(timed,THERON_CPU_CLOCK_HIGH,8)==THERON_STAGE2_TIMED_STEP);
            assert(host->cpu.pc==0xf1e3 && host->cpu.sp==(uint8_t)(bios_sp-2u));
            assert(theron_v1_scene_cold_bus_read(&host->bus,(uint16_t)(0x2100u|bios_sp),&v) && v==0xf1);
            assert(theron_v1_scene_cold_bus_read(&host->bus,(uint16_t)(0x2100u|(uint8_t)(bios_sp-1u)),&v) && v==0x26);
        } else {
            uint8_t expected[8],saved_x=host->cpu.x,saved_y=host->cpu.y;
            uint16_t src=(uint16_t)(0x4da9u+3u*8u);
            for (unsigned j=0;j<8;j++)
                assert(theron_v1_scene_cold_bus_read(&host->bus,(uint16_t)(src+j),&expected[j]));
            r=THERON_STAGE2_TIMED_STEP;
            for (unsigned j=0;j<200 && host->cpu.pc!=0x4bde && r==THERON_STAGE2_TIMED_STEP;j++)
                r=theron_v1_cold_stage2_timed_step(timed,THERON_CPU_CLOCK_HIGH,8);
            assert(r==THERON_STAGE2_TIMED_STEP && host->cpu.pc==0x4bde);
            assert(host->cpu.x==saved_x && host->cpu.y==saved_y && host->cpu.a==expected[0]);
            for (unsigned j=0;j<8;j++)
                assert(theron_v1_scene_cold_bus_read(&host->bus,(uint16_t)(0x2300u+2u*j),&v) && v==expected[j]);
            assert(theron_v1_scene_cold_bus_write(&host->bus,0x476a,0xf8));
            assert(theron_v1_scene_cold_bus_write(&host->bus,0x476b,0x12));
            assert(theron_v1_scene_cold_bus_write(&host->bus,0x476c,0x34));
            assert(theron_v1_scene_cold_bus_write(&host->bus,0x476d,0x56));
            r=THERON_STAGE2_TIMED_STEP;
            for (unsigned j=0;j<40 && host->cpu.pc!=0x49e2 && r==THERON_STAGE2_TIMED_STEP;j++)
                r=theron_v1_cold_stage2_timed_step(timed,THERON_CPU_CLOCK_HIGH,8);
            assert(r==THERON_STAGE2_TIMED_STEP && host->cpu.pc==0x49e2 && host->cpu.x==3);
            assert(theron_v1_scene_cold_bus_read(&host->bus,0x2006,&v) && v==0x34);
            assert(theron_v1_scene_cold_bus_read(&host->bus,0x2007,&v) && v==0x56);
            assert(theron_v1_scene_cold_bus_read(&host->bus,0x2004,&v) && v==0x18);
            assert(theron_v1_scene_cold_bus_read(&host->bus,0x2005,&v) && v==0x13);

        }
        assert(theron_v1_scene_cold_bus_write(&host->bus,0x476d,0x80));
        host->cpu.pc=region==0xbc ? 0x4973 : 0x499b;
        r=THERON_STAGE2_TIMED_STEP;
        for (unsigned j=0;j<10 && host->cpu.pc!=(region==0xbc ? 0x499f : 0x49d5) &&
            r==THERON_STAGE2_TIMED_STEP;j++)
            r=theron_v1_cold_stage2_timed_step(timed,THERON_CPU_CLOCK_HIGH,8);
        assert(r==THERON_STAGE2_TIMED_STEP && host->cpu.pc==(region==0xbc ? 0x499f : 0x49d5));
        assert((host->cpu.p&1u)!=0);

        assert(theron_v1_scene_cold_bus_write(&host->bus,region==0xbc ? 0x4872 : 0x4896,0));
        host->cpu.pc=0x47e9; host->cpu.p|=1u; host->cpu.sp=0xf7;
        r=THERON_STAGE2_TIMED_STEP;
        for (unsigned j=0;j<4 && host->cpu.pc!=0x4800 && r==THERON_STAGE2_TIMED_STEP;j++)
            r=theron_v1_cold_stage2_timed_step(timed,THERON_CPU_CLOCK_HIGH,8);
        assert(r==THERON_STAGE2_TIMED_STEP && host->cpu.pc==0x4800 && host->cpu.sp==0xf7);
        host->cpu.sp=0xf7;
        assert(theron_v1_scene_cold_bus_write(&host->bus,0x20f8,0));
        assert(theron_v1_scene_cold_bus_write(&host->bus,0x20f9,0));
        host->cpu.pc=0x47d1; r=THERON_STAGE2_TIMED_STEP;
        for (unsigned j=0;j<24 && host->cpu.pc!=0x45ce && r==THERON_STAGE2_TIMED_STEP;j++)
            r=theron_v1_cold_stage2_timed_step(timed,THERON_CPU_CLOCK_HIGH,8);
        assert(r==THERON_STAGE2_TIMED_STEP && host->cpu.pc==0x45ce && host->cpu.sp==0xfb);
        host->cpu.sp=0xfb;
        ram[0x1fc]=0xcd; ram[0x1fd]=0x45;
        /* Controlled entry into the format fallback using blank physical BRAM. */
        host->cpu.pc=0x42ee;
        r=THERON_STAGE2_TIMED_STEP;
        for (unsigned i=0;i<8 && host->cpu.pc!=0x42fa && r==THERON_STAGE2_TIMED_STEP;i++)
            r=theron_v1_cold_stage2_timed_step(timed,THERON_CPU_CLOCK_HIGH,8);
        assert(r==THERON_STAGE2_TIMED_STEP && host->cpu.pc==0x42fa);
        assert(ram[0xf8]==0x0c && ram[0xf9]==0x43 && host->cpu.sp==0xf9);
        memset(backup,0,sizeof backup);
        /* The controlled bootstrap does not load the later game sector. */
        static const char confirmation[]="!BM FORMAT!";
        for (unsigned i=0;i<sizeof confirmation-1u;i++)
            assert(theron_v1_scene_cold_bus_write(&host->bus,(uint16_t)(0x430cu+i),
                (uint8_t)confirmation[i]));
        r=theron_v1_cold_stage2_timed_step(timed,THERON_CPU_CLOCK_HIGH,8);
        assert(r==THERON_STAGE2_TIMED_SERVICE && host->cpu.pc==0xe048 &&
            host->waiting && timed->service_wait && host->external_resume==0x42fd);
        TheronV1NativeBmCoordinator format={0};
        assert(theron_v1_native_startup_bm_begin(&format,timed,THERON_CPU_CLOCK_HIGH));
        TheronV1CpuIrqSample no_irq={0};
        TheronV1NativeBmResult fr=THERON_NATIVE_BM_STEP;
        for (unsigned i=0;i<50000 && fr==THERON_NATIVE_BM_STEP;i++) {
            fr=theron_v1_native_bm_step(&format,no_irq,speed,NULL,8);
            if (fr==THERON_NATIVE_BM_FRAME) {
                assert(theron_v1_cold_stage2_timed_next_frame(timed));
                fr=THERON_NATIVE_BM_STEP;
            }
        }
        assert(fr==THERON_NATIVE_BM_WAIT && timed->startup_service_active);
        assert(!memcmp(backup,"HUBM",4) && backup[4]==0 && backup[5]==0x88 &&
            backup[6]==0x10 && backup[7]==0x80 && !backup[16] && !backup[17]);
        assert(!host->bus.backup_enabled && host->cpu.pc==0xfcb8);
        uint8_t previous=host->cpu.p;
        TheronV1ColdStage2TimedResult wr=THERON_STAGE2_TIMED_STEP;
        for (unsigned i=0;i<50000 && wr!=THERON_STAGE2_TIMED_READY;i++) {
            wr=theron_v1_cold_stage2_timed_startup_wait_step(timed,THERON_CPU_CLOCK_HIGH,8,&previous);
            if (wr==THERON_STAGE2_TIMED_FRAME) assert(theron_v1_cold_stage2_timed_next_frame(timed));
            else assert(wr==THERON_STAGE2_TIMED_STEP || wr==THERON_STAGE2_TIMED_READY);
        }
        assert(wr==THERON_STAGE2_TIMED_READY && host->cpu.pc==0x42fd &&
            !host->waiting && !timed->service_wait);
        static const uint8_t delay[]={0x48,0xda,0x5a,0xa9,0x03,0x82,0xc2,
            0x88,0xd0,0xfd,0xca,0xd0,0xf9,0x3a,0xd0,0xf5,0x7a,0xfa,0x68,0x60};
        static const uint8_t format_code[]={0xa9,0x0c,0x85,0xf8,0xa9,0x43,
            0x85,0xf9,0x20,0x48,0xe0,0x60};
        for (unsigned i=0;i<sizeof delay;i++)
            assert(theron_v1_scene_cold_bus_write(&host->bus,(uint16_t)(0x476fu+i),delay[i]));
        for (unsigned i=0;i<sizeof format_code;i++)
            assert(theron_v1_scene_cold_bus_write(&host->bus,(uint16_t)(0x4300u+i),format_code[i]));
        assert(theron_v1_cold_stage2_timed_step(timed,THERON_CPU_CLOCK_HIGH,8)==THERON_STAGE2_TIMED_STEP);
        assert(host->cpu.pc==0x476f);
        TheronV1ColdCpu saved=host->cpu;
        uint64_t start=line->master.elapsed_master;
        r=THERON_STAGE2_TIMED_STEP;
        int16_t pcm[THERON_V1_ADPCM_MIX_MAX*2u]={0};
        for (unsigned i=0;i<700000 && host->cpu.pc!=0x4300;i++) {
            if (!(i&255u))
                while (native->runtime.audio.audio->pending)
                    assert(theron_v1_adpcm_schedule_mix(native->runtime.audio.audio,pcm,
                        THERON_V1_ADPCM_MIX_MAX));
            if (timed->pending_master) r=theron_v1_cold_stage2_timed_drain(timed,8);
            else r=theron_v1_cold_stage2_timed_step(timed,THERON_CPU_CLOCK_HIGH,8);
            if (r==THERON_STAGE2_TIMED_FRAME) assert(theron_v1_cold_stage2_timed_next_frame(timed));
            else assert(r==THERON_STAGE2_TIMED_STEP || r==THERON_STAGE2_TIMED_READY);
        }
        assert(host->cpu.pc==0x4300 && host->cpu.a==saved.a && host->cpu.x==saved.x &&
            host->cpu.y==saved.y && host->cpu.sp==(uint8_t)(saved.sp+2u));
        unsigned delay_cycles=9u+2u+3u*2u+3u*256u*(2u+1534u+2u)+3u*1022u+3u*2u+10u+12u+7u;
        assert(line->master.elapsed_master-start==(uint64_t)delay_cycles*3u);
        r=THERON_STAGE2_TIMED_STEP;
        for (unsigned i=0;i<16 && r==THERON_STAGE2_TIMED_STEP;i++)
            r=theron_v1_cold_stage2_timed_step(timed,THERON_CPU_CLOCK_HIGH,8);
        assert(r==THERON_STAGE2_TIMED_SERVICE && host->cpu.pc==0xe048 &&
            host->external_resume==0x430b);
        format=(TheronV1NativeBmCoordinator){0};
        assert(theron_v1_native_startup_bm_begin(&format,timed,THERON_CPU_CLOCK_HIGH));
        fr=THERON_NATIVE_BM_STEP;
        for (unsigned i=0;i<50000 && fr==THERON_NATIVE_BM_STEP;i++) {
            fr=theron_v1_native_bm_step(&format,no_irq,speed,NULL,8);
            if (fr==THERON_NATIVE_BM_FRAME) {
                assert(theron_v1_cold_stage2_timed_next_frame(timed));
                fr=THERON_NATIVE_BM_STEP;
            }
        }
        assert(fr==THERON_NATIVE_BM_WAIT);
        previous=host->cpu.p; wr=THERON_STAGE2_TIMED_STEP;
        for (unsigned i=0;i<50000 && wr!=THERON_STAGE2_TIMED_READY;i++) {
            wr=theron_v1_cold_stage2_timed_startup_wait_step(timed,THERON_CPU_CLOCK_HIGH,8,&previous);
            if (wr==THERON_STAGE2_TIMED_FRAME) assert(theron_v1_cold_stage2_timed_next_frame(timed));
            else assert(wr==THERON_STAGE2_TIMED_STEP || wr==THERON_STAGE2_TIMED_READY);
        }
        assert(wr==THERON_STAGE2_TIMED_READY && host->cpu.pc==0x430b);
        assert(theron_v1_cold_stage2_timed_step(timed,THERON_CPU_CLOCK_HIGH,8)==THERON_STAGE2_TIMED_STEP);
        assert(host->cpu.pc==0x42f0);
        assert(theron_v1_cold_stage2_timed_step(timed,THERON_CPU_CLOCK_HIGH,8)==THERON_STAGE2_TIMED_STEP);
        assert(theron_v1_cold_stage2_timed_step(timed,THERON_CPU_CLOCK_HIGH,8)==THERON_STAGE2_TIMED_STEP);
        assert(host->cpu.pc==0x45ce);
        free(native); free(profile); free(vdc); free(cd); free(ram); return;
    }
    if (cd_case) {
        /* Controlled source-initialized $F104 entry. Game arguments are
         * authenticated by the Track 02 bootstrap reader above. */
        host->cpu.pc=0xf104; host->cpu.sp=0xf7;
        ram[0xfc]=boot.bytes[0xdc]; ram[0xfe]=boot.bytes[0xdd]; ram[0xfd]=boot.bytes[0xde];
        ram[0x273]=0; ram[0x274]=0x9a; ram[0x275]=0x0e; ram[0x276]=0;
        ram[0x24c]=8; ram[0xff]=1; ram[0xf8]=2;
        ram[0x1f8]=0x15; ram[0x1f9]=0xec;
        ram[0x1fa]=0xf7; ram[0x1fb]=0xeb; ram[0x1fc]=0xa6; ram[0x1fd]=0x40;
        assert(theron_v1_cold_stage2_timed_cd_prefix_step(timed,THERON_CPU_CLOCK_HIGH,8)==
            THERON_STAGE2_TIMED_BLOCKED);
        timed->service_wait=true; timed->cd_exec_active=true; timed->cd_exec_read_wait=true;
        TheronV1ColdCpu initial=host->cpu;
        assert(theron_v1_cold_stage2_timed_cd_prefix_step(timed,99,8)==
            THERON_STAGE2_TIMED_INVALID && !memcmp(&initial,&host->cpu,sizeof initial));
        uint64_t elapsed=line->master.elapsed_master;
        TheronV1ColdStage2TimedResult r=THERON_STAGE2_TIMED_STEP;
        for (unsigned i=0;i<100000 && r==THERON_STAGE2_TIMED_STEP && timed->cd_prefix_phase!=5;i++) {
            r=theron_v1_cold_stage2_timed_cd_prefix_step(timed,THERON_CPU_CLOCK_HIGH,8);
            if (r==THERON_STAGE2_TIMED_FRAME) {
                assert(theron_v1_cold_stage2_timed_next_frame(timed));
                int16_t stereo[THERON_V1_ADPCM_MIX_MAX*2];
                while (audio.pending) assert(theron_v1_adpcm_schedule_mix(&audio,stereo,THERON_V1_ADPCM_MIX_MAX));
                assert(theron_v1_cold_stage2_timed_drain(timed,8)==THERON_STAGE2_TIMED_READY);
                r=THERON_STAGE2_TIMED_STEP;
            }
        }
        assert(r==THERON_STAGE2_TIMED_STEP && timed->cd_prefix_phase==5 && host->cpu.pc==0xea27);
        assert(timed->service_wait && !timed->faulted);
        /* Exercise the timed handoff after a controlled returned status.
         * The standalone input test covers the full data-in transfer. */
        host->cpu.pc=0xec51; host->cpu.sp=0xf9; host->cpu.a=0; ram[0x29b]=1;
        r=THERON_STAGE2_TIMED_STEP;
        for (unsigned i=0;i<16 && r==THERON_STAGE2_TIMED_STEP && timed->cd_prefix_phase!=9;i++)
            r=theron_v1_cold_stage2_timed_cd_prefix_step(timed,THERON_CPU_CLOCK_HIGH,8);
        assert(r==THERON_STAGE2_TIMED_STEP && host->cpu.pc==0xe9cd &&
            timed->cd_prefix_phase==9);
        assert(line->master.elapsed_master>elapsed && ram[0x280]==2 && ram[0xf9]==16);
        assert(!theron_v1_cold_stage2_timed_cd_exec_read_resume(timed,&initial));
        free(native); free(profile); free(vdc); free(cd); free(ram); return;
    }
    if (bm_case) {
        /* Start at the authenticated caller, using a controlled formatted
         * empty hardware directory. The instruction path sets arguments. */
        host->cpu.pc=0x40e3; host->cpu.sp=0xfd;
        ram[0x1fe]=0x4f; ram[0x1ff]=0x40;
        memcpy(backup,"HUBM",4); backup[4]=0; backup[5]=0x88;
        backup[6]=0x10; backup[7]=0x80;
        ram[0xf3]=0x27; ram[0xf7]=3;
        TheronV1ColdStage2TimedResult r=THERON_STAGE2_TIMED_STEP;
        for (unsigned i=0;i<32 && r==THERON_STAGE2_TIMED_STEP;i++)
            r=theron_v1_cold_stage2_timed_step(timed,THERON_CPU_CLOCK_HIGH,8);
        assert(r==THERON_STAGE2_TIMED_SERVICE && host->cpu.pc==0xe04e);
        TheronV1ColdCpu entry=host->cpu;
        unsigned speeds=0;
        backup[16]=1;
        assert(theron_v1_cold_stage2_timed_bm_read_begin(timed,speed_probe,&speeds)==
            THERON_STAGE2_TIMED_UNSUPPORTED && !speeds && !timed->bm_active);
        assert(!memcmp(&entry,&host->cpu,sizeof entry));
        backup[16]=0;
        assert(theron_v1_cold_stage2_timed_bm_read_begin(timed,speed_probe,&speeds)==
            THERON_STAGE2_TIMED_WAIT && speeds==2 && timed->bm_active);
        assert(!theron_v1_cold_stage2_timed_resume(timed,&entry));
        assert(theron_v1_cold_stage2_timed_step(timed,THERON_CPU_CLOCK_HIGH,8)==
            THERON_STAGE2_TIMED_BLOCKED);
        uint64_t used=0,elapsed=line->master.elapsed_master;
        assert(theron_v1_cold_stage2_timed_bm_read_advance(timed,100,8,&used)==
            THERON_STAGE2_TIMED_READY && used==100 && line->master.elapsed_master==elapsed+100);
        display.status=0x20;
        assert(theron_v1_cold_stage2_timed_bm_read_poll(timed)==THERON_STAGE2_TIMED_WAIT);
        display.status=0;
        assert(theron_v1_cold_stage2_timed_bm_read_poll(timed)==THERON_STAGE2_TIMED_WAIT);
        display.status=0;
        assert(theron_v1_cold_stage2_timed_bm_read_poll(timed)==THERON_STAGE2_TIMED_WAIT);
        display.status=0x20;
        assert(theron_v1_cold_stage2_timed_bm_read_poll(timed)==THERON_STAGE2_TIMED_READY);
        assert(host->cpu.pc==0x4166 && host->cpu.a==1 && !timed->bm_active && !timed->service_wait);
        assert(theron_v1_cold_stage2_timed_bm_read_poll(timed)==THERON_STAGE2_TIMED_INVALID);
        r=THERON_STAGE2_TIMED_STEP;
        for (unsigned i=0;i<10 && r==THERON_STAGE2_TIMED_STEP;i++)
            r=theron_v1_cold_stage2_timed_step(timed,THERON_CPU_CLOCK_HIGH,8);
        assert(r==THERON_STAGE2_TIMED_SERVICE && host->cpu.pc==0xe054);
        /* A caller may also supply a real external delete return. Check
         * its frame validation, then restore this controlled fixture to test
         * the owned empty-directory path below. */
        TheronV1ColdCpu delete_entry=host->cpu;
        TheronV1ColdCpu delete_return=delete_entry;
        delete_return.pc=0x4175; delete_return.sp=(uint8_t)(delete_entry.sp+2u);
        delete_return.a=1;
        TheronV1ColdCpu wrong_delete=delete_return; wrong_delete.sp++;
        assert(!theron_v1_cold_stage2_timed_resume(timed,&wrong_delete));
        assert(theron_v1_cold_stage2_timed_resume(timed,&delete_return));
        assert(host->cpu.pc==0x4175 && !timed->service_wait);
        host->cpu=delete_entry; timed->service_wait=true;
        speeds=0;
        assert(theron_v1_cold_stage2_timed_bm_read_begin(timed,speed_probe,&speeds)==
            THERON_STAGE2_TIMED_UNSUPPORTED);
        backup[16]=1;
        assert(theron_v1_cold_stage2_timed_bm_delete_begin(timed,speed_probe,&speeds)==
            THERON_STAGE2_TIMED_UNSUPPORTED && !speeds && host->cpu.pc==0xe054);
        backup[16]=0;
        uint8_t saved_backup[2048]; memcpy(saved_backup,backup,sizeof saved_backup);
        assert(theron_v1_cold_stage2_timed_bm_delete_begin(timed,speed_probe,&speeds)==
            THERON_STAGE2_TIMED_WAIT && speeds==2);
        assert(theron_v1_cold_stage2_timed_bm_read_poll(timed)==THERON_STAGE2_TIMED_INVALID);
        assert(theron_v1_cold_stage2_timed_bm_read_advance(timed,1,1,&used)==
            THERON_STAGE2_TIMED_INVALID && used==0);
        assert(theron_v1_cold_stage2_timed_bm_delete_advance(timed,100,8,&used)==
            THERON_STAGE2_TIMED_READY && used==100);
        display.status=0x20;
        assert(theron_v1_cold_stage2_timed_bm_delete_poll(timed)==THERON_STAGE2_TIMED_WAIT);
        display.status=0;
        assert(theron_v1_cold_stage2_timed_bm_delete_poll(timed)==THERON_STAGE2_TIMED_WAIT);
        display.status=0x20;
        assert(theron_v1_cold_stage2_timed_bm_delete_poll(timed)==THERON_STAGE2_TIMED_READY);
        assert(host->cpu.pc==0x4175 && host->cpu.a==1 && !timed->service_wait);
        assert(!memcmp(saved_backup,backup,sizeof saved_backup));
        assert(theron_v1_cold_stage2_timed_step(timed,THERON_CPU_CLOCK_HIGH,8)==THERON_STAGE2_TIMED_STEP);
        assert(host->cpu.pc==0x4176);
        assert(theron_v1_cold_stage2_timed_step(timed,THERON_CPU_CLOCK_HIGH,8)==THERON_STAGE2_TIMED_STEP);
        assert(host->cpu.pc==0x40e6 && (host->cpu.p&1));
        /* The caller's BCS enters the geometry setup after deletion. */
        ram[0x242]=0xa5;
        for (unsigned i=0;i<32 && host->cpu.pc!=0x40ee;i++)
            assert(theron_v1_cold_stage2_timed_step(timed,THERON_CPU_CLOCK_HIGH,8)==
                THERON_STAGE2_TIMED_STEP);
        assert(host->cpu.pc==0x40ee && host->cpu.a==0x95 && host->cpu.y==0x10);
        assert(ram[0x242]==0x95 && ram[0xf7]==9 && vdc->ports.selected==9 &&
            (vdc->ports.registers[9]&0xffu)==0x95);
        memset(vdc->vram,0xa5,sizeof vdc->vram);
        unsigned steps=0;
        while (host->cpu.pc!=0x40f1 && steps++<40000) {
            TheronV1ColdStage2TimedResult step=theron_v1_cold_stage2_timed_step(
                timed,THERON_CPU_CLOCK_HIGH,8);
            if (step==THERON_STAGE2_TIMED_FRAME) {
                assert(theron_v1_cold_stage2_timed_next_frame(timed));
                int16_t stereo[THERON_V1_ADPCM_MIX_MAX*2];
                while (audio.pending)
                    assert(theron_v1_adpcm_schedule_mix(&audio,stereo,THERON_V1_ADPCM_MIX_MAX));
                assert(theron_v1_cold_stage2_timed_drain(timed,8)==THERON_STAGE2_TIMED_READY);
            } else assert(step==THERON_STAGE2_TIMED_STEP);
        }
        assert(steps<40000 && host->cpu.pc==0x40f1 && !(host->cpu.p&4));
        assert(ram[0xf3]==0xa7 && vdc->ports.selected==5 &&
            (vdc->ports.registers[5]&0xffu)==0xa7);
        for (unsigned i=0;i<THERON_V1_VDC_VRAM_WORDS;i++) {
            assert(vdc->vram[2*i]==0 && vdc->vram[2*i+1]==(i<2048 ? 1 : 0));
        }
        vce.colors[0xcc]=0x123; vce.colors[0xcf]=0x123;
        vce.colors[0xdc]=0x123; vce.colors[0xdf]=0x123;
        for (unsigned i=0;i<40 && host->cpu.pc!=0x40f4;i++)
            assert(theron_v1_cold_stage2_timed_step(timed,THERON_CPU_CLOCK_HIGH,8)==
                THERON_STAGE2_TIMED_STEP);
        assert(host->cpu.pc==0x40f4 && host->cpu.a==1);
        assert(vce.colors[0xcc]==0 && vce.colors[0xcf]==0x1ff &&
            vce.colors[0xdc]==7 && vce.colors[0xdf]==0x1ff && vce.address==0xe0);
        steps=0;
        while (host->cpu.pc!=0x40f7 && steps++<20000) {
            TheronV1ColdStage2TimedResult step=theron_v1_cold_stage2_timed_step(
                timed,THERON_CPU_CLOCK_HIGH,8);
            if (step==THERON_STAGE2_TIMED_FRAME) {
                assert(theron_v1_cold_stage2_timed_next_frame(timed));
                int16_t stereo[THERON_V1_ADPCM_MIX_MAX*2];
                while (audio.pending)
                    assert(theron_v1_adpcm_schedule_mix(&audio,stereo,THERON_V1_ADPCM_MIX_MAX));
                assert(theron_v1_cold_stage2_timed_drain(timed,8)==THERON_STAGE2_TIMED_READY);
            } else assert(step==THERON_STAGE2_TIMED_STEP);
        }
        assert(steps<20000 && host->cpu.pc==0x40f7);
        assert(theron_v1_cold_stage2_timed_step(timed,THERON_CPU_CLOCK_HIGH,8)==
            THERON_STAGE2_TIMED_STEP);
        TheronV1ColdStage2TimedResult color=THERON_STAGE2_TIMED_STEP;
        for (unsigned i=0;i<8 && color==THERON_STAGE2_TIMED_STEP;i++)
            color=theron_v1_cold_stage2_timed_step(timed,THERON_CPU_CLOCK_HIGH,8);
        assert(color==THERON_STAGE2_TIMED_SERVICE && host->cpu.pc==0xe07b);
        /* Advance the real firmware wait against the live mapped timer.
         * Change the timer after the first read to release the polling loop. */
        TheronV1ColdStage2TimedResult wait=THERON_STAGE2_TIMED_STEP;
        for (unsigned i=0;i<64 && wait==THERON_STAGE2_TIMED_STEP;i++) {
            if (host->cpu.pc==0xe3c1) ram[0x241]++;
            wait=theron_v1_cold_stage2_timed_colors_wait_step(timed,THERON_CPU_CLOCK_HIGH,8);
            if (wait==THERON_STAGE2_TIMED_FRAME) {
                assert(theron_v1_cold_stage2_timed_next_frame(timed));
                int16_t stereo[THERON_V1_ADPCM_MIX_MAX*2];
                while (audio.pending) assert(theron_v1_adpcm_schedule_mix(&audio,stereo,THERON_V1_ADPCM_MIX_MAX));
                assert(theron_v1_cold_stage2_timed_drain(timed,8)==THERON_STAGE2_TIMED_READY);
                wait=THERON_STAGE2_TIMED_STEP;
            }
        }
        assert(wait==THERON_STAGE2_TIMED_READY && !timed->service_wait);
        for (unsigned i=0;i<16 && host->cpu.pc!=0x40fa;i++) {
            TheronV1ColdStage2TimedResult step=theron_v1_cold_stage2_timed_step(timed,THERON_CPU_CLOCK_HIGH,8);
            if (step==THERON_STAGE2_TIMED_FRAME) {
                assert(theron_v1_cold_stage2_timed_next_frame(timed));
                int16_t stereo[THERON_V1_ADPCM_MIX_MAX*2];
                while (audio.pending) assert(theron_v1_adpcm_schedule_mix(&audio,stereo,THERON_V1_ADPCM_MIX_MAX));
                assert(theron_v1_cold_stage2_timed_drain(timed,8)==THERON_STAGE2_TIMED_READY);
            } else assert(step==THERON_STAGE2_TIMED_STEP);
        }
        assert(host->cpu.pc==0x40fa);
        assert(theron_v1_cold_stage2_timed_step(timed,THERON_CPU_CLOCK_HIGH,8)==THERON_STAGE2_TIMED_STEP);
        assert(host->cpu.pc==0x40fd);
        free(native); free(profile); free(vdc); free(cd); free(ram); return;
    }
    TheronV1ColdCpu before=host->cpu;
    assert(theron_v1_cold_stage2_timed_step(timed,99,4)==THERON_STAGE2_TIMED_INVALID);
    assert(!memcmp(&before,&host->cpu,sizeof before));
    assert(theron_v1_cold_stage2_timed_step(timed,THERON_CPU_CLOCK_HIGH,0)==THERON_STAGE2_TIMED_STEP);
    assert(host->cpu.pc==0x4009 && line->master.elapsed_master==321 && line->master.phase==321);
    before=host->cpu;
    assert(theron_v1_cold_stage2_timed_step(timed,THERON_CPU_CLOCK_LOW,0)==THERON_STAGE2_TIMED_BLOCKED);
    assert(!memcmp(&before,&host->cpu,sizeof before) && line->master.elapsed_master==321);
    assert(theron_v1_cold_stage2_timed_step(timed,THERON_CPU_CLOCK_LOW,8)==THERON_STAGE2_TIMED_STEP);
    assert(host->cpu.pc==0x4010 && line->master.elapsed_master==321+9420 && events>0);
    assert(theron_v1_cold_stage2_timed_step(timed,THERON_CPU_CLOCK_HIGH,8)==THERON_STAGE2_TIMED_STEP);
    assert(host->cpu.pc==0x4011 && line->master.elapsed_master==321+9420+6);
    assert(theron_v1_cold_stage2_timed_drain(timed,0)==THERON_STAGE2_TIMED_READY);
    /* Controlled service boundary with the source-owned nested frames. */
    host->cpu.pc=0xe04e; host->cpu.sp=0xf0;
    const uint8_t frames[]={0x65,0x41,0xe5,0x40,0x4f,0x40};
    memcpy(ram+0x1f1,frames,sizeof frames);
    assert(theron_v1_cold_stage2_timed_step(timed,THERON_CPU_CLOCK_HIGH,8)==THERON_STAGE2_TIMED_SERVICE);
    assert(theron_v1_cold_stage2_timed_step(timed,THERON_CPU_CLOCK_HIGH,8)==THERON_STAGE2_TIMED_BLOCKED);
    uint64_t service_used=0;
    assert(theron_v1_cold_stage2_timed_service_advance(timed,100,1,&service_used)==THERON_STAGE2_TIMED_READY);
    assert(service_used==100);
    TheronV1ColdCpu returned=host->cpu; returned.pc=0x4166; returned.sp=0xf2;
    returned.sp=0xf3; assert(!theron_v1_cold_stage2_timed_resume(timed,&returned));
    returned.sp=0xf2; assert(theron_v1_cold_stage2_timed_resume(timed,&returned));
    /* The external CD_READ has returned through its actual source frame.
     * Execute the live caller through CD_EXEC, including a rejected return. */
    host->cpu.pc=0xe009; host->cpu.sp=0xfd;
    ram[0x1fe]=0xcf; ram[0x1ff]=0x40;
    ram[0x100]=0x6b; ram[0x101]=0x40;
    /* Use a non-wrapping stack for the nested caller frame. */
    host->cpu.sp=0xf9;
    ram[0x1fa]=0xcf; ram[0x1fb]=0x40; ram[0x1fc]=0x6b; ram[0x1fd]=0x40;
    assert(theron_v1_cold_stage2_timed_step(timed,THERON_CPU_CLOCK_HIGH,8)==THERON_STAGE2_TIMED_SERVICE);
    returned=host->cpu; returned.pc=0x40d0; returned.sp=0xfc; returned.a=0;
    assert(!theron_v1_cold_stage2_timed_cd_resume(timed,&returned));
    returned.sp=0xfb;
    assert(theron_v1_cold_stage2_timed_cd_resume(timed,&returned));
    TheronV1ColdStage2TimedResult cd_result=THERON_STAGE2_TIMED_STEP;
    for (unsigned i=0;i<32 && cd_result==THERON_STAGE2_TIMED_STEP;i++)
        cd_result=theron_v1_cold_stage2_timed_step(timed,THERON_CPU_CLOCK_HIGH,8);
    assert(cd_result==THERON_STAGE2_TIMED_SERVICE && host->cpu.pc==0xe00f);
    returned=host->cpu; returned.pc=0x40a7; returned.sp=(uint8_t)(host->cpu.sp+2u);
    assert(theron_v1_cold_stage2_timed_cd_resume(timed,&returned));
    assert(theron_v1_cold_stage2_timed_step(timed,THERON_CPU_CLOCK_HIGH,8)==THERON_STAGE2_TIMED_STEP);
    assert(host->cpu.pc==0x4080);
    /* A second explicit CD_EXEC call exercises the native nested CD_READ
     * boundary. The test supplies the service result and RTS state. */
    host->cpu.pc=0xe00f; host->cpu.sp=0xfb;
    ram[0x1fc]=0xa6; ram[0x1fd]=0x40;
    ram[0xfa]=0; ram[0xfb]=0x40;
    assert(theron_v1_cold_stage2_timed_step(timed,THERON_CPU_CLOCK_HIGH,8)==THERON_STAGE2_TIMED_SERVICE);
    before=host->cpu;
    assert(theron_v1_cold_stage2_timed_cd_exec_step(timed,99,8)==THERON_STAGE2_TIMED_INVALID);
    assert(!memcmp(&before,&host->cpu,sizeof before));
    cd_result=THERON_STAGE2_TIMED_STEP;
    for (unsigned i=0;i<16 && cd_result==THERON_STAGE2_TIMED_STEP;i++)
        cd_result=theron_v1_cold_stage2_timed_cd_exec_step(timed,THERON_CPU_CLOCK_HIGH,8);
    assert(cd_result==THERON_STAGE2_TIMED_SERVICE && host->cpu.pc==0xec05 &&
        timed->cd_exec_read_wait && host->cpu.sp==0xf9);
    assert(!theron_v1_cold_stage2_timed_cd_resume(timed,&returned));
    returned=host->cpu; returned.pc=0xebf8; returned.sp=0xfb; returned.a=0;
    TheronV1ColdCpu wrong=returned;
    wrong.sp=0xfc;
    assert(!theron_v1_cold_stage2_timed_cd_exec_read_resume(timed,&wrong));
    assert(theron_v1_cold_stage2_timed_cd_exec_read_resume(timed,&returned));
    cd_result=THERON_STAGE2_TIMED_STEP;
    for (unsigned i=0;i<16 && cd_result==THERON_STAGE2_TIMED_STEP;i++)
        cd_result=theron_v1_cold_stage2_timed_cd_exec_step(timed,THERON_CPU_CLOCK_HIGH,8);
    assert(cd_result==THERON_STAGE2_TIMED_HANDOFF && host->cpu.pc==0x4000 &&
        host->cpu.sp==0xff && !timed->service_wait && !timed->cd_exec_active);
    /* Controlled entry at the source-authenticated $4055 TII. */
    host->cpu.pc=0x4055; host->cpu.a=0x80; host->bus.mpr[3]=0x80;
    before=host->cpu;
    assert(theron_v1_cold_stage2_timed_step(timed,THERON_CPU_CLOCK_HIGH,0)==THERON_STAGE2_TIMED_BLOCKED);
    assert(!memcmp(&before,&host->cpu,sizeof before));
    uint64_t elapsed=line->master.elapsed_master;
    assert(theron_v1_cold_stage2_timed_step(timed,THERON_CPU_CLOCK_HIGH,8)==THERON_STAGE2_TIMED_STEP);
    assert(host->cpu.pc==0x405c && line->master.elapsed_master==elapsed+1379u*3u);
    /* Drive the shared clock to just before a physical frame wrap. */
    uint64_t target=261u*1365u+1300u, used=0;
    assert(theron_v1_host_audio_clock_advance(&native->runtime.audio,
        target-line->master.elapsed_master,262,&used)==THERON_V1_CLOCK_BRIDGE_ADVANCED);
    host->cpu.pc=0x4002;
    assert(theron_v1_cold_stage2_timed_step(timed,THERON_CPU_CLOCK_HIGH,1)==THERON_STAGE2_TIMED_FRAME);
    assert(host->cpu.pc==0x4009 && timed->pending_master==256);
    assert(theron_v1_cold_stage2_timed_next_frame(timed));
    assert(theron_v1_cold_stage2_timed_step(timed,THERON_CPU_CLOCK_HIGH,8)==THERON_STAGE2_TIMED_BLOCKED);
    assert(theron_v1_cold_stage2_timed_drain(timed,0)==THERON_STAGE2_TIMED_READY);
    assert(line->master.elapsed_master==target+321 && !timed->pending_master);
    line->callback=scan_fail;
    assert(theron_v1_cold_stage2_timed_step(timed,THERON_CPU_CLOCK_HIGH,8)==THERON_STAGE2_TIMED_FAILED);
    assert(timed->faulted && timed->pending_master && host->cpu.pc==0x4010);
    assert(theron_v1_cold_stage2_timed_step(timed,THERON_CPU_CLOCK_HIGH,8)==THERON_STAGE2_TIMED_FAILED);
    free(native); free(profile);
    free(vdc); free(cd); free(ram);
}
int main(void)
{
    const char *paths[]={getenv("FIRESTAFF_THERON_TRACK02_JP_RAW"),getenv("FIRESTAFF_THERON_TRACK02_JP_ISO"),
        getenv("FIRESTAFF_THERON_TRACK02_RAW"),getenv("FIRESTAFF_THERON_TRACK02_US_ISO")};
    const char *ids[]={THERON_TRACK02_MD5_JP_BIN,THERON_TRACK02_MD5_JP_ISO,
        THERON_TRACK02_MD5_US_BIN,THERON_TRACK02_MD5_US_ISO};
    unsigned n=0; for (unsigned i=0;i<4;i++) if (paths[i]) { check(paths[i],ids[i],false,false); check(paths[i],ids[i],true,false); check(paths[i],ids[i],false,true); check(paths[i],ids[i],true,true); ++n; }
    if (!n) return 77;
    puts("PASS: source-authenticated stage 2 timed prefix"); return 0;
}
