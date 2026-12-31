#include "theron_v1_startup_slot.h"
#include "theron_v1_startup_cf3a.h"
#include "theron_v1_native_game_command.h"
#include "theron_v1_native_loaded_entry.h"
#include "theron_v1_system_irq1_dispatch.h"
#include "theron_v1_scene_a097.h"
#include "theron_v1_native_bm_coordinator.h"
#include "theron_v1_scene_a000.h"
#include "theron_v1_syscard_bm_write.h"
#include "theron_v1_host_physical_pad.h"
#include "theron_v1_native_game_abi_power.h"
#include "theron_v1_native_game_timed.h"
#include "src/theron/theron_v1_native_scene_us_b0a8.h"
#include "src/theron/theron_v1_native_scene_us_b584.h"
#include "src/theron/theron_v1_native_scene_us_b00b.h"
#include "src/theron/theron_v1_native_scene_us_b0b0.h"
#include "src/theron/theron_v1_native_scene_us_b5cf.h"
#include "src/theron/theron_v1_native_scene_us_b651.h"
#include "src/theron/theron_v1_native_scene_us_b71e.h"
#include "src/theron/theron_v1_native_scene_us_b7f8.h"
#include "src/theron/theron_v1_native_scene_us_b82c.h"
#include "src/theron/theron_v1_native_scene_us_b851.h"
#include "src/theron/theron_v1_native_scene_us_b8aa.h"
#include "src/theron/theron_v1_native_scene_us_ac32.h"
#include "theron_v1_startup_sprite_target.h"
#include "src/theron/theron_v1_native_scene_us_render_clip.h"
#include "src/theron/theron_v1_native_scene_us_render_service.h"
#include "src/theron/theron_v1_native_scene_us_render_resume.h"
#include "theron_v1_native_game_entry_io.h"
#include "theron_v1_syscard_cd_exec.h"
#include "theron_v1_boot.h"
#include "theron_v1_track02.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static bool read_io(void *c,uint32_t a,uint8_t *v)
{ (void)c; if (a<0x1fe000u || a>0x1fffffu) return false; *v=0; return true; }
static bool write_io(void *c,uint32_t a,uint8_t v)
{ (void)c; (void)v; return a>=0x1fe800u && a<0x1ff000u; }
typedef struct { uint32_t address[8]; uint8_t value[8]; unsigned count; } UsActorVdcWrites;
static bool us_actor_vdc_write(void *context,uint32_t address,uint8_t value)
{
    UsActorVdcWrites *writes=context;
    if(!writes || writes->count>=8u || address<0x1fe000u || address>0x1fe003u) return false;
    writes->address[writes->count]=address;
    writes->value[writes->count++]=value;
    return true;
}
static bool projection_write_io(void *c,uint32_t a,uint8_t v)
{ (void)c; (void)v; return a==0x1ff807u; }
static bool sample_irq(void *context,uint8_t p,TheronV1CpuIrqSample *s)
{
    TheronV1SceneColdMappedBus *bus=context;
    uint8_t mask,status;
    if (!theron_v1_scene_cold_bus_read(bus,0x1402,&mask) ||
        !theron_v1_scene_cold_bus_read(bus,0x1403,&status)) return false;
    *s=(TheronV1CpuIrqSample){p,(uint8_t)(~mask&7u),(uint8_t)(status&7u)};
    return true;
}
static bool count_irq(void *context,uint8_t p,TheronV1CpuIrqSample *s)
{
    unsigned *count=context;
    ++*count;
    *s=(TheronV1CpuIrqSample){p,0,0};
    return true;
}
static bool speed(void *c,bool h) { (void)c; (void)h; return true; }
static bool speed_probe(void *c,bool high)
{
    unsigned *count=c;
    if (*count>=2 || high!=(*count==1)) return false;
    ++*count; return true;
}
static bool scan(void *c,TheronV1HostScanEvent e,unsigned l,int f)
{ (void)c; (void)e; (void)l; (void)f; return true; }
static uint8_t *load(const char *path,size_t *size)
{
    FILE *f=fopen(path,"rb"); assert(f && !fseek(f,0,SEEK_END));
    long n=ftell(f); assert(n>0 && !fseek(f,0,SEEK_SET));
    uint8_t *p=malloc((size_t)n); assert(p);
    assert(fread(p,1,(size_t)n,f)==(size_t)n); fclose(f);
    *size=(size_t)n; return p;
}
/* Project authenticated source bytes into the requested live CD RAM bank. */
static void project(TheronV1SceneColdMappedBus *bus,const uint8_t *track,size_t n,
    bool jp,bool iso,unsigned bank,uint16_t pc,size_t length,unsigned page)
{
    uint8_t saved=bus->mpr[page];
    bus->mpr[page]=(uint8_t)bank;
    size_t user=(jp?0x81800u:0x82000u)+(bank-0x68u)*8192u+(pc&8191u);
    for(size_t i=0;i<length;i++) {
        size_t u=user+i;
        size_t raw=iso ? u-(jp?224u:225u)*2048u : u/2048u*2352u+16u+u%2048u;
        assert(raw<n);
        assert(theron_v1_scene_cold_bus_write(bus,(uint16_t)(page*8192u+(pc&8191u)+i),track[raw]));
    }
    bus->mpr[page]=saved;
}
/* Exercise the paired US caller guards using bytes from the authenticated
 * Track 02. Only the live cursor, patched dispatch operand and negative
 * corruption cases are changed. */
static void check_us_bitfield_callers(TheronV1SceneColdMappedBus *bus,
    const uint8_t *track,size_t n,bool iso)
{
    static const struct { uint16_t outer, jsr; } cases[]={
        {0xa235,0xb5ad},{0xa23e,0xb67a},{0xa247,0xb745},
        {0xa250,0xb7f8},{0xa259,0xb851},{0xa262,0xb8aa}
    };
    enum { count=sizeof cases/sizeof cases[0] };
    uint8_t dispatch[count][2];
    assert(bus->mpr[5]==0x70);
    for(unsigned i=0;i<count;i++) {
        project(bus,track,n,false,iso,0x70,cases[i].outer,9,5);
        project(bus,track,n,false,iso,0x70,cases[i].jsr,3,5);
        assert(ub0_code(bus,cases[i].outer,(const uint8_t[]){0x20,0x6b,0xb0},3));
        assert(ub0_code(bus,cases[i].jsr,(const uint8_t[]){0x20,0x0b,0xb0},3));
        for(unsigned j=0;j<2;j++)
            assert(theron_v1_scene_cold_bus_read(bus,
                (uint16_t)(cases[i].outer+7u+j),&dispatch[i][j]));
    }
    for(unsigned i=0;i<count;i++) {
        uint16_t cursor=(uint16_t)(cases[i].jsr+2u);
        assert(theron_v1_scene_cold_bus_write(bus,0x21f6,(uint8_t)cursor));
        assert(theron_v1_scene_cold_bus_write(bus,0x21f7,(uint8_t)(cursor>>8)));
        for(unsigned j=0;j<count;j++) {
            for(unsigned k=0;k<2;k++)
                assert(theron_v1_scene_cold_bus_write(bus,(uint16_t)(0xb0a9u+k),dispatch[j][k]));
            /* The first caller has no dispatcher operand constraint. */
            assert(ub_us_bitfield_caller(bus)==(i==0 || i==j));
        }
        for(unsigned k=0;k<2;k++)
            assert(theron_v1_scene_cold_bus_write(bus,(uint16_t)(0xb0a9u+k),dispatch[i][k]));
        uint16_t addresses[]={0x21f6,0x21f7,cases[i].jsr,
            (uint16_t)(cases[i].jsr+1u),(uint16_t)(cases[i].jsr+2u),0xb0a9,0xb0aa};
        unsigned limit=i==0?5u:7u;
        for(unsigned k=0;k<limit;k++) {
            uint8_t original;
            assert(theron_v1_scene_cold_bus_read(bus,addresses[k],&original));
            assert(theron_v1_scene_cold_bus_write(bus,addresses[k],(uint8_t)(original^1u)));
            assert(!ub_us_bitfield_caller(bus));
            assert(theron_v1_scene_cold_bus_write(bus,addresses[k],original));
            assert(ub_us_bitfield_caller(bus));
        }
    }
}

/* Check the two live mapper states against the original JP code. The
 * cursor and patched trampoline are runtime values. */
static void check_jp_db_callers(TheronV1SceneColdMappedBus *bus,
    const uint8_t *track,size_t n,bool iso)
{
    static const struct { uint16_t outer, target; } cases[]={
        {0xa242,0xb775},{0xa24b,0xb7ce}
    };
    static const uint8_t frame[]={0x21,0x46,0x69,0x97,0xaf,0,0,
        0x27,0xb0,0,0,0x29,0x42,0x76,0x40};
    memcpy(bus->mpr,(const uint8_t[]){0xff,0xf8,0x68,0x74,0x7a,0x70,0x6f,0},8);
    project(bus,track,n,true,iso,0x68,0x44e7,10,2);
    project(bus,track,n,true,iso,0x70,0xaf88,14,5);
    project(bus,track,n,true,iso,0x70,0xb025,8,5);
    for(unsigned i=0;i<2;i++) {
        project(bus,track,n,true,iso,0x70,cases[i].outer,9,5);
        project(bus,track,n,true,iso,0x70,cases[i].target,5,5);
        assert(jb29_code(bus,cases[i].outer,(const uint8_t[]){0x20,0xe8,0xaf},3));
        assert(jb29_code(bus,cases[i].target,(const uint8_t[]){0x20,0x88,0xaf,0xf0,7},5));
    }
    for(unsigned i=0;i<2;i++) {
        uint16_t cursor=(uint16_t)(cases[i].target+2u);
        for(unsigned k=0;k<sizeof frame;k++)
            assert(theron_v1_scene_cold_bus_write(bus,(uint16_t)(0x21f1u+k),
                k==5?(uint8_t)cursor:k==6?(uint8_t)(cursor>>8):frame[k]));
        for(unsigned j=0;j<2;j++) {
            assert(theron_v1_scene_cold_bus_write(bus,0xb026,(uint8_t)cases[j].target));
            assert(theron_v1_scene_cold_bus_write(bus,0xb027,(uint8_t)(cases[j].target>>8)));
            for(unsigned bank=0;bank<2;bank++) {
                bus->mpr[3]=bank?0x79:0x74;
                assert(jbdb_frame(bus)==(i==j));
            }
        }
        assert(theron_v1_scene_cold_bus_write(bus,0xb026,(uint8_t)cases[i].target));
        assert(theron_v1_scene_cold_bus_write(bus,0xb027,(uint8_t)(cases[i].target>>8)));
        uint16_t spans[]={0x21f1,0xa242,0xb025,cases[i].target,0xaf88,0x44e7};
        size_t lengths[]={15,9,8,5,14,10};
        spans[1]=cases[i].outer;
        for(unsigned span=0;span<sizeof spans/sizeof spans[0];span++)
            for(unsigned k=0;k<lengths[span];k++) {
                uint16_t a=(uint16_t)(spans[span]+k);
                uint8_t v;
                assert(theron_v1_scene_cold_bus_read(bus,a,&v));
                assert(theron_v1_scene_cold_bus_write(bus,a,(uint8_t)(v^1u)));
                assert(!jbdb_frame(bus));
                assert(theron_v1_scene_cold_bus_write(bus,a,v));
                assert(jbdb_frame(bus));
            }
        bus->mpr[3]=0x78; assert(!jbdb_frame(bus)); bus->mpr[3]=0x79;
    }
}

/* Project a particular original dungeon's CD bank for the timed far-call
 * test. The CPU/frame below is a controlled caller fixture, not a save. */
static void far_project(TheronV1SceneColdMappedBus *bus,const uint8_t *track,
    size_t n,bool jp,bool iso,unsigned dungeon,unsigned bank,uint16_t pc,
    size_t length,unsigned page)
{
    uint8_t saved=bus->mpr[page];
    bus->mpr[page]=(uint8_t)bank;
    size_t user=(jp?0x81800u:0x82000u)+dungeon*128u*2048u+
        (bank-0x68u)*8192u+(pc&8191u);
    for(size_t i=0;i<length;i++) {
        size_t u=user+i;
        size_t raw=iso?u-(jp?224u:225u)*2048u:u/2048u*2352u+16u+u%2048u;
        assert(raw<n);
        assert(theron_v1_scene_cold_bus_write(bus,
            (uint16_t)(page*8192u+(pc&8191u)+i),track[raw]));
    }
    bus->mpr[page]=saved;
}
typedef struct { unsigned samples; bool irq; } FarIrqProbe;
static bool far_irq_probe(void *context,uint8_t p,TheronV1CpuIrqSample *sample)
{
    FarIrqProbe *probe=context;
    ++probe->samples;
    *sample=(TheronV1CpuIrqSample){p,probe->irq?1u:0u,probe->irq?1u:0u};
    return true;
}
static void far_mix(TheronV1AdpcmSchedule *audio)
{
    int16_t stereo[THERON_V1_ADPCM_MIX_MAX*2];
    while(audio->pending) assert(theron_v1_adpcm_schedule_mix(audio,stereo,THERON_V1_ADPCM_MIX_MAX));
}
static void far_near_frame(TheronV1ColdStage2Timed *timed)
{
    TheronV1HostLineClock *line=timed->audio->line;
    unsigned limit=(*line->vce_control&4u)?263u:262u;
    unsigned count=0;
    while(line->display->scan.line!=limit-1u) {
        assert(++count<=limit);
        uint64_t used=0, ticks=THERON_MASTER_TICKS_PER_LINE-line->master.phase;
        TheronV1HostAudioClockResult r=theron_v1_host_audio_clock_advance(
            timed->audio,ticks,1,&used);
        assert(used==ticks);
        if(r==THERON_V1_CLOCK_BRIDGE_FRAME)
            assert(theron_v1_cold_stage2_timed_next_frame(timed));
        else assert(r==THERON_V1_CLOCK_BRIDGE_ADVANCED);
        far_mix(timed->audio->audio);
    }
    uint64_t used=0, ticks=1355u-line->master.phase;
    assert(theron_v1_host_audio_clock_advance(timed->audio,ticks,1,&used)==
        THERON_V1_CLOCK_BRIDGE_ADVANCED && used==ticks);
    far_mix(timed->audio->audio);
}
static void check_loaded_far_timed(TheronV1ColdStage2Timed *timed,
    TheronV1SceneColdHost *host,const uint8_t *track,size_t n,bool jp,bool iso)
{
    TheronV1SceneColdMappedBus *bus=&host->bus;
    for(unsigned variant=0;variant<2;variant++) for(unsigned which=0;which<2;which++)
    for(unsigned waitcase=0;waitcase<(which?2u:1u);waitcase++)
    for(unsigned tablezero=0;tablezero<(waitcase?2u:1u);tablezero++) {
        unsigned dungeon=variant?(jp?6u:2u):0u;
        far_project(bus,track,n,jp,iso,dungeon,0x68,0x4200,0x430,2);
        far_project(bus,track,n,jp,iso,dungeon,0x6a,jp?0xcbbau:0xcbcdu,128,6);
        far_project(bus,track,n,jp,iso,dungeon,0x68,0x4036,1,2);
        far_project(bus,track,n,jp,iso,dungeon,0x68,
            jp?(variant?0x4529:0x4526):0x452c,12,2);
        far_project(bus,track,n,jp,iso,dungeon,0x68,
            jp?(variant?0x5d53:0x5d50):0x5d52,6,2);
        far_project(bus,track,n,jp,iso,dungeon,0x6a,jp?0xd9fb:0xda0e,44,6);
        far_project(bus,track,n,jp,iso,dungeon,0x68,
            jp?(variant?0x5b9a:0x5b97):0x5b99,12,2);
        far_project(bus,track,n,jp,iso,dungeon,0x68,
            jp?(variant?0x5ba6:0x5ba3):0x5ba5,7,2);
        far_project(bus,track,n,jp,iso,dungeon,0x68,
            jp?(variant?0x4e2f:0x4e2c):0x4e31,90,2);
        far_project(bus,track,n,jp,iso,dungeon,0x68,
            jp?(variant?0x48ab:0x48a8):0x48ae,8,2);
        far_project(bus,track,n,jp,iso,dungeon,0x70,jp?0xb920:0xb9a3,38,5);
        far_project(bus,track,n,jp,iso,dungeon,0x70,jp?0xb985:0xba08,12,5);
        far_project(bus,track,n,jp,iso,dungeon,0x70,jp?0xb8c3:0xb946,28,5);
        far_project(bus,track,n,jp,iso,dungeon,0x70,jp?0xb8df:0xb962,65,5);
        far_project(bus,track,n,jp,iso,dungeon,0x70,jp?0xb946:0xb9c9,2,5);
        far_project(bus,track,n,jp,iso,dungeon,0x68,
            jp?(variant?0x4845:0x4842):0x4848,256,2);
        far_project(bus,track,n,jp,iso,dungeon,0x68,
            jp?(variant?0x5984:0x5981):0x5983,34,2);
        far_project(bus,track,n,jp,iso,dungeon,0x6d,0xcf02,48,6);
        far_project(bus,track,n,jp,iso,dungeon,0x6b,jp?0xcde0:0xcdee,55,6);
        far_project(bus,track,n,jp,iso,dungeon,0x6b,jp?0xcc77:0xcc85,40,6);
        far_project(bus,track,n,jp,iso,dungeon,0x68,
            jp?(variant?0x453d:0x453a):0x4540,62,2);
        bus->mpr[0]=0xff; bus->mpr[1]=0xf8; bus->mpr[2]=0x68;
        bus->mpr[3]=0x69; bus->mpr[6]=0x6a; bus->mpr[7]=0;
        assert(theron_v1_scene_cold_bus_write(bus,0x2000,0x68));
        assert(theron_v1_scene_cold_bus_write(bus,0x4036,jp?0x4a:0x50));
        const uint8_t outer[]={jp?0x77:0x7d,0x45,jp?(variant?0x24:0x21):0x27,
            0x46,0x69,jp?0x04:0x07,0x42,0x3f,0x40};
        for(unsigned j=0;j<sizeof outer;j++)
            assert(theron_v1_scene_cold_bus_write(bus,(uint16_t)(0x21f7u+j),outer[j]));
        host->cpu=(TheronV1ColdCpu){.pc=(uint16_t)((jp?0xcc09u:0xcc1cu)+7u*which),
            .sp=0xf6,.p=0,.a=0x5a,.x=0x34,.y=0x21};
        TheronV1NativeGameTimed game;
        FarIrqProbe probe={.irq=true};
        assert(theron_v1_native_game_timed_bind(&game,timed,far_irq_probe,&probe,0));
        far_near_frame(timed);
        uint64_t start=timed->audio->line->master.elapsed_master;
        TheronV1ColdCpu original=host->cpu;
        uint16_t vector=0;
        assert(theron_v1_native_game_timed_step(&game,THERON_CPU_CLOCK_HIGH,8,&vector)==
            THERON_NATIVE_GAME_TIMED_IRQ_OTHER && vector==0xfff6);
        assert(!memcmp(&host->cpu,&original,sizeof original) &&
            timed->audio->line->master.elapsed_master==start && !game.loaded_far.active);
        probe.irq=false;
        /* Insufficient line budget must reject before the JSR or stack writes. */
        TheronV1NativeGameTimed rejected=game;
        assert(theron_v1_native_game_timed_step(&rejected,THERON_CPU_CLOCK_HIGH,0,&vector)==
            THERON_NATIVE_GAME_TIMED_FAILED);
        assert(!memcmp(&host->cpu,&original,sizeof original) &&
            timed->audio->line->master.elapsed_master==start && !rejected.loaded_far.active);
        unsigned samples=probe.samples;
        assert(theron_v1_native_game_timed_step(&game,THERON_CPU_CLOCK_HIGH,8,&vector)==
            THERON_NATIVE_GAME_TIMED_FRAME);
        uint16_t wrapper=jp?(variant?0x45e0u:0x45ddu):0x45e3u;
        assert(host->cpu.pc==wrapper && host->cpu.sp==0xf4 &&
            game.loaded_far.active && timed->pending_master>0 && probe.samples==samples+1);
        assert(theron_v1_cold_stage2_timed_next_frame(timed));
        assert(theron_v1_native_game_timed_step(&game,THERON_CPU_CLOCK_HIGH,8,&vector)==
            THERON_NATIVE_GAME_TIMED_STEP);
        assert(host->cpu.pc==wrapper && !timed->pending_master &&
            timed->audio->line->master.elapsed_master==start+21 &&
            probe.samples==samples+1);
        far_mix(timed->audio->audio);
        unsigned cycles=7;
        for(unsigned steps=0;game.loaded_far.active && steps<100;steps++) {
            uint16_t canonical=(uint16_t)(host->cpu.pc-wrapper+(jp?0x45ddu:0x45e3u));
            unsigned c=theron_v1_startup_far_entry_cycles_p(canonical,jp,host->cpu.p);
            assert(c); cycles+=c;
            TheronV1NativeGameTimedResult r=theron_v1_native_game_timed_step(
                &game,THERON_CPU_CLOCK_HIGH,8,&vector);
            assert(r==THERON_NATIVE_GAME_TIMED_STEP);
            far_mix(timed->audio->audio);
        }
        assert(!game.loaded_far.active && host->cpu.sp==0xf1);
        assert(host->cpu.pc==(which?(jp?0xcde0u:0xcdeeu):0xcf02u));
        assert(bus->mpr[6]==(which?0x6bu:0x6du));
        assert(timed->audio->line->master.elapsed_master==start+cycles*3u);
        /* The first callee enters its original helper. The second callee
         * follows the authentic zero-slot branch back through the wrapper. */
        assert(game.loaded_callee==(which?2u:1u));
        if(!which) {
            uint8_t saved;
            assert(theron_v1_scene_cold_bus_read(bus,0x21f9,&saved));
            assert(theron_v1_scene_cold_bus_write(bus,0x21f9,(uint8_t)(saved^1u)));
            TheronV1NativeGameTimed rejected=game;
            assert(theron_v1_native_game_timed_step(&rejected,THERON_CPU_CLOCK_HIGH,8,&vector)==
                THERON_NATIVE_GAME_TIMED_FAILED);
            assert(theron_v1_scene_cold_bus_write(bus,0x21f9,saved));
            TheronV1NativeGameTimedResult cr=theron_v1_native_game_timed_step(
                &game,THERON_CPU_CLOCK_HIGH,8,&vector);
            if(cr!=THERON_NATIVE_GAME_TIMED_STEP)
                fprintf(stderr,"first fail jp=%d variant=%u pc=%04x sp=%02x result=%d\n",
                    jp,variant,host->cpu.pc,host->cpu.sp,cr);
            assert(cr==THERON_NATIVE_GAME_TIMED_STEP);
            assert(host->cpu.pc==(jp?(variant?0x453d:0x453a):0x4540) && host->cpu.sp==0xef);
        } else if(waitcase) {
            assert(theron_v1_scene_cold_bus_write(bus,jp?0x2e1c:0x2e1d,1));
            assert(theron_v1_scene_cold_bus_write(bus,0x2922,0));
            assert(theron_v1_scene_cold_bus_write(bus,0x2925,0));
            assert(theron_v1_scene_cold_bus_write(bus,0x28b7,0x37));
            uint64_t before=timed->audio->line->master.elapsed_master;
            static const unsigned clocks[]={5,2,7,7,7};
            for(unsigned k=0;k<5;k++) {
                assert(theron_v1_native_game_timed_step(&game,THERON_CPU_CLOCK_HIGH,8,&vector)
                    ==THERON_NATIVE_GAME_TIMED_STEP);
                far_mix(timed->audio->audio);
            }
            unsigned sum=0; for(unsigned k=0;k<5;k++) sum+=clocks[k];
            uint16_t wait=jp?(variant?0x4529:0x4526):0x452c;
            assert(host->cpu.pc==wait && host->cpu.sp==0xef);
            assert(timed->audio->line->master.elapsed_master==before+sum*3u);
            /* PHP, CLI, LDA, CMP, BEQ. The unchanged value loops. */
            static const unsigned wc[]={3,2,5,5,4,5,2,4,7};
            before=timed->audio->line->master.elapsed_master;
            sum=0;
            for(unsigned k=0;k<9;k++) {
                if(k==5) {
                    assert(host->cpu.pc==wait+5u);
                    assert(theron_v1_scene_cold_bus_write(bus,0x28b7,0x38));
                }
                if(k==2) {
                    TheronV1ColdCpu interrupted=host->cpu;
                    uint64_t clock=timed->audio->line->master.elapsed_master;
                    probe.irq=true;
                    assert(theron_v1_native_game_timed_step(&game,THERON_CPU_CLOCK_HIGH,8,&vector)
                        ==THERON_NATIVE_GAME_TIMED_IRQ_OTHER && vector==0xfff6u);
                    assert(!memcmp(&interrupted,&host->cpu,sizeof interrupted) &&
                        timed->audio->line->master.elapsed_master==clock);
                    probe.irq=false;
                    uint8_t saved;
                    assert(theron_v1_scene_cold_bus_read(bus,0x21f0,&saved));
                    assert(theron_v1_scene_cold_bus_write(bus,0x21f0,(uint8_t)(saved^1u)));
                    TheronV1NativeGameTimed rejected=game;
                    assert(theron_v1_native_game_timed_step(&rejected,THERON_CPU_CLOCK_HIGH,8,&vector)
                        ==THERON_NATIVE_GAME_TIMED_FAILED);
                    assert(theron_v1_scene_cold_bus_write(bus,0x21f0,saved));
                }
                TheronV1NativeGameTimedResult rr=theron_v1_native_game_timed_step(
                    &game,THERON_CPU_CLOCK_HIGH,8,&vector);
                if(rr!=THERON_NATIVE_GAME_TIMED_STEP)
                    fprintf(stderr,"wait fail jp=%d v=%u k=%u pc=%04x sp=%02x p=%02x rr=%d\n",
                        jp,variant,k,host->cpu.pc,host->cpu.sp,host->cpu.p,rr);
                assert(rr==THERON_NATIVE_GAME_TIMED_STEP);
                sum+=wc[k]; far_mix(timed->audio->audio);
            }
            assert(host->cpu.pc==(jp?0xcdeeu:0xcdfcu) && host->cpu.sp==0xf1);
            assert(timed->audio->line->master.elapsed_master==before+sum*3u);
            assert(theron_v1_scene_cold_bus_write(bus,jp?0x296f:0x2970,0));
            /* Resume $CDEE/$CDFC, including the $5BA3/$5BA5 child. */
            for(unsigned k=0;k<9;k++) {
                assert(theron_v1_native_game_timed_step(&game,THERON_CPU_CLOCK_HIGH,8,&vector)
                    ==THERON_NATIVE_GAME_TIMED_STEP);
                far_mix(timed->audio->audio);
            }
            assert(host->cpu.pc==(jp?(variant?0x5d53:0x5d50):0x5d52) &&
                host->cpu.sp==0xef && bus->mpr[6]==0x6b);
            /* The far callee must reject a damaged enclosing frame. */
            uint8_t saved;
            assert(theron_v1_scene_cold_bus_read(bus,0x21f2,&saved));
            assert(theron_v1_scene_cold_bus_write(bus,0x21f2,(uint8_t)(saved^1u)));
            TheronV1NativeGameTimed rejected=game;
            assert(theron_v1_native_game_timed_step(&rejected,THERON_CPU_CLOCK_HIGH,8,&vector)
                ==THERON_NATIVE_GAME_TIMED_FAILED);
            assert(theron_v1_scene_cold_bus_write(bus,0x21f2,saved));
            before=timed->audio->line->master.elapsed_master;
            sum=0;
            for(unsigned k=0;game.loaded_callee!=6u && k<100u;k++) {
                unsigned n=game.loaded_callee==2u?7u:
                    theron_v1_startup_far_entry_cycles_p((uint16_t)(host->cpu.pc-wrapper+
                        (jp?0x45ddu:0x45e3u)),jp,host->cpu.p);
                assert(n); sum+=n;
                TheronV1NativeGameTimedResult rr=theron_v1_native_game_timed_step(
                    &game,THERON_CPU_CLOCK_HIGH,8,&vector);
                if(rr!=THERON_NATIVE_GAME_TIMED_STEP)
                    fprintf(stderr,"5d fail jp=%d v=%u k=%u pc=%04x sp=%02x phase=%u result=%d\n",
                        jp,variant,k,host->cpu.pc,host->cpu.sp,game.loaded_callee,rr);
                assert(rr==THERON_NATIVE_GAME_TIMED_STEP);
                far_mix(timed->audio->audio);
            }
            assert(timed->audio->line->master.elapsed_master==before+sum*3u);
            assert(game.loaded_callee==6u && host->cpu.pc==(jp?0xd9fbu:0xda0eu) &&
                bus->mpr[6]==0x6a);
            assert(theron_v1_scene_cold_bus_write(bus,0x20d6,variant?254u:0u));
            before=timed->audio->line->master.elapsed_master;
            uint8_t original_a=host->cpu.a, original_y=host->cpu.y;
            static const unsigned helper_clocks[]={7,4,4,4,2,2,4,4,2,4,2,3,2,3,
                4,3,4,3,2,7,5,2,4,4,2,2,5,5,5};
            uint16_t helper=jp?(variant?0x453du:0x453au):0x4540u;
            sum=0;
            for(unsigned k=0;k<sizeof helper_clocks/sizeof helper_clocks[0];k++) {
                if(k==1u || host->cpu.pc==helper+27u) {
                    uint16_t address=k==1u?0x21edu:0x21e7u;
                    uint8_t saved;
                    assert(theron_v1_scene_cold_bus_read(bus,address,&saved));
                    assert(theron_v1_scene_cold_bus_write(bus,address,(uint8_t)(saved^1u)));
                    TheronV1NativeGameTimed rejected=game;
                    assert(theron_v1_native_game_timed_step(&rejected,THERON_CPU_CLOCK_HIGH,8,&vector)
                        ==THERON_NATIVE_GAME_TIMED_FAILED);
                    assert(theron_v1_scene_cold_bus_write(bus,address,saved));
                }
                TheronV1NativeGameTimedResult rr=theron_v1_native_game_timed_step(
                    &game,THERON_CPU_CLOCK_HIGH,8,&vector);
                if(rr!=THERON_NATIVE_GAME_TIMED_STEP)
                    fprintf(stderr,"helper fail jp=%d v=%u k=%u pc=%04x sp=%02x result=%d\n",
                        jp,variant,k,host->cpu.pc,host->cpu.sp,rr);
                assert(rr==THERON_NATIVE_GAME_TIMED_STEP);
                sum+=helper_clocks[k]; far_mix(timed->audio->audio);
            }
            assert(timed->audio->line->master.elapsed_master==before+sum*3u);
            uint8_t saved_a,saved_y,descriptor,length;
            assert(theron_v1_scene_cold_bus_read(bus,0x20d8,&saved_a) && saved_a==original_a);
            assert(theron_v1_scene_cold_bus_read(bus,0x20d9,&saved_y) && saved_y==original_y);
            assert(theron_v1_scene_cold_bus_read(bus,0x20d4,&descriptor) &&
                descriptor==(uint8_t)((jp?0xfdu:0x10u)+1u));
            assert(theron_v1_scene_cold_bus_read(bus,helper+0x35u,&length) && length==(variant?1u:2u));
            assert(theron_v1_scene_cold_bus_read(bus,helper+0x37u,&length) && length==3u);
            assert(theron_v1_scene_cold_bus_read(bus,variant?0x2301u:0x2303u,&length) && length==3u);
            assert(host->cpu.pc==helper+50u);
            /* Seed the controlled transfer source with the authentic target's
             * first three bytes, in reverse address order. */
            uint16_t target=jp?0xd9fbu:0xda0eu;
            uint8_t expected[3];
            for(unsigned k=0;k<3;k++) {
                assert(theron_v1_scene_cold_bus_read(bus,(uint16_t)(target+k),&expected[k]));
                assert(theron_v1_scene_cold_bus_write(bus,(uint16_t)(0x20bbu-k),expected[k]));
            }
            far_near_frame(timed);
            before=timed->audio->line->master.elapsed_master;
            TheronV1NativeGameTimedResult tr=theron_v1_native_game_timed_step(
                &game,THERON_CPU_CLOCK_HIGH,8,&vector);
            assert(tr==THERON_NATIVE_GAME_TIMED_FRAME && game.scene_tii.active);
            assert(theron_v1_cold_stage2_timed_next_frame(timed));
            unsigned samples_before=probe.samples;
            probe.irq=true;
            uint8_t operand;
            assert(theron_v1_scene_cold_bus_read(bus,helper+0x35u,&operand));
            assert(theron_v1_scene_cold_bus_write(bus,helper+0x35u,(uint8_t)(operand^1u)));
            TheronV1NativeGameTimed tdd_rejected=game;
            assert(theron_v1_native_game_timed_step(&tdd_rejected,THERON_CPU_CLOCK_HIGH,8,&vector)
                ==THERON_NATIVE_GAME_TIMED_FAILED);
            assert(theron_v1_scene_cold_bus_write(bus,helper+0x35u,operand));
            for(unsigned k=0;game.scene_tii.active && k<10;k++) {
                tr=theron_v1_native_game_timed_step(&game,THERON_CPU_CLOCK_HIGH,8,&vector);
                assert(tr==THERON_NATIVE_GAME_TIMED_STEP);
                far_mix(timed->audio->audio);
            }
            probe.irq=false;
            assert(!game.scene_tii.active && probe.samples==samples_before);
            assert(host->cpu.pc==helper+57u &&
                timed->audio->line->master.elapsed_master==before+(17u+6u*3u)*3u);
            for(unsigned k=0;k<3;k++)
                assert(theron_v1_scene_cold_bus_read(bus,(uint16_t)((variant?0x2301u:0x2302u)-k),&length) &&
                    length==expected[k]);
            for(unsigned k=0;k<3;k++) {
                assert(theron_v1_native_game_timed_step(&game,THERON_CPU_CLOCK_HIGH,8,&vector)
                    ==THERON_NATIVE_GAME_TIMED_STEP);
                far_mix(timed->audio->audio);
            }
            assert(host->cpu.pc==target+4u && host->cpu.a==original_a &&
                host->cpu.y==original_y);
            /* Exercise both outcomes of the child comparison and the
             * subsequent table branch with controlled RAM inputs. */
            assert(theron_v1_scene_cold_bus_write(bus,
                (uint16_t)((jp?0x296fu:0x2970u)+host->cpu.x),0x10));
            assert(theron_v1_scene_cold_bus_write(bus,0x20db,
                (uint8_t)(host->cpu.x+(variant?2u:1u))));
            assert(theron_v1_scene_cold_bus_write(bus,
                (uint16_t)((jp?0x2977u:0x2978u)+host->cpu.x),tablezero?0u:1u));
            assert(theron_v1_scene_cold_bus_write(bus,
                (uint16_t)((jp?0x297bu:0x297cu)+host->cpu.x),0));
            before=timed->audio->line->master.elapsed_master;
            static const unsigned tail_clocks[]={4,5,4,4,4,7,2,2,2,4};
            uint16_t child=jp?(variant?0x5b9au:0x5b97u):0x5b99u;
            sum=0;
            for(unsigned k=0;k<11;k++) {
                if(k==0u || k==6u) {
                    uint16_t address=k==0u?0x21e9u:0x21e7u;
                    uint8_t saved;
                    assert(theron_v1_scene_cold_bus_read(bus,address,&saved));
                    assert(theron_v1_scene_cold_bus_write(bus,address,(uint8_t)(saved^1u)));
                    TheronV1NativeGameTimed damaged=game;
                    assert(theron_v1_native_game_timed_step(&damaged,THERON_CPU_CLOCK_HIGH,8,&vector)
                        ==THERON_NATIVE_GAME_TIMED_FAILED);
                    assert(theron_v1_scene_cold_bus_write(bus,address,saved));
                }
                assert(theron_v1_native_game_timed_step(&game,THERON_CPU_CLOCK_HIGH,8,&vector)
                    ==THERON_NATIVE_GAME_TIMED_STEP);
                sum+=k==10u?(variant?4u:2u):tail_clocks[k];
                far_mix(timed->audio->audio);
            }
            assert(host->cpu.pc==child+(variant?10u:7u));
            assert(theron_v1_native_game_timed_step(&game,THERON_CPU_CLOCK_HIGH,8,&vector)
                ==THERON_NATIVE_GAME_TIMED_STEP);
            sum+=2; far_mix(timed->audio->audio);
            assert(theron_v1_native_game_timed_step(&game,THERON_CPU_CLOCK_HIGH,8,&vector)
                ==THERON_NATIVE_GAME_TIMED_STEP);
            sum+=7; far_mix(timed->audio->audio);
            for(unsigned k=0;k<8;k++) {
                assert(theron_v1_native_game_timed_step(&game,THERON_CPU_CLOCK_HIGH,8,&vector)
                    ==THERON_NATIVE_GAME_TIMED_STEP);
                static const unsigned more[]={4,4,2,2,4,5,5,2};
                sum+=(k==7u && tablezero)?4u:more[k]; far_mix(timed->audio->audio);
            }
            if(!tablezero) {
                assert(theron_v1_native_game_timed_step(&game,THERON_CPU_CLOCK_HIGH,8,&vector)
                    ==THERON_NATIVE_GAME_TIMED_STEP);
                sum+=2; far_mix(timed->audio->audio);
            }
            assert(host->cpu.pc==(uint16_t)(target+(tablezero?73u:39u)));
            assert(timed->audio->line->master.elapsed_master==before+sum*3u);
            if(tablezero) {
                assert(theron_v1_native_game_timed_step(&game,THERON_CPU_CLOCK_HIGH,8,&vector)
                    ==THERON_NATIVE_GAME_TIMED_UNSUPPORTED);
            } else {
                before=timed->audio->line->master.elapsed_master;
                sum=0;
                for(unsigned k=0;game.loaded_callee!=8u && k<100u;k++) {
                    unsigned n=game.loaded_callee==6u?7u:
                        theron_v1_startup_far_entry_cycles_p((uint16_t)(host->cpu.pc-wrapper+
                            (jp?0x45ddu:0x45e3u)),jp,host->cpu.p);
                    assert(n); sum+=n;
                    TheronV1NativeGameTimedResult rr=theron_v1_native_game_timed_step(
                        &game,THERON_CPU_CLOCK_HIGH,8,&vector);
                    if(rr!=THERON_NATIVE_GAME_TIMED_STEP)
                        fprintf(stderr,"next far fail jp=%d v=%u k=%u pc=%04x phase=%u result=%d\n",
                            jp,variant,k,host->cpu.pc,game.loaded_callee,rr);
                    assert(rr==THERON_NATIVE_GAME_TIMED_STEP);
                    far_mix(timed->audio->audio);
                }
                assert(game.loaded_callee==8u && bus->mpr[6]==0x6a &&
                    host->cpu.pc==(jp?(variant?0x4e2fu:0x4e2cu):0x4e31u));
                assert(timed->audio->line->master.elapsed_master==before+sum*3u);
                uint8_t saved;
                assert(theron_v1_scene_cold_bus_read(bus,0x21e4,&saved));
                assert(theron_v1_scene_cold_bus_write(bus,0x21e4,(uint8_t)(saved^1u)));
                TheronV1NativeGameTimed rejected=game;
                assert(theron_v1_native_game_timed_step(&rejected,THERON_CPU_CLOCK_HIGH,8,&vector)
                    ==THERON_NATIVE_GAME_TIMED_FAILED);
                assert(theron_v1_scene_cold_bus_write(bus,0x21e4,saved));
                static const unsigned clocks[]={4,4,2,2,2,4,2,7,3,3,2,4,5,4,4,7};
                uint16_t base=jp?(variant?0x4e2fu:0x4e2cu):0x4e31u;
                uint16_t mapper=jp?(variant?0x4508u:0x4505u):0x450bu;
                before=timed->audio->line->master.elapsed_master;
                sum=0;
                for(unsigned k=0;k<sizeof clocks/sizeof clocks[0];k++) {
                    if(k==8u) {
                        assert(host->cpu.pc==mapper && host->cpu.sp==0xe1);
                        uint8_t raw;
                        assert(theron_v1_scene_cold_bus_read(bus,0x21e2,&raw));
                        assert(theron_v1_scene_cold_bus_write(bus,0x21e2,(uint8_t)(raw^1u)));
                        TheronV1NativeGameTimed bad=game;
                        assert(theron_v1_native_game_timed_step(&bad,THERON_CPU_CLOCK_HIGH,8,&vector)
                            ==THERON_NATIVE_GAME_TIMED_FAILED);
                        assert(theron_v1_scene_cold_bus_write(bus,0x21e2,raw));
                    }
                    TheronV1NativeGameTimedResult rr=theron_v1_native_game_timed_step(
                        &game,THERON_CPU_CLOCK_HIGH,8,&vector);
                    if(rr!=THERON_NATIVE_GAME_TIMED_STEP)
                        fprintf(stderr,"4e fail jp=%d v=%u k=%u pc=%04x sp=%02x result=%d\n",
                            jp,variant,k,host->cpu.pc,host->cpu.sp,rr);
                    assert(rr==THERON_NATIVE_GAME_TIMED_STEP);
                    sum+=clocks[k]; far_mix(timed->audio->audio);
                }
                assert(host->cpu.pc==base+15u && host->cpu.sp==0xe3 && bus->mpr[6]==0x69);
                assert(timed->audio->line->master.elapsed_master==before+sum*3u);
                uint8_t original_y;
                assert(theron_v1_scene_cold_bus_read(bus,0x208a,&original_y));
                /* Exercise the distinct original CPY/BNE branches without
                 * modifying the live timed CPU or executing their callees. */
                for(unsigned y=0;y<5;y++) {
                    assert(theron_v1_scene_cold_bus_write(bus,0x208a,(uint8_t)y));
                    TheronV1ColdCpu probe_cpu=host->cpu;
                    static const unsigned exits[]={19,33,77,89,114};
                    static const unsigned steps[]={2,4,6,8,8};
                    for(unsigned k=0;k<steps[y];k++) {
                        unsigned clocks_out=0;
                        assert(theron_v1_startup_loaded_4e2c_step(bus,&probe_cpu,
                            &clocks_out,jp,jp && variant));
                        assert(clocks_out>0 && clocks_out<=4);
                    }
                    assert(probe_cpu.pc==base+exits[y] && probe_cpu.y==y && probe_cpu.sp==0xe3u);
                }
                assert(theron_v1_scene_cold_bus_write(bus,0x208a,original_y));
                uint8_t op;
                assert(theron_v1_scene_cold_bus_read(bus,base+17u,&op));
                assert(theron_v1_scene_cold_bus_write(bus,base+17u,(uint8_t)(op^1u)));
                TheronV1ColdCpu probe_cpu=host->cpu;
                unsigned clocks_out=0;
                assert(!theron_v1_startup_loaded_4e2c_step(bus,&probe_cpu,&clocks_out,jp,jp && variant));
                assert(theron_v1_scene_cold_bus_write(bus,base+17u,op));
                static const unsigned dispatch_clocks[]={4,4,2,2,7,2,7,3,3,2,4,5,4,4,7,4};
                before=timed->audio->line->master.elapsed_master; sum=0;
                for(unsigned k=0;k<sizeof dispatch_clocks/sizeof dispatch_clocks[0];k++) {
                    if(k==4u) assert(host->cpu.pc==base+33u && host->cpu.y==1u);
                    TheronV1NativeGameTimedResult rr=theron_v1_native_game_timed_step(
                        &game,THERON_CPU_CLOCK_HIGH,8,&vector);
                    if(rr!=THERON_NATIVE_GAME_TIMED_STEP)
                        fprintf(stderr,"dispatch fail jp=%d v=%u k=%u pc=%04x sp=%02x result=%d\n",
                            jp,variant,k,host->cpu.pc,host->cpu.sp,rr);
                    assert(rr==THERON_NATIVE_GAME_TIMED_STEP);
                    sum+=dispatch_clocks[k]; far_mix(timed->audio->audio);
                }
                assert(host->cpu.pc==(jp?0xb920u:0xb9a3u) && host->cpu.sp==0xe1u && bus->mpr[5]==0x70u);
                assert(timed->audio->line->master.elapsed_master==before+sum*3u);
                TheronV1ColdCpu at_transfer=host->cpu;
                uint64_t at_clock=timed->audio->line->master.elapsed_master;
                probe.irq=true;
                assert(theron_v1_native_game_timed_step(&game,THERON_CPU_CLOCK_HIGH,8,&vector)
                    ==THERON_NATIVE_GAME_TIMED_IRQ_OTHER && vector==0xfff6u);
                assert(!memcmp(&at_transfer,&host->cpu,sizeof at_transfer) &&
                    !game.scene_tii.active && timed->audio->line->master.elapsed_master==at_clock);
                probe.irq=false;
                uint8_t bytes[21];
                for(unsigned j=0;j<21;j++)
                    assert(theron_v1_scene_cold_bus_read(bus,(uint16_t)(0x20a7u+j),&bytes[j]));
                uint8_t framebyte;
                assert(theron_v1_scene_cold_bus_read(bus,0x21e2,&framebyte));
                assert(theron_v1_scene_cold_bus_write(bus,0x21e2,(uint8_t)(framebyte^1u)));
                TheronV1NativeGameTimed bad=game;
                assert(theron_v1_native_game_timed_step(&bad,THERON_CPU_CLOCK_HIGH,8,&vector)
                    ==THERON_NATIVE_GAME_TIMED_FAILED);
                assert(theron_v1_scene_cold_bus_write(bus,0x21e2,framebyte));
                before=timed->audio->line->master.elapsed_master;
                for(unsigned k=0;host->cpu.pc!=(jp?0xb927u:0xb9aau) && k<100;k++) {
                    TheronV1NativeGameTimedResult rr=theron_v1_native_game_timed_step(
                        &game,THERON_CPU_CLOCK_HIGH,8,&vector);
                    if(rr==THERON_NATIVE_GAME_TIMED_FRAME)
                        assert(theron_v1_cold_stage2_timed_next_frame(timed));
                    else {
                        if(rr!=THERON_NATIVE_GAME_TIMED_STEP) fprintf(stderr,
                            "b920 fail jp=%d v=%u k=%u pc=%04x sp=%02x active=%d phase=%u result=%d\n",
                            jp,variant,k,host->cpu.pc,host->cpu.sp,game.scene_tii.active,game.scene_tii.phase,rr);
                        assert(rr==THERON_NATIVE_GAME_TIMED_STEP);
                    }
                    far_mix(timed->audio->audio);
                }
                assert(host->cpu.pc==(jp?0xb927u:0xb9aau) && !game.scene_tii.active &&
                    host->cpu.sp==0xe1u && bus->mpr[6]==0x69u);
                assert(timed->audio->line->master.elapsed_master==before+143u*3u);
                for(unsigned j=0;j<21;j++) {
                    uint8_t v=0;
                    assert(theron_v1_scene_cold_bus_read(bus,(uint16_t)((jp?0x2f2cu:0x2f09u)+j),&v) && v==bytes[j]);
                }
                assert(theron_v1_native_game_timed_step(&game,THERON_CPU_CLOCK_HIGH,8,&vector)
                    ==THERON_NATIVE_GAME_TIMED_STEP);
                far_mix(timed->audio->audio);
                assert(host->cpu.pc==(jp?(variant?0x5984u:0x5981u):0x5983u) && host->cpu.sp==0xdfu);
                assert(timed->audio->line->master.elapsed_master==before+150u*3u);
                uint8_t returnbyte;
                assert(theron_v1_scene_cold_bus_read(bus,0x21e0,&returnbyte));
                assert(theron_v1_scene_cold_bus_write(bus,0x21e0,(uint8_t)(returnbyte^1u)));
                TheronV1NativeGameTimed corrupt=game;
                assert(theron_v1_native_game_timed_step(&corrupt,THERON_CPU_CLOCK_HIGH,8,&vector)
                    ==THERON_NATIVE_GAME_TIMED_FAILED);
                assert(theron_v1_scene_cold_bus_write(bus,0x21e0,returnbyte));
                static const unsigned inline_clocks[]={4,4,2,4,4,4,4,4,4,4,4,4,3,3,2,7,2,2,7,2,7};
                before=timed->audio->line->master.elapsed_master; sum=0;
                for(unsigned k=0;k<sizeof inline_clocks/sizeof inline_clocks[0];k++) {
                    TheronV1NativeGameTimedResult rr=theron_v1_native_game_timed_step(
                        &game,THERON_CPU_CLOCK_HIGH,8,&vector);
                    if(rr!=THERON_NATIVE_GAME_TIMED_STEP) fprintf(stderr,
                        "5981 fail jp=%d v=%u k=%u pc=%04x sp=%02x result=%d\n",
                        jp,variant,k,host->cpu.pc,host->cpu.sp,rr);
                    assert(rr==THERON_NATIVE_GAME_TIMED_STEP);
                    sum+=inline_clocks[k]; far_mix(timed->audio->audio);
                }
                assert(host->cpu.pc==(jp?0xb92au:0xb9adu) && host->cpu.sp==0xe1u);
                assert(timed->audio->line->master.elapsed_master==before+sum*3u);
                /* Corrupt a source opcode, then restore it before the live
                 * authentic descriptor path. */
                uint16_t branch=(uint16_t)(jp?0xb937u:0xb9bau);
                uint8_t opcode;
                assert(theron_v1_scene_cold_bus_read(bus,branch,&opcode) && opcode==0xf0u);
                assert(theron_v1_scene_cold_bus_write(bus,branch,(uint8_t)(opcode^1u)));
                TheronV1NativeGameTimed damaged=game;
                assert(theron_v1_native_game_timed_step(&damaged,THERON_CPU_CLOCK_HIGH,8,&vector)
                    ==THERON_NATIVE_GAME_TIMED_FAILED);
                assert(theron_v1_scene_cold_bus_write(bus,branch,opcode));
                static const unsigned body_clocks[]={4,4,2,7,4,2,7,2,4,2,7,2,4,2,7};
                before=timed->audio->line->master.elapsed_master; sum=0;
                for(unsigned k=0;k<sizeof body_clocks/sizeof body_clocks[0];k++) {
                    TheronV1NativeGameTimedResult rr=theron_v1_native_game_timed_step(
                        &game,THERON_CPU_CLOCK_HIGH,8,&vector);
                    if(rr!=THERON_NATIVE_GAME_TIMED_STEP) fprintf(stderr,
                        "body fail jp=%d v=%u k=%u pc=%04x sp=%02x result=%d\n",
                        jp,variant,k,host->cpu.pc,host->cpu.sp,rr);
                    assert(rr==THERON_NATIVE_GAME_TIMED_STEP);
                    sum+=body_clocks[k]; far_mix(timed->audio->audio);
                }
                assert(timed->audio->line->master.elapsed_master==before+sum*3u);
                assert(host->cpu.pc==(jp?0xb8c3u:0xb946u) && host->cpu.sp==0xdfu);
                uint8_t slot,tablebyte;
                uint16_t child=jp?0xb8c3u:0xb946u;
                uint16_t table=jp?(variant?0x4845u:0x4842u):0x4848u;
                assert(theron_v1_scene_cold_bus_read(bus,child,&opcode) && opcode==0xa5);
                assert(theron_v1_scene_cold_bus_write(bus,child,(uint8_t)(opcode^1u)));
                damaged=game;
                assert(theron_v1_native_game_timed_step(&damaged,THERON_CPU_CLOCK_HIGH,8,&vector)
                    ==THERON_NATIVE_GAME_TIMED_FAILED);
                assert(theron_v1_scene_cold_bus_write(bus,child,opcode));
                assert(theron_v1_scene_cold_bus_read(bus,0x21e0,&opcode));
                assert(theron_v1_scene_cold_bus_write(bus,0x21e0,(uint8_t)(opcode^1u)));
                damaged=game;
                assert(theron_v1_native_game_timed_step(&damaged,THERON_CPU_CLOCK_HIGH,8,&vector)
                    ==THERON_NATIVE_GAME_TIMED_FAILED);
                assert(theron_v1_scene_cold_bus_write(bus,0x21e0,opcode));
                assert(theron_v1_scene_cold_bus_read(bus,0x2007,&slot));
                uint8_t index=(uint8_t)(slot<<3), acc=0, bits=0;
                assert(theron_v1_scene_cold_bus_read(bus,(uint16_t)(table+index),&tablebyte));
                acc=tablebyte;
                for(unsigned j=0;j<4;j++) {
                    unsigned carry=acc>>7; acc<<=1;
                    bits=(uint8_t)((bits<<1)|carry);
                }
                static const unsigned rect_clocks[]={4,2,2,2,4,2,5,4,2,6,2,6,2,6,2,6,4,7};
                before=timed->audio->line->master.elapsed_master; sum=0;
                for(unsigned k=0;k<sizeof rect_clocks/sizeof rect_clocks[0];k++) {
                    TheronV1NativeGameTimedResult rr=theron_v1_native_game_timed_step(
                        &game,THERON_CPU_CLOCK_HIGH,8,&vector);
                    if(rr!=THERON_NATIVE_GAME_TIMED_STEP) fprintf(stderr,
                        "rect fail jp=%d v=%u k=%u pc=%04x sp=%02x result=%d\n",
                        jp,variant,k,host->cpu.pc,host->cpu.sp,rr);
                    assert(rr==THERON_NATIVE_GAME_TIMED_STEP);
                    sum+=rect_clocks[k]; far_mix(timed->audio->audio);
                }
                assert(host->cpu.pc==(jp?0xb946u:0xb9c9u) && host->cpu.sp==0xe1u);
                assert(timed->audio->line->master.elapsed_master==before+sum*3u);
                assert(theron_v1_scene_cold_bus_read(bus,0x20b2,&opcode) && opcode==acc);
                assert(theron_v1_scene_cold_bus_read(bus,0x20b3,&opcode) && opcode==bits);
                static const unsigned row_clocks[]={8,4,5,4,5,4,4,2,2,2,2,2,8};
                uint8_t rowcount;
                assert(theron_v1_scene_cold_bus_read(bus,0x20ba,&rowcount));
                bool empty_row=(rowcount>>3)==0u;
                before=timed->audio->line->master.elapsed_master; sum=0;
                for(unsigned k=0;k<(empty_row?12u:13u);k++) {
                    if(k==1u) {
                        uint8_t raw;
                        assert(theron_v1_scene_cold_bus_read(bus,0x21e0,&raw));
                        assert(theron_v1_scene_cold_bus_write(bus,0x21e0,(uint8_t)(raw^1u)));
                        damaged=game;
                        assert(theron_v1_native_game_timed_step(&damaged,THERON_CPU_CLOCK_HIGH,8,&vector)
                            ==THERON_NATIVE_GAME_TIMED_FAILED);
                        assert(theron_v1_scene_cold_bus_write(bus,0x21e0,raw));
                    }
                    TheronV1NativeGameTimedResult rr=theron_v1_native_game_timed_step(
                        &game,THERON_CPU_CLOCK_HIGH,8,&vector);
                    if(rr!=THERON_NATIVE_GAME_TIMED_STEP) fprintf(stderr,
                        "row fail jp=%d v=%u k=%u pc=%04x sp=%02x result=%d\n",
                        jp,variant,k,host->cpu.pc,host->cpu.sp,rr);
                    assert(rr==THERON_NATIVE_GAME_TIMED_STEP);
                    sum+=(empty_row && k==11u)?4u:row_clocks[k]; far_mix(timed->audio->audio);
                }
                assert(host->cpu.pc==(empty_row?(jp?0xb8f8u:0xb97bu):(jp?0xb8a9u:0xb92cu)) &&
                    host->cpu.sp==(empty_row?0xdfu:0xddu));
                assert(timed->audio->line->master.elapsed_master==before+sum*3u);
                if(empty_row) {
                    uint8_t src[2], op;
                    for(unsigned k=0;k<2;k++)
                        assert(theron_v1_scene_cold_bus_read(bus,(uint16_t)(0x20aau+k),&src[k]));
                    uint16_t at=jp?0xb8f8u:0xb97bu;
                    assert(theron_v1_scene_cold_bus_read(bus,at,&op) && op==0x73u);
                    assert(theron_v1_scene_cold_bus_write(bus,at,(uint8_t)(op^1u)));
                    damaged=game;
                    assert(theron_v1_native_game_timed_step(&damaged,THERON_CPU_CLOCK_HIGH,8,&vector)
                        ==THERON_NATIVE_GAME_TIMED_FAILED);
                    assert(theron_v1_scene_cold_bus_write(bus,at,op));
                    before=timed->audio->line->master.elapsed_master;
                    for(unsigned k=0;host->cpu.pc==at && k<12;k++) {
                        TheronV1NativeGameTimedResult rr=theron_v1_native_game_timed_step(
                            &game,THERON_CPU_CLOCK_HIGH,8,&vector);
                        if(rr==THERON_NATIVE_GAME_TIMED_FRAME)
                            assert(theron_v1_cold_stage2_timed_next_frame(timed));
                        else assert(rr==THERON_NATIVE_GAME_TIMED_STEP);
                        far_mix(timed->audio->audio);
                    }
                    assert(host->cpu.pc==at+7u && host->cpu.sp==0xdfu && !game.scene_tii.active);
                    assert(timed->audio->line->master.elapsed_master==before+29u*3u);
                    for(unsigned k=0;k<2;k++) {
                        uint8_t value;
                        assert(theron_v1_scene_cold_bus_read(bus,(uint16_t)(0x20b4u+k),&value) &&
                            value==src[k]);
                    }
                    uint8_t vertical;
                    assert(theron_v1_scene_cold_bus_read(bus,0x20bb,&vertical));
                    bool skip=vertical<8u;
                    static const unsigned clocks[]={4,2,2,2,2,2,8};
                    before=timed->audio->line->master.elapsed_master; sum=0;
                    for(unsigned k=0;k<(skip?6u:7u);k++) {
                        TheronV1NativeGameTimedResult rr=theron_v1_native_game_timed_step(
                            &game,THERON_CPU_CLOCK_HIGH,8,&vector);
                        assert(rr==THERON_NATIVE_GAME_TIMED_STEP);
                        sum+=(skip && k==5u)?4u:clocks[k]; far_mix(timed->audio->audio);
                    }
                    assert(host->cpu.pc==(skip?(jp?0xb913u:0xb996u):(jp?0xb8b7u:0xb93au)));
                    assert(host->cpu.sp==(skip?0xdfu:0xddu));
                    assert(timed->audio->line->master.elapsed_master==before+sum*3u);
                    if(skip) {
                        uint8_t x,y,value;
                        assert(theron_v1_scene_cold_bus_read(bus,0x20ba,&x));
                        assert(theron_v1_scene_cold_bus_read(bus,0x20bb,&y));
                        static const unsigned masks[]={4,2,4,4,2,4,7};
                        before=timed->audio->line->master.elapsed_master; sum=0;
                        for(unsigned k=0;k<sizeof masks/sizeof masks[0];k++) {
                            assert(theron_v1_native_game_timed_step(&game,THERON_CPU_CLOCK_HIGH,8,&vector)
                                ==THERON_NATIVE_GAME_TIMED_STEP);
                            sum+=masks[k]; far_mix(timed->audio->audio);
                        }
                        assert(host->cpu.pc==(jp?0xb948u:0xb9cbu) && host->cpu.sp==0xe1u);
                        assert(timed->audio->line->master.elapsed_master==before+sum*3u);
                        assert(theron_v1_scene_cold_bus_read(bus,0x20ba,&value) && value==(x&7u));
                        assert(theron_v1_scene_cold_bus_read(bus,0x20bb,&value) && value==(y&7u));
                    }
                }
                assert(theron_v1_native_game_timed_step(&game,THERON_CPU_CLOCK_HIGH,8,&vector)
                    ==THERON_NATIVE_GAME_TIMED_UNSUPPORTED);
            }
        } else {
            assert(theron_v1_scene_cold_bus_write(bus,jp?0x2e1c:0x2e1d,0));
            uint64_t before=timed->audio->line->master.elapsed_master;
            for(unsigned step=0;step<8;step++) {
                TheronV1NativeGameTimedResult r=theron_v1_native_game_timed_step(
                    &game,THERON_CPU_CLOCK_HIGH,8,&vector);
                if(r!=THERON_NATIVE_GAME_TIMED_STEP && r!=THERON_NATIVE_GAME_TIMED_FRAME)
                    fprintf(stderr,"callee fail jp=%d v=%u step=%u pc=%04x sp=%02x phase=%u result=%d\n",
                        jp,variant,step,host->cpu.pc,host->cpu.sp,game.loaded_callee,r);
                assert(r==THERON_NATIVE_GAME_TIMED_STEP || r==THERON_NATIVE_GAME_TIMED_FRAME);
                if(r==THERON_NATIVE_GAME_TIMED_FRAME)
                    assert(theron_v1_cold_stage2_timed_next_frame(timed));
                if(timed->pending_master) {
                    assert(theron_v1_native_game_timed_step(&game,THERON_CPU_CLOCK_HIGH,8,&vector)==
                        THERON_NATIVE_GAME_TIMED_STEP);
                }
                far_mix(timed->audio->audio);
            }
            assert(game.loaded_callee==4u && host->cpu.sp==0xf6 && bus->mpr[6]==0x6a);
            assert(host->cpu.pc==(jp?0xcc15:0xcc28));
            assert(timed->audio->line->master.elapsed_master==before+40u*3u);
            assert(theron_v1_scene_cold_bus_write(bus,0x20da,1));
            for(unsigned step=0;step<2;step++) {
                TheronV1NativeGameTimedResult r=theron_v1_native_game_timed_step(
                    &game,THERON_CPU_CLOCK_HIGH,8,&vector);
                if(r!=THERON_NATIVE_GAME_TIMED_STEP)
                    fprintf(stderr,"caller fail jp=%d v=%u step=%u pc=%04x sp=%02x p=%02x mpr6=%02x result=%d\n",
                        jp,variant,step,host->cpu.pc,host->cpu.sp,host->cpu.p,bus->mpr[6],r);
                assert(r==THERON_NATIVE_GAME_TIMED_STEP);
                far_mix(timed->audio->audio);
            }
            assert(host->cpu.pc==(jp?0xcc18:0xcc2b));
            /* The third call must retain the paired caller, mapping and
             * source bytes. Its target remains a separate ownership boundary. */
            TheronV1StartupFarSource checked;
            assert(theron_v1_startup_far_loaded_bind(bus,&host->cpu,jp,&checked));
            uint8_t saved;
            assert(theron_v1_scene_cold_bus_read(bus,host->cpu.pc+4u,&saved));
            assert(theron_v1_scene_cold_bus_write(bus,host->cpu.pc+4u,saved^1u));
            assert(!theron_v1_startup_far_loaded_bind(bus,&host->cpu,jp,&checked));
            assert(theron_v1_scene_cold_bus_write(bus,host->cpu.pc+4u,saved));
            uint64_t third_start=timed->audio->line->master.elapsed_master;
            assert(theron_v1_native_game_timed_step(&game,THERON_CPU_CLOCK_HIGH,8,&vector)
                ==THERON_NATIVE_GAME_TIMED_STEP);
            assert(game.loaded_callee==4u && host->cpu.pc==checked.wrapper_pc &&
                game.loaded_far.active && host->cpu.sp==0xf4u);
            assert(timed->audio->line->master.elapsed_master==third_start+7u*3u);
            unsigned third_cycles=7u;
            do {
                unsigned n=game.loaded_far.active ?
                    theron_v1_startup_far_entry_cycles_p((uint16_t)(host->cpu.pc-
                        checked.wrapper_pc+(jp?0x45ddu:0x45e3u)),jp,host->cpu.p) : 7u;
                assert(n); third_cycles+=n;
                assert(theron_v1_native_game_timed_step(&game,THERON_CPU_CLOCK_HIGH,8,&vector)
                    ==THERON_NATIVE_GAME_TIMED_STEP);
                far_mix(timed->audio->audio);
            } while(game.loaded_far.active);
            assert(game.loaded_callee==10u && host->cpu.pc==(jp?0xcc77u:0xcc85u) &&
                host->cpu.sp==0xf1u && bus->mpr[6]==0x6bu);
            assert(timed->audio->line->master.elapsed_master==third_start+third_cycles*3u);
            bool alternate=checked.wrapper_pc==0x45e0u;
            assert(theron_v1_startup_loaded_slot_frame(bus,jp,alternate));
            assert(!theron_v1_startup_loaded_slot_frame(bus,jp,!alternate));
            const uint16_t frame_bytes[]={0x21f2,0x21f5,0x21f7,0x21f9,0x21fb};
            for(unsigned k=0;k<sizeof frame_bytes/sizeof frame_bytes[0];k++) {
                uint8_t v;
                assert(theron_v1_scene_cold_bus_read(bus,frame_bytes[k],&v));
                assert(theron_v1_scene_cold_bus_write(bus,frame_bytes[k],v^1u));
                assert(!theron_v1_startup_loaded_slot_frame(bus,jp,alternate));
                assert(theron_v1_scene_cold_bus_write(bus,frame_bytes[k],v));
            }
            uint64_t slot_start=timed->audio->line->master.elapsed_master;
            assert(theron_v1_native_game_timed_step(&game,THERON_CPU_CLOCK_HIGH,8,&vector)
                ==THERON_NATIVE_GAME_TIMED_STEP);
            far_mix(timed->audio->audio);
            assert(host->cpu.pc==(alternate?0x453du:jp?0x453au:0x4540u) && host->cpu.sp==0xefu);
            assert(timed->audio->line->master.elapsed_master==slot_start+7u*3u);
            if(alternate) {
                unsigned steps=0;
                while(host->cpu.pc!=0x456fu) {
                    assert(++steps<40u);
                    assert(theron_v1_native_game_timed_step(&game,THERON_CPU_CLOCK_HIGH,8,&vector)
                        ==THERON_NATIVE_GAME_TIMED_STEP);
                    far_mix(timed->audio->audio);
                }
                uint16_t dst; unsigned len;
                assert(theron_v1_startup_loaded_slot_tdd_code(bus,&host->cpu,&dst,&len));
                assert(len==4u);
                uint8_t expected[32],op;
                for(unsigned i=0;i<len;i++)
                    assert(theron_v1_scene_cold_bus_read(bus,(uint16_t)(0x20bbu-i),&expected[i]));
                const uint16_t corrupt[]={0x456f,0x4572,0x4573,0x4574,0x4575,0x20d6,0x21f2,0x21f4,0x21f5};
                for(unsigned i=0;i<sizeof corrupt/sizeof corrupt[0];i++) {
                    assert(theron_v1_scene_cold_bus_read(bus,corrupt[i],&op));
                    assert(theron_v1_scene_cold_bus_write(bus,corrupt[i],op^1u));
                    assert(!theron_v1_startup_loaded_slot_tdd_code(bus,&host->cpu,&dst,&len));
                    assert(theron_v1_scene_cold_bus_write(bus,corrupt[i],op));
                }
                assert(theron_v1_startup_loaded_slot_tdd_code(bus,&host->cpu,&dst,&len));
                TheronV1ColdCpu before=host->cpu;
                uint64_t start=timed->audio->line->master.elapsed_master;
                steps=0;
                do {
                    assert(++steps<10u);
                    int rr=theron_v1_native_game_timed_step(&game,THERON_CPU_CLOCK_HIGH,8,&vector);
                    if(rr==THERON_NATIVE_GAME_TIMED_FRAME) {
                        assert(theron_v1_cold_stage2_timed_next_frame(timed));
                    } else assert(rr==THERON_NATIVE_GAME_TIMED_STEP);
                    if(game.scene_tii.active && game.scene_tii.phase==1u &&
                       game.scene_tii.index==0u) {
                        uint16_t saved=(uint16_t)(0x2100u|(uint8_t)(host->cpu.sp+1u));
                        assert(theron_v1_scene_cold_bus_read(bus,saved,&op));
                        assert(theron_v1_scene_cold_bus_write(bus,saved,op^1u));
                        uint64_t clock_before=timed->audio->line->master.elapsed_master;
                        assert(theron_v1_startup_loaded_5d50_tdd_step(&game.scene_tii,bus,
                            &host->cpu,timed->audio,8,true)==THERON_NATIVE_TIA_ERROR);
                        assert(timed->audio->line->master.elapsed_master==clock_before);
                        assert(theron_v1_scene_cold_bus_write(bus,saved,op));
                    }
                    far_mix(timed->audio->audio);
                } while(host->cpu.pc==0x456fu);
                assert(host->cpu.pc==0x4576u && host->cpu.sp==before.sp &&
                    host->cpu.a==before.a && host->cpu.x==before.x &&
                    host->cpu.y==before.y && host->cpu.p==before.p);
                assert(timed->audio->line->master.elapsed_master==start+(17u+6u*len)*3u);
                for(unsigned i=0;i<len;i++) {
                    assert(theron_v1_scene_cold_bus_read(bus,(uint16_t)(dst-i),&op));
                    assert(op==expected[i]);
                }
                assert(theron_v1_native_game_timed_step(&game,THERON_CPU_CLOCK_HIGH,8,&vector)
                    ==THERON_NATIVE_GAME_TIMED_STEP);
                far_mix(timed->audio->audio);
                assert(host->cpu.pc==0x4578u);
            } else {
                assert(theron_v1_native_game_timed_step(&game,THERON_CPU_CLOCK_HIGH,8,&vector)
                    ==THERON_NATIVE_GAME_TIMED_STEP);
                assert(host->cpu.pc==(jp?0x453cu:0x4542u));
                assert(timed->audio->line->master.elapsed_master==slot_start+11u*3u);
            }
        }
    }
}

int main(int argc,char **argv)
{
    assert(argc==6);
    size_t n2,n19;
    uint8_t *t2=load(argv[1],&n2),*t19=load(argv[3],&n19);
    TheronV1CdToc toc={0}; FILE *f=fopen(argv[5],"r"); assert(f);
    assert(fscanf(f,"%u %u",&toc.count,&toc.leadout)==2 && toc.count<=99);
    for (unsigned i=0;i<toc.count;i++) {
        unsigned n,c,l; assert(fscanf(f,"%u %u %u",&n,&c,&l)==3);
        toc.tracks[i]=(TheronV1CdTocTrack){n,c,l};
    }
    fclose(f);
    Theron_V1_BootProfile *profile=calloc(1,sizeof *profile); assert(profile);
    assert(theron_v1_scene_cold_bootstrap_read(t2,n2,argv[2],&profile->scene_cold_bootstrap));
    profile->assets_verified=1; memcpy(profile->graphics_md5,argv[2],33);
    uint8_t *ram=calloc(1,8192),*cd=calloc(1,262144),backup[2048]={0};
    Theron_V1_VdcDevice *vdc=calloc(1,sizeof *vdc); assert(ram && cd && vdc);
    memcpy(backup,"HUBM",4); backup[4]=0; backup[5]=0x88; backup[6]=0x10; backup[7]=0x80;
    TheronV1SceneColdBusStorage storage={ram,8192,cd,262144,backup,sizeof backup,
        NULL,0,read_io,write_io,NULL};
    TheronV1VdcDisplayClock display={0}; TheronV1VcePalettePorts vce={0};
    TheronV1AdpcmSchedule audio={0}; uint8_t control=0;
    theron_v1_vdc_device_init(vdc); theron_v1_vce_palette_init(&vce);
    assert(theron_v1_vdc_display_frame_begin(&display,vdc));
    assert(theron_v1_adpcm_schedule_init(&audio,44100));
    TheronV1CdMedia *m2=theron_v1_cd_media_open(t2,n2,argv[2]);
    TheronV1CdMedia *m19=theron_v1_cd_media_open_track19(t19,n19,argv[4]);
    TheronV1CdDrive drive={0};
    assert(m2 && m19 && theron_v1_cd_drive_bind_disc(&drive,m2,m19,&toc));
    TheronV1NativePowerOn *power=calloc(1,sizeof *power); assert(power);
    assert(theron_v1_native_power_on_bind(power,&storage,&drive,&display,&vce,
        &control,&audio,scan,NULL));
    assert(theron_v1_host_physical_pad_publish(&power->pad,8,true));
    TheronV1ColdMemoryValidity *valid=malloc(sizeof *valid); assert(valid);
    /* Direct projection must reject a power owner with live RAM writes.
     * The copied tracker keeps this negative probe isolated. */
    TheronV1NativePowerOn *dirty=malloc(sizeof *dirty); assert(dirty);
    *dirty=*power;
    dirty->bus.validity=&dirty->validity;
    dirty->bus.mpr[1]=0xf8u;
    assert(theron_v1_scene_cold_bus_write(&dirty->bus,0x2926u,ram[0x926]));
    assert(!theron_v1_native_game_abi_power_init(dirty,valid,profile,0,0));
    assert(dirty->bus.validity==&dirty->validity && dirty->cpu.pc==0xe0f3u);
    free(dirty);
    assert(!theron_v1_native_game_abi_power_init(power,valid,profile,1365,0));
    assert(!theron_v1_native_game_abi_power_init(power,valid,profile,0,8));
    /* Paired $4002 captures report 6/102 high-speed CPU ticks
     * into the line (US/JP), with all IRQs enabled and none pending. */
    bool jp=theron_v1_cd_media_region(m2)==1;
    assert(theron_v1_native_game_abi_power_init(power,valid,profile,jp ? 306u : 18u,0));
    assert(power->bus.validity==valid);
    /* Paired upstream $4002 captures used a held RUN sample.
     * These inputs describe this capture timeline only. */
    TheronV1NativeGameEntryIo io={jp ? 0x57 : 0x58,jp ? 0x57 : 0x58,{8,0,0,0,0}};
    assert(!theron_v1_native_game_entry_io_init(&power->bus,NULL));
    assert(theron_v1_native_game_entry_io_init(&power->bus,&io));
    assert(power->cpu.pc==0x4002 && power->cpu.p==0x81);
    assert(power->line.display->scan.line==(theron_v1_cd_media_region(m2)==1 ? 228u : 221u));
    assert(power->line.display->scan.display_height==240);
    assert(power->line.display->scan.vblank_counter==257);
    assert(vdc->ports.registers[5]==0x88 && vdc->ports.selected==2 && control==4);
    assert(vdc->unavailable_words==THERON_V1_VDC_VRAM_WORDS);
    TheronV1NativeColdStage2 *stage=calloc(1,sizeof *stage); assert(stage);
    assert(theron_v1_native_power_on_stage2_handoff(power,stage,profile,speed,NULL,THERON_CPU_CLOCK_HIGH));
    assert(power->handed_off && stage->runtime.host.cpu.pc==0x4002);
    assert(stage->runtime.host.bus.validity==valid);
    TheronV1ColdStage2Timed *timed=&stage->stage2;
    TheronV1SceneColdHost *host=&stage->runtime.host;
    TheronV1NativeGameTimed game;
    TheronV1NativeResetIrqEntry no_irq={0};
    TheronV1CpuIrqSample fabricated_sample={0,2,2};
    assert(!theron_v1_native_irq1_enter_live(&host->bus,&host->cpu,timed->audio,
        THERON_CPU_CLOCK_HIGH,fabricated_sample,&no_irq,8));
    assert(!no_irq.entered && host->cpu.pc==0x4002);
    assert(theron_v1_native_game_timed_bind(&game,timed,sample_irq,&host->bus,host->cpu.p));
    assert(!theron_v1_native_game_timed_service_resume(&game,0));
    /* Authenticate every IRQ owner before executing the real startup path. */
    TheronV1NativeGameRasterSource rs={0};
    TheronV1NativeGamePaletteSource ps={0};
    TheronV1NativeGameDisplaySource ds={0};
    TheronV1NativeGameSpriteSource ss={0};
    TheronV1NativeGameDisplayTailSource ts={0};
    TheronV1NativeGameIrqReturnSource is={0};
    TheronV1HostPadSource hs={0};
    TheronV1HostIrqTailSource hts={0};
    assert(theron_v1_native_game_raster_source(t2,n2,argv[2],&rs));
    assert(theron_v1_native_game_palette_source(t2,n2,argv[2],&ps));
    assert(theron_v1_native_game_display_source(t2,n2,argv[2],&ds));
    assert(theron_v1_native_game_sprite_source(t2,n2,argv[2],&ss));
    assert(theron_v1_native_game_display_tail_source(t2,n2,argv[2],&ts));
    assert(theron_v1_native_game_irq_return_source(t2,n2,argv[2],&is));
    assert(theron_v1_host_pad_source_read(t2,n2,argv[2],&hs));
    assert(theron_v1_host_irq_tail_source_read(t2,n2,argv[2],&hts));
    assert(theron_v1_native_game_timed_enable_raster(&game,&rs));
    assert(theron_v1_native_game_timed_enable_palette(&game,&ps));
    assert(theron_v1_native_game_timed_enable_display(&game,&ds,&ss));
    assert(theron_v1_native_game_timed_enable_display_tail(&game,&ts));
    assert(theron_v1_native_game_timed_enable_irq_return(&game,&is));
    /* A completed RTI publishes the restored P to the very next IRQ
     * sample. The preceding ISR instruction still had I set. */
    {
        uint8_t saved_p=host->cpu.p, saved_previous=game.previous_p;
        host->cpu.p=0x00; game.previous_p=0x04;
        game.irq_return=(TheronV1NativeGameIrqReturn){
            .host=host,.audio=timed->audio,.speed=THERON_CPU_CLOCK_HIGH,
            .active=true,.returned=true};
        uint16_t vector=0;
        assert(theron_v1_native_game_timed_step(&game,THERON_CPU_CLOCK_HIGH,8,&vector)
            ==THERON_NATIVE_GAME_TIMED_STEP);
        assert(!game.irq_return.active && game.previous_p==0x00);
        host->cpu.p=saved_p; game.previous_p=saved_previous;
    }
    assert(theron_v1_native_game_timed_enable_pad(&game,&hs,&hts));
    unsigned steps=0, services=0;
    bool saw_irq=false, returned=false;
    TheronV1ColdCpu interrupted={0};
    while (steps++<2000000 && !returned) {
        uint16_t vector=0;
        TheronV1ColdCpu before=host->cpu;
        bool active=game.irq.entered;
        TheronV1NativeGameTimedResult step=theron_v1_native_game_timed_step(
            &game,THERON_CPU_CLOCK_HIGH,8,&vector);
        if (!active && game.irq.entered) { saw_irq=true; interrupted=before; }
        if (active && !game.irq.entered) {
            assert(host->cpu.pc==interrupted.pc && host->cpu.sp==interrupted.sp &&
                host->cpu.p==interrupted.p && host->cpu.a==interrupted.a &&
                host->cpu.x==interrupted.x && host->cpu.y==interrupted.y);
            returned=true;
        }
        if (step==THERON_NATIVE_GAME_TIMED_FRAME) {
            assert(theron_v1_cold_stage2_timed_next_frame(timed));
        } else if (step==THERON_NATIVE_GAME_TIMED_SERVICE) {
            services++;
            TheronV1ColdStage2TimedResult (*poll)(TheronV1ColdStage2Timed *);
            bool deleting=host->cpu.pc==0xe054;
            if (host->cpu.pc==0xe04e) {
                assert(theron_v1_cold_stage2_timed_bm_read_begin(timed,speed,NULL)==THERON_STAGE2_TIMED_WAIT);
                poll=theron_v1_cold_stage2_timed_bm_read_poll;
            } else if (deleting) {
                assert(theron_v1_cold_stage2_timed_bm_delete_begin(timed,speed,NULL)==THERON_STAGE2_TIMED_WAIT);
                poll=theron_v1_cold_stage2_timed_bm_delete_poll;
            } else { fprintf(stderr,"unexpected service %04x\n",host->cpu.pc); abort(); }
            bool done=false;
            for (unsigned j=0;j<10000 && !done;j++) {
                uint64_t used=0;
                TheronV1ColdStage2TimedResult a=!deleting ?
                    theron_v1_cold_stage2_timed_bm_read_advance(timed,1000,8,&used) :
                    theron_v1_cold_stage2_timed_bm_delete_advance(timed,1000,8,&used);
                if (a==THERON_STAGE2_TIMED_FRAME) assert(theron_v1_cold_stage2_timed_next_frame(timed));
                else assert(a==THERON_STAGE2_TIMED_READY);
                a=poll(timed);
                if (a==THERON_STAGE2_TIMED_READY) {
                    assert(theron_v1_native_game_timed_service_resume(&game,host->cpu.p));
                    done=true;
                } else assert(a==THERON_STAGE2_TIMED_WAIT);
                int16_t stereo[THERON_V1_ADPCM_MIX_MAX*2];
                while (audio.pending) assert(theron_v1_adpcm_schedule_mix(&audio,stereo,THERON_V1_ADPCM_MIX_MAX));
            }
            assert(done);
        } else if (step!=THERON_NATIVE_GAME_TIMED_STEP) {
            fprintf(stderr,"unexpected timed result=%d pc=%04x vector=%04x\n",step,host->cpu.pc,vector); abort();
        }
        int16_t stereo[THERON_V1_ADPCM_MIX_MAX*2];
        while (audio.pending) assert(theron_v1_adpcm_schedule_mix(&audio,stereo,THERON_V1_ADPCM_MIX_MAX));
    }
    assert(saw_irq && returned && services==2 && interrupted.pc==0x40f1);
    fprintf(stderr,"native timed IRQ restored %04x after %u steps\n",interrupted.pc,steps);
    assert(vdc->unavailable_words==0);
    for (unsigned i=0;i<THERON_V1_VDC_VRAM_WORDS;i++) {
        assert(vdc->vram[2*i]==0 && vdc->vram[2*i+1]==(i<2048u ? 1u : 0u));
    }
    for (unsigned i=0;i<512;i++) assert(vce.colors[i]==0);
    /* Continue the actual restored CPU, stack, mappings and devices. */
    assert(theron_v1_native_game_timed_enable_colors_wait(&game));
    bool saw_palette=false,saw_tiles=false,saw_colors=false;
    TheronV1ColdCpu colors_caller={0};
    for (unsigned i=0;i<200000 && host->cpu.pc!=0xe07b;i++) {
        saw_palette |= host->cpu.pc==0x447c;
        saw_tiles |= host->cpu.pc==0x4438;
        if (host->cpu.pc==0x40f7) { saw_colors=true; colors_caller=host->cpu; }
        uint16_t vector=0;
        TheronV1NativeGameTimedResult r=theron_v1_native_game_timed_step(
            &game,THERON_CPU_CLOCK_HIGH,8,&vector);
        if (r==THERON_NATIVE_GAME_TIMED_FRAME)
            assert(theron_v1_cold_stage2_timed_next_frame(timed));
        else if (r!=THERON_NATIVE_GAME_TIMED_STEP) {
            fprintf(stderr,"post RTI result=%d pc=%04x vector=%04x step=%u\n",r,host->cpu.pc,vector,i);
            abort();
        }
        int16_t stereo[THERON_V1_ADPCM_MIX_MAX*2];
        while (audio.pending) assert(theron_v1_adpcm_schedule_mix(&audio,stereo,THERON_V1_ADPCM_MIX_MAX));
    }
    assert(saw_palette && saw_tiles && saw_colors && host->cpu.pc==0xe07b);
    bool saw_wait=false,wait_irq=false;
    for (unsigned i=0;i<200000 && host->cpu.pc!=0x40fa;i++) {
        saw_wait |= host->cpu.pc==0xe3b5;
        uint16_t vector=0;
        TheronV1NativeGameTimedResult r=theron_v1_native_game_timed_step(
            &game,THERON_CPU_CLOCK_HIGH,8,&vector);
        wait_irq |= game.irq.entered;
        if (r==THERON_NATIVE_GAME_TIMED_FRAME)
            assert(theron_v1_cold_stage2_timed_next_frame(timed));
        else if (r==THERON_NATIVE_GAME_TIMED_SERVICE && host->cpu.pc==0xe07b) {}
        else if (r!=THERON_NATIVE_GAME_TIMED_STEP) {
            fprintf(stderr,"color wait result=%d pc=%04x vector=%04x step=%u\n",r,host->cpu.pc,vector,i);
            abort();
        }
        int16_t stereo[THERON_V1_ADPCM_MIX_MAX*2];
        while (audio.pending) assert(theron_v1_adpcm_schedule_mix(&audio,stereo,THERON_V1_ADPCM_MIX_MAX));
    }
    assert(saw_wait && wait_irq && host->cpu.pc==0x40fa && !timed->service_wait);
    assert(host->cpu.sp==colors_caller.sp && host->cpu.a==colors_caller.a &&
        host->cpu.x==colors_caller.x && host->cpu.y==colors_caller.y);
    fprintf(stderr,"post RTI completed live color wait %04x sp=%02x\n",host->cpu.pc,host->cpu.sp);
    /* The next startup BM_FILES wait runs on the same live clock.
     * Its SEI masks IRQs through CLI, whose effect is delayed past RTS. */
    uint16_t vector=0;
    TheronV1NativeGameTimedResult next=THERON_NATIVE_GAME_TIMED_STEP;
    for (unsigned i=0;i<100 && next==THERON_NATIVE_GAME_TIMED_STEP;i++) {
        next=theron_v1_native_game_timed_step(&game,THERON_CPU_CLOCK_HIGH,8,&vector);
        if (next==THERON_NATIVE_GAME_TIMED_FRAME) {
            assert(theron_v1_cold_stage2_timed_next_frame(timed));
            next=THERON_NATIVE_GAME_TIMED_STEP;
        }
    }
    assert(next==THERON_NATIVE_GAME_TIMED_SERVICE && host->cpu.pc==0xe057);
    unsigned speeds=0;
    TheronV1NativeBmCoordinator bm={0};
    assert(theron_v1_native_startup_bm_begin(&bm,timed,THERON_CPU_CLOCK_HIGH));
    uint8_t prefix_p=host->cpu.p;
    TheronV1NativeBmResult br=THERON_NATIVE_BM_STEP;
    bool saw_body=false,saw_files=false,saw_restore=false,saw_high=false;
    uint64_t body_clock=0;
    for (unsigned i=0;i<1000 && br!=THERON_NATIVE_BM_WAIT;i++) {
        saw_body |= host->cpu.pc==0xfc78;
        saw_files |= host->cpu.pc==0xfa75;
        saw_restore |= host->cpu.pc==0xfc7f;
        saw_high |= host->cpu.pc==0xfcab;
        if (host->cpu.pc==0xfc78) body_clock=timed->audio->line->master.elapsed_master;
        TheronV1CpuIrqSample sample;
        assert(sample_irq(&host->bus,prefix_p,&sample));
        uint16_t pc=host->cpu.pc;
        uint8_t p=host->cpu.p;
        br=theron_v1_native_bm_step(&bm,sample,speed_probe,&speeds,8);
        if (host->cpu.pc!=pc) prefix_p=p;
        if (br==THERON_NATIVE_BM_FRAME) assert(theron_v1_cold_stage2_timed_next_frame(timed));
        else assert(br==THERON_NATIVE_BM_STEP || br==THERON_NATIVE_BM_WAIT);
        int16_t stereo[THERON_V1_ADPCM_MIX_MAX*2];
        while (audio.pending) assert(theron_v1_adpcm_schedule_mix(&audio,stereo,THERON_V1_ADPCM_MIX_MAX));
    }
    assert(br==THERON_NATIVE_BM_WAIT && speeds==2 && host->cpu.pc==0xfcb8 && (host->cpu.p&4));
    assert(saw_body && saw_files && saw_restore && saw_high &&
        timed->audio->line->master.elapsed_master>body_clock && !host->bus.backup_enabled);
    uint64_t before_wait=timed->audio->line->master.elapsed_master;
    uint8_t previous=host->cpu.p;
    TheronV1ColdStage2TimedResult wait=THERON_STAGE2_TIMED_STEP;
    bool saw_cli=false;
    for (unsigned i=0;i<100000 && wait!=THERON_STAGE2_TIMED_READY;i++) {
        if (host->cpu.pc==0xfcd1) saw_cli=true;
        wait=theron_v1_cold_stage2_timed_startup_wait_step(timed,THERON_CPU_CLOCK_HIGH,8,&previous);
        if (wait==THERON_STAGE2_TIMED_FRAME) assert(theron_v1_cold_stage2_timed_next_frame(timed));
        else assert(wait==THERON_STAGE2_TIMED_STEP || wait==THERON_STAGE2_TIMED_READY);
        int16_t stereo[THERON_V1_ADPCM_MIX_MAX*2];
        while (audio.pending) assert(theron_v1_adpcm_schedule_mix(&audio,stereo,THERON_V1_ADPCM_MIX_MAX));
    }
    assert(wait==THERON_STAGE2_TIMED_READY && saw_cli && host->cpu.pc==0x42e3);
    assert(!(host->cpu.p&4) && !(previous&4) && !timed->service_wait &&
        timed->audio->line->master.elapsed_master>before_wait);
    assert(theron_v1_native_game_timed_service_resume(&game,previous));
    /* Continue the actual caller to BM_FREE. */
    next=THERON_NATIVE_GAME_TIMED_STEP;
    for (unsigned i=0;i<100 && next==THERON_NATIVE_GAME_TIMED_STEP;i++) {
        next=theron_v1_native_game_timed_step(&game,THERON_CPU_CLOCK_HIGH,8,&vector);
        if (next==THERON_NATIVE_GAME_TIMED_FRAME) {
            assert(theron_v1_cold_stage2_timed_next_frame(timed));
            next=THERON_NATIVE_GAME_TIMED_STEP;
        }
    }
    assert(next==THERON_NATIVE_GAME_TIMED_SERVICE && host->cpu.pc==0xe04b);
    speeds=0; bm=(TheronV1NativeBmCoordinator){0};
    assert(theron_v1_native_startup_bm_begin(&bm,timed,THERON_CPU_CLOCK_HIGH));
    prefix_p=host->cpu.p; br=THERON_NATIVE_BM_STEP;
    saw_body=false; saw_restore=false; saw_high=false; bool saw_free=false;
    for (unsigned i=0;i<1000 && br!=THERON_NATIVE_BM_WAIT;i++) {
        saw_body |= host->cpu.pc==0xfc78;
        saw_free |= host->cpu.pc==0xf8bb;
        saw_restore |= host->cpu.pc==0xfc7f;
        saw_high |= host->cpu.pc==0xfcab;
        TheronV1CpuIrqSample sample;
        assert(sample_irq(&host->bus,prefix_p,&sample));
        uint16_t pc=host->cpu.pc;
        uint8_t p=host->cpu.p;
        br=theron_v1_native_bm_step(&bm,sample,speed_probe,&speeds,8);
        if (host->cpu.pc!=pc) prefix_p=p;
        if (br==THERON_NATIVE_BM_FRAME) assert(theron_v1_cold_stage2_timed_next_frame(timed));
        else assert(br==THERON_NATIVE_BM_STEP || br==THERON_NATIVE_BM_WAIT);
        int16_t stereo[THERON_V1_ADPCM_MIX_MAX*2];
        while (audio.pending) assert(theron_v1_adpcm_schedule_mix(&audio,stereo,THERON_V1_ADPCM_MIX_MAX));
    }
    assert(br==THERON_NATIVE_BM_WAIT && speeds==2 && host->cpu.pc==0xfcb8);
    assert(saw_body && saw_free && saw_restore && saw_high && !host->bus.backup_enabled);
    wait=THERON_STAGE2_TIMED_STEP; previous=host->cpu.p;
    for (unsigned i=0;i<100000 && wait!=THERON_STAGE2_TIMED_READY;i++) {
        wait=theron_v1_cold_stage2_timed_startup_wait_step(timed,THERON_CPU_CLOCK_HIGH,8,&previous);
        if (wait==THERON_STAGE2_TIMED_FRAME) assert(theron_v1_cold_stage2_timed_next_frame(timed));
        else assert(wait==THERON_STAGE2_TIMED_STEP || wait==THERON_STAGE2_TIMED_READY);
        int16_t stereo[THERON_V1_ADPCM_MIX_MAX*2];
        while (audio.pending) assert(theron_v1_adpcm_schedule_mix(&audio,stereo,THERON_V1_ADPCM_MIX_MAX));
    }
    assert(wait==THERON_STAGE2_TIMED_READY && host->cpu.pc==0x4515 && host->cpu.a==0);
    assert(theron_v1_native_game_timed_service_resume(&game,previous));
    /* Execute the real startup BM_WRITE. Compare its live backup writes
     * against the independently implemented formatted-directory projection. */
    next=THERON_NATIVE_GAME_TIMED_STEP;
    for (unsigned i=0;i<100 && next==THERON_NATIVE_GAME_TIMED_STEP;i++) {
        next=theron_v1_native_game_timed_step(&game,THERON_CPU_CLOCK_HIGH,8,&vector);
        if (next==THERON_NATIVE_GAME_TIMED_FRAME) {
            assert(theron_v1_cold_stage2_timed_next_frame(timed));
            next=THERON_NATIVE_GAME_TIMED_STEP;
        }
    }
    assert(next==THERON_NATIVE_GAME_TIMED_SERVICE && host->cpu.pc==0xe051);
    assert(theron_v1_syscard_bm_write_supported(0xe051,&host->bus));
    uint8_t expected_backup[2048], expected_ram[8192];
    uint8_t *expected_cd=malloc(262144); assert(expected_cd);
    memcpy(expected_backup,backup,sizeof expected_backup);
    memcpy(expected_ram,ram,sizeof expected_ram);
    memcpy(expected_cd,cd,262144);
    TheronV1SceneColdMappedBus expected_bus=host->bus;
    expected_bus.storage.backup_ram=expected_backup;
    expected_bus.storage.main_ram=expected_ram;
    expected_bus.storage.cd_ram=expected_cd;
    expected_bus.validity=NULL;
    expected_bus.storage.read_other=read_io;
    expected_bus.storage.write_other=projection_write_io;
    expected_bus.storage.other_context=NULL;
    TheronV1BmWriteHandoff handoff;
    assert(theron_v1_syscard_bm_write_begin(0xe051,&expected_bus,&handoff)==THERON_V1_BM_WRITE_WAIT);
    free(expected_cd);
    speeds=0; bm=(TheronV1NativeBmCoordinator){0};
    assert(theron_v1_native_startup_bm_begin(&bm,timed,THERON_CPU_CLOCK_HIGH));
    prefix_p=host->cpu.p; br=THERON_NATIVE_BM_STEP;
    bool saw_write=false,saw_checksum=false,saw_copy=false;
    for (unsigned i=0;i<300000 && br!=THERON_NATIVE_BM_WAIT;i++) {
        saw_write |= host->cpu.pc==0xf958;
        saw_checksum |= host->cpu.pc==0xfa03;
        saw_copy |= host->cpu.pc==0xfd2c;
        TheronV1CpuIrqSample sample;
        assert(sample_irq(&host->bus,prefix_p,&sample));
        uint16_t pc=host->cpu.pc;
        uint8_t p=host->cpu.p;
        br=theron_v1_native_bm_step(&bm,sample,speed_probe,&speeds,8);
        if (host->cpu.pc!=pc) prefix_p=p;
        if (br==THERON_NATIVE_BM_FRAME) assert(theron_v1_cold_stage2_timed_next_frame(timed));
        else if (br!=THERON_NATIVE_BM_STEP && br!=THERON_NATIVE_BM_WAIT) {
            fprintf(stderr,"write result=%d pc=%04x step=%u\n",br,host->cpu.pc,i); abort();
        }
        int16_t stereo[THERON_V1_ADPCM_MIX_MAX*2];
        while (audio.pending) assert(theron_v1_adpcm_schedule_mix(&audio,stereo,THERON_V1_ADPCM_MIX_MAX));
    }
    assert(br==THERON_NATIVE_BM_WAIT && speeds==2 && saw_write && saw_checksum && saw_copy);
    assert(!host->bus.backup_enabled && !memcmp(backup,expected_backup,sizeof expected_backup));
    wait=THERON_STAGE2_TIMED_STEP; previous=host->cpu.p;
    for (unsigned i=0;i<100000 && wait!=THERON_STAGE2_TIMED_READY;i++) {
        wait=theron_v1_cold_stage2_timed_startup_wait_step(timed,THERON_CPU_CLOCK_HIGH,8,&previous);
        if (wait==THERON_STAGE2_TIMED_FRAME) assert(theron_v1_cold_stage2_timed_next_frame(timed));
        else assert(wait==THERON_STAGE2_TIMED_STEP || wait==THERON_STAGE2_TIMED_READY);
        int16_t stereo[THERON_V1_ADPCM_MIX_MAX*2];
        while (audio.pending) assert(theron_v1_adpcm_schedule_mix(&audio,stereo,THERON_V1_ADPCM_MIX_MAX));
    }
    assert(wait==THERON_STAGE2_TIMED_READY && host->cpu.a==0);
    assert(theron_v1_native_game_timed_service_resume(&game,previous));
    /* Restore the isolated controlled-test coordinator configuration. */
    assert(theron_v1_native_game_timed_bind(&game,timed,sample_irq,&host->bus,host->cpu.p));
    /* Exercise the live regional IRQ prologue with bytes projected from
     * the authenticated original track. CPU/stack/status are test inputs. */
    TheronV1SystemIrq1Source irq_source={0};
    assert(theron_v1_system_irq1_source_read(t2,n2,argv[2],&irq_source));
    uint16_t irq_pc=irq_source.jp ? 0x42bc : 0x42bf;
    size_t user=(irq_source.jp ? 0x81800u : 0x82000u)+(irq_pc&8191u);
    bool iso=!strcmp(argv[2],THERON_TRACK02_MD5_JP_ISO) ||
        !strcmp(argv[2],THERON_TRACK02_MD5_US_ISO);
    size_t raw=iso ? user-(irq_source.jp ? 224u : 225u)*2048u :
        (user/2048u)*2352u+16u+user%2048u;
    assert(raw+14<=n2);
    host->bus.mpr[0]=0xff; host->bus.mpr[1]=0xf8; host->bus.mpr[2]=0x68;
    for (unsigned i=0;i<14;i++)
        assert(theron_v1_scene_cold_bus_write(&host->bus,irq_pc+i,t2[raw+i]));
    for (unsigned branch=0;branch<2;branch++) {
        memset(&game.irq,0,sizeof game.irq);
        game.irq.entered=true; game.irq.dispatched=true;
        game.game_irq_base=0; game.game_irq_end=0; game.game_irq_remaining=0;
        host->cpu=(TheronV1ColdCpu){.pc=irq_pc,.a=0x81,.x=0x32,.y=0x64,.p=4,.sp=0xfc};
        assert(theron_v1_scene_cold_bus_write(&host->bus,0x21fd,0x21));
        assert(theron_v1_scene_cold_bus_write(&host->bus,0x21fe,0x34));
        assert(theron_v1_scene_cold_bus_write(&host->bus,0x21ff,0x12));
        timed->audio->line->display->status=branch ? 0 : 4;
        TheronV1NativeGameTimedResult result=THERON_NATIVE_GAME_TIMED_STEP;
        for (unsigned i=0;i<100 && game.irq.entered;i++) {
            uint16_t vector=0;
            result=theron_v1_native_game_timed_step(&game,THERON_CPU_CLOCK_HIGH,8,&vector);
            if (result==THERON_NATIVE_GAME_TIMED_FRAME)
                assert(theron_v1_cold_stage2_timed_next_frame(timed));
            else if (result==THERON_NATIVE_GAME_TIMED_IRQ_HANDLER) break;
            else assert(result==THERON_NATIVE_GAME_TIMED_STEP);
            int16_t stereo[THERON_V1_ADPCM_MIX_MAX*2];
            while (audio.pending) assert(theron_v1_adpcm_schedule_mix(&audio,stereo,THERON_V1_ADPCM_MIX_MAX));
        }
        if (branch) {
            assert(result==THERON_NATIVE_GAME_TIMED_IRQ_HANDLER);
            assert(host->cpu.pc==irq_pc+14 && host->cpu.sp==0xf9);
        } else {
            assert(!game.irq.entered && host->cpu.pc==0x1234 && host->cpu.p==0x21);
            assert(host->cpu.a==0x81 && host->cpu.x==0x32 && host->cpu.y==0x64 && host->cpu.sp==0xff);
        }
    }
    /* Project only authenticated original code into the live mapped bus.
     * CPU, gate and held-pad state are controlled test inputs. */
    TheronV1HostPadSource pad_source={0};
    TheronV1HostIrqTailSource tail_source={0};
    TheronV1NativeGameRasterSource raster_source={0};
    assert(theron_v1_host_pad_source_read(t2,n2,argv[2],&pad_source));
    assert(theron_v1_host_irq_tail_source_read(t2,n2,argv[2],&tail_source));
    assert(theron_v1_native_game_raster_source(t2,n2,argv[2],&raster_source));
    memset(&game.irq,0,sizeof game.irq);
    assert(theron_v1_native_game_timed_enable_raster(&game,&raster_source));
    assert(theron_v1_native_game_timed_enable_pad(&game,&pad_source,&tail_source));
    uint16_t entry=jp?0x4346:0x4349, sub=jp?0x44b0:0x44b6, gate=jp?0x4701:0x4707;
    uint16_t starts[]={entry,sub,gate}; unsigned lengths[]={9,55,11};
    for (unsigned k=0;k<3;k++) {
        size_t u=(jp ? 0x81800u : 0x82000u)+(starts[k]&8191u);
        size_t r=iso ? u-(jp ? 224u : 225u)*2048u : (u/2048u)*2352u+16u+u%2048u;
        assert(r+lengths[k]<=n2);
        for (unsigned j=0;j<lengths[k];j++)
            assert(theron_v1_scene_cold_bus_write(&host->bus,starts[k]+j,t2[r+j]));
    }
    for (unsigned gate_set=0;gate_set<3;gate_set++) {
        game.raster=(TheronV1NativeGameRaster){.host=host,.audio=timed->audio,
            .source=raster_source,.speed=THERON_CPU_CLOCK_HIGH,.active=true,.boundary=true};
        host->cpu=(TheronV1ColdCpu){.pc=entry,.p=4,.sp=0xf0};
        assert(theron_v1_scene_cold_bus_write(&host->bus,0x28b7,0xff));
        assert(theron_v1_scene_cold_bus_write(&host->bus,0x2922,gate_set?1:0));
        assert(theron_v1_scene_cold_bus_write(&host->bus,0x2927,0xff));
        assert(theron_v1_host_physical_pad_publish(&stage->runtime.pad,gate_set==2 ? 0x0f : 0,true));
        TheronV1NativeGameTimedResult result=THERON_NATIVE_GAME_TIMED_STEP;
        for (unsigned i=0;i<200;i++) {
            uint16_t vector=0;
            result=theron_v1_native_game_timed_step(&game,THERON_CPU_CLOCK_HIGH,8,&vector);
            if (result==THERON_NATIVE_GAME_TIMED_FRAME)
                assert(theron_v1_cold_stage2_timed_next_frame(timed));
            else if (result==THERON_NATIVE_GAME_TIMED_IRQ_HANDLER) break;
            else assert(result==THERON_NATIVE_GAME_TIMED_STEP);
            int16_t stereo[THERON_V1_ADPCM_MIX_MAX*2];
            while (audio.pending) assert(theron_v1_adpcm_schedule_mix(&audio,stereo,THERON_V1_ADPCM_MIX_MAX));
        }
        assert(result==THERON_NATIVE_GAME_TIMED_IRQ_HANDLER);
        assert(host->cpu.pc==(gate_set==2 ? 0xe000u : gate_set ? entry+9u : gate+9u));
        assert(host->cpu.sp==(gate_set==1 ? 0xf0u : 0xeeu));
        uint8_t v;
        assert(theron_v1_scene_cold_bus_read(&host->bus,0x28b7,&v) && v==(gate_set==2 ? 0xff : 0));
        assert(theron_v1_scene_cold_bus_read(&host->bus,0x2927,&v) && v==(gate_set==1 ? 0 : 0xff));
        game.pad_active=false; game.pad_boundary=false; game.pad_remaining=0;
    }
    /* Exercise the original two-nibble poll through the physical port.
     * Each single direction/button and several simultaneous inputs must
     * survive the active-low reads and be written to the game's $28B8.
     * $0F takes the source reset path and is covered above. */
    static const uint8_t held_inputs[]={
        0x00,0x01,0x02,0x04,0x08,0x10,0x20,0x40,0x80,
        0x11,0x22,0x44,0x88,0x91,0x62,0xab
    };
    for (unsigned input=0;input<sizeof held_inputs;input++) {
        game.raster=(TheronV1NativeGameRaster){.host=host,.audio=timed->audio,
            .source=raster_source,.speed=THERON_CPU_CLOCK_HIGH,.active=true,.boundary=true};
        host->cpu=(TheronV1ColdCpu){.pc=entry,.p=4,.sp=0xf0};
        assert(theron_v1_scene_cold_bus_write(&host->bus,0x28b8,(uint8_t)~held_inputs[input]));
        assert(theron_v1_scene_cold_bus_write(&host->bus,0x2922,0));
        assert(theron_v1_host_physical_pad_publish(&stage->runtime.pad,held_inputs[input],true));
        TheronV1NativeGameTimedResult result=THERON_NATIVE_GAME_TIMED_STEP;
        for (unsigned i=0;i<200;i++) {
            uint16_t vector=0;
            result=theron_v1_native_game_timed_step(&game,THERON_CPU_CLOCK_HIGH,8,&vector);
            if (result==THERON_NATIVE_GAME_TIMED_FRAME)
                assert(theron_v1_cold_stage2_timed_next_frame(timed));
            else if (result==THERON_NATIVE_GAME_TIMED_IRQ_HANDLER) break;
            else assert(result==THERON_NATIVE_GAME_TIMED_STEP);
            int16_t stereo[THERON_V1_ADPCM_MIX_MAX*2];
            while (audio.pending) assert(theron_v1_adpcm_schedule_mix(&audio,stereo,THERON_V1_ADPCM_MIX_MAX));
        }
        assert(result==THERON_NATIVE_GAME_TIMED_IRQ_HANDLER && host->cpu.pc==gate+9u);
        uint8_t polled=0;
        assert(theron_v1_scene_cold_bus_read(&host->bus,0x28b8,&polled));
        assert(polled==held_inputs[input]);
        game.pad_active=false; game.pad_boundary=false; game.pad_remaining=0;
    }
    /* Continue the live zero gate with authenticated joypad and mapper
     * code. Controlled RAM covers both call paths and the no-call path. */
    TheronV1NativeJoypadSource joy={0};
    assert(theron_v1_native_joypad_source_read(t2,n2,argv[2],&joy));
    assert(theron_v1_native_game_timed_enable_joypad(&game,&joy));
    uint16_t joy_pc=jp?0x470a:0x4710, map_pc=jp?0x4505:0x450b;
    uint16_t joy_starts[]={joy_pc,map_pc}; unsigned joy_lengths[]={30,10};
    for (unsigned k=0;k<2;k++) {
        size_t u=(jp ? 0x81800u : 0x82000u)+(joy_starts[k]&8191u);
        size_t r=iso ? u-(jp ? 224u : 225u)*2048u : (u/2048u)*2352u+16u+u%2048u;
        assert(r+joy_lengths[k]<=n2);
        for (unsigned j=0;j<joy_lengths[k];j++)
            assert(theron_v1_scene_cold_bus_write(&host->bus,joy_starts[k]+j,t2[r+j]));
    }
    for (unsigned route=0;route<3;route++) {
        game.pad_active=true; game.pad_boundary=true; game.pad_speed=THERON_CPU_CLOCK_HIGH;
        game.joy_active=false; game.joy_boundary=false;
        memset(&game.map,0,sizeof game.map);
        host->cpu=(TheronV1ColdCpu){.pc=joy_pc,.p=4,.sp=0xf0};
        host->bus.mpr[6]=0x70;
        assert(theron_v1_scene_cold_bus_write(&host->bus,0x2000,0x7d));
        assert(theron_v1_scene_cold_bus_write(&host->bus,0x290d,route==0 ? 1 : 0));
        assert(theron_v1_scene_cold_bus_write(&host->bus,0x28b8,route==1 ? 0 : 0x11));
        assert(theron_v1_scene_cold_bus_write(&host->bus,0x2922,0));
        uint64_t ticks=timed->audio->line->master.elapsed_master;
        TheronV1NativeGameTimedResult result=THERON_NATIVE_GAME_TIMED_STEP;
        for (unsigned i=0;i<100;i++) {
            uint16_t vector=0;
            result=theron_v1_native_game_timed_step(&game,THERON_CPU_CLOCK_HIGH,8,&vector);
            if (result==THERON_NATIVE_GAME_TIMED_FRAME)
                assert(theron_v1_cold_stage2_timed_next_frame(timed));
            else if (result==THERON_NATIVE_GAME_TIMED_IRQ_HANDLER) break;
            else assert(result==THERON_NATIVE_GAME_TIMED_STEP);
            int16_t stereo[THERON_V1_ADPCM_MIX_MAX*2];
            while (audio.pending) assert(theron_v1_adpcm_schedule_mix(&audio,stereo,THERON_V1_ADPCM_MIX_MAX));
        }
        assert(result==THERON_NATIVE_GAME_TIMED_IRQ_HANDLER);
        assert(host->cpu.pc==(route==2 ? joy_pc+30u : jp ? 0xd26bu : 0xd279u));
        assert(host->cpu.sp==(route==2 ? 0xf0u : 0xeeu));
        assert(host->bus.mpr[6]==(route==2 ? 0x70u : 0x80u));
        assert(timed->audio->line->master.elapsed_master==ticks+(route==0 ? 59u : route==1 ? 66u : 30u)*3u);
    }
    /* Controlled live-bus fixture for the authenticated $A097 fragment.
     * CPU inputs are explicit test inputs; this is not a boot snapshot. */
    TheronV1NativeScenePreludeSource prelude={0};
    TheronV1SceneA097Source projection={0};
    assert(theron_v1_native_scene_prelude_read(t2,n2,argv[2],&prelude));
    assert(theron_v1_scene_a097_read(t2,n2,argv[2],&projection));
    host->bus.mpr[1]=0xf8; host->bus.mpr[2]=0x68; host->bus.mpr[5]=0x70;
    for (unsigned i=0;i<sizeof prelude.prelude;i++)
        assert(theron_v1_scene_cold_bus_write(&host->bus,0xa097u+i,prelude.prelude[i]));
    for (unsigned i=0;i<sizeof prelude.mapper;i++)
        assert(theron_v1_scene_cold_bus_write(&host->bus,prelude.mapper_pc+i,prelude.mapper[i]));
    for (unsigned i=0;i<2;i++)
        assert(theron_v1_scene_cold_bus_write(&host->bus,0x411du+i,projection.fill_pair[i]));
    assert(theron_v1_scene_cold_bus_write(&host->bus,0x2000,0x68));
    assert(theron_v1_scene_cold_bus_write(&host->bus,0x2040,2));
    assert(theron_v1_scene_cold_bus_write(&host->bus,0x2041,3));
    assert(theron_v1_scene_cold_bus_write(&host->bus,0x203f,1));
    host->cpu=(TheronV1ColdCpu){.pc=0xa097,.a=0x5a,.x=0x34,.y=0x12,.p=4,.sp=0xf0};
    unsigned samples=0;
    assert(theron_v1_native_game_timed_bind(&game,timed,count_irq,&samples,host->cpu.p));
    TheronV1NativeScenePreludeSource invalid={0};
    assert(!theron_v1_native_game_timed_enable_scene_prelude(&game,&invalid));
    assert(theron_v1_native_game_timed_enable_scene_prelude(&game,&prelude));
    uint64_t start=timed->audio->line->master.elapsed_master;
    TheronV1NativeGameTimedResult scene=THERON_NATIVE_GAME_TIMED_STEP;
    for (unsigned i=0;i<200 && scene!=THERON_NATIVE_GAME_TIMED_SCENE_CALL;i++) {
        uint16_t scene_vector=0;
        scene=theron_v1_native_game_timed_step(&game,THERON_CPU_CLOCK_HIGH,8,&scene_vector);
        if (scene==THERON_NATIVE_GAME_TIMED_FRAME)
            assert(theron_v1_cold_stage2_timed_next_frame(timed));
        else assert(scene==THERON_NATIVE_GAME_TIMED_STEP || scene==THERON_NATIVE_GAME_TIMED_SCENE_CALL);
        int16_t stereo[THERON_V1_ADPCM_MIX_MAX*2];
        while (audio.pending) assert(theron_v1_adpcm_schedule_mix(&audio,stereo,THERON_V1_ADPCM_MIX_MAX));
    }
    assert(scene==THERON_NATIVE_GAME_TIMED_SCENE_CALL && host->cpu.pc==0xa000);
    assert(host->cpu.sp==0xee && host->cpu.x==0x34 && host->cpu.y==0x12);
    assert(ram[0x1ef]==0xc8 && ram[0x1f0]==0xa0);
    assert(samples>=20 && timed->audio->line->master.elapsed_master>start);
    uint64_t end=timed->audio->line->master.elapsed_master;
    uint16_t scene_vector=0;
    assert(theron_v1_native_game_timed_step(&game,THERON_CPU_CLOCK_HIGH,8,&scene_vector)==
        THERON_NATIVE_GAME_TIMED_SCENE_CALL);
    assert(timed->audio->line->master.elapsed_master==end);
    /* Continue the same source fragment through the camera and tile lookup.
     * The fixture supplies a controlled mapped tile-pointer table. */
    TheronV1NativeSceneA000Source call={0};
    TheronV1NativeSceneCameraSource camera={0};
    TheronV1NativeSceneTileGateSource tile_gate={0};
    TheronV1NativeSceneTileLookupSource lookup={0};
    TheronV1NativeSceneA000ReturnSource scene_return={0};
    TheronV1NativeSceneFlagMapSource scene_flag_map={0};
    TheronV1SceneA000Source inline_source={0};
    assert(theron_v1_native_scene_a000_read(t2,n2,argv[2],&call));
    assert(theron_v1_native_scene_a000_return_read(t2,n2,argv[2],&scene_return));
    assert(theron_v1_native_scene_flag_map_read(t2,n2,argv[2],&scene_flag_map));
    assert(theron_v1_native_scene_camera_read(t2,n2,argv[2],&camera));
    assert(theron_v1_native_scene_tile_gate_read(t2,n2,argv[2],&tile_gate));
    assert(theron_v1_native_scene_tile_lookup_read(t2,n2,argv[2],&lookup));
    assert(theron_v1_scene_a000_read(t2,n2,argv[2],&inline_source));
#define BLOCK(addr,bytes) do { \
    for (unsigned j=0;j<sizeof(bytes);j++) \
        assert(theron_v1_scene_cold_bus_write(&host->bus,(uint16_t)((addr)+j),(bytes)[j])); \
} while (0)
    BLOCK(0xa000,call.entry); BLOCK(call.helper_pc,call.inline_helper);
    BLOCK(0xa010,scene_return.entry); BLOCK(scene_return.helper_pc,scene_return.helper);
    BLOCK(0xa0cb,prelude.tail);
    BLOCK(0xa1be,scene_flag_map.setup);
    BLOCK(scene_flag_map.pc,scene_flag_map.code);
    BLOCK(scene_flag_map.map_pc,scene_flag_map.map);
    BLOCK(camera.transform_pc,camera.transform);
    BLOCK(camera.transform_pc+26u,camera.directions);
    BLOCK(camera.transform_pc+34u,camera.adjacent);
    BLOCK(tile_gate.gate_pc,tile_gate.gate); BLOCK(tile_gate.gate_pc-0x13fu,tile_gate.bounds);
    BLOCK(lookup.lookup_pc,lookup.lookup); BLOCK(lookup.normalize_pc,lookup.normalize);
    BLOCK(lookup.mapper_pc,lookup.mapper);
#undef BLOCK
    assert(theron_v1_scene_cold_bus_write(&host->bus,0xa0c9,inline_source.calls[0][3]));
    assert(theron_v1_scene_cold_bus_write(&host->bus,0xa0ca,inline_source.calls[0][4]));
    assert(theron_v1_scene_cold_bus_write(&host->bus,0x202d,127));
    assert(theron_v1_scene_cold_bus_write(&host->bus,0x202e,127));
    assert(theron_v1_scene_cold_bus_write(&host->bus,0x202a,0));
    assert(theron_v1_scene_cold_bus_write(&host->bus,0x202b,0x22));
    assert(theron_v1_scene_cold_bus_write(&host->bus,0x202c,8));
    for (unsigned i=0;i<128;i++) {
        assert(theron_v1_scene_cold_bus_write(&host->bus,(uint16_t)(0x2200u+2u*i),0));
        assert(theron_v1_scene_cold_bus_write(&host->bus,(uint16_t)(0x2201u+2u*i),0x60));
    }
    /* The main-loop owner must use the live timer, stack and region-specific
     * JSR operands. External service bodies are owned by the caller. */
    TheronV1NativeSceneMainSource main_gate={0};
    assert(theron_v1_native_scene_main_read(t2,n2,argv[2],&main_gate));
    project(&host->bus,t2,n2,jp,iso,0x68,jp?0x4210u:0x4213u,13,2);
    project(&host->bus,t2,n2,jp,iso,0x68,jp?0x5d7bu:0x5d7du,16,2);
    for (unsigned i=0;i<sizeof main_gate.main;i++)
        assert(theron_v1_scene_cold_bus_write(&host->bus,(uint16_t)(0x4050u+i),main_gate.main[i]));
    for (unsigned i=0;i<sizeof main_gate.wait;i++)
        assert(theron_v1_scene_cold_bus_write(&host->bus,(uint16_t)(main_gate.wait_pc+i),main_gate.wait[i]));
    for (unsigned i=0;i<sizeof main_gate.display;i++)
        assert(theron_v1_scene_cold_bus_write(&host->bus,(uint16_t)(main_gate.display_pc+i),main_gate.display[i]));
    assert(theron_v1_scene_cold_bus_write(&host->bus,0x2044,0));
    assert(theron_v1_scene_cold_bus_write(&host->bus,0x20db,0));
    assert(theron_v1_scene_cold_bus_write(&host->bus,0x2dfa,0));
    assert(theron_v1_scene_cold_bus_write(&host->bus,0x2dfb,0));
    assert(theron_v1_scene_cold_bus_write(&host->bus,0x28b7,0));
    host->cpu=(TheronV1ColdCpu){.pc=0x4050,.p=4,.sp=0xf0};
    unsigned main_samples=0,main_calls=0,compares=0;
    assert(theron_v1_native_game_timed_bind(&game,timed,count_irq,&main_samples,host->cpu.p));
    assert(theron_v1_native_game_timed_enable_scene_prelude(&game,&prelude));
    TheronV1NativeSceneMainSource invalid_main={0};
    assert(!theron_v1_native_game_timed_enable_scene_main(&game,&invalid_main));
    assert(theron_v1_native_game_timed_enable_scene_main(&game,&main_gate));
    /* Exercise the real outline-end TII through the timed game owner.
     * The selected source is main RAM and the operation may cross frames. */
    for (unsigned low=0;low<2;low++) {
        TheronV1CpuClockSpeed speed_mode=low ? THERON_CPU_CLOCK_LOW : THERON_CPU_CLOCK_HIGH;
        TheronV1NativeGameTimed saved_game=game;
        TheronV1ColdCpu saved_cpu=host->cpu;
        uint8_t saved_ram[8192],saved_mpr5=host->bus.mpr[5];
        memcpy(saved_ram,ram,sizeof saved_ram);
        uint16_t pc=jp ? 0xbab4u : 0xbb37u, src=jp ? 0x2f2cu : 0x2f09u;
        host->bus.mpr[5]=0x70;
        project(&host->bus,t2,n2,jp,iso,0x70,pc,11,5);
        for (unsigned j=0;j<21;j++) {
            assert(theron_v1_scene_cold_bus_write(&host->bus,(uint16_t)(src+j),(uint8_t)(0x40u+j)));
            assert(theron_v1_scene_cold_bus_write(&host->bus,(uint16_t)(0x20a7u+j),0));
        }
        host->cpu=(TheronV1ColdCpu){.pc=pc,.p=4,.sp=0xe0,.a=0x31,.x=0x42,.y=0x53};
        game.scene_main_active=true;
        unsigned samples=main_samples;
        uint64_t start=timed->audio->line->master.elapsed_master;
        uint16_t vector=0;
        assert(theron_v1_native_game_timed_step(&game,speed_mode,8,&vector)==
            THERON_NATIVE_GAME_TIMED_STEP);
        assert(game.scene_tii.active && main_samples==samples+1 && host->cpu.pc==pc);
        for (unsigned i=0;game.scene_tii.active && i<10000;i++) {
            TheronV1NativeGameTimedResult r=theron_v1_native_game_timed_step(
                &game,speed_mode,8,&vector);
            assert(r==THERON_NATIVE_GAME_TIMED_STEP || r==THERON_NATIVE_GAME_TIMED_FRAME);
            if (r==THERON_NATIVE_GAME_TIMED_FRAME)
                assert(theron_v1_cold_stage2_timed_next_frame(timed));
            int16_t stereo[THERON_V1_ADPCM_MIX_MAX*2];
            while (audio.pending) assert(theron_v1_adpcm_schedule_mix(&audio,stereo,THERON_V1_ADPCM_MIX_MAX));
        }
        assert(!game.scene_tii.active && main_samples==samples+1);
        assert(timed->audio->line->master.elapsed_master-start==143u*(low ? 12u : 3u));
        assert(host->cpu.pc==pc+7u && host->cpu.sp==0xe0 && host->cpu.p==4 &&
            host->cpu.a==0x31 && host->cpu.x==0x42 && host->cpu.y==0x53);
        for (unsigned j=0;j<21;j++) {
            uint8_t v=0;
            assert(theron_v1_scene_cold_bus_read(&host->bus,(uint16_t)(0x20a7u+j),&v));
            assert(v==(uint8_t)(0x40u+j));
        }
        host->cpu.pc=pc;
        assert(theron_v1_scene_cold_bus_write(&host->bus,pc,0));
        assert(theron_v1_native_game_timed_step(&game,speed_mode,8,&vector)==
            THERON_NATIVE_GAME_TIMED_FAILED);
        assert(theron_v1_scene_cold_bus_write(&host->bus,pc,main_gate.outline_end[0]));
        memcpy(ram,saved_ram,sizeof saved_ram);
        host->bus.mpr[5]=saved_mpr5;
        host->cpu=saved_cpu;
        game=saved_game;
    }
    uint8_t saved_main_ram[8192];
    memcpy(saved_main_ram,ram,sizeof saved_main_ram);
    TheronV1NativeMainInitSource init={0},bad_init={0};
    assert(theron_v1_native_main_init_read(t2,n2,argv[2],&init));
    assert(!theron_v1_native_game_timed_enable_scene_init(&game,&bad_init));
    /* First exercise external-service fallback without the initializer. */
    project(&host->bus,t2,n2,jp,iso,0x68,0x411f,sizeof init.main,2);
    project(&host->bus,t2,n2,jp,iso,0x68,init.wrapper_pc,sizeof init.wrapper,2);
    project(&host->bus,t2,n2,jp,iso,0x68,init.palette_pc,sizeof init.palette,2);
    project(&host->bus,t2,n2,jp,iso,0x68,init.mapper_pc,sizeof init.mapper,2);
    project(&host->bus,t2,n2,jp,iso,0x6f,0xd570,sizeof init.first,6);
    project(&host->bus,t2,n2,jp,iso,0x6d,0xc000,8192,6);
    project(&host->bus,t2,n2,jp,iso,0x68,jp?0x47d3u:0x47d9u,15,2);
    project(&host->bus,t2,n2,jp,iso,0x68,jp?0x4835u:0x483bu,6,2);
    project(&host->bus,t2,n2,jp,iso,0x74,0x6000,8192,3);
    host->bus.mpr[6]=0x6b;
    assert(theron_v1_scene_cold_bus_write(&host->bus,0x2929,0));
    assert(theron_v1_scene_cold_bus_write(&host->bus,0x21f1,0x66));
    assert(theron_v1_scene_cold_bus_write(&host->bus,0x21f2,0x40));
    host->bus.mpr[6]=0x69;
    host->bus.mpr[2]=0x80;
    assert(!theron_v1_native_game_timed_scene_main_handoff(&game,host->cpu.p));
    host->bus.mpr[2]=0x68;
    assert(theron_v1_native_game_timed_scene_main_handoff(&game,host->cpu.p));
    game.direction_source.jp=jp; /* Region for the controlled main/far fixture. */
    bool main_reached=false;
    for (unsigned i=0;i<1000;i++) {
        uint16_t vector=0;
        TheronV1NativeGameTimedResult mr=theron_v1_native_game_timed_step(
            &game,THERON_CPU_CLOCK_HIGH,8,&vector);
        if (host->cpu.pc==main_gate.wait_pc+5u && ++compares==3u)
            assert(theron_v1_scene_cold_bus_write(&host->bus,0x28b7,1));
        if (mr==THERON_NATIVE_GAME_TIMED_MAIN_CALL) {
            ++main_calls;
            if (main_calls==1) assert(host->cpu.pc==0x411f);
            if (main_calls==2) assert(host->cpu.pc==(main_gate.display_pc==0x4222 ? 0x45dd : 0x45e3));
            if (main_calls==3) assert(host->cpu.pc==(jp ? 0x4f6e : 0x4f73));
            assert(!theron_v1_native_game_timed_scene_main_resume(&game,host->cpu.p));
            uint64_t paused=timed->audio->line->master.elapsed_master;
            assert(theron_v1_native_game_timed_step(&game,THERON_CPU_CLOCK_HIGH,8,&vector)==
                THERON_NATIVE_GAME_TIMED_MAIN_CALL);
            assert(timed->audio->line->master.elapsed_master==paused);
            /* Test-only RTS effect for these external service boundaries. */
            uint8_t lo,hi;
            ++host->cpu.sp;
            assert(theron_v1_scene_cold_bus_read(&host->bus,0x2100u|host->cpu.sp,&lo));
            ++host->cpu.sp;
            assert(theron_v1_scene_cold_bus_read(&host->bus,0x2100u|host->cpu.sp,&hi));
            host->cpu.pc=(uint16_t)(((unsigned)hi<<8|lo)+1u);
            if (main_calls==2) host->cpu.pc+=2; /* Inline far-call descriptor. */
            assert(theron_v1_native_game_timed_scene_main_resume(&game,host->cpu.p));
        } else if (mr==THERON_NATIVE_GAME_TIMED_FRAME)
            assert(theron_v1_cold_stage2_timed_next_frame(timed));
        else assert(mr==THERON_NATIVE_GAME_TIMED_STEP);
        int16_t stereo[THERON_V1_ADPCM_MIX_MAX*2];
        while (audio.pending) assert(theron_v1_adpcm_schedule_mix(&audio,stereo,THERON_V1_ADPCM_MIX_MAX));
        if (host->cpu.pc==0xa097u) { main_reached=true; break; }
    }
    assert(main_reached && main_calls==3 && !game.scene_main_active && host->bus.mpr[5]==0x70);
    if (!jp) {
        /* $40FE is a far trampoline with an inline $B342 descriptor.
         * The timed main owner must retain the live JSR frame for init. */
        host->bus.mpr[2]=0x68; host->bus.mpr[6]=0x69;
        project(&host->bus,t2,n2,false,iso,0x68,0x4089,sizeof main_gate.us_loop_tail,2);
        project(&host->bus,t2,n2,false,iso,0x68,0x45e3,77,2);
        host->cpu=(TheronV1ColdCpu){.pc=0x40fe,.sp=0xff,.p=3};
        assert(theron_v1_native_game_timed_bind(&game,timed,count_irq,&main_samples,host->cpu.p));
        assert(theron_v1_native_game_timed_enable_scene_prelude(&game,&prelude));
        assert(theron_v1_native_game_timed_enable_scene_main(&game,&main_gate));
        assert(theron_v1_native_game_timed_enable_scene_init(&game,&init));
        game.direction_source.jp=false; game.scene_main_active=true;
        uint16_t vector=0;
        assert(theron_v1_native_game_timed_step(&game,THERON_CPU_CLOCK_HIGH,10000,&vector)==
            THERON_NATIVE_GAME_TIMED_STEP);
        assert(game.scene_init_active && !game.scene_main_active &&
            !game.scene_main_waiting && game.scene_init_outer_pc==0x4103 &&
            game.scene_init_outer_sp==0xff && host->cpu.pc==0x45e3 && host->cpu.sp==0xfd);
        uint8_t lo,hi;
        assert(theron_v1_scene_cold_bus_read(&host->bus,0x21fe,&lo) &&
            theron_v1_scene_cold_bus_read(&host->bus,0x21ff,&hi) &&
            lo==0x00 && hi==0x41);
    }
    /* The main-loop palette call shares the initialization selector.
     * Exercise both the unchanged and changed direction paths. */
    for (unsigned changed=0;changed<2;changed++) {
        uint16_t clear=jp?0x4835u:0x483bu;
        project(&host->bus,t2,n2,jp,iso,0x68,init.palette_pc,sizeof init.palette,2);
        project(&host->bus,t2,n2,jp,iso,0x68,init.mapper_pc,sizeof init.mapper,2);
        host->bus.mpr[2]=0x68; host->bus.mpr[6]=0x69;
        assert(theron_v1_scene_cold_bus_write(&host->bus,0x2000,0x68));
        assert(theron_v1_scene_cold_bus_write(&host->bus,0x2029,changed?1:2));
        assert(theron_v1_scene_cold_bus_write(&host->bus,0x21ef,0x66));
        assert(theron_v1_scene_cold_bus_write(&host->bus,0x21f0,0x40));
        host->cpu=(TheronV1ColdCpu){.pc=(uint16_t)(clear+2u),.p=4,.sp=0xee,.x=2};
        assert(theron_v1_native_game_timed_bind(&game,timed,count_irq,&main_samples,host->cpu.p));
        assert(theron_v1_native_game_timed_enable_scene_prelude(&game,&prelude));
        assert(theron_v1_native_game_timed_enable_scene_main(&game,&main_gate));
        assert(theron_v1_native_game_timed_enable_scene_init(&game,&init));
        game.direction_source.jp=jp;
        game.scene_main_active=true;
        unsigned steps=0; bool entered=false;
        while ((!entered || game.scene_init_active) && steps++<200) {
            uint16_t vector=0;
            TheronV1NativeGameTimedResult r=theron_v1_native_game_timed_step(
                &game,THERON_CPU_CLOCK_HIGH,8,&vector);
            assert(r==THERON_NATIVE_GAME_TIMED_STEP || r==THERON_NATIVE_GAME_TIMED_FRAME);
            if (r==THERON_NATIVE_GAME_TIMED_FRAME)
                assert(theron_v1_cold_stage2_timed_next_frame(timed));
            int16_t stereo[THERON_V1_ADPCM_MIX_MAX*2];
            while (audio.pending) assert(theron_v1_adpcm_schedule_mix(&audio,stereo,THERON_V1_ADPCM_MIX_MAX));
            entered|=game.scene_init_active;
        }
        assert(steps<200 && entered && game.scene_main_active &&
            host->cpu.pc==clear+5u && host->cpu.sp==0xee);
        uint8_t direction=0;
        assert(theron_v1_scene_cold_bus_read(&host->bus,0x2029,&direction) && direction==2);
        /* Follow the actual RTS, main-loop branch and display mapper to
         * the next $A097 handoff without replacing any CPU instruction. */
        assert(theron_v1_scene_cold_bus_write(&host->bus,0x2044,0xff));
        assert(theron_v1_scene_cold_bus_write(&host->bus,0x20db,0));
        assert(theron_v1_scene_cold_bus_write(&host->bus,jp?0x2dfau:0x2dfbu,0));
        unsigned continuation=0;
        while (host->cpu.pc!=0xa097u && continuation++<100u) {
            uint16_t vector=0;
            TheronV1NativeGameTimedResult r=theron_v1_native_game_timed_step(
                &game,THERON_CPU_CLOCK_HIGH,8,&vector);
            assert(r==THERON_NATIVE_GAME_TIMED_STEP || r==THERON_NATIVE_GAME_TIMED_FRAME);
            if (r==THERON_NATIVE_GAME_TIMED_FRAME)
                assert(theron_v1_cold_stage2_timed_next_frame(timed));
            int16_t stereo[THERON_V1_ADPCM_MIX_MAX*2];
            while (audio.pending) assert(theron_v1_adpcm_schedule_mix(&audio,stereo,THERON_V1_ADPCM_MIX_MAX));
        }
        assert(continuation<100u && host->cpu.pc==0xa097u && !game.scene_main_active);
        project(&host->bus,t2,n2,jp,iso,0x70,0xa097,sizeof prelude.prelude,5);
        project(&host->bus,t2,n2,jp,iso,0x68,prelude.mapper_pc,sizeof prelude.mapper,2);
        TheronV1NativeSceneA000Source call={0};
        TheronV1NativeSceneCameraSource camera={0};
        TheronV1NativeSceneTileGateSource gate={0};
        TheronV1NativeSceneTileLookupSource lookup={0};
        assert(theron_v1_native_scene_a000_read(t2,n2,argv[2],&call));
        assert(theron_v1_native_scene_camera_read(t2,n2,argv[2],&camera));
        assert(theron_v1_native_scene_tile_gate_read(t2,n2,argv[2],&gate));
        assert(theron_v1_native_scene_tile_lookup_read(t2,n2,argv[2],&lookup));
        assert(theron_v1_native_game_timed_enable_scene_chain(&game,&call,&camera,&gate,&lookup));
        TheronV1NativeSceneA000ReturnSource ret={0};
        assert(theron_v1_native_scene_a000_return_read(t2,n2,argv[2],&ret));
        assert(theron_v1_native_game_timed_enable_scene_tail(&game,&ret));
        TheronV1NativeSceneFlagMapSource flags={0};
        assert(theron_v1_native_scene_flag_map_read(t2,n2,argv[2],&flags));
        assert(theron_v1_native_game_timed_enable_scene_setup(&game,&flags));
        for(unsigned j=0;j<sizeof prelude.tail;j++)
            assert(theron_v1_scene_cold_bus_write(&host->bus,0xa0cbu+j,prelude.tail[j]));
        for(unsigned j=0;j<sizeof camera.transform;j++)
            assert(theron_v1_scene_cold_bus_write(&host->bus,camera.transform_pc+j,camera.transform[j]));
        for(unsigned j=0;j<sizeof camera.directions;j++)
            assert(theron_v1_scene_cold_bus_write(&host->bus,camera.transform_pc+26u+j,camera.directions[j]));
        for(unsigned j=0;j<sizeof camera.adjacent;j++)
            assert(theron_v1_scene_cold_bus_write(&host->bus,camera.transform_pc+34u+j,camera.adjacent[j]));
        for(unsigned j=0;j<sizeof ret.entry;j++)
            assert(theron_v1_scene_cold_bus_write(&host->bus,0xa010u+j,ret.entry[j]));
        for(unsigned j=0;j<sizeof ret.helper;j++)
            assert(theron_v1_scene_cold_bus_write(&host->bus,ret.helper_pc+j,ret.helper[j]));
        for(unsigned j=0;j<sizeof gate.gate;j++)
            assert(theron_v1_scene_cold_bus_write(&host->bus,gate.gate_pc+j,gate.gate[j]));
        for(unsigned j=0;j<sizeof gate.bounds;j++)
            assert(theron_v1_scene_cold_bus_write(&host->bus,gate.gate_pc-0x13fu+j,gate.bounds[j]));
        assert(theron_v1_scene_cold_bus_write(&host->bus,0x203f,1));
        assert(theron_v1_scene_cold_bus_write(&host->bus,0x2040,2));
        assert(theron_v1_scene_cold_bus_write(&host->bus,0x2041,3));
        assert(theron_v1_scene_cold_bus_write(&host->bus,0x202d,127));
        assert(theron_v1_scene_cold_bus_write(&host->bus,0x202e,127));
        assert(theron_v1_scene_cold_bus_write(&host->bus,0x202a,0));
        assert(theron_v1_scene_cold_bus_write(&host->bus,0x202b,0x22));
        assert(theron_v1_scene_cold_bus_write(&host->bus,0x202c,8));
        for(unsigned j=0;j<sizeof call.entry;j++)
            assert(theron_v1_scene_cold_bus_write(&host->bus,0xa000u+j,call.entry[j]));
        for(unsigned j=0;j<sizeof call.inline_helper;j++)
            assert(theron_v1_scene_cold_bus_write(&host->bus,call.helper_pc+j,call.inline_helper[j]));
        unsigned prelude_steps=0;
        while (game.scene_phase!=2 && prelude_steps++<100u) {
            uint16_t vector=0;
            TheronV1NativeGameTimedResult r=theron_v1_native_game_timed_step(
                &game,THERON_CPU_CLOCK_HIGH,8,&vector);
            assert(r==THERON_NATIVE_GAME_TIMED_STEP || r==THERON_NATIVE_GAME_TIMED_FRAME);
            if (r==THERON_NATIVE_GAME_TIMED_FRAME)
                assert(theron_v1_cold_stage2_timed_next_frame(timed));
            int16_t stereo[THERON_V1_ADPCM_MIX_MAX*2];
            while (audio.pending) assert(theron_v1_adpcm_schedule_mix(&audio,stereo,THERON_V1_ADPCM_MIX_MAX));
        }
        assert(prelude_steps<100u && host->cpu.pc==call.camera_pc);
        uint8_t lo,hi;
        assert(theron_v1_scene_cold_bus_read(&host->bus,0x2100u|(uint8_t)(host->cpu.sp+1u),&lo));
        assert(theron_v1_scene_cold_bus_read(&host->bus,0x2100u|(uint8_t)(host->cpu.sp+2u),&hi));
        assert((lo|((unsigned)hi<<8))==0xa00fu);
        unsigned camera_steps=0;
        while (game.scene_phase!=8u && camera_steps++<10000u) {
            uint16_t vector=0;
            TheronV1NativeGameTimedResult r=theron_v1_native_game_timed_step(
                &game,THERON_CPU_CLOCK_HIGH,8,&vector);
            assert(r==THERON_NATIVE_GAME_TIMED_STEP || r==THERON_NATIVE_GAME_TIMED_FRAME);
            if (r==THERON_NATIVE_GAME_TIMED_FRAME)
                assert(theron_v1_cold_stage2_timed_next_frame(timed));
            int16_t stereo[THERON_V1_ADPCM_MIX_MAX*2];
            while (audio.pending) assert(theron_v1_adpcm_schedule_mix(&audio,stereo,THERON_V1_ADPCM_MIX_MAX));
        }
        assert(camera_steps<10000u && game.scene_phase==8u && host->cpu.pc==0xa0cbu);
        unsigned setup_steps=0;
        while (game.scene_phase!=9u && setup_steps++<100000u) {
            uint16_t vector=0;
            TheronV1NativeGameTimedResult r=theron_v1_native_game_timed_step(
                &game,THERON_CPU_CLOCK_HIGH,8,&vector);
            assert(r==THERON_NATIVE_GAME_TIMED_STEP || r==THERON_NATIVE_GAME_TIMED_FRAME);
            if (r==THERON_NATIVE_GAME_TIMED_FRAME)
                assert(theron_v1_cold_stage2_timed_next_frame(timed));
            int16_t stereo[THERON_V1_ADPCM_MIX_MAX*2];
            while (audio.pending) assert(theron_v1_adpcm_schedule_mix(&audio,stereo,THERON_V1_ADPCM_MIX_MAX));
        }
        assert(setup_steps<100000u && game.scene_phase==9u && host->cpu.pc==0xa1beu);

    }
    /* Run the same live gate with the initializer enabled. The first draw
     * service boundary carries the actual nested JSR frame. */
    host->cpu=(TheronV1ColdCpu){.pc=0x4050,.p=4,.sp=0xf0,.x=3};
    assert(theron_v1_scene_cold_bus_write(&host->bus,0x28b7,0));
    assert(theron_v1_scene_cold_bus_write(&host->bus,0x2044,0));
    assert(theron_v1_native_game_timed_bind(&game,timed,count_irq,&main_samples,host->cpu.p));
    assert(theron_v1_native_game_timed_enable_scene_prelude(&game,&prelude));
    assert(theron_v1_native_game_timed_enable_scene_main(&game,&main_gate));
    assert(theron_v1_native_game_timed_enable_scene_init(&game,&init));
    project(&host->bus,t2,n2,jp,iso,0x6f,init.draw_pc,sizeof init.draw,6);
    project(&host->bus,t2,n2,jp,iso,0x68,init.route_pc,sizeof init.route,2);
    project(&host->bus,t2,n2,jp,iso,0x68,init.route_inner_pc,sizeof init.route_inner,2);
    TheronV1NativeSceneReferenceSource reference={0};
    TheronV1NativeSceneTileHelperSource helper={0};
    assert(theron_v1_native_scene_reference_read(t2,n2,argv[2],&reference));
    assert(theron_v1_native_scene_tile_helper_read(t2,n2,argv[2],&helper));
    /* The isolated initializer uses the same source owners as the scene chain. */
    game.scene_reference=reference; game.scene_tile_helper=helper; game.scene_lookup=lookup;
    game.scene_reference_enabled=true;
    project(&host->bus,t2,n2,jp,iso,0x68,reference.entry_pc,sizeof reference.entry+sizeof reference.body,2);
    project(&host->bus,t2,n2,jp,iso,0x68,reference.square_pc,sizeof reference.square,2);
    project(&host->bus,t2,n2,jp,iso,0x68,reference.bounds_pc,sizeof reference.bounds,2);
    project(&host->bus,t2,n2,jp,iso,0x68,reference.bank_query_pc,sizeof reference.bank_query,2);
    project(&host->bus,t2,n2,jp,iso,0x68,helper.trampoline_pc,sizeof helper.trampoline,2);
    project(&host->bus,t2,n2,jp,iso,0x6f,init.sprite_pc,sizeof init.sprite,6);
    project(&host->bus,t2,n2,jp,iso,0x68,helper.pointer_pc,sizeof helper.pointer,2);
    project(&host->bus,t2,n2,jp,iso,0x68,helper.builder_pc,sizeof helper.builder,2);
    project(&host->bus,t2,n2,jp,iso,0x68,helper.map3_pc,sizeof helper.map3,2);
    project(&host->bus,t2,n2,jp,iso,0x68,helper.type_pc,sizeof helper.type,2);
    project(&host->bus,t2,n2,jp,iso,0x68,helper.product_pc,sizeof helper.product,2);
    project(&host->bus,t2,n2,jp,iso,0x68,jp?0x5372u:0x5374u,31,2);
    compares=0; bool draw_call=false,trampoline=false,helper_call=false;
    for(unsigned i=0;i<20000;i++) {
        uint16_t vector=0;
        TheronV1NativeGameTimedResult r=theron_v1_native_game_timed_step(
            &game,THERON_CPU_CLOCK_HIGH,8,&vector);
        if(host->cpu.pc==main_gate.wait_pc+5u && ++compares==3u)
            assert(theron_v1_scene_cold_bus_write(&host->bus,0x28b7,1));
        if(game.scene_init_subphase==2u) trampoline=true;
        if(game.scene_init_subphase==5u && host->cpu.pc==helper.type_pc) helper_call=true;
        if(trampoline && helper_call && game.scene_init_subphase==0u && host->cpu.pc==0xd5a1u) {
            uint8_t patched;
            assert(theron_v1_scene_cold_bus_read(&host->bus,(uint16_t)(helper.trampoline_pc+0x37u),&patched));
            assert(patched==3u && host->cpu.sp==game.scene_init_nested_sp);
            draw_call=true; break;
        }
        if(r==THERON_NATIVE_GAME_TIMED_FRAME)
            assert(theron_v1_cold_stage2_timed_next_frame(timed));
        else assert(r==THERON_NATIVE_GAME_TIMED_STEP);
        int16_t stereo[THERON_V1_ADPCM_MIX_MAX*2];
        while(audio.pending) assert(theron_v1_adpcm_schedule_mix(&audio,stereo,THERON_V1_ADPCM_MIX_MAX));
    }
    assert(draw_call);
    /* Enter the separately authenticated $CD73 caller with an explicit
     * stack and scratch fixture. The trampoline executes its live writes. */
    host->cpu=(TheronV1ColdCpu){.pc=init.sprite_pc,.p=4,.sp=0xf0,.x=3,.y=2};
    host->bus.mpr[6]=0x6f;
    game.scene_init_subphase=0;
    game.scene_init.active=true;
    assert(theron_v1_scene_cold_bus_write(&host->bus,0x20d6,0));
    /* Explicit scratch fixture for this isolated trampoline test. */
    for(unsigned k=0;k<4;k++)
        assert(theron_v1_scene_cold_bus_write(&host->bus,(uint16_t)(0x20b8u+k),(uint8_t)(0x11u+k)));
    bool sprite_trampoline=false,sprite_entered=false;
    for(unsigned i=0;i<1000;i++) {
        uint16_t vector=0;
        TheronV1NativeGameTimedResult r=theron_v1_native_game_timed_step(
            &game,THERON_CPU_CLOCK_HIGH,8,&vector);
        if(game.scene_init_subphase==6u) sprite_trampoline=true;
        if(sprite_trampoline && game.scene_init_subphase==0u && host->cpu.pc==init.sprite_pc+4u) {
            assert(host->cpu.sp==0xee);
            for(unsigned k=0;k<4;k++) {
                uint8_t v;
                assert(theron_v1_scene_cold_bus_read(&host->bus,(uint16_t)(0x2300u+k),&v));
                assert(v==0x11u+k);
            }
            sprite_entered=true; break;
        }
        if(r==THERON_NATIVE_GAME_TIMED_FRAME)
            assert(theron_v1_cold_stage2_timed_next_frame(timed));
        else assert(r==THERON_NATIVE_GAME_TIMED_STEP);
        int16_t stereo[THERON_V1_ADPCM_MIX_MAX*2];
        while(audio.pending) assert(theron_v1_adpcm_schedule_mix(&audio,stereo,THERON_V1_ADPCM_MIX_MAX));
    }
    assert(sprite_entered);
    /* Restore the independent scene fixture after executing the initializer. */
    memcpy(ram,saved_main_ram,sizeof saved_main_ram);
    host->bus.mpr[3]=0x70;
    host->cpu=(TheronV1ColdCpu){.pc=0xa097,.a=0x5a,.x=0x34,.y=0x12,.p=4,.sp=0xf0};
    samples=0;
    assert(theron_v1_native_game_timed_bind(&game,timed,count_irq,&samples,host->cpu.p));
    assert(theron_v1_native_game_timed_enable_scene_prelude(&game,&prelude));
    TheronV1NativeSceneTileLookupSource invalid_lookup={0};
    assert(!theron_v1_native_game_timed_enable_scene_chain(&game,&call,&camera,&tile_gate,&invalid_lookup));
    assert(theron_v1_native_game_timed_enable_scene_chain(&game,&call,&camera,&tile_gate,&lookup));
    assert(theron_v1_native_game_timed_enable_scene_tail(&game,&scene_return));
    assert(theron_v1_native_game_timed_enable_scene_setup(&game,&scene_flag_map));
    start=timed->audio->line->master.elapsed_master;
    scene=THERON_NATIVE_GAME_TIMED_STEP;
    unsigned phases=0;
    bool block_stack_checked=false;
    for (unsigned i=0;i<100000 && scene!=THERON_NATIVE_GAME_TIMED_SCENE_CALL;i++) {
        if (game.scene_phase) phases|=1u<<game.scene_phase;
        TheronV1ColdCpu before=host->cpu;
        bool block=game.scene_phase==8 && before.pc==0xa1b7u;
        scene=theron_v1_native_game_timed_step(&game,THERON_CPU_CLOCK_HIGH,8,&scene_vector);
        if (block) {
            uint8_t y,a,x;
            assert(host->cpu.sp==before.sp && host->cpu.a==before.a &&
                host->cpu.x==before.x && host->cpu.y==before.y);
            assert(theron_v1_scene_cold_bus_read(&host->bus,0x2100u|before.sp,&y));
            assert(theron_v1_scene_cold_bus_read(&host->bus,0x2100u|(uint8_t)(before.sp-1u),&a));
            assert(theron_v1_scene_cold_bus_read(&host->bus,0x2100u|(uint8_t)(before.sp-2u),&x));
            assert(y==before.y && a==before.a && x==before.x);
            block_stack_checked=true;
        }
        if (scene==THERON_NATIVE_GAME_TIMED_FRAME)
            assert(theron_v1_cold_stage2_timed_next_frame(timed));
        else if (scene!=THERON_NATIVE_GAME_TIMED_STEP && scene!=THERON_NATIVE_GAME_TIMED_SCENE_CALL) {
            fprintf(stderr,"scene result=%d pc=%04x phase=%u step=%u sp=%02x p=%02x\n",
                scene,host->cpu.pc,game.scene_phase,i,host->cpu.sp,host->cpu.p); abort();
        }
        int16_t stereo[THERON_V1_ADPCM_MIX_MAX*2];
        while (audio.pending) assert(theron_v1_adpcm_schedule_mix(&audio,stereo,THERON_V1_ADPCM_MIX_MAX));
    }
    assert(scene==THERON_NATIVE_GAME_TIMED_SCENE_CALL && host->cpu.pc==0xa1d1);
    assert((phases & ((1u<<1)|(1u<<2)|(1u<<4)|(1u<<7)|(1u<<8)))==
        ((1u<<1)|(1u<<2)|(1u<<4)|(1u<<7)|(1u<<8)));
    assert(host->cpu.sp==0xf0 && host->bus.mpr[3]==0x70 && block_stack_checked);
    assert(timed->audio->line->master.elapsed_master>start && samples>100);
    /* The startup scene-reference path borrows phase 37 for the same
     * trampoline block used by the tile chain. Exercise the live patched
     * TDD length (11 bytes) and its full 83-cycle clock charge. */
    {
        host->bus.mpr[2]=0x68;
        project(&host->bus,t2,n2,jp,iso,0x68,helper.trampoline_pc,
            sizeof helper.trampoline,2);
        uint16_t at=(uint16_t)(helper.trampoline_pc+0x32u);
        assert(theron_v1_scene_cold_bus_write(&host->bus,(uint16_t)(at+5u),11));
        assert(theron_v1_scene_cold_bus_write(&host->bus,(uint16_t)(at+6u),0));
        /* TDD reads $20BB down to $20B1. The isolated fixture must
         * establish those bytes before the validity-tracked bus reads them. */
        for (unsigned i=0;i<11;i++)
            assert(theron_v1_scene_cold_bus_write(&host->bus,(uint16_t)(0x20bbu-i),(uint8_t)(i+1u)));
        host->cpu=(TheronV1ColdCpu){.pc=at,.p=4,.sp=0xf0,.a=0x5a,.x=0x34,.y=0x12};
        assert(theron_v1_native_game_timed_bind(&game,timed,count_irq,&samples,host->cpu.p));
        game.scene_tile_helper=helper;
        game.scene_chain_enabled=true;
        game.scene_phase=37;
        uint64_t before=timed->audio->line->master.elapsed_master;
        uint16_t vector=0;
        TheronV1NativeGameTimedResult r=theron_v1_native_game_timed_step(
            &game,THERON_CPU_CLOCK_HIGH,10000,&vector);
        while (r==THERON_NATIVE_GAME_TIMED_FRAME) {
            assert(theron_v1_cold_stage2_timed_next_frame(timed));
            if (!game.scene_prelude_remaining) break;
            r=theron_v1_native_game_timed_step(&game,THERON_CPU_CLOCK_HIGH,10000,&vector);
        }
        assert(r==THERON_NATIVE_GAME_TIMED_STEP ||
            (r==THERON_NATIVE_GAME_TIMED_FRAME && !game.scene_prelude_remaining));
        assert(host->cpu.pc==at+7u && host->cpu.sp==0xf0 && host->cpu.a==0x5a &&
            host->cpu.x==0x34 && host->cpu.y==0x12);
        assert(timed->audio->line->master.elapsed_master-before==83u*3u);
        for (unsigned i=0;i<11;i++) {
            uint8_t value;
            assert(theron_v1_scene_cold_bus_read(&host->bus,(uint16_t)(0x2300u-i),&value));
            assert(value==i+1u);
        }
    }
    /* Controlled entry at the original command's tile JSR. The gate
     * and lookup run through the timed dispatcher, not a direct helper.
     * The out-of-bounds case skips lookup; the in-bounds case exercises
     * the nested mapper and the distinct $C241 return frame. */
    {
        host->bus.mpr[2]=0x68;
        host->bus.mpr[3]=0x68;
        host->bus.mpr[6]=0x6e;
        project(&host->bus,t2,n2,jp,iso,0x68,0x4000,8192,2);
        project(&host->bus,t2,n2,jp,iso,0x74,0x6000,8192,3);
        project(&host->bus,t2,n2,jp,iso,0x75,0x6000,8192,3);
        project(&host->bus,t2,n2,jp,iso,0x82,0x8000,8192,4);
        project(&host->bus,t2,n2,jp,iso,0x6e,0xc23f,59,6);
        project(&host->bus,t2,n2,jp,iso,0x6e,0xc27a,3,6);
        project(&host->bus,t2,n2,jp,iso,0x6e,0xc27d,33,6);
        project(&host->bus,t2,n2,jp,iso,0x6e,0xc44c,3,6);
        project(&host->bus,t2,n2,jp,iso,0x6e,0xc48b,3,6);
        project(&host->bus,t2,n2,jp,iso,0x6e,0xc29b,6,6);
        project(&host->bus,t2,n2,jp,iso,0x6e,0xc72f,5,6);
        project(&host->bus,t2,n2,jp,iso,0x6e,0xc14e,10,6);
        project(&host->bus,t2,n2,jp,iso,0x6e,0xc44f,9,6);
        project(&host->bus,t2,n2,jp,iso,0x6e,0xc45f,10,6);
        project(&host->bus,t2,n2,jp,iso,0x6e,0xc48e,18,6);
        project(&host->bus,t2,n2,jp,iso,0x6e,0xc49d,6,6);
        project(&host->bus,t2,n2,jp,iso,0x6e,0xc458,5,6);
        project(&host->bus,t2,n2,jp,iso,0x6e,0xc466,5,6);
        project(&host->bus,t2,n2,jp,iso,0x68,jp?0x4f6eu:0x4f73u,8,2);
        project(&host->bus,t2,n2,jp,iso,0x68,jp?0x5104u:0x5109u,8,2);
        project(&host->bus,t2,n2,jp,iso,0x68,jp?0x4fa6u:0x4fabu,1,2);
        project(&host->bus,t2,n2,jp,iso,0x68,jp?0x44e7u:0x44edu,10,2);
        project(&host->bus,t2,n2,jp,iso,0x6e,0xc4a3,57,6);
        project(&host->bus,t2,n2,jp,iso,0x6e,0xc446,6,6);
        for (unsigned scenario=0;scenario<19;scenario++) {
            assert(theron_v1_scene_cold_bus_write(&host->bus,0x2000u,0));
            assert(theron_v1_scene_cold_bus_write(&host->bus,0x20b4u,0x10));
            assert(theron_v1_scene_cold_bus_write(&host->bus,0x20b5u,0));
            assert(theron_v1_scene_cold_bus_write(&host->bus,0x20b9u,0));
            for (unsigned j=0;j<256;j++)
                assert(theron_v1_scene_cold_bus_write(&host->bus,(uint16_t)(0x2200u+j),0));
            assert(theron_v1_scene_cold_bus_write(&host->bus,0x202du,0x40));
            assert(theron_v1_scene_cold_bus_write(&host->bus,0x202eu,0x40));
            assert(theron_v1_scene_cold_bus_write(&host->bus,0x202cu,0x68));
            assert(theron_v1_scene_cold_bus_write(&host->bus,0x202au,0x00));
            assert(theron_v1_scene_cold_bus_write(&host->bus,0x202bu,0x22));
            assert(theron_v1_scene_cold_bus_write(&host->bus,0x2033u,0x00));
            assert(theron_v1_scene_cold_bus_write(&host->bus,0x2220u,0x00));
            assert(theron_v1_scene_cold_bus_write(&host->bus,0x2221u,0x00));
            host->cpu=(TheronV1ColdCpu){.pc=0xc23f,.sp=0xe0,.p=4,
                .x=scenario==0 ? 0xff : 0x10,.y=0};
            assert(theron_v1_native_game_timed_bind(&game,timed,count_irq,&samples,host->cpu.p));
            game.direction_enabled=true;
            game.direction_source.jp=jp;
            game.scene_chain_enabled=true;
            game.scene_gate=tile_gate;
            game.scene_lookup=lookup;
            game.scene_reference=reference;
            game.scene_tile_helper=helper;
            game.scene_reference_enabled=true;
            uint16_t vector=0;
            bool lookup_seen=false,finished=false,builder_seen=false;
            uint64_t classification_start=0,type_start=0,post_type_start=0;
            uint64_t next_start=0;
            uint8_t expected_attr=0;
            uint8_t expected_type=0;
            bool type_seen=false;
            for (unsigned i=0;i<1000;i++) {
                TheronV1NativeGameTimedResult r=theron_v1_native_game_timed_step(
                    &game,THERON_CPU_CLOCK_HIGH,10000,&vector);
                if (r==THERON_NATIVE_GAME_TIMED_FRAME) {
                    assert(theron_v1_cold_stage2_timed_next_frame(timed));
                } else if (scenario==2 && game.scene_phase==64) {
                    assert(theron_v1_scene_cold_bus_write(&host->bus,
                        (uint16_t)(0x2100u|(uint8_t)(host->cpu.sp+1u)),0));
                    assert(theron_v1_native_game_timed_step(&game,THERON_CPU_CLOCK_HIGH,
                        10000,&vector)==THERON_NATIVE_GAME_TIMED_FAILED);
                    finished=true; break;
                } else {
                    if (r!=THERON_NATIVE_GAME_TIMED_STEP) {
                        uint8_t lo=0,hi=0;
                        bool l=theron_v1_scene_cold_bus_read(&host->bus,0x2014,&lo);
                        bool h=theron_v1_scene_cold_bus_read(&host->bus,0x2015,&hi);
                        fprintf(stderr,"command tile scenario=%u pc=%04x phase=%u result=%d sp=%02x p=%02x y=%02x ptr=%d:%02x %d:%02x mpr3=%02x\n",
                            scenario,host->cpu.pc,game.scene_phase,r,host->cpu.sp,host->cpu.p,host->cpu.y,l,lo,h,hi,host->bus.mpr[3]);
                    }
                    assert(r==THERON_NATIVE_GAME_TIMED_STEP);
                }
                if (game.scene_phase==65) lookup_seen=true;
                if (host->cpu.pc==0xc242 && game.scene_phase==66) {
                    assert(host->cpu.sp==0xe0);
                    assert(lookup_seen==(scenario!=0));
                    if (scenario==5) {
                        assert(theron_v1_scene_cold_bus_write(&host->bus,0xc242,0xea));
                        assert(theron_v1_native_game_timed_step(&game,THERON_CPU_CLOCK_HIGH,
                            10000,&vector)==THERON_NATIVE_GAME_TIMED_FAILED);
                        assert(theron_v1_scene_cold_bus_write(&host->bus,0xc242,0xaa));
                        finished=true; break;
                    }
                    classification_start=timed->audio->line->master.elapsed_master;
                    /* Inject the three possible classifications at the
                     * actual gate return, keeping the live return frame. */
                    host->cpu.a=scenario==3 ? 0xa0 :
                        (scenario==4 || scenario>=6) ? 0xa8 : 0;
                }
                if (scenario==6 && game.scene_phase==67 &&
                    host->cpu.pc==(jp?0x502fu:0x5034u)) {
                    uint16_t pc=host->cpu.pc;
                    assert(theron_v1_scene_cold_bus_write(&host->bus,pc,0xea));
                    assert(theron_v1_native_game_timed_step(&game,THERON_CPU_CLOCK_HIGH,
                        10000,&vector)==THERON_NATIVE_GAME_TIMED_FAILED);
                    assert(theron_v1_scene_cold_bus_write(&host->bus,pc,0x44));
                    finished=true; break;
                }
                if (scenario==7 && game.scene_phase==36 &&
                    host->cpu.pc==reference.entry_pc) {
                    /* The selected slot retains the far frame while the
                     * scene reference owns execution. A corrupt frame must
                     * reach the reference guard in both regions. */
                    game.pose_far.phase=2u;
                    game.pose_far.caller=jp?0x5d5cu:0x5d5eu;
                    assert(theron_v1_scene_cold_bus_write(&host->bus,
                        (uint16_t)(0x2100u|(uint8_t)(host->cpu.sp+3u)),0));
                    assert(theron_v1_native_game_timed_step(&game,THERON_CPU_CLOCK_HIGH,
                        10000,&vector)==THERON_NATIVE_GAME_TIMED_FAILED);
                    finished=true; break;
                }
                if (host->cpu.pc==0xc258 && game.scene_phase==67) {
                    assert((scenario==4 || scenario>=6) && host->cpu.sp==0xe0);
                    assert(timed->audio->line->master.elapsed_master-classification_start==26u*3u);
                }
                if (game.scene_phase==42 && host->cpu.pc==helper.builder_pc) {
                    builder_seen=true;
                    assert(theron_v1_scene_cold_bus_write(&host->bus,0x2000,0x68));
                    assert(theron_v1_scene_cold_bus_write(&host->bus,0x201a,0));
                    assert(theron_v1_scene_cold_bus_write(&host->bus,0x201b,0));
                    if (scenario==8) {
                        assert(theron_v1_scene_cold_bus_write(&host->bus,host->cpu.pc,0xea));
                        assert(theron_v1_native_game_timed_step(&game,THERON_CPU_CLOCK_HIGH,
                            10000,&vector)==THERON_NATIVE_GAME_TIMED_FAILED);
                        assert(theron_v1_scene_cold_bus_write(&host->bus,host->cpu.pc,0x20));
                        finished=true; break;
                    }
                }
                if (scenario==9 && game.scene_phase==42 &&
                    host->cpu.pc==helper.builder_pc+54u) {
                    assert(theron_v1_scene_cold_bus_write(&host->bus,
                        (uint16_t)(0x2100u|(uint8_t)(host->cpu.sp+1u)),0));
                    assert(theron_v1_native_game_timed_step(&game,THERON_CPU_CLOCK_HIGH,
                        10000,&vector)==THERON_NATIVE_GAME_TIMED_FAILED);
                    finished=true; break;
                }
                if (game.scene_phase==68 && host->cpu.pc==0xc25bu)
                    type_start=timed->audio->line->master.elapsed_master;
                if (game.scene_phase==68 && host->cpu.pc==(jp?0x5391u:0x5393u)) {
                    uint8_t lo,hi,v;
                    type_seen=true;
                    assert(theron_v1_scene_cold_bus_read(&host->bus,0x203a,&lo));
                    assert(theron_v1_scene_cold_bus_read(&host->bus,0x203b,&hi));
                    if (!theron_v1_scene_cold_bus_read(&host->bus,
                        (uint16_t)((lo|((unsigned)hi<<8))+3u),&v)) {
                        fprintf(stderr,"type ptr=%02x%02x mpr3=%02x mpr4=%02x sp=%02x\n",
                            hi,lo,host->bus.mpr[3],host->bus.mpr[4],host->cpu.sp);
                        abort();
                    }
                    expected_type=(uint8_t)((v>>5)&3u);
                    if (scenario==10) {
                        uint16_t pc=host->cpu.pc;
                        assert(theron_v1_scene_cold_bus_write(&host->bus,pc,0xea));
                        assert(theron_v1_native_game_timed_step(&game,THERON_CPU_CLOCK_HIGH,
                            10000,&vector)==THERON_NATIVE_GAME_TIMED_FAILED);
                        assert(theron_v1_scene_cold_bus_write(&host->bus,pc,0xa0));
                        finished=true; break;
                    }
                    if (scenario==11) {
                        assert(theron_v1_scene_cold_bus_write(&host->bus,
                            (uint16_t)(0x2100u|(uint8_t)(host->cpu.sp+1u)),0));
                        assert(theron_v1_native_game_timed_step(&game,THERON_CPU_CLOCK_HIGH,
                            10000,&vector)==THERON_NATIVE_GAME_TIMED_FAILED);
                        finished=true; break;
                    }
                }
                if (game.scene_phase==69 && host->cpu.pc==0xc260u) {
                    assert(type_seen && host->cpu.a==expected_type && host->cpu.y==3);
                    assert(timed->audio->line->master.elapsed_master-type_start==39u*3u);
                    post_type_start=timed->audio->line->master.elapsed_master;
                    if (scenario==16) {
                        assert(theron_v1_scene_cold_bus_write(&host->bus,0xc260,0xea));
                        assert(theron_v1_native_game_timed_step(&game,THERON_CPU_CLOCK_HIGH,
                            10000,&vector)==THERON_NATIVE_GAME_TIMED_FAILED);
                        assert(theron_v1_scene_cold_bus_write(&host->bus,0xc260,0xc9));
                        finished=true; break;
                    }
                    /* Controlled type, mode and mask exercise every source branch. */
                    host->cpu.a=scenario==12 || scenario==13 || scenario==14 ? 1 :
                        scenario==15 ? 2 : 0;
                    assert(theron_v1_scene_cold_bus_write(&host->bus,0x20ad,
                        scenario==12 ? 0 : 4));
                    assert(theron_v1_scene_cold_bus_write(&host->bus,0x20b3,
                        scenario==13 ? 0 : scenario==14 ? 1 : scenario==15 ? 2 : 3));
                }
                if (game.scene_phase==70 &&
                    (host->cpu.pc==0xc446u || host->cpu.pc==0xc27au)) {
                    next_start=timed->audio->line->master.elapsed_master;
                    if (scenario==3)
                        assert(theron_v1_scene_cold_bus_write(&host->bus,0x20ad,0));
                    if (scenario!=3) {
                        unsigned cycles=scenario==12 ? 16u : scenario==13 ? 32u :
                            scenario==14 ? 30u : scenario==15 ? 22u : 16u;
                        assert(timed->audio->line->master.elapsed_master-post_type_start==cycles*3u);
                    }
                }
                if (game.scene_phase==70 && host->cpu.pc==(jp?0x53a4u:0x53a6u)) {
                    uint8_t lo,hi;
                    assert(theron_v1_scene_cold_bus_read(&host->bus,0x203a,&lo));
                    assert(theron_v1_scene_cold_bus_read(&host->bus,0x203b,&hi));
                    assert(theron_v1_scene_cold_bus_read(&host->bus,
                        (uint16_t)((lo|((unsigned)hi<<8))+5u),&expected_attr));
                    if (scenario==17 || scenario==18) {
                        uint16_t pc=host->cpu.pc;
                        if (scenario==17) assert(theron_v1_scene_cold_bus_write(&host->bus,pc,0xea));
                        else assert(theron_v1_scene_cold_bus_write(&host->bus,
                            (uint16_t)(0x2100u|(uint8_t)(host->cpu.sp+1u)),0));
                        assert(theron_v1_native_game_timed_step(&game,THERON_CPU_CLOCK_HIGH,
                            10000,&vector)==THERON_NATIVE_GAME_TIMED_FAILED);
                        if (scenario==17) assert(theron_v1_scene_cold_bus_write(&host->bus,pc,0xa0));
                        finished=true; break;
                    }
                }
                if ((game.scene_phase==0 || game.scene_phase==71) && (host->cpu.pc==0xc332 ||
                    host->cpu.pc==0xc44c || host->cpu.pc==0xc48b || host->cpu.pc==0xc27d)) {
                    assert(host->cpu.sp==0xe0);
                    if (scenario<3) {
                        unsigned cycles=scenario==3 ? 20u : 12u;
                        assert(timed->audio->line->master.elapsed_master-classification_start==cycles*3u);
                    }
                    assert(host->cpu.pc==((scenario==3 || scenario==12) ? 0xc48b :
                        scenario==13 ? 0xc44c :
                        (scenario==4 || scenario==14 || scenario==15) ? 0xc27d : 0xc332));
                    if (scenario==3 || scenario==12 || scenario==13)
                        assert(timed->audio->line->master.elapsed_master-next_start==
                            (scenario==13 ? 8u : 10u)*3u);
                    if (scenario==4 || scenario==14 || scenario==15) {
                        assert(host->cpu.a==expected_attr && host->cpu.y==5);
                        assert(timed->audio->line->master.elapsed_master-next_start==23u*3u);
                    }
                    if (scenario==4 || scenario>=12) {
                        uint8_t lo,hi;
                        assert(builder_seen && type_seen && (game.scene_command_reference_active == (game.scene_phase==71)));

                        assert(theron_v1_scene_cold_bus_read(&host->bus,0x21df,&lo));
                        assert(theron_v1_scene_cold_bus_read(&host->bus,0x21e0,&hi));
                        assert(lo==(scenario==4 || scenario==14 || scenario==15 ? 0x7c : 0x5f)
                            && hi==0xc2);
                    }
                    if (game.scene_phase==71) {
                        uint16_t entry=host->cpu.pc;
                        if (entry==0xc44cu)
                            assert(theron_v1_scene_cold_bus_write(&host->bus,0x20a4,
                                scenario==13 ? 1u : 0u));
                        /* Corrupt authenticated instruction bytes before execution.
                         * The command owner must reject without changing the CPU. */
                        uint8_t opcode;
                        assert(theron_v1_scene_cold_bus_read(&host->bus,entry,&opcode));
                        assert(theron_v1_scene_cold_bus_write(&host->bus,entry,0xea));
                        TheronV1ColdCpu probe=host->cpu;
                        unsigned probe_cycles=0;
                        assert(!theron_v1_native_game_command_step(&host->bus,&probe,jp,&probe_cycles));
                        assert(probe.pc==entry);
                        assert(theron_v1_scene_cold_bus_write(&host->bus,entry,opcode));
                        if (entry==0xc44cu) {
                            for (unsigned bit=0;bit<2;bit++) {
                                assert(theron_v1_scene_cold_bus_write(&host->bus,0x20a4,(uint8_t)bit));
                                probe=host->cpu; probe_cycles=0;
                                assert(theron_v1_native_game_command_step(&host->bus,&probe,jp,&probe_cycles));
                                assert(probe.pc==(bit?0xc45fu:0xc44fu) && probe_cycles==(bit?8u:6u));
                            }
                            assert(theron_v1_scene_cold_bus_write(&host->bus,0x20a4,1));
                        }
                        uint8_t prior_mpr3=host->bus.mpr[3];
                        uint64_t before=timed->audio->line->master.elapsed_master;
                        unsigned steps=0;
                        assert(theron_v1_scene_cold_bus_write(&host->bus,0x20ba,0x12));
                        assert(theron_v1_scene_cold_bus_write(&host->bus,0x20bb,0x34));
                        while ((game.scene_phase==71 || game.scene_phase==72 || game.scene_phase==73 || game.scene_phase==74) && steps++<250u) {
                            if (game.scene_phase==73u && host->cpu.pc==(jp?0x4f6eu:0x4f73u)) {
                                uint8_t saved;
                                assert(theron_v1_scene_cold_bus_read(&host->bus,0x2029,&saved));
                                for (unsigned equal=0;equal<2;equal++) {
                                    assert(theron_v1_scene_cold_bus_write(&host->bus,0x2029,
                                        (uint8_t)(host->cpu.x+(equal?0u:1u))));
                                    probe=host->cpu;
                                    assert(theron_v1_native_game_command_step(&host->bus,&probe,jp,&probe_cycles));
                                    assert(theron_v1_native_game_command_step(&host->bus,&probe,jp,&probe_cycles));
                                    assert(probe.pc==(equal?(jp?0x4fa6u:0x4fabu):(jp?0x4f72u:0x4f77u)));
                                    if (equal) {
                                        assert(theron_v1_native_game_command_step(&host->bus,&probe,jp,&probe_cycles));
                                        assert(probe.pc==0xc29eu && probe.sp==0xe0u);
                                    }
                                }
                                assert(theron_v1_scene_cold_bus_write(&host->bus,0x2029,saved));
                            }
                            if (game.scene_phase==74u && host->cpu.pc==0xc4a3u) {
                                assert(theron_v1_scene_cold_bus_write(&host->bus,0xc4a3,0xea));
                                probe=host->cpu;
                                assert(!theron_v1_native_game_command_step(&host->bus,&probe,jp,&probe_cycles));
                                assert(theron_v1_scene_cold_bus_write(&host->bus,0xc4a3,0xa5));
                                uint8_t b0,af;
                                assert(theron_v1_scene_cold_bus_read(&host->bus,0x20b0,&b0));
                                assert(theron_v1_scene_cold_bus_read(&host->bus,0x20af,&af));
                                for (unsigned equal=0;equal<2;equal++) {
                                    assert(theron_v1_scene_cold_bus_write(&host->bus,0x20af,b0));
                                    assert(theron_v1_scene_cold_bus_write(&host->bus,0x20b0,
                                        (uint8_t)(b0+(equal?0u:1u))));
                                    probe=host->cpu;
                                    for (unsigned k=0;k<3;k++)
                                        assert(theron_v1_native_game_command_step(&host->bus,&probe,jp,&probe_cycles));
                                    assert(probe.pc==(equal?0xc4a9u:0xc4dcu));
                                }
                                assert(theron_v1_scene_cold_bus_write(&host->bus,0x20b0,b0));
                                assert(theron_v1_scene_cold_bus_write(&host->bus,0x20af,af));
                            }
                            if (game.scene_phase==74u && host->cpu.pc==(jp?0x44e7u:0x44edu)) {
                                uint16_t stack=(uint16_t)(0x2100u|(uint8_t)(host->cpu.sp+1u));
                                uint8_t saved;
                                assert(theron_v1_scene_cold_bus_read(&host->bus,stack,&saved));
                                assert(theron_v1_scene_cold_bus_write(&host->bus,stack,0));
                                probe=host->cpu;
                                assert(!theron_v1_native_game_command_step(&host->bus,&probe,jp,&probe_cycles));
                                assert(theron_v1_scene_cold_bus_write(&host->bus,stack,saved));
                            }
                            if (game.scene_phase==73u && host->cpu.pc==(jp?0x5104u:0x5109u)) {
                                uint16_t stack=(uint16_t)(0x2100u|(uint8_t)(host->cpu.sp+1u));
                                uint8_t saved;
                                assert(theron_v1_scene_cold_bus_read(&host->bus,stack,&saved));
                                assert(theron_v1_scene_cold_bus_write(&host->bus,stack,0));
                                probe=host->cpu;
                                assert(!theron_v1_native_game_command_step(&host->bus,&probe,jp,&probe_cycles));
                                assert(theron_v1_scene_cold_bus_write(&host->bus,stack,saved));
                            }
                            if (entry==0xc27du && host->cpu.pc==(jp?0x5378u:0x537au)) {
                                uint16_t stack=(uint16_t)(0x2100u|(uint8_t)(host->cpu.sp+1u));
                                uint8_t saved;
                                assert(theron_v1_scene_cold_bus_read(&host->bus,stack,&saved));
                                assert(theron_v1_scene_cold_bus_write(&host->bus,stack,0));
                                probe=host->cpu;
                                assert(!theron_v1_native_game_command_step(&host->bus,&probe,jp,&probe_cycles));
                                assert(theron_v1_scene_cold_bus_write(&host->bus,stack,saved));
                            }
                            TheronV1NativeGameTimedResult r=theron_v1_native_game_timed_step(
                                &game,THERON_CPU_CLOCK_HIGH,8,&vector);
                            if (r!=THERON_NATIVE_GAME_TIMED_STEP) fprintf(stderr,
                                "post entry=%04x pc=%04x phase=%u result=%d step=%u\n",
                                entry,host->cpu.pc,game.scene_phase,r,steps);
                            assert(r==THERON_NATIVE_GAME_TIMED_STEP);
                        }
                        /* $C4DC now hands the empty-tile path to phase 79.
                         * The command remains active until that owner returns. */
                        bool empty_handoff=entry==0xc48bu && host->cpu.pc==0xc4dcu;
                        assert(steps<250u &&
                            (empty_handoff ?
                                (game.scene_phase==79u && game.scene_command_reference_active) :
                                (game.scene_phase==0 && !game.scene_command_reference_active)));
                        assert(entry==0xc27du ? (host->cpu.pc==(jp?0x4f77u:0x4f7cu) ||
                            host->cpu.pc==0xc29eu) :
                            entry==0xc44cu ? host->cpu.pc==(jp?0x45ddu:0x45e3u) :
                            (host->cpu.pc==0xc4dcu || host->cpu.pc==0xc6fcu));
                        assert(timed->audio->line->master.elapsed_master>before);
                        uint8_t stacklo,stackhi;
                        if (entry==0xc44cu) {
                            assert(host->cpu.sp==0xdeu);
                            assert(theron_v1_scene_cold_bus_read(&host->bus,0x21df,&stacklo));
                            assert(theron_v1_scene_cold_bus_read(&host->bus,0x21e0,&stackhi));
                            assert(stacklo==0x68 && stackhi==0xc4);
                        } else if (entry==0xc48bu) {
                            uint8_t facing,saved;
                            assert(host->cpu.sp==0xe0u);
                            assert(theron_v1_scene_cold_bus_read(&host->bus,0x2037,&facing));
                            assert(theron_v1_scene_cold_bus_read(&host->bus,0x27f1,&saved));
                            assert(saved==((facing>>6)&3u));
                        } else {
                            assert(host->cpu.sp==(host->cpu.pc==(jp?0x4f77u:0x4f7cu)?0xdeu:0xe0u));
                            if (host->cpu.pc==(jp?0x4f77u:0x4f7cu))
                                { uint8_t base;
                                  assert(theron_v1_scene_cold_bus_read(&host->bus,0x2000,&base));
                                  if (host->bus.mpr[3]!=(uint8_t)(base+0x0cu))
                                      fprintf(stderr,"mpr3=%02x base=%02x a=%02x\n",host->bus.mpr[3],base,host->cpu.a);
                                  assert(host->bus.mpr[3]==(uint8_t)(base+0x0cu)); }
                            host->bus.mpr[3]=prior_mpr3;
                        }
                        if (entry!=0xc27du) {
                            uint8_t x,y;
                            uint16_t dst=entry==0xc44cu ? 0x2036u : 0x2036u;
                            assert(theron_v1_scene_cold_bus_read(&host->bus,dst,&x));
                            assert(theron_v1_scene_cold_bus_read(&host->bus,dst+1u,&y));
                            assert(x==0x12 && y==0x34);
                        }
                        if (entry==0xc44cu) {
                            /* Exercise the BBS0 fallthrough copy independently. */
                            host->cpu.pc=0xc44fu;
                            /* Discard the prior far JSR frame for this independent branch. */
                            host->cpu.sp=0xe0u;
                            game.scene_phase=72;
                            game.scene_command_reference_active=true;
                            for (unsigned j=0;(game.scene_phase==72 || game.scene_phase==73 || game.scene_phase==74) && j<100;j++)
                                assert(theron_v1_native_game_timed_step(&game,
                                    THERON_CPU_CLOCK_HIGH,8,&vector)==THERON_NATIVE_GAME_TIMED_STEP);
                            uint8_t x,y;
                            assert(game.scene_phase==0 && host->cpu.pc==(jp?0x45ddu:0x45e3u));
                            assert(theron_v1_scene_cold_bus_read(&host->bus,0x27cd,&x));
                            assert(theron_v1_scene_cold_bus_read(&host->bus,0x27ce,&y));
                            assert(x==0x12 && y==0x34);
                            assert(theron_v1_scene_cold_bus_read(&host->bus,0x21df,&stacklo));
                            assert(theron_v1_scene_cold_bus_read(&host->bus,0x21e0,&stackhi));
                            assert(stacklo==0x5a && stackhi==0xc4);
                        }
                    }
                    finished=true; break;
                }
            }
            assert(finished);
            int16_t stereo[THERON_V1_ADPCM_MIX_MAX*2];
            while(audio.pending) assert(theron_v1_adpcm_schedule_mix(&audio,stereo,THERON_V1_ADPCM_MIX_MAX));
        }
    }
    /* The selected slot's far return restores its region-specific stub.
     * The retained caller frame must survive the RTS and zero branch. */
    {
        host->bus.mpr[1]=0xf8; host->bus.mpr[2]=0x68; host->bus.mpr[6]=0x6e;
        project(&host->bus,t2,n2,jp,iso,0x6e,0xc5b2,60,6);
        project(&host->bus,t2,n2,jp,iso,0x68,0x5d4a,28,2);
        const uint8_t frame[]={0xb4,0xc5,0x4d,0xc1,jp?0x77:0x7d,0x45,
            jp?0x21:0x27,0x46,0x69,jp?0x89:0x8b,0x5d,jp?0x09:0x0c,0x42,0x3f,0x40};
        for (unsigned j=0;j<sizeof frame;j++)
            assert(theron_v1_scene_cold_bus_write(&host->bus,(uint16_t)(0x21f1u+j),frame[j]));
        host->cpu=(TheronV1ColdCpu){.pc=jp?0x5d61u:0x5d63u,.sp=0xf0u,.p=3u};
        assert(theron_v1_native_game_timed_bind(&game,timed,sample_irq,&host->bus,host->cpu.p));
        game.direction_source.jp=jp; game.scene_chain_enabled=true; game.scene_phase=80u;
        game.pose_far.caller=jp?0x5d5cu:0x5d5eu;
        uint16_t vector=0;
        assert(theron_v1_native_game_timed_step(&game,THERON_CPU_CLOCK_HIGH,10000,&vector)==THERON_NATIVE_GAME_TIMED_STEP);
        assert(host->cpu.pc==0xc5b5u && host->cpu.sp==0xf2u && game.scene_phase==80u);
        assert(theron_v1_native_game_timed_step(&game,THERON_CPU_CLOCK_HIGH,10000,&vector)==THERON_NATIVE_GAME_TIMED_STEP);
        assert(host->cpu.pc==0xc5cbu);
        assert(theron_v1_native_game_timed_step(&game,THERON_CPU_CLOCK_HIGH,10000,&vector)==THERON_NATIVE_GAME_TIMED_STEP);
        assert(host->cpu.pc==0xc14eu && game.scene_phase==81u);
        if (!jp) {
            assert(theron_v1_scene_cold_bus_write(&host->bus,0x21f3u,0));
            unsigned cycles=0;
            TheronV1ColdCpu probe=host->cpu; probe.pc=0xc5b5u; probe.sp=0xf2u;
            assert(!theron_v1_native_game_command_step(&host->bus,&probe,false,&cycles));
            assert(theron_v1_scene_cold_bus_write(&host->bus,0x21f3u,0x4d));
        }
    }
    if (!jp) {
        /* The second US slot gateway returns through $5D51, then the
         * $C14C flag-preserving copy and enclosing $4627 far frame. */
        host->bus.mpr[1]=0xf8; host->bus.mpr[2]=0x68; host->bus.mpr[6]=0x6e;
        project(&host->bus,t2,n2,false,iso,0x68,0x4036,1,2);
        project(&host->bus,t2,n2,false,iso,0x68,0x5d4c,6,2);
        project(&host->bus,t2,n2,false,iso,0x68,0x5d87,6,2);
        project(&host->bus,t2,n2,false,iso,0x6e,0xc14c,25,6);
        project(&host->bus,t2,n2,false,iso,0x6e,0xc5e0,16,6);
        project(&host->bus,t2,n2,false,iso,0x6e,0xc6fc,3,6);
        const uint8_t frame[]={0xe2,0xc5,0x4d,0xc1,0x7d,0x45,0x27,0x46,
                               0x69,0x8b,0x5d,0x0c,0x42,0x3f,0x40};
        for (unsigned j=0;j<sizeof frame;j++)
            assert(theron_v1_scene_cold_bus_write(&host->bus,(uint16_t)(0x21f1u+j),frame[j]));
        TheronV1ColdCpu c={.pc=0x5d51,.sp=0xf0,.p=0};
        unsigned cycles=0;
        assert(theron_v1_scene_cold_bus_write(&host->bus,0x21f5,0));
        assert(!theron_v1_native_game_command_postwait_return_step(&host->bus,&c,&cycles));
        assert(theron_v1_scene_cold_bus_write(&host->bus,0x21f5,0x7d));
        const uint16_t pcs[]={0xc5e3,0xc5ec,0xc6fc,0xc6fe,0xc14e,0xc14f};
        for(unsigned j=0;j<sizeof pcs/sizeof pcs[0];j++) {
            assert(theron_v1_native_game_command_postwait_return_step(&host->bus,&c,&cycles));
            assert(c.pc==pcs[j] && cycles);
        }
        assert(c.sp==0xf3);
        /* The timed TII consumes its seven instruction bytes before PLP. */
        c.pc=0xc156; c.sp=0xf3;
        assert(theron_v1_native_game_command_postwait_return_step(&host->bus,&c,&cycles));
        assert(c.pc==0xc157 && c.sp==0xf4);
        assert(theron_v1_native_game_command_postwait_return_step(&host->bus,&c,&cycles));
        assert(c.pc==0x457e && c.sp==0xf6);
    }
    if (!jp) {
        /* $5D8C returns to the US startup finish call at $420D. */
        host->bus.mpr[1]=0xf8; host->bus.mpr[2]=0x68; host->bus.mpr[6]=0x69;
        project(&host->bus,t2,n2,false,iso,0x68,0x4036,1,2);
        project(&host->bus,t2,n2,false,iso,0x68,0x5d87,6,2);
        const uint8_t frame[]={0x0c,0x42,0x3f,0x40};
        for(unsigned j=0;j<sizeof frame;j++)
            assert(theron_v1_scene_cold_bus_write(&host->bus,(uint16_t)(0x21fcu+j),frame[j]));
        host->cpu=(TheronV1ColdCpu){.pc=0x5d8c,.sp=0xfb,.p=0};
        assert(theron_v1_native_game_timed_bind(&game,timed,sample_irq,&host->bus,host->cpu.p));
        game.direction_source.jp=false; game.scene_chain_enabled=true;
        game.pose_far.caller=0x5d87;
        uint16_t vector=0;
        assert(theron_v1_native_game_timed_step(&game,THERON_CPU_CLOCK_HIGH,10000,&vector)==THERON_NATIVE_GAME_TIMED_STEP);
        assert(host->cpu.pc==0x420d && host->cpu.sp==0xfd && game.scene_main_active);
    }
    /* The optional second slot call maps bank $6D and enters the
     * source-specific trampoline before the clocked $C246 copy. */
    {
        host->bus.mpr[1]=0xf8; host->bus.mpr[2]=0x68; host->bus.mpr[6]=0x6e;
        project(&host->bus,t2,n2,jp,iso,0x68,jp?0x453au:0x4540u,62,2);
        project(&host->bus,t2,n2,jp,iso,0x68,0x5d4a,30,2);
        project(&host->bus,t2,n2,jp,iso,0x68,0x45dd,77,2);
        if (!jp) project(&host->bus,t2,n2,jp,iso,0x68,0x45e3,77,2);
        project(&host->bus,t2,n2,jp,iso,0x6d,0xc23e,220,6);
        if (!jp) {
            project(&host->bus,t2,n2,jp,iso,0x68,0x5111,7,2);
            project(&host->bus,t2,n2,jp,iso,0x68,0x5bc8,30,2);
        }
        project(&host->bus,t2,n2,jp,iso,0x6e,0xc5b2,60,6);
        const uint8_t frame[]={jp?0x4c:0x4e,0x5d,0xe2,0xc5,0x4d,0xc1,
            jp?0x77:0x7d,0x45,jp?0x21:0x27,0x46,0x69,
            jp?0x89:0x8b,0x5d,jp?0x09:0x0c,0x42,0x3f,0x40};
        for (unsigned j=0;j<sizeof frame;j++)
            assert(theron_v1_scene_cold_bus_write(&host->bus,(uint16_t)(0x21ef+j),frame[j]));
        host->cpu=(TheronV1ColdCpu){.pc=jp?0x45ddu:0x45e3u,.sp=0xeeu,.p=0};
        TheronV1NativePoseFar far={0};
        assert(theron_v1_native_pose_far_begin(&host->bus,&host->cpu,jp,&far));
        assert(far.caller==(jp?0x5d4au:0x5d4cu));
        for (unsigned j=0;far.phase!=2u && j<100;j++) {
            unsigned cycles=0;
            assert(theron_v1_native_pose_far_step(&host->bus,&host->cpu,jp,&far,&cycles) && cycles);
        }
        assert(far.phase==2u && host->cpu.pc==0xc23eu && host->bus.mpr[6]==0x6du);
        assert(theron_v1_native_game_timed_bind(&game,timed,sample_irq,&host->bus,host->cpu.p));
        game.direction_source.jp=jp; game.scene_chain_enabled=true; game.pose_far=far;
        uint16_t vector=0;
        for (unsigned j=0;host->cpu.pc!=0xc246u && j<150;j++) {
            TheronV1NativeGameTimedResult result=theron_v1_native_game_timed_step(&game,THERON_CPU_CLOCK_HIGH,10000,&vector);
            assert(result==THERON_NATIVE_GAME_TIMED_STEP);
        }
        assert(host->cpu.pc==0xc246u && host->cpu.sp==0xe9u);
        assert(theron_v1_native_game_timed_step(&game,THERON_CPU_CLOCK_HIGH,10000,&vector)==THERON_NATIVE_GAME_TIMED_STEP);
        assert(game.scene_tii.active && game.scene_tii.src==0x2036u && game.scene_tii.dst==0x20a8u);
        assert(theron_v1_scene_cold_bus_write(&host->bus,0x21f4u,0));
        unsigned cycles=0;
        TheronV1ColdCpu probe=host->cpu;
        assert(!theron_v1_native_pose_target_step(&host->bus,&probe,jp,&game.pose_far,&cycles));
        assert(theron_v1_scene_cold_bus_write(&host->bus,0x21f4u,0xc1));
        if (!jp) {
            assert(theron_v1_scene_cold_bus_write(&host->bus,0x2036u,0xffu));
            assert(theron_v1_scene_cold_bus_write(&host->bus,0x2037u,0xffu));
            assert(theron_v1_scene_cold_bus_write(&host->bus,0x208cu,0));
            assert(theron_v1_scene_cold_bus_write(&host->bus,0x20a0u,0));
            for (unsigned j=0;host->cpu.pc!=0xc282u && j<250;j++)
                assert(theron_v1_native_game_timed_step(&game,THERON_CPU_CLOCK_HIGH,10000,&vector)==THERON_NATIVE_GAME_TIMED_STEP);
            assert(host->cpu.pc==0xc282u && host->cpu.sp==0xe9u);
            uint8_t query=0;
            assert(theron_v1_scene_cold_bus_read(&host->bus,0x20bau,&query) && query==0xffu);
            project(&host->bus,t2,n2,jp,iso,0x68,0x50f6,27,2);
            project(&host->bus,t2,n2,jp,iso,0x68,0x4fb7,16,2);
            assert(theron_v1_scene_cold_bus_write(&host->bus,0x202du,0));
            assert(theron_v1_scene_cold_bus_write(&host->bus,0x202eu,0));
            for (unsigned j=0;host->cpu.pc!=0xc298u && j<100;j++)
                assert(theron_v1_native_game_timed_step(&game,THERON_CPU_CLOCK_HIGH,10000,&vector)==THERON_NATIVE_GAME_TIMED_STEP);
            assert(host->cpu.pc==0xc298u && host->cpu.sp==0xe9u);
            project(&host->bus,t2,n2,jp,iso,0x68,0x5039,7,2);
            for (unsigned j=0;host->cpu.pc!=0x5040u && j<30;j++)
                assert(theron_v1_native_game_timed_step(&game,THERON_CPU_CLOCK_HIGH,10000,&vector)==THERON_NATIVE_GAME_TIMED_STEP);
            assert(host->cpu.pc==0x5040u && host->cpu.sp==0xe5u);
            uint8_t low=0,high=0;
            assert(theron_v1_scene_cold_bus_read(&host->bus,0x21e6u,&low));
            assert(theron_v1_scene_cold_bus_read(&host->bus,0x21e7u,&high));
            assert(low==0x3au && high==0x50u);
            project(&host->bus,t2,n2,jp,iso,0x68,0x4fc7,8,2);
            assert(theron_v1_native_game_timed_step(&game,THERON_CPU_CLOCK_HIGH,10000,&vector)==THERON_NATIVE_GAME_TIMED_STEP);
            assert(host->cpu.pc==0x4fc7u && host->cpu.sp==0xe3u);
            assert(theron_v1_native_game_timed_step(&game,THERON_CPU_CLOCK_HIGH,10000,&vector)==THERON_NATIVE_GAME_TIMED_STEP);
            assert(host->cpu.pc==0x4540u && host->cpu.sp==0xe1u);
            project(&host->bus,t2,n2,jp,iso,0x68,0x4540,62,2);
            assert(theron_v1_native_game_timed_step(&game,THERON_CPU_CLOCK_HIGH,10000,&vector)==THERON_NATIVE_GAME_TIMED_STEP);
            assert(host->cpu.pc==0x4542u && host->cpu.sp==0xe1u);
            /* The inline length is consumed by $4540, and execution
             * resumes at the adjacent BSR, not at $45E3. */
            project(&host->bus,t2,n2,jp,iso,0x68,0x4fb7,15,2);
            for (unsigned j=0;host->cpu.pc!=0x4fcbu && j<40;j++)
                assert(theron_v1_native_game_timed_step(&game,THERON_CPU_CLOCK_HIGH,10000,&vector)==THERON_NATIVE_GAME_TIMED_STEP);
            assert(host->cpu.pc==0x4fcbu && host->cpu.sp==0xe1u);
            project(&host->bus,t2,n2,jp,iso,0x68,0x5039,10,2);
            project(&host->bus,t2,n2,jp,iso,0x68,0x4fc7,12,2);
            assert(theron_v1_native_game_timed_step(&game,THERON_CPU_CLOCK_HIGH,10000,&vector)==THERON_NATIVE_GAME_TIMED_STEP);
            assert(host->cpu.pc==0x4fb7u && host->cpu.sp==0xdfu);
            for (unsigned j=0;host->cpu.pc!=0x4fcdu && j<15;j++)
                assert(theron_v1_native_game_timed_step(&game,THERON_CPU_CLOCK_HIGH,10000,&vector)==THERON_NATIVE_GAME_TIMED_STEP);
            assert(host->cpu.pc==0x4fcdu && host->cpu.sp==0xe1u);
            /* The square BSR has two live return words beneath the
             * predicate. Exercise its second call and both returns. */
            TheronV1ColdCpu predicate_cpu=host->cpu;
            project(&host->bus,t2,n2,jp,iso,0x68,0x5039,10,2);
            project(&host->bus,t2,n2,jp,iso,0x68,0x4fcd,6,2);
            host->cpu.p &= (uint8_t)~1u;
            host->cpu.x=0; host->cpu.y=0;
            assert(theron_v1_scene_cold_bus_write(&host->bus,0x202du,1));
            assert(theron_v1_scene_cold_bus_write(&host->bus,0x202eu,1));
            for (unsigned j=0;host->cpu.pc!=0x4fd3u && j<15;j++)
                assert(theron_v1_native_game_timed_step(&game,THERON_CPU_CLOCK_HIGH,10000,&vector)==THERON_NATIVE_GAME_TIMED_STEP);
            assert(host->cpu.pc==0x4fd3u && host->cpu.sp==0xe1u);
            host->cpu=predicate_cpu;
            /* Enter the post-predicate square scan with the live
             * $503A/$5042 caller frame. The first address lookup returns
             * from $50CC to $4FD8. */
            project(&host->bus,t2,n2,jp,iso,0x68,0x4fcd,94,2);
            project(&host->bus,t2,n2,jp,iso,0x68,0x50cc,42,2);
            project(&host->bus,t2,n2,jp,iso,0x68,0x4fac,11,2);
            project(&host->bus,t2,n2,jp,iso,0x68,0x44ed,10,2);
            TheronV1ColdCpu saved_square_cpu=host->cpu;
            uint8_t saved_square_mpr3=host->bus.mpr[3];
            host->cpu.pc=0x4fd3u;
            assert(theron_v1_native_game_timed_step(&game,THERON_CPU_CLOCK_HIGH,10000,&vector)==THERON_NATIVE_GAME_TIMED_STEP);
            assert(host->cpu.pc==0x4fd5u && host->cpu.sp==0xe1u);
            for (unsigned j=0;host->cpu.pc!=0x4fd8u && j<50;j++)
                assert(theron_v1_native_game_timed_step(&game,THERON_CPU_CLOCK_HIGH,10000,&vector)==THERON_NATIVE_GAME_TIMED_STEP);
            assert(host->cpu.pc==0x4fd8u && host->cpu.sp==0xe1u);
            assert(theron_v1_scene_cold_bus_write(&host->bus,0x2014u,0));
            assert(theron_v1_scene_cold_bus_write(&host->bus,0x2015u,0x22));
            assert(theron_v1_scene_cold_bus_write(&host->bus,0x2200u,0));
            for (unsigned j=0;host->cpu.pc!=0x4fdfu && j<4;j++)
                assert(theron_v1_native_game_timed_step(&game,THERON_CPU_CLOCK_HIGH,10000,&vector)==THERON_NATIVE_GAME_TIMED_STEP);
            assert(host->cpu.pc==0x4fdfu);
            assert(theron_v1_native_game_timed_step(&game,THERON_CPU_CLOCK_HIGH,10000,&vector)==THERON_NATIVE_GAME_TIMED_STEP);
            assert(theron_v1_native_game_timed_step(&game,THERON_CPU_CLOCK_HIGH,10000,&vector)==THERON_NATIVE_GAME_TIMED_STEP);
            assert(theron_v1_native_game_timed_step(&game,THERON_CPU_CLOCK_HIGH,10000,&vector)==THERON_NATIVE_GAME_TIMED_STEP);
            assert(host->cpu.pc==0x457eu && host->cpu.sp==0xe3u);
            project(&host->bus,t2,n2,jp,iso,0x68,0x5039,10,2);
            project(&host->bus,t2,n2,jp,iso,0x68,0x457e,39,2);
            for (unsigned j=0;host->cpu.pc!=0x5043u && j<20;j++)
                assert(theron_v1_native_game_timed_step(&game,THERON_CPU_CLOCK_HIGH,10000,&vector)==THERON_NATIVE_GAME_TIMED_STEP);
            assert(host->cpu.pc==0x5043u && host->cpu.sp==0xe5u && host->bus.mpr[6]==0x6du);
            /* The restored square returns to the builder's BSR caller.
             * Exercise the nonempty coordinate path and bank mapping. */
            host->cpu.x=2u; host->cpu.y=3u;
            project(&host->bus,t2,n2,jp,iso,0x68,0x5039,54,2);
            uint8_t builder_base=0;
            assert(theron_v1_scene_cold_bus_read(&host->bus,0x2000u,&builder_base));
            assert(theron_v1_scene_cold_bus_write(&host->bus,0x2000u,0x68u));
            host->bus.mpr[3]=0x75u;
            for (unsigned j=0;host->cpu.pc!=0x5066u && j<30;j++)
                assert(theron_v1_native_game_timed_step(&game,THERON_CPU_CLOCK_HIGH,10000,&vector)==THERON_NATIVE_GAME_TIMED_STEP);
            assert(host->cpu.pc==0x5066u && host->bus.mpr[3]==0x74u);
            uint8_t builder_lo=0,builder_hi=0;
            assert(theron_v1_scene_cold_bus_read(&host->bus,0x203au,&builder_lo));
            assert(theron_v1_scene_cold_bus_read(&host->bus,0x203bu,&builder_hi));
            assert(builder_lo==0x35u && builder_hi==0x76u);
            assert(theron_v1_scene_cold_bus_write(&host->bus,0x2000u,builder_base));
            host->bus.mpr[3]=saved_square_mpr3;
            /* Return from the square builder to the selected pose and
             * exercise its direction helper before the empty-slot branch. */
            project(&host->bus,t2,n2,jp,iso,0x6d,0xc2a9,106,6);
            project(&host->bus,t2,n2,jp,iso,0x68,0x5109,15,2);
            for (unsigned j=0;host->cpu.pc!=0xc2a9u && j<10;j++)
                assert(theron_v1_native_game_timed_step(&game,THERON_CPU_CLOCK_HIGH,10000,&vector)==THERON_NATIVE_GAME_TIMED_STEP);
            assert(host->cpu.pc==0xc2a9u && host->cpu.sp==0xe9u);
            assert(theron_v1_scene_cold_bus_write(&host->bus,0x2054u,0xffu));
            assert(theron_v1_scene_cold_bus_write(&host->bus,0x2036u,0));
            assert(theron_v1_scene_cold_bus_write(&host->bus,0x2037u,0));
            for (unsigned j=0;host->cpu.pc!=0xc2beu && j<20;j++)
                assert(theron_v1_native_game_timed_step(&game,THERON_CPU_CLOCK_HIGH,10000,&vector)==THERON_NATIVE_GAME_TIMED_STEP);
            assert(host->cpu.pc==0xc2beu && host->cpu.sp==0xe9u);
            host->cpu.pc=0xc2a9u;
            assert(theron_v1_scene_cold_bus_write(&host->bus,0x2054u,0));
            assert(theron_v1_scene_cold_bus_write(&host->bus,0x2036u,0xfeu));
            assert(theron_v1_scene_cold_bus_write(&host->bus,0x2037u,0xffu));
            for (unsigned j=0;host->cpu.pc!=0xc313u && j<10;j++)
                assert(theron_v1_native_game_timed_step(&game,THERON_CPU_CLOCK_HIGH,10000,&vector)==THERON_NATIVE_GAME_TIMED_STEP);
            assert(host->cpu.pc==0xc313u && host->cpu.sp==0xe9u);
            /* The empty pose copies the selected coordinates before
             * testing the slot sentinel. */
            project(&host->bus,t2,n2,jp,iso,0x6d,0xc313,44,6);
            assert(theron_v1_scene_cold_bus_write(&host->bus,0x20a8u,0xfeu));
            assert(theron_v1_scene_cold_bus_write(&host->bus,0x20a9u,0xffu));
            assert(theron_v1_scene_cold_bus_write(&host->bus,0x20adu,0));
            for (unsigned j=0;host->cpu.pc!=0x5039u && j<20;j++)
                assert(theron_v1_native_game_timed_step(&game,THERON_CPU_CLOCK_HIGH,10000,&vector)==THERON_NATIVE_GAME_TIMED_STEP);
            assert(host->cpu.pc==0x5039u && host->cpu.sp==0xe7u);
            uint8_t coord=0;
            assert(theron_v1_scene_cold_bus_read(&host->bus,0x2036u,&coord) && coord==0xfeu);
            assert(theron_v1_scene_cold_bus_read(&host->bus,0x2037u,&coord) && coord==0xffu);
            /* The type test uses the same far frame after the copy.
             * A high type takes the fallback to $C4C0. */
            project(&host->bus,t2,n2,jp,iso,0x6d,0xc341,14,6);
            project(&host->bus,t2,n2,jp,iso,0x6d,0xc4b4,12,6);
            project(&host->bus,t2,n2,jp,iso,0x68,0x5111,7,2);
            host->cpu.pc=0xc341u; host->cpu.sp=0xe9u;
            for (unsigned j=0;host->cpu.pc!=0xc4c0u && j<20;j++)
                assert(theron_v1_native_game_timed_step(&game,THERON_CPU_CLOCK_HIGH,10000,&vector)==THERON_NATIVE_GAME_TIMED_STEP);
            assert(host->cpu.pc==0xc4c0u && host->cpu.sp==0xe9u);
            /* The type-three path enters the packed reader through
             * two BSRs before the address builder. */
            project(&host->bus,t2,n2,jp,iso,0x6d,0xc34d,8,6);
            project(&host->bus,t2,n2,jp,iso,0x68,0x524c,18,2);
            project(&host->bus,t2,n2,jp,iso,0x68,0x5235,9,2);
            project(&host->bus,t2,n2,jp,iso,0x68,0x51ca,10,2);
            host->cpu.pc=0xc34du;
            for (unsigned j=0;host->cpu.pc!=0x5147u && j<20;j++)
                assert(theron_v1_native_game_timed_step(&game,THERON_CPU_CLOCK_HIGH,10000,&vector)==THERON_NATIVE_GAME_TIMED_STEP);
            assert(host->cpu.pc==0x5147u && host->cpu.sp==0xdfu);
            project(&host->bus,t2,n2,jp,iso,0x68,0x5147,55,2);
            project(&host->bus,t2,n2,jp,iso,0x68,0x44ed,10,2);
            uint8_t type_base=0, type_mpr=host->bus.mpr[3];
            assert(theron_v1_scene_cold_bus_read(&host->bus,0x2000u,&type_base));
            assert(theron_v1_scene_cold_bus_write(&host->bus,0x2000u,0x68u));
            bool saw_mapper_plp=false;
            for (unsigned j=0;host->cpu.pc!=0x59bbu && j<40;j++) {
                bool plp=host->cpu.pc==0x44f5u;
                assert(theron_v1_native_game_timed_step(&game,THERON_CPU_CLOCK_HIGH,10000,&vector)==THERON_NATIVE_GAME_TIMED_STEP);
                if(plp) { assert(!(host->cpu.p&0x10u)); saw_mapper_plp=true; }
            }
            assert(saw_mapper_plp);
            assert(host->cpu.pc==0x59bbu && host->cpu.sp==0xdcu);
            project(&host->bus,t2,n2,jp,iso,0x68,0x59bb,0x8a,2);
            uint8_t region=0;
            assert(theron_v1_scene_cold_bus_read(&host->bus,0x4036u,&region));
            assert(theron_v1_scene_cold_bus_write(&host->bus,0x4036u,0x50u));
            for (unsigned j=0;host->cpu.pc!=0x5165u && j<500;j++)
                assert(theron_v1_native_game_timed_step(&game,THERON_CPU_CLOCK_HIGH,10000,&vector)==THERON_NATIVE_GAME_TIMED_STEP);
            assert(host->cpu.pc==0x5165u && host->cpu.sp==0xdeu);
            project(&host->bus,t2,n2,jp,iso,0x74,0x69c7,0x220,3);
            for (unsigned j=0;host->cpu.pc!=0x51cfu && j<40;j++)
                assert(theron_v1_native_game_timed_step(&game,THERON_CPU_CLOCK_HIGH,10000,&vector)==THERON_NATIVE_GAME_TIMED_STEP);
            assert(host->cpu.pc==0x51cfu && host->cpu.sp==0xe1u);
            /* The first bounds packed reader calls the same address
             * builder with a $51BA/$C480 ancestor. */
            {
                TheronV1ColdCpu saved_cpu=host->cpu;
                uint8_t saved_ram[8192],saved_cd[262144],saved_mpr[8];
                memcpy(saved_ram,ram,sizeof saved_ram);
                memcpy(saved_cd,cd,sizeof saved_cd);
                memcpy(saved_mpr,host->bus.mpr,sizeof saved_mpr);
                project(&host->bus,t2,n2,jp,iso,0x68,0x5147,55,2);
                project(&host->bus,t2,n2,jp,iso,0x68,0x5111,7,2);
                project(&host->bus,t2,n2,jp,iso,0x68,0x44ed,10,2);
                project(&host->bus,t2,n2,jp,iso,0x68,0x51b7,10,2);
                project(&host->bus,t2,n2,jp,iso,0x68,0x51ca,10,2);
                project(&host->bus,t2,n2,jp,iso,0x6d,0xc47e,3,6);
                static const uint8_t frame[]={0x80,0xc4,0x7d,0x45,0x27,0x46,0x6e,0x50,0x5d,0xe2,0xc5};
                for(unsigned j=0;j<sizeof frame;j++)
                    assert(theron_v1_scene_cold_bus_write(&host->bus,(uint16_t)(0x21e8u+j),frame[j]));
                assert(theron_v1_scene_cold_bus_write(&host->bus,0x2000,0x68));
                host->bus.mpr[3]=0x74; host->bus.mpr[6]=0x6d;
                TheronV1NativePoseFar far={.phase=2,.caller=0x5d4c,.entry_sp=0xee};
                host->cpu.pc=0x51b7; host->cpu.sp=0xe7; host->cpu.p=0;
                unsigned cycles=0;
                assert(theron_v1_scene_cold_bus_write(&host->bus,0x21e8,0x81));
                TheronV1ColdCpu probe=host->cpu;
                assert(!theron_v1_native_pose_target_step(&host->bus,&probe,false,&far,&cycles));
                assert(theron_v1_scene_cold_bus_write(&host->bus,0x21e8,0x80));
                for(unsigned j=0;host->cpu.pc!=0x5162 && j<50;j++)
                    assert(theron_v1_native_pose_target_step(&host->bus,&host->cpu,false,&far,&cycles));
                assert(host->cpu.pc==0x5162 && host->cpu.sp==0xe0);
                assert(theron_v1_native_pose_target_step(&host->bus,&host->cpu,false,&far,&cycles));
                assert(host->cpu.pc==0x59bb && host->cpu.sp==0xde);
                /* The independently tested product returns to $5165. */
                host->cpu.pc=0x5165; host->cpu.sp=0xe0;
                for(unsigned j=0;host->cpu.pc!=0xc481 && j<100;j++)
                    assert(theron_v1_native_pose_target_step(&host->bus,&host->cpu,false,&far,&cycles));
                assert(host->cpu.pc==0xc481 && host->cpu.sp==0xe9);
                host->cpu=saved_cpu;
                memcpy(ram,saved_ram,sizeof saved_ram); memcpy(cd,saved_cd,sizeof saved_cd);
                memcpy(host->bus.mpr,saved_mpr,sizeof saved_mpr);
            }
            /* Bounds' first packed-reader BSR retains a different product
             * frame from the later reader. Check each return before stepping. */
            {
                TheronV1ColdCpu saved_cpu=host->cpu;
                uint8_t saved_ram[8192],saved_cd[262144],saved_mpr[8];
                memcpy(saved_ram,ram,sizeof saved_ram);
                memcpy(saved_cd,cd,sizeof saved_cd);
                memcpy(saved_mpr,host->bus.mpr,sizeof saved_mpr);
                project(&host->bus,t2,n2,jp,iso,0x68,0x5162,3,2);
                project(&host->bus,t2,n2,jp,iso,0x68,0x51b9,2,2);
                project(&host->bus,t2,n2,jp,iso,0x68,0x51ca,5,2);
                project(&host->bus,t2,n2,jp,iso,0x68,0x59bb,0x8a,2);
                project(&host->bus,t2,n2,jp,iso,0x6d,0xc47e,3,6);
                static const uint8_t frame[]={0x64,0x51,0x03,0xce,0x51,0x00,0x04,
                    0xba,0x51,0x80,0xc4,0x7d,0x45,0x27,0x46,0x6e,0x50,0x5d,0xe2,0xc5};
                for(unsigned j=0;j<sizeof frame;j++)
                    assert(theron_v1_scene_cold_bus_write(&host->bus,(uint16_t)(0x21dfu+j),frame[j]));
                assert(theron_v1_scene_cold_bus_write(&host->bus,0x2000,0x68));
                assert(theron_v1_scene_cold_bus_write(&host->bus,0x4036,0x50));
                host->bus.mpr[3]=0x74; host->bus.mpr[6]=0x6d;
                host->cpu.pc=0x59bb; host->cpu.sp=0xde; host->cpu.p=0x02;
                unsigned cycles=0;
                for(unsigned j=0;j<sizeof frame;j++) {
                    if(j==2 || j==5 || j==6) continue;
                    assert(theron_v1_scene_cold_bus_write(&host->bus,(uint16_t)(0x21dfu+j),frame[j]^1u));
                    TheronV1ColdCpu probe=host->cpu;
                    assert(theron_v1_native_loaded_entry_step(&host->bus,&probe,&cycles)==THERON_LOADED_ENTRY_INVALID);
                    assert(probe.pc==0x59bb && probe.sp==0xde);
                    assert(theron_v1_scene_cold_bus_write(&host->bus,(uint16_t)(0x21dfu+j),frame[j]));
                }
                assert(theron_v1_native_loaded_entry_step(&host->bus,&host->cpu,&cycles)==THERON_LOADED_ENTRY_STEP);
                assert(host->cpu.pc==0x59bc && host->cpu.x==0 && cycles==2);
                host->cpu=saved_cpu;
                memcpy(ram,saved_ram,sizeof saved_ram); memcpy(cd,saved_cd,sizeof saved_cd);
                memcpy(host->bus.mpr,saved_mpr,sizeof saved_mpr);
            }
            /* US bounds' synthetic $457D return leaves the far wrapper
             * and its selected-slot caller on the hardware stack. */
            {
                TheronV1ColdCpu saved_cpu=host->cpu;
                uint8_t saved_ram[8192],saved_cd[262144],saved_mpr[8];
                memcpy(saved_ram,ram,sizeof saved_ram);
                memcpy(saved_cd,cd,sizeof saved_cd);
                memcpy(saved_mpr,host->bus.mpr,sizeof saved_mpr);
                project(&host->bus,t2,n2,jp,iso,0x68,0x457e,39,2);
                project(&host->bus,t2,n2,jp,iso,0x68,0x5d72,6,2);
                project(&host->bus,t2,n2,jp,iso,0x6d,0xc4c5,8,6);
                static const uint8_t frame[]={0x27,0x46,0x6e,0x50,0x5d,0xe2,0xc5};
                for(unsigned j=0;j<sizeof frame;j++)
                    assert(theron_v1_scene_cold_bus_write(&host->bus,(uint16_t)(0x21ecu+j),frame[j]));
                host->bus.mpr[6]=0x6d;
                host->cpu.pc=0x457e; host->cpu.sp=0xeb; host->cpu.p=0;
                unsigned cycles=0;
                for(unsigned j=0;j<sizeof frame;j++) {
                    assert(theron_v1_scene_cold_bus_write(&host->bus,(uint16_t)(0x21ecu+j),frame[j]^1u));
                    TheronV1ColdCpu probe=host->cpu;
                    assert(!theron_v1_native_game_command_reference_restore_step(&host->bus,&probe,false,&cycles));
                    assert(probe.pc==0x457e && probe.sp==0xeb);
                    assert(theron_v1_scene_cold_bus_write(&host->bus,(uint16_t)(0x21ecu+j),frame[j]));
                }
                assert(theron_v1_native_game_command_reference_restore_step(&host->bus,&host->cpu,false,&cycles));
                assert(host->cpu.pc==0x4580 && host->cpu.sp==0xeb && cycles==4);
                host->cpu=saved_cpu;
                memcpy(ram,saved_ram,sizeof saved_ram); memcpy(cd,saved_cd,sizeof saved_cd);
                memcpy(host->bus.mpr,saved_mpr,sizeof saved_mpr);
            }
            /* The post-copy attribute square retains $C331 instead
             * of the direction square's $C2A8 return. */
            {
                TheronV1NativeGameTimed saved_game=game;
                TheronV1ColdCpu saved_cpu=host->cpu;
                uint8_t saved_ram[8192],saved_cd[262144],saved_mpr[8];
                memcpy(saved_ram,ram,sizeof saved_ram);
                memcpy(saved_cd,cd,sizeof saved_cd);
                memcpy(saved_mpr,host->bus.mpr,sizeof saved_mpr);
                project(&host->bus,t2,n2,jp,iso,0x6d,0xc32fu,3,6);
                project(&host->bus,t2,n2,jp,iso,0x68,0x5039u,10,2);
                project(&host->bus,t2,n2,jp,iso,0x68,0x4fc7u,11,2);
                assert(theron_v1_scene_cold_bus_write(&host->bus,0x21e8u,0x31u));
                assert(theron_v1_scene_cold_bus_write(&host->bus,0x21e9u,0xc3u));
                host->cpu.pc=0x5039u; host->cpu.sp=0xe7u;
                assert(theron_v1_native_game_timed_step(&game,THERON_CPU_CLOCK_HIGH,10000,&vector)==THERON_NATIVE_GAME_TIMED_STEP);
                assert(host->cpu.pc==0x5040u && host->cpu.sp==0xe5u);
                assert(theron_v1_native_game_timed_step(&game,THERON_CPU_CLOCK_HIGH,10000,&vector)==THERON_NATIVE_GAME_TIMED_STEP);
                assert(host->cpu.pc==0x4fc7u && host->cpu.sp==0xe3u);
                assert(theron_v1_native_game_timed_step(&game,THERON_CPU_CLOCK_HIGH,10000,&vector)==THERON_NATIVE_GAME_TIMED_STEP);
                assert(host->cpu.pc==0x4540u && host->cpu.sp==0xe1u);
                project(&host->bus,t2,n2,jp,iso,0x68,0x4540u,101,2);
                for(unsigned j=0;host->cpu.pc!=0x5043u && j<100;j++) {
                    assert(theron_v1_native_game_timed_step(&game,THERON_CPU_CLOCK_HIGH,10000,&vector)==THERON_NATIVE_GAME_TIMED_STEP);
                }
                assert(host->cpu.pc==0x5043u && host->cpu.sp==0xe5u && host->bus.mpr[6]==0x6du);
                game=saved_game; host->cpu=saved_cpu;
                memcpy(ram,saved_ram,sizeof saved_ram);
                memcpy(cd,saved_cd,sizeof saved_cd);
                memcpy(host->bus.mpr,saved_mpr,sizeof saved_mpr);
            }
            /* The selected US command also calls the shared pointer reader
             * directly. Preserve the surrounding fixture while exercising
             * its authentic $C2EC return frame. */
            {
                TheronV1NativeGameTimed saved_game=game;
                TheronV1ColdCpu saved_cpu=host->cpu;
                uint8_t saved_ram[8192],saved_cd[262144],saved_mpr[8];
                memcpy(saved_ram,ram,sizeof saved_ram);
                memcpy(saved_cd,cd,sizeof saved_cd);
                memcpy(saved_mpr,host->bus.mpr,sizeof saved_mpr);
                project(&host->bus,t2,n2,jp,iso,0x68,0x517e,25,2);
                static const uint8_t frame[]={0xec,0xc2,0x7d,0x45,0x27,0x46,
                    0x6e,0x50,0x5d,0xe2,0xc5};
                for(unsigned j=0;j<sizeof frame;j++)
                    assert(theron_v1_scene_cold_bus_write(&host->bus,(uint16_t)(0x21e8u+j),frame[j]));
                assert(theron_v1_scene_cold_bus_write(&host->bus,0x2036u,0xfeu));
                assert(theron_v1_scene_cold_bus_write(&host->bus,0x2037u,0xffu));
                host->cpu.pc=0x517eu; host->cpu.sp=0xe7u;
                for(unsigned j=0;host->cpu.pc!=0xc2edu && j<20;j++)
                    assert(theron_v1_native_game_timed_step(&game,THERON_CPU_CLOCK_HIGH,10000,&vector)==THERON_NATIVE_GAME_TIMED_STEP);
                assert(host->cpu.pc==0xc2edu && host->cpu.sp==0xe9u);
                host->cpu.pc=0x517eu; host->cpu.sp=0xe7u;
                assert(theron_v1_scene_cold_bus_write(&host->bus,0x2037u,0u));
                for(unsigned j=0;host->cpu.pc!=0x5147u && j<20;j++) {
                    int r=theron_v1_native_game_timed_step(&game,THERON_CPU_CLOCK_HIGH,10000,&vector);
                    assert(r==THERON_NATIVE_GAME_TIMED_STEP);
                }
                assert(host->cpu.pc==0x5147u && host->cpu.sp==0xe5u);
                assert(theron_v1_native_game_timed_step(&game,THERON_CPU_CLOCK_HIGH,10000,&vector)==THERON_NATIVE_GAME_TIMED_STEP);
                assert(host->cpu.pc==0x5111u && host->cpu.sp==0xe3u);
                for(unsigned j=0;host->cpu.pc!=0x518cu && j<10000;j++)
                    assert(theron_v1_native_game_timed_step(&game,THERON_CPU_CLOCK_HIGH,10000,&vector)==THERON_NATIVE_GAME_TIMED_STEP);
                assert(host->cpu.pc==0x518cu && host->cpu.sp==0xe7u);
                project(&host->bus,t2,n2,jp,iso,0x6d,0xc2a9,106,6);
                project(&host->bus,t2,n2,jp,iso,0x68,0x5109,15,2);
                assert(theron_v1_scene_cold_bus_write(&host->bus,0x203au,0x40u));
                assert(theron_v1_scene_cold_bus_write(&host->bus,0x203bu,0x20u));
                assert(theron_v1_scene_cold_bus_write(&host->bus,0x2040u,0u));
                assert(theron_v1_scene_cold_bus_write(&host->bus,0x2041u,0u));
                for(unsigned j=0;host->cpu.pc!=0xc2afu && j<20;j++)
                    assert(theron_v1_native_game_timed_step(&game,THERON_CPU_CLOCK_HIGH,10000,&vector)==THERON_NATIVE_GAME_TIMED_STEP);
                assert(host->cpu.pc==0xc2afu && host->cpu.sp==0xe9u);
                assert(theron_v1_scene_cold_bus_write(&host->bus,0x2036u,0u));
                for(unsigned j=0;host->cpu.pc!=0xc2beu && j<20;j++)
                    assert(theron_v1_native_game_timed_step(&game,THERON_CPU_CLOCK_HIGH,10000,&vector)==THERON_NATIVE_GAME_TIMED_STEP);
                assert(host->cpu.pc==0xc2beu && host->cpu.sp==0xe9u);
                game=saved_game; host->cpu=saved_cpu;
                memcpy(ram,saved_ram,sizeof saved_ram);
                memcpy(cd,saved_cd,sizeof saved_cd);
                memcpy(host->bus.mpr,saved_mpr,sizeof saved_mpr);
            }
            {
                TheronV1NativeGameTimed saved_game=game;
                TheronV1ColdCpu saved_cpu=host->cpu;
                uint8_t saved_ram[8192],saved_cd[262144],saved_mpr[8];
                memcpy(saved_ram,ram,sizeof saved_ram);
                memcpy(saved_cd,cd,sizeof saved_cd);
                memcpy(saved_mpr,host->bus.mpr,sizeof saved_mpr);
                project(&host->bus,t2,n2,jp,iso,0x6d,0xc3ac,40,6);
                project(&host->bus,t2,n2,jp,iso,0x6d,0xc421,2,6);
                assert(theron_v1_scene_cold_bus_write(&host->bus,0x21e8,0x54));
                assert(theron_v1_scene_cold_bus_write(&host->bus,0x21e9,0xc3));
                assert(theron_v1_scene_cold_bus_write(&host->bus,0x20bb,0xff));
                host->cpu.pc=0xc3ac; host->cpu.sp=0xe9;
                for(unsigned j=0;host->cpu.pc!=0xc3b2 && j<4;j++)
                    assert(theron_v1_native_game_timed_step(&game,THERON_CPU_CLOCK_HIGH,10000,&vector)==THERON_NATIVE_GAME_TIMED_STEP);
                assert(host->cpu.pc==0xc3b2 && host->cpu.a==0xff);
                /* The live $C3AC value $C3 selects $C4BA's packed-pointer
                 * call. Its return is the same post-copy $C332 path. */
                project(&host->bus,t2,n2,jp,iso,0x6d,0xc341,14,6);
                project(&host->bus,t2,n2,jp,iso,0x6d,0xc4b4,11,6);
                project(&host->bus,t2,n2,jp,iso,0x6d,0x517e,25,6);
                assert(theron_v1_scene_cold_bus_write(&host->bus,0x20bb,0xc3));
                assert(theron_v1_scene_cold_bus_write(&host->bus,0x2036,0xfe));
                assert(theron_v1_scene_cold_bus_write(&host->bus,0x2037,0xff));
                host->cpu.pc=0xc3ac;
                for(unsigned j=0;host->cpu.pc!=0xc332 && j<30;j++)
                    assert(theron_v1_native_game_timed_step(&game,THERON_CPU_CLOCK_HIGH,10000,&vector)==THERON_NATIVE_GAME_TIMED_STEP);
                assert(host->cpu.pc==0xc332 && host->cpu.sp==0xe9);
                /* The empty attribute branch enters a nested far call,
                 * then copies the two-byte pointer into $36/$37. */
                project(&host->bus,t2,n2,jp,iso,0x6d,0xc313u,45,6);
                project(&host->bus,t2,n2,jp,iso,0x6d,0xc4c0u,13,6);
                project(&host->bus,t2,n2,jp,iso,0x68,0x45e3u,80,2);
                project(&host->bus,t2,n2,jp,iso,0x6d,0xc0c2u,30,6);
                assert(theron_v1_scene_cold_bus_write(&host->bus,0x20a8,0x12));
                assert(theron_v1_scene_cold_bus_write(&host->bus,0x20a9,0x34));
                assert(theron_v1_scene_cold_bus_write(&host->bus,0x2e2d,0xff));
                for(unsigned j=0;host->cpu.pc!=0xc4cc && j<250;j++)
                    assert(theron_v1_native_game_timed_step(&game,THERON_CPU_CLOCK_HIGH,10000,&vector)==THERON_NATIVE_GAME_TIMED_STEP);
                uint8_t low=0,high=0;
                assert(host->cpu.pc==0xc4cc && host->bus.mpr[6]==0x6d);
                assert(theron_v1_scene_cold_bus_read(&host->bus,0x2036,&low) && low==0x12);
                assert(theron_v1_scene_cold_bus_read(&host->bus,0x2037,&high) && high==0x34);
                game=saved_game; host->cpu=saved_cpu;
                memcpy(ram,saved_ram,sizeof saved_ram);
                memcpy(cd,saved_cd,sizeof saved_cd);
                memcpy(host->bus.mpr,saved_mpr,sizeof saved_mpr);
            }
            {
                TheronV1NativeGameTimed saved_game=game;
                TheronV1ColdCpu saved_cpu=host->cpu;
                uint8_t saved_ram[8192],saved_cd[262144],saved_mpr[8];
                memcpy(saved_ram,ram,sizeof saved_ram);
                memcpy(saved_cd,cd,sizeof saved_cd);
                memcpy(saved_mpr,host->bus.mpr,sizeof saved_mpr);
                project(&host->bus,t2,n2,jp,iso,0x6d,0xc477,55,6);
                project(&host->bus,t2,n2,jp,iso,0x68,0x51d4,11,2);
                project(&host->bus,t2,n2,jp,iso,0x68,0x51b7,10,2);
                project(&host->bus,t2,n2,jp,iso,0x68,0x51df,10,2);
                project(&host->bus,t2,n2,jp,iso,0x68,0x5147,55,2);
                project(&host->bus,t2,n2,jp,iso,0x68,0x5111,7,2);
                project(&host->bus,t2,n2,jp,iso,0x68,0x44ed,10,2);
                project(&host->bus,t2,n2,jp,iso,0x68,0x51ca,10,2);
                assert(theron_v1_scene_cold_bus_write(&host->bus,0x21e8,0x54));
                assert(theron_v1_scene_cold_bus_write(&host->bus,0x21e9,0xc3));
                host->cpu.pc=0xc477; host->cpu.sp=0xe9;
                {
                    TheronV1ColdCpu probe=host->cpu; unsigned cycles=0;
                    assert(theron_v1_scene_cold_bus_write(&host->bus,0x21ec,0x26));
                    assert(!theron_v1_native_pose_target_step(&host->bus,&probe,false,&game.pose_far,&cycles));
                    assert(theron_v1_scene_cold_bus_write(&host->bus,0x21ec,0x27));
                    assert(probe.pc==0xc477 && probe.sp==0xe9);
                }
                for(unsigned j=0;host->cpu.pc!=0x5111 && j<15;j++)
                    assert(theron_v1_native_game_timed_step(&game,THERON_CPU_CLOCK_HIGH,10000,&vector)==THERON_NATIVE_GAME_TIMED_STEP);
                assert(host->cpu.pc==0x5111 && host->cpu.sp==0xdf);
                for(unsigned j=0;host->cpu.pc!=0x51cf && j<20000;j++) {
                    unsigned pc=host->cpu.pc,sp=host->cpu.sp;
                    int r=theron_v1_native_game_timed_step(&game,THERON_CPU_CLOCK_HIGH,10000,&vector);
                    if(r!=THERON_NATIVE_GAME_TIMED_STEP) fprintf(stderr,"later builder fault %04x sp=%02x r=%d\n",pc,sp,r);
                    assert(r==THERON_NATIVE_GAME_TIMED_STEP);
                }
                assert(host->cpu.pc==0x51cf && host->cpu.sp==0xe3);
                game=saved_game; host->cpu=saved_cpu;
                memcpy(ram,saved_ram,sizeof saved_ram);
                memcpy(cd,saved_cd,sizeof saved_cd);
                memcpy(host->bus.mpr,saved_mpr,sizeof saved_mpr);
            }
            project(&host->bus,t2,n2,jp,iso,0x6d,0xc350,47,6);
            project(&host->bus,t2,n2,jp,iso,0x6d,0xc37c,18,6);
            for (unsigned j=0;host->cpu.pc!=0xc350u && j<20;j++)
                assert(theron_v1_native_game_timed_step(&game,THERON_CPU_CLOCK_HIGH,10000,&vector)==THERON_NATIVE_GAME_TIMED_STEP);
            assert(host->cpu.pc==0xc350u && host->cpu.sp==0xe9u);
            for (unsigned j=0;host->cpu.pc!=0x5251u && j<5;j++)
                assert(theron_v1_native_game_timed_step(&game,THERON_CPU_CLOCK_HIGH,10000,&vector)==THERON_NATIVE_GAME_TIMED_STEP);
            assert(host->cpu.pc==0x5251u && host->cpu.sp==0xe7u);
            assert(theron_v1_scene_cold_bus_write(&host->bus,0x4036u,region));
            assert(theron_v1_scene_cold_bus_write(&host->bus,0x2000u,type_base));
            host->bus.mpr[3]=type_mpr;
            /* Restore the consumed synthetic frame for the next fixture. */
            assert(theron_v1_scene_cold_bus_write(&host->bus,0x21e2u,0x7du));
            assert(theron_v1_scene_cold_bus_write(&host->bus,0x21e3u,0x45u));
            assert(theron_v1_scene_cold_bus_write(&host->bus,0x21e4u,0x42u));
            assert(theron_v1_scene_cold_bus_write(&host->bus,0x21e5u,0x50u));
            assert(theron_v1_scene_cold_bus_write(&host->bus,0x21e6u,0x3au));
            assert(theron_v1_scene_cold_bus_write(&host->bus,0x21e7u,0x50u));
            assert(theron_v1_scene_cold_bus_write(&host->bus,0x21e8u,0xa8u));
            assert(theron_v1_scene_cold_bus_write(&host->bus,0x21e9u,0xc2u));
            host->cpu=saved_square_cpu;
            host->bus.mpr[3]=saved_square_mpr3;
            /* The scan maps the next bank using the live MPR3 value.
             * $4515 preserves flags and returns the bank offset in A. */
            project(&host->bus,t2,n2,jp,iso,0x68,0x4515,23,2);
            uint8_t saved_base=0;
            assert(theron_v1_scene_cold_bus_read(&host->bus,0x2000u,&saved_base));
            assert(theron_v1_scene_cold_bus_write(&host->bus,0x2000u,0x68u));
            host->bus.mpr[3]=0x75u;
            host->cpu.pc=0x501du;
            uint8_t saved_flags=host->cpu.p;
            for (unsigned j=0;host->cpu.pc!=0x5020u && j<10;j++)
                assert(theron_v1_native_game_timed_step(&game,THERON_CPU_CLOCK_HIGH,10000,&vector)==THERON_NATIVE_GAME_TIMED_STEP);
            assert(host->cpu.pc==0x5020u && host->cpu.sp==0xe1u);
            assert(host->cpu.a==0x0du && host->cpu.p==(uint8_t)(saved_flags&~0x10u));
            for (unsigned j=0;host->cpu.pc!=0x4ffdu && j<20;j++)
                assert(theron_v1_native_game_timed_step(&game,THERON_CPU_CLOCK_HIGH,10000,&vector)==THERON_NATIVE_GAME_TIMED_STEP);
            assert(host->cpu.pc==0x4ffdu && host->cpu.sp==0xe1u && host->bus.mpr[3]==0x76u);
            assert(theron_v1_scene_cold_bus_write(&host->bus,0x2000u,saved_base));
            host->cpu=saved_square_cpu;
            host->bus.mpr[3]=saved_square_mpr3;
            /* The direction gate's BSR enters the square-address helper
             * with the original caller frame still on the stack. */
            project(&host->bus,t2,n2,jp,iso,0x68,0x50cc,58,2);
            project(&host->bus,t2,n2,jp,iso,0x68,0x4fac,11,2);
            project(&host->bus,t2,n2,jp,iso,0x68,0x44ed,10,2);
            assert(theron_v1_scene_cold_bus_write(&host->bus,0x21e8u,0x8cu));
            assert(theron_v1_scene_cold_bus_write(&host->bus,0x21e9u,0xc2u));
            host->cpu.pc=0x5100u; host->cpu.sp=0xe7u;
            assert(theron_v1_native_game_timed_step(&game,THERON_CPU_CLOCK_HIGH,10000,&vector)==THERON_NATIVE_GAME_TIMED_STEP);
            assert(host->cpu.pc==0x50ccu && host->cpu.sp==0xe5u);
            assert(theron_v1_native_game_timed_step(&game,THERON_CPU_CLOCK_HIGH,10000,&vector)==THERON_NATIVE_GAME_TIMED_STEP);
            assert(host->cpu.pc==0x50cdu && host->cpu.sp==0xe4u);
            assert(theron_v1_scene_cold_bus_write(&host->bus,0x2000u,0x68u));
            assert(theron_v1_scene_cold_bus_write(&host->bus,0x2001u,0));
            assert(theron_v1_scene_cold_bus_write(&host->bus,0x202au,0));
            assert(theron_v1_scene_cold_bus_write(&host->bus,0x202bu,0x20));
            assert(theron_v1_scene_cold_bus_write(&host->bus,0x202cu,0));
            assert(theron_v1_scene_cold_bus_write(&host->bus,0x2033u,0));
            uint8_t saved_mpr3=host->bus.mpr[3];
            for (unsigned j=0;host->cpu.pc!=0x5102u && j<100;j++)
                assert(theron_v1_native_game_timed_step(&game,THERON_CPU_CLOCK_HIGH,10000,&vector)==THERON_NATIVE_GAME_TIMED_STEP);
            assert(host->cpu.pc==0x5102u && host->cpu.sp==0xe7u && host->bus.mpr[3]==0x68u);
            host->bus.mpr[3]=saved_mpr3;
        }
    }
    /* Exercise the alternate game RTI and the System Card RTI with
     * an explicitly controlled interrupt frame. Both must expose the
     * restored interrupt mask before the next instruction. */
    for (unsigned system=0;system<2;system++) {
        memset(&game,0,sizeof game);
        game.bound=true; game.timed=timed; game.sample=count_irq;
        game.context=&samples; game.previous_p=0x04;
        game.irq.entered=true;
        game.irq.dispatched=!system;
        game.game_irq_base=system ? 0u : (jp ? 0x42bcu : 0x42bfu);
        host->cpu.pc=system ? 0xe8e2u : (uint16_t)(game.game_irq_base+13u);
        host->cpu.p=0x04; host->cpu.sp=0xf0;
        ram[0x1f1]=0x00; ram[0x1f2]=0x78; ram[0x1f3]=0x56;
        uint16_t vector=0;
        assert(theron_v1_native_game_timed_step(&game,THERON_CPU_CLOCK_HIGH,10000,&vector)
            ==THERON_NATIVE_GAME_TIMED_STEP);
        assert(host->cpu.pc==0x5678 && host->cpu.p==0 && game.previous_p==0);
    }
    if (!jp) {
        /* The preceding owner can leave a scene-call boundary pending at
         * $B0A8. The live US descriptor must claim it before that boundary. */
        host->bus.mpr[0]=0xff; host->bus.mpr[1]=0xf8; host->bus.mpr[2]=0x68;
        host->bus.mpr[3]=0x74; host->bus.mpr[4]=0x78; host->bus.mpr[5]=0x70;
        host->bus.mpr[6]=0x69; host->bus.mpr[7]=0;
        project(&host->bus,t2,n2,false,false,0x70,0xb0a8,8,5);
        project(&host->bus,t2,n2,false,false,0x70,0xb322,21,5);
        assert(theron_v1_scene_cold_bus_write(&host->bus,0xb0a9,0x22));
        assert(theron_v1_scene_cold_bus_write(&host->bus,0xb0aa,0xb3));
        const uint8_t frame[]={0,0,0x2c,0x42,0x76,0x40};
        for(unsigned i=0;i<sizeof frame;i++)
            assert(theron_v1_scene_cold_bus_write(&host->bus,(uint16_t)(0x21fa+i),frame[i]));
        host->cpu=(TheronV1ColdCpu){.pc=0xb0a8,.sp=0xf9,.p=3,.a=0,.x=3,.y=1};
        assert(theron_v1_native_game_timed_bind(&game,timed,count_irq,&samples,host->cpu.p));
        game.scene_chain_enabled=true; game.scene_prelude_call=true;
        uint16_t vector=0;
        assert(theron_v1_native_game_timed_step(&game,THERON_CPU_CLOCK_HIGH,10000,&vector)==
            THERON_NATIVE_GAME_TIMED_STEP);
        assert(host->cpu.pc==0xb322 && host->cpu.sp==0xf7 &&
            game.scene_phase==148 && !game.scene_prelude_call);
        /* The inline clip changes the two data windows before returning
         * to $B33E. The descriptor code and saved return frame remain live. */
        host->bus.mpr[3]=0x7a; host->bus.mpr[4]=0x7b;
        project(&host->bus,t2,n2,false,false,0x70,0xb33e,43,5);
        assert(theron_v1_scene_cold_bus_write(&host->bus,0x21f8,0xaa));
        assert(theron_v1_scene_cold_bus_write(&host->bus,0x21f9,0xb0));
        TheronV1ColdCpu clip_return={.pc=0xb33e,.sp=0xf7,.p=0x80,.a=0xa2,.x=0,.y=1};
        unsigned clip_cycles=0;
        assert(theron_v1_native_scene_us_b0a8_frame(&host->bus,clip_return.sp,true));
        assert(theron_v1_native_scene_us_b0a8_step(&host->bus,&clip_return,&clip_cycles)==UB0_STEP);
        assert(clip_return.pc==0xb340 && clip_return.sp==0xf7 && clip_cycles==4);
        assert(theron_v1_scene_cold_bus_write(&host->bus,0x21f8,0xab));
        assert(!theron_v1_native_scene_us_b0a8_frame(&host->bus,0xf7,true));
        assert(theron_v1_scene_cold_bus_write(&host->bus,0x21f8,0xaa));
        /* The US renderer's $44ED mapper executes a 39-cycle helper
         * at $AEC0. The timed owner must budget the entire operation. */
        host->bus.mpr[3]=0x74; host->bus.mpr[4]=0x7b;
        project(&host->bus,t2,n2,false,false,0x70,0xaebb,136,5);
        project(&host->bus,t2,n2,false,false,0x68,0x44ed,10,2);
        const uint8_t render_frame[]={0x07,0x4b,0xb3,0xaa,0xb0,0,0,0x2c,0x42,0x76,0x40};
        for(unsigned i=0;i<sizeof render_frame;i++)
            assert(theron_v1_scene_cold_bus_write(&host->bus,(uint16_t)(0x21f5+i),render_frame[i]));
        host->cpu=(TheronV1ColdCpu){.pc=0xaec0,.sp=0xf4,.p=0,.a=0x0c,.x=7,.y=0};
        assert(theron_v1_native_game_timed_bind(&game,timed,count_irq,&samples,host->cpu.p));
        game.scene_chain_enabled=true; game.scene_phase=202u;
        uint16_t render_vector=0;
        assert(theron_v1_native_game_timed_step(&game,THERON_CPU_CLOCK_HIGH,UINT64_MAX,&render_vector)==
            THERON_NATIVE_GAME_TIMED_STEP);
        assert(host->cpu.pc==0xaec3 && host->cpu.sp==0xf4 && game.scene_phase==202u);
        /* $5983 stores the new return in $2001 and pushes the old
         * descriptor pointer, rather than leaving $AF42 on the stack. */
        host->bus.mpr[3]=0x74; host->bus.mpr[4]=0x7b;
        project(&host->bus,t2,n2,false,false,0x69,0xcdf4,23,6);
        project(&host->bus,t2,n2,false,false,0x69,0xce14,3,6);
        for(unsigned i=0;i<4;i++)
            assert(theron_v1_scene_cold_bus_write(&host->bus,(uint16_t)(0x2001+i),
                (const uint8_t[]){0x42,0xaf,0xf7,0xcd}[i]));
        const uint8_t saved_pointer_frame[]={0x1c,0xa2,0x07,0x0d,0x4b,0xb3,
            0xaa,0xb0,0,0,0x2c,0x42,0x76,0x40};
        for(unsigned i=0;i<sizeof saved_pointer_frame;i++)
            assert(theron_v1_scene_cold_bus_write(&host->bus,(uint16_t)(0x21f2+i),
                saved_pointer_frame[i]));
        TheronV1ColdCpu clip_call={.pc=0xcdf7,.sp=0xf1,.p=1};
        unsigned inline_cycles=0;
        assert(ub0_render_clip_call(&host->bus,&clip_call,&inline_cycles));
        assert(clip_call.pc==0xce14 && clip_call.sp==0xef && inline_cycles==8);
        assert(ub0_render_clip_call(&host->bus,&clip_call,&inline_cycles));
        assert(clip_call.pc==0xc200 && clip_call.sp==0xed && inline_cycles==7);
        assert(theron_v1_scene_cold_bus_write(&host->bus,0x21f2,0x1d));
        clip_call=(TheronV1ColdCpu){.pc=0xcdf7,.sp=0xf1,.p=1};
        assert(!ub0_render_clip_call(&host->bus,&clip_call,&inline_cycles));
        /* The $C200 return enters the source-selected $CE17 renderer
         * continuation with the inline dispatcher's saved pointer live. */
        host->bus.mpr[3]=0x74; host->bus.mpr[4]=0x7b;
        project(&host->bus,t2,n2,false,false,0x69,0xce17,120,6);
        project(&host->bus,t2,n2,false,false,0x69,0xc2bf,19,6);
        const uint8_t finish_frame[]={0xf8,0xcd,0x1c,0xa2,0x07,0x0d,0x4b,0xb3,
            0xaa,0xb0,0,0,0x2c,0x42,0x76,0x40};
        for(unsigned i=0;i<sizeof finish_frame;i++)
            assert(theron_v1_scene_cold_bus_write(&host->bus,(uint16_t)(0x21f0+i),finish_frame[i]));
        host->cpu=(TheronV1ColdCpu){.pc=0xce17,.sp=0xef,.p=1,.a=0x61,.x=0xb2,.y=0x61};
        assert(theron_v1_native_game_timed_bind(&game,timed,count_irq,&samples,host->cpu.p));
        game.scene_chain_enabled=true; game.scene_phase=206u;
        uint16_t finish_vector=0;
        /* The US $CE14 call reaches the shared descriptor with US
         * $44ED/$44F7 mapper code and the live $AF42 return pointer. */
        project(&host->bus,t2,n2,false,false,0x69,0xc200,0x47,6);
        project(&host->bus,t2,n2,false,false,0x68,0x44ed,20,2);
        assert(theron_v1_scene_cold_bus_write(&host->bus,0x21ee,0x16));
        assert(theron_v1_scene_cold_bus_write(&host->bus,0x21ef,0xce));
        assert(theron_v1_scene_cold_bus_write(&host->bus,0xaf40,0x20));
        assert(theron_v1_scene_cold_bus_write(&host->bus,0xaf41,0xf4));
        assert(theron_v1_scene_cold_bus_write(&host->bus,0xaf42,0xcd));
        TheronV1ColdCpu saved_cpu=host->cpu;
        host->cpu=(TheronV1ColdCpu){.pc=0xc200,.sp=0xed,.p=1,.a=0x61,.x=0xb2,.y=0x61};
        assert(theron_v1_native_game_timed_step(&game,THERON_CPU_CLOCK_HIGH,UINT64_MAX,&finish_vector)==
            THERON_NATIVE_GAME_TIMED_STEP);
        assert(host->cpu.pc==0xc202 && host->cpu.sp==0xed && game.scene_phase==206u);
        host->cpu=saved_cpu;
        assert(theron_v1_native_game_timed_bind(&game,timed,count_irq,&samples,host->cpu.p));
        game.scene_chain_enabled=true; game.scene_phase=209u;
        assert(theron_v1_native_game_timed_step(&game,THERON_CPU_CLOCK_HIGH,UINT64_MAX,&finish_vector)==
            THERON_NATIVE_GAME_TIMED_STEP);
        assert(host->cpu.pc==0xce18 && host->cpu.sp==0xef && game.scene_phase==209u);
        /* The coordinate bounds use the same source bytes in both
         * regions, with the US inline return and saved pointer. */
        project(&host->bus,t2,n2,false,false,0x69,0xce89,69,6);
        project(&host->bus,t2,n2,false,false,0x69,0xc2d2,79,6);
        host->cpu.pc=0xce89;
        game.scene_phase=212u;
        assert(theron_v1_native_game_timed_step(&game,THERON_CPU_CLOCK_HIGH,UINT64_MAX,&finish_vector)==
            THERON_NATIVE_GAME_TIMED_STEP);
        assert(host->cpu.pc==0xce8a && host->cpu.sp==0xef && game.scene_phase==212u);
        project(&host->bus,t2,n2,false,false,0x69,0xc321,67,6);
        assert(theron_v1_scene_cold_bus_write(&host->bus,0x21ee,0xcd));
        assert(theron_v1_scene_cold_bus_write(&host->bus,0x21ef,0xce));
        host->cpu.pc=0xc321; host->cpu.sp=0xed; game.scene_phase=213u;
        assert(theron_v1_native_game_timed_step(&game,THERON_CPU_CLOCK_HIGH,UINT64_MAX,&finish_vector)==
            THERON_NATIVE_GAME_TIMED_STEP);
        assert(host->cpu.pc==0xc324 && host->cpu.sp==0xed && game.scene_phase==213u);
        project(&host->bus,t2,n2,false,false,0x69,0xcece,133,6);
        host->cpu.pc=0xcece; host->cpu.sp=0xef; game.scene_phase=214u;
        assert(theron_v1_native_game_timed_step(&game,THERON_CPU_CLOCK_HIGH,UINT64_MAX,&finish_vector)==
            THERON_NATIVE_GAME_TIMED_STEP);
        assert(host->cpu.pc==0xced1 && host->cpu.sp==0xef && game.scene_phase==214u);
        /* $C364 and its $CF53 leaf retain the $CF52 and $CDF8
         * return frames from the US projection path. */
        project(&host->bus,t2,n2,false,false,0x69,0xc364,58,6);
        project(&host->bus,t2,n2,false,false,0x69,0xcf53,13,6);
        project(&host->bus,t2,n2,false,false,0x69,0xcdf9,2,6);
        const uint8_t output_frame[]={0x52,0xcf,0xf8,0xcd,0x1c,0xa2};
        for(unsigned i=0;i<sizeof output_frame;i++)
            assert(theron_v1_scene_cold_bus_write(&host->bus,(uint16_t)(0x21eeu + i),output_frame[i]));
        host->cpu=(TheronV1ColdCpu){.pc=0xc364,.sp=0xed,.p=1,.y=6};
        game.scene_phase=215u;
        assert(theron_v1_native_game_timed_step(&game,THERON_CPU_CLOCK_HIGH,UINT64_MAX,&finish_vector)==
            THERON_NATIVE_GAME_TIMED_STEP);
        assert(host->cpu.pc==0xc366 && host->cpu.sp==0xed && game.scene_phase==215u);
        TheronV1ColdCpu rejected=host->cpu; unsigned rejected_cycles=0;
        assert(theron_v1_scene_cold_bus_write(&host->bus,0x21ee,0x53));
        assert(!ub0_render_output_step(&host->bus,&rejected,&rejected_cycles));
        assert(theron_v1_scene_cold_bus_write(&host->bus,0x21ee,0x52));
        host->cpu.pc=0xc39d;
        assert(theron_v1_native_game_timed_step(&game,THERON_CPU_CLOCK_HIGH,UINT64_MAX,&finish_vector)==
            THERON_NATIVE_GAME_TIMED_STEP);
        assert(host->cpu.pc==0xcf53 && host->cpu.sp==0xef && game.scene_phase==215u);
        host->cpu.pc=0xcf5f;
        assert(theron_v1_native_game_timed_step(&game,THERON_CPU_CLOCK_HIGH,UINT64_MAX,&finish_vector)==
            THERON_NATIVE_GAME_TIMED_STEP);
        assert(host->cpu.pc==0xcdf9 && host->cpu.sp==0xf1 && game.scene_phase==215u);
        host->cpu.p=1;
        project(&host->bus,t2,n2,false,false,0x69,0xcdf9,15,6);
        assert(theron_v1_native_game_timed_step(&game,THERON_CPU_CLOCK_HIGH,UINT64_MAX,&finish_vector)==
            THERON_NATIVE_GAME_TIMED_STEP);
        assert(host->cpu.pc==0xcdfb && game.scene_phase==215u);
        assert(theron_v1_native_game_timed_step(&game,THERON_CPU_CLOCK_HIGH,UINT64_MAX,&finish_vector)==
            THERON_NATIVE_GAME_TIMED_STEP);
        assert(game.scene_tii.active && game.scene_tii.src==0x2090 && game.scene_tii.dst==0x2897);
        for(unsigned i=0;i<4;i++)
            assert(theron_v1_scene_cold_bus_write(&host->bus,(uint16_t)(0x2090u+i),(uint8_t)i));
        unsigned copy_steps=0;
        while(game.scene_tii.active && copy_steps++<1000)
            assert(theron_v1_native_game_timed_step(&game,THERON_CPU_CLOCK_HIGH,UINT64_MAX,&finish_vector)==
                THERON_NATIVE_GAME_TIMED_STEP);
        assert(copy_steps<1000 && host->cpu.pc==0xce02);
        assert(theron_v1_native_game_timed_step(&game,THERON_CPU_CLOCK_HIGH,UINT64_MAX,&finish_vector)==
            THERON_NATIVE_GAME_TIMED_STEP);
        assert(host->cpu.pc==0xce04);
        assert(theron_v1_native_game_timed_step(&game,THERON_CPU_CLOCK_HIGH,UINT64_MAX,&finish_vector)==
            THERON_NATIVE_GAME_TIMED_STEP);
        assert(host->cpu.pc==0xce05 && host->cpu.sp==0xf0);
        assert(theron_v1_native_game_timed_step(&game,THERON_CPU_CLOCK_HIGH,UINT64_MAX,&finish_vector)==
            THERON_NATIVE_GAME_TIMED_STEP);
        assert(host->cpu.pc==0xcfc0 && host->cpu.sp==0xee && game.scene_phase==216u);
        project(&host->bus,t2,n2,false,false,0x69,0xcfc0,55,6);
        project(&host->bus,t2,n2,false,false,0x69,0xcff7,36,6);
        project(&host->bus,t2,n2,false,false,0x69,0xd01d,4,6);
        assert(theron_v1_scene_cold_bus_write(&host->bus,0x279d,0x80));
        assert(theron_v1_scene_cold_bus_write(&host->bus,0x2727,0));
        assert(theron_v1_native_game_timed_step(&game,THERON_CPU_CLOCK_HIGH,UINT64_MAX,&finish_vector)==
            THERON_NATIVE_GAME_TIMED_STEP);
        assert(host->cpu.pc==0xcfc3 && game.scene_phase==216u);
        assert(theron_v1_native_game_timed_step(&game,THERON_CPU_CLOCK_HIGH,UINT64_MAX,&finish_vector)==
            THERON_NATIVE_GAME_TIMED_STEP);
        assert(host->cpu.pc==0xcff7 && game.scene_phase==217u);
        assert(theron_v1_native_game_timed_step(&game,THERON_CPU_CLOCK_HIGH,UINT64_MAX,&finish_vector)==
            THERON_NATIVE_GAME_TIMED_STEP);
        assert(host->cpu.pc==0xcffa && game.scene_phase==217u);
        /* The selected US record is copied into $272C before the
         * $D021 replay and its $5B0F multiplication call. */
        project(&host->bus,t2,n2,false,false,0x69,0xd021,81,6);
        project(&host->bus,t2,n2,false,false,0x69,0xd137,0x71,6);
        project(&host->bus,t2,n2,false,false,0x68,0x5b0f,37,2);
        assert(theron_v1_scene_cold_bus_write(&host->bus,0xd01b,0x37));
        assert(theron_v1_scene_cold_bus_write(&host->bus,0xd01c,0xd1));
        host->cpu.pc=0xd01a; game.scene_phase=218u;
        assert(theron_v1_native_game_timed_step(&game,THERON_CPU_CLOCK_HIGH,UINT64_MAX,&finish_vector)==
            THERON_NATIVE_GAME_TIMED_STEP);
        assert(game.scene_tii.active && game.scene_tii.src==0xd137 && game.scene_tii.len==0x71);
        copy_steps=0;
        while(game.scene_tii.active && copy_steps++<1000)
            assert(theron_v1_native_game_timed_step(&game,THERON_CPU_CLOCK_HIGH,UINT64_MAX,&finish_vector)==
                THERON_NATIVE_GAME_TIMED_STEP);
        assert(copy_steps<1000 && host->cpu.pc==0xd021 && host->cpu.sp==0xee);
        assert(theron_v1_native_game_timed_step(&game,THERON_CPU_CLOCK_HIGH,UINT64_MAX,&finish_vector)==
            THERON_NATIVE_GAME_TIMED_STEP);
        assert(host->cpu.pc==0xd023 && host->cpu.a==0x3c);
        host->cpu.pc=0xd036;
        assert(theron_v1_native_game_timed_step(&game,THERON_CPU_CLOCK_HIGH,UINT64_MAX,&finish_vector)==
            THERON_NATIVE_GAME_TIMED_STEP);
        assert(host->cpu.pc==0x5b0f && host->cpu.sp==0xec && game.scene_phase==219u);
        rejected=host->cpu; rejected_cycles=0;
        assert(theron_v1_scene_cold_bus_write(&host->bus,0x21ed,0x39));
        assert(!ub0_render_replay_multiply_step(&host->bus,&rejected,&rejected_cycles));
        assert(theron_v1_scene_cold_bus_write(&host->bus,0x21ed,0x38));
        assert(theron_v1_native_game_timed_step(&game,THERON_CPU_CLOCK_HIGH,UINT64_MAX,&finish_vector)==
            THERON_NATIVE_GAME_TIMED_STEP);
        assert(host->cpu.pc==0x5b10 && game.scene_phase==219u);
        /* A clipped-out rectangle returns to $CDF9 and takes the
         * $CE0B reset and indirect dispatch with the saved US pointer. */
        project(&host->bus,t2,n2,false,false,0x69,0xce0b,9,6);
        project(&host->bus,t2,n2,false,false,0x68,0x5919,15,2);
        project(&host->bus,t2,n2,false,false,0x68,0x59a5,21,2);
        assert(theron_v1_scene_cold_bus_write(&host->bus,0x272b,7));
        for(unsigned i=0;i<4;i++)
            assert(theron_v1_scene_cold_bus_write(&host->bus,(uint16_t)(0x2001u+i),
                (const uint8_t[]){0x42,0xaf,0xf7,0xcd}[i]));
        for(unsigned i=0;i<5;i++)
            assert(theron_v1_scene_cold_bus_write(&host->bus,(uint16_t)(0x21f0u+i),
                (const uint8_t[]){0xf8,0xcd,0x1c,0xa2,0x07}[i]));
        host->cpu=(TheronV1ColdCpu){.pc=0xcdf9,.sp=0xf1,.p=3};
        game.scene_phase=215u;
        assert(theron_v1_native_game_timed_step(&game,THERON_CPU_CLOCK_HIGH,UINT64_MAX,&finish_vector)==
            THERON_NATIVE_GAME_TIMED_STEP);
        assert(host->cpu.pc==0xce0b && game.scene_phase==220u);
        rejected=host->cpu; rejected_cycles=0;
        assert(theron_v1_scene_cold_bus_write(&host->bus,0x21f2,0x1d));
        assert(!ub0_render_service_step(&host->bus,&rejected,&rejected_cycles));
        assert(theron_v1_scene_cold_bus_write(&host->bus,0x21f2,0x1c));
        unsigned service_steps=0;
        while(game.scene_phase==220u && service_steps++<100)
            assert(theron_v1_native_game_timed_step(&game,THERON_CPU_CLOCK_HIGH,UINT64_MAX,&finish_vector)==
                THERON_NATIVE_GAME_TIMED_STEP);
        assert(service_steps<100 && host->cpu.pc==0xaf49 && host->cpu.sp==0xf3 &&
            game.scene_phase==208u && !game.scene_prelude_call);
        /* $59B8 dispatches the US $AF49 clipped-render return, not
         * the scene prelude. Authenticate the mapper and return frame. */
        host->bus.mpr[3]=0x80;
        host->bus.mpr[4]=0x81;
        host->bus.mpr[5]=0x70;
        host->bus.mpr[6]=0x69;
        project(&host->bus,t2,n2,false,false,0x70,0xaf40,0x5e,5);
        project(&host->bus,t2,n2,false,false,0x68,0x450b,10,2);
        assert(theron_v1_scene_cold_bus_write(&host->bus,0x2000,0x68));
        assert(theron_v1_scene_cold_bus_write(&host->bus,0x21f4,0x07));
        assert(theron_v1_scene_cold_bus_write(&host->bus,0x21f5,0x0d));
        rejected=host->cpu; rejected_cycles=0;
        assert(theron_v1_scene_cold_bus_write(&host->bus,0x21f6,0x4a));
        assert(!ub0_render_resume_step(&host->bus,&rejected,&rejected_cycles));
        assert(theron_v1_scene_cold_bus_write(&host->bus,0x21f6,0x4b));
        unsigned resume_steps=0;
        while(game.scene_phase==208u && resume_steps++<20)
            assert(theron_v1_native_game_timed_step(&game,THERON_CPU_CLOCK_HIGH,UINT64_MAX,&finish_vector)==
                THERON_NATIVE_GAME_TIMED_STEP);
        assert(resume_steps==8 && host->cpu.pc==0xb34c && host->cpu.sp==0xf7 &&
            game.scene_phase==148u && host->bus.mpr[6]==0x69);
        TheronV1NativeSceneSubentrySource subentry={0};
        assert(theron_v1_native_scene_subentry_read(t2,n2,argv[2],&subentry));
        game.scene_subentry=subentry;
        game.scene_subentry_enabled=true;
        project(&host->bus,t2,n2,false,false,0x68,0x59a5,21,2);
        project(&host->bus,t2,n2,false,false,0x70,0xa223,9,5);
        /* The non-$0C return keeps the $80/$81 data banks selected. */
        rejected=host->cpu; rejected_cycles=0;
        assert(theron_v1_scene_cold_bus_write(&host->bus,0x21f8,0xab));
        assert(theron_v1_native_scene_us_b0a8_step(&host->bus,&rejected,&rejected_cycles)==UB0_INVALID);
        assert(theron_v1_scene_cold_bus_write(&host->bus,0x21f8,0xaa));
        assert(theron_v1_native_game_timed_step(&game,THERON_CPU_CLOCK_HIGH,UINT64_MAX,&finish_vector)==
            THERON_NATIVE_GAME_TIMED_STEP);
        assert(host->cpu.pc==0xb354 && host->cpu.sp==0xf7);
        assert(theron_v1_native_game_timed_step(&game,THERON_CPU_CLOCK_HIGH,UINT64_MAX,&finish_vector)==
            THERON_NATIVE_GAME_TIMED_STEP);
        assert(host->cpu.pc==0xb0ab && host->cpu.sp==0xf9);
        assert(theron_v1_native_game_timed_step(&game,THERON_CPU_CLOCK_HIGH,UINT64_MAX,&finish_vector)==
            THERON_NATIVE_GAME_TIMED_STEP);
        assert(theron_v1_native_game_timed_step(&game,THERON_CPU_CLOCK_HIGH,UINT64_MAX,&finish_vector)==
            THERON_NATIVE_GAME_TIMED_STEP);
        assert(host->cpu.pc==0x59a5 && host->cpu.sp==0xf9 && game.scene_phase==148u);
        unsigned dispatch_steps=0;
        while(game.scene_phase==148u && dispatch_steps++<20)
            assert(theron_v1_native_game_timed_step(&game,THERON_CPU_CLOCK_HIGH,UINT64_MAX,&finish_vector)==
                THERON_NATIVE_GAME_TIMED_STEP);
        assert(dispatch_steps<20 && host->cpu.pc==0xa223 && host->cpu.sp==0xfb &&
            game.scene_phase==30u && !game.scene_prelude_call);
        assert(theron_v1_native_game_timed_step(&game,THERON_CPU_CLOCK_HIGH,UINT64_MAX,&finish_vector)==
            THERON_NATIVE_GAME_TIMED_STEP);
        assert(host->cpu.pc==0xb06b && host->cpu.sp==0xf9 && game.scene_phase==30u);
        /* Exercise the inline far descriptor and its real $A073 body. */
        TheronV1NativeSceneFarCallSource far={0};
        TheronV1NativeSceneSubbodySource body={0};
        TheronV1NativeSceneSubwrapSource wrap={0};
        assert(theron_v1_native_scene_far_call_read(t2,n2,argv[2],&far));
        assert(theron_v1_native_scene_subbody_read(t2,n2,argv[2],&body));
        assert(theron_v1_native_scene_subwrap_read(t2,n2,argv[2],&wrap));
        game.scene_far=far; game.scene_subbody=body; game.scene_subwrap=wrap;
        game.scene_subwrap_enabled=true;
        project(&host->bus,t2,n2,false,false,0x68,0x5983,0x33,2);
        project(&host->bus,t2,n2,false,false,0x69,0xc1df,0x21,6);
        project(&host->bus,t2,n2,false,false,0x70,0xb06b,0x48,5);
        project(&host->bus,t2,n2,false,false,0x70,0xa073,0x20,5);
        unsigned substeps=0;
        while(game.scene_phase==30u && substeps++<100)
            assert(theron_v1_native_game_timed_step(&game,THERON_CPU_CLOCK_HIGH,UINT64_MAX,&finish_vector)==
                THERON_NATIVE_GAME_TIMED_STEP);
        assert(substeps<100 && game.scene_phase==31u && host->cpu.pc==0xa073);
        while(game.scene_phase==31u && substeps++<150)
            assert(theron_v1_native_game_timed_step(&game,THERON_CPU_CLOCK_HIGH,UINT64_MAX,&finish_vector)==
                THERON_NATIVE_GAME_TIMED_STEP);
        assert(substeps<150 && game.scene_phase==32u && host->cpu.pc==0xb077 && host->cpu.sp==0xf9);

        /* Restore the self-patched descriptor call overwritten by the
         * projected wrapper's source range. */
        for(unsigned i=0;i<3;i++)
            assert(theron_v1_scene_cold_bus_write(&host->bus,(uint16_t)(0xb0a8u+i),
                (const uint8_t[]){0x20,0x22,0xb3}[i]));
        assert(theron_v1_scene_cold_bus_write(&host->bus,0x21fa,0));
        assert(theron_v1_scene_cold_bus_write(&host->bus,0x21fb,0));
        host->bus.mpr[3]=0x74; host->bus.mpr[4]=0x78;
        /* The observed tile kernel returns to $B0A8 with phase 48 still
         * selected and no pending external call. */
        host->cpu=(TheronV1ColdCpu){.pc=0xb0a8,.sp=0xf9,.p=3,.a=0,.x=3,.y=1};
        assert(theron_v1_native_game_timed_bind(&game,timed,count_irq,&samples,host->cpu.p));
        game.scene_chain_enabled=true; game.scene_phase=48u;
        assert(theron_v1_native_game_timed_step(&game,THERON_CPU_CLOCK_HIGH,10000,&vector)==
            THERON_NATIVE_GAME_TIMED_STEP);
        assert(host->cpu.pc==0xb322 && host->cpu.sp==0xf7 &&
            game.scene_phase==148 && !game.scene_prelude_call);
        /* The next descriptor patches the same JSR to $B3EB. */
        project(&host->bus,t2,n2,false,false,0x70,0xb3eb,0x4b,5);
        assert(theron_v1_scene_cold_bus_write(&host->bus,0xb0a9,0xeb));
        assert(theron_v1_scene_cold_bus_write(&host->bus,0xb0aa,0xb3));
        assert(theron_v1_scene_cold_bus_write(&host->bus,0x2047,1));
        assert(theron_v1_scene_cold_bus_write(&host->bus,0x2713,0x56));
        assert(theron_v1_scene_cold_bus_write(&host->bus,0x2719,0x78));
        assert(theron_v1_scene_cold_bus_write(&host->bus,0x21f8,0xaa));
        assert(theron_v1_scene_cold_bus_write(&host->bus,0x21f9,0xb0));
        host->cpu=(TheronV1ColdCpu){.pc=0xb0a8,.sp=0xf9,.p=3};
        unsigned second_steps=0;
        while(host->cpu.pc!=0xb41eu && second_steps++<20)
            assert(theron_v1_native_game_timed_step(&game,THERON_CPU_CLOCK_HIGH,UINT64_MAX,&vector)==
                THERON_NATIVE_GAME_TIMED_STEP);
        assert(second_steps<20 && host->cpu.sp==0xf7 && host->cpu.a==1);
        uint8_t second_value;
        assert(theron_v1_scene_cold_bus_read(&host->bus,0x271d,&second_value) && second_value==0x56);
        assert(theron_v1_scene_cold_bus_read(&host->bus,0x271e,&second_value) && second_value==0x78);
        /* Zero selects the inline clipping call and its adjusted return. */
        assert(theron_v1_scene_cold_bus_write(&host->bus,0x2047,0));
        assert(theron_v1_scene_cold_bus_write(&host->bus,0x21fa,0));
        assert(theron_v1_scene_cold_bus_write(&host->bus,0x21fb,0));
        host->cpu=(TheronV1ColdCpu){.pc=0xb0a8,.sp=0xf9,.p=3};
        game.scene_phase=148u;
        second_steps=0;
        while(host->cpu.pc!=0xc1dfu && second_steps++<20)
            assert(theron_v1_native_game_timed_step(&game,THERON_CPU_CLOCK_HIGH,UINT64_MAX,&vector)==
                THERON_NATIVE_GAME_TIMED_STEP);
        assert(second_steps<20 && host->cpu.sp==0xf5 && game.scene_phase==11u);
        assert(theron_v1_scene_cold_bus_read(&host->bus,0x21f6,&second_value) && second_value==0xff);
        assert(theron_v1_scene_cold_bus_read(&host->bus,0x21f7,&second_value) && second_value==0xb3);
        /* Both $ADBF calls use the second descriptor's return addresses. */
        project(&host->bus,t2,n2,false,false,0x70,0xadbf,15,5);
        project(&host->bus,t2,n2,false,false,0x70,0xaf9e,2,5);
        assert(theron_v1_scene_cold_bus_write(&host->bus,0x2050,0));
        assert(theron_v1_scene_cold_bus_write(&host->bus,0x204f,0));
        host->cpu=(TheronV1ColdCpu){.pc=0xb407,.sp=0xf7,.p=3};
        game.scene_phase=148u;
        second_steps=0;
        while(host->cpu.pc!=0xb415u && second_steps++<30)
            assert(theron_v1_native_game_timed_step(&game,THERON_CPU_CLOCK_HIGH,UINT64_MAX,&vector)==
                THERON_NATIVE_GAME_TIMED_STEP);
        assert(second_steps<30 && host->cpu.sp==0xf7 && game.scene_phase==148u);
        assert(theron_v1_scene_cold_bus_write(&host->bus,0xb40b,0xea));
        TheronV1ColdCpu bad_draw={.pc=0xadef,.sp=0xf5,.p=3}; unsigned bad_cycles=0;
        assert(theron_v1_native_scene_us_b0_draw_step(&host->bus,&bad_draw,&bad_cycles)==UB0_INVALID);
        assert(theron_v1_scene_cold_bus_write(&host->bus,0xb40b,0x20));
        /* The second descriptor also enters the nested renderer with
         * its own saved X and return address. */
        project(&host->bus,t2,n2,false,false,0x70,0xaebb,136,5);
        project(&host->bus,t2,n2,false,false,0x70,0xaf40,0x5e,5);
        project(&host->bus,t2,n2,false,false,0x69,0xcdf4,23,6);
        project(&host->bus,t2,n2,false,false,0x68,0x450b,10,2);
        for(unsigned i=0;i<8;i++)
            assert(theron_v1_scene_cold_bus_write(&host->bus,(uint16_t)(0x21f8u+i),
                (const uint8_t[]){0xaa,0xb0,0,0,0x2c,0x42,0x76,0x40}[i]));
        assert(theron_v1_scene_cold_bus_write(&host->bus,0x21f4,6));
        assert(theron_v1_scene_cold_bus_write(&host->bus,0x21f5,0x0d));
        assert(theron_v1_scene_cold_bus_write(&host->bus,0x21f6,0x0d));
        assert(theron_v1_scene_cold_bus_write(&host->bus,0x21f7,0xb4));
        assert(theron_v1_scene_cold_bus_write(&host->bus,0x2000,0x68));
        assert(ub0_render_clip_frame(&host->bus));
        assert(theron_v1_scene_cold_bus_write(&host->bus,0x21f4,9));
        assert(!ub0_render_clip_frame(&host->bus));
        assert(theron_v1_scene_cold_bus_write(&host->bus,0x21f4,6));
        host->cpu=(TheronV1ColdCpu){.pc=0xaebb,.sp=0xf4,.p=3};
        game.scene_phase=202u;
        assert(theron_v1_native_game_timed_step(&game,THERON_CPU_CLOCK_HIGH,UINT64_MAX,&vector)==
            THERON_NATIVE_GAME_TIMED_STEP);
        assert(host->cpu.pc==0xaebc && game.scene_phase==202u);
        host->cpu=(TheronV1ColdCpu){.pc=0xaf49,.sp=0xf3,.p=3};
        game.scene_phase=208u;
        second_steps=0;
        while(game.scene_phase==208u && second_steps++<20)
            assert(theron_v1_native_game_timed_step(&game,THERON_CPU_CLOCK_HIGH,UINT64_MAX,&vector)==
                THERON_NATIVE_GAME_TIMED_STEP);
        assert(second_steps<20 && host->cpu.pc==0xb40e && host->cpu.sp==0xf7 &&
            game.scene_phase==148u);
        /* The second descriptor preserves the $A225 inline pointer
         * across the nested $CDF4 far call. */
        project(&host->bus,t2,n2,false,false,0x70,0xa223,9,5);
        assert(theron_v1_scene_cold_bus_write(&host->bus,0x21f4,9));
        assert(theron_v1_scene_cold_bus_write(&host->bus,0x21f5,0x14));
        assert(theron_v1_scene_cold_bus_write(&host->bus,0x21f6,0x14));
        assert(theron_v1_scene_cold_bus_write(&host->bus,0x21f7,0xb4));
        assert(theron_v1_scene_cold_bus_write(&host->bus,0x21f2,0x42));
        assert(theron_v1_scene_cold_bus_write(&host->bus,0x21f3,0xaf));
        assert(theron_v1_scene_cold_bus_write(&host->bus,0x2001,0x25));
        assert(theron_v1_scene_cold_bus_write(&host->bus,0x2002,0xa2));
        assert(theron_v1_native_scene_far_call_read(t2,n2,argv[2],&game.scene_far));
        project(&host->bus,t2,n2,false,false,0x68,0x5983,0x33,2);
        host->cpu=(TheronV1ColdCpu){.pc=0xcdf4,.sp=0xf1,.p=3};
        game.scene_phase=203u;
        assert(theron_v1_native_game_timed_step(&game,THERON_CPU_CLOCK_HIGH,UINT64_MAX,&vector)==
            THERON_NATIVE_GAME_TIMED_STEP);
        second_steps=0;
        while(game.scene_phase==204u && second_steps++<40)
            assert(theron_v1_native_game_timed_step(&game,THERON_CPU_CLOCK_HIGH,UINT64_MAX,&vector)==
                THERON_NATIVE_GAME_TIMED_STEP);
        assert(second_steps<40 && host->cpu.pc==0xcdf7 && game.scene_phase==205u);
        assert(ub0_render_second_pointer(&host->bus));
        assert(theron_v1_scene_cold_bus_write(&host->bus,0xa226,0x74));
        assert(!ub0_render_second_pointer(&host->bus));
        assert(theron_v1_scene_cold_bus_write(&host->bus,0xa226,0x73));
        assert(theron_v1_native_game_timed_step(&game,THERON_CPU_CLOCK_HIGH,UINT64_MAX,&vector)==
            THERON_NATIVE_GAME_TIMED_STEP);
        assert(host->cpu.pc==0xce14 && game.scene_phase==205u);
        /* The second descriptor retains $A225 beneath the $CDF4 and
         * $CE14 return frames. Authenticate the live $C200 entry. */
        project(&host->bus,t2,n2,false,false,0x69,0xc200,0x47,6);
        project(&host->bus,t2,n2,false,false,0x68,0x44ed,20,2);
        for(unsigned i=0;i<18;i++)
            assert(theron_v1_scene_cold_bus_write(&host->bus,(uint16_t)(0x21eeu+i),
              (const uint8_t[]){0x16,0xce,0xf8,0xcd,0x25,0xa2,0x09,0x0d,0x14,0xb4,
                                0xaa,0xb0,0,0,0x2c,0x42,0x76,0x40}[i]));
        assert(theron_v1_scene_cold_bus_write(&host->bus,0x2001,0x42));
        assert(theron_v1_scene_cold_bus_write(&host->bus,0x2002,0xaf));
        assert(theron_v1_scene_cold_bus_write(&host->bus,0x2003,0xf7));
        assert(theron_v1_scene_cold_bus_write(&host->bus,0x2004,0xcd));
        assert(theron_v1_native_game_timed_step(&game,THERON_CPU_CLOCK_HIGH,UINT64_MAX,&vector)==
            THERON_NATIVE_GAME_TIMED_STEP);
        assert(host->cpu.pc==0xc200 && host->cpu.sp==0xed && game.scene_phase==206u);
        TheronV1ColdCpu corrupt=host->cpu; unsigned sprite_cycles=0;
        assert(theron_v1_scene_cold_bus_write(&host->bus,0x21f2,0x26));
        assert(!theron_v1_startup_sprite_target_step(&host->bus,&corrupt,&sprite_cycles,false));
        assert(theron_v1_scene_cold_bus_write(&host->bus,0x21f2,0x25));
        assert(theron_v1_native_game_timed_step(&game,THERON_CPU_CLOCK_HIGH,UINT64_MAX,&vector)==
            THERON_NATIVE_GAME_TIMED_STEP);
        assert(host->cpu.pc==0xc202 && game.scene_phase==206u);
        host->cpu.a=0x61; host->cpu.x=0xb2; host->cpu.y=0x61;
        project(&host->bus,t2,n2,false,false,0x68,0x42af,128,2);
        project(&host->bus,t2,n2,false,false,0x69,0xc247,120,6);
        second_steps=0;
        while(game.scene_phase>=206u && game.scene_phase<=213u && second_steps++<10000)
            assert(theron_v1_native_game_timed_step(&game,THERON_CPU_CLOCK_HIGH,UINT64_MAX,&vector)==
                THERON_NATIVE_GAME_TIMED_STEP);
        assert(second_steps<10000 && host->cpu.pc==0xcece && game.scene_phase==214u);
        host->cpu.a=0x61; host->cpu.x=0xb2; host->cpu.y=0x61;
        project(&host->bus,t2,n2,false,false,0x68,0x42af,128,2);
        project(&host->bus,t2,n2,false,false,0x69,0xc247,120,6);
        second_steps=0;
        while(game.scene_phase>=206u && game.scene_phase<=213u && second_steps++<10000)
            assert(theron_v1_native_game_timed_step(&game,THERON_CPU_CLOCK_HIGH,UINT64_MAX,&vector)==
                THERON_NATIVE_GAME_TIMED_STEP);
        assert(second_steps<10000 && host->cpu.pc==0xcece && game.scene_phase==214u);
        /* The third $A22C descriptor uses $B4B4 and its sole $ADBF call. */
        project(&host->bus,t2,n2,false,false,0x70,0xa22c,9,5);
        project(&host->bus,t2,n2,false,false,0x70,0xb4b4,0x38,5);
        assert(theron_v1_scene_cold_bus_write(&host->bus,0xb0a9,0xb4));
        assert(theron_v1_scene_cold_bus_write(&host->bus,0xb0aa,0xb4));
        assert(theron_v1_scene_cold_bus_write(&host->bus,0x21f2,0x2e));
        assert(theron_v1_scene_cold_bus_write(&host->bus,0x21f3,0xa2));
        for(unsigned i=0;i<8;i++)
            assert(theron_v1_scene_cold_bus_write(&host->bus,(uint16_t)(0x21f8u+i),
                (const uint8_t[]){0xaa,0xb0,0,0,0x2c,0x42,0x76,0x40}[i]));
        assert(ub0_render_third_pointer(&host->bus));
        assert(theron_v1_scene_cold_bus_write(&host->bus,0xa234,0));
        assert(!ub0_render_third_pointer(&host->bus));
        project(&host->bus,t2,n2,false,false,0x70,0xa22c,9,5);
        assert(theron_v1_scene_cold_bus_write(&host->bus,0x2047,0));
        host->cpu=(TheronV1ColdCpu){.pc=0xb0a8,.sp=0xf9,.p=3};
        game.scene_phase=148u;
        second_steps=0;
        while(host->cpu.pc!=0xc1dfu && second_steps++<20)
            assert(theron_v1_native_game_timed_step(&game,THERON_CPU_CLOCK_HIGH,UINT64_MAX,&vector)==
                THERON_NATIVE_GAME_TIMED_STEP);
        assert(second_steps<20 && host->cpu.sp==0xf5 && game.scene_phase==11u);
        assert(theron_v1_scene_cold_bus_read(&host->bus,0x21f6,&second_value) && second_value==0xbc);
        assert(theron_v1_scene_cold_bus_read(&host->bus,0x21f7,&second_value) && second_value==0xb4);
        assert(theron_v1_scene_cold_bus_write(&host->bus,0x21f8,0xaa));
        assert(theron_v1_scene_cold_bus_write(&host->bus,0x21f7,0xb0));
        assert(theron_v1_scene_cold_bus_write(&host->bus,0x21f6,0xc7));
        assert(theron_v1_scene_cold_bus_write(&host->bus,0x21f5,0xb4));
        assert(theron_v1_scene_cold_bus_write(&host->bus,0x21f4,8));
        project(&host->bus,t2,n2,false,false,0x70,0xadbf,15,5);
        project(&host->bus,t2,n2,false,false,0x70,0xaf9e,2,5);
        host->cpu=(TheronV1ColdCpu){.pc=0xb4c1,.sp=0xf7,.p=3};
        game.scene_phase=222u;
        second_steps=0;
        while(host->cpu.pc!=0xb4c8u && second_steps++<30)
            assert(theron_v1_native_game_timed_step(&game,THERON_CPU_CLOCK_HIGH,UINT64_MAX,&vector)==
                THERON_NATIVE_GAME_TIMED_STEP);
        assert(second_steps<30 && game.scene_phase==222u && host->cpu.sp==0xf7);
        /* $B4C5's nonempty draw shares $CDF4/$CE14 with $A22E saved. */
        for(unsigned i=0;i<18;i++)
            assert(theron_v1_scene_cold_bus_write(&host->bus,(uint16_t)(0x21eeu+i),
              (const uint8_t[]){0x16,0xce,0xf8,0xcd,0x2e,0xa2,0x08,0x00,0xc7,0xb4,
                                0xaa,0xb0,0,0,0x2c,0x42,0x76,0x40}[i]));
        assert(theron_v1_scene_cold_bus_write(&host->bus,0x2001,0x42));
        assert(theron_v1_scene_cold_bus_write(&host->bus,0x2002,0xaf));
        assert(theron_v1_scene_cold_bus_write(&host->bus,0x2003,0xf7));
        assert(theron_v1_scene_cold_bus_write(&host->bus,0x2004,0xcd));
        TheronV1ColdCpu third_cpu={.pc=0xc200,.sp=0xed,.p=1}; unsigned third_cycles=0;
        assert(theron_v1_startup_sprite_target_step(&host->bus,&third_cpu,&third_cycles,false));
        assert(third_cpu.pc==0xc202 && third_cycles==4);
        third_cpu.pc=0xc200;
        assert(theron_v1_scene_cold_bus_write(&host->bus,0x21f2,0x2f));
        assert(!theron_v1_startup_sprite_target_step(&host->bus,&third_cpu,&third_cycles,false));





        /* The fourth inline scene record selects $B584. */
        project(&host->bus,t2,n2,false,false,0x70,0xa235,9,5);
        project(&host->bus,t2,n2,false,false,0x70,0xb584,0x38,5);
        assert(theron_v1_scene_cold_bus_write(&host->bus,0xb0a9,0x84));
        assert(theron_v1_scene_cold_bus_write(&host->bus,0xb0aa,0xb5));
        for(unsigned i=0;i<6;i++)
            assert(theron_v1_scene_cold_bus_write(&host->bus,(uint16_t)(0x21fau+i),
              (const uint8_t[]){0,0,0x2c,0x42,0x76,0x40}[i]));
        assert(theron_v1_scene_cold_bus_write(&host->bus,0x2047,0));
        host->cpu=(TheronV1ColdCpu){.pc=0xb0a8,.sp=0xf9,.p=0x81};
        game.scene_chain_enabled=true; game.scene_phase=48u;
        assert(ub584_owns(&host->bus,&host->cpu));
        assert(theron_v1_scene_cold_bus_write(&host->bus,0xa23c,0));
        assert(!ub584_owns(&host->bus,&host->cpu));
        assert(theron_v1_scene_cold_bus_write(&host->bus,0xa23c,0x84));
        second_steps=0;
        while(host->cpu.pc!=0xc1dfu && second_steps++<20)
            assert(theron_v1_native_game_timed_step(&game,THERON_CPU_CLOCK_HIGH,UINT64_MAX,&vector)==
                THERON_NATIVE_GAME_TIMED_STEP);
        assert(second_steps<20 && host->cpu.sp==0xf5 && game.scene_phase==11u);
        assert(theron_v1_scene_cold_bus_read(&host->bus,0x21f6,&second_value) && second_value==0x98);
        assert(theron_v1_scene_cold_bus_read(&host->bus,0x21f7,&second_value) && second_value==0xb5);
        assert(theron_v1_scene_cold_bus_write(&host->bus,0x21f8,0xaa));
        assert(theron_v1_scene_cold_bus_write(&host->bus,0x21f9,0xb0));
        project(&host->bus,t2,n2,false,false,0x70,0xadbf,15,5);
        project(&host->bus,t2,n2,false,false,0x70,0xaf9e,2,5);
        host->cpu=(TheronV1ColdCpu){.pc=0xb5a0,.sp=0xf7,.p=3};
        game.scene_phase=224u; second_steps=0;
        while(host->cpu.pc!=0xb0abu && second_steps++<30)
            assert(theron_v1_native_game_timed_step(&game,THERON_CPU_CLOCK_HIGH,UINT64_MAX,&vector)==
                THERON_NATIVE_GAME_TIMED_STEP);
        assert(second_steps<30 && host->cpu.sp==0xf9 && game.scene_phase==224u);
        /* The nonempty fourth descriptor calls the $AC32 lookup. */
        for(unsigned i=0;i<4;i++)
            assert(theron_v1_scene_cold_bus_write(&host->bus,(uint16_t)(0x21f6u+i),
              (const uint8_t[]){0xac,0xb5,0xaa,0xb0}[i]));
        project(&host->bus,t2,n2,false,false,0x70,0xac32,0x59,5);
        project(&host->bus,t2,n2,false,false,0x68,0x44ed,10,2);
        project(&host->bus,t2,n2,false,false,0x68,0x450b,10,2);
        assert(theron_v1_scene_cold_bus_write(&host->bus,0x204d,0x20));
        assert(theron_v1_scene_cold_bus_write(&host->bus,0x2029,0));
        assert(theron_v1_scene_cold_bus_write(&host->bus,0x2000,0x68));
        host->cpu=(TheronV1ColdCpu){.pc=0xac32,.sp=0xf5,.p=1,.x=6,.y=1};
        game.scene_phase=225u; second_steps=0;
        while(host->cpu.pc!=0xac3du && second_steps++<20)
            assert(theron_v1_native_game_timed_step(&game,THERON_CPU_CLOCK_HIGH,UINT64_MAX,&vector)==
                THERON_NATIVE_GAME_TIMED_STEP);
        assert(second_steps<20 && host->cpu.sp==0xf4 && host->cpu.y==0x20);
        /* Execute the nonempty lookup against the authentic bank table,
         * including the four self-modified inline clip bytes. */
        project(&host->bus,t2,n2,false,false,0x74,0x6000,8192,3);
        assert(theron_v1_scene_cold_bus_write(&host->bus,0x2029,0));
        second_steps=0;
        while(host->cpu.pc!=0xc1dfu && second_steps++<100)
            assert(theron_v1_native_game_timed_step(&game,THERON_CPU_CLOCK_HIGH,UINT64_MAX,&vector)==
                THERON_NATIVE_GAME_TIMED_STEP);
        assert(second_steps<100 && host->cpu.sp==0xf3 && game.scene_phase==11u);
        assert(theron_v1_scene_cold_bus_read(&host->bus,0x21f4,&second_value) && second_value==0x85);
        assert(theron_v1_scene_cold_bus_read(&host->bus,0x21f5,&second_value) && second_value==0xac);

        assert(theron_v1_scene_cold_bus_write(&host->bus,0x204d,0));
        host->cpu=(TheronV1ColdCpu){.pc=0xac32,.sp=0xf5,.p=1};
        game.scene_phase=225u; second_steps=0;
        while(game.scene_phase==225u && second_steps++<10)
            assert(theron_v1_native_game_timed_step(&game,THERON_CPU_CLOCK_HIGH,UINT64_MAX,&vector)==
                THERON_NATIVE_GAME_TIMED_STEP);
        assert(second_steps<10 && host->cpu.pc==0xb5ad && host->cpu.sp==0xf7 &&
            game.scene_phase==224u);

        /* $B5AD's live bitfield call uses the $FB42 far descriptor.
         * Project both code banks and table data from the authenticated US track. */
        memcpy(host->bus.mpr,(const uint8_t[]){0xff,0xf8,0x68,0x74,0x7b,0x70,0x69,0},8);
        project(&host->bus,t2,n2,false,false,0x70,0xb00b,0x60,5);
        project(&host->bus,t2,n2,false,false,0x70,0xb5ad,3,5);
        project(&host->bus,t2,n2,false,false,0x68,0x45e3,0x4d,2);
        project(&host->bus,t2,n2,false,false,0x68,0x44ed,10,2);
        project(&host->bus,t2,n2,false,false,0x6f,0xdb42,0x5e,6);
        project(&host->bus,t2,n2,false,false,0x74,0x6000,8192,3);
        for(unsigned i=0;i<10;i++)
            assert(theron_v1_scene_cold_bus_write(&host->bus,(uint16_t)(0x21f6u+i),
              (const uint8_t[]){0xaf,0xb5,0xaa,0xb0,0,0,0x2c,0x42,0x76,0x40}[i]));
        assert(theron_v1_scene_cold_bus_write(&host->bus,0x2029,0));
        assert(theron_v1_scene_cold_bus_write(&host->bus,0x2042,3));
        assert(theron_v1_scene_cold_bus_write(&host->bus,0x2043,2));
        host->cpu=(TheronV1ColdCpu){.pc=0xb00b,.sp=0xf5,.p=3,.x=6,.y=1};
        bool finished=false; unsigned cost=0,steps=0;
        assert(theron_v1_scene_cold_bus_write(&host->bus,0x21f6,0));
        assert(!ub00_step(&host->bus,&host->cpu,&cost,&finished));
        assert(theron_v1_scene_cold_bus_write(&host->bus,0x21f6,0xaf));
        game.scene_phase=226u;
        assert(theron_v1_native_game_timed_step(&game,THERON_CPU_CLOCK_HIGH,UINT64_MAX,&vector)==
            THERON_NATIVE_GAME_TIMED_STEP);
        assert(host->cpu.pc==0xb012 && game.scene_phase==226u);
        while(!finished && steps++<2000) {
            uint16_t at=host->cpu.pc;
            if(!ub00_step(&host->bus,&host->cpu,&cost,&finished)) {
                fprintf(stderr,"B00B failed pc=%04x sp=%02x p=%02x mpr6=%02x step=%u\n",
                  at,host->cpu.sp,host->cpu.p,host->bus.mpr[6],steps);
                assert(false);
            }
            assert(cost>0);
        }
        assert(finished && host->cpu.pc==0xb5b0 && host->cpu.sp==0xf7 && host->bus.mpr[6]==0x69);
        uint8_t copied=0;
        assert(theron_v1_scene_cold_bus_read(&host->bus,0x2032,&copied) && copied==3);
        assert(theron_v1_scene_cold_bus_read(&host->bus,0x2033,&copied) && copied==2);

        /* The sixth descriptor reaches $DB42 with the $B67A bitfield
         * caller. This is the exact nested frame captured by strict replay. */
        project(&host->bus,t2,n2,false,false,0x70,0xb67a,3,5);
        uint8_t saved_target_lo,saved_target_hi;
        assert(theron_v1_scene_cold_bus_read(&host->bus,0xb0a9,&saved_target_lo));
        assert(theron_v1_scene_cold_bus_read(&host->bus,0xb0aa,&saved_target_hi));
        assert(theron_v1_scene_cold_bus_write(&host->bus,0xb0a9,0x51));
        assert(theron_v1_scene_cold_bus_write(&host->bus,0xb0aa,0xb6));
        const uint8_t sixth_db_frame[]={0x27,0x46,0x69,0x1a,0xb0,0x7c,0xb6,
          0xaa,0xb0,0,0,0x2c,0x42,0x76,0x40};
        for(unsigned i=0;i<sizeof sixth_db_frame;i++)
          assert(theron_v1_scene_cold_bus_write(&host->bus,(uint16_t)(0x21f1u+i),sixth_db_frame[i]));
        host->bus.mpr[6]=0x6f;
        assert(ubdb_frame(&host->bus));
        host->cpu=(TheronV1ColdCpu){.pc=0xdb42,.sp=0xf0,.p=2,.a=0,.x=8,.y=0xff};
        unsigned db_cost=0;
        assert(ubdb_step(&host->bus,&host->cpu,&db_cost) &&
          host->cpu.pc==0xdb43 && host->cpu.x==0 && db_cost==2);
        assert(theron_v1_scene_cold_bus_write(&host->bus,0x21f6,0));
        assert(!ubdb_frame(&host->bus));
        assert(theron_v1_scene_cold_bus_write(&host->bus,0x21f6,0x7c));
        host->bus.mpr[6]=0x69;
        assert(theron_v1_scene_cold_bus_write(&host->bus,0xb0a9,saved_target_lo));
        assert(theron_v1_scene_cold_bus_write(&host->bus,0xb0aa,saved_target_hi));

        /* The fifth descriptor uses the $B0B0 command parser. */
        memcpy(host->bus.mpr,(const uint8_t[]){0xff,0xf8,0x68,0x74,0x7b,0x70,0x69,0},8);
        project(&host->bus,t2,n2,false,false,0x70,0xb0b0,0x48,5);
        project(&host->bus,t2,n2,false,false,0x70,0xb5b9,0x2e,5);
        project(&host->bus,t2,n2,false,false,0x68,0x5983,0x3b,2);
        for(unsigned pass=0;pass<2;pass++) {
          for(unsigned i=0;i<10;i++)
            assert(theron_v1_scene_cold_bus_write(&host->bus,(uint16_t)(0x21f6u+i),
              (const uint8_t[]){0xbb,0xb5,0xaa,0xb0,0,0,0x2c,0x42,0x76,0x40}[i]));
          assert(theron_v1_scene_cold_bus_write(&host->bus,0x2001,0x37));
          assert(theron_v1_scene_cold_bus_write(&host->bus,0x2002,0xa2));
          assert(theron_v1_scene_cold_bus_write(&host->bus,0x2047,pass?0xf1:0));
          host->cpu=(TheronV1ColdCpu){.pc=0xb0b0,.sp=0xf5,.p=3,.x=4,.y=0xff};
          unsigned n=0,steps=0; Ub0ParserResult r=UB0P_STEP;
          while(r==UB0P_STEP && steps++<300) {
            uint16_t at=host->cpu.pc;
            r=ub0p_step(&host->bus,&host->cpu,&n);
            if(r==UB0P_INVALID) fprintf(stderr,"B0B0 failed %04x sp=%02x step=%u\n",at,host->cpu.sp,steps);
          }
          assert(steps<300 && n>0);
          if(pass) assert(r==UB0P_CALL && host->cpu.pc==0xb5e7 && host->cpu.sp==0xf2);
          else {
            assert(r==UB0P_DONE && host->cpu.pc==0xb5cf && host->cpu.sp==0xf7);
            uint8_t v;
            assert(theron_v1_scene_cold_bus_read(&host->bus,0x2001,&v) && v==0x37);
            assert(theron_v1_scene_cold_bus_read(&host->bus,0x2002,&v) && v==0xa2);
          }
        }

        /* Post-parser $B5CF: inline $A62B argument and $B0F8 predicate. */
        project(&host->bus,t2,n2,false,false,0x70,0xb5cf,0x18,5);
        project(&host->bus,t2,n2,false,false,0x70,0xa62b,0x20,5);
        project(&host->bus,t2,n2,false,false,0x70,0xa6ea,5,5);
        project(&host->bus,t2,n2,false,false,0x70,0xb0f8,0x0d,5);
        for(unsigned pass=0;pass<3;pass++) {
          const uint8_t frame[]={0xaa,0xb0,0,0,0x2c,0x42,0x76,0x40};
          for(unsigned i=0;i<sizeof frame;i++)
            assert(theron_v1_scene_cold_bus_write(&host->bus,(uint16_t)(0x21f8u+i),frame[i]));
          assert(theron_v1_scene_cold_bus_write(&host->bus,0x2001,0x37));
          assert(theron_v1_scene_cold_bus_write(&host->bus,0x2002,0xa2));
          assert(theron_v1_scene_cold_bus_write(&host->bus,0x204b,0xfe));
          assert(theron_v1_scene_cold_bus_write(&host->bus,0x204c,0xff));
          assert(theron_v1_scene_cold_bus_write(&host->bus,0x271c,pass==2?1:0));
          assert(theron_v1_scene_cold_bus_write(&host->bus,0x2047,pass==1?0xa0:0));
          assert(theron_v1_scene_cold_bus_write(&host->bus,0x2048,0x0c));
          host->cpu=(TheronV1ColdCpu){.pc=0xb5cf,.sp=0xf7,.p=0x80};
          unsigned n=0,steps=0; UbPostResult r=UBPOST_STEP;
          while(r==UBPOST_STEP && steps++<200) {
            uint16_t at=host->cpu.pc;
            r=ubpost_step(&host->bus,&host->cpu,&n);
            if(r==UBPOST_INVALID) fprintf(stderr,"B5CF failed %04x sp=%02x step=%u\n",at,host->cpu.sp,steps);
          }
          assert(steps<200 && n>0);
          if(pass==1) assert(r==UBPOST_CALL && host->cpu.pc==0xc188 && host->cpu.sp==0xf5);
          else {
            assert(r==UBPOST_DONE && host->cpu.pc==0xb0ab && host->cpu.sp==0xf9);
            uint8_t v;
            assert(theron_v1_scene_cold_bus_read(&host->bus,0x2001,&v) && v==0x37);
            assert(theron_v1_scene_cold_bus_read(&host->bus,0x2002,&v) && v==0xa2);
          }
        }
        assert(theron_v1_scene_cold_bus_write(&host->bus,0x21f8,0xab));
        host->cpu=(TheronV1ColdCpu){.pc=0xb5cf,.sp=0xf7};
        unsigned bad_post_cycles=0;
        assert(ubpost_step(&host->bus,&host->cpu,&bad_post_cycles)==UBPOST_INVALID);

        /* Sixth descriptor: $B651, selected by the $A23E inline record. */
        project(&host->bus,t2,n2,false,false,0x70,0xb651,0x63,5);
        project(&host->bus,t2,n2,false,false,0x70,0xa23e,9,5);
        project(&host->bus,t2,n2,false,false,0x70,0xb0a8,8,5);
        assert(theron_v1_scene_cold_bus_write(&host->bus,0xb0a9,0x51));
        assert(theron_v1_scene_cold_bus_write(&host->bus,0xb0aa,0xb6));
        for(unsigned i=0;i<6;i++)
          assert(theron_v1_scene_cold_bus_write(&host->bus,(uint16_t)(0x21fau+i),
            (const uint8_t[]){0,0,0x2c,0x42,0x76,0x40}[i]));
        host->cpu=(TheronV1ColdCpu){.pc=0xb0a8,.sp=0xf9,.p=0x81};
        assert(ub651_owns(&host->bus,&host->cpu));
        unsigned sixth_cycles=0;
        assert(ub651_step(&host->bus,&host->cpu,&sixth_cycles)==UB0_STEP &&
          host->cpu.pc==0xb651 && host->cpu.sp==0xf7 && sixth_cycles==7);
        assert(theron_v1_scene_cold_bus_write(&host->bus,0x2047,0));
        TheronUsB0Result sixth=UB0_STEP;
        for(unsigned k=0;k<7;k++) {
          sixth=ub651_step(&host->bus,&host->cpu,&sixth_cycles);
          assert(sixth==UB0_STEP);
        }
        assert(host->cpu.pc==0xb663);
        assert(ub651_step(&host->bus,&host->cpu,&sixth_cycles)==UB0_CLIP &&
          host->cpu.pc==0xc1df && host->cpu.sp==0xf5);
        assert(theron_v1_scene_cold_bus_write(&host->bus,0x2050,0));
        host->cpu.pc=0xb66d; host->cpu.sp=0xf7;
        for(unsigned k=0;k<2;k++) {
          uint16_t at=host->cpu.pc;
          TheronUsB0Result v=ub651_step(&host->bus,&host->cpu,&sixth_cycles);
          if(v!=UB0_STEP) fprintf(stderr,"sixth failed %04x sp=%02x frame=%d k=%u\n",
             at,host->cpu.sp,ub651_frame(&host->bus,true),k);
          assert(v==UB0_STEP);
        }
        assert(host->cpu.pc==0xb671);
        assert(ub651_step(&host->bus,&host->cpu,&sixth_cycles)==UB0_DRAW &&
          host->cpu.pc==0xadbf && host->cpu.sp==0xf5);
        host->cpu.pc=0xb674; host->cpu.sp=0xf7;
        assert(ub651_step(&host->bus,&host->cpu,&sixth_cycles)==UB0_STEP &&
          host->cpu.pc==0xb0ab && host->cpu.sp==0xf9);
        /* The sixth post-call uses $A62B with its own inline record. */
        assert(theron_v1_scene_cold_bus_write(&host->bus,0x271c,0));
        assert(theron_v1_scene_cold_bus_write(&host->bus,0x204b,0xfe));
        assert(theron_v1_scene_cold_bus_write(&host->bus,0x204c,0xff));
        assert(theron_v1_scene_cold_bus_write(&host->bus,0x2047,0));
        assert(theron_v1_scene_cold_bus_write(&host->bus,0x2001,0x40));
        assert(theron_v1_scene_cold_bus_write(&host->bus,0x2002,0xa2));
        host->cpu=(TheronV1ColdCpu){.pc=0xb69c,.sp=0xf7,.p=0x80};
        unsigned post_steps=0;
        while(host->cpu.pc!=0xb0ab && post_steps++<100) {
          uint16_t at=host->cpu.pc;
          TheronUsB0Result v=ub651_step(&host->bus,&host->cpu,&sixth_cycles);
          if(v!=UB0_STEP) fprintf(stderr,"sixth post failed %04x sp=%02x\n",at,host->cpu.sp);
          assert(v==UB0_STEP);
        }
        assert(post_steps<100 && host->cpu.sp==0xf9);
        uint8_t cursor;
        assert(theron_v1_scene_cold_bus_read(&host->bus,0x2001,&cursor) && cursor==0x40);
        assert(theron_v1_scene_cold_bus_read(&host->bus,0x2002,&cursor) && cursor==0xa2);
        /* $A6EC enters the inline helper with a saved cursor on stack.
         * Its $59A5 tail remains owned by the sixth descriptor. */
        assert(theron_v1_scene_cold_bus_write(&host->bus,0x21f6,0x40));
        assert(theron_v1_scene_cold_bus_write(&host->bus,0x21f7,0xa2));
        host->cpu=(TheronV1ColdCpu){.pc=0xa6ec,.sp=0xf5,.p=1,.a=4};
        game.scene_phase=229u;
        assert(theron_v1_native_game_timed_step(&game,THERON_CPU_CLOCK_HIGH,UINT64_MAX,&vector)==
          THERON_NATIVE_GAME_TIMED_STEP);
        assert(host->cpu.pc==0x59a5 && host->cpu.sp==0xf5 && game.scene_phase==229u);
        assert(theron_v1_native_game_timed_step(&game,THERON_CPU_CLOCK_HIGH,UINT64_MAX,&vector)==
          THERON_NATIVE_GAME_TIMED_STEP);
        assert(host->cpu.pc==0x59a6 && game.scene_phase==229u);
        assert(theron_v1_scene_cold_bus_write(&host->bus,0xa245,0));
        assert(!ub651_frame(&host->bus,false));
        assert(theron_v1_scene_cold_bus_write(&host->bus,0xa245,0x51));

        /* Seventh descriptor, live $47=$03: $B71E branches to the
         * $AC32 lookup and then the $B00B bitfield call. */
        project(&host->bus,t2,n2,false,false,0x70,0xb71e,0x62,5);
        project(&host->bus,t2,n2,false,false,0x70,0xa247,9,5);
        assert(theron_v1_scene_cold_bus_write(&host->bus,0xb0a9,0x1e));
        assert(theron_v1_scene_cold_bus_write(&host->bus,0xb0aa,0xb7));
        assert(theron_v1_scene_cold_bus_write(&host->bus,0x2047,3));
        host->cpu=(TheronV1ColdCpu){.pc=0xb0a8,.sp=0xf9,.p=0x91,.a=0xff,.x=0x20};
        assert(ub71_owns(&host->bus,&host->cpu));
        unsigned seventh_cycles=0;
        assert(ub71_step(&host->bus,&host->cpu,&seventh_cycles)==UB0_STEP &&
          host->cpu.pc==0xb71e && host->cpu.sp==0xf7);
        for(unsigned i=0;i<5;i++)
          assert(ub71_step(&host->bus,&host->cpu,&seventh_cycles)==UB0_STEP);
        assert(host->cpu.pc==0xb742 && host->cpu.x==7);
        assert(ub71_step(&host->bus,&host->cpu,&seventh_cycles)==UB0_CALL &&
          host->cpu.pc==0xac32 && ubac32_frame(&host->bus));
        host->cpu.pc=0xb745; host->cpu.sp=0xf7;
        assert(ub71_step(&host->bus,&host->cpu,&seventh_cycles)==UB0_CALL &&
          host->cpu.pc==0xb00b);
        host->bus.mpr[6]=0x6f;
        const uint8_t seventh_db[]={0x27,0x46,0x69,0x1a,0xb0,0x47,0xb7,0xaa,0xb0,0,0,0x2c,0x42,0x76,0x40};
        for(unsigned i=0;i<sizeof seventh_db;i++)
          assert(theron_v1_scene_cold_bus_write(&host->bus,(uint16_t)(0x21f1u+i),seventh_db[i]));
        assert(ubdb_frame(&host->bus));
        assert(theron_v1_scene_cold_bus_write(&host->bus,0x21f6,0));
        assert(!ubdb_frame(&host->bus));
        host->bus.mpr[6]=0x69;

        /* Eighth descriptor: $B7F8 enters $B00B before the inline parser. */
        project(&host->bus,t2,n2,false,false,0x70,0xb7f8,0x34,5);
        project(&host->bus,t2,n2,false,false,0x70,0xa250,9,5);
        assert(theron_v1_scene_cold_bus_write(&host->bus,0xb0a9,0xf8));
        assert(theron_v1_scene_cold_bus_write(&host->bus,0xb0aa,0xb7));
        for(unsigned i=0;i<6;i++)
          assert(theron_v1_scene_cold_bus_write(&host->bus,(uint16_t)(0x21fau+i),
            (const uint8_t[]){0,0,0x2c,0x42,0x76,0x40}[i]));
        host->cpu=(TheronV1ColdCpu){.pc=0xb0a8,.sp=0xf9,.p=0x13};
        game.scene_phase=231u;
        assert(ub7f8_owns(&host->bus,&host->cpu));
        unsigned eighth_cycles=0;
        assert(ub7f8_step(&host->bus,&host->cpu,&eighth_cycles)==UB0_STEP &&
          host->cpu.pc==0xb7f8);
        assert(ub7f8_step(&host->bus,&host->cpu,&eighth_cycles)==UB0_CALL &&
          host->cpu.pc==0xb00b && host->cpu.sp==0xf5);
        host->bus.mpr[6]=0x6f;
        const uint8_t eighth_db[]={0x27,0x46,0x69,0x1a,0xb0,0xfa,0xb7,0xaa,0xb0,0,0,0x2c,0x42,0x76,0x40};
        for(unsigned i=0;i<sizeof eighth_db;i++)
          assert(theron_v1_scene_cold_bus_write(&host->bus,(uint16_t)(0x21f1u+i),eighth_db[i]));
        assert(ubdb_frame(&host->bus));
        host->bus.mpr[6]=0x69;
        host->cpu.pc=0xb7fb; host->cpu.sp=0xf7; host->cpu.p=2;
        assert(ub7f8_step(&host->bus,&host->cpu,&eighth_cycles)==UB0_STEP &&
          host->cpu.pc==0xb804);
        assert(ub7f8_step(&host->bus,&host->cpu,&eighth_cycles)==UB0_CALL &&
          host->cpu.pc==0xb0b0);
        Ub0ParserResult eighth_parser=ub0p_step(&host->bus,&host->cpu,&eighth_cycles);
        assert(eighth_parser==UB0P_STEP && host->cpu.pc==0x5983);
        /* The eighth post-call restores the inline cursor and returns. */
        assert(theron_v1_scene_cold_bus_write(&host->bus,0x271c,0));
        assert(theron_v1_scene_cold_bus_write(&host->bus,0x204b,0xfe));
        assert(theron_v1_scene_cold_bus_write(&host->bus,0x204c,0xff));
        assert(theron_v1_scene_cold_bus_write(&host->bus,0x2047,0));
        assert(theron_v1_scene_cold_bus_write(&host->bus,0x2001,0x52));
        assert(theron_v1_scene_cold_bus_write(&host->bus,0x2002,0xa2));
        host->cpu=(TheronV1ColdCpu){.pc=0xb814,.sp=0xf7,.p=0x80};
        unsigned eighth_steps=0;
        while(host->cpu.pc!=0xb0ab && eighth_steps++<100)
          assert(ub7f8_step(&host->bus,&host->cpu,&eighth_cycles)==UB0_STEP);
        assert(eighth_steps<100 && host->cpu.sp==0xf9);
        uint8_t eighth_cursor;
        assert(theron_v1_scene_cold_bus_read(&host->bus,0x2001,&eighth_cursor) && eighth_cursor==0x52);
        assert(theron_v1_scene_cold_bus_read(&host->bus,0x2002,&eighth_cursor) && eighth_cursor==0xa2);
        assert(theron_v1_scene_cold_bus_write(&host->bus,0xb0a9,0));
        assert(!ub7f8_frame(&host->bus,false));

        assert(theron_v1_scene_cold_bus_write(&host->bus,0xb0a9,0xf8));
        /* $B0ED dispatches $B82C for the eighth descriptor's inline clip. */
        project(&host->bus,t2,n2,false,false,0x70,0xb82c,11,5);
        assert(theron_v1_scene_cold_bus_write(&host->bus,0xb0ee,0x2c));
        assert(theron_v1_scene_cold_bus_write(&host->bus,0xb0ef,0xb8));
        const uint8_t cb_frame[]={4,0x52,0xa2,0xaa,0xb0,0,0,0x2c,0x42,0x76,0x40};
        for(unsigned i=0;i<sizeof cb_frame;i++)
          assert(theron_v1_scene_cold_bus_write(&host->bus,(uint16_t)(0x21f5u+i),cb_frame[i]));
        /* $B00B has remapped the data pages by the live clip return.
         * The callback and parser code remain in pages 5 and 2. */
        host->bus.mpr[3]=0x78; host->bus.mpr[4]=0x79;
        host->cpu=(TheronV1ColdCpu){.pc=0xb0ed,.sp=0xf4,.p=1,.a=0xb8,.y=4};
        assert(ub0p_step(&host->bus,&host->cpu,&eighth_cycles)==UB0P_CALL &&
          host->cpu.pc==0xb82c && host->cpu.sp==0xf2);
        assert(ub82_step(&host->bus,&host->cpu,&eighth_cycles) &&
          host->cpu.pc==0xc1df && host->cpu.sp==0xf0);
        host->cpu.pc=0xb836; host->cpu.sp=0xf2;
        assert(ub82_step(&host->bus,&host->cpu,&eighth_cycles) &&
          host->cpu.pc==0xb0f0 && host->cpu.sp==0xf4);
        assert(ub0p_step(&host->bus,&host->cpu,&eighth_cycles)==UB0P_STEP &&
          host->cpu.pc==0xb0f1 && host->cpu.y==4);
        assert(theron_v1_scene_cold_bus_write(&host->bus,0x271c,0));
        assert(theron_v1_scene_cold_bus_write(&host->bus,0x204b,0xfe));
        assert(theron_v1_scene_cold_bus_write(&host->bus,0x204c,0xff));
        assert(theron_v1_scene_cold_bus_write(&host->bus,0x2047,0));
        host->cpu=(TheronV1ColdCpu){.pc=0xb814,.sp=0xf7,.p=0x80};
        unsigned mapped_steps=0;
        while(host->cpu.pc!=0xb0ab && mapped_steps++<100)
          assert(ub7f8_step(&host->bus,&host->cpu,&eighth_cycles)==UB0_STEP);
        assert(mapped_steps<100 && host->cpu.sp==0xf9);
        assert(theron_v1_scene_cold_bus_write(&host->bus,0x21f6,0));
        assert(!ub82_frame(&host->bus));
        host->bus.mpr[3]=0x40;
        assert(!ub82_frame(&host->bus));
        host->bus.mpr[3]=0x74; host->bus.mpr[4]=0x7b;

        /* Ninth inline descriptor and its distinct clip callback. */
        project(&host->bus,t2,n2,false,false,0x70,0xb851,0x34,5);
        project(&host->bus,t2,n2,false,false,0x70,0xa259,9,5);
        project(&host->bus,t2,n2,false,false,0x70,0xb885,11,5);
        assert(theron_v1_scene_cold_bus_write(&host->bus,0xb0a9,0x51));
        assert(theron_v1_scene_cold_bus_write(&host->bus,0xb0aa,0xb8));
        const uint8_t ninth_outer[]={0,0,0x2c,0x42,0x76,0x40};
        for(unsigned i=0;i<sizeof ninth_outer;i++)
          assert(theron_v1_scene_cold_bus_write(&host->bus,(uint16_t)(0x21fau+i),ninth_outer[i]));
        host->bus.mpr[3]=0x74; host->bus.mpr[4]=0x79;
        host->cpu=(TheronV1ColdCpu){.pc=0xb0a8,.sp=0xf9,.p=0x13};
        assert(ub851_owns(&host->bus,&host->cpu));
        assert(ub851_step(&host->bus,&host->cpu,&eighth_cycles)==UB0_STEP && host->cpu.pc==0xb851);
        assert(ub851_step(&host->bus,&host->cpu,&eighth_cycles)==UB0_CALL && host->cpu.pc==0xb00b);
        host->cpu.pc=0xb854; host->cpu.sp=0xf7; host->cpu.p=2;
        assert(ub851_step(&host->bus,&host->cpu,&eighth_cycles)==UB0_STEP && host->cpu.pc==0xb85d);
        assert(ub851_step(&host->bus,&host->cpu,&eighth_cycles)==UB0_CALL && host->cpu.pc==0xb0b0);
        assert(ub0p_step(&host->bus,&host->cpu,&eighth_cycles)==UB0P_STEP && host->cpu.pc==0x5983);
        assert(theron_v1_scene_cold_bus_write(&host->bus,0xb0ee,0x85));
        assert(theron_v1_scene_cold_bus_write(&host->bus,0xb0ef,0xb8));
        const uint8_t ninth_cb[]={5,0x5b,0xa2,0xaa,0xb0,0,0,0x2c,0x42,0x76,0x40};
        for(unsigned i=0;i<sizeof ninth_cb;i++)
          assert(theron_v1_scene_cold_bus_write(&host->bus,(uint16_t)(0x21f5u+i),ninth_cb[i]));
        host->cpu=(TheronV1ColdCpu){.pc=0xb0ed,.sp=0xf4,.p=1,.a=0xb8,.y=5};
        assert(ub0p_step(&host->bus,&host->cpu,&eighth_cycles)==UB0P_CALL && host->cpu.pc==0xb885);
        assert(ub82_step(&host->bus,&host->cpu,&eighth_cycles) && host->cpu.pc==0xc1df);
        host->cpu.pc=0xb88f; host->cpu.sp=0xf2;
        assert(ub82_step(&host->bus,&host->cpu,&eighth_cycles) && host->cpu.pc==0xb0f0);
        assert(ub0p_step(&host->bus,&host->cpu,&eighth_cycles)==UB0P_STEP && host->cpu.y==5);
        assert(theron_v1_scene_cold_bus_write(&host->bus,0x21f6,0));
        assert(!ub82_frame(&host->bus));

        /* The ninth descriptor reaches $B00B with page 4 remapped to $79. */
        const uint8_t ninth_ret[]={0x53,0xb8,0xaa,0xb0,0,0,0x2c,0x42,0x76,0x40};
        for(unsigned i=0;i<sizeof ninth_ret;i++)
          assert(theron_v1_scene_cold_bus_write(&host->bus,(uint16_t)(0x21f6u+i),ninth_ret[i]));
        host->bus.mpr[3]=0x74; host->bus.mpr[4]=0x79; host->bus.mpr[6]=0x69;
        host->cpu=(TheronV1ColdCpu){.pc=0xb00b,.sp=0xf5,.p=0};
        bool ninth_done=false;
        assert(ub00_step(&host->bus,&host->cpu,&eighth_cycles,&ninth_done) &&
          host->cpu.pc==0xb012 && !ninth_done);
        const uint8_t ninth_db[]={0x27,0x46,0x69,0x1a,0xb0};
        for(unsigned i=0;i<sizeof ninth_db;i++)
          assert(theron_v1_scene_cold_bus_write(&host->bus,(uint16_t)(0x21f1u+i),ninth_db[i]));
        host->bus.mpr[6]=0x6f;
        assert(ubdb_frame(&host->bus));
        host->bus.mpr[4]=0x78;
        assert(!ubdb_frame(&host->bus));
        host->bus.mpr[4]=0x79;
        assert(theron_v1_scene_cold_bus_write(&host->bus,0x21f6,0));
        assert(!ubdb_frame(&host->bus));

        /* The tenth descriptor contains two independent inline clips. */
        project(&host->bus,t2,n2,false,false,0x70,0xb8aa,0x3e,5);
        project(&host->bus,t2,n2,false,false,0x70,0xa262,9,5);
        assert(theron_v1_scene_cold_bus_write(&host->bus,0xb0a9,0xaa));
        assert(theron_v1_scene_cold_bus_write(&host->bus,0xb0aa,0xb8));
        const uint8_t tenth_outer[]={0,0,0x2c,0x42,0x76,0x40};
        for(unsigned i=0;i<sizeof tenth_outer;i++)
          assert(theron_v1_scene_cold_bus_write(&host->bus,(uint16_t)(0x21fau+i),tenth_outer[i]));
        host->bus.mpr[3]=0x74; host->bus.mpr[4]=0x79; host->bus.mpr[6]=0x69;
        host->cpu=(TheronV1ColdCpu){.pc=0xb0a8,.sp=0xf9,.p=0};
        assert(ub8aa_owns(&host->bus,&host->cpu));
        assert(ub8aa_step(&host->bus,&host->cpu,&eighth_cycles)==UB0_STEP && host->cpu.pc==0xb8aa);
        assert(ub8aa_step(&host->bus,&host->cpu,&eighth_cycles)==UB0_CALL && host->cpu.pc==0xb00b);
        const uint8_t tenth_ret[]={0xac,0xb8,0xaa,0xb0,0,0,0x2c,0x42,0x76,0x40};
        for(unsigned i=0;i<sizeof tenth_ret;i++)
          assert(theron_v1_scene_cold_bus_write(&host->bus,(uint16_t)(0x21f6u+i),tenth_ret[i]));
        host->cpu.sp=0xf5; host->cpu.p=0;
        assert(ub00_step(&host->bus,&host->cpu,&eighth_cycles,&ninth_done));
        host->cpu=(TheronV1ColdCpu){.pc=0xb8ad,.sp=0xf7,.p=0};
        assert(ub8aa_step(&host->bus,&host->cpu,&eighth_cycles)==UB0_STEP && host->cpu.pc==0xb8af);
        assert(ub8aa_step(&host->bus,&host->cpu,&eighth_cycles)==UB0_CLIP && host->cpu.pc==0xc1df);
        host->cpu.pc=0xb8b6; host->cpu.sp=0xf7;
        assert(ub8aa_step(&host->bus,&host->cpu,&eighth_cycles)==UB0_CLIP && host->cpu.pc==0xc1df);
        host->cpu.pc=0xb8bd; host->cpu.sp=0xf7;
        assert(ub8aa_step(&host->bus,&host->cpu,&eighth_cycles)==UB0_CALL && host->cpu.pc==0xb0b0);
        const uint8_t tenth_parser[]={0xbf,0xb8,0xaa,0xb0,0,0,0x2c,0x42,0x76,0x40};
        for(unsigned i=0;i<sizeof tenth_parser;i++)
          assert(theron_v1_scene_cold_bus_write(&host->bus,(uint16_t)(0x21f6u+i),tenth_parser[i]));
        assert(ub0p_step(&host->bus,&host->cpu,&eighth_cycles)==UB0P_STEP && host->cpu.pc==0x5983);
        assert(theron_v1_scene_cold_bus_write(&host->bus,0x21f6,0xe0));
        assert(theron_v1_scene_cold_bus_write(&host->bus,0x21f7,0xb8));
        assert(theron_v1_scene_cold_bus_write(&host->bus,0xb0ee,0xe0));
        assert(theron_v1_scene_cold_bus_write(&host->bus,0xb0ef,0xb8));
        host->cpu=(TheronV1ColdCpu){.pc=0xb0ed,.sp=0xf4,.p=1,.a=0xb8,.y=5};
        assert(ub0p_step(&host->bus,&host->cpu,&eighth_cycles)==UB0P_CALL && host->cpu.pc==0xb8e0);
        assert(ub8aa_callback_step(&host->bus,&host->cpu,&eighth_cycles) && host->cpu.pc==0xc1df);
        host->cpu.pc=0xb8e7; host->cpu.sp=0xf2;
        assert(ub8aa_callback_step(&host->bus,&host->cpu,&eighth_cycles) && host->cpu.pc==0xb0f0);
        assert(theron_v1_scene_cold_bus_write(&host->bus,0x21f6,0));
        assert(!ub8aa_callback_step(&host->bus,&host->cpu,&eighth_cycles));
        check_us_bitfield_callers(&host->bus,t2,n2,iso);

        /* The last US descriptor dispatches to the authenticated cleanup. */
        TheronV1NativeSceneSubentrySource us_cleanup={0};
        assert(theron_v1_native_scene_subentry_read(t2,n2,argv[2],&us_cleanup));
        game.scene_subentry=us_cleanup; game.scene_subentry_enabled=true;
        game.scene_chain_enabled=true; game.scene_prelude_active=false;
        game.scene_prelude_call=false; game.scene_phase=148u;
        host->bus.mpr[2]=0x68; host->bus.mpr[3]=0x74; host->bus.mpr[4]=0x79;
        host->bus.mpr[5]=0x70; host->bus.mpr[6]=0x69;
        project(&host->bus,t2,n2,false,false,0x68,0x59a5,21,2);
        project(&host->bus,t2,n2,false,false,0x68,0x422a,3,2);
        project(&host->bus,t2,n2,false,false,0x70,0xa26b,20,5);
        assert(theron_v1_scene_cold_bus_write(&host->bus,0x2003,0x6b));
        assert(theron_v1_scene_cold_bus_write(&host->bus,0x2004,0xa2));
        const uint8_t cleanup_frame[]={0x2c,0x42,0x76,0x40};
        for(unsigned i=0;i<sizeof cleanup_frame;i++)
          assert(theron_v1_scene_cold_bus_write(&host->bus,(uint16_t)(0x21fcu+i),cleanup_frame[i]));
        host->cpu=(TheronV1ColdCpu){.pc=0x59b8,.sp=0xfb,.p=2};
        assert(theron_v1_native_game_timed_step(&game,THERON_CPU_CLOCK_HIGH,UINT64_MAX,&finish_vector)==
          THERON_NATIVE_GAME_TIMED_STEP);
        assert(host->cpu.pc==0xa26b && game.scene_phase==30u && !game.scene_prelude_call);
        unsigned cleanup_steps=0;
        while(host->cpu.pc!=0x422d && cleanup_steps++<20)
          assert(theron_v1_native_game_timed_step(&game,THERON_CPU_CLOCK_HIGH,UINT64_MAX,&finish_vector)==
            THERON_NATIVE_GAME_TIMED_STEP);
        assert(cleanup_steps==8 && host->cpu.sp==0xfd && game.scene_phase==30u);
        uint8_t cleanup_value;
        assert(theron_v1_scene_cold_bus_read(&host->bus,0x271e,&cleanup_value) && cleanup_value==0xdf);
        assert(theron_v1_scene_cold_bus_read(&host->bus,0x279e,&cleanup_value) && cleanup_value==0xff);

        TheronV1NativeMainInitSource tail_source={0};
        assert(theron_v1_native_main_init_read(t2,n2,argv[2],&tail_source));
        /* The US presentation tail is a local loop. */
        project(&host->bus,t2,n2,false,false,0x6e,0xd5c7,90,6);
        project(&host->bus,t2,n2,false,false,0x6e,0xd69a,6,6);
        host->bus.mpr[6]=0x6e;
        const uint8_t tail_frame[]={0x7d,0x45,0x27,0x46,0x69,0x7e,0x40};
        for(unsigned i=0;i<sizeof tail_frame;i++)
          assert(theron_v1_scene_cold_bus_write(&host->bus,(uint16_t)(0x21f9u+i),tail_frame[i]));
        TheronV1NativeMainInit tail_state={.active=true,.target=0xd5c7,.saved_mpr=0x69};
        host->cpu=(TheronV1ColdCpu){.pc=0xd61e,.sp=0xf8,.p=2};
        assert(theron_v1_native_main_init_step(&tail_source,&tail_state,&host->bus,&host->cpu,&eighth_cycles)==THERON_MAIN_INIT_STEP &&
          host->cpu.pc==0xd69a);
        assert(theron_v1_scene_cold_bus_write(&host->bus,0x20bb,0xff));
        assert(theron_v1_native_main_init_step(&tail_source,&tail_state,&host->bus,&host->cpu,&eighth_cycles)==THERON_MAIN_INIT_STEP &&
          host->cpu.pc==0xd69c);
        assert(theron_v1_scene_cold_bus_read(&host->bus,0x20bb,&cleanup_value) && cleanup_value==0);
        assert(theron_v1_native_main_init_step(&tail_source,&tail_state,&host->bus,&host->cpu,&eighth_cycles)==THERON_MAIN_INIT_STEP &&
          host->cpu.pc==0xd5cd);
        host->cpu.pc=0xd5d3;
        assert(theron_v1_native_main_init_step(&tail_source,&tail_state,&host->bus,&host->cpu,&eighth_cycles)==THERON_MAIN_INIT_STEP &&
          host->cpu.pc==0xd69f);
        assert(theron_v1_scene_cold_bus_write(&host->bus,0x21f9,0));
        assert(theron_v1_native_main_init_step(&tail_source,&tail_state,&host->bus,&host->cpu,&eighth_cycles)==THERON_MAIN_INIT_INVALID);
        assert(theron_v1_scene_cold_bus_write(&host->bus,0x21f9,0x7d));
        assert(theron_v1_native_main_init_step(&tail_source,&tail_state,&host->bus,&host->cpu,&eighth_cycles)==THERON_MAIN_INIT_STEP &&
          host->cpu.pc==0x457e && host->cpu.sp==0xfa);

        /* The $40AF descriptor selects bank $6B, $CE8B. */
        project(&host->bus,t2,n2,false,false,0x6b,0xce8b,32,6);
        project(&host->bus,t2,n2,false,false,0x6b,0xcf0f,27,6);
        project(&host->bus,t2,n2,false,false,0x6b,0xceab,0x3e,6);
        project(&host->bus,t2,n2,false,false,0x6b,0xcf0e,1,6);
        project(&host->bus,t2,n2,false,false,0x68,0x45e3,77,2);
        host->bus.mpr[6]=0x6b;
        const uint8_t actor_frame[]={0x27,0x46,0x69,0xb3,0x40};
        for(unsigned i=0;i<sizeof actor_frame;i++)
          assert(theron_v1_scene_cold_bus_write(&host->bus,(uint16_t)(0x21fbu+i),actor_frame[i]));
        TheronV1NativeMainInit actor_state={.active=true,.target=0xce8b,.saved_mpr=0x69};
        host->cpu=(TheronV1ColdCpu){.pc=0xce8b,.sp=0xfa,.p=3};
        assert(theron_v1_scene_cold_bus_write(&host->bus,0x20da,0));
        assert(theron_v1_native_main_init_step(&tail_source,&actor_state,&host->bus,
          &host->cpu,&eighth_cycles)==THERON_MAIN_INIT_STEP && host->cpu.pc==0xce8d);
        assert(theron_v1_native_main_init_step(&tail_source,&actor_state,&host->bus,
          &host->cpu,&eighth_cycles)==THERON_MAIN_INIT_STEP && host->cpu.pc==0xce8f);
        assert(theron_v1_native_main_init_step(&tail_source,&actor_state,&host->bus,
          &host->cpu,&eighth_cycles)==THERON_MAIN_INIT_STEP && host->cpu.pc==0x4628);
        for(unsigned i=0;i<4;i++)
          assert(theron_v1_native_main_init_step(&tail_source,&actor_state,&host->bus,
            &host->cpu,&eighth_cycles)==THERON_MAIN_INIT_STEP);
        assert(theron_v1_native_main_init_step(&tail_source,&actor_state,&host->bus,
          &host->cpu,&eighth_cycles)==THERON_MAIN_INIT_RETURN &&
          host->cpu.pc==0x40b4 && host->cpu.sp==0xff && host->bus.mpr[6]==0x69);
        actor_state=(TheronV1NativeMainInit){.active=true,.target=0xce8b,.saved_mpr=0x69};
        host->bus.mpr[6]=0x6b;
        host->cpu=(TheronV1ColdCpu){.pc=0xce8b,.sp=0xfa,.p=3};
        assert(theron_v1_scene_cold_bus_write(&host->bus,0x20da,1));
        assert(theron_v1_native_main_init_step(&tail_source,&actor_state,&host->bus,
          &host->cpu,&eighth_cycles)==THERON_MAIN_INIT_STEP);
        assert(theron_v1_native_main_init_step(&tail_source,&actor_state,&host->bus,
          &host->cpu,&eighth_cycles)==THERON_MAIN_INIT_STEP && host->cpu.pc==0xce90);
        assert(theron_v1_scene_cold_bus_write(&host->bus,0x21fb,0));
        assert(theron_v1_native_main_init_step(&tail_source,&actor_state,&host->bus,
          &host->cpu,&eighth_cycles)==THERON_MAIN_INIT_INVALID);
        assert(theron_v1_scene_cold_bus_write(&host->bus,0x21fb,0x27));
        assert(theron_v1_native_main_init_step(&tail_source,&actor_state,&host->bus,
          &host->cpu,&eighth_cycles)==THERON_MAIN_INIT_STEP && host->cpu.pc==0xcf0f);
        assert(theron_v1_scene_cold_bus_write(&host->bus,0x21f9,0));
        assert(theron_v1_native_main_init_step(&tail_source,&actor_state,&host->bus,
          &host->cpu,&eighth_cycles)==THERON_MAIN_INIT_INVALID);
        assert(theron_v1_scene_cold_bus_write(&host->bus,0x21f9,0x92));
        assert(theron_v1_scene_cold_bus_write(&host->bus,0x2e20,0));
        for(unsigned i=0;i<6;i++)
          assert(theron_v1_native_main_init_step(&tail_source,&actor_state,&host->bus,
            &host->cpu,&eighth_cycles)==THERON_MAIN_INIT_STEP);
        assert(host->cpu.pc==0xce93 && host->cpu.sp==0xfa);
        assert(theron_v1_scene_cold_bus_write(&host->bus,0x2dfb,0));
        assert(theron_v1_scene_cold_bus_write(&host->bus,0x2dfa,0));
        for(unsigned i=0;i<2;i++)
          assert(theron_v1_native_main_init_step(&tail_source,&actor_state,&host->bus,
            &host->cpu,&eighth_cycles)==THERON_MAIN_INIT_STEP);
        assert(theron_v1_native_main_init_step(&tail_source,&actor_state,&host->bus,
          &host->cpu,&eighth_cycles)==THERON_MAIN_INIT_STEP && host->cpu.pc==0xceab);
        /* The actor list clears the unused slot, then returns through $CF0E. */
        assert(theron_v1_scene_cold_bus_write(&host->bus,0x2df4,0));
        assert(theron_v1_scene_cold_bus_write(&host->bus,0x2960,0xff));
        assert(theron_v1_scene_cold_bus_write(&host->bus,0x20da,1));
        assert(theron_v1_scene_cold_bus_write(&host->bus,0x2e1f,0));
        assert(theron_v1_scene_cold_bus_write(&host->bus,0x21fb,0));
        assert(theron_v1_native_main_init_step(&tail_source,&actor_state,&host->bus,
          &host->cpu,&eighth_cycles)==THERON_MAIN_INIT_INVALID);
        assert(theron_v1_scene_cold_bus_write(&host->bus,0x21fb,0x27));
        for(unsigned i=0;i<9;i++)
          assert(theron_v1_native_main_init_step(&tail_source,&actor_state,&host->bus,
            &host->cpu,&eighth_cycles)==THERON_MAIN_INIT_STEP);
        assert(host->cpu.pc==0xcf0e);
        assert(theron_v1_native_main_init_step(&tail_source,&actor_state,&host->bus,
          &host->cpu,&eighth_cycles)==THERON_MAIN_INIT_STEP && host->cpu.pc==0x4628);


        /* $40FE's $D342 loop calls the $D1CC predicate through a
         * second trampoline. The outer $4100 return remains live. */
        project(&host->bus,t2,n2,false,false,0x6d,0xd342,0x21,6);
        project(&host->bus,t2,n2,false,false,0x6b,0xd1cc,0x63,6);
        project(&host->bus,t2,n2,false,false,0x6b,0xd22e,1,6);
        project(&host->bus,t2,n2,false,false,0x68,0x45e3,77,2);
        host->bus.mpr[6]=0x6d;
        const uint8_t loop_frame[]={0x27,0x46,0x69,0x02,0x41};
        for(unsigned i=0;i<sizeof loop_frame;i++)
          assert(theron_v1_scene_cold_bus_write(&host->bus,(uint16_t)(0x21fbu+i),loop_frame[i]));
        TheronV1NativeMainInit loop_state={.active=true,.target=0xd342,.saved_mpr=0x69};
        host->cpu=(TheronV1ColdCpu){.pc=0xd342,.sp=0xfa,.p=2};
        assert(theron_v1_native_main_init_step(&tail_source,&loop_state,&host->bus,
          &host->cpu,&eighth_cycles)==THERON_MAIN_INIT_STEP &&
          host->cpu.pc==0x45e3 && host->cpu.sp==0xf8 && loop_state.inner);
        for(unsigned i=0;host->cpu.pc!=0xd1cc && i<100;i++)
          assert(theron_v1_native_main_init_step(&tail_source,&loop_state,&host->bus,
            &host->cpu,&eighth_cycles)==THERON_MAIN_INIT_STEP);
        assert(host->cpu.pc==0xd1cc && host->cpu.sp==0xf5 && host->bus.mpr[6]==0x6b);
        /* Nonzero $2923 enters the mapped table path and preserves
         * the predicate's saved A beneath the mapper frame. */
        TheronV1ColdCpu before_loop=host->cpu;
        TheronV1NativeMainInit before_state=loop_state;
        uint8_t before_mpr3=host->bus.mpr[3];
        project(&host->bus,t2,n2,false,false,0x68,0x44ed,10,2);
        project(&host->bus,t2,n2,false,false,0x6b,0x7802,1,3);
        assert(theron_v1_scene_cold_bus_write(&host->bus,0x2925,0));
        assert(theron_v1_scene_cold_bus_write(&host->bus,0x290d,0));
        assert(theron_v1_scene_cold_bus_write(&host->bus,0x2df8,0));
        assert(theron_v1_scene_cold_bus_write(&host->bus,0x2df7,0));
        assert(theron_v1_scene_cold_bus_write(&host->bus,0x2000,0x68));
        assert(theron_v1_scene_cold_bus_write(&host->bus,0x2928,0));
        assert(theron_v1_scene_cold_bus_write(&host->bus,0x2923,2));
        unsigned actor_mapped_steps=0;
        while(host->cpu.pc!=0xd217u && actor_mapped_steps++<100u)
          assert(theron_v1_native_main_init_step(&tail_source,&loop_state,&host->bus,
            &host->cpu,&eighth_cycles)==THERON_MAIN_INIT_STEP);
        assert(actor_mapped_steps<100u && host->cpu.sp==0xf4u && host->bus.mpr[3]==0x6bu);
        /* $D217 selects the $5D1B wait/dispatch routine through
         * a third trampoline. Advance the VBlank counter after its load. */
        project(&host->bus,t2,n2,false,false,0x68,0x5d1b,0x31,2);
        project(&host->bus,t2,n2,false,false,0x68,0x452c,12,2);
        assert(theron_v1_scene_cold_bus_write(&host->bus,0x28b7,0));
        assert(theron_v1_scene_cold_bus_write(&host->bus,0x2927,0));
        unsigned third_steps=0;
        while(host->cpu.pc!=0x452eu && third_steps++<1000u)
          assert(theron_v1_native_main_init_step(&tail_source,&loop_state,&host->bus,
            &host->cpu,&eighth_cycles)==THERON_MAIN_INIT_STEP);
        assert(third_steps<1000u && host->bus.mpr[6]==0x6bu &&
          loop_state.next_pc==0xd21cu);
        assert(theron_v1_native_main_init_step(&tail_source,&loop_state,&host->bus,
          &host->cpu,&eighth_cycles)==THERON_MAIN_INIT_STEP);
        assert(host->cpu.pc==0x4531);
        assert(theron_v1_scene_cold_bus_write(&host->bus,0x28b7,1));
        /* Exercise the alternate $FD dispatch, including the live
         * $46A0 mapper and its caller's fourth-frame boundary. */
        TheronV1ColdCpu before_dispatch=host->cpu;
        TheronV1NativeMainInit dispatch_state=loop_state;
        uint8_t dispatch_stack[16];
        for(unsigned j=0;j<16u;++j)
          assert(theron_v1_scene_cold_bus_read(&host->bus,(uint16_t)(0x21e0u+j),&dispatch_stack[j]));
        project(&host->bus,t2,n2,false,false,0x68,0x46a0,0x26,2);
        assert(theron_v1_scene_cold_bus_write(&host->bus,0x2922,0));
        host->cpu.pc=0x5d26; host->cpu.sp=0xee;
        assert(theron_v1_scene_cold_bus_write(&host->bus,0x21ef,0xfd));
        unsigned actor_dispatch_steps=0;
        while(host->cpu.pc!=0x46bdu && actor_dispatch_steps++<100u)
          assert(theron_v1_native_main_init_step(&tail_source,&loop_state,&host->bus,
            &host->cpu,&eighth_cycles)==THERON_MAIN_INIT_STEP);
        assert(actor_dispatch_steps<100u && host->bus.mpr[3]==0x76u && host->cpu.sp==0xedu);
        /* The fourth trampoline selects $D70C in bank $6D. Its TII
         * patches the VDC transfer operand from the live coordinates. */
        project(&host->bus,t2,n2,false,false,0x68,0x45e3,77,2);
        project(&host->bus,t2,n2,false,false,0x6d,0xd70c,43,6);
        unsigned nested_steps=0;
        while(host->cpu.pc!=0xd70cu && nested_steps++<100u)
          assert(theron_v1_native_main_init_step(&tail_source,&loop_state,&host->bus,
            &host->cpu,&eighth_cycles)==THERON_MAIN_INIT_STEP);
        assert(nested_steps<100u && host->bus.mpr[6]==0x6d && host->cpu.sp==0xe8);
        uint8_t frame_byte;
        assert(theron_v1_scene_cold_bus_read(&host->bus,0x21e9,&frame_byte) && frame_byte==0x27);
        assert(theron_v1_scene_cold_bus_write(&host->bus,0x21e9,0));
        assert(theron_v1_native_main_init_step(&tail_source,&loop_state,&host->bus,
          &host->cpu,&eighth_cycles)==THERON_MAIN_INIT_INVALID);
        assert(theron_v1_scene_cold_bus_write(&host->bus,0x21e9,frame_byte));
        bool (*saved_write)(void *,uint32_t,uint8_t)=host->bus.storage.write_other;
        void *saved_context=host->bus.storage.other_context;
        UsActorVdcWrites writes={0};
        host->bus.storage.write_other=us_actor_vdc_write;
        host->bus.storage.other_context=&writes;
        while(host->cpu.pc!=0x46c2u && nested_steps++<200u)
          assert(theron_v1_native_main_init_step(&tail_source,&loop_state,&host->bus,
            &host->cpu,&eighth_cycles)==THERON_MAIN_INIT_STEP);
        host->bus.storage.write_other=saved_write; host->bus.storage.other_context=saved_context;
        assert(nested_steps<200u && host->cpu.sp==0xed && host->bus.mpr[6]==0x6b &&
          loop_state.target==0x5d1b && loop_state.next_pc==0xd21c && writes.count==6);
        assert(writes.address[0]==0x1fe000u && writes.value[0]==0 &&
          writes.address[1]==0x1fe002u && writes.address[2]==0x1fe003u &&
          writes.address[3]==0x1fe000u && writes.value[3]==2 &&
          writes.address[4]==0x1fe002u && writes.address[5]==0x1fe003u);
        /* The mapper invoked from $46AD leaves MPR3 changed on return.
         * Exercise the real $46C5 -> $5D37 -> $5D48 -> $5D4B handoff. */
        TheronV1ColdCpu before_mapper_return=host->cpu;
        TheronV1NativeMainInit before_mapper_state=loop_state;
        uint8_t saved_2922,saved_2927;
        assert(theron_v1_scene_cold_bus_read(&host->bus,0x2922,&saved_2922));
        assert(theron_v1_scene_cold_bus_read(&host->bus,0x2927,&saved_2927));
        assert(theron_v1_native_main_init_step(&tail_source,&loop_state,&host->bus,
          &host->cpu,&eighth_cycles)==THERON_MAIN_INIT_STEP && host->cpu.pc==0x46c5);
        assert(theron_v1_native_main_init_step(&tail_source,&loop_state,&host->bus,
          &host->cpu,&eighth_cycles)==THERON_MAIN_INIT_STEP && host->cpu.pc==0x5d37);
        host->bus.mpr[3]=0x75;
        assert(theron_v1_native_main_init_step(&tail_source,&loop_state,&host->bus,
          &host->cpu,&eighth_cycles)==THERON_MAIN_INIT_INVALID);
        host->bus.mpr[3]=0x76;
        assert(theron_v1_native_main_init_step(&tail_source,&loop_state,&host->bus,
          &host->cpu,&eighth_cycles)==THERON_MAIN_INIT_STEP && host->cpu.pc==0x5d48 && eighth_cycles==4);
        assert(theron_v1_native_main_init_step(&tail_source,&loop_state,&host->bus,
          &host->cpu,&eighth_cycles)==THERON_MAIN_INIT_STEP && host->cpu.pc==0x5d4b && eighth_cycles==7);
        assert(theron_v1_native_main_init_step(&tail_source,&loop_state,&host->bus,
          &host->cpu,&eighth_cycles)==THERON_MAIN_INIT_STEP && host->cpu.pc==0x4628);
        host->cpu=before_mapper_return; loop_state=before_mapper_state;
        assert(theron_v1_scene_cold_bus_write(&host->bus,0x2922,saved_2922));
        assert(theron_v1_scene_cold_bus_write(&host->bus,0x2927,saved_2927));
        host->cpu=before_dispatch; loop_state=dispatch_state; host->bus.mpr[3]=0x6b;
        for(unsigned j=0;j<16u;++j)
          assert(theron_v1_scene_cold_bus_write(&host->bus,(uint16_t)(0x21e0u+j),dispatch_stack[j]));
        while(host->cpu.pc!=0x5d3fu && third_steps++<1100u)
          assert(theron_v1_native_main_init_step(&tail_source,&loop_state,&host->bus,
            &host->cpu,&eighth_cycles)==THERON_MAIN_INIT_STEP);
        assert(third_steps<1100u && host->cpu.sp==0xeeu);
        assert(theron_v1_native_main_init_step(&tail_source,&loop_state,&host->bus,
          &host->cpu,&eighth_cycles)==THERON_MAIN_INIT_FAR_CHILD &&
          host->cpu.pc==0x5dd5u && loop_state.external_resume_pc==0x5d42u);
        host->cpu.pc=0x5d42; host->cpu.sp=0xee;
        assert(theron_v1_native_main_init_step(&tail_source,&loop_state,&host->bus,
          &host->cpu,&eighth_cycles)==THERON_MAIN_INIT_STEP);
        assert(theron_v1_native_main_init_step(&tail_source,&loop_state,&host->bus,
          &host->cpu,&eighth_cycles)==THERON_MAIN_INIT_STEP);
        assert(theron_v1_native_main_init_step(&tail_source,&loop_state,&host->bus,
          &host->cpu,&eighth_cycles)==THERON_MAIN_INIT_FAR_CHILD &&
          host->cpu.pc==0x5dd5u && loop_state.external_resume_pc==0x5d48u);
        /* Model the external service's RTS, then verify the far return. */
        host->cpu.pc=0x5d48; host->cpu.sp=0xef;
        while(host->cpu.pc!=0xd21cu && third_steps++<1200u)
          assert(theron_v1_native_main_init_step(&tail_source,&loop_state,&host->bus,
            &host->cpu,&eighth_cycles)==THERON_MAIN_INIT_STEP);
        assert(third_steps<1200u && host->cpu.sp==0xf4u &&
          !loop_state.next_pc && loop_state.target==0xd1ccu);
        host->cpu=before_loop; loop_state=before_state; host->bus.mpr[3]=before_mpr3;
        assert(theron_v1_scene_cold_bus_write(&host->bus,0x2928,0));
        assert(theron_v1_scene_cold_bus_write(&host->bus,0x2923,0));
        assert(theron_v1_scene_cold_bus_write(&host->bus,0x21f6,0));
        assert(theron_v1_native_main_init_step(&tail_source,&loop_state,&host->bus,
          &host->cpu,&eighth_cycles)==THERON_MAIN_INIT_INVALID);
        assert(theron_v1_scene_cold_bus_write(&host->bus,0x21f6,0x27));
        for(unsigned i=0;i<10;i++)
          assert(theron_v1_native_main_init_step(&tail_source,&loop_state,&host->bus,
            &host->cpu,&eighth_cycles)==THERON_MAIN_INIT_STEP);
        assert(host->cpu.pc==0xd347 && host->cpu.sp==0xfa &&
          host->bus.mpr[6]==0x6d && !loop_state.inner && loop_state.target==0xd342);
        /* $40C2 selects the banked visibility scan. Preserve its exact
         * caller frame and authenticate the scan from Track 02. */
        project(&host->bus,t2,n2,false,false,0x6e,0xd8ef,0x3b,6);
        project(&host->bus,t2,n2,false,false,0x68,0x45e3,77,2);
        host->bus.mpr[6]=0x6e;
        const uint8_t gate_frame[]={0x27,0x46,0x69,0xc6,0x40};
        for(unsigned i=0;i<sizeof gate_frame;i++)
          assert(theron_v1_scene_cold_bus_write(&host->bus,(uint16_t)(0x21fbu+i),gate_frame[i]));
        TheronV1NativeMainInit gate_state={.active=true,.target=0xd8ef,.saved_mpr=0x69};
        host->cpu=(TheronV1ColdCpu){.pc=0xd8ef,.sp=0xfa,.p=3};
        assert(theron_v1_scene_cold_bus_write(&host->bus,0x20da,0));
        assert(theron_v1_scene_cold_bus_write(&host->bus,0x21fe,0xb3));
        assert(theron_v1_native_main_init_step(&tail_source,&gate_state,&host->bus,
          &host->cpu,&eighth_cycles)==THERON_MAIN_INIT_INVALID);
        assert(theron_v1_scene_cold_bus_write(&host->bus,0x21fe,0xc6));
        for(unsigned i=0;i<3;i++)
          assert(theron_v1_native_main_init_step(&tail_source,&gate_state,&host->bus,
            &host->cpu,&eighth_cycles)==THERON_MAIN_INIT_STEP);
        assert(host->cpu.pc==0x4628);
        for(unsigned i=0;i<4;i++)
          assert(theron_v1_native_main_init_step(&tail_source,&gate_state,&host->bus,
            &host->cpu,&eighth_cycles)==THERON_MAIN_INIT_STEP);
        assert(theron_v1_native_main_init_step(&tail_source,&gate_state,&host->bus,
          &host->cpu,&eighth_cycles)==THERON_MAIN_INIT_RETURN &&
          host->cpu.pc==0x40c7 && host->cpu.sp==0xff && host->bus.mpr[6]==0x69);
        gate_state=(TheronV1NativeMainInit){.active=true,.target=0xd8ef,.saved_mpr=0x69};
        host->bus.mpr[6]=0x6e;
        host->cpu=(TheronV1ColdCpu){.pc=0xd8ef,.sp=0xfa,.p=3};
        assert(theron_v1_scene_cold_bus_write(&host->bus,0x20da,1));
        for(unsigned i=0;i<2;i++)
          assert(theron_v1_native_main_init_step(&tail_source,&gate_state,&host->bus,
            &host->cpu,&eighth_cycles)==THERON_MAIN_INIT_STEP);
        assert(host->cpu.pc==0xd8f4);
        /* Slot 0 differs, slot 1 counts down, slot 2 enters the far call.
         * These are controlled live RAM inputs to the authentic scan. */
        assert(theron_v1_scene_cold_bus_write(&host->bus,0x2d8f,4));
        assert(theron_v1_scene_cold_bus_write(&host->bus,0x2040,0x11));
        assert(theron_v1_scene_cold_bus_write(&host->bus,0x2041,0x22));
        assert(theron_v1_scene_cold_bus_write(&host->bus,0x203e,0x33));
        for(unsigned x=0;x<3;x++) {
          assert(theron_v1_scene_cold_bus_write(&host->bus,(uint16_t)(0x2d93u+x),x?0x11:0));
          assert(theron_v1_scene_cold_bus_write(&host->bus,(uint16_t)(0x2dabu+x),0x22));
          assert(theron_v1_scene_cold_bus_write(&host->bus,(uint16_t)(0x2dc3u+x),0x33));
          assert(theron_v1_scene_cold_bus_write(&host->bus,(uint16_t)(0x2ddbu+x),x==1?1:0));
        }
        uint8_t opcode;
        assert(theron_v1_scene_cold_bus_read(&host->bus,0xd8f4,&opcode));
        assert(theron_v1_scene_cold_bus_write(&host->bus,0xd8f4,(uint8_t)(opcode^1u)));
        assert(theron_v1_native_main_init_step(&tail_source,&gate_state,&host->bus,
          &host->cpu,&eighth_cycles)==THERON_MAIN_INIT_INVALID);
        assert(theron_v1_scene_cold_bus_write(&host->bus,0xd8f4,opcode));
        unsigned scan_steps=0;
        while(host->cpu.pc!=0xd91fu && scan_steps++<100u) {
          uint16_t pc=host->cpu.pc;
          assert(theron_v1_native_main_init_step(&tail_source,&gate_state,&host->bus,
            &host->cpu,&eighth_cycles)==THERON_MAIN_INIT_STEP);
          if(pc==0xd911u) assert(eighth_cycles==7u);
        }
        assert(host->cpu.pc==0xd91fu && host->cpu.x==2u && host->cpu.sp==0xf9u);
        uint8_t timer;
        assert(theron_v1_scene_cold_bus_read(&host->bus,0x2ddc,&timer) && timer==0);
        assert(theron_v1_scene_cold_bus_read(&host->bus,0x2ddd,&timer) && timer==0);
        /* The nested far call is a separate owner. */
        assert(theron_v1_native_main_init_step(&tail_source,&gate_state,&host->bus,
          &host->cpu,&eighth_cycles)==THERON_MAIN_INIT_INVALID);
        host->cpu=(TheronV1ColdCpu){.pc=0xd8f4,.sp=0xfa};
        assert(theron_v1_scene_cold_bus_write(&host->bus,0x2d8f,1));
        for(unsigned i=0;i<5;i++)
          assert(theron_v1_native_main_init_step(&tail_source,&gate_state,&host->bus,
            &host->cpu,&eighth_cycles)==THERON_MAIN_INIT_STEP);
        assert(host->cpu.pc==0xd92au);
        assert(theron_v1_native_main_init_step(&tail_source,&gate_state,&host->bus,
          &host->cpu,&eighth_cycles)==THERON_MAIN_INIT_INVALID);

        /* $40D7 scans four empty upload slots, restores MPR5 and
         * returns. Nonempty slots need a separate uploader owner. */
        project(&host->bus,t2,n2,false,false,0x6d,0xdb5f,60,6);
        project(&host->bus,t2,n2,false,false,0x68,0x4501,10,2);
        project(&host->bus,t2,n2,false,false,0x68,0x45e3,77,2);
        host->bus.mpr[5]=0x69; host->bus.mpr[6]=0x6d;
        const uint8_t upload_frame[]={0x27,0x46,0x69,0xdb,0x40};
        for(unsigned i=0;i<sizeof upload_frame;i++)
          assert(theron_v1_scene_cold_bus_write(&host->bus,(uint16_t)(0x21fbu+i),upload_frame[i]));
        assert(theron_v1_scene_cold_bus_write(&host->bus,0x2000,0x68));
        const uint8_t countdown[]={0,2,3,0xff};
        for(unsigned i=0;i<4;i++)
          assert(theron_v1_scene_cold_bus_write(&host->bus,(uint16_t)(0x2931u+i),countdown[i]));
        TheronV1NativeMainInit upload_state={.active=true,.target=0xdb5f,.saved_mpr=0x69};
        host->cpu=(TheronV1ColdCpu){.pc=0xdb5f,.sp=0xfa,.p=3};
        unsigned upload_steps=0;
        while(host->cpu.pc!=0x4628u && upload_steps++<100u)
          assert(theron_v1_native_main_init_step(&tail_source,&upload_state,&host->bus,
            &host->cpu,&eighth_cycles)==THERON_MAIN_INIT_STEP);
        assert(host->cpu.pc==0x4628 && host->bus.mpr[5]==0x69);
        for(unsigned i=0;i<4;i++) {
          uint8_t slot;
          assert(theron_v1_scene_cold_bus_read(&host->bus,(uint16_t)(0x2931u+i),&slot) &&
            slot==(countdown[i]?(uint8_t)(countdown[i]-1u):0u));
        }
        for(unsigned i=0;i<4;i++)
          assert(theron_v1_native_main_init_step(&tail_source,&upload_state,&host->bus,
            &host->cpu,&eighth_cycles)==THERON_MAIN_INIT_STEP);
        assert(theron_v1_native_main_init_step(&tail_source,&upload_state,&host->bus,
          &host->cpu,&eighth_cycles)==THERON_MAIN_INIT_RETURN &&
          host->cpu.pc==0x40dc && host->cpu.sp==0xff);
        host->bus.mpr[5]=0x70; host->bus.mpr[6]=0x6d;
        upload_state=(TheronV1NativeMainInit){.active=true,.target=0xdb5f,.saved_mpr=0x69};
        host->cpu=(TheronV1ColdCpu){.pc=0xdb6f,.sp=0xf9,.p=0};
        const uint8_t scan_frame[]={0x27,0x46,0x69,0xdb,0x40};
        for(unsigned i=0;i<sizeof scan_frame;i++)
          assert(theron_v1_scene_cold_bus_write(&host->bus,(uint16_t)(0x21fbu+i),scan_frame[i]));
        host->cpu=(TheronV1ColdCpu){.pc=0xdb6f,.sp=0xf9,.p=0,.a=1,.x=0};
        assert(theron_v1_scene_cold_bus_write(&host->bus,0x21fc,0));
        assert(theron_v1_native_main_init_step(&tail_source,&upload_state,&host->bus,
          &host->cpu,&eighth_cycles)==THERON_MAIN_INIT_INVALID);
        assert(theron_v1_scene_cold_bus_write(&host->bus,0x21fc,0x46));
        for(unsigned i=0;i<3;i++)
          assert(theron_v1_native_main_init_step(&tail_source,&upload_state,&host->bus,
            &host->cpu,&eighth_cycles)==THERON_MAIN_INIT_STEP);
        assert(host->cpu.pc==0xdb75);
        /* A slot reaching zero enters the two distinct inline calls.
         * Project the original track bytes, including the offset table. */
        project(&host->bus,t2,n2,false,false,0x6d,0xdb9b,4,6);
        project(&host->bus,t2,n2,false,false,0x70,0xb9a3,10,5);
        project(&host->bus,t2,n2,false,false,0x68,0x5983,32,2);
        assert(theron_v1_native_main_init_step(&tail_source,&upload_state,&host->bus,
          &host->cpu,&eighth_cycles)==THERON_MAIN_INIT_STEP && host->cpu.pc==0xdb77);
        for(unsigned i=0;i<5;i++)
          assert(theron_v1_native_main_init_step(&tail_source,&upload_state,&host->bus,
            &host->cpu,&eighth_cycles)==THERON_MAIN_INIT_STEP);
        assert(host->cpu.pc==0xb9a3);
        project(&host->bus,t2,n2,false,false,0x70,0xb9ad,28,5);
        project(&host->bus,t2,n2,false,false,0x70,0xb946,28,5);
        project(&host->bus,t2,n2,false,false,0x68,0x48a0,1,2);
        project(&host->bus,t2,n2,false,false,0x70,0xb9c9,21,5);
        project(&host->bus,t2,n2,false,false,0x70,0xb962,65,5);
        project(&host->bus,t2,n2,false,false,0x70,0xb92c,26,5);
        project(&host->bus,t2,n2,false,false,0x68,0x48a0,4,2);
        project(&host->bus,t2,n2,false,false,0x70,0xba24,44,5);
        project(&host->bus,t2,n2,false,false,0x70,0xba14,16,5);
        project(&host->bus,t2,n2,false,false,0x70,0xba50,56,5);
        project(&host->bus,t2,n2,false,false,0x70,0xba88,69,5);
        project(&host->bus,t2,n2,false,false,0x70,0xb9de,42,5);
        project(&host->bus,t2,n2,false,false,0x70,0xba08,12,5);
        project(&host->bus,t2,n2,false,false,0x68,0x59a5,22,2);
        /* Follow both real descriptor calls through the row and pixel
         * routines, including pointer restoration. Block transfers are
         * separately clocked by the timed owner. */
        unsigned upload_loop_steps=0,transfers=0,call_count=0,pixel_count=0;
        while(host->cpu.pc!=0xdb92u && upload_loop_steps++<1000000u) {
          uint16_t pc=host->cpu.pc;
          if(pc==0xb9a3u || pc==0xba08u) {
            uint16_t src=pc==0xb9a3u?0x20a7u:0x2f09u;
            uint16_t dst=pc==0xb9a3u?0x2f09u:0x20a7u;
            for(unsigned j=0;j<21;j++) {
              uint8_t v;
              assert(theron_v1_scene_cold_bus_read(&host->bus,(uint16_t)(src+j),&v));
              assert(theron_v1_scene_cold_bus_write(&host->bus,(uint16_t)(dst+j),v));
            }
            if(pc==0xb9a3u) ++call_count;
            host->cpu.pc+=7; ++transfers;
          } else if(pc==0xb97bu || pc==0xb98fu || pc==0xb9d5u) {
            assert(theron_v1_native_main_init_us_upload_row_owns(&host->bus,&host->cpu));
            uint16_t src=pc==0xb98fu?0x20b4u:0x20aau;
            uint16_t dst=pc==0xb98fu?0x20aau:0x20b4u;
            for(unsigned j=0;j<2;j++) {
              uint8_t v;
              assert(theron_v1_scene_cold_bus_read(&host->bus,(uint16_t)(src+j),&v));
              assert(theron_v1_scene_cold_bus_write(&host->bus,(uint16_t)(dst+j),v));
            }
            host->cpu.pc+=7; ++transfers;
          } else if(pc==0xba3fu || pc==0xba48u || pc==0xba76u || pc==0xba7fu) {
            assert(theron_v1_native_main_init_us_upload_pixel_owns(&host->bus,&host->cpu));
            host->cpu.pc+=7; ++transfers; /* VDC transfer */
          } else {
            if(pc==0xba24u) {
              uint8_t sp=host->cpu.sp;
              assert(theron_v1_scene_cold_bus_write(&host->bus,
                (uint16_t)(0x2100u|(uint8_t)(sp+1u)),0xde));
              assert(!theron_v1_native_main_init_us_upload_pixel_owns(&host->bus,&host->cpu));
              assert(theron_v1_scene_cold_bus_write(&host->bus,
                (uint16_t)(0x2100u|(uint8_t)(sp+1u)),0xdd));
              ++pixel_count;
            }
            if(pc==0x5983u) {
              uint8_t sp=host->cpu.sp;
              assert(theron_v1_scene_cold_bus_write(&host->bus,
                (uint16_t)(0x2100u|(uint8_t)(sp+1u)),0xad));
              assert(theron_v1_native_main_init_step(&tail_source,&upload_state,&host->bus,
                &host->cpu,&eighth_cycles)==THERON_MAIN_INIT_INVALID);
              assert(theron_v1_scene_cold_bus_write(&host->bus,
                (uint16_t)(0x2100u|(uint8_t)(sp+1u)),0xac));
            }
            int r=theron_v1_native_main_init_step(&tail_source,&upload_state,&host->bus,
              &host->cpu,&eighth_cycles);
            if(r!=THERON_MAIN_INIT_STEP) fprintf(stderr,"upload fail pc=%04x sp=%02x step=%u\n",
              pc,host->cpu.sp,upload_loop_steps);
            assert(r==THERON_MAIN_INIT_STEP);
          }
        }
        assert(host->cpu.pc==0xdb92u && host->cpu.x==0u && call_count==2u &&
          pixel_count>=2u && transfers>0u);
        assert(theron_v1_native_main_init_step(&tail_source,&upload_state,&host->bus,
          &host->cpu,&eighth_cycles)==THERON_MAIN_INIT_STEP &&
          host->cpu.pc==0xdb93u && host->cpu.x==1u);

        /* $40A2 invokes the $6A:$C29A inline copy. Follow the real
         * $4540 helper until it returns to the overlapping $C29E opcode.
         * The helper leaves its $457D return frame for the caller. */
        /* Check both authenticated callers for every remaining slot.
         * Corrupt the caller return and the saved slot independently. */
        for(unsigned slot=1;slot<4;slot++) {
          host->cpu=(TheronV1ColdCpu){.pc=0xdb75u,.sp=0xf9u,.p=2u,.x=(uint8_t)slot};
          unsigned guard=0;
          while(host->cpu.pc!=0xb9a3u && guard++<20u)
            assert(theron_v1_native_main_init_step(&tail_source,&upload_state,&host->bus,
              &host->cpu,&eighth_cycles)==THERON_MAIN_INIT_STEP);
          assert(host->cpu.pc==0xb9a3u);
          for(unsigned caller=0;caller<2;caller++) {
            host->cpu.pc=0xb9aau; /* Completed TIA. */
            assert(theron_v1_native_main_init_step(&tail_source,&upload_state,&host->bus,
              &host->cpu,&eighth_cycles)==THERON_MAIN_INIT_STEP && host->cpu.pc==0x5983u);
            uint8_t sp=host->cpu.sp;
            uint16_t retlo=(uint16_t)(0x2100u|(uint8_t)(sp+3u));
            uint16_t savedslot=(uint16_t)(0x2100u|(uint8_t)(sp+5u));
            uint8_t ret=(uint8_t)(caller?0x8bu:0x83u);
            assert(theron_v1_scene_cold_bus_write(&host->bus,retlo,(uint8_t)(ret+1u)));
            assert(theron_v1_native_main_init_step(&tail_source,&upload_state,&host->bus,
              &host->cpu,&eighth_cycles)==THERON_MAIN_INIT_INVALID);
            assert(theron_v1_scene_cold_bus_write(&host->bus,retlo,ret));
            assert(theron_v1_scene_cold_bus_write(&host->bus,savedslot,(uint8_t)((slot+1u)%4u)));
            assert(theron_v1_native_main_init_step(&tail_source,&upload_state,&host->bus,
              &host->cpu,&eighth_cycles)==THERON_MAIN_INIT_INVALID);
            assert(theron_v1_scene_cold_bus_write(&host->bus,savedslot,(uint8_t)slot));
            guard=0;
            while(host->cpu.pc!=0xb9c9u && guard++<100u)
              assert(theron_v1_native_main_init_step(&tail_source,&upload_state,&host->bus,
                &host->cpu,&eighth_cycles)==THERON_MAIN_INIT_STEP);
            assert(host->cpu.pc==0xb9c9u);
            uint8_t first,second,lo,hi;
            assert(theron_v1_scene_cold_bus_read(&host->bus,0xdb86u,&first) &&
              theron_v1_scene_cold_bus_read(&host->bus,0xdb8eu,&second) &&
              first==slot*6u && second==first &&
              theron_v1_scene_cold_bus_read(&host->bus,0x2001u,&lo) &&
              theron_v1_scene_cold_bus_read(&host->bus,0x2002u,&hi) &&
              lo==ret && hi==0xdbu);
            if(!caller) {
              /* The intervening row/pixel return is covered by slot 0. */
              host->cpu.sp=(uint8_t)(host->cpu.sp+2u);
              host->cpu.pc=0xdb89u;
              assert(theron_v1_native_main_init_step(&tail_source,&upload_state,&host->bus,
                &host->cpu,&eighth_cycles)==THERON_MAIN_INIT_STEP && host->cpu.pc==0xb9a3u);
            } else host->cpu.sp=(uint8_t)(host->cpu.sp+3u);
          }
        }

        project(&host->bus,t2,n2,false,false,0x6a,0xc29a,6,6);
        project(&host->bus,t2,n2,false,false,0x68,0x4540,62,2);
        project(&host->bus,t2,n2,false,false,0x6a,0xc29e,40,6);
        project(&host->bus,t2,n2,false,false,0x68,0x457e,39,2);
        project(&host->bus,t2,n2,false,false,0x6a,0xc2c6,22,6);
        project(&host->bus,t2,n2,false,false,0x68,0x5b62,56,2);
        project(&host->bus,t2,n2,false,false,0x68,0x5bc8,29,2);
        project(&host->bus,t2,n2,false,false,0x68,0x58c8,30,2);
        project(&host->bus,t2,n2,false,false,0x68,0x45e3,77,2);
        host->bus.mpr[6]=0x6a;
        const uint8_t inline_frame[]={0x27,0x46,0x69,0xa6,0x40};
        for(unsigned i=0;i<sizeof inline_frame;i++)
          assert(theron_v1_scene_cold_bus_write(&host->bus,(uint16_t)(0x21fbu+i),inline_frame[i]));
        assert(theron_v1_scene_cold_bus_write(&host->bus,0x20d6,0));
        assert(theron_v1_scene_cold_bus_write(&host->bus,0x20da,2));
        assert(theron_v1_scene_cold_bus_write(&host->bus,0x2dfa,0));
        assert(theron_v1_scene_cold_bus_write(&host->bus,0x20bb,0x31));
        assert(theron_v1_scene_cold_bus_write(&host->bus,0x20ba,0x42));
        TheronV1NativeMainInit inline_state={.active=true,.target=0xc29a,.saved_mpr=0x69};
        host->cpu=(TheronV1ColdCpu){.pc=0xc29a,.sp=0xfa,.p=3,.a=0x55,.y=0x66};
        assert(theron_v1_scene_cold_bus_write(&host->bus,0x21fe,0xb3));
        assert(theron_v1_native_main_init_step(&tail_source,&inline_state,&host->bus,
          &host->cpu,&eighth_cycles)==THERON_MAIN_INIT_INVALID);
        assert(theron_v1_scene_cold_bus_write(&host->bus,0x21fe,0xa6));
        unsigned inline_steps=0;
        while(host->cpu.pc!=0xc29eu && inline_steps++<100u) {
          if(host->cpu.pc==0x4562u) {
            assert(theron_v1_scene_cold_bus_write(&host->bus,0x20d6,0xfd));
            assert(theron_v1_native_main_init_step(&tail_source,&inline_state,&host->bus,
              &host->cpu,&eighth_cycles)==THERON_MAIN_INIT_INVALID);
            assert(theron_v1_scene_cold_bus_write(&host->bus,0x20d6,0));
          }
          uint16_t ipc=host->cpu.pc;
          int ir=theron_v1_native_main_init_step(&tail_source,&inline_state,&host->bus,
            &host->cpu,&eighth_cycles);
          if(ir!=THERON_MAIN_INIT_STEP) fprintf(stderr,"inline failure pc=%04x sp=%02x p=%02x a=%02x y=%02x\n",ipc,host->cpu.sp,host->cpu.p,host->cpu.a,host->cpu.y);
          assert(ir==THERON_MAIN_INIT_STEP);
        }
        assert(host->cpu.pc==0xc29e && host->cpu.sp==0xf8 &&
          host->cpu.a==0x55 && host->cpu.y==0x66);
        uint8_t inline_byte;
        assert(theron_v1_scene_cold_bus_read(&host->bus,0x2300,&inline_byte) && inline_byte==0x42);
        assert(theron_v1_scene_cold_bus_read(&host->bus,0x2301,&inline_byte) && inline_byte==0x31);
        assert(theron_v1_scene_cold_bus_read(&host->bus,0x2302,&inline_byte) && inline_byte==2);
        assert(theron_v1_scene_cold_bus_read(&host->bus,0x21f9,&inline_byte) && inline_byte==0x7d);
        assert(theron_v1_scene_cold_bus_read(&host->bus,0x21fa,&inline_byte) && inline_byte==0x45);
        /* The negative index skips the row loop. The saved $457D return
         * enters the reverse helper, which restores the scratch pair. */
        /* Two rows, with both paired slots marked empty. */
        /* $5B8F computes Y=4*A+X. The two rows use X=1,0,
         * and the paired calls use A=1,0. */
        const uint8_t slot_offsets[]={5,1,4,0};
        for(unsigned i=0;i<sizeof slot_offsets;i++) {
          assert(theron_v1_scene_cold_bus_write(&host->bus,(uint16_t)(0x2c0cu+slot_offsets[i]),0xff));
          assert(theron_v1_scene_cold_bus_write(&host->bus,(uint16_t)(0x2c84u+slot_offsets[i]),0xff));
        }
        unsigned slot_calls=0,query_calls=0;
        inline_steps=0;
        while(host->cpu.pc!=0x4628u && inline_steps++<1000u) {
          if(host->cpu.pc==0x5b62u) ++slot_calls;
          if(host->cpu.pc==0x5b64u) ++slot_calls;
          if(host->cpu.pc==0xc2c6u) ++query_calls;

          if(host->cpu.pc==0x5b76u) {
            TheronV1ColdCpu saved=host->cpu;
            host->cpu.p&=(uint8_t)~2u;
            assert(theron_v1_native_main_init_step(&tail_source,&inline_state,&host->bus,
              &host->cpu,&eighth_cycles)==THERON_MAIN_INIT_STEP && host->cpu.pc==0x5b7eu);
            host->cpu=saved;
          }
          assert(theron_v1_native_main_init_step(&tail_source,&inline_state,&host->bus,
            &host->cpu,&eighth_cycles)==THERON_MAIN_INIT_STEP);
        }
        assert(host->cpu.pc==0x4628 && host->cpu.sp==0xfc);
        assert(slot_calls==6 && query_calls==4);
        assert(theron_v1_scene_cold_bus_read(&host->bus,0x20bb,&inline_byte) && inline_byte==0x31);
        assert(theron_v1_scene_cold_bus_read(&host->bus,0x20ba,&inline_byte) && inline_byte==0x42);
        assert(theron_v1_scene_cold_bus_read(&host->bus,0x20d6,&inline_byte) && inline_byte==0);
        for(unsigned i=0;i<4;i++)
          assert(theron_v1_native_main_init_step(&tail_source,&inline_state,&host->bus,
            &host->cpu,&eighth_cycles)==THERON_MAIN_INIT_STEP);
        assert(theron_v1_native_main_init_step(&tail_source,&inline_state,&host->bus,
          &host->cpu,&eighth_cycles)==THERON_MAIN_INIT_RETURN &&
          host->cpu.pc==0x40a7 && host->cpu.sp==0xff && host->bus.mpr[6]==0x69);

        /* Nonempty paired slots follow the real $5BE6 wrapper and its
         * $53F1/$5436 helpers. Exercise each slot independently. */
        project(&host->bus,t2,n2,false,false,0x68,0x5be6,29,2);
        project(&host->bus,t2,n2,false,false,0x68,0x5c72,3,2);
        project(&host->bus,t2,n2,false,false,0x68,0x53f1,69,2);
        project(&host->bus,t2,n2,false,false,0x68,0x5436,43,2);
        project(&host->bus,t2,n2,false,false,0x68,0x5111,7,2);
        project(&host->bus,t2,n2,false,false,0x68,0x44ed,10,2);
        project(&host->bus,t2,n2,false,false,0x75,0x7a00,0x600,3);
        host->bus.mpr[6]=0x6a;
        project(&host->bus,t2,n2,false,false,0x68,0x5c02,0x73,2);
        project(&host->bus,t2,n2,false,false,0x68,0x528c,0x80,2);
        project(&host->bus,t2,n2,false,false,0x68,0x5147,55,2);
        project(&host->bus,t2,n2,false,false,0x68,0x51ca,10,2);
        project(&host->bus,t2,n2,false,false,0x68,0x59bb,0x8a,2);
        project(&host->bus,t2,n2,false,false,0x74,0x69b7,0x50,3);
        project(&host->bus,t2,n2,false,false,0x6b,0x771c,0x100,3);
        project(&host->bus,t2,n2,false,false,0x74,0x759a,1,3);
        for(unsigned second=0;second<2;second++) {
          const uint8_t frame[]={0xaf,0xc2,0x7d,0x45,0x27,0x46,0x69,0xa6,0x40};
          for(unsigned i=0;i<sizeof frame;i++)
            assert(theron_v1_scene_cold_bus_write(&host->bus,(uint16_t)(0x2100u|(uint8_t)(0xf9u+i)),frame[i]));
          assert(theron_v1_scene_cold_bus_write(&host->bus,0x2c11,second?0xff:0));
          assert(theron_v1_scene_cold_bus_write(&host->bus,0x2c89,second?0x1c:0xff));
          assert(theron_v1_scene_cold_bus_write(&host->bus,0x2000,0x68));
          inline_state=(TheronV1NativeMainInit){.active=true,.target=0xc29a,.saved_mpr=0x69};
          host->cpu=(TheronV1ColdCpu){.pc=0x5b62,.sp=0xf8,.x=1};
          unsigned visits=0,steps=0;
          while(host->cpu.pc!=0x5b88u && host->cpu.pc!=0x5c21u && steps++<200u) {
            uint16_t pc=host->cpu.pc;
            if(pc==0x53f1u) {
              ++visits;
              uint8_t sp=host->cpu.sp;
              uint16_t lo=(uint16_t)(0x2100u|(uint8_t)(sp+1u));
              uint8_t original,opcode;
              assert(theron_v1_scene_cold_bus_read(&host->bus,lo,&original));
              assert(theron_v1_scene_cold_bus_write(&host->bus,lo,(uint8_t)(original+1u)));
              assert(theron_v1_native_main_init_step(&tail_source,&inline_state,&host->bus,
                &host->cpu,&eighth_cycles)==THERON_MAIN_INIT_INVALID);
              assert(theron_v1_scene_cold_bus_write(&host->bus,lo,original));
              assert(theron_v1_scene_cold_bus_read(&host->bus,0x53f1u,&opcode));
              assert(theron_v1_scene_cold_bus_write(&host->bus,0x53f1u,(uint8_t)(opcode^1u)));
              assert(theron_v1_native_main_init_step(&tail_source,&inline_state,&host->bus,
                &host->cpu,&eighth_cycles)==THERON_MAIN_INIT_INVALID);
              assert(theron_v1_scene_cold_bus_write(&host->bus,0x53f1u,opcode));
            }
            assert(theron_v1_native_main_init_step(&tail_source,&inline_state,&host->bus,
              &host->cpu,&eighth_cycles)==THERON_MAIN_INIT_STEP);
            if(pc==0x5b7eu || pc==0x53f1u || pc==0x5bd4u || pc==0x5b82u || pc==0x5b85u)
              assert(eighth_cycles==7u);
            if(pc==0x44edu) assert(eighth_cycles==3u);
          }
          if(!second) assert(host->cpu.pc==0x5b88u && visits==2u);
          else {
            assert(host->cpu.pc==0x5c21u && visits==1u);
            /* Exercise each distinct type-specific JSR with the live
             * wrapper frame, using the authenticated helper and product code. */
            TheronV1ColdCpu wrapper=host->cpu;
            uint8_t saved_map=host->bus.mpr[3], saved_value;
            assert(theron_v1_scene_cold_bus_read(&host->bus,0x208a,&saved_value));
            const uint16_t sites[]={0x5c02,0x5c25,0x5c3f,0x5c6b};
            const uint8_t values[]={4,0x0e,8,0xfa};
            for(unsigned k=0;k<4;k++) {
              host->cpu=wrapper; host->cpu.pc=sites[k]; host->cpu.a=values[k];
              host->bus.mpr[3]=saved_map;
              if(k==0u) {
                /* Cursor $0022 selects the authenticated high-bit byte at
                 * bank $74:$759A and exercises the mapper restore. */
                assert(theron_v1_scene_cold_bus_write(&host->bus,0x2036,0x22));
                assert(theron_v1_scene_cold_bus_write(&host->bus,0x2037,0));
              }
              unsigned count=0,products=0;
              uint16_t done=(uint16_t)(sites[k]+3u);
              while(host->cpu.pc!=done && count++<5000u) {
                if(host->cpu.pc==0x59bbu) {
                  ++products;
                  uint16_t lo=(uint16_t)(0x2100u|(uint8_t)(host->cpu.sp+1u));
                  uint8_t old;
                  assert(theron_v1_scene_cold_bus_read(&host->bus,lo,&old));
                  assert(theron_v1_scene_cold_bus_write(&host->bus,lo,(uint8_t)(old^1u)));
                  assert(theron_v1_native_main_init_step(&tail_source,&inline_state,&host->bus,
                    &host->cpu,&eighth_cycles)==THERON_MAIN_INIT_INVALID);
                  assert(theron_v1_scene_cold_bus_write(&host->bus,lo,old));
                }
                assert(theron_v1_native_main_init_step(&tail_source,&inline_state,&host->bus,
                  &host->cpu,&eighth_cycles)==THERON_MAIN_INIT_STEP);
              }
              assert(host->cpu.pc==done && products==1u);
              if(k==0u) {
                unsigned mapper_path=0;
                uint8_t restored_map=0;
                while(host->cpu.pc!=0x5b81u && count++<10000u) {
                  if(host->cpu.pc==0x5c0au) ++mapper_path;
                  uint16_t pc=host->cpu.pc;
                  if(pc==0x5c07u) restored_map=host->bus.mpr[3];
                  if(pc==0x5c1eu) assert(host->bus.mpr[3]==restored_map);
                  assert(theron_v1_native_main_init_step(&tail_source,&inline_state,&host->bus,
                    &host->cpu,&eighth_cycles)==THERON_MAIN_INIT_STEP);
                }
                assert(host->cpu.pc==0x5b81u);
                assert(mapper_path==1u);
              }
            }
            host->cpu=wrapper; host->bus.mpr[3]=saved_map;
            assert(theron_v1_scene_cold_bus_write(&host->bus,0x208a,saved_value));
            unsigned type_steps=0;
            while(host->cpu.pc!=0x5b81u && type_steps++<5000u)
              assert(theron_v1_native_main_init_step(&tail_source,&inline_state,&host->bus,
                &host->cpu,&eighth_cycles)==THERON_MAIN_INIT_STEP);
            assert(host->cpu.pc==0x5b81u);
          }
        }

        /* The remaining decoder branches call three distinct packed readers.
         * The cursor selects authentic Track 02 table bytes for each type. */
        project(&host->bus,t2,n2,false,false,0x68,0x525e,0x2a,2);
        project(&host->bus,t2,n2,false,false,0x74,0x6000,0x2000,3);
        project(&host->bus,t2,n2,false,false,0x75,0x6000,0x2000,3);
        const uint8_t types[]={9,10,5,6,8};
        const uint16_t helpers[]={0x525e,0x5267,0x5267,0x5267,0x526f};
        for(unsigned k=0;k<sizeof types;k++) {
          const uint8_t frame[]={0xd6,0x5b,0xe8,0x5b,0x80,0x5b,1,0xaf,0xc2,
            0x7d,0x45,0x27,0x46,0x69,0xa6,0x40};
          for(unsigned i=0;i<sizeof frame;i++)
            assert(theron_v1_scene_cold_bus_write(&host->bus,(uint16_t)(0x21e1u+i),frame[i]));
          assert(theron_v1_scene_cold_bus_write(&host->bus,0x2036,0x22));
          assert(theron_v1_scene_cold_bus_write(&host->bus,0x2037,(uint8_t)(types[k]<<2)));
          assert(theron_v1_scene_cold_bus_write(&host->bus,0x2000,0x68));
          host->bus.mpr[3]=0x74; host->bus.mpr[6]=0x6a;
          inline_state=(TheronV1NativeMainInit){.active=true,.target=0xc29a,.saved_mpr=0x69};
          host->cpu=(TheronV1ColdCpu){.pc=0x53f1,.sp=0xe0};
          unsigned steps=0,helper_calls=0;
          uint8_t expected=0;
          while(host->cpu.pc!=0x5bd7u && steps++<5000u) {
            uint16_t pc=host->cpu.pc;
            if(pc==(uint16_t)(helpers[k]+5u)) {
              uint8_t raw=host->cpu.a;
              uint8_t part=types[k]==9?(uint8_t)((raw>>1)&3u):(uint8_t)(raw&0x7fu);
              expected=(uint8_t)(part+(types[k]==9?1u:types[k]==10?0x7fu:
                types[k]==5?0x17u:types[k]==6?0x45u:2u));
            }
            if(pc==helpers[k]) {
              ++helper_calls;
              uint16_t addr=(uint16_t)(0x2100u|(uint8_t)(host->cpu.sp+1u));
              uint8_t old;
              assert(theron_v1_scene_cold_bus_read(&host->bus,addr,&old));
              assert(theron_v1_scene_cold_bus_write(&host->bus,addr,(uint8_t)(old^1u)));
              assert(theron_v1_native_main_init_step(&tail_source,&inline_state,&host->bus,
                &host->cpu,&eighth_cycles)==THERON_MAIN_INIT_INVALID);
              assert(theron_v1_scene_cold_bus_write(&host->bus,addr,old));
            }
            assert(theron_v1_native_main_init_step(&tail_source,&inline_state,&host->bus,
              &host->cpu,&eighth_cycles)==THERON_MAIN_INIT_STEP);
            if(pc==helpers[k]) assert(eighth_cycles==2u);
          }
          assert(host->cpu.pc==0x5bd7u && host->cpu.a==expected && helper_calls==1u);
        }

        /* The inline copier's reverse trampoline returns to the outer
         * $45E3 wrapper, with the direct $407A frame still live. */
        project(&host->bus,t2,n2,false,false,0x68,0x4540,101,2);
        project(&host->bus,t2,n2,false,false,0x68,0x45e3,77,2);
        project(&host->bus,t2,n2,false,false,0x68,0x407a,5,2);
        assert(theron_v1_native_game_timed_bind(&game,timed,count_irq,&main_samples,3));
        game.scene_tile_helper=helper;
        game.scene_init_source=tail_source;
        game.scene_init_active=true;
        game.scene_init_subphase=7;
        game.scene_init_nested_sp=0xfa;
        game.scene_init=(TheronV1NativeMainInit){.active=true,.target=0xd5c7,.saved_mpr=0x69};
        host->bus.mpr[6]=0x6e;
        const uint8_t direct_frame[]={0x27,0x46,0x69,0x7e,0x40};
        for(unsigned i=0;i<sizeof direct_frame;i++)
          assert(theron_v1_scene_cold_bus_write(&host->bus,(uint16_t)(0x21fbu+i),direct_frame[i]));
        host->cpu=(TheronV1ColdCpu){.pc=0x45a4,.sp=0xfa,.p=3};
        uint16_t direct_vector=0;
        assert(theron_v1_native_game_timed_step(&game,THERON_CPU_CLOCK_HIGH,UINT64_MAX,
            &direct_vector)==THERON_NATIVE_GAME_TIMED_STEP);
        assert(host->cpu.pc==0x4628 && host->cpu.sp==0xfc && game.scene_init_subphase==0);
        for(unsigned i=0;i<5;i++)
          assert(theron_v1_native_main_init_step(&tail_source,&game.scene_init,&host->bus,
            &host->cpu,&eighth_cycles)!=THERON_MAIN_INIT_INVALID);
        assert(host->cpu.pc==0x407f && host->cpu.sp==0xff && host->bus.mpr[6]==0x69);

        /* The $D73B distance path reaches the same index child with a
         * nested pair frame, distinct from the $C141 index owner. */
        for(unsigned bank=0x68;bank<=0x6e;bank++)
          project(&host->bus,t2,n2,false,false,bank,0x4000,8192,2);
        host->bus.mpr[2]=0x68; host->bus.mpr[3]=0x74;
        host->bus.mpr[4]=0x79; host->bus.mpr[5]=0x70; host->bus.mpr[6]=0x6e;
        const uint8_t nested_pair[]={0x6b,0x52,0x23,0x54,0xd6,0x5b,0xe8,0x5b,
          0x80,0x5b,0,0x9b,0xd7,0,0x7d,0x45,0x27,0x46,0x6e,0xfa,0xdc};
        for(unsigned i=0;i<sizeof nested_pair;i++)
          assert(theron_v1_scene_cold_bus_write(&host->bus,(uint16_t)(0x21dbu+i),nested_pair[i]));
        host->cpu=(TheronV1ColdCpu){.pc=0x51ca,.sp=0xda,.p=1,.a=6};
        TheronV1NativeMainInit nested_state={.active=true,.inner=true,.target=0xd73b,
          .next_pc=0xdcfb,.saved_mpr=0x69,.inner_saved_mpr=0x6e};
        assert(theron_v1_native_main_init_step(&tail_source,&nested_state,&host->bus,
          &host->cpu,&eighth_cycles)==THERON_MAIN_INIT_STEP);
        assert(host->cpu.pc==0x51cb && host->cpu.sp==0xd9 && eighth_cycles==3);
        assert(theron_v1_scene_cold_bus_write(&host->bus,0x21e6,0));
        TheronV1ColdCpu rejected_cpu={.pc=0x51ca,.sp=0xda,.p=1,.a=6};
        assert(theron_v1_native_main_init_step(&tail_source,&nested_state,&host->bus,
          &rejected_cpu,&eighth_cycles)==THERON_MAIN_INIT_INVALID);
        assert(theron_v1_scene_cold_bus_write(&host->bus,0x21e6,0x9b));

        /* The paired type dispatcher retains the nested bank byte. */
        const uint8_t distance_type[]={0x80,0x5b,0,0x9b,0xd7,0,0x7d,0x45,
          0x27,0x46,0x6e,0xfa,0xdc};
        for(unsigned i=0;i<sizeof distance_type;i++)
          assert(theron_v1_scene_cold_bus_write(&host->bus,(uint16_t)(0x21e3u+i),distance_type[i]));
        host->cpu=(TheronV1ColdCpu){.pc=0x5c21,.sp=0xe2,.p=1,.a=0x35};
        assert(theron_v1_native_main_init_step(&tail_source,&nested_state,&host->bus,
          &host->cpu,&eighth_cycles)==THERON_MAIN_INIT_STEP);
        assert(host->cpu.pc==0x5c23 && eighth_cycles==2);
        assert(theron_v1_scene_cold_bus_write(&host->bus,0x21e6,1));
        rejected_cpu=(TheronV1ColdCpu){.pc=0x5c21,.sp=0xe2,.p=1,.a=0x35};
        assert(theron_v1_native_main_init_step(&tail_source,&nested_state,&host->bus,
          &rejected_cpu,&eighth_cycles)==THERON_MAIN_INIT_INVALID);
        assert(theron_v1_scene_cold_bus_write(&host->bus,0x21e6,0x9b));

        /* The nested rectangle wrapper shares the tile trampoline address.
         * Its restore must remain owned by main init. */
        const uint8_t rectangle_return[]={0x27,0x46,0x6e,0xfa,0xdc};
        for(unsigned i=0;i<sizeof rectangle_return;i++)
          assert(theron_v1_scene_cold_bus_write(&host->bus,(uint16_t)(0x21ebu+i),rectangle_return[i]));
        host->cpu=(TheronV1ColdCpu){.pc=0x4597,.sp=0xea,.p=1,.a=0xf8};
        assert(theron_v1_native_game_timed_bind(&game,timed,count_irq,&main_samples,0));
        game.scene_tile_helper=helper;
        game.scene_init_source=tail_source;
        game.scene_init_active=true;
        game.scene_init=(TheronV1NativeMainInit){.active=true,.inner=true,.target=0xd73b,
          .next_pc=0xdcfb,.saved_mpr=0x69,.inner_saved_mpr=0x6e};
        uint16_t rectangle_vector=0;
        assert(theron_v1_native_game_timed_step(&game,THERON_CPU_CLOCK_HIGH,UINT64_MAX,
          &rectangle_vector)==THERON_NATIVE_GAME_TIMED_STEP);
        assert(host->cpu.pc==0x4599 && game.scene_init_subphase==0);

        /* The rectangle continuation calls the shared divider with a
         * different bank and return frame. */
        const uint8_t divide_frame[]={0,0x27,0x46,0x6d,0x9b,0xcd,0,0x7d,0x45,
          0x97,0xd3,0x27,0x46,0x69,0x02,0x41};
        for(unsigned i=0;i<sizeof divide_frame;i++)
          assert(theron_v1_scene_cold_bus_write(&host->bus,(uint16_t)(0x21f0u+i),divide_frame[i]));
        host->cpu=(TheronV1ColdCpu){.pc=0xdd02,.sp=0xef,.p=1,.x=0x4c};
        TheronV1NativeMainInit divide_state={.active=true,.inner=true,.target=0xdcdb,
          .next_pc=0xcd9c,.saved_mpr=0x69,.inner_saved_mpr=0x6d};
        assert(theron_v1_native_main_init_step(&tail_source,&divide_state,&host->bus,
          &host->cpu,&eighth_cycles)==THERON_MAIN_INIT_STEP && host->cpu.pc==0x5abf);
        assert(theron_v1_scene_cold_bus_write(&host->bus,0x2011,0));
        assert(theron_v1_scene_cold_bus_write(&host->bus,0x2012,0));
        for(unsigned i=0;i<10 && host->cpu.pc!=0xdd05;i++)
          assert(theron_v1_native_main_init_step(&tail_source,&divide_state,&host->bus,
            &host->cpu,&eighth_cycles)==THERON_MAIN_INIT_STEP);
        assert(host->cpu.pc==0xdd05 && host->cpu.sp==0xef);
        host->cpu=(TheronV1ColdCpu){.pc=0x5ac9,.sp=0xed,.p=1,.x=0x4c};
        assert(theron_v1_native_main_init_step(&tail_source,&divide_state,&host->bus,
          &host->cpu,&eighth_cycles)==THERON_MAIN_INIT_STEP && host->cpu.pc==0x5acb);
        uint8_t divisor_count=0;
        assert(theron_v1_scene_cold_bus_read(&host->bus,0x20c4,&divisor_count) && divisor_count==0x4c);
        assert(theron_v1_scene_cold_bus_write(&host->bus,0x200d,0x4c));
        host->cpu=(TheronV1ColdCpu){.pc=0x5b0c,.sp=0xed,.p=1};
        assert(theron_v1_native_main_init_step(&tail_source,&divide_state,&host->bus,
          &host->cpu,&eighth_cycles)==THERON_MAIN_INIT_STEP && host->cpu.pc==0x5b0e &&
          host->cpu.x==0x4c);
        assert(theron_v1_native_main_init_step(&tail_source,&divide_state,&host->bus,
          &host->cpu,&eighth_cycles)==THERON_MAIN_INIT_STEP && host->cpu.pc==0xdd05 &&
          host->cpu.sp==0xef);
        host->cpu=(TheronV1ColdCpu){.pc=0xdd07,.sp=0xef,.p=1};
        assert(theron_v1_native_main_init_step(&tail_source,&divide_state,&host->bus,
          &host->cpu,&eighth_cycles)==THERON_MAIN_INIT_STEP && host->cpu.pc==0xdd08 &&
          host->cpu.sp==0xf0);
        assert(theron_v1_native_main_init_step(&tail_source,&divide_state,&host->bus,
          &host->cpu,&eighth_cycles)==THERON_MAIN_INIT_STEP && host->cpu.pc==0xdd09 &&
          host->cpu.sp==0xf0);

        /* The rectangle reaches the shared clip body with its own
         *  return chain and restored X. */
        const uint8_t clip_frame[]={0x27,0x46,0x6d,0x9b,0xcd,0,0x7d,0x45,
          0x97,0xd3,0x27,0x46,0x69,0x02,0x41};
        for(unsigned i=0;i<sizeof clip_frame;i++)
          assert(theron_v1_scene_cold_bus_write(&host->bus,(uint16_t)(0x21f1u+i),clip_frame[i]));
        host->cpu=(TheronV1ColdCpu){.pc=0xdd09,.sp=0xf0,.p=2,.x=0};
        assert(theron_v1_native_main_init_step(&tail_source,&divide_state,&host->bus,
          &host->cpu,&eighth_cycles)==THERON_MAIN_INIT_STEP && host->cpu.pc==0xdd0b);
        assert(theron_v1_native_main_init_step(&tail_source,&divide_state,&host->bus,
          &host->cpu,&eighth_cycles)==THERON_MAIN_INIT_STEP && host->cpu.pc==0xdd0d);
        assert(theron_v1_scene_cold_bus_write(&host->bus,0x21f1,0));
        TheronV1ColdCpu bad_clip={.pc=0xdd09,.sp=0xf0,.p=2};
        assert(theron_v1_native_main_init_step(&tail_source,&divide_state,&host->bus,
          &bad_clip,&eighth_cycles)==THERON_MAIN_INIT_INVALID);
        assert(theron_v1_scene_cold_bus_write(&host->bus,0x21f1,0x27));

        /* The rectangle clip can skip the far call and return through
         * its original wrapper. */
        for(unsigned i=0;i<4;i++)
          assert(theron_v1_scene_cold_bus_write(&host->bus,(uint16_t)(0x2988u+i),0));
        assert(theron_v1_scene_cold_bus_write(&host->bus,0x2990,0));
        assert(theron_v1_scene_cold_bus_write(&host->bus,0x2994,0));
        assert(theron_v1_scene_cold_bus_write(&host->bus,0x298c,0));
        host->cpu=(TheronV1ColdCpu){.pc=0xdd47,.sp=0xf0,.p=0,.x=0};
        assert(theron_v1_scene_cold_bus_write(&host->bus,0x2970,0));
        for(unsigned i=0;i<20 && host->cpu.pc!=0x4628;i++)
          assert(theron_v1_native_main_init_step(&tail_source,&divide_state,&host->bus,
            &host->cpu,&eighth_cycles)==THERON_MAIN_INIT_STEP);
        assert(host->cpu.pc==0x4628 && host->cpu.sp==0xf2);

        /* The $D75E far call must remain with main init at $D2CA. */
        for(unsigned bank=0x68;bank<=0x6e;bank++)
          project(&host->bus,t2,n2,false,false,bank,0x4000,8192,2);
        host->bus.mpr[2]=0x68; host->bus.mpr[3]=0x74;
        host->bus.mpr[4]=0x79; host->bus.mpr[5]=0x70; host->bus.mpr[6]=0x6e;
        const uint8_t distance_frame[]={0x6e,0x7d,0x45,0x27,0x46,0x6e,0xfa,0xdc,
            0,0x27,0x46,0x69,0xc6,0x40};
        for(unsigned i=0;i<sizeof distance_frame;i++)
          assert(theron_v1_scene_cold_bus_write(&host->bus,(uint16_t)(0x21e8u+i),distance_frame[i]));
        host->cpu=(TheronV1ColdCpu){.pc=0xd75e,.sp=0xe7,.p=0};
        assert(theron_v1_native_game_timed_bind(&game,timed,count_irq,&main_samples,0));
        game.scene_init_source=tail_source;
        game.scene_init_active=true;
        game.scene_init=(TheronV1NativeMainInit){.active=true,.inner=true,.target=0xd73b,
          .next_pc=0xdcfb,.saved_mpr=0x69,.inner_saved_mpr=0x6e};
        uint16_t distance_vector=0;
        for(unsigned i=0;i<100 && host->cpu.pc!=0xd2cau;i++)
          assert(theron_v1_native_game_timed_step(&game,THERON_CPU_CLOCK_HIGH,UINT64_MAX,
            &distance_vector)==THERON_NATIVE_GAME_TIMED_STEP);
        assert(host->cpu.pc==0xd2cau && host->cpu.sp==0xe2 &&
          game.scene_init.target==0xd2ca && game.scene_init.inner && !game.scene_main_waiting);

        /* The live  product is owned by the nested extent initializer.
         * Its caller must not yield to the main-loop waiting state. */
        for(unsigned bank=0x68;bank<=0x6e;bank++)
          project(&host->bus,t2,n2,false,false,bank,0x4000,8192,2);
        host->bus.mpr[2]=0x68; host->bus.mpr[3]=0x74;
        host->bus.mpr[4]=0x79; host->bus.mpr[5]=0x70; host->bus.mpr[6]=0x6a;
        const uint8_t product_frame[]={0xee,0xd9,0,0x8b,0xd9,0x7d,0x45,0xfb,
            0xda,0x7d,0x45,0xf0,0xdb,0,0x27,0x46,0x6e,0x67,0xdc,0x27,0x46,0x69,0xc6,0x40};
        for(unsigned i=0;i<sizeof product_frame;i++)
          assert(theron_v1_scene_cold_bus_write(&host->bus,(uint16_t)(0x21e8u+i),product_frame[i]));
        host->cpu=(TheronV1ColdCpu){.pc=0xd9ec,.sp=0xe9,.p=0};
        assert(theron_v1_native_game_timed_bind(&game,timed,count_irq,&main_samples,0));
        game.scene_init_source=tail_source;
        game.scene_init_active=true;
        game.scene_init=(TheronV1NativeMainInit){.active=true,.inner=true,.target=0xdbe8,
          .next_pc=0xdc68,.saved_mpr=0x69,.inner_saved_mpr=0x6e};
        assert(theron_v1_native_game_timed_step(&game,THERON_CPU_CLOCK_HIGH,UINT64_MAX,
            &direct_vector)==THERON_NATIVE_GAME_TIMED_STEP);
        assert(host->cpu.pc==0x59bb && host->cpu.sp==0xe7 &&
            game.scene_init_subphase==9 && !game.scene_main_waiting);
        for(unsigned i=0;i<2000 && host->cpu.pc!=0xd9ef;i++)
          assert(theron_v1_native_game_timed_step(&game,THERON_CPU_CLOCK_HIGH,UINT64_MAX,
            &direct_vector)==THERON_NATIVE_GAME_TIMED_STEP);
        assert(host->cpu.pc==0xd9ef && host->cpu.sp==0xe9 && game.scene_init_subphase==9);
        for(unsigned i=0;i<100 && host->cpu.pc!=0xd9f6;i++)
          assert(theron_v1_native_game_timed_step(&game,THERON_CPU_CLOCK_HIGH,UINT64_MAX,
            &direct_vector)==THERON_NATIVE_GAME_TIMED_STEP);
        assert(host->cpu.pc==0xd9f6 && host->cpu.sp==0xe9 && !game.scene_tii.active);
        /* Establish the direct-page and extent-table test inputs before
         * continuing this synthetic unit-test entry into the authentic code. */
        for(unsigned a=0x200d;a<=0x2013;a++)
          assert(theron_v1_scene_cold_bus_write(&host->bus,(uint16_t)a,0));
        assert(theron_v1_scene_cold_bus_write(&host->bus,0x2980,0x19));
        assert(theron_v1_scene_cold_bus_write(&host->bus,0x2984,0));
        for(unsigned i=0;i<100 && host->cpu.pc!=0x5abfu;i++)
          assert(theron_v1_native_game_timed_step(&game,THERON_CPU_CLOCK_HIGH,UINT64_MAX,
            &direct_vector)==THERON_NATIVE_GAME_TIMED_STEP);
        assert(host->cpu.pc==0x5abf && host->cpu.sp==0xe8);
        /* The alternate source BSR returns through $D9A1 instead of $D98B. */
        assert(theron_v1_scene_cold_bus_write(&host->bus,0x21eb,0xa1));
        TheronV1ColdCpu alternate=host->cpu;
        assert(theron_v1_native_main_init_step(&tail_source,&game.scene_init,&host->bus,
          &alternate,&eighth_cycles)==THERON_MAIN_INIT_STEP);
        assert(alternate.pc==0x5ac1 && eighth_cycles==4u);
        assert(theron_v1_scene_cold_bus_write(&host->bus,0x21eb,0x8b));
        /* Reject a corrupt live return frame before executing the divider. */
        uint8_t saved;
        assert(theron_v1_scene_cold_bus_read(&host->bus,0x21e9,&saved));
        assert(theron_v1_scene_cold_bus_write(&host->bus,0x21e9,(uint8_t)(saved^1u)));
        assert(theron_v1_native_main_init_step(&tail_source,&game.scene_init,&host->bus,
          &host->cpu,&eighth_cycles)==THERON_MAIN_INIT_INVALID);
        assert(theron_v1_scene_cold_bus_write(&host->bus,0x21e9,saved));
        host->bus.mpr[4]^=1u;
        assert(theron_v1_native_main_init_step(&tail_source,&game.scene_init,&host->bus,
          &host->cpu,&eighth_cycles)==THERON_MAIN_INIT_INVALID);
        host->bus.mpr[4]^=1u;
        for(unsigned i=0;i<5000 && host->cpu.pc!=0xda04u;i++)
          assert(theron_v1_native_game_timed_step(&game,THERON_CPU_CLOCK_HIGH,UINT64_MAX,
            &direct_vector)==THERON_NATIVE_GAME_TIMED_STEP);
        assert(host->cpu.pc==0xda04u && host->cpu.sp==0xea && game.scene_init_subphase==9);
        /* Third extent uses the original $D9A8 calculation. */
        for(unsigned addr=0x2998;addr<=0x29a4;addr++)
          assert(theron_v1_scene_cold_bus_write(&host->bus,(uint16_t)addr,0));
        host->cpu=(TheronV1ColdCpu){.pc=0xd9a8,.sp=0xec};
        for(unsigned i=0;i<32 && host->cpu.pc!=0xd9cf;i++)
          assert(theron_v1_native_main_init_step(&tail_source,&game.scene_init,&host->bus,
            &host->cpu,&eighth_cycles)==THERON_MAIN_INIT_STEP);
        assert(host->cpu.pc==0xd9cf && host->cpu.sp==0xec);
        uint8_t third_opcode;
        assert(theron_v1_scene_cold_bus_read(&host->bus,0xd9a8,&third_opcode));
        assert(theron_v1_scene_cold_bus_write(&host->bus,0xd9a8,(uint8_t)(third_opcode^1u)));
        host->cpu.pc=0xd9a8;
        assert(theron_v1_native_main_init_step(&tail_source,&game.scene_init,&host->bus,
          &host->cpu,&eighth_cycles)==THERON_MAIN_INIT_INVALID);
        assert(theron_v1_scene_cold_bus_write(&host->bus,0xd9a8,third_opcode));
        host->cpu.pc=0xd9c8u;
        assert(theron_v1_native_main_init_step(&tail_source,&game.scene_init,&host->bus,
          &host->cpu,&eighth_cycles)==THERON_MAIN_INIT_STEP);
        assert(host->cpu.pc==0xd9d7u && host->cpu.sp==0xeau && eighth_cycles==8u);
        assert(theron_v1_native_main_init_step(&tail_source,&game.scene_init,&host->bus,
          &host->cpu,&eighth_cycles)==THERON_MAIN_INIT_STEP);
        assert(host->cpu.pc==0xd9d8u && eighth_cycles==2u);
        /* The third extent's far trampoline retains the enclosing frame. */
        assert(theron_v1_scene_cold_bus_write(&host->bus,0x2000,0x68));
        host->cpu=(TheronV1ColdCpu){.pc=0xd9cf,.sp=0xec,.a=4};
        game.scene_init.external_resume_pc=0;
        for(unsigned i=0;i<100 && host->cpu.pc!=0x4e31u;i++)
          assert(theron_v1_native_main_init_step(&tail_source,&game.scene_init,&host->bus,
            &host->cpu,&eighth_cycles)==THERON_MAIN_INIT_STEP);
        assert(host->cpu.pc==0x4e31u && host->bus.mpr[6]==0x6au &&
          game.scene_init.target==0x4e31u && game.scene_init.external_resume_pc==0xd9d2u);
        for(unsigned i=0;i<40 && host->cpu.pc!=0x4e42u;i++)
          assert(theron_v1_native_main_init_step(&tail_source,&game.scene_init,&host->bus,
            &host->cpu,&eighth_cycles)==THERON_MAIN_INIT_STEP);
        assert(host->cpu.pc==0x4e42u && host->bus.mpr[6]==0x69u && host->cpu.sp==0xe7u);
        for(unsigned i=0;i<10 && host->cpu.pc!=0x4ea3u;i++)
          assert(theron_v1_native_main_init_step(&tail_source,&game.scene_init,&host->bus,
            &host->cpu,&eighth_cycles)==THERON_MAIN_INIT_STEP);
        assert(host->cpu.pc==0x4ea3u && host->cpu.sp==0xe7u);
        project(&host->bus,t2,n2,false,false,0x70,0xbacd,48,5);
        for(unsigned i=0;i<5 && host->cpu.pc!=0xbacdu;i++)
          assert(theron_v1_native_main_init_step(&tail_source,&game.scene_init,&host->bus,
            &host->cpu,&eighth_cycles)==THERON_MAIN_INIT_STEP);
        assert(host->cpu.pc==0xbacdu && host->cpu.sp==0xe5u);
        assert(theron_v1_native_game_timed_step(&game,THERON_CPU_CLOCK_HIGH,UINT64_MAX,
          &direct_vector)==THERON_NATIVE_GAME_TIMED_STEP);
        assert(game.scene_tii.active && game.scene_tii.src==0x20a7u &&
          game.scene_tii.dst==0x2f09u && game.scene_tii.len==21u);
        /* The following inline descriptor retains the $4EAB return and
         * $4627 outer frame. Check the real source and reject a corrupt call. */
        for(unsigned i=0;i<1000 && game.scene_tii.active;i++)
          assert(theron_v1_native_game_timed_step(&game,THERON_CPU_CLOCK_HIGH,UINT64_MAX,
            &direct_vector)==THERON_NATIVE_GAME_TIMED_STEP);
        assert(!game.scene_tii.active && host->cpu.pc==0xbad4u);
        for(unsigned i=0;i<2;i++)
          assert(theron_v1_native_main_init_step(&tail_source,&game.scene_init,&host->bus,
            &host->cpu,&eighth_cycles)==THERON_MAIN_INIT_STEP);
        assert(host->cpu.pc==0x5983u && host->cpu.sp==0xe3u);
        uint8_t call_lo;
        assert(theron_v1_scene_cold_bus_read(&host->bus,0x21e4,&call_lo));
        assert(call_lo==0xd8u);
        assert(theron_v1_scene_cold_bus_write(&host->bus,0x21e4,(uint8_t)(call_lo^1u)));
        assert(theron_v1_native_main_init_step(&tail_source,&game.scene_init,&host->bus,
          &host->cpu,&eighth_cycles)==THERON_MAIN_INIT_INVALID);
        assert(theron_v1_scene_cold_bus_write(&host->bus,0x21e4,call_lo));
        for(unsigned i=0;i<32 && host->cpu.pc!=0xbad9u;i++)
          assert(theron_v1_native_main_init_step(&tail_source,&game.scene_init,&host->bus,
            &host->cpu,&eighth_cycles)==THERON_MAIN_INIT_STEP);
        assert(host->cpu.pc==0xbad9u && host->cpu.sp==0xe5u);
        /* The extent's descriptor is read through the restored $4EAB
         * pointer. The rectangle call retains the outer extent frame. */
        host->bus.mpr[6]^=1u;
        assert(theron_v1_native_main_init_step(&tail_source,&game.scene_init,&host->bus,
          &host->cpu,&eighth_cycles)==THERON_MAIN_INIT_INVALID);
        host->bus.mpr[6]^=1u;
        assert(theron_v1_scene_cold_bus_write(&host->bus,0x21e8,0));
        assert(theron_v1_native_main_init_step(&tail_source,&game.scene_init,&host->bus,
          &host->cpu,&eighth_cycles)==THERON_MAIN_INIT_INVALID);
        assert(theron_v1_scene_cold_bus_write(&host->bus,0x21e8,0x27));
        for(unsigned i=0;i<32 && host->cpu.pc!=0xb946u;i++)
          assert(theron_v1_native_main_init_step(&tail_source,&game.scene_init,&host->bus,
            &host->cpu,&eighth_cycles)==THERON_MAIN_INIT_STEP);
        assert(host->cpu.pc==0xb946u && host->cpu.sp==0xe2u);
        project(&host->bus,t2,n2,false,false,0x70,0xbaf7,90,5);
        for(unsigned i=0;i<32 && host->cpu.pc!=0xbaf7u;i++)
          assert(theron_v1_native_main_init_step(&tail_source,&game.scene_init,&host->bus,
            &host->cpu,&eighth_cycles)==THERON_MAIN_INIT_STEP);
        assert(host->cpu.pc==0xbaf7u && host->cpu.sp==0xe4u);
        assert(theron_v1_native_main_init_step(&tail_source,&game.scene_init,&host->bus,
          &host->cpu,&eighth_cycles)==THERON_MAIN_INIT_STEP);
        assert(host->cpu.pc==0xbaf9u);
        /* Force the unequal coordinate branch through the $BB08
         * return, retaining the extent frame. */
        assert(theron_v1_scene_cold_bus_write(&host->bus,0x20af,2));
        assert(theron_v1_scene_cold_bus_write(&host->bus,0x20b1,1));
        for(unsigned i=0;i<32 && host->cpu.pc!=0xbb42u;i++)
          assert(theron_v1_native_main_init_step(&tail_source,&game.scene_init,&host->bus,
            &host->cpu,&eighth_cycles)==THERON_MAIN_INIT_STEP);
        assert(host->cpu.pc==0xbb42u && host->cpu.sp==0xe2u);
        assert(theron_v1_native_main_init_step(&tail_source,&game.scene_init,&host->bus,
          &host->cpu,&eighth_cycles)==THERON_MAIN_INIT_STEP);
        assert(host->cpu.pc==0xbb44u);
        project(&host->bus,t2,n2,false,false,0x70,0xb92c,120,5);
        for(unsigned i=0;i<8 && host->cpu.pc!=0xb962u;i++)
          assert(theron_v1_native_main_init_step(&tail_source,&game.scene_init,&host->bus,
            &host->cpu,&eighth_cycles)==THERON_MAIN_INIT_STEP);
        assert(host->cpu.pc==0xb962u && host->cpu.sp==0xe0u);
        assert(theron_v1_scene_cold_bus_write(&host->bus,0x21e1,0));
        assert(theron_v1_native_main_init_step(&tail_source,&game.scene_init,&host->bus,
          &host->cpu,&eighth_cycles)==THERON_MAIN_INIT_INVALID);
        assert(theron_v1_scene_cold_bus_write(&host->bus,0x21e1,0x4a));
        assert(theron_v1_native_main_init_step(&tail_source,&game.scene_init,&host->bus,
          &host->cpu,&eighth_cycles)==THERON_MAIN_INIT_STEP);
        assert(host->cpu.pc==0xb964u);
        /* The row RTS resumes $BB4B with the $BB08 segment frame. */
        project(&host->bus,t2,n2,false,false,0x70,0xbb4b,36,5);
        TheronV1ColdCpu postrow=host->cpu;
        postrow.pc=0xbb4bu; postrow.sp=0xe2u;
        assert(theron_v1_native_main_init_step(&tail_source,&game.scene_init,&host->bus,
          &postrow,&eighth_cycles)==THERON_MAIN_INIT_STEP);
        assert(postrow.pc==0xbb4du);
        for(unsigned i=0;i<8 && postrow.pc!=0xbb68u;i++)
          assert(theron_v1_native_main_init_step(&tail_source,&game.scene_init,&host->bus,
            &postrow,&eighth_cycles)==THERON_MAIN_INIT_STEP);
        assert(postrow.pc==0xbb68u && postrow.sp==0xe0u);
        assert(theron_v1_startup_bb68_owns(&host->bus,&postrow));
        /* The vertical polygon resumes after the horizontal BSR pops. */
        TheronV1ColdCpu vertical=postrow;
        vertical.pc=0xbb09u; vertical.sp=0xe4u;
        assert(theron_v1_native_main_init_step(&tail_source,&game.scene_init,&host->bus,
          &vertical,&eighth_cycles)==THERON_MAIN_INIT_STEP);
        assert(vertical.pc==0xbb0bu);
        assert(theron_v1_scene_cold_bus_write(&host->bus,0x21e8,0));
        assert(theron_v1_native_main_init_step(&tail_source,&game.scene_init,&host->bus,
          &vertical,&eighth_cycles)==THERON_MAIN_INIT_INVALID);
        assert(theron_v1_scene_cold_bus_write(&host->bus,0x21e8,0x27));
        project(&host->bus,t2,n2,false,false,0x70,0xbc09,55,5);
        assert(theron_v1_scene_cold_bus_write(&host->bus,0x21e1,0xea));
        assert(theron_v1_scene_cold_bus_write(&host->bus,0x21e2,0xbb));
        assert(theron_v1_scene_cold_bus_write(&host->bus,0x21e3,0x24));
        assert(theron_v1_scene_cold_bus_write(&host->bus,0x21e4,0xbb));
        TheronV1ColdCpu writer={.pc=0xbc09,.sp=0xe0};
        assert(theron_v1_startup_bc09_owns(&host->bus,&writer));
        assert(theron_v1_scene_cold_bus_write(&host->bus,0x21e1,0));
        assert(!theron_v1_startup_bc09_owns(&host->bus,&writer));
        /* The vertical helper's JSR adds two bytes to the $BC09 frame. */
        project(&host->bus,t2,n2,false,false,0x70,0xba88,69,5);
        assert(theron_v1_scene_cold_bus_write(&host->bus,0x21df,0x2a));
        assert(theron_v1_scene_cold_bus_write(&host->bus,0x21e0,0xbc));
        assert(theron_v1_scene_cold_bus_write(&host->bus,0x21e1,0xea));
        TheronV1ColdCpu helper={.pc=0xba88,.sp=0xde,.p=0x90};
        assert(theron_v1_startup_bc09_owns(&host->bus,&helper));
        assert(theron_v1_native_scene_main_step(&main_gate,&host->bus,
          &helper,&eighth_cycles)==THERON_NATIVE_MAIN_STEP);
        assert(helper.pc==0xba8au && eighth_cycles==4u);
        /* A plausible return word alone cannot establish the helper frame. */
        TheronV1ColdCpu wrong_helper={.pc=0xba88,.sp=0xdf,.p=0x90};
        assert(theron_v1_scene_cold_bus_write(&host->bus,0x21e0,0x2a));
        assert(theron_v1_scene_cold_bus_write(&host->bus,0x21e1,0xbc));
        assert(!theron_v1_startup_bc09_owns(&host->bus,&wrong_helper));
        assert(theron_v1_scene_cold_bus_write(&host->bus,0x21e0,0xbc));
        assert(theron_v1_scene_cold_bus_write(&host->bus,0x21e1,0xea));
        assert(theron_v1_scene_cold_bus_write(&host->bus,0x21df,0x29));
        assert(!theron_v1_startup_bc09_owns(&host->bus,&helper));
        assert(theron_v1_scene_cold_bus_write(&host->bus,0x21df,0x2a));


        /* $BBFB calls the coordinate increment directly. */
        project(&host->bus,t2,n2,false,false,0x70,0xb92c,14,5);
        assert(theron_v1_scene_cold_bus_write(&host->bus,0x21e1,0xfd));
        assert(theron_v1_scene_cold_bus_write(&host->bus,0x21e2,0xbb));
        TheronV1ColdCpu increment={.pc=0xb92c,.sp=0xe0,.p=1};
        assert(theron_v1_startup_4e44_row_owns(&host->bus,&increment));
        assert(theron_v1_startup_4e44_row_step(&host->bus,&increment,&eighth_cycles));
        assert(increment.pc==0xb92eu && eighth_cycles==4u);
        assert(theron_v1_scene_cold_bus_write(&host->bus,0x21e1,0xfc));
        assert(!theron_v1_startup_4e44_row_owns(&host->bus,&increment));
        /* The terminator copies the live buffer before dispatching. */
        project(&host->bus,t2,n2,false,false,0x70,0xbb37,10,5);
        assert(theron_v1_scene_cold_bus_write(&host->bus,0x4eac,0x2b));
        assert(theron_v1_scene_cold_bus_write(&host->bus,0x4ead,0x31));
        TheronV1ColdCpu end={.pc=0xbb37,.sp=0xe5,.p=3,.y=0x0e};
        TheronV1NativeLoadedTia copy={0};
        assert(theron_v1_startup_bb37_owns(&host->bus,&end));
        assert(theron_v1_startup_bb37_tii(&copy,&host->bus,&end,3));
        assert(copy.src==0x2f09 && copy.dst==0x20a7 && copy.len==21 && copy.mode==3);
        end.pc=0xbb3e;
        assert(theron_v1_startup_bb37_step(&host->bus,&end,&eighth_cycles));
        assert(end.pc==0xbb3f && end.a==0x0e);
        assert(theron_v1_startup_bb37_step(&host->bus,&end,&eighth_cycles));
        assert(end.pc==0x59a5);
        assert(theron_v1_scene_cold_bus_write(&host->bus,0x21e8,0));
        end.pc=0xbb37;
        assert(!theron_v1_startup_bb37_owns(&host->bus,&end));
        assert(theron_v1_scene_cold_bus_write(&host->bus,0x21e8,0x27));

        /* The polygon dispatcher consumes the two saved coordinates. */
        TheronV1ColdCpu dispatch={.pc=0x59a5,.sp=0xe5,.p=1,.a=0x0e,.y=0x0e};
        assert(theron_v1_startup_bb37_dispatch_owns(&host->bus,&dispatch));
        assert(theron_v1_scene_cold_bus_write(&host->bus,0x21e8,0));
        assert(!theron_v1_startup_bb37_dispatch_owns(&host->bus,&dispatch));
        assert(theron_v1_scene_cold_bus_write(&host->bus,0x21e8,0x27));

        /* The next inline record belongs to the same extent frame. */
        host->bus.mpr[3]=0x74; host->bus.mpr[4]=0x79;
        project(&host->bus,t2,n2,false,false,0x68,0x4eb8,16,2);
        assert(theron_v1_scene_cold_bus_write(&host->bus,0x2003,0xb9));
        assert(theron_v1_scene_cold_bus_write(&host->bus,0x2004,0x4e));
        TheronV1ColdCpu record={.pc=0x4eb9,.sp=0xe7,.p=2};
        assert(theron_v1_startup_4eb9_owns(&host->bus,&record));
        assert(theron_v1_startup_4eb9_step(&host->bus,&record,&eighth_cycles));
        assert(record.pc==0x4ebbu && eighth_cycles==4u);
        host->bus.mpr[4]=0x78;
        assert(!theron_v1_startup_4eb9_owns(&host->bus,&record));
        host->bus.mpr[4]=0x79;

        project(&host->bus,t2,n2,false,false,0x68,0x4f16,29,2);
        assert(theron_v1_scene_cold_bus_write(&host->bus,0x21e6,0xc7));
        assert(theron_v1_scene_cold_bus_write(&host->bus,0x21e7,0x4e));
        TheronV1ColdCpu setup={.pc=0x4f16,.sp=0xe5,.p=0,.x=0x34,.a=0x19};
        assert(theron_v1_startup_4f16_owns(&host->bus,&setup));
        assert(theron_v1_startup_4f16_step(&host->bus,&setup,&eighth_cycles));
        assert(setup.pc==0x4f19 && eighth_cycles==5u);
        assert(theron_v1_scene_cold_bus_write(&host->bus,0x21e6,0xc6));
        assert(!theron_v1_startup_4f16_owns(&host->bus,&setup));
        assert(theron_v1_scene_cold_bus_write(&host->bus,0x21e6,0xc7));
        project(&host->bus,t2,n2,false,false,0x68,0x4f30,11,2);
        project(&host->bus,t2,n2,false,false,0x68,0x48ae,7,2);
        project(&host->bus,t2,n2,false,false,0x68,0x4501,10,2);
        TheronV1ColdCpu map_call={.pc=0x4f30,.sp=0xe5,.p=0};
        assert(theron_v1_startup_4f30_owns(&host->bus,&map_call));
        assert(theron_v1_startup_4f30_step(&host->bus,&map_call,&eighth_cycles));
        assert(map_call.pc==0x48ae && map_call.sp==0xe3);
        project(&host->bus,t2,n2,false,false,0x68,0x4f40,1,2);
        TheronV1ColdCpu extent_return={.pc=0x4f40,.sp=0xe5,.p=0x12};
        assert(theron_v1_startup_4f30_owns(&host->bus,&extent_return));
        assert(theron_v1_startup_4f30_step(&host->bus,&extent_return,&eighth_cycles));
        assert(extent_return.pc==0x4ec8 && extent_return.sp==0xe7 && eighth_cycles==7u);
        project(&host->bus,t2,n2,false,false,0x68,0x4ec8,14,2);
        assert(theron_v1_startup_4f30_owns(&host->bus,&extent_return));
        assert(theron_v1_startup_4f30_step(&host->bus,&extent_return,&eighth_cycles));
        assert(extent_return.pc==0x4eca && extent_return.x==0x3a && eighth_cycles==2u);
        project(&host->bus,t2,n2,false,false,0x68,0x4ed6,12,2);
        project(&host->bus,t2,n2,false,false,0x68,0x4eff,15,2);
        assert(theron_v1_scene_cold_bus_write(&host->bus,0x2d8c,0));
        assert(theron_v1_scene_cold_bus_write(&host->bus,0x2d8b,0));
        extent_return.pc=0x4ed6;
        for(unsigned i=0;i<5;i++)
          assert(theron_v1_startup_4f30_step(&host->bus,&extent_return,&eighth_cycles));
        assert(extent_return.pc==0x4eff && extent_return.sp==0xe5);
        assert(theron_v1_scene_cold_bus_write(&host->bus,0x21e6,0xe0));
        assert(!theron_v1_startup_4f30_owns(&host->bus,&extent_return));
        assert(theron_v1_scene_cold_bus_write(&host->bus,0x21e6,0xe1));
        for(unsigned i=0;i<6;i++)
          assert(theron_v1_startup_4f30_step(&host->bus,&extent_return,&eighth_cycles));
        assert(extent_return.pc==0x48ae && extent_return.sp==0xe3);
        assert(theron_v1_startup_4f30_owns(&host->bus,&extent_return));
        assert(theron_v1_scene_cold_bus_write(&host->bus,0x21e6,0xe0));
        assert(!theron_v1_startup_4f30_owns(&host->bus,&extent_return));
        assert(theron_v1_scene_cold_bus_write(&host->bus,0x21e6,0xe1));
        assert(theron_v1_scene_cold_bus_write(&host->bus,0x2000,0x68));
        for(unsigned i=0;i<11;i++)
          assert(theron_v1_startup_4f30_step(&host->bus,&extent_return,&eighth_cycles));
        assert(extent_return.pc==0xb9a3 && extent_return.sp==0xe3);
        project(&host->bus,t2,n2,false,false,0x70,0xb9a3,12,5);
        assert(theron_v1_startup_4e44_bitmap_owns(&host->bus,&extent_return));
        assert(theron_v1_scene_cold_bus_write(&host->bus,0x21e4,0x0c));
        assert(!theron_v1_startup_4e44_bitmap_owns(&host->bus,&extent_return));
        assert(theron_v1_scene_cold_bus_write(&host->bus,0x21e4,0x0d));
        TheronV1NativeLoadedTia extent_copy={0};
        assert(theron_v1_startup_4e44_bitmap_begin(&extent_copy,&host->bus,&extent_return,3));
        project(&host->bus,t2,n2,false,false,0x68,0x4f13,3,2);
        TheronV1ColdCpu extent_post={.pc=0x4f13,.sp=0xe5,.p=0x12};
        assert(theron_v1_startup_4e44_post_step(&host->bus,&extent_post,&eighth_cycles));
        assert(extent_post.pc==0x4f15 && eighth_cycles==4u);
        assert(theron_v1_scene_cold_bus_write(&host->bus,0x21e6,0xe0));
        assert(!theron_v1_startup_4e44_post_owns(&host->bus,&extent_post));
        assert(theron_v1_scene_cold_bus_write(&host->bus,0x21e6,0xe1));
        assert(theron_v1_startup_4e44_post_step(&host->bus,&extent_post,&eighth_cycles));
        assert(extent_post.pc==0x4ee2 && extent_post.sp==0xe7 && eighth_cycles==7u);
        project(&host->bus,t2,n2,false,false,0x68,0x4ee2,29,2);
        assert(theron_v1_scene_cold_bus_write(&host->bus,0x2d8e,0));
        assert(theron_v1_scene_cold_bus_write(&host->bus,0x2d8d,0));
        extent_post.pc=0x4ee2;
        for(unsigned i=0;i<5;i++)
          assert(theron_v1_startup_4f30_step(&host->bus,&extent_post,&eighth_cycles));
        assert(extent_post.pc==0x4eff && extent_post.sp==0xe5);
        assert(theron_v1_scene_cold_bus_write(&host->bus,0x21e6,0xec));
        assert(!theron_v1_startup_4f30_owns(&host->bus,&extent_post));
        assert(theron_v1_scene_cold_bus_write(&host->bus,0x21e6,0xed));
        assert(theron_v1_startup_4f30_step(&host->bus,&extent_post,&eighth_cycles));
        assert(extent_post.pc==0x4f01);
        for(unsigned i=0;i<5;i++)
          assert(theron_v1_startup_4f30_step(&host->bus,&extent_post,&eighth_cycles));
        assert(extent_post.pc==0x48ae && extent_post.sp==0xe3);
        assert(theron_v1_startup_4f30_owns(&host->bus,&extent_post));
        /* The second pass falls through $4EFF after the BSR returns.
         * Its $4F0B JSR has no $4EED frame beneath it. */
        assert(theron_v1_scene_cold_bus_write(&host->bus,0x21e6,0x0d));
        assert(theron_v1_scene_cold_bus_write(&host->bus,0x21e7,0x4f));
        TheronV1ColdCpu direct={.pc=0x48ae,.sp=0xe5,.p=0x12};
        assert(theron_v1_startup_4f30_owns(&host->bus,&direct));
        assert(theron_v1_scene_cold_bus_write(&host->bus,0x21e6,0x0c));
        assert(!theron_v1_startup_4f30_owns(&host->bus,&direct));
        assert(theron_v1_scene_cold_bus_write(&host->bus,0x21e6,0x0d));
        for(unsigned i=0;i<11;i++)
          assert(theron_v1_startup_4f30_step(&host->bus,&direct,&eighth_cycles));
        assert(direct.pc==0xb9a3 && direct.sp==0xe5);
        assert(theron_v1_startup_4e44_bitmap_owns(&host->bus,&direct));
        TheronV1NativeLoadedTia direct_tia={0};
        assert(theron_v1_startup_4e44_bitmap_begin(&direct_tia,&host->bus,&direct,3));
        direct.pc=0xb9aa;
        assert(theron_v1_startup_4e44_bitmap_call(&host->bus,&direct,&eighth_cycles));
        assert(direct.pc==0x5983 && direct.sp==0xe3);
        assert(theron_v1_startup_4e44_inline_owns(&host->bus,&direct));
        assert(theron_v1_scene_cold_bus_write(&host->bus,0x21e6,0x0c));
        assert(!theron_v1_startup_4e44_inline_owns(&host->bus,&direct));
        assert(theron_v1_scene_cold_bus_write(&host->bus,0x21e6,0x0d));
        for(unsigned i=0;i<32 && direct.pc!=0xb9ad;i++)
          assert(theron_v1_startup_4e44_inline_step(&host->bus,&direct,&eighth_cycles));
        assert(direct.pc==0xb9ad && direct.sp==0xe5);
        project(&host->bus,t2,n2,false,false,0x70,0xba08,11,5);
        TheronV1ColdCpu direct_empty=direct; direct_empty.pc=0xba08;
        TheronV1NativeLoadedTia direct_reverse={0};
        assert(theron_v1_startup_extent_empty_tii(&direct_reverse,&host->bus,&direct_empty,3));
        direct_empty.pc=0xba0f;
        assert(theron_v1_startup_extent_empty_owns(&host->bus,&direct_empty));
        direct_empty.pc=0xba11;
        assert(theron_v1_startup_extent_empty_owns(&host->bus,&direct_empty));
        direct_empty.sp=0xe3;
        assert(!theron_v1_startup_extent_empty_owns(&host->bus,&direct_empty));
        direct_empty.sp=0xe5;
        assert(theron_v1_scene_cold_bus_write(&host->bus,0x2001,0x0c));
        assert(!theron_v1_startup_extent_empty_owns(&host->bus,&direct_empty));
        assert(theron_v1_scene_cold_bus_write(&host->bus,0x2001,0x0d));

        project(&host->bus,t2,n2,false,false,0x70,0xb9c9,21,5);
        project(&host->bus,t2,n2,false,false,0x70,0xb962,65,5);
        TheronV1ColdCpu direct_row=direct; direct_row.pc=0xb9c9;
        assert(theron_v1_startup_4e44_row_owns(&host->bus,&direct_row));
        assert(theron_v1_startup_4e44_row_step(&host->bus,&direct_row,&eighth_cycles));
        assert(direct_row.pc==0xb962 && direct_row.sp==0xe3);
        assert(theron_v1_startup_4e44_row_owns(&host->bus,&direct_row));
        assert(theron_v1_scene_cold_bus_write(&host->bus,0x21e4,0xc9));
        assert(!theron_v1_startup_4e44_row_owns(&host->bus,&direct_row));
        assert(theron_v1_scene_cold_bus_write(&host->bus,0x21e4,0xca));
        assert(theron_v1_startup_4e44_row_step(&host->bus,&direct_row,&eighth_cycles));
        assert(direct_row.pc==0xb964 && direct_row.sp==0xe3);
        TheronV1ColdCpu post_row=direct_row; post_row.pc=0xb93a;
        assert(theron_v1_scene_cold_bus_write(&host->bus,0x21e4,0xf0));
        assert(theron_v1_scene_cold_bus_write(&host->bus,0x21e5,0xb9));
        assert(theron_v1_startup_4e44_row_owns(&host->bus,&post_row));
        post_row.pc=0xb92c;
        assert(!theron_v1_startup_4e44_row_owns(&host->bus,&post_row));
        assert(theron_v1_scene_cold_bus_write(&host->bus,0x21e4,0x05));
        assert(theron_v1_scene_cold_bus_write(&host->bus,0x21e5,0xba));
        assert(theron_v1_startup_4e44_row_owns(&host->bus,&post_row));
        post_row.pc=0xb93a;
        assert(!theron_v1_startup_4e44_row_owns(&host->bus,&post_row));

        /* Restore the preceding nested call's return word for its fixture. */
        assert(theron_v1_scene_cold_bus_write(&host->bus,0x21e4,0x0d));
        assert(theron_v1_scene_cold_bus_write(&host->bus,0x21e5,0x4f));
        assert(theron_v1_scene_cold_bus_write(&host->bus,0x21e6,0xed));
        assert(theron_v1_scene_cold_bus_write(&host->bus,0x21e7,0x4e));


        TheronV1ColdCpu extent_inline=extent_return;
        extent_inline.pc=0xb9aa;
        assert(theron_v1_startup_4e44_bitmap_call(&host->bus,&extent_inline,&eighth_cycles));
        project(&host->bus,t2,n2,false,false,0x68,0x5983,33,2);
        assert(theron_v1_startup_4e44_inline_owns(&host->bus,&extent_inline));
        assert(theron_v1_scene_cold_bus_write(&host->bus,0x21e6,0xe0));
        assert(!theron_v1_startup_4e44_inline_owns(&host->bus,&extent_inline));
        assert(theron_v1_scene_cold_bus_write(&host->bus,0x21e6,0xe1));
        for(unsigned i=0;i<20 && extent_inline.pc!=0x5983+31;i++)
          assert(theron_v1_startup_4e44_inline_step(&host->bus,&extent_inline,&eighth_cycles));
        assert(extent_inline.pc==0x5983+31);
        assert(theron_v1_startup_4e44_inline_step(&host->bus,&extent_inline,&eighth_cycles));
        assert(extent_inline.pc==0xb9ad && theron_v1_startup_extent_bitmap_owns(&host->bus,&extent_inline));
        TheronV1ColdCpu extent_row=extent_inline; extent_row.pc=0xb9c9;
        project(&host->bus,t2,n2,false,false,0x70,0xb9c9,21,5);
        assert(theron_v1_startup_4e44_row_owns(&host->bus,&extent_row));
        assert(theron_v1_scene_cold_bus_write(&host->bus,0x21e6,0xe0));
        assert(!theron_v1_startup_4e44_row_owns(&host->bus,&extent_row));
        assert(theron_v1_scene_cold_bus_write(&host->bus,0x21e6,0xe1));
        assert(theron_v1_startup_4e44_row_step(&host->bus,&extent_row,&eighth_cycles));
        assert(extent_row.pc==0xb962 && extent_row.sp==0xe1 && eighth_cycles==8);
        project(&host->bus,t2,n2,false,false,0x70,0xba14,185,5);
        assert(theron_v1_scene_cold_bus_write(&host->bus,0x21e2,0xdd));
        assert(theron_v1_scene_cold_bus_write(&host->bus,0x21e3,0xb9));
        TheronV1ColdCpu extent_pixel=extent_row; extent_pixel.pc=0xba24;
        assert(theron_v1_native_main_init_us_upload_pixel_owns(&host->bus,&extent_pixel));
        assert(theron_v1_scene_cold_bus_write(&host->bus,0x21e2,0xdc));
        assert(!theron_v1_native_main_init_us_upload_pixel_owns(&host->bus,&extent_pixel));
        assert(theron_v1_scene_cold_bus_write(&host->bus,0x21e2,0xdd));
        project(&host->bus,t2,n2,false,false,0x70,0xb9de,42,5);
        project(&host->bus,t2,n2,false,false,0x70,0xba08,12,5);
        TheronV1NativeMainInit extent_frame={.active=true,.inner=true,
          .target=0x4e31,.next_pc=0xdc68,.external_resume_pc=0xd9d2,
          .saved_mpr=0x69,.inner_saved_mpr=0x6e};
        extent_pixel.pc=0xb9de; extent_pixel.sp=0xe3;
        assert(theron_v1_native_main_init_step(&tail_source,&extent_frame,&host->bus,
          &extent_pixel,&eighth_cycles)==THERON_MAIN_INIT_STEP && extent_pixel.pc==0xb9e0);
        assert(theron_v1_scene_cold_bus_write(&host->bus,0x21e6,0xe0));
        assert(theron_v1_native_main_init_step(&tail_source,&extent_frame,&host->bus,
          &extent_pixel,&eighth_cycles)==THERON_MAIN_INIT_INVALID);
        assert(theron_v1_scene_cold_bus_write(&host->bus,0x21e6,0xe1));
        project(&host->bus,t2,n2,false,false,0x70,0xba08,12,5);
        TheronV1ColdCpu extent_empty={.pc=0xba08,.sp=0xe3,.p=0x10};
        TheronV1NativeLoadedTia extent_reverse={0};
        assert(theron_v1_startup_extent_empty_tii(&extent_reverse,&host->bus,&extent_empty,3));
        assert(extent_reverse.src==0x2f09 && extent_reverse.dst==0x20a7);
        extent_empty.pc=0x59a5;
        assert(theron_v1_startup_bb37_dispatch_owns(&host->bus,&extent_empty));
        /* $59A5 updates $01/$03 before the final two pulls.
         * The saved $4EE1 frame remains authoritative. */
        assert(theron_v1_scene_cold_bus_write(&host->bus,0x2001,0x00));
        assert(theron_v1_scene_cold_bus_write(&host->bus,0x2002,0x4f));
        assert(theron_v1_scene_cold_bus_write(&host->bus,0x2003,0x13));
        assert(theron_v1_scene_cold_bus_write(&host->bus,0x2004,0x4f));
        extent_empty.pc=0x59b5; extent_empty.sp=0xe4;
        assert(theron_v1_startup_bb37_dispatch_owns(&host->bus,&extent_empty));
        assert(theron_v1_scene_cold_bus_write(&host->bus,0x21e6,0xe0));
        assert(!theron_v1_startup_bb37_dispatch_owns(&host->bus,&extent_empty));
        assert(theron_v1_scene_cold_bus_write(&host->bus,0x21e6,0xe1));
        extent_empty.pc=0x59a5; extent_empty.sp=0xe3;
        assert(theron_v1_scene_cold_bus_write(&host->bus,0x2001,0x0d));
        assert(theron_v1_scene_cold_bus_write(&host->bus,0x2002,0x4f));
        assert(theron_v1_scene_cold_bus_write(&host->bus,0x2003,0xad));
        assert(theron_v1_scene_cold_bus_write(&host->bus,0x2004,0xb9));

        assert(theron_v1_scene_cold_bus_write(&host->bus,0x21e6,0xe0));
        assert(!theron_v1_startup_bb37_dispatch_owns(&host->bus,&extent_empty));
        extent_empty.pc=0xba08;
        assert(!theron_v1_startup_extent_empty_owns(&host->bus,&extent_empty));

        assert(theron_v1_scene_cold_bus_write(&host->bus,0x21e6,0xe1));



        TheronV1ColdCpu extent_body=extent_inline;
        extent_body.pc=0xb9af;
        assert(theron_v1_startup_extent_bitmap_owns(&host->bus,&extent_body));
        extent_body.pc=0xb9dc;
        assert(theron_v1_startup_extent_bitmap_owns(&host->bus,&extent_body));

        assert(theron_v1_scene_cold_bus_write(&host->bus,0x21e6,0xe0));
        assert(!theron_v1_startup_extent_bitmap_owns(&host->bus,&extent_body));
        assert(theron_v1_scene_cold_bus_write(&host->bus,0x21e6,0xe1));
        extent_body.pc=0xb9ae;
        assert(!theron_v1_startup_extent_bitmap_owns(&host->bus,&extent_body));
        extent_body.pc=0xb946; extent_body.sp=0xe1;
        assert(theron_v1_scene_cold_bus_write(&host->bus,0x21e2,0xc8));
        assert(theron_v1_scene_cold_bus_write(&host->bus,0x21e3,0xb9));
        assert(theron_v1_startup_extent_bitmap_owns(&host->bus,&extent_body));
        assert(theron_v1_scene_cold_bus_write(&host->bus,0x21e2,0xc7));
        assert(!theron_v1_startup_extent_bitmap_owns(&host->bus,&extent_body));




        assert(theron_v1_scene_cold_bus_write(&host->bus,0x21e6,0xc6));
        extent_return.pc=0x4f40; extent_return.sp=0xe5;
        assert(!theron_v1_startup_4f30_owns(&host->bus,&extent_return));
        assert(theron_v1_scene_cold_bus_write(&host->bus,0x21e6,0xc7));
        project(&host->bus,t2,n2,false,false,0x70,0xb9a3,10,5);
        assert(theron_v1_scene_cold_bus_write(&host->bus,0x21e4,0x32));
        assert(theron_v1_scene_cold_bus_write(&host->bus,0x21e5,0x4f));
        TheronV1ColdCpu bitmap={.pc=0xb9a3,.sp=0xe3,.p=0};
        TheronV1NativeLoadedTia bitmap_copy={0};
        assert(theron_v1_startup_4e44_bitmap_begin(&bitmap_copy,&host->bus,&bitmap,3));
        assert(bitmap_copy.src==0x20a7 && bitmap_copy.dst==0x2f09 && bitmap_copy.len==21);
        assert(theron_v1_startup_4e44_bitmap_call(&host->bus,
          &(TheronV1ColdCpu){0},&eighth_cycles)==false);
        assert(theron_v1_scene_cold_bus_write(&host->bus,0x21e4,0x31));
        assert(!theron_v1_startup_4e44_bitmap_owns(&host->bus,&bitmap));
        assert(theron_v1_scene_cold_bus_write(&host->bus,0x21e4,0x32));
        project(&host->bus,t2,n2,false,false,0x70,0xb9ad,27,5);
        assert(theron_v1_scene_cold_bus_write(&host->bus,0x2001,0x32));
        assert(theron_v1_scene_cold_bus_write(&host->bus,0x2002,0x4f));
        assert(theron_v1_scene_cold_bus_write(&host->bus,0x2003,0xad));
        assert(theron_v1_scene_cold_bus_write(&host->bus,0x2004,0xb9));
        TheronV1ColdCpu selected={.pc=0xb9ad,.sp=0xe3,.p=0};
        assert(theron_v1_startup_extent_bitmap_owns(&host->bus,&selected));
        assert(theron_v1_scene_cold_bus_write(&host->bus,0x21e6,0xce));
        assert(theron_v1_startup_extent_bitmap_owns(&host->bus,&selected));
        assert(theron_v1_scene_cold_bus_write(&host->bus,0x21e6,0xd5));
        assert(theron_v1_startup_extent_bitmap_owns(&host->bus,&selected));
        assert(theron_v1_scene_cold_bus_write(&host->bus,0x21e6,0xc7));
        assert(theron_v1_scene_cold_bus_write(&host->bus,0x21e6,0xc6));
        assert(!theron_v1_startup_extent_bitmap_owns(&host->bus,&selected));
        assert(theron_v1_scene_cold_bus_write(&host->bus,0x21e6,0xc7));
        project(&host->bus,t2,n2,false,false,0x70,0xba08,12,5);
        assert(theron_v1_scene_cold_bus_write(&host->bus,0x2003,0xad));
        assert(theron_v1_scene_cold_bus_write(&host->bus,0x2004,0xb9));
        TheronV1ColdCpu empty={.pc=0xba08,.sp=0xe3,.p=0};
        TheronV1NativeLoadedTia reverse={0};
        assert(theron_v1_startup_extent_empty_tii(&reverse,&host->bus,&empty,3));
        assert(reverse.src==0x2f09 && reverse.dst==0x20a7 && reverse.len==21);
        assert(theron_v1_scene_cold_bus_write(&host->bus,0x21e6,0xce));
        assert(theron_v1_startup_extent_empty_owns(&host->bus,&empty));
        assert(theron_v1_scene_cold_bus_write(&host->bus,0x21e6,0xc7));
        assert(theron_v1_scene_cold_bus_write(&host->bus,0x21e6,0xc6));
        assert(!theron_v1_startup_extent_empty_owns(&host->bus,&empty));
        assert(theron_v1_scene_cold_bus_write(&host->bus,0x21e6,0xc7));
        /* The extent's rectangle returns to the row setup with no
         * additional return word on top of the extent frame. */
        project(&host->bus,t2,n2,false,false,0x70,0xb9c9,21,5);
        project(&host->bus,t2,n2,false,false,0x70,0xb962,65,5);
        TheronV1ColdCpu row={.pc=0xb9c9,.sp=0xe3,.p=0x12};
        TheronV1NativeMainInit row_frame={.active=true,.inner=true,
          .target=0x4e31,.next_pc=0xdc68,.external_resume_pc=0xd9d2,
          .saved_mpr=0x69,.inner_saved_mpr=0x6e};
        assert(theron_v1_native_main_init_step(&tail_source,&row_frame,&host->bus,
          &row,&eighth_cycles)==THERON_MAIN_INIT_STEP);
        assert(row.pc==0xb962 && row.sp==0xe1 && eighth_cycles==8u);
        assert(theron_v1_startup_4e44_row_owns(&host->bus,&row));
        assert(theron_v1_scene_cold_bus_write(&host->bus,0x21e6,0xc6));
        assert(!theron_v1_startup_4e44_row_owns(&host->bus,&row));
        assert(theron_v1_scene_cold_bus_write(&host->bus,0x21e6,0xc7));
        project(&host->bus,t2,n2,false,false,0x70,0xba24,44,5);
        project(&host->bus,t2,n2,false,false,0x70,0xba14,16,5);
        project(&host->bus,t2,n2,false,false,0x70,0xba50,56,5);
        project(&host->bus,t2,n2,false,false,0x70,0xba88,69,5);
        row.pc=0xb9dc; row.sp=0xe3;
        assert(theron_v1_startup_extent_bitmap_owns(&host->bus,&row));
        assert(theron_v1_native_main_init_step(&tail_source,&row_frame,&host->bus,
          &row,&eighth_cycles)==THERON_MAIN_INIT_STEP);
        assert(row.pc==0xba24 && row.sp==0xe1 && eighth_cycles==8u);
        assert(theron_v1_native_main_init_us_upload_pixel_owns(&host->bus,&row));
        assert(theron_v1_native_main_init_step(&tail_source,&row_frame,&host->bus,
          &row,&eighth_cycles)==THERON_MAIN_INIT_STEP && row.pc==0xba26);
        assert(theron_v1_scene_cold_bus_write(&host->bus,0x21e2,0xdc));
        assert(!theron_v1_native_main_init_us_upload_pixel_owns(&host->bus,&row));
        assert(theron_v1_scene_cold_bus_write(&host->bus,0x21e2,0xdd));
        project(&host->bus,t2,n2,false,false,0x70,0xb9de,42,5);
        project(&host->bus,t2,n2,false,false,0x70,0xb92c,26,5);
        TheronV1ColdCpu saved_row=row;
        TheronV1NativeMainInit saved_row_frame=row_frame;
        row.pc=0xb9de; row.sp=0xe3;
        assert(theron_v1_native_main_init_step(&tail_source,&row_frame,&host->bus,
          &row,&eighth_cycles)==THERON_MAIN_INIT_STEP && row.pc==0xb9e0);
        assert(theron_v1_scene_cold_bus_write(&host->bus,0x21e6,0xc6));
        assert(theron_v1_native_main_init_step(&tail_source,&row_frame,&host->bus,
          &row,&eighth_cycles)==THERON_MAIN_INIT_INVALID);
        assert(theron_v1_scene_cold_bus_write(&host->bus,0x21e6,0xc7));
        row=saved_row;
        row_frame=saved_row_frame;
        /* Resume the source-qualified pixel transfer with the extent's
         * $69 mapping. An unrelated bank must fail before device writes. */
        TheronV1NativeGameTimed pixel_game;
        assert(theron_v1_native_game_timed_bind(&pixel_game,timed,count_irq,
          &main_samples,host->cpu.p));
        pixel_game.scene_init_active=true;
        pixel_game.scene_init_subphase=9;
        pixel_game.scene_init_source=tail_source;
        pixel_game.scene_init=row_frame;
        row.pc=0xba3f; row.p=0x14;
        host->cpu=row;
        pixel_game.scene_tii=(TheronV1NativeLoadedTia){.src=0x20b4,.dst=2,
          .mode=2,.len=2,.ratio=3,.left=1,.cpu=row,.active=true};
        memcpy(pixel_game.scene_tii.mpr,host->bus.mpr,sizeof host->bus.mpr);
        TheronV1NativeGameTimed bad_pixel=pixel_game;
        host->bus.mpr[6]=0x6d;
        uint16_t pixel_vector=0;
        assert(theron_v1_native_game_timed_step(&bad_pixel,THERON_CPU_CLOCK_HIGH,
          8,&pixel_vector)==THERON_NATIVE_GAME_TIMED_FAILED);
        host->bus.mpr[6]=0x69;
        for(unsigned i=0;pixel_game.scene_tii.active && i<100;i++) {
          TheronV1NativeGameTimedResult r=theron_v1_native_game_timed_step(
            &pixel_game,THERON_CPU_CLOCK_HIGH,8,&pixel_vector);
          assert(r==THERON_NATIVE_GAME_TIMED_STEP || r==THERON_NATIVE_GAME_TIMED_FRAME);
          if(r==THERON_NATIVE_GAME_TIMED_FRAME)
            assert(theron_v1_cold_stage2_timed_next_frame(timed));
        }
        assert(!pixel_game.scene_tii.active && host->cpu.pc==0xba46);
        /* The selected rectangle must not be intercepted by the
         * outer polygon's rectangle owner. */
        project(&host->bus,t2,n2,false,false,0x70,0xb946,28,5);
        assert(theron_v1_scene_cold_bus_write(&host->bus,0x21e2,0xc8));
        assert(theron_v1_scene_cold_bus_write(&host->bus,0x21e3,0xb9));
        TheronV1ColdCpu rect={.pc=0xb946,.sp=0xe1,.p=0x10};
        TheronV1NativeMainInit rect_frame={.active=true,.inner=true,
          .target=0x4e31,.next_pc=0xdc68,.external_resume_pc=0xd9d2,
          .saved_mpr=0x69,.inner_saved_mpr=0x6e};
        assert(theron_v1_startup_extent_bitmap_owns(&host->bus,&rect));
        assert(theron_v1_native_main_init_step(&tail_source,&rect_frame,&host->bus,
          &rect,&eighth_cycles)==THERON_MAIN_INIT_STEP);
        assert(rect.pc==0xb948 && eighth_cycles==4u);




        assert(!theron_v1_startup_4f30_owns(&host->bus,
          &(TheronV1ColdCpu){.pc=0x48ae,.sp=0xe4}));




















    }
    if(jp) check_jp_db_callers(&host->bus,t2,n2,iso);
    check_loaded_far_timed(timed,host,t2,n2,jp,iso);
    free(valid);
    theron_v1_cd_media_close(m19); theron_v1_cd_media_close(m2);
    free(stage); free(power); free(vdc); free(ram); free(cd); free(profile); free(t2); free(t19);
    return 0;
}
