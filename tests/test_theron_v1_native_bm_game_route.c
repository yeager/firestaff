#include "theron_v1_vdc_device.h"
#include <stdlib.h>
#include "../src/theron/theron_v1_native_boot_bridge.c"
#include <assert.h>
#include <stdio.h>
#include <string.h>

static uint8_t ram[8192],cd[THERON_COLD_BUS_CD_BYTES],backup[2048];
static bool read_io(void *p,uint32_t a,uint8_t *v)
{
    (void)p;
    if (a!=((0xffu<<13)|0u)) return false;
    *v=0x20; /* VDC VBlank status at the final BIOS polling boundary. */
    return true;
}
static bool write_io(void *p,uint32_t a,uint8_t v)
{ (void)p; (void)a; (void)v; return true; }
static void run(bool game)
{
    TheronV1NativeBootBridge b={0};
    TheronV1SceneColdHost *h=&b.stage.runtime.host;
    TheronV1ColdStage2Timed *t=&b.stage.stage2;
    TheronV1HostLineClock line={0};
    TheronV1HostAudioClockBridge audio={.line=&line};
    TheronV1SceneColdBusStorage storage={.main_ram=ram,.main_size=sizeof ram,
        .cd_ram=cd,.cd_size=sizeof cd,.backup_ram=backup,.backup_size=sizeof backup,
        .read_other=read_io,.write_other=write_io};
    uint8_t mpr[]={0xff,0xf8,0x68,0x69,0x6a,0x6b,0x6d,0};
    assert(theron_v1_scene_cold_bus_bind(&h->bus,&storage,mpr,false));
    /* Live BIOS wait stack: saved A, JSR return low/high. */
    ram[0x1fb]=0x01; ram[0x1fc]=0x6b; ram[0x1fd]=0xde;
    h->cpu=(TheronV1ColdCpu){.pc=0xfcbf,.sp=0xfa,.p=4};
    t->host=h; t->audio=&audio; t->service_wait=true; t->bm_active=true;
    t->bm_read=(TheronV1BmReadEmpty){.bus=&h->bus,.sp=0xfb,.phase=1,
        .return_address=0xde6b,.read_result=true};
    b.game.bound=true; b.game.service_pending=true; b.game.timed=t;
    b.phase=BOOT_BM_WAIT; b.bm_loaded=true; b.bm_game=game; b.poll_due=true;
    assert(theron_v1_native_boot_bridge_step(&b,32)==THERON_BOOT_BRIDGE_STEP);
    assert(h->cpu.pc==0xde6c && h->cpu.sp==0xfd && h->cpu.a==0x01);
    assert(!t->service_wait && !t->bm_active && !b.bm_loaded && !b.bm_game);
    assert(b.phase==(game ? BOOT_GAME : BOOT_LOADED));
    assert(b.game.service_pending==!game);
}
static void save_cd_return(bool game)
{
    TheronV1NativeBootBridge b={0};
    TheronV1ColdStage2Timed *t=&b.stage.stage2;
    TheronV1HostLineClock line={0};
    TheronV1HostAudioClockBridge audio={.line=&line};
    t->audio=&audio; t->bound=true; t->host=&b.stage.runtime.host;
    b.game.bound=true; b.game.timed=t; b.game.service_pending=game;
    b.cd_save_game=game; b.phase=BOOT_CD;
    b.stage.runtime.host.cpu.p=4;
    assert(finish_save_cd(&b)==THERON_BOOT_BRIDGE_STEP);
    assert(!b.cd_save_game && !b.game.service_pending);
    assert(b.phase==(game ? BOOT_GAME : BOOT_LOADED));
}
static void route(bool write,const char *page,const char *save,bool corrupt)
{
    FILE *f=fopen(page,"rb"); assert(f && fread(cd+5u*8192u,1,8192,f)==8192);
    assert(fgetc(f)==EOF); fclose(f);
    f=fopen(save,"rb"); assert(f && fread(backup,1,2048,f)==2048);
    assert(fgetc(f)==EOF); fclose(f);
    TheronV1NativeBootBridge b={0};
    TheronV1SceneColdHost *h=&b.stage.runtime.host;
    TheronV1ColdStage2Timed *t=&b.stage.stage2;
    TheronV1HostLineClock line={0};
    TheronV1AdpcmSchedule adpcm={0};
    TheronV1HostAudioClockBridge audio={.line=&line,.audio=&adpcm};
    TheronV1SceneColdBusStorage storage={.main_ram=ram,.main_size=sizeof ram,
        .cd_ram=cd,.cd_size=sizeof cd,.backup_ram=backup,.backup_size=sizeof backup,
        .read_other=read_io,.write_other=write_io};
    uint8_t mpr[]={0xff,0xf8,0x68,0x69,0x6a,0x6b,0x6d,0};
    assert(theron_v1_scene_cold_bus_bind(&h->bus,&storage,mpr,false));
    memset(ram,0,sizeof ram);
    cd[0x2b8]=1;
    const uint8_t args[]={0xff,0xdd,0x7c,0x26,0x86,0,0,0};
    memcpy(ram+0xf8,args,sizeof args);
    ram[0x1fc]=write?0xfa:0x6b; ram[0x1fd]=0xde;
    if (corrupt) ram[0x1fc]^=1;
    h->cpu=(TheronV1ColdCpu){.pc=write?0xe051:0xe04e,.sp=0xfb};
    h->bound=true; t->host=h; t->audio=&audio; t->bound=true; t->service_wait=true;
    b.game.bound=true; b.game.timed=t; b.game.service_pending=true;
    b.phase=BOOT_GAME; b.speed=THERON_CPU_CLOCK_HIGH;
    TheronV1BootBridgeResult r=theron_v1_native_boot_bridge_step(&b,32);
    if (corrupt) { assert(r==THERON_BOOT_BRIDGE_ERROR && !b.bm.active); return; }
    assert(r==THERON_BOOT_BRIDGE_STEP && b.phase==BOOT_BM && b.bm.active &&
        b.bm_loaded && b.bm_game && b.bm.prefix.initial.pc==(write?0xe051:0xe04e));
}
static bool free_io(void *p,uint32_t addr,uint8_t *v)
{
    TheronV1SceneColdHost *h=p;
    *v=addr==0x1fe000u && h->cpu.pc==0xfcbfu ? 0x20 : 0;
    return true;
}
static bool free_scan(void *p,TheronV1HostScanEvent event,unsigned line,int flags)
{ (void)p;(void)event;(void)line;(void)flags;return true; }
static bool free_speed(void *p,bool high)
{
    unsigned *count=p;
    assert(*count<2 && high==(*count==1));
    ++*count;return true;
}
static void free_service(const char *track,const char *save,bool jp,bool empty)
{
    static uint8_t main_mem[8192],cd_mem[THERON_COLD_BUS_CD_BYTES],backup[2048],original[2048];
    memset(main_mem,0,sizeof main_mem);memset(cd_mem,0,sizeof cd_mem);
    FILE *f=fopen(track,"rb");assert(f && !fseek(f,0x1d1800,SEEK_SET));
    assert(fread(cd_mem+24u*8192u,1,8192,f)==8192);fclose(f);
    uint32_t hash=2166136261u;
    for(unsigned i=0;i<8192;i++) hash=(hash^cd_mem[24u*8192u+i])*16777619u;
    assert(hash==(jp ? 0x199afaa7u : 0xb0358083u));
    f=fopen(save,"rb");assert(f && fread(backup,1,2048,f)==2048);fclose(f);
    if(empty) { memset(backup,0,sizeof backup);memcpy(backup,"HUBM\x00\x88\x10\x80",8); }
    memcpy(original,backup,sizeof backup);
    assert(empty || (backup[6]==0xb9 && backup[7]==0x81));
    TheronV1SceneColdHost host={0};
    TheronV1SceneColdBusStorage storage={.main_ram=main_mem,.main_size=sizeof main_mem,
        .cd_ram=cd_mem,.cd_size=sizeof cd_mem,.backup_ram=backup,.backup_size=sizeof backup,
        .read_other=free_io,.write_other=write_io,.other_context=&host};
    uint8_t mpr[]={0xff,0xf8,0x80,0x81,0xf7,0x83,0x84,0};
    assert(theron_v1_scene_cold_bus_bind(&host.bus,&storage,mpr,false));
    host.bound=true;host.cpu=(TheronV1ColdCpu){.pc=0xe04b,.sp=0xd3};
    const uint8_t stack[]={0x14,0x45,0xb3,0x42,0x1d,0x40};
    memcpy(main_mem+0x1d4,stack,sizeof stack);
    Theron_V1_VdcDevice *vdc=calloc(1,sizeof *vdc);assert(vdc);
    theron_v1_vdc_device_init(vdc);
    TheronV1VdcDisplayClock display={0};assert(theron_v1_vdc_display_frame_begin(&display,vdc));
    uint8_t control=0;TheronV1HostLineClock line={0};
    assert(theron_v1_host_line_clock_bind(&line,&display,&control,0,0,free_scan,NULL));
    TheronV1AdpcmSchedule audio={0};assert(theron_v1_adpcm_schedule_init(&audio,44100));
    TheronV1HostAudioClockBridge clock={0};assert(theron_v1_host_audio_clock_bind(&clock,&line,&audio));
    TheronV1ColdStage2Timed timed={.host=&host,.audio=&clock,.bound=true,.service_wait=true};
    TheronV1NativeBmCoordinator bm={0};
    backup[6]^=1;
    assert(!theron_v1_native_loaded_bm_free_begin(&bm,&timed,THERON_CPU_CLOCK_HIGH));
    backup[6]^=1;main_mem[0x1d4]^=1;
    assert(!theron_v1_native_loaded_bm_free_begin(&bm,&timed,THERON_CPU_CLOCK_HIGH));
    main_mem[0x1d4]^=1;
    cd_mem[24u*8192u+0x512u]^=1;
    assert(!theron_v1_native_loaded_bm_free_begin(&bm,&timed,THERON_CPU_CLOCK_HIGH));
    cd_mem[24u*8192u+0x512u]^=1;
    assert(!host.waiting && !timed.bm_active && !bm.active);
    assert(theron_v1_native_loaded_bm_free_begin(&bm,&timed,THERON_CPU_CLOCK_HIGH));
    unsigned speeds=0;uint8_t previous=host.cpu.p;bool saw_free=false;
    TheronV1NativeBmResult result=THERON_NATIVE_BM_STEP;
    for(unsigned i=0;i<5000 && result!=THERON_NATIVE_BM_WAIT;i++) {
        saw_free |= host.cpu.pc==0xf8bb;
        TheronV1CpuIrqSample sample={previous,0,0};uint8_t p=host.cpu.p;
        uint16_t pc=host.cpu.pc;
        result=theron_v1_native_bm_step(&bm,sample,free_speed,&speeds,32);
        if(host.cpu.pc!=pc) previous=p;
        if(result==THERON_NATIVE_BM_FRAME) assert(theron_v1_host_audio_clock_next_frame(&clock));
        else assert(result==THERON_NATIVE_BM_STEP || result==THERON_NATIVE_BM_WAIT);
        int16_t stereo[THERON_V1_ADPCM_MIX_MAX*2];
        while(audio.pending) assert(theron_v1_adpcm_schedule_mix(&audio,stereo,THERON_V1_ADPCM_MIX_MAX));
    }
    assert(result==THERON_NATIVE_BM_WAIT && saw_free && speeds==2 &&
        timed.startup_service_active && host.waiting && !host.bus.backup_enabled);
    TheronV1ColdStage2TimedResult wait=THERON_STAGE2_TIMED_STEP;
    for(unsigned i=0;i<20000 && wait!=THERON_STAGE2_TIMED_READY;i++) {
        wait=theron_v1_cold_stage2_timed_startup_wait_step(&timed,THERON_CPU_CLOCK_HIGH,32,&previous);
        if(wait==THERON_STAGE2_TIMED_FRAME) assert(theron_v1_host_audio_clock_next_frame(&clock));
        else assert(wait==THERON_STAGE2_TIMED_STEP || wait==THERON_STAGE2_TIMED_READY);
        int16_t stereo[THERON_V1_ADPCM_MIX_MAX*2];
        while(audio.pending) assert(theron_v1_adpcm_schedule_mix(&audio,stereo,THERON_V1_ADPCM_MIX_MAX));
    }
    unsigned free_bytes=(original[4]|(original[5]<<8))-(original[6]|(original[7]<<8))-0x12u;
    assert(wait==THERON_STAGE2_TIMED_READY && host.cpu.pc==0x4515 && host.cpu.sp==0xd5 &&
        !host.waiting && !timed.service_wait && main_mem[0xfc]==(uint8_t)free_bytes &&
        main_mem[0xfd]==(uint8_t)(free_bytes>>8) && !memcmp(original,backup,sizeof backup));
    free(vdc);
}
int main(void)
{
    const char *j=getenv("FIRESTAFF_THERON_STARTUP_TRACK_JP");
    const char *u=getenv("FIRESTAFF_THERON_STARTUP_TRACK_US");
    const char *b=getenv("FIRESTAFF_THERON_BRAM_US");
    if(j && u && b) for(unsigned empty=0;empty<2;empty++) {
        free_service(j,b,true,empty);free_service(u,b,false,empty);
    }
    run(false); run(true); save_cd_return(false); save_cd_return(true);
    const char *page=getenv("FIRESTAFF_THERON_SAVE_MANAGER_PAGE");
    const char *save=getenv("FIRESTAFF_THERON_BRAM_US");
    if (page && save) for (unsigned w=0;w<2;w++) {
        route(w,page,save,false); route(w,page,save,true);
    }
    puts("BM route and return ownership passed"); return 0;
}
