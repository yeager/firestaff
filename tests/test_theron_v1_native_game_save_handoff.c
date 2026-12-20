#include "theron_v1_scene_physical_video_io.h"
#include "theron_v1_track02.h"
#include "theron_v1_scene_media_internal.h"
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

static bool no_irq(void *ctx,uint8_t p,TheronV1CpuIrqSample *sample)
{ (void)ctx; *sample=(TheronV1CpuIrqSample){p,0,0}; return true; }

static void run(const char *path,const char *md5,bool jp,bool corrupt)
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
    b.phase=BOOT_GAME; b.speed=THERON_CPU_CLOCK_HIGH; b.startup_ready=true;
    b.startup_far_source.jp=jp; b.game.bound=true; b.game.timed=t; b.game.sample=no_irq;
    b.game.scene_main_waiting=true; b.game.scene_init_active=true;
    uint16_t target=jp?0xdc60u:0xde12u;
    h->cpu=(TheronV1ColdCpu){.pc=target,.sp=0xfa,.p=0,.a=0x17,.x=0x23,.y=0x45};
    ram[0x1fb]=jp?0x21:0x27; ram[0x1fc]=0x46;
    ram[0x1fd]=0x69; ram[0x1fe]=corrupt?0x87:0x88; ram[0x1ff]=0x40;
    ram[0xf3]=0xff;
    TheronV1ColdCpu before=h->cpu;
    TheronV1BootBridgeResult r=theron_v1_native_boot_bridge_step(&b,32);
    assert(!memcmp(&before,&h->cpu,sizeof before));
    if(corrupt) {
        assert(r==THERON_BOOT_BRIDGE_BOUNDARY && b.phase==BOOT_GAME &&
            b.game.scene_main_waiting && b.game.scene_init_active &&
            !b.startup_game_far && b.startup_phase==START_IDLE);
        return;
    }
    assert(r==THERON_BOOT_BRIDGE_STEP && b.phase==BOOT_LOADED &&
        b.startup_phase==START_GAME_TARGET && b.startup_game_far &&
        b.game.scene_main_waiting && b.game.scene_init_active);
    /* The separately tested tile helper has returned. Continue the live
     * source prologue and its System Card wait through the bridge. */
    h->cpu.pc=target+3u;
    for(unsigned i=0;i<2000 && b.phase!=BOOT_GAME;i++) {
        if(line.between_frames) assert(theron_v1_host_audio_clock_next_frame(&clock));
        if(h->cpu.pc==0xe3c1u) ++ram[0x241];
        if(h->cpu.pc==target+12u) ram[0xf3]=0;
        r=theron_v1_native_boot_bridge_step(&b,32);
        if(r!=THERON_BOOT_BRIDGE_STEP && r!=THERON_BOOT_BRIDGE_FRAME)
            fprintf(stderr,"save handoff result=%d pc=%04x sp=%02x phase=%u startup=%u\n",
                r,h->cpu.pc,h->cpu.sp,b.phase,b.startup_phase);
        assert(r==THERON_BOOT_BRIDGE_STEP || r==THERON_BOOT_BRIDGE_FRAME);
        int16_t stereo[THERON_V1_ADPCM_MIX_MAX*2];
        while(audio.pending) assert(theron_v1_adpcm_schedule_mix(&audio,stereo,THERON_V1_ADPCM_MIX_MAX));
    }
    assert(b.phase==BOOT_GAME && b.startup_phase==START_IDLE && !b.startup_game_far &&
        !b.game.scene_main_waiting && !b.game.scene_init_active && !b.game.scene_main_active);
    assert(h->cpu.pc==target+15u && h->cpu.sp==0xfa &&
        theron_v1_native_save_manager_owns(&h->bus,h->cpu.pc));
    /* The game executor owns the first serializer instruction and keeps
     * the far frame intact. Drain the instruction's clock normally. */
    uint16_t vector=0;
    TheronV1NativeGameTimedResult q=theron_v1_native_game_timed_step(
        &b.game,b.speed,32,&vector);
    assert(q==THERON_NATIVE_GAME_TIMED_STEP || q==THERON_NATIVE_GAME_TIMED_FRAME);
    assert(h->cpu.pc==target+18u && h->cpu.sp==0xfa &&
        ram[0x1fe]==0x88 && ram[0x1ff]==0x40);
    /* The final CD_EXEC replaces the caller with the same 17-sector
     * program used at first boot. Exercise the bridge's real HANDOFF
     * transition after its clock debt has drained. */
    for(unsigned i=0;i<17u;i++)
        assert(scene_media_copy_user(raw,(size_t)len,md5,
            ((jp?224u:225u)+0x3e7u+i)*2048u,cd+24u*8192u+i*2048u,2048u));
    h->bus.mpr[2]=0x80;
    h->cpu=(TheronV1ColdCpu){.pc=0x4000,.sp=0xff,.p=4};
    b.phase=BOOT_CD; b.game.save_boot_phase=13;
    b.cd=(TheronV1NativeCdCoordinator){.stage=t,.active=true};
    t->service_wait=true; t->cd_exec_active=true; t->cd_exec_handoff=true;
    r=theron_v1_native_boot_bridge_step(&b,32);
    assert(r==THERON_BOOT_BRIDGE_STEP && b.phase==BOOT_LOADED &&
        b.game.save_boot_phase==0 && !t->service_wait && !b.cd.active);
    assert(h->cpu.pc==0x4000 && h->cpu.sp==0xff);
    for(unsigned i=0;i<100u && h->cpu.pc==0x4000u;i++) {
        if(line.between_frames) assert(theron_v1_host_audio_clock_next_frame(&clock));
        r=theron_v1_native_boot_bridge_step(&b,32);
        assert(r==THERON_BOOT_BRIDGE_STEP || r==THERON_BOOT_BRIDGE_FRAME);
    }
    assert(h->cpu.pc==0x4001 &&
        h->cpu.sp==0xff && (h->cpu.p&4u));
    free(raw);

}
int main(void)
{
    const char *jp=getenv("FIRESTAFF_THERON_TRACK02_JP_RAW");
    const char *us=getenv("FIRESTAFF_THERON_TRACK02_US_RAW");
    if(!jp || !us) return 77;
    for(unsigned bad=0;bad<2;bad++) {
        run(jp,THERON_TRACK02_MD5_JP_BIN,true,bad);
        run(us,THERON_TRACK02_MD5_US_BIN,false,bad);
    }
    puts("PASS JP/US game-loop save handoff and corrupted frame rejection");
}
