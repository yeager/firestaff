#include "theron_v1_scene_physical_video_io.h"
#include "theron_v1_track02.h"
#include "theron_v1_scene_media_internal.h"
#include "theron_v1_native_save_manager.h"
#include "../src/theron/theron_v1_native_boot_bridge.c"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

typedef struct {
    TheronV1ScenePhysicalVideoIo video;
    TheronV1VdcDisplayClock display;
    Theron_V1_VdcDevice vdc;
    TheronV1VcePalettePorts vce;
    uint8_t control;
} Fixture;
static bool fallback_read(void *ctx,uint32_t a,uint8_t *v)
{
    Fixture *f=ctx;
    if ((a>>13)!=0xff) return false;
    switch(a&8191u) {
    case 0x1402: *v=0; return true;
    case 0x1403: *v=f->display.irq_asserted ? 2 : 0; return true;
    default: return false;
    }
}
static bool fallback_write(void *ctx,uint32_t a,uint8_t v)
{ (void)ctx; (void)a; (void)v; return true; }
static bool scan(void *ctx,TheronV1HostScanEvent event,unsigned line,int frame)
{ (void)ctx; (void)event; (void)line; (void)frame; return true; }

static void run(const char *path,const char *md5,bool jp)
{
    FILE *f=fopen(path,"rb"); assert(f && !fseek(f,0,SEEK_END));
    long len=ftell(f); assert(len>0); rewind(f);
    uint8_t *raw=malloc((size_t)len); assert(raw && fread(raw,1,len,f)==(size_t)len);
    fclose(f);
    TheronV1NativeBootBridge b={0}; Fixture io={0};
    static uint8_t ram[8192],cd[THERON_COLD_BUS_CD_BYTES],backup[2048];
    memset(ram,0,sizeof ram); memset(cd,0,sizeof cd); memset(backup,0,sizeof backup);
    assert(theron_v1_startup_after_bat_read(raw,(size_t)len,md5,&b.startup_after_source));
    size_t base=jp?0x81800u:0x82000u;
    assert(scene_media_copy_user(raw,(size_t)len,md5,base,cd,8192));
    assert(scene_media_copy_user(raw,(size_t)len,md5,base+5u*8192u,cd+5u*8192u,8192));
    free(raw);
    TheronV1SceneColdHost *h=&b.stage.runtime.host;
    TheronV1ColdStage2Timed *t=&b.stage.stage2;
    TheronV1HostLineClock line={0}; TheronV1AdpcmSchedule audio={0};
    TheronV1HostAudioClockBridge clock={0};
    TheronV1SceneColdBusStorage storage={.main_ram=ram,.main_size=sizeof ram,
        .cd_ram=cd,.cd_size=sizeof cd,.backup_ram=backup,.backup_size=sizeof backup};
    uint8_t mpr[]={0xff,0xf8,0x68,0x69,0x6a,0x6b,0x6d,0};
    assert(theron_v1_scene_cold_bus_bind(&h->bus,&storage,mpr,false)); h->bound=true;
    theron_v1_vdc_device_init(&io.vdc); theron_v1_vce_palette_init(&io.vce);
    assert(theron_v1_vdc_display_frame_begin(&io.display,&io.vdc));
    assert(theron_v1_scene_physical_video_io_bind(&io.video,&h->bus,&io.display,
        &io.vce,&io.control,fallback_read,fallback_write,&io));
    h->bus.storage.read_other=theron_v1_scene_physical_video_io_read;
    h->bus.storage.write_other=theron_v1_scene_physical_video_io_write;
    h->bus.storage.other_context=&io.video;
    assert(theron_v1_host_line_clock_bind(&line,&io.display,&io.control,0,0,scan,NULL));
    assert(theron_v1_adpcm_schedule_init(&audio,44100));
    assert(theron_v1_host_audio_clock_bind(&clock,&line,&audio));
    t->host=h; t->audio=&clock; t->bound=true;
    b.phase=BOOT_LOADED; b.speed=THERON_CPU_CLOCK_HIGH; b.startup_ready=true;
    b.startup_phase=START_GAME_TARGET; b.startup_far_source.jp=jp;
    uint16_t target=jp?0xdc60u:0xde12u;
    h->cpu=(TheronV1ColdCpu){.pc=target+12u,.sp=0xfa,.p=4,.a=0x17,.x=0x23,.y=0x45};
    b.previous=h->cpu.p;
    ram[0x1fb]=jp?0x21:0x27; ram[0x1fc]=0x46;
    ram[0x1fd]=0x69; ram[0x1fe]=0x49; ram[0x1ff]=0x40;
    ram[0xf5]=0x20; /* source IRQ path that restores directly */
    bool raised=false,entered=false,returned=false,was_active=false;
    unsigned entries=0,returns=0;
    for(unsigned i=0;i<2000 && h->cpu.pc!=target+15u;i++) {
        if(line.between_frames) assert(theron_v1_host_audio_clock_next_frame(&clock));
        if(!raised && h->cpu.pc==0xe3c1u && !b.irq_active) {
            io.display.status|=0x20; io.display.irq_asserted=true; raised=true;
        }
        TheronV1BootBridgeResult r=theron_v1_native_boot_bridge_step(&b,32);
        if(r!=THERON_BOOT_BRIDGE_STEP && r!=THERON_BOOT_BRIDGE_FRAME)
            fprintf(stderr,"bridge result=%d pc=%04x sp=%02x irq=%d\\n",r,h->cpu.pc,h->cpu.sp,b.irq_active);
        assert(r==THERON_BOOT_BRIDGE_STEP || r==THERON_BOOT_BRIDGE_FRAME);
        if(b.irq_active && !was_active) { entered=true; ++entries; }
        if(!b.irq_active && was_active) {
            returned=true; ++returns;
            assert(h->cpu.pc==0xe3c1u && h->cpu.sp==0xf8u);
        }
        was_active=b.irq_active;
        int16_t stereo[THERON_V1_ADPCM_MIX_MAX*2];
        while(audio.pending) assert(theron_v1_adpcm_schedule_mix(&audio,stereo,THERON_V1_ADPCM_MIX_MAX));
    }
    assert(raised && entered && returned && entries==1 && returns==1 &&
        !b.irq_active && !io.display.irq_asserted);
    assert(h->cpu.pc==target+15u && h->cpu.sp==0xfa && ram[0x241]==1);
    assert(theron_v1_native_save_manager_owns(&h->bus,h->cpu.pc));
}
int main(void)
{
    const char *jp=getenv("FIRESTAFF_THERON_TRACK02_JP_RAW");
    const char *us=getenv("FIRESTAFF_THERON_TRACK02_US_RAW");
    if(!jp || !us) return 77;
    run(jp,THERON_TRACK02_MD5_JP_BIN,true);
    run(us,THERON_TRACK02_MD5_US_BIN,false);
    puts("PASS: live IRQ1 interrupts startup VBlank wait exactly once");
}
