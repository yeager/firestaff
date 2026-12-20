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
int main(void)
{
    run(false); run(true); save_cd_return(false); save_cd_return(true);
    const char *page=getenv("FIRESTAFF_THERON_SAVE_MANAGER_PAGE");
    const char *save=getenv("FIRESTAFF_THERON_BRAM_US");
    if (page && save) for (unsigned w=0;w<2;w++) {
        route(w,page,save,false); route(w,page,save,true);
    }
    puts("BM route and return ownership passed"); return 0;
}
