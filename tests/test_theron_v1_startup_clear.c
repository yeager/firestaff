#include "theron_v1_track02.h"
#include "theron_v1_startup_clear.h"
#include "theron_v1_startup_bat_return.h"
#include "theron_v1_startup_after_bat.h"
#include "theron_v1_startup_far_entry.h"
#include "theron_v1_scene_media_internal.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static uint8_t memory[65536];
static uint16_t writes[256];
static uint8_t values[256];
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
    (void)unused; assert(write_count<256);
    writes[write_count]=address; values[write_count++]=value; memory[address]=value;
}
static void tick(TheronV1SceneClock *clock)
{
    Theron_V1_CddaSequence sequence={0};
    assert(theron_v1_scene_clock_irq_begin(clock,&sequence,0));
    (void)theron_v1_scene_clock_irq_route(clock,1);
    assert(theron_v1_scene_clock_irq_finish(clock));
}
/* The wait owner executes the real subroutine in production. Here only
 * its RTS is projected, so the surrounding source and frames can be tested
 * independently of VBlank delivery. */
static void check_clear_tail(const TheronV1StartupClearSource *source,bool jp)
{
    uint8_t mpr[]={0xff,0xf8,0x68,0x76,0x69,0x6a,0x6d,0};
    TheronV1HostCpuIrqBus bus={.peek=peek,.read=read_byte,.write=write_byte};
    TheronV1SystemIrq1Cpu cpu={.core={.pc=0xd615,.sp=0xf8,.p=0x81},
        .a=0x0e,.x=0xff,.y=0x23};
    memory[0x21f9]=jp?0x21:0x27; memory[0x21fa]=0x46;
    memory[0x21fb]=0x6a; memory[0x21fc]=jp?0xe2:0xe5;
    memory[0x21fd]=0x41; memory[0x21fe]=0x3f; memory[0x21ff]=0x40;
    TheronV1StartupClearTail tail={0};
    unsigned cycles=0;
    write_count=0;
    memory[0xd615]^=1;
    assert(theron_v1_startup_clear_tail_step(source,&tail,&cpu,mpr,&bus,&cycles)
        ==THERON_START_TAIL_INVALID && !write_count && cpu.core.pc==0xd615);
    memory[0xd615]^=1;
    memory[0x21fc]^=1;
    assert(theron_v1_startup_clear_tail_step(source,&tail,&cpu,mpr,&bus,&cycles)
        ==THERON_START_TAIL_INVALID && !write_count);
    memory[0x21fc]^=1;
    mpr[3]=0x75;
    assert(theron_v1_startup_clear_tail_step(source,&tail,&cpu,mpr,&bus,&cycles)
        ==THERON_START_TAIL_INVALID && !write_count);
    mpr[3]=0x76;
    assert(theron_v1_startup_clear_tail_step(source,&tail,&cpu,mpr,&bus,&cycles)
        ==THERON_START_TAIL_STEP && cycles==17+6*32 && cpu.core.pc==0xd61c);
    assert(cpu.a==0x0e && cpu.x==0xff && cpu.y==0x23 && cpu.core.p==0x81 &&
        cpu.core.sp==0xf8 && !memcmp(memory+0x28bc,memory+0x6bf7,32));
    unsigned waits=0,steps=0;
    for(;;) {
        uint16_t pc=cpu.core.pc;
        TheronV1StartupClearTailResult r=
            theron_v1_startup_clear_tail_step(source,&tail,&cpu,mpr,&bus,&cycles);
        assert(r!=THERON_START_TAIL_INVALID && ++steps<30);
        if(pc==0xd637) {
            assert(cycles==17+6*32);
            for(unsigned i=0;i<32;i++) assert(memory[0x28bc+i]==memory[0x411d+(i&1u)]);
        }
        if(r==THERON_START_TAIL_WAIT) {
            assert(cycles==7 && cpu.core.pc==(jp?0x4526:0x452c));
            ++waits;
            uint8_t lo=memory[0x2100u|++cpu.core.sp];
            uint8_t hi=memory[0x2100u|++cpu.core.sp];
            cpu.core.pc=(uint16_t)((lo|((uint16_t)hi<<8u))+1u);
        } else if(r==THERON_START_TAIL_RETURN) {
            assert(cycles==7 && cpu.core.pc==(jp?0x4622:0x4628) && cpu.core.sp==0xfa);
            break;
        }
    }
    assert(waits==2 && memory[0x2926]==1 && memory[0x28be]==memory[0x411d] &&
        memory[0x28bf]==memory[0x411e]);
    /* Far wrapper restores MPR6 and returns to the caller. */
    cpu.core.pc=jp?0x41e3:0x41e6; cpu.core.sp=0xfd; mpr[6]=0x6b;
    memory[0x21fe]=0x3f; memory[0x21ff]=0x40;
    write_count=0;
    memory[jp?0x421d:0x4220]^=1;
    assert(theron_v1_startup_post_clear_step(source,&cpu,mpr,&bus,&cycles)
        ==THERON_START_POST_INVALID && !write_count);
    memory[jp?0x421d:0x4220]^=1;
    assert(theron_v1_startup_post_clear_step(source,&cpu,mpr,&bus,&cycles)
        ==THERON_START_POST_STEP && cycles==7 && cpu.core.pc==(jp?0x421d:0x4220));
    memory[0x2100u|(uint8_t)(cpu.core.sp+1u)]^=1;
    assert(theron_v1_startup_post_clear_step(source,&cpu,mpr,&bus,&cycles)
        ==THERON_START_POST_INVALID);
    memory[0x2100u|(uint8_t)(cpu.core.sp+1u)]^=1;
    assert(theron_v1_startup_post_clear_step(source,&cpu,mpr,&bus,&cycles)
        ==THERON_START_POST_STEP && cycles==4 && memory[0x20da]==0);
    assert(theron_v1_startup_post_clear_step(source,&cpu,mpr,&bus,&cycles)
        ==THERON_START_POST_STEP && cycles==2 && cpu.a==1);
    assert(theron_v1_startup_post_clear_step(source,&cpu,mpr,&bus,&cycles)
        ==THERON_START_POST_RETURN && cycles==7 && cpu.core.pc==(jp?0x41e6:0x41e9) &&
        cpu.core.sp==0xfd);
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
    assert(scene_media_copy_user(raw,(size_t)len,md5,base+(0x41acu&8191u),
        memory+0x41ac,jp?0x37u:0x3au));
    TheronV1StartupFarSource far={0};
    assert(theron_v1_startup_far_source_read(raw,(size_t)len,md5,&far));
    assert(scene_media_copy_user(raw,(size_t)len,md5,base+((jp?0x45ddu:0x45e3u)&8191u),
        memory+(jp?0x45ddu:0x45e3u),sizeof far.wrapper));
    TheronV1StartupClearSource clear={0};
    assert(theron_v1_startup_clear_source_read(raw,(size_t)len,md5,&clear));
    assert(scene_media_copy_user(raw,(size_t)len,md5,base+5u*8192u+(0xd5fau&8191u),
        memory+0xd5fa,sizeof clear.code));
    memcpy(memory+0xd615,clear.tail,sizeof clear.tail);
    memcpy(memory+(jp?0x41e3:0x41e6),clear.post_call,sizeof clear.post_call);
    memcpy(memory+(jp?0x421d:0x4220),clear.post_code,sizeof clear.post_code);
    assert(scene_media_copy_user(raw,(size_t)len,md5,base+14u*8192u+(0x6bf7u&8191u),
        memory+0x6bf7,32));
    assert(scene_media_copy_user(raw,(size_t)len,md5,base+(0x411du&8191u),
        memory+0x411d,2));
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
    TheronV1StartupFarEntry entry={0};
    write_count=0;
    unsigned far_steps=0;
    TheronV1StartupFarResult route;
    do {
        route=theron_v1_startup_far_entry_step(&far,&entry,&cpu,mpr,&bus);
        assert(route!=THERON_START_FAR_INVALID && ++far_steps<50);
    } while(route==THERON_START_FAR_STEP);
    assert(route==THERON_START_FAR_CALLEE && cpu.core.pc==0xd5fa && mpr[6]==0x6d);
    assert(cpu.a==0xff && cpu.y==0x34 && cpu.x==0x12);
    assert(memory[0x4620u+(jp?0u:6u)]==0xfa &&
        memory[0x4621u+(jp?0u:6u)]==0xd5);
    unsigned sp=cpu.core.sp;
    assert(memory[0x2100u|((sp+1u)&255u)]==(jp?0x21:0x27));
    assert(memory[0x2100u|((sp+2u)&255u)]==0x46);
    assert(memory[0x2100u|((sp+3u)&255u)]==0x6a);
    assert(memory[0x2100u|((sp+4u)&255u)]==(jp?0xe2:0xe5));
    assert(memory[0x2100u|((sp+5u)&255u)]==0x41);
    /* The enclosing $4190 caller's raw return follows the far frame. */
    memory[0x2100u|((sp+6u)&255u)]=0x3f;
    memory[0x2100u|((sp+7u)&255u)]=0x40;
    TheronV1StartupClear clearing={0};
    write_count=0;
    memory[0xd604]^=1;
    assert(theron_v1_startup_clear_step(&clear,&clearing,&cpu,mpr,&bus)==THERON_START_CLEAR_INVALID);
    assert(!write_count && cpu.core.pc==0xd5fa);
    memory[0xd604]^=1;
    const unsigned pages[]={0,1,2,6,7};
    for (unsigned i=0;i<sizeof pages/sizeof pages[0];i++) {
        mpr[pages[i]]^=1;
        assert(theron_v1_startup_clear_step(&clear,&clearing,&cpu,mpr,&bus)
            ==THERON_START_CLEAR_INVALID && !write_count && cpu.core.pc==0xd5fa);
        mpr[pages[i]]^=1;
    }
    const unsigned slots[]={1,2,3,4,5,6,7};
    for (unsigned i=0;i<sizeof slots/sizeof slots[0];i++) {
        uint16_t addr=(uint16_t)(0x2100u|(uint8_t)(cpu.core.sp+slots[i]));
        memory[addr]^=0x80;
        assert(theron_v1_startup_clear_step(&clear,&clearing,&cpu,mpr,&bus)
            ==THERON_START_CLEAR_INVALID && !write_count && cpu.core.pc==0xd5fa);
        memory[addr]^=0x80;
    }
    assert(theron_v1_startup_clear_step(&clear,&clearing,&cpu,mpr,&bus)
        ==THERON_START_CLEAR_STEP);
    uint16_t saved_slot=(uint16_t)(0x2100u|(uint8_t)(cpu.core.sp+3u));
    memory[saved_slot]^=1;
    unsigned writes_before=write_count;
    assert(theron_v1_startup_clear_step(&clear,&clearing,&cpu,mpr,&bus)
        ==THERON_START_CLEAR_INVALID && write_count==writes_before);
    memory[saved_slot]^=1;
    unsigned n=0;
    TheronV1StartupClearResult r;
    do {
        r=theron_v1_startup_clear_step(&clear,&clearing,&cpu,mpr,&bus);
        assert(r!=THERON_START_CLEAR_INVALID && ++n<400);
    } while(r==THERON_START_CLEAR_STEP);
    assert(r==THERON_START_CLEAR_MAPPER && cpu.core.pc==(jp?0x44e7:0x44ed));
    assert(cpu.a==0x0e && cpu.x==0xff && (cpu.core.p&0x82u)==0 && mpr[6]==0x6d);
    assert(write_count==196 && writes[0]==0x2926 && writes[1]==0x2927);
    assert(values[0]==0 && values[1]==0);
    for(unsigned i=0;i<64;++i) {
        const uint16_t bases[]={jp?0x2e3a:0x2e3b,jp?0x2e7a:0x2e7b,jp?0x2eba:0x2ebb};
        for(unsigned j=0;j<3;++j) {
            unsigned k=2+3*i+j;
            assert(writes[k]==bases[j]+63-i && values[k]==0xff);
        }
    }
    assert(writes[194]==(uint16_t)(0x2100u|((cpu.core.sp+2u)&255u)));
    assert(values[194]==0xd6 && values[195]==0x14);
    check_clear_tail(&clear,jp);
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
    puts("PASS: authenticated startup clear and mapper handoff");
    return 0;
}
