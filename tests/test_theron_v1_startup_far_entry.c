#include "theron_v1_startup_reference_far_frame.h"
#include "theron_v1_track02.h"
#include "theron_v1_startup_bat_return.h"
#include "theron_v1_startup_after_bat.h"
#include "theron_v1_startup_far_entry.h"
#include "theron_v1_startup_c7_prefix.h"
#include "theron_v1_startup_far_return.h"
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
static void check(const char *path,const char *md5,bool jp)
{
    const uint16_t callers[]={0x41a7,0x4159,jp?0x41de:0x41e1,
        jp?0x4200:0x4203,jp?0x420a:0x420d,0x4045,jp?0x5dd3:0x5dd5,
        jp?0xcbb5:0xcbc8,jp?0xcbbf:0xcbd2,jp?0xcbe6:0xcbf9,
        jp?0xcbed:0xcc00,jp?0x5d97:0x5d99,jp?0xcc09:0xcc1c,
        jp?0xcc10:0xcc23,jp?0xcc18:0xcc2b,0xcf2d,0xcf57,0xd304,0xd75e,
        jp?0x5d9d:0x5d9f,jp?0xd695:0xd6a8,jp?0x5d50:0x5d52};
    for (unsigned i=0;i<sizeof callers/sizeof callers[0];++i)
        assert(theron_v1_startup_far_entry_cycles(callers[i],jp)==7u);
    assert(theron_v1_startup_far_entry_cycles(0xffffu,jp)==0u);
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
    assert(scene_media_copy_user(raw,(size_t)len,md5,base+0x159u,memory+0x4159,5));
    assert(scene_media_copy_user(raw,(size_t)len,md5,
        base+2u*8192u+((jp?0xcbb5u:0xcbc8u)&8191u),memory+(jp?0xcbb5u:0xcbc8u),25));
    assert(scene_media_copy_user(raw,(size_t)len,md5,
        base+((jp?0x5d97u:0x5d99u)&8191u),memory+(jp?0x5d97u:0x5d99u),6));
    for(unsigned i=0;i<2;i++) {
        unsigned pc=i?(jp?0xcbedu:0xcc00u):(jp?0xcbe6u:0xcbf9u);
        assert(scene_media_copy_user(raw,(size_t)len,md5,
            base+2u*8192u+(pc&8191u),memory+pc,5));
    }
    for(unsigned i=0;i<3;i++) {
        const unsigned pcs[2][3]={{0xcc1c,0xcc23,0xcc2b},{0xcc09,0xcc10,0xcc18}};
        unsigned pc=pcs[jp][i];
        assert(scene_media_copy_user(raw,(size_t)len,md5,
            base+2u*8192u+(pc&8191u),memory+pc,5));
    }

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
    /* The later scene-table far call has a nested $413F caller. Its
     * trampoline adjusts the inline descriptor return from $415B to $415D. */
    cpu=(TheronV1SystemIrq1Cpu){.core={.pc=0x4159,.sp=0xfb,.p=0},.a=1,.x=2,.y=3};
    mpr[6]=0x6b;
    memory[0x21fc]=jp?0xe8:0xeb; memory[0x21fd]=0x41;
    memory[0x21fe]=0x3f; memory[0x21ff]=0x40;
    entry=(TheronV1StartupFarEntry){0}; write_count=0; far_steps=0;
    memory[0x415c]^=1;
    assert(theron_v1_startup_far_entry_step(&far,&entry,&cpu,mpr,&bus)==THERON_START_FAR_INVALID);
    assert(cpu.core.pc==0x4159 && cpu.core.sp==0xfb);
    memory[0x415c]^=1;
    do {
        route=theron_v1_startup_far_entry_step(&far,&entry,&cpu,mpr,&bus);
        assert(route!=THERON_START_FAR_INVALID && ++far_steps<50);
    } while(route==THERON_START_FAR_STEP);
    assert(cpu.core.pc==(jp?0xd9b5:0xd9f0) && mpr[6]==0x6d);
    uint8_t top=cpu.core.sp;
    assert(memory[0x2100u|(uint8_t)(top+1u)]==(jp?0x21:0x27));
    assert(memory[0x2100u|(uint8_t)(top+2u)]==0x46);
    assert(memory[0x2100u|(uint8_t)(top+4u)]==0x5d);
    assert(memory[0x2100u|(uint8_t)(top+5u)]==0x41);
    /* Supply only the callee's RTS to exercise the wrapper contract. */
    ++cpu.core.sp; uint16_t lo=memory[0x2100u|cpu.core.sp];
    ++cpu.core.sp; uint16_t hi=memory[0x2100u|cpu.core.sp];
    cpu.core.pc=(uint16_t)((lo|(hi<<8u))+1u);
    memory[0x2100u|(uint8_t)(cpu.core.sp+4u)]^=1;
    assert(theron_v1_startup_far_return_step(&far,0x6b,&cpu,mpr,&bus)==THERON_START_FRET_INVALID);
    memory[0x2100u|(uint8_t)(cpu.core.sp+4u)]^=1;
    TheronV1StartupFarReturn rr;
    do {
        rr=theron_v1_startup_far_return_step(&far,0x6b,&cpu,mpr,&bus);
        assert(rr!=THERON_START_FRET_INVALID);
    } while(rr==THERON_START_FRET_STEP);
    assert(cpu.core.pc==0x415e && cpu.core.sp==0xfb && mpr[6]==0x6b);
    /* Both nested far calls retain the RAM trampoline and outer bank frame.
     * The callee RTS is supplied here; all wrapper instructions run normally. */
    for (unsigned which=0;which<2;which++) {
        uint16_t caller=(uint16_t)((jp?0xcbb5u:0xcbc8u)+10u*which);
        const uint8_t frame[]={jp?0x77:0x7d,0x45,jp?0x21:0x27,0x46,0x69,
            jp?0x04:0x07,0x42,0x3f,0x40};
        memcpy(memory+0x21f7,frame,sizeof frame);
        cpu=(TheronV1SystemIrq1Cpu){.core={.pc=caller,.sp=0xf6,.p=0},.a=0x12,.x=0x34,.y=0x56};
        mpr[6]=0x6a; entry=(TheronV1StartupFarEntry){0}; write_count=0;
        for (unsigned i=0;i<sizeof frame;i++) {
            memory[0x21f7+i]^=1;
            assert(theron_v1_startup_far_entry_step(&far,&entry,&cpu,mpr,&bus)==THERON_START_FAR_INVALID);
            assert(cpu.core.pc==caller && cpu.core.sp==0xf6 && !write_count);
            memory[0x21f7+i]^=1;
        }
        mpr[6]=0x69;
        assert(theron_v1_startup_far_entry_step(&far,&entry,&cpu,mpr,&bus)==THERON_START_FAR_INVALID);
        mpr[6]=0x6a;
        far_steps=0;
        do {
            route=theron_v1_startup_far_entry_step(&far,&entry,&cpu,mpr,&bus);
            assert(route!=THERON_START_FAR_INVALID && ++far_steps<50);
        } while(route==THERON_START_FAR_STEP);
        assert(route==THERON_START_FAR_CALLEE && cpu.core.pc==(which?0xd4e4:0xd3d7)
            && mpr[6]==0x6c && cpu.core.sp==0xf1);
        ++cpu.core.sp; uint16_t rlo=memory[0x2100u|cpu.core.sp];
        ++cpu.core.sp; uint16_t rhi=memory[0x2100u|cpu.core.sp];
        cpu.core.pc=(uint16_t)((rlo|(rhi<<8u))+1u);
        assert(cpu.core.pc==(jp?0x4622:0x4628) && cpu.core.sp==0xf3);
        /* The frame below the saved mapper must remain guarded at return. */
        for (unsigned i=1;i<=12;i++) {
            memory[0x2100u|(uint8_t)(cpu.core.sp+i)]^=1;
            assert(theron_v1_startup_far_return_step(&far,0x6a,&cpu,mpr,&bus)==THERON_START_FRET_INVALID);
            memory[0x2100u|(uint8_t)(cpu.core.sp+i)]^=1;
        }
        do {
            rr=theron_v1_startup_far_return_step(&far,0x6a,&cpu,mpr,&bus);
            assert(rr!=THERON_START_FRET_INVALID);
        } while(rr==THERON_START_FRET_STEP);
        assert(cpu.core.pc==caller+5u && cpu.core.sp==0xf6 && mpr[6]==0x6a);
    }
    /* The later pair selects different banks. Both preserve the same
     * surrounding far frames and adjust the inline return by two bytes. */
    for (unsigned which=0;which<2;which++) {
        uint16_t caller=which?(jp?0xcbedu:0xcc00u):(jp?0xcbe6u:0xcbf9u);
        uint16_t target=which?0xd55fu:(jp?0xda6du:0xdb9fu);
        uint8_t bank=which?0x6cu:0x6du;
        const uint8_t frame[]={jp?0x77:0x7d,0x45,jp?0x21:0x27,0x46,0x69,
            jp?0x04:0x07,0x42,0x3f,0x40};
        memcpy(memory+0x21f7,frame,sizeof frame);
        cpu=(TheronV1SystemIrq1Cpu){.core={.pc=caller,.sp=0xf6,.p=0},
            .a=0x82,.x=0x12,.y=0x34};
        mpr[6]=0x6a; entry=(TheronV1StartupFarEntry){0}; write_count=0;
        memory[caller+4]^=1;
        assert(theron_v1_startup_far_entry_step(&far,&entry,&cpu,mpr,&bus)==THERON_START_FAR_INVALID);
        assert(cpu.core.pc==caller && cpu.core.sp==0xf6 && !write_count);
        memory[caller+4]^=1;
        far_steps=0;
        do {
            route=theron_v1_startup_far_entry_step(&far,&entry,&cpu,mpr,&bus);
            assert(route!=THERON_START_FAR_INVALID && ++far_steps<50);
        } while(route==THERON_START_FAR_STEP);
        assert(cpu.core.pc==target && mpr[6]==bank && cpu.core.sp==0xf1);
        ++cpu.core.sp; uint16_t lo=memory[0x2100u|cpu.core.sp];
        ++cpu.core.sp; uint16_t hi=memory[0x2100u|cpu.core.sp];
        cpu.core.pc=(uint16_t)((lo|(hi<<8u))+1u);
        assert(cpu.core.pc==(jp?0x4622u:0x4628u));
        for(unsigned i=1;i<=12;i++) {
            memory[0x2100u|(uint8_t)(cpu.core.sp+i)]^=1;
            assert(theron_v1_startup_far_return_step(&far,0x6a,&cpu,mpr,&bus)==THERON_START_FRET_INVALID);
            memory[0x2100u|(uint8_t)(cpu.core.sp+i)]^=1;
        }
        do {
            rr=theron_v1_startup_far_return_step(&far,0x6a,&cpu,mpr,&bus);
            assert(rr!=THERON_START_FRET_INVALID);
        } while(rr==THERON_START_FRET_STEP);
        assert(cpu.core.pc==caller+5u && cpu.core.sp==0xf6 && mpr[6]==0x6a);
    }
    /* The third selected gateway preserves the reference-exit frame. */
    {
        uint16_t caller=jp?0xce02u:0xce15u;
        uint8_t call[]={0x20,jp?0xdd:0xe3,0x45,0x02,0xaf};
        assert(scene_media_copy_user(raw,(size_t)len,md5,
            base+2u*8192u+(caller&8191u),memory+caller,sizeof call));
        assert(!memcmp(memory+caller,call,sizeof call));
        memcpy(memory+(jp?0xc7c6u:0xc7d4u),far.selected_next_target,sizeof far.selected_next_target);
        const uint8_t frame[]={jp?0x77:0x7d,0x45,jp?0xa9:0xbc,0xcc,
            jp?0x77:0x7d,0x45,jp?0x21:0x27,0x46,0x69,
            jp?0x04:0x07,0x42,0x3f,0x40};
        memcpy(memory+0x21f3,frame,sizeof frame);
        cpu=(TheronV1SystemIrq1Cpu){.core={.pc=caller,.sp=0xf2,.p=0},
            .a=1,.x=0,.y=2};
        memory[0x4036]=jp?0x4a:0x50;
        mpr[3]=0x74; mpr[6]=0x6a;
        entry=(TheronV1StartupFarEntry){0}; write_count=0;
        for(unsigned i=0;i<sizeof frame;i++) {
            memory[0x21f3u+i]^=1;
            assert(theron_v1_startup_far_entry_step(&far,&entry,&cpu,mpr,&bus)==THERON_START_FAR_INVALID);
            assert(cpu.core.pc==caller && cpu.core.sp==0xf2 && !write_count);
            memory[0x21f3u+i]^=1;
        }
        memory[caller+4]^=1;
        assert(theron_v1_startup_far_entry_step(&far,&entry,&cpu,mpr,&bus)==THERON_START_FAR_INVALID);
        memory[caller+4]^=1;
        far_steps=0;
        do {
            unsigned oldpc=cpu.core.pc;
            route=theron_v1_startup_far_entry_step(&far,&entry,&cpu,mpr,&bus);
            if(route==THERON_START_FAR_INVALID) fprintf(stderr,"selected far rejected jp=%d step=%u pc=%04x sp=%02x mpr6=%02x p=%02x\n",jp,far_steps,oldpc,cpu.core.sp,mpr[6],cpu.core.p);
            assert(route!=THERON_START_FAR_INVALID && ++far_steps<50);
        } while(route==THERON_START_FAR_STEP);
        assert(route==THERON_START_FAR_CALLEE && cpu.core.pc==0xcf02 &&
            cpu.core.sp==0xed && mpr[6]==0x6d);
        assert(theron_v1_startup_selected_cf02_callee(&bus,mpr,cpu.core.sp,jp));
        for(unsigned i=1;i<=18u;i++) {
            memory[0x2100u|(uint8_t)(cpu.core.sp+i)]^=1;
            assert(!theron_v1_startup_selected_cf02_callee(&bus,mpr,cpu.core.sp,jp));
            memory[0x2100u|(uint8_t)(cpu.core.sp+i)]^=1;
        }
        mpr[6]^=1;
        assert(!theron_v1_startup_selected_cf02_callee(&bus,mpr,cpu.core.sp,jp));
        mpr[6]^=1;
        ++cpu.core.sp; uint16_t lo=memory[0x2100u|cpu.core.sp];
        ++cpu.core.sp; uint16_t hi=memory[0x2100u|cpu.core.sp];
        cpu.core.pc=(uint16_t)((lo|(hi<<8u))+1u);
        assert(cpu.core.pc==(jp?0x4622:0x4628) && cpu.core.sp==0xef);
        for(unsigned i=1;i<=14u;i++) {
            memory[0x2100u|(uint8_t)(cpu.core.sp+i)]^=1;
            assert(theron_v1_startup_far_return_step(&far,0x6a,&cpu,mpr,&bus)==THERON_START_FRET_INVALID);
            memory[0x2100u|(uint8_t)(cpu.core.sp+i)]^=1;
        }
        do {
            rr=theron_v1_startup_far_return_step(&far,0x6a,&cpu,mpr,&bus);
            assert(rr!=THERON_START_FRET_INVALID);
        } while(rr==THERON_START_FRET_STEP);
        assert(cpu.core.pc==caller+5u && cpu.core.sp==0xf2 && mpr[6]==0x6a);
    }
    /* The next selected gateway preserves the reference-exit frame. */
    {
        uint16_t caller=jp?0xce07u:0xce1au;
        uint8_t call[]={0x20,jp?0xdd:0xe3,0x45,jp?0xc6:0xd4,0x67};
        assert(scene_media_copy_user(raw,(size_t)len,md5,
            base+2u*8192u+(caller&8191u),memory+caller,sizeof call));
        assert(!memcmp(memory+caller,call,sizeof call));
        memcpy(memory+(jp?0xc7c6u:0xc7d4u),far.selected_next_target,sizeof far.selected_next_target);
        const uint8_t frame[]={jp?0x77:0x7d,0x45,jp?0xa9:0xbc,0xcc,
            jp?0x77:0x7d,0x45,jp?0x21:0x27,0x46,0x69,
            jp?0x04:0x07,0x42,0x3f,0x40};
        memcpy(memory+0x21f3,frame,sizeof frame);
        cpu=(TheronV1SystemIrq1Cpu){.core={.pc=caller,.sp=0xf2,.p=0},
            .a=1,.x=0,.y=2};
        memory[0x4036]=jp?0x4a:0x50;
        mpr[3]=0x74; mpr[6]=0x6a;
        entry=(TheronV1StartupFarEntry){0}; write_count=0;
        for(unsigned i=0;i<sizeof frame;i++) {
            memory[0x21f3u+i]^=1;
            assert(theron_v1_startup_far_entry_step(&far,&entry,&cpu,mpr,&bus)==THERON_START_FAR_INVALID);
            assert(cpu.core.pc==caller && cpu.core.sp==0xf2 && !write_count);
            memory[0x21f3u+i]^=1;
        }
        memory[caller+4]^=1;
        assert(theron_v1_startup_far_entry_step(&far,&entry,&cpu,mpr,&bus)==THERON_START_FAR_INVALID);
        memory[caller+4]^=1;
        far_steps=0;
        do {
            unsigned oldpc=cpu.core.pc;
            route=theron_v1_startup_far_entry_step(&far,&entry,&cpu,mpr,&bus);
            if(route==THERON_START_FAR_INVALID) fprintf(stderr,"selected far rejected jp=%d step=%u pc=%04x sp=%02x mpr6=%02x p=%02x\n",jp,far_steps,oldpc,cpu.core.sp,mpr[6],cpu.core.p);
            assert(route!=THERON_START_FAR_INVALID && ++far_steps<50);
        } while(route==THERON_START_FAR_STEP);
        assert(route==THERON_START_FAR_CALLEE && cpu.core.pc==(jp?0xc7c6u:0xc7d4u) &&
            cpu.core.sp==0xed && mpr[6]==0x6b);
        ++cpu.core.sp; uint16_t lo=memory[0x2100u|cpu.core.sp];
        ++cpu.core.sp; uint16_t hi=memory[0x2100u|cpu.core.sp];
        cpu.core.pc=(uint16_t)((lo|(hi<<8u))+1u);
        assert(cpu.core.pc==(jp?0x4622:0x4628) && cpu.core.sp==0xef);
        for(unsigned i=1;i<=14u;i++) {
            memory[0x2100u|(uint8_t)(cpu.core.sp+i)]^=1;
            assert(theron_v1_startup_far_return_step(&far,0x6a,&cpu,mpr,&bus)==THERON_START_FRET_INVALID);
            memory[0x2100u|(uint8_t)(cpu.core.sp+i)]^=1;
        }
        do {
            rr=theron_v1_startup_far_return_step(&far,0x6a,&cpu,mpr,&bus);
            assert(rr!=THERON_START_FRET_INVALID);
        } while(rr==THERON_START_FRET_STEP);
        assert(cpu.core.pc==caller+5u && cpu.core.sp==0xf2 && mpr[6]==0x6a);
        /* The restored bank resumes with BRA over the alternate far call. */
        assert(scene_media_copy_user(raw,(size_t)len,md5,
            base+2u*8192u+((caller+5u)&8191u),memory+caller+5u,15u));
        TheronV1SystemIrq1Cpu before=cpu;
        for(unsigned i=0;i<15u;i++) {
            memory[caller+5u+i]^=1;
            assert(!theron_v1_startup_selected_next_resume(&far,&cpu,mpr,&bus));
            assert(cpu.core.pc==before.core.pc && cpu.core.sp==before.core.sp);
            memory[caller+5u+i]^=1;
        }
        for(unsigned i=0;i<13u;i++) {
            memory[0x21f3u+i]^=1;
            assert(!theron_v1_startup_selected_next_resume(&far,&cpu,mpr,&bus));
            memory[0x21f3u+i]^=1;
        }
        mpr[6]=0x6b;
        assert(!theron_v1_startup_selected_next_resume(&far,&cpu,mpr,&bus));
        mpr[6]=0x6a;
        assert(theron_v1_startup_selected_next_resume(&far,&cpu,mpr,&bus));
        assert(cpu.core.pc==(jp?0xce16u:0xce29u) && cpu.core.sp==0xf2 &&
            cpu.core.p==before.core.p && cpu.a==before.a && cpu.x==before.x &&
            cpu.y==before.y && mpr[6]==0x6a);
        uint16_t mapper=jp?0x5de6u:0x5de8u, target=cpu.core.pc;
        assert(scene_media_copy_user(raw,(size_t)len,md5,
            base+(mapper&8191u),memory+mapper,8u));
        unsigned cycles=0; write_count=0;
        memory[mapper+7]^=1u;
        assert(!theron_v1_startup_selected_mapper_step(&far,&cpu,mpr,&bus,&cycles));
        memory[mapper+7]^=1u;
        assert(theron_v1_startup_selected_mapper_step(&far,&cpu,mpr,&bus,&cycles) &&
            cycles==7u && cpu.core.pc==mapper && cpu.core.sp==0xf0u &&
            memory[0x21f1u]==(uint8_t)(target+2u) &&
            memory[0x21f2u]==(uint8_t)((target+2u)>>8u));
        memory[0x21f1]^=1u;
        assert(!theron_v1_startup_selected_mapper_step(&far,&cpu,mpr,&bus,&cycles));
        memory[0x21f1]^=1u;
        memory[0x2873]=0x55;
        assert(theron_v1_startup_selected_mapper_step(&far,&cpu,mpr,&bus,&cycles) &&
            cycles==5u && cpu.core.pc==mapper+3u && cpu.core.sp==0xf0u &&
            memory[0x2873]==0 && cpu.core.p==before.core.p);
    }
    /* Zero-selector call from the selected $6B:C7C6 body. */
    {
        uint16_t caller=jp?0xc7e5u:0xc7f3u;
        uint16_t target=jp?0x4927u:0x492du;
        assert(scene_media_copy_user(raw,(size_t)len,md5,
            base+3u*8192u+(caller&8191u),memory+caller,5));
        memcpy(memory+target,far.selected_zero_target,sizeof far.selected_zero_target);
        const uint8_t frame[]={jp?0x77:0x7d,0x45,jp?0x21:0x27,0x46,0x6a,
            jp?0x0b:0x1e,0xce,jp?0x77:0x7d,0x45,jp?0xa9:0xbc,0xcc,
            jp?0x77:0x7d,0x45,jp?0x21:0x27,0x46,0x69,
            jp?0x04:0x07,0x42,0x3f,0x40};
        memcpy(memory+0x21ec,frame,sizeof frame);
        cpu=(TheronV1SystemIrq1Cpu){.core={.pc=caller,.sp=0xeb,.p=1},
            .a=1,.x=0,.y=2};
        mpr[3]=0x74; mpr[6]=0x6b;
        entry=(TheronV1StartupFarEntry){0}; write_count=0;
        for(unsigned i=0;i<sizeof frame;i++) {
            memory[0x21ecu+i]^=1;
            assert(theron_v1_startup_far_entry_step(&far,&entry,&cpu,mpr,&bus)==THERON_START_FAR_INVALID);
            assert(cpu.core.pc==caller && cpu.core.sp==0xeb && !write_count);
            memory[0x21ecu+i]^=1;
        }
        memory[caller+4]^=1;
        assert(theron_v1_startup_far_entry_step(&far,&entry,&cpu,mpr,&bus)==THERON_START_FAR_INVALID);
        memory[caller+4]^=1;
        far_steps=0;
        do {
            route=theron_v1_startup_far_entry_step(&far,&entry,&cpu,mpr,&bus);
            if(route==THERON_START_FAR_INVALID) fprintf(stderr,"zero far rejected pc=%04x sp=%02x step=%u\n",cpu.core.pc,cpu.core.sp,far_steps);
            assert(route!=THERON_START_FAR_INVALID && ++far_steps<50);
        } while(route==THERON_START_FAR_STEP);
        assert(route==THERON_START_FAR_CALLEE && cpu.core.pc==target &&
            cpu.core.sp==0xe6 && mpr[6]==0x6b);
        ++cpu.core.sp; uint16_t lo=memory[0x2100u|cpu.core.sp];
        ++cpu.core.sp; uint16_t hi=memory[0x2100u|cpu.core.sp];
        cpu.core.pc=(uint16_t)((lo|(hi<<8u))+1u);
        assert(cpu.core.pc==(jp?0x4622:0x4628) && cpu.core.sp==0xe8);
        for(unsigned i=1;i<=23u;i++) {
            memory[0x2100u|(uint8_t)(cpu.core.sp+i)]^=1;
            assert(theron_v1_startup_far_return_step(&far,0x6b,&cpu,mpr,&bus)==THERON_START_FRET_INVALID);
            memory[0x2100u|(uint8_t)(cpu.core.sp+i)]^=1;
        }
        do {
            rr=theron_v1_startup_far_return_step(&far,0x6b,&cpu,mpr,&bus);
            assert(rr!=THERON_START_FRET_INVALID);
        } while(rr==THERON_START_FRET_STEP);
        assert(cpu.core.pc==caller+5u && cpu.core.sp==0xeb && mpr[6]==0x6b);
    }
    /* Selected $6B:C7C6 -> $68:4927 -> $6B:C7F5, with the
     * adjusted inline return and both reverse trampoline frames. */
    {
        TheronV1StartupC7PrefixSource prefix={0};
        assert(theron_v1_startup_c7_prefix_read(raw,(size_t)len,md5,&prefix));
        uint16_t caller=jp?0x4927u:0x492du, child=jp?0xc7f5u:0xc803u;
        uint16_t map=jp?0x44fbu:0x4501u;
        assert(scene_media_copy_user(raw,(size_t)len,md5,base+(caller&8191u),memory+caller,5));
        memcpy(memory+caller+5u,prefix.caller,sizeof prefix.caller);
        memcpy(memory+child,prefix.child,sizeof prefix.child);
        memcpy(memory+map,prefix.mapper,sizeof prefix.mapper);
        memcpy(memory+(jp?0xba4au:0xbacdu),prefix.direct,sizeof prefix.direct);
        memcpy(memory+(jp?0x5981u:0x5983u),prefix.helper,sizeof prefix.helper);
        assert(scene_media_copy_user(raw,(size_t)len,md5,base+((caller+15u)&8191u),
            memory+caller+15u,4));
        const uint8_t frame[]={jp?0x21:0x27,0x46,0x6b,jp?0xe9:0xf7,0xc7,
            jp?0x77:0x7d,0x45,jp?0x21:0x27,0x46,0x6a,jp?0x0b:0x1e,0xce,
            jp?0x77:0x7d,0x45,jp?0xa9:0xbc,0xcc,jp?0x77:0x7d,0x45,
            jp?0x21:0x27,0x46,0x69,jp?0x04:0x07,0x42,0x3f,0x40};
        for(unsigned pass=0;pass<2;pass++) {
            memcpy(memory+0x21e7,frame,sizeof frame);
            cpu=(TheronV1SystemIrq1Cpu){.core={.pc=caller,.sp=0xe6,.p=3},.a=1,.x=0,.y=2};
            mpr[2]=0x68; mpr[3]=0x74; mpr[5]=0x70; mpr[6]=0x6b;
            entry=(TheronV1StartupFarEntry){0}; write_count=0; memory[0x4036]=jp?0x4a:0x50;
            far_steps=0;
            do {
                route=theron_v1_startup_far_entry_step(&far,&entry,&cpu,mpr,&bus);
                assert(route!=THERON_START_FAR_INVALID && ++far_steps<50);
            } while(route==THERON_START_FAR_STEP);
            assert(route==THERON_START_FAR_CALLEE && cpu.core.pc==child &&
                cpu.core.sp==0xe1 && mpr[6]==0x6b);
            if (!pass) {
                unsigned cycles=0,steps=0;
                TheronV1StartupC7PrefixResult pr;
                do {
                    pr=theron_v1_startup_c7_prefix_step(&prefix,&bus,&cpu,mpr,&cycles);
                    if(pr==THERON_START_C7_INVALID) fprintf(stderr,"C7 prefix rejected pc=%04x sp=%02x step=%u\n",cpu.core.pc,cpu.core.sp,steps);
                    assert(pr!=THERON_START_C7_INVALID && cycles && ++steps<30);
                } while(pr==THERON_START_C7_STEP);
                assert(pr==THERON_START_C7_BITMAP && cpu.core.pc==(jp?0xb920:0xb9a3) &&
                    cpu.core.sp==0xdf && cpu.a==8 && cpu.y==8 && mpr[5]==0x70);
                assert(memory[0x21e0]==(jp?0x00:0x0e) && memory[0x21e1]==0xc8);
                assert(memory[0x2007]==8);
            } else {
                ++cpu.core.sp; uint16_t lo=memory[0x2100u|cpu.core.sp];
                ++cpu.core.sp; uint16_t hi=memory[0x2100u|cpu.core.sp];
                cpu.core.pc=(uint16_t)((lo|(hi<<8u))+1u);
                do {
                    rr=theron_v1_startup_far_return_step(&far,0x6b,&cpu,mpr,&bus);
                    if(rr==THERON_START_FRET_INVALID) {
                        fprintf(stderr,"child return reject pc=%04x sp=%02x mpr6=%02x stack=",cpu.core.pc,cpu.core.sp,mpr[6]);
                        for(unsigned k=1;k<=25;k++) fprintf(stderr,"%02x ",memory[0x2100u|(uint8_t)(cpu.core.sp+k)]);
                        fprintf(stderr,"\n");
                    }
                    assert(rr!=THERON_START_FRET_INVALID);
                } while(rr==THERON_START_FRET_STEP);
                assert(cpu.core.pc==caller+5u && cpu.core.sp==0xe6);
                unsigned cycles=0,steps=0;
                TheronV1StartupC7PrefixResult pr;
                do {
                    pr=theron_v1_startup_c7_prefix_step(&prefix,&bus,&cpu,mpr,&cycles);
                    assert(pr==THERON_START_C7_STEP && cycles && ++steps<20);
                } while(cpu.core.pc!=caller+12u);
                assert(cpu.core.sp==0xe6 && mpr[5]==0x70);
                memory[jp?0xba4au:0xbacdu]^=1;
                assert(theron_v1_startup_c7_prefix_step(&prefix,&bus,&cpu,mpr,&cycles)==THERON_START_C7_INVALID);
                assert(cpu.core.pc==caller+12u && cpu.core.sp==0xe6);
                memory[jp?0xba4au:0xbacdu]^=1;
                assert(theron_v1_startup_c7_prefix_step(&prefix,&bus,&cpu,mpr,&cycles)==THERON_START_C7_STEP);
                assert(cycles==7 && cpu.core.pc==(jp?0xba4au:0xbacdu) && cpu.core.sp==0xe4);
                assert(memory[0x21e5]==(jp?0x35:0x3b) && memory[0x21e6]==0x49);
                write_count=0;
                /* TII is owned by the clocked transfer engine. Check its
                 * handoff here; the mapped-bus test exercises its clocks. */
                assert(theron_v1_startup_c7_prefix_step(&prefix,&bus,&cpu,mpr,&cycles)==THERON_START_C7_INVALID);
                cpu.core.pc+=7;
                assert(theron_v1_startup_c7_prefix_step(&prefix,&bus,&cpu,mpr,&cycles)==THERON_START_C7_STEP);
                assert(cycles==4 && memory[0x20b7]==cpu.a);
                assert(theron_v1_startup_c7_prefix_step(&prefix,&bus,&cpu,mpr,&cycles)==THERON_START_C7_DIRECT);
                assert(cycles==7 && cpu.core.pc==(jp?0x5981u:0x5983u) && cpu.core.sp==0xe2);
                assert(memory[0x21e3]==(jp?0x55:0xd8) && memory[0x21e4]==0xba);
                memory[0x2001]=0x34; memory[0x2002]=0x12; write_count=0;
                do {
                    pr=theron_v1_startup_c7_prefix_step(&prefix,&bus,&cpu,mpr,&cycles);
                    assert(pr!=THERON_START_C7_INVALID && cycles && ++steps<60);
                } while(pr!=THERON_START_C7_INLINE);
                assert(cpu.core.pc==(jp?0xba56u:0xbad9u) && cpu.core.sp==0xe4);
                assert(memory[0x2001]==(jp?0x35:0x3b) && memory[0x2002]==0x49);
                assert(memory[0x2003]==(jp?0x56:0xd9) && memory[0x2004]==0xba);
                assert(memory[0x21e5]==0x34 && memory[0x21e6]==0x12);
            }
        }
        /* The outline terminator returns to the selected caller. Its
         * mapper changes MPR6 before the direct $C1DF call. */
        uint16_t post=jp?0x494bu:0x4951u, post_map=jp?0x4505u:0x450bu;
        memcpy(memory+post,prefix.post,sizeof prefix.post);
        memcpy(memory+post_map,prefix.post_mapper,sizeof prefix.post_mapper);
        memcpy(memory+0x21e7,frame,sizeof frame);
        memory[0x2000]=0x68;
        cpu=(TheronV1SystemIrq1Cpu){.core={.pc=post,.sp=0xe6,.p=2},.a=0};
        mpr[2]=0x68; mpr[5]=0x70; mpr[6]=0x6b;
        unsigned post_cycles=0;
        for (unsigned j=0;j<sizeof prefix.post;j++) {
            memory[post+j]^=1;
            assert(theron_v1_startup_c7_prefix_step(&prefix,&bus,&cpu,mpr,&post_cycles)==THERON_START_C7_INVALID);
            memory[post+j]^=1;
        }
        for (unsigned j=0;j<sizeof prefix.post_mapper;j++) {
            memory[post_map+j]^=1;
            assert(theron_v1_startup_c7_prefix_step(&prefix,&bus,&cpu,mpr,&post_cycles)==THERON_START_C7_INVALID);
            memory[post_map+j]^=1;
        }
        for (unsigned j=0;j<sizeof frame;j++) {
            memory[0x21e7+j]^=1;
            assert(theron_v1_startup_c7_prefix_step(&prefix,&bus,&cpu,mpr,&post_cycles)==THERON_START_C7_INVALID);
            memory[0x21e7+j]^=1;
        }
        const unsigned expected_cycles[]={2,7,3,3,2,4,5,4,4,7,7};
        for (unsigned j=0;j<sizeof expected_cycles/sizeof expected_cycles[0];j++) {
            TheronV1StartupC7PrefixResult result=theron_v1_startup_c7_prefix_step(
                &prefix,&bus,&cpu,mpr,&post_cycles);
            assert(result==(j==10?THERON_START_C7_SPRITE:THERON_START_C7_STEP));
            assert(post_cycles==expected_cycles[j]);
        }
        assert(cpu.core.pc==0xc1df && cpu.core.sp==0xe4 && cpu.a==1 && mpr[6]==0x69);
        assert(memory[0x21e5]==(jp?0x52:0x58) && memory[0x21e6]==0x49);
    }
    /* The selected slot's inline gateway has a saved Y and the
     * reference-exit frame below the caller. */
    {
        uint16_t caller=jp?0x5d8bu:0x5d8du;
        mpr[3]=0x75;
        memcpy(memory+0xca9a,far.slot_target,sizeof far.slot_target);
        assert(scene_media_copy_user(raw,(size_t)len,md5,
            base+(caller&8191u),memory+caller,6));
        const uint8_t frame[]={jp?0xbc:0xcf,0xcd,0x42,
            jp?0x77:0x7d,0x45,jp?0xa9:0xbc,0xcc,
            jp?0x77:0x7d,0x45,jp?0x21:0x27,0x46,0x69,
            jp?0x04:0x07,0x42,0x3f,0x40};
        for(unsigned i=0;i<sizeof frame;i++) memory[0x21f0u+i]=frame[i];
        cpu=(TheronV1SystemIrq1Cpu){.core={.pc=caller,.sp=0xef,.p=0},
            .a=0x12,.x=0x34,.y=0x56};
        mpr[6]=0x6a; entry=(TheronV1StartupFarEntry){0}; write_count=0;
        for(unsigned i=0;i<sizeof frame;i++) {
            if(i==2u) continue; /* saved Y is live data */
            memory[0x21f0u+i]^=1;
            assert(theron_v1_startup_far_entry_step(&far,&entry,&cpu,mpr,&bus)==THERON_START_FAR_INVALID);
            assert(cpu.core.pc==caller && cpu.core.sp==0xef && !write_count);
            memory[0x21f0u+i]^=1;
        }
        memory[caller+4]^=1;
        assert(theron_v1_startup_far_entry_step(&far,&entry,&cpu,mpr,&bus)==THERON_START_FAR_INVALID);
        memory[caller+4]^=1;
        far_steps=0;
        do {
            route=theron_v1_startup_far_entry_step(&far,&entry,&cpu,mpr,&bus);
            if(route==THERON_START_FAR_INVALID) fprintf(stderr,"slot far rejected pc=%04x sp=%02x mpr6=%02x step=%u\n",cpu.core.pc,cpu.core.sp,mpr[6],far_steps);
            assert(route!=THERON_START_FAR_INVALID && ++far_steps<50);
        } while(route==THERON_START_FAR_STEP);
        assert(route==THERON_START_FAR_CALLEE && cpu.core.pc==0xca9a &&
            cpu.core.sp==0xea && mpr[6]==0x6e);
        const uint8_t pushed[]={jp?0x21:0x27,0x46,0x6a,jp?0x8f:0x91,0x5d};
        assert(!memcmp(memory+0x21eb,pushed,sizeof pushed));
        ++cpu.core.sp; uint16_t lo=memory[0x2100u|cpu.core.sp];
        ++cpu.core.sp; uint16_t hi=memory[0x2100u|cpu.core.sp];
        cpu.core.pc=(uint16_t)((lo|(hi<<8u))+1u);
        assert(cpu.core.sp==0xec && cpu.core.pc==(jp?0x4622:0x4628));
        for(unsigned i=1;i<=19;i++) {
            if(i==6u) continue; /* saved Y */
            memory[0x2100u|(uint8_t)(cpu.core.sp+i)]^=1;
            assert(theron_v1_startup_far_return_step(&far,0x6a,&cpu,mpr,&bus)==THERON_START_FRET_INVALID);
            memory[0x2100u|(uint8_t)(cpu.core.sp+i)]^=1;
        }
        do {
            rr=theron_v1_startup_far_return_step(&far,0x6a,&cpu,mpr,&bus);
            assert(rr!=THERON_START_FRET_INVALID);
        } while(rr==THERON_START_FRET_STEP);
        assert(cpu.core.pc==caller+5u && cpu.core.sp==0xef && mpr[6]==0x6a);
    }
    /* $5D97/$5D99 is called by the $6C:D55F child. Its $6E
     * target has one additional trampoline frame below $D569. */
    {
        uint16_t caller=jp?0x5d97u:0x5d99u;
        const uint8_t frame[]={0x69,0xd5,jp?0x77:0x7d,0x45,
            jp?0x21:0x27,0x46,0x6a,jp?0xef:0x04,jp?0xcb:0xcc,
            jp?0x77:0x7d,0x45,jp?0x21:0x27,0x46,0x69,
            jp?0x04:0x07,0x42,0x3f,0x40};
        for(unsigned i=0;i<sizeof frame;i++) memory[0x2100u|(uint8_t)(0xf0u+i)]=frame[i];
        cpu=(TheronV1SystemIrq1Cpu){.core={.pc=caller,.sp=0xef,.p=0},
            .a=0x12,.x=0x34,.y=0x56};
        mpr[6]=0x6c; entry=(TheronV1StartupFarEntry){0}; write_count=0;
        for(unsigned i=0;i<sizeof frame;i++) {
            memory[0x2100u|(uint8_t)(0xf0u+i)]^=1;
            assert(theron_v1_startup_far_entry_step(&far,&entry,&cpu,mpr,&bus)==THERON_START_FAR_INVALID);
            assert(cpu.core.pc==caller && cpu.core.sp==0xef && !write_count);
            memory[0x2100u|(uint8_t)(0xf0u+i)]^=1;
        }
        mpr[6]=0x6a;
        assert(theron_v1_startup_far_entry_step(&far,&entry,&cpu,mpr,&bus)==THERON_START_FAR_INVALID);
        mpr[6]=0x6c; memory[caller+4]^=1;
        assert(theron_v1_startup_far_entry_step(&far,&entry,&cpu,mpr,&bus)==THERON_START_FAR_INVALID);
        memory[caller+4]^=1;
        far_steps=0;
        do {
            route=theron_v1_startup_far_entry_step(&far,&entry,&cpu,mpr,&bus);
            assert(route!=THERON_START_FAR_INVALID && ++far_steps<50);
        } while(route==THERON_START_FAR_STEP);
        assert(route==THERON_START_FAR_CALLEE && cpu.core.pc==0xddb3 &&
            cpu.core.sp==0xea && mpr[6]==0x6e);
        const uint8_t pushed[]={jp?0x21:0x27,0x46,0x6c,jp?0x9b:0x9d,0x5d};
        assert(!memcmp(memory+0x21eb,pushed,sizeof pushed));
        ++cpu.core.sp; uint16_t lo=memory[0x2100u|cpu.core.sp];
        ++cpu.core.sp; uint16_t hi=memory[0x2100u|cpu.core.sp];
        cpu.core.pc=(uint16_t)((lo|(hi<<8u))+1u);
        assert(cpu.core.pc==(jp?0x4622:0x4628) && cpu.core.sp==0xec);
        for(unsigned i=1;i<=21;i++) {
            memory[0x2100u|(uint8_t)(cpu.core.sp+i)]^=1;
            assert(theron_v1_startup_far_return_step(&far,0x6c,&cpu,mpr,&bus)==THERON_START_FRET_INVALID);
            memory[0x2100u|(uint8_t)(cpu.core.sp+i)]^=1;
        }
        do {
            rr=theron_v1_startup_far_return_step(&far,0x6c,&cpu,mpr,&bus);
            assert(rr!=THERON_START_FRET_INVALID);
        } while(rr==THERON_START_FRET_STEP);
        assert(cpu.core.pc==caller+5u && cpu.core.sp==0xef && mpr[6]==0x6c);
    }
    /* Both startup target calls use the $6A caller window. The
     * descriptor's high bits select $6D or $6B respectively. */
    for(unsigned which=0;which<3;which++) {
        const uint16_t callers[2][3]={{0xcc1c,0xcc23,0xcc2b},{0xcc09,0xcc10,0xcc18}};
        uint16_t caller=callers[jp][which];
        const uint8_t frame[]={jp?0x77:0x7d,0x45,jp?0x21:0x27,0x46,0x69,
            jp?0x04:0x07,0x42,0x3f,0x40};
        for(unsigned i=0;i<sizeof frame;i++)
            memory[0x2100u|(uint8_t)(0xf7u+i)]=frame[i];
        cpu=(TheronV1SystemIrq1Cpu){.core={.pc=caller,.sp=0xf6,.p=0},
            .a=0x82,.x=0x12,.y=0x34};
        mpr[6]=0x6a; entry=(TheronV1StartupFarEntry){0}; write_count=0;
        for(unsigned i=0;i<sizeof frame;i++) {
            memory[0x2100u|(uint8_t)(0xf7u+i)]^=1;
            assert(theron_v1_startup_far_entry_step(&far,&entry,&cpu,mpr,&bus)==THERON_START_FAR_INVALID);
            assert(cpu.core.pc==caller && cpu.core.sp==0xf6 && !write_count);
            memory[0x2100u|(uint8_t)(0xf7u+i)]^=1;
        }
        memory[caller+4]^=1;
        assert(theron_v1_startup_far_entry_step(&far,&entry,&cpu,mpr,&bus)==THERON_START_FAR_INVALID);
        memory[caller+4]^=1; far_steps=0;
        do {
            route=theron_v1_startup_far_entry_step(&far,&entry,&cpu,mpr,&bus);
            assert(route!=THERON_START_FAR_INVALID && ++far_steps<50);
        } while(route==THERON_START_FAR_STEP);
        assert(route==THERON_START_FAR_CALLEE && cpu.core.sp==0xf1);
        assert(cpu.core.pc==(which==2?(jp?0xcc77:0xcc85):which?(jp?0xcde0:0xcdee):0xcf02) && mpr[6]==(which?0x6b:0x6d));
        ++cpu.core.sp; uint16_t lo=memory[0x2100u|cpu.core.sp];
        ++cpu.core.sp; uint16_t hi=memory[0x2100u|cpu.core.sp];
        cpu.core.pc=(uint16_t)((lo|(hi<<8u))+1u);
        for(unsigned i=1;i<=12;i++) {
            memory[0x2100u|(uint8_t)(cpu.core.sp+i)]^=1;
            assert(theron_v1_startup_far_return_step(&far,0x6a,&cpu,mpr,&bus)==THERON_START_FRET_INVALID);
            memory[0x2100u|(uint8_t)(cpu.core.sp+i)]^=1;
        }
        do {
            rr=theron_v1_startup_far_return_step(&far,0x6a,&cpu,mpr,&bus);
            assert(rr!=THERON_START_FRET_INVALID);
        } while(rr==THERON_START_FRET_STEP);
        assert(cpu.core.pc==caller+5u && cpu.core.sp==0xf6 && mpr[6]==0x6a);
    }
    /* Command-selected far calls retain the complete slot frame. */
    for (unsigned kind=0;kind<2;kind++) {
        uint16_t caller=kind?0xc466u:0xc458u, target=kind?0xd07fu:0xdac3u;
        memset(memory,0,sizeof memory); memory[0x2000]=0x68;
        memory[0x4036]=jp?0x4a:0x50;
        memcpy(memory+caller,far.command_call[kind],5);
        memcpy(memory+target,far.command_target[kind],8);
        memcpy(memory+(jp?0x45dd:0x45e3),far.wrapper,sizeof far.wrapper);
        const uint8_t frame[]={jp?0x21:0x27,0x46,0x6a,jp?0x8f:0x91,0x5d,
            jp?0xbc:0xcf,0xcd,0x00,
            jp?0x77:0x7d,0x45,jp?0xa9:0xbc,0xcc,
            jp?0x77:0x7d,0x45,jp?0x21:0x27,0x46,0x69,
            jp?0x04:0x07,0x42,0x3f,0x40};
        memcpy(memory+0x21eb,frame,sizeof frame);
        cpu=(TheronV1SystemIrq1Cpu){.core={.pc=caller,.sp=0xe6,.p=0},
            .a=0x12,.x=0x34,.y=0x56};
        mpr[0]=0xff; mpr[1]=0xf8; mpr[2]=0x68; mpr[3]=0x75;
        mpr[6]=0x6e; mpr[7]=0; write_count=0; entry=(TheronV1StartupFarEntry){0};
        for (unsigned j=0;j<sizeof frame;j++) {
            if (j==7) continue; /* live stack bytes */
            memory[0x21ebu+j]^=1;
            assert(theron_v1_startup_far_entry_step(&far,&entry,&cpu,mpr,&bus)==THERON_START_FAR_INVALID);
            assert(cpu.core.pc==caller && cpu.core.sp==0xe6 && !write_count);
            memory[0x21ebu+j]^=1;
        }
        memory[caller+4]^=1;
        assert(theron_v1_startup_far_entry_step(&far,&entry,&cpu,mpr,&bus)==THERON_START_FAR_INVALID);
        memory[caller+4]^=1;
        unsigned n=0;
        do {
            route=theron_v1_startup_far_entry_step(&far,&entry,&cpu,mpr,&bus);
            assert(route!=THERON_START_FAR_INVALID && ++n<50);
        } while(route==THERON_START_FAR_STEP);
        assert(route==THERON_START_FAR_CALLEE && cpu.core.pc==target &&
            cpu.core.sp==0xe1 && mpr[6]==0x6f);
        ++cpu.core.sp; uint16_t lo=memory[0x2100u|cpu.core.sp];
        ++cpu.core.sp; uint16_t hi=memory[0x2100u|cpu.core.sp];
        cpu.core.pc=(uint16_t)((lo|(hi<<8u))+1u);
        assert(cpu.core.sp==0xe3 && cpu.core.pc==(jp?0x4622:0x4628));
        memory[0x21eb]^=1;
        assert(theron_v1_startup_far_return_step(&far,0x6e,&cpu,mpr,&bus)==THERON_START_FRET_INVALID);
        memory[0x21eb]^=1;
        TheronV1StartupFarReturn rr;
        do {
            rr=theron_v1_startup_far_return_step(&far,0x6e,&cpu,mpr,&bus);
            assert(rr!=THERON_START_FRET_INVALID);
        } while(rr==THERON_START_FRET_STEP);
        assert(cpu.core.pc==caller+5u && cpu.core.sp==0xe6 && mpr[6]==0x6e);
    }
    /* The nested glyph mapper calls the far gateway with a saved $6B
     * bank, while the glyph's own JSR frame remains below it. */
    {
        memset(memory,0,sizeof memory); memory[0x2000]=0x68;
        uint16_t caller=jp?0x5de9u:0x5debu, target=jp?0xda2cu:0xda67u;
        uint16_t glyph=jp?0xa4a8u:0xa32fu;
        assert(scene_media_copy_user(raw,(size_t)len,md5,
            base+((caller-3u)&8191u),memory+caller-3u,12));
        assert(scene_media_copy_user(raw,(size_t)len,md5,
            base+9u*8192u+((jp?0xa12cu:0xa11bu)&8191u),
            memory+(jp?0xa12cu:0xa11bu),3));
        assert(scene_media_copy_user(raw,(size_t)len,md5,
            base+9u*8192u+(glyph&8191u),memory+glyph,3));
        assert(scene_media_copy_user(raw,(size_t)len,md5,
            base+5u*8192u+(target&8191u),memory+target,8));
        memcpy(memory+(jp?0x45dd:0x45e3),far.wrapper,sizeof far.wrapper);
        uint16_t a=jp?0xa417:0xa293, g=jp?0xa12e:0xa11d;
        memory[0x21d8]=(uint8_t)a; memory[0x21d9]=(uint8_t)(a>>8);
        memory[0x21da]=(uint8_t)g; memory[0x21db]=(uint8_t)(g>>8);
        memory[0x21dc]=0x54; memory[0x21dd]=(uint8_t)(glyph+2u);
        memory[0x21de]=(uint8_t)((glyph+2u)>>8);
        cpu=(TheronV1SystemIrq1Cpu){.core={.pc=caller,.sp=0xd7,.p=0}};
        mpr[0]=0xff; mpr[1]=0xf8; mpr[2]=0x68; mpr[3]=0x74;
        mpr[5]=0x71; mpr[6]=0x6b; mpr[7]=0;
        write_count=0; entry=(TheronV1StartupFarEntry){0};
        memory[0x21da]^=1;
        assert(theron_v1_startup_far_entry_step(&far,&entry,&cpu,mpr,&bus)==THERON_START_FAR_INVALID);
        memory[0x21da]^=1;
        unsigned n=0;
        do {
            route=theron_v1_startup_far_entry_step(&far,&entry,&cpu,mpr,&bus);
            assert(route!=THERON_START_FAR_INVALID && ++n<50);
        } while(route==THERON_START_FAR_STEP);
        assert(cpu.core.pc==target && cpu.core.sp==0xd2 && mpr[6]==0x6d);
        ++cpu.core.sp; uint16_t lo=memory[0x2100u|cpu.core.sp];
        ++cpu.core.sp; uint16_t hi=memory[0x2100u|cpu.core.sp];
        cpu.core.pc=(uint16_t)((lo|(hi<<8u))+1u);
        assert(cpu.core.pc==(jp?0x4622:0x4628) && cpu.core.sp==0xd4);
        memory[0x21da]^=1;
        assert(theron_v1_startup_far_return_step(&far,0x6b,&cpu,mpr,&bus)==THERON_START_FRET_INVALID);
        memory[0x21da]^=1;
        TheronV1StartupFarReturn rr;
        do {
            rr=theron_v1_startup_far_return_step(&far,0x6b,&cpu,mpr,&bus);
            assert(rr!=THERON_START_FRET_INVALID);
        } while(rr==THERON_START_FRET_STEP);
        assert(cpu.core.pc==(jp?0x5dee:0x5df0) && cpu.core.sp==0xd7 && mpr[6]==0x6b);
    }
    /* The direct selected-slot mapper retains its own JSR above the
     * selected reference frame. The far wrapper must restore $6A. */
    {
        memset(memory,0,sizeof memory); memory[0x2000]=0x68;
        uint16_t caller=jp?0x5de9u:0x5debu, target=jp?0xda2cu:0xda67u;
        assert(scene_media_copy_user(raw,(size_t)len,md5,
            base+((caller-3u)&8191u),memory+caller-3u,12));
        assert(scene_media_copy_user(raw,(size_t)len,md5,
            base+5u*8192u+(target&8191u),memory+target,8));
        memcpy(memory+(jp?0x45dd:0x45e3),far.wrapper,sizeof far.wrapper);
        const uint8_t frame[]={jp?0x18:0x2b,0xce,jp?0x77:0x7d,0x45,
            jp?0xa9:0xbc,0xcc,jp?0x77:0x7d,0x45,jp?0x21:0x27,0x46,0x69,
            jp?0x04:0x07,0x42,0x3f,0x40};
        memcpy(memory+0x21f1,frame,sizeof frame); memory[0x4036]=jp?0x4a:0x50;
        cpu=(TheronV1SystemIrq1Cpu){.core={.pc=caller,.sp=0xf0,.p=0}};
        mpr[0]=0xff; mpr[1]=0xf8; mpr[2]=0x68; mpr[3]=0x6b;
        mpr[5]=0x70; mpr[6]=0x6a; mpr[7]=0;
        write_count=0; entry=(TheronV1StartupFarEntry){0};
        for(unsigned i=0;i<sizeof frame;i++) {
            memory[0x21f1u+i]^=1;
            assert(theron_v1_startup_far_entry_step(&far,&entry,&cpu,mpr,&bus)==THERON_START_FAR_INVALID);
            assert(cpu.core.pc==caller && cpu.core.sp==0xf0 && !write_count);
            memory[0x21f1u+i]^=1;
        }
        unsigned n=0;
        do {
            route=theron_v1_startup_far_entry_step(&far,&entry,&cpu,mpr,&bus);
            assert(route!=THERON_START_FAR_INVALID && ++n<50);
        } while(route==THERON_START_FAR_STEP);
        assert(cpu.core.pc==target && cpu.core.sp==0xeb && mpr[6]==0x6d);
        ++cpu.core.sp; uint16_t lo=memory[0x2100u|cpu.core.sp];
        ++cpu.core.sp; uint16_t hi=memory[0x2100u|cpu.core.sp];
        cpu.core.pc=(uint16_t)((lo|(hi<<8u))+1u);
        assert(cpu.core.pc==(jp?0x4622:0x4628) && cpu.core.sp==0xed);
        memory[0x21f1]^=1;
        assert(theron_v1_startup_far_return_step(&far,0x6a,&cpu,mpr,&bus)==THERON_START_FRET_INVALID);
        memory[0x21f1]^=1;
        TheronV1StartupFarReturn rr;
        do {
            rr=theron_v1_startup_far_return_step(&far,0x6a,&cpu,mpr,&bus);
            assert(rr!=THERON_START_FRET_INVALID);
        } while(rr==THERON_START_FRET_STEP);
        assert(cpu.core.pc==(jp?0x5deeu:0x5df0u) && cpu.core.sp==0xf0 && mpr[6]==0x6a);
    }
    /* The selected drawing call retains its command-table frame. */
    {
        memset(memory,0,sizeof memory); memory[0x2000]=0x68;
        assert(scene_media_copy_user(raw,(size_t)len,md5,
            base+7u*8192u+(0xd018u&8191u),memory+0xd018,5));
        assert(scene_media_copy_user(raw,(size_t)len,md5,
            base+6u*8192u+(0xce24u&8191u),memory+0xce24,8));
        memcpy(memory+(jp?0x45dd:0x45e3),far.wrapper,sizeof far.wrapper);
        memory[0x21dc]=jp?0x77:0x7d; memory[0x21dd]=0x45;
        memory[0x21de]=0xa9; memory[0x21df]=0xd0;
        cpu=(TheronV1SystemIrq1Cpu){.core={.pc=0xd018,.sp=0xdb,.p=0}};
        mpr[0]=0xff; mpr[1]=0xf8; mpr[2]=0x68; mpr[3]=0x74;
        mpr[6]=0x6f; mpr[7]=0; write_count=0; entry=(TheronV1StartupFarEntry){0};
        memory[0x21de]^=1;
        assert(theron_v1_startup_far_entry_step(&far,&entry,&cpu,mpr,&bus)==THERON_START_FAR_INVALID);
        memory[0x21de]^=1;
        unsigned n=0;
        do {
            route=theron_v1_startup_far_entry_step(&far,&entry,&cpu,mpr,&bus);
            assert(route!=THERON_START_FAR_INVALID && ++n<50);
        } while(route==THERON_START_FAR_STEP);
        assert(cpu.core.pc==0xce24 && cpu.core.sp==0xd6 && mpr[6]==0x6e);
        ++cpu.core.sp; uint16_t lo=memory[0x2100u|cpu.core.sp];
        ++cpu.core.sp; uint16_t hi=memory[0x2100u|cpu.core.sp];
        cpu.core.pc=(uint16_t)((lo|(hi<<8u))+1u);
        write_count=0;
        TheronV1StartupFarReturn rr;
        do {
            rr=theron_v1_startup_far_return_step(&far,0x6f,&cpu,mpr,&bus);
            assert(rr!=THERON_START_FRET_INVALID);
        } while(rr==THERON_START_FRET_STEP);
        assert(cpu.core.pc==0xd01d && cpu.core.sp==0xdb && mpr[6]==0x6f);
    }
    if (!jp) {
        /* $5D64 selects $6B:$712F through the real far wrapper.
         * The command's $D178 return remains below the trampoline. */
        memset(memory,0,sizeof memory); memory[0x2000]=0x68; memory[0x4036]=0x50;
        assert(scene_media_copy_user(raw,(size_t)len,md5,
            base+((0x5d64u)&8191u),memory+0x5d64,6));
        assert(scene_media_copy_user(raw,(size_t)len,md5,
            base+7u*8192u+(0xd176u&8191u),memory+0xd176,3));
        assert(scene_media_copy_user(raw,(size_t)len,md5,
            base+3u*8192u+(0x712fu&8191u),memory+0xd12f,8));
        memcpy(memory+0x45e3,far.wrapper,sizeof far.wrapper);
        const uint8_t first[]={0x66,0x5d,0x78,0xd1,0x7d,0x45,0x27,0x46,0x6e,0x78,0xc4};
        const uint8_t outer[]={0x27,0x46,0x6a,0x91,0x5d,0xcf,0xcd,0x7d,0x45,
            0xbc,0xcc,0x7d,0x45,0x27,0x46,0x69,0x07,0x42,0x3f,0x40};
        memcpy(memory+0x21dc,first,sizeof first);
        memcpy(memory+0x21eb,outer,sizeof outer);
        cpu=(TheronV1SystemIrq1Cpu){.core={.pc=0x5d64,.sp=0xdb,.p=0}};
        mpr[0]=0xff; mpr[1]=0xf8; mpr[2]=0x68; mpr[3]=0x74;
        mpr[6]=0x6f; mpr[7]=0; write_count=0; entry=(TheronV1StartupFarEntry){0};
        memory[0x21df]^=1;
        assert(theron_v1_startup_far_entry_step(&far,&entry,&cpu,mpr,&bus)==THERON_START_FAR_INVALID);
        memory[0x21df]^=1;
        memory[0xd177]^=1;
        assert(theron_v1_startup_far_entry_step(&far,&entry,&cpu,mpr,&bus)==THERON_START_FAR_INVALID);
        memory[0xd177]^=1;
        unsigned n=0;
        do {
            route=theron_v1_startup_far_entry_step(&far,&entry,&cpu,mpr,&bus);
            assert(route!=THERON_START_FAR_INVALID && ++n<50);
        } while(route==THERON_START_FAR_STEP);
        assert(cpu.core.pc==0xd12f && cpu.core.sp==0xd6 && mpr[6]==0x6b);
        assert(memory[0x21d7]==0x27 && memory[0x21d8]==0x46 &&
            memory[0x21d9]==0x6f && memory[0x21da]==0x68 &&
            memory[0x21db]==0x5d && memory[0x21dc]==0x66 &&
            memory[0x21dd]==0x5d && memory[0x21de]==0x78 && memory[0x21df]==0xd1);
    }
    if (!jp) {
        /* $D9CF is reached after the inline BAT helper, retaining its
         * $457D and $DAFB frames below the new far call. */
        memset(memory,0,sizeof memory); memory[0x2000]=0x68; memory[0x4036]=0x50;
        assert(scene_media_copy_user(raw,(size_t)len,md5,base+2u*8192u+
            (0xd9cfu&8191u),memory+0xd9cf,8));
        assert(scene_media_copy_user(raw,(size_t)len,md5,base+(0x4e31u&8191u),
            memory+0x4e31,8));
        memcpy(memory+0x45e3,far.wrapper,sizeof far.wrapper);
        const uint8_t frame[]={0x7d,0x45,0xfb,0xda,0x7d,0x45,0x6f,0xce,
            0x7d,0x45,0xbc,0xcc,0x7d,0x45,0x27,0x46,0x69,0x07,0x42,0x3f,0x40};
        memcpy(memory+0x21eb,frame,sizeof frame);
        cpu=(TheronV1SystemIrq1Cpu){.core={.pc=0xd9cf,.sp=0xea,.p=1}};
        mpr[0]=0xff; mpr[1]=0xf8; mpr[2]=0x68; mpr[3]=0x75;
        mpr[5]=0x70; mpr[6]=0x6a; mpr[7]=0; write_count=0;
        entry=(TheronV1StartupFarEntry){0};
        for(unsigned i=0;i<sizeof frame;i++) {
            memory[0x21eb+i]^=1;
            assert(theron_v1_startup_far_entry_step(&far,&entry,&cpu,mpr,&bus)==THERON_START_FAR_INVALID);
            memory[0x21eb+i]^=1;
        }
        memory[0xd9d2]^=1;
        assert(theron_v1_startup_far_entry_step(&far,&entry,&cpu,mpr,&bus)==THERON_START_FAR_INVALID);
        memory[0xd9d2]^=1;
        unsigned n=0;
        do {
            route=theron_v1_startup_far_entry_step(&far,&entry,&cpu,mpr,&bus);
            assert(route!=THERON_START_FAR_INVALID && ++n<50);
        } while(route==THERON_START_FAR_STEP);
        assert(route==THERON_START_FAR_CALLEE && cpu.core.pc==0x4e31 &&
            cpu.core.sp==0xe5 && mpr[6]==0x6a);
        assert(memory[0x21e6]==0x27 && memory[0x21e7]==0x46 &&
            memory[0x21e8]==0x6a && memory[0x21e9]==0xd3 && memory[0x21ea]==0xd9);
        /* Model only the callee RTS; execute the real restore instructions. */
        cpu.core.pc=0x4628; cpu.core.sp=0xe7; mpr[6]=0x69; write_count=0;
        TheronV1StartupFarReturn rr;
        do {
            rr=theron_v1_startup_far_return_step(&far,0x6a,&cpu,mpr,&bus);
            assert(rr!=THERON_START_FRET_INVALID && ++n<70);
        } while(rr==THERON_START_FRET_STEP);
        assert(cpu.core.pc==0xd9d4 && cpu.core.sp==0xea && mpr[6]==0x6a);
    }
    /* Direct US selected $DA35 invokes the $68:$4E31 direct target. */
    if (!jp) {
        assert(scene_media_copy_user(raw,(size_t)len,md5,base+2u*8192u+
            (0xda35u&8191u),memory+0xda35,5));
        assert(scene_media_copy_user(raw,(size_t)len,md5,base+2u*8192u+
            (0xce6du&8191u),memory+0xce6d,3));
        assert(scene_media_copy_user(raw,(size_t)len,md5,base+2u*8192u+
            (0xccbau&8191u),memory+0xccba,3));
        assert(scene_media_copy_user(raw,(size_t)len,md5,base+(0x4e31u&8191u),
            memory+0x4e31,8));
        const uint8_t frame[]={0x7d,0x45,0x6f,0xce,0x7d,0x45,0xbc,0xcc,
            0x7d,0x45,0x27,0x46,0x69,0x07,0x42,0x3f,0x40};
        memcpy(memory+0x21ef,frame,sizeof frame);
        cpu=(TheronV1SystemIrq1Cpu){.core={.pc=0xda35,.sp=0xee,.p=1}};
        mpr[0]=0xff; mpr[1]=0xf8; mpr[2]=0x68; mpr[3]=0x6b;
        mpr[5]=0x70; mpr[6]=0x6a; mpr[7]=0; write_count=0;
        entry=(TheronV1StartupFarEntry){0};
        for (unsigned i=0;i<sizeof frame;i++) {
            memory[0x21ef+i]^=1;
            assert(theron_v1_startup_far_entry_step(&far,&entry,&cpu,mpr,&bus)==THERON_START_FAR_INVALID);
            memory[0x21ef+i]^=1;
        }
        memory[0xda38]^=1;
        assert(theron_v1_startup_far_entry_step(&far,&entry,&cpu,mpr,&bus)==THERON_START_FAR_INVALID);
        memory[0xda38]^=1;
        unsigned n=0;
        do {
            route=theron_v1_startup_far_entry_step(&far,&entry,&cpu,mpr,&bus);
            assert(route!=THERON_START_FAR_INVALID && ++n<50);
        } while(route==THERON_START_FAR_STEP);
        assert(route==THERON_START_FAR_CALLEE && cpu.core.pc==0x4e31 &&
            mpr[6]==0x6a && cpu.core.sp==0xe9);
        assert(memory[0x21ea]==0x27 && memory[0x21eb]==0x46 &&
            memory[0x21ec]==0x6a && memory[0x21ed]==0x39 &&
            memory[0x21ee]==0xda && memory[0x20d4]==0x37 && memory[0x20d5]==0xda);
    }
    free(raw);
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
    puts("PASS: authenticated startup far-call stack and MPR");
    return 0;
}
