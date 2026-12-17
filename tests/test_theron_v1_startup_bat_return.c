#include "theron_v1_track02.h"
#include "theron_v1_startup_bat_return.h"
#include "theron_v1_scene_media_internal.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static uint8_t memory[65536];
static Theron_V1_VdcDevice vdc;
static uint8_t peek(void *unused,uint16_t address)
{
    (void)unused; return memory[address];
}
static uint8_t read_byte(void *unused,uint16_t address)
{
    (void)unused; return memory[address];
}
static void write_byte(void *unused,uint16_t address,uint8_t value)
{
    (void)unused; memory[address]=value;
}
static void tick(TheronV1SceneClock *clock)
{
    Theron_V1_CddaSequence sequence={0};
    assert(theron_v1_scene_clock_irq_begin(clock,&sequence,0));
    (void)theron_v1_scene_clock_irq_route(clock,1);
    assert(theron_v1_scene_clock_irq_finish(clock));
}
static void check(const char *path,const char *md5,bool jp)
{
    FILE *f=fopen(path,"rb"); assert(f && !fseek(f,0,SEEK_END));
    long len=ftell(f); assert(len>0 && !fseek(f,0,SEEK_SET));
    uint8_t *raw=malloc((size_t)len); assert(raw && fread(raw,1,(size_t)len,f)==(size_t)len);
    fclose(f);
    TheronV1StartupBatCallSource source={0};
    TheronV1SceneAssets *assets=calloc(1,sizeof *assets); assert(assets);
    TheronV1SceneVblankWaitSource timer={0};
    assert(theron_v1_startup_bat_call_read(raw,(size_t)len,md5,&source));
    assert(theron_v1_scene_assets_read(raw,(size_t)len,md5,assets));
    assert(theron_v1_scene_vblank_wait_source_read(raw,(size_t)len,md5,&timer));
    memset(memory,0,sizeof memory); memory[0x2000]=0x68;
    size_t base=jp?0x81800u:0x82000u;
    uint16_t target=jp?0xd868u:0xd8a3u,table=jp?0x483eu:0x4844u;
    assert(scene_media_copy_user(raw,(size_t)len,md5,base+(0x41a7u&8191u),
        memory+0x41a7,5));
    assert(scene_media_copy_user(raw,(size_t)len,md5,base+5u*8192u+(target&8191u),
        memory+target,sizeof source.code));
    memcpy(memory+table,assets->bat_init.entries,sizeof assets->bat_init.entries);
    assert(scene_media_copy_user(raw,(size_t)len,md5,
        base+((jp?0x4622u:0x4628u)&8191u),memory+(jp?0x4622u:0x4628u),8));
    free(raw);
    Theron_V1_StartupDisplay display={0};
    Theron_V1_DisplayGeometryShadows geometry={0};
    Theron_V1_ColdDisplayShadows cold={.cr_low=8};
    uint8_t control=0;
    theron_v1_vdc_device_init(&vdc);
    assert(theron_v1_startup_display_begin(&display,assets,&geometry,&cold,&vdc,&control));
    assert(theron_v1_startup_display_vblank(&display,&cold,&vdc));
    assert(theron_v1_startup_display_vblank(&display,&cold,&vdc));
    uint8_t mpr[8]={0xff,0xf8,0x68,0,0,0,0x6a,0};
    TheronV1HostCpuIrqBus bus={.peek=peek,.read=read_byte,.write=write_byte};
    TheronV1StartupBatCall call={0};
    assert(!theron_v1_startup_bat_call_resolve(&source,0x41a8,mpr,&bus,&call));
    assert(theron_v1_startup_bat_call_resolve(&source,0x41a7,mpr,&bus,&call));
    assert(call.target==target && call.bank==0x6d && call.saved_mpr6==0x6a);
    TheronV1StartupBatWait wait={0}; bool enabled=false;
    assert(!theron_v1_startup_bat_call_enter(&source,&call,target,mpr,&bus,&display,
        assets,&vdc,&wait,&timer,&enabled));
    mpr[6]=call.bank; memory[table]^=1;
    assert(!theron_v1_startup_bat_call_enter(&source,&call,target,mpr,&bus,&display,
        assets,&vdc,&wait,&timer,&enabled));
    memory[table]^=1;
    assert(theron_v1_startup_bat_call_enter(&source,&call,target,mpr,&bus,&display,
        assets,&vdc,&wait,&timer,&enabled));
    assert(enabled && display.phase==THERON_STARTUP_DISPLAY_WAIT_BAT_COPY);
    TheronV1SceneClock clock={0};
    assert(theron_v1_scene_vblank_wait_sample(&timer,&wait.wait,&clock)==THERON_VBLANK_WAIT_PENDING);
    assert(theron_v1_startup_bat_call_after_wait(&wait,&display,&timer,&clock,&enabled,
        assets,&vdc)==THERON_VBLANK_WAIT_PENDING);
    tick(&clock);
    assert(theron_v1_startup_bat_call_after_wait(&wait,&display,&timer,&clock,&enabled,
        assets,&vdc)==THERON_VBLANK_WAIT_DONE);
    assert(enabled && vdc.dma.running && display.phase==THERON_STARTUP_DISPLAY_WAIT_BAT_FINISH);
    assert(theron_v1_startup_bat_wait_enter(&wait,&display,&timer,&enabled)==THERON_VBLANK_WAIT_SAMPLE);
    assert(theron_v1_scene_vblank_wait_sample(&timer,&wait.wait,&clock)==THERON_VBLANK_WAIT_PENDING);
    unsigned cycles=0;
    while(vdc.dma.running) {
        assert(theron_v1_vdc_device_dma_cycle(&vdc)!=THERON_V1_DMA_INVALID); ++cycles;
    }
    assert(cycles==3200);
    tick(&clock);
    assert(theron_v1_startup_bat_wait_poll(&wait,&display,&timer,&clock,&enabled,
        assets,&vdc)==THERON_VBLANK_WAIT_DONE);
    assert(enabled && display.phase==THERON_STARTUP_DISPLAY_READY);
    /* Caller supplies the actual callee registers and stack at RTS.
     * Exercise wrapping stack addresses and the live MPR restore. */
    TheronV1SystemIrq1Cpu cpu={.core={.pc=(uint16_t)(target+0xa0u),.sp=0xfcu,.p=0x45},
        .a=0x80,.x=0x12,.y=0x34};
    uint16_t restore=jp?0x4622u:0x4628u;
    memory[0x21fd]=(uint8_t)(restore-1u); memory[0x21fe]=0x46;
    memory[0x21ff]=call.saved_mpr6; memory[0x2100]=0xab; memory[0x2101]=0x41;
    memory[0x21ff]^=1;
    assert(theron_v1_startup_bat_return_step(&source,&call,&display,&vdc,&cpu,mpr,&bus)
        ==THERON_BAT_RETURN_INVALID);
    assert(cpu.core.sp==0xfc && mpr[6]==0x6d);
    memory[0x21ff]^=1;
    assert(theron_v1_startup_bat_return_step(&source,&call,&display,&vdc,&cpu,mpr,&bus)
        ==THERON_BAT_RETURN_STEP && cpu.core.pc==restore);
    assert(theron_v1_startup_bat_return_step(&source,&call,&display,&vdc,&cpu,mpr,&bus)
        ==THERON_BAT_RETURN_STEP && memory[0x20d8]==0x80);
    assert(theron_v1_startup_bat_return_step(&source,&call,&display,&vdc,&cpu,mpr,&bus)
        ==THERON_BAT_RETURN_STEP && cpu.a==0x6a && !(cpu.core.p&0x82u));
    assert(theron_v1_startup_bat_return_step(&source,&call,&display,&vdc,&cpu,mpr,&bus)
        ==THERON_BAT_RETURN_STEP && mpr[6]==0x6a);
    assert(theron_v1_startup_bat_return_step(&source,&call,&display,&vdc,&cpu,mpr,&bus)
        ==THERON_BAT_RETURN_STEP && cpu.a==0x80 && (cpu.core.p&0x82u)==0x80u);
    assert(theron_v1_startup_bat_return_step(&source,&call,&display,&vdc,&cpu,mpr,&bus)
        ==THERON_BAT_RETURN_CALLER && cpu.core.pc==0x41ac && cpu.core.sp==1);
    assert(cpu.x==0x12 && cpu.y==0x34 && mpr[6]==call.saved_mpr6);
    free(assets);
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
    for (unsigned i=0;i<4;++i) {
        const char *path=getenv(cases[i].env);
        if (path) { check(path,cases[i].md5,cases[i].jp); ran=true; }
    }
    if (!ran) return 77;
    puts("PASS: authenticated regional startup");
    return 0;
}
