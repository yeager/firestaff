#include "theron_v1_track02.h"
#include "theron_v1_startup_bat_return.h"
#include "theron_v1_startup_after_bat.h"
#include "theron_v1_scene_media_internal.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static uint8_t memory[65536];
static uint16_t writes[32];
static uint8_t values[32];
static unsigned write_count;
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
    (void)unused; assert(write_count<32);
    writes[write_count]=address; values[write_count++]=value; memory[address]=value;
}
static void tick(TheronV1SceneClock *clock)
{
    Theron_V1_CddaSequence sequence={0};
    assert(theron_v1_scene_clock_irq_begin(clock,&sequence,0));
    (void)theron_v1_scene_clock_irq_route(clock,1);
    assert(theron_v1_scene_clock_irq_finish(clock));
}
/* Exercise the mapped owner against the same authenticated code used by the
 * source reader. The stack is the live $403D JSR return frame. */
static void check_timed(const TheronV1StartupAfterBatSource *source,bool jp)
{
    static uint8_t main_ram[8192],cd_ram[32*8192],backup[2048];
    memset(main_ram,0xa5,sizeof main_ram);
    memcpy(cd_ram+0x1ac,source->code,jp?0x37u:0x3au);
    main_ram[0x1fe]=0x3f; main_ram[0x1ff]=0x40;
    TheronV1SceneColdBusStorage storage={
        .main_ram=main_ram,.main_size=sizeof main_ram,
        .cd_ram=cd_ram,.cd_size=sizeof cd_ram,
        .backup_ram=backup,.backup_size=sizeof backup
    };
    uint8_t mpr[]={0xff,0xf8,0x68,0x81,0x69,0x6a,0x6b,0};
    TheronV1SceneColdMappedBus bus;
    assert(theron_v1_scene_cold_bus_bind(&bus,&storage,mpr,false));
    TheronV1ColdCpu cpu={.pc=0x41ac,.sp=0xfd,.a=0x80,.x=0x12,.y=0x34,.p=0xc5};
    unsigned cycles=99;
    cd_ram[0x1ac]^=1;
    assert(theron_v1_startup_after_bat_timed_step(source,&bus,&cpu,&cycles)
        ==THERON_AFTER_BAT_INVALID && cpu.pc==0x41ac && main_ram[5]==0xa5);
    cd_ram[0x1ac]^=1;
    main_ram[0x1fe]^=1;
    assert(theron_v1_startup_after_bat_timed_step(source,&bus,&cpu,&cycles)
        ==THERON_AFTER_BAT_INVALID && cpu.pc==0x41ac);
    main_ram[0x1fe]^=1;
    bus.mpr[2]=0x80;
    assert(theron_v1_startup_after_bat_timed_step(source,&bus,&cpu,&cycles)
        ==THERON_AFTER_BAT_INVALID && cpu.pc==0x41ac);
    bus.mpr[2]=0x68;
    cpu.pc=0x41adu;
    assert(theron_v1_startup_after_bat_timed_step(source,&bus,&cpu,&cycles)
        ==THERON_AFTER_BAT_INVALID);
    cpu.pc=0x41ac;
    static const uint16_t pcs[]={0x41ac,0x41ae,0x41b0,0x41b3,0x41b5,0x41b7,
        0x41ba,0x41bd,0x41c0,0x41c2,0x41c5,0x41c7,0x41c9,0x41cc,0x41cf,
        0x41d2,0x41d5,0x41d8,0x41db,0x41de};
    static const unsigned expected_cycles[]={4,4,5,4,4,5,5,5,2,5,2,4,5,5,5,5,5,5,5,5};
    unsigned count=jp?19u:20u;
    for(unsigned i=0;i<count;i++) {
        assert(cpu.pc==pcs[i] && cpu.sp==0xfd && cpu.x==0x12 && cpu.y==0x34);
        assert(theron_v1_startup_after_bat_timed_step(source,&bus,&cpu,&cycles)
            ==THERON_AFTER_BAT_STEP && cycles==expected_cycles[i]);
    }
    assert(cpu.pc==(jp?0x41de:0x41e1) && cpu.a==0xff && cpu.p==0xc5);
    assert(theron_v1_startup_after_bat_timed_step(source,&bus,&cpu,&cycles)
        ==THERON_AFTER_BAT_FAR_CALL && !cycles);
    const uint16_t addresses[]={0x2005,0x2006,0x27a0,0x20d6,0x20d7,0x2727,
        0x271f,0x271d,0x271e,0x2044,0x271b,0x279e,0x279d,0x2728,0x2931,0x2932,
        0x2933,0x2934};
    for(unsigned i=0;i<(jp?17u:18u);i++)
        assert(main_ram[addresses[i]&8191u]==(i==8?0xdfu:(i>=9 && i<=13?0xffu:0u)));
    if(jp) assert(main_ram[0x2934&8191u]==0xa5);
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
    TheronV1StartupAfterBatSource after={0};
    assert(theron_v1_startup_after_bat_read(raw,(size_t)len,md5,&after));
    check_timed(&after,jp);
    assert(scene_media_copy_user(raw,(size_t)len,md5,base+(0x41acu&8191u),
        memory+0x41ac,jp?0x37u:0x3au));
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
    write_count=0;
    TheronV1StartupAfterBatCall next={0};
    memory[0x41ac]^=1;
    assert(theron_v1_startup_after_bat_step(&after,&display,&cpu,mpr,&bus,&next)
        ==THERON_AFTER_BAT_INVALID && !write_count);
    memory[0x41ac]^=1;
    unsigned steps=0;
    while(theron_v1_startup_after_bat_step(&after,&display,&cpu,mpr,&bus,&next)
        ==THERON_AFTER_BAT_STEP) { assert(++steps<25); }
    assert(cpu.core.pc==(jp?0x41de:0x41e1));
    assert(next.target==0xd5fa && next.bank==0x6d && next.saved_mpr6==0x6a);
    const uint16_t addresses[]={0x2005,0x2006,0x27a0,0x20d6,0x20d7,0x2727,
        0x271f,0x271d,0x271e,0x2044,0x271b,0x279e,0x279d,0x2728,0x2931,0x2932,
        0x2933,0x2934};
    assert(write_count==(jp?17u:18u));
    for(unsigned i=0;i<write_count;++i) {
        assert(writes[i]==addresses[i]);
        assert(values[i]==(i==8?0xdfu:(i>=9 && i<=13?0xffu:0u)));
    }
    assert(cpu.a==0xff && (cpu.core.p&0x82u)==0x80u);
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
