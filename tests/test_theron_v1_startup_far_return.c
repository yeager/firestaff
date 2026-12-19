#include "theron_v1_track02.h"
#include "theron_v1_startup_far_return.h"
#include "theron_v1_startup_finish.h"
#include "theron_v1_startup_palette_next.h"
#include "theron_v1_startup_wait.h"
#include "theron_v1_startup_palette_entry.h"
#include "theron_v1_startup_mapper.h"
#include "theron_v1_startup_clear.h"
#include "theron_v1_startup_bat_return.h"
#include "theron_v1_startup_after_bat.h"
#include "theron_v1_startup_far_entry.h"
#include "theron_v1_scene_media_internal.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static unsigned wait_cycles;
static void wait_advance(void *context,unsigned n) { (void)context; wait_cycles+=n; }
static TheronV1CpuIrqSample wait_last(void *context,uint8_t p)
{
    wait_advance(context,1);
    return (TheronV1CpuIrqSample){.previous_p=p,.mask_delay=3};
}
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
    TheronV1StartupMapperSource mapper={0};
    assert(theron_v1_startup_mapper_source_read(raw,(size_t)len,md5,&mapper));
    assert(scene_media_copy_user(raw,(size_t)len,md5,base+((jp?0x44e7u:0x44edu)&8191u),
        memory+(jp?0x44e7u:0x44edu),sizeof mapper.code));
    TheronV1StartupPaletteEntrySource palette={0};
    assert(theron_v1_startup_palette_entry_source_read(raw,(size_t)len,md5,&palette));
    assert(scene_media_copy_user(raw,(size_t)len,md5,base+5u*8192u+(0xd615u&8191u),
        memory+0xd615,sizeof palette.code));
    assert(scene_media_copy_user(raw,(size_t)len,md5,base+14u*8192u+0xbf7u,
        memory+0x6bf7,32));
    TheronV1StartupWaitSource ws={0};
    assert(theron_v1_startup_wait_source_read(raw,(size_t)len,md5,&ws));
    assert(scene_media_copy_user(raw,(size_t)len,md5,base+((jp?0x4526u:0x452cu)&8191u),
        memory+(jp?0x4526u:0x452cu),12));
    TheronV1StartupPaletteNextSource ns={0};
    assert(theron_v1_startup_palette_next_source_read(raw,(size_t)len,md5,&ns));
    assert(scene_media_copy_user(raw,(size_t)len,md5,base+5u*8192u+(0xd637u&8191u),
        memory+0xd637,sizeof ns.code));
    assert(scene_media_copy_user(raw,(size_t)len,md5,base+(0x411du&8191u),memory+0x411d,32));
    TheronV1StartupFinishSource fs={0};
    assert(theron_v1_startup_finish_source_read(raw,(size_t)len,md5,&fs));
    assert(scene_media_copy_user(raw,(size_t)len,md5,base+5u*8192u+(0xd649u&8191u),
        memory+0xd649,4));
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
    TheronV1StartupMapper ms={0};
    uint8_t saved_p=cpu.core.p, saved_sp=cpu.core.sp;
    memory[cpu.core.pc]^=1;
    assert(theron_v1_startup_mapper_step(&mapper,&ms,&cpu,mpr,&bus)==THERON_START_MAPPER_INVALID);
    assert(write_count==196 && cpu.core.sp==saved_sp && mpr[3]==0);
    memory[cpu.core.pc]^=1;
    unsigned msteps=0;
    TheronV1StartupMapperResult mr;
    do {
        mr=theron_v1_startup_mapper_step(&mapper,&ms,&cpu,mpr,&bus);
        assert(mr!=THERON_START_MAPPER_INVALID && ++msteps<12);
    } while(mr==THERON_START_MAPPER_STEP);
    assert(mr==THERON_START_MAPPER_RETURN && cpu.core.pc==0xd615);
    assert(cpu.a==0x0e && cpu.core.sp==(uint8_t)(saved_sp+2u) && mpr[3]==0x76);
    assert(cpu.core.p==(uint8_t)(saved_p|0x10u));
    assert(write_count==198 && values[196]==(uint8_t)(saved_p|0x10u) && values[197]==0x0e);
    TheronV1StartupPaletteEntry ps={0};
    uint8_t expected[32]; memcpy(expected,memory+0x6bf7,32);
    uint8_t old_x=cpu.x,old_y=cpu.y,old_sp=cpu.core.sp;
    write_count=0; memory[0xd615]^=1;
    assert(theron_v1_startup_palette_entry_step(&palette,&ps,&cpu,mpr,&bus)==THERON_START_PALETTE_INVALID);
    assert(!write_count && cpu.core.pc==0xd615); memory[0xd615]^=1;
    unsigned psteps=0;
    TheronV1StartupPaletteEntryResult pr;
    do {
        pr=theron_v1_startup_palette_entry_step(&palette,&ps,&cpu,mpr,&bus);
        assert(pr!=THERON_START_PALETTE_INVALID && ++psteps<20);
    } while(pr==THERON_START_PALETTE_STEP);
    assert(cpu.core.pc==(jp?0x4526:0x452c) && cpu.a==0x20);
    assert(cpu.x==old_x && cpu.y==old_y && cpu.core.sp==(uint8_t)(old_sp-2u));
    assert(write_count==44 && writes[3]==0x28bc && writes[34]==0x28db);
    assert(writes[35]==0x28be && writes[36]==0x28bf);
    expected[2]=expected[3]=0; assert(!memcmp(memory+0x28bc,expected,32));
    assert(memory[0x20d0]==0x28 && memory[0x20cf]==0xbc && memory[0x20d2]==1 &&
        memory[0x20d1]==0 && memory[0x20d3]==0x20);
    assert(values[42]==0xd6 && values[43]==0x36);
    TheronV1StartupWait state={0};
    TheronV1SceneClock wc={.timer_28b7=7};
    TheronV1VdcDisplayClock video={.device=&vdc};
    TheronV1SceneHostIrq host={0};
    TheronV1SceneWaitHardware hw={NULL,wait_advance,wait_last};
    uint16_t vector=0;
    uint8_t wp=cpu.core.p;
    memory[0x28b7]=7; wait_cycles=0; write_count=0;
    for(unsigned i=0;i<5;++i)
        assert(theron_v1_startup_wait_step(&ws,&state,&cpu,mpr,&bus,&wc,&video,&host,&hw,&vector)
            ==THERON_START_WAIT_STEP);
    assert(cpu.core.pc==(jp?0x452bu:0x4531u) && cpu.a==7 && wait_cycles==9);
    wc.timer_28b7=8; memory[0x28b7]=8;
    for(unsigned i=0;i<3;++i)
        assert(theron_v1_startup_wait_step(&ws,&state,&cpu,mpr,&bus,&wc,&video,&host,&hw,&vector)
            ==THERON_START_WAIT_STEP);
    assert(wait_cycles==16);
    assert(theron_v1_startup_wait_step(&ws,&state,&cpu,mpr,&bus,&wc,&video,&host,&hw,&vector)
        ==THERON_START_WAIT_RETURN);
    assert(cpu.core.pc==0xd637 && cpu.core.sp==old_sp && cpu.core.p==(uint8_t)(wp|0x10u));
    TheronV1StartupPaletteNext next_palette={0};
    /* Distinct live source bytes expose the TAI alternation. */
    memory[0x411d]=0x31; memory[0x411e]=0x72;
    uint8_t input[2]={memory[0x411d],memory[0x411e]};
    uint8_t nx=cpu.x,ny=cpu.y,na=cpu.a,ns_sp=cpu.core.sp;
    write_count=0; memory[0xd637]^=1;
    assert(theron_v1_startup_palette_next_step(&ns,&next_palette,&cpu,mpr,&bus)
        ==THERON_START_PNEXT_INVALID && !write_count);
    memory[0xd637]^=1;
    unsigned ns_steps=0;
    TheronV1StartupPaletteNextResult nr;
    do {
        nr=theron_v1_startup_palette_next_step(&ns,&next_palette,&cpu,mpr,&bus);
        assert(nr!=THERON_START_PNEXT_INVALID && ++ns_steps<7);
    } while(nr==THERON_START_PNEXT_STEP);
    assert(nr==THERON_START_PNEXT_WAIT && cpu.core.pc==(jp?0x4526:0x452c));
    assert(cpu.a==0x10 && cpu.x==nx && cpu.y==ny && cpu.core.sp==(uint8_t)(ns_sp-2u));
    assert(write_count==39 && values[0]==ny && values[1]==na && values[2]==nx);
    for(unsigned i=0;i<32;++i) {
        assert(writes[3+i]==0x28bcu+i && values[3+i]==input[i&1u]);
    }
    for(unsigned i=0;i<32;++i) assert(memory[0x28bc+i]==input[i&1u]);
    assert(memory[0x20d1]==0x20 && memory[0x20d3]==0x10);
    assert(values[37]==0xd6 && values[38]==0x48);
    write_count=0; wait_cycles=0;
    for(unsigned i=0;i<5;++i)
        assert(theron_v1_startup_wait_step(&ws,&state,&cpu,mpr,&bus,&wc,&video,&host,&hw,&vector)
            ==THERON_START_WAIT_STEP);
    wc.timer_28b7=9; memory[0x28b7]=9;
    for(unsigned i=0;i<3;++i)
        assert(theron_v1_startup_wait_step(&ws,&state,&cpu,mpr,&bus,&wc,&video,&host,&hw,&vector)
            ==THERON_START_WAIT_STEP);
    assert(theron_v1_startup_wait_step(&ws,&state,&cpu,mpr,&bus,&wc,&video,&host,&hw,&vector)
        ==THERON_START_WAIT_RETURN && cpu.core.pc==0xd649 && cpu.core.sp==ns_sp);
    TheronV1StartupFinish finish={0};
    memory[0x2926]=0xff; write_count=0;
    assert(theron_v1_startup_finish_step(&fs,&finish,&cpu,mpr,&bus)==THERON_START_FINISH_STEP);
    assert(cpu.core.pc==0xd64c && memory[0x2926]==0 && (cpu.core.p&0x82u)==2);
    uint8_t slo=(uint8_t)(cpu.core.sp+1u);
    memory[0x2100u|slo]^=1;
    assert(theron_v1_startup_finish_step(&fs,&finish,&cpu,mpr,&bus)==THERON_START_FINISH_INVALID);
    memory[0x2100u|slo]^=1;
    assert(theron_v1_startup_finish_step(&fs,&finish,&cpu,mpr,&bus)==THERON_START_FINISH_WRAPPER);
    assert(cpu.core.pc==(jp?0x4622u:0x4628u) && cpu.core.sp==(uint8_t)(ns_sp+2u) && mpr[6]==0x6d);
    write_count=0; uint8_t result_a=cpu.a, return_sp=cpu.core.sp;
    memory[cpu.core.pc]^=1;
    assert(theron_v1_startup_far_return_step(&far,next.saved_mpr6,&cpu,mpr,&bus)
        ==THERON_START_FRET_INVALID && !write_count);
    memory[cpu.core.pc]^=1;
    for(unsigned i=0;i<5;++i) {
        TheronV1StartupFarReturn r=theron_v1_startup_far_return_step(&far,next.saved_mpr6,&cpu,mpr,&bus);
        assert(r==(i==4?THERON_START_FRET_CALLER:THERON_START_FRET_STEP));
    }
    assert(cpu.core.pc==(jp?0x41e3u:0x41e6u) && cpu.a==result_a &&
        cpu.core.sp==(uint8_t)(return_sp+3u) && mpr[6]==next.saved_mpr6);
    assert(write_count==1 && writes[0]==0x20d8 && values[0]==result_a);
    /* A different live base must affect TAM; PLP restores the saved flags. */
    mpr[6]=0x6d; cpu.core.pc=jp?0x44e7u:0x44edu; cpu.core.sp=0xfdu; cpu.a=0x0e; cpu.core.p=0x05;
    memory[0x21fe]=0x14; memory[0x21ff]=0xd6; memory[0x2000]=0xf8;
    write_count=0; msteps=0;
    do {
        mr=theron_v1_startup_mapper_step(&mapper,&ms,&cpu,mpr,&bus);
        assert(mr!=THERON_START_MAPPER_INVALID && ++msteps<12);
    } while(mr==THERON_START_MAPPER_STEP);
    assert(cpu.core.pc==0xd615 && cpu.a==0x0e && cpu.core.p==0x15 && mpr[3]==6);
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
    puts("PASS: authenticated startup far wrapper restore");
    return 0;
}
