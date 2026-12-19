#include "theron_v1_native_reset_irq.h"
#include "theron_v1_native_cd_coordinator.h"
#include "theron_v1_track02.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static bool read_io(void *c,uint32_t a,uint8_t *v)
{ (void)c; if (a<0x1fe000u || a>0x1fffffu) return false; *v=0; return true; }
static bool write_io(void *c,uint32_t a,uint8_t v)
{ (void)c; (void)a; (void)v; return true; }
typedef struct {
    uint8_t mask,status,dma,data,ports[16],ack,control;
    unsigned status_reads,port_count,port_index,ack_reads,ad_reads;
    uint8_t address_lo,address_hi,divider,control_writes[12];
    unsigned control_count,read_data_count;
} Irq2Io;
static bool irq2_read(void *ctx,uint32_t a,uint8_t *v)
{
    Irq2Io *io=ctx;
    if (a==0x1ff800u) {
        if (io->port_index>=io->port_count) return false;
        *v=io->ports[io->port_index++];
    }
    else if (a==0x1ff807u) { *v=io->ack; ++io->ack_reads; }
    else if (a==0x1ff80au) { *v=0; ++io->read_data_count; }
    else if (a==0x1ff80cu) { *v=io->ad_reads++ ? 0 : 8; }
    else if (a==0x1ff80du) *v=io->control;
    else if (a==0x1ff801u) *v=io->data;
    else if (a==0x1ff802u) *v=io->mask;
    else if (a==0x1ff803u) { *v=io->status; ++io->status_reads; }
    else return false;
    return true;
}
static bool irq2_write(void *ctx,uint32_t a,uint8_t v)
{
    Irq2Io *io=ctx;
    if (a==0x1ff808u) io->address_lo=v;
    else if (a==0x1ff809u) io->address_hi=v;
    else if (a==0x1ff80eu) io->divider=v;
    else if (a==0x1ff80du) {
        if (io->control_count>=sizeof io->control_writes) return false;
        io->control_writes[io->control_count++]=v; io->control=v;
    }
    else if (a==0x1ff802u) io->mask=v;
    else if (a==0x1ff80bu) io->dma=v;
    else return false;
    return true;
}
static void check_live_irq2(TheronV1NativePowerOn *owner)
{
    uint8_t ram[8192]={0};
    Irq2Io io={0};
    static uint8_t rom[THERON_COLD_BUS_ROM_BYTES];
    const uint8_t *system_rom=NULL;
    const char *path=getenv("FIRESTAFF_THERON_SYSCARD3_RAW");
    if (path) {
        FILE *f=fopen(path,"rb"); assert(f && !fseek(f,512,SEEK_SET));
        assert(fread(rom,1,sizeof rom,f)==sizeof rom && fgetc(f)==EOF);
        fclose(f); system_rom=rom;
    }
    TheronV1SceneColdBusStorage storage={ram,sizeof ram,owner->bus.storage.cd_ram,
        owner->bus.storage.cd_size,owner->bus.storage.backup_ram,
        owner->bus.storage.backup_size,system_rom,system_rom ? sizeof rom : 0,
        irq2_read,irq2_write,&io};
    TheronV1SceneColdMappedBus bus;
    const uint8_t mpr[]={0xff,0xf8,0x80,0x81,0x69,0x6a,0x6b,0};
    assert(theron_v1_scene_cold_bus_bind(&bus,&storage,mpr,false));
    /* CLI takes effect for interrupt polling after the following instruction.
     * A nested interrupt is reported before that next instruction executes.
     * Its external RTI must restore the exact interrupted state and mappings. */
    {
        TheronV1SceneColdHost host={.bound=true,.bus=bus,
            .cpu={.pc=0xe7bf,.sp=0xe8,.p=4}};
        TheronV1ColdStage2Timed stage={.bound=true,.service_wait=true,
            .host=&host,.audio=&owner->audio};
        TheronV1NativeCdCoordinator cd={.stage=&stage,.active=true,
            .irq_active=true,.irq2_active=true,.irq2_previous_p=4,
            .irq={.entered=true}};
        TheronV1CpuIrqSample nested={.previous_p=0,.mask_delay=2,.pending=2};
        uint16_t vector=0;
        for (unsigned i=0;host.cpu.pc!=0xe7c2 || cd.irq.remaining_master;i++) {
            assert(i<20);
            if (owner->line.between_frames)
                assert(theron_v1_native_reset_timed_next_frame(&owner->reset));
            assert(theron_v1_native_cd_step(&cd,THERON_CPU_CLOCK_HIGH,nested,200,
                &vector)!=THERON_NATIVE_CD_IRQ_EXTERNAL);
            assert(!vector);
        }
        assert(!(host.cpu.p&4u) && !(cd.irq2_previous_p&4u));
        /* A pending clock remainder must drain before arbitration. */
        cd.irq.remaining_master=3;
        TheronV1ColdCpu saved=host.cpu;
        if (owner->line.between_frames)
            assert(theron_v1_native_reset_timed_next_frame(&owner->reset));
        assert(theron_v1_native_cd_step(&cd,THERON_CPU_CLOCK_HIGH,nested,200,
            &vector)!=THERON_NATIVE_CD_IRQ_EXTERNAL);
        assert(!memcmp(&saved,&host.cpu,sizeof saved) && !vector);
        for (unsigned i=0;;i++) {
            assert(i<20);
            if (owner->line.between_frames)
                assert(theron_v1_native_reset_timed_next_frame(&owner->reset));
            TheronV1NativeCdResult r=theron_v1_native_cd_step(&cd,
                THERON_CPU_CLOCK_HIGH,nested,200,&vector);
            if (r==THERON_NATIVE_CD_IRQ_EXTERNAL) break;
            assert(r==THERON_NATIVE_CD_STEP || r==THERON_NATIVE_CD_FRAME);
        }
        assert(vector==0xfff8 && !memcmp(&saved,&host.cpu,sizeof saved));
        host.cpu.a^=1u;
        assert(!theron_v1_native_cd_irq_resume(&cd));
        host.cpu=saved; host.bus.mpr[3]^=1u;
        assert(!theron_v1_native_cd_irq_resume(&cd));
        host.bus.mpr[3]^=1u;
        assert(theron_v1_native_cd_irq_resume(&cd));
        assert(cd.irq_active && cd.irq2_active && !cd.external);
    }
    /* A second IRQ2 runs on the live stack and restores the outer owner.
     * Its acknowledgement removes the pending source before the outer resumes. */
    {
        io=(Irq2Io){0}; ram[0xf2]=0; ram[0xf5]=0;
        TheronV1SceneColdHost host={.bound=true,.bus=bus,
            .cpu={.pc=0xe7c2,.sp=0xe8,.a=2,.x=3,.y=4,.p=0}};
        TheronV1ColdCpu outer_cpu=host.cpu;
        TheronV1ColdStage2Timed stage={.bound=true,.service_wait=true,
            .host=&host,.audio=&owner->audio};
        TheronV1ColdCpu original={.pc=0x4567,.sp=0xf0,.p=0x80};
        TheronV1NativeCdCoordinator cd={.stage=&stage,.active=true,
            .irq_active=true,.irq2_active=true,.interrupted=original,
            .irq={.entered=true}};
        memcpy(cd.mpr,host.bus.mpr,8);
        TheronV1CpuIrqSample sample={.previous_p=0,.mask_delay=1,.pending=1};
        uint16_t vector=0;
        if (owner->line.between_frames)
            assert(theron_v1_native_reset_timed_next_frame(&owner->reset));
        TheronV1NativeCdResult r=theron_v1_native_cd_step(&cd,
            THERON_CPU_CLOCK_HIGH,sample,200,&vector);
        assert((r==THERON_NATIVE_CD_STEP || r==THERON_NATIVE_CD_FRAME) &&
            cd.irq2_nested && host.cpu.pc==0xe736 && host.cpu.sp==0xe5);
        assert(ram[0x1e6]==0 && ram[0x1e7]==0xc2 && ram[0x1e8]==0xe7);
        sample.pending=0;
        for (unsigned i=0;cd.irq2_nested;i++) {
            assert(i<80);
            if (owner->line.between_frames)
                assert(theron_v1_native_reset_timed_next_frame(&owner->reset));
            r=theron_v1_native_cd_step(&cd,THERON_CPU_CLOCK_HIGH,sample,200,&vector);
            assert(r==THERON_NATIVE_CD_STEP || r==THERON_NATIVE_CD_FRAME);
        }
        assert(!memcmp(&host.cpu,&outer_cpu,sizeof outer_cpu));
        assert(cd.irq_active && cd.irq2_active && cd.irq.entered &&
            !memcmp(&cd.interrupted,&original,sizeof original));
    }
    TheronV1CpuIrqSample sample={.previous_p=0xc0,.mask_delay=1,.pending=1};
    for (unsigned service=0;service<2;service++) {
        io=(Irq2Io){.mask=service ? 0x6f : 0,.status=service ? 0x42 : 0};
        TheronV1ColdCpu cpu={.pc=0x1234,.sp=0xee,.a=0x83,.x=0x56,.y=0x21,.p=0xc0};
        TheronV1ColdCpu before=cpu;
        TheronV1NativeResetIrqEntry e={0};
        if (system_rom) {
            const unsigned offsets[]={0x736,0x748,0x74f,0x7b3,0x82d,0x842,0x866,0x168c,
                0x15f5,0x161e,0x16ff,0x171e,0x1729};
            for (unsigned j=0;j<sizeof offsets/sizeof *offsets;j++) {
                rom[offsets[j]]^=1u;
                assert(!theron_v1_native_irq2_enter_live(&bus,&cpu,&owner->audio,
                    THERON_CPU_CLOCK_HIGH,sample,&e,200));
                assert(!memcmp(&cpu,&before,sizeof cpu) && !e.entered);
                rom[offsets[j]]^=1u;
            }
        }
        TheronV1CpuIrqSample bad=sample; bad.previous_p=4;
        assert(!theron_v1_native_irq2_enter_live(&bus,&cpu,&owner->audio,
            THERON_CPU_CLOCK_HIGH,bad,&e,200));
        assert(!memcmp(&cpu,&before,sizeof cpu) && !e.entered);
        assert(theron_v1_native_irq2_enter_live(&bus,&cpu,&owner->audio,
            THERON_CPU_CLOCK_HIGH,sample,&e,200));
        assert(cpu.pc==0xe736 && cpu.sp==0xeb && ram[0x1ec]==0xc0 &&
            ram[0x1ed]==0x34 && ram[0x1ee]==0x12);
        for (unsigned steps=0;;steps++) {
            assert(steps<80);
            if (owner->line.between_frames)
                assert(theron_v1_native_reset_timed_next_frame(&owner->reset));
            int r=theron_v1_native_irq2_step_live(&bus,&cpu,&owner->audio,
                THERON_CPU_CLOCK_HIGH,&e,200);
            assert(r>=0 && r!=2);
            if (r==1) break;
        }
        assert(cpu.pc==before.pc && cpu.sp==before.sp && cpu.a==before.a &&
            cpu.x==before.x && cpu.y==before.y && cpu.p==before.p);
        assert(io.status_reads==1 && io.mask==(service ? 0x2f : 0) &&
            io.dma==(service ? 2 : 0));
        assert(ram[0xf2]==(service ? 2 : 0));
    }
    /* Transfer-end acknowledgement and optional counter reset. The CD phase
     * handshake at E7E8 is a separate owner. */
    for (unsigned counter=0;counter<2;counter++) for (unsigned data=0;data<2;data++) {
        io=(Irq2Io){.mask=0x2b,.status=0x24,.dma=0xaa,.data=(uint8_t)data};
        ram[0xf2]=2; ram[0x2a4]=(uint8_t)counter; ram[0x27b]=0xff;
        memset(ram+0x29d,0x55,4);
        TheronV1ColdCpu cpu={.pc=0x1234,.sp=0xee,.a=0x83,.p=0xc0};
        TheronV1NativeResetIrqEntry e={0};
        assert(theron_v1_native_irq2_enter_live(&bus,&cpu,&owner->audio,
            THERON_CPU_CLOCK_HIGH,sample,&e,200));
        bool seen_cli=false, seen_clear=false;
        for (unsigned steps=0;;steps++) {
            assert(steps<80);
            if (cpu.pc==0xe7e8) break;
            if (owner->line.between_frames)
                assert(theron_v1_native_reset_timed_next_frame(&owner->reset));
            uint16_t pc=cpu.pc;
            if (pc==0xf5f5 && !e.remaining_master) {
                unsigned slot=0x100u|(uint8_t)(cpu.sp+1u);
                TheronV1ColdCpu saved=cpu;
                ram[slot]^=1u;
                assert(theron_v1_native_irq2_step_live(&bus,&cpu,&owner->audio,
                    THERON_CPU_CLOCK_HIGH,&e,200)==-1);
                assert(!memcmp(&cpu,&saved,sizeof cpu));
                ram[slot]^=1u;
            }
            int r=theron_v1_native_irq2_step_live(&bus,&cpu,&owner->audio,
                THERON_CPU_CLOCK_HIGH,&e,200);
            assert(r>=0 && r!=1);
            if (pc==0xe7d1) { assert(!(cpu.p&4u)); seen_cli=true; }
            if (pc==0xf6ce) seen_clear=true;
            assert(r!=2);
        }
        assert(seen_cli && seen_clear==(data!=0));
        assert(io.mask==0x0b && io.status_reads==1 && ram[0xf2]==2);
        assert(io.dma==(counter ? 0 : 0xaa) && ram[0x27b]==data);
        assert(ram[0x2a4]==(counter && !data));
        for (unsigned j=0;j<4;j++) assert(ram[0x29d+j]==(seen_clear ? 0 : 0x55));
    }
    /* ADPCM end followed by subchannel acknowledgement and the complete
     * callback. The callback uses live RAM parameters and ADPCM ports. */
    for (unsigned callback=0;callback<2;callback++) {
        io=(Irq2Io){.mask=0x18,.status=0x18,.ack=0xa5,.control=0x60};
        ram[0xf2]=0; ram[0xf5]=0; ram[0x2a5]=(uint8_t)callback;
        ram[0x2a6]=0x12; ram[0x2a7]=0x34; ram[0x2a8]=0x56;
        ram[0x2a9]=0x78; ram[0x2aa]=0x09;
        memset(ram+0x29d,0x55,4);
        TheronV1ColdCpu cpu={.pc=0x1234,.sp=0xee,.a=0x83,.x=0x56,.y=0x21,.p=0xc0};
        TheronV1ColdCpu before=cpu;
        TheronV1NativeResetIrqEntry e={0};
        assert(theron_v1_native_irq2_enter_live(&bus,&cpu,&owner->audio,
            THERON_CPU_CLOCK_HIGH,sample,&e,200));
        bool seen_ad=false,seen_sub=false,seen_callback=false;
        for (unsigned steps=0;;steps++) {
            assert(steps<200);
            if (owner->line.between_frames)
                assert(theron_v1_native_reset_timed_next_frame(&owner->reset));
            uint16_t pc=cpu.pc;
            if (pc==0xf5f5 && !e.remaining_master) {
                unsigned slot=0x100u|(uint8_t)(cpu.sp+1u);
                TheronV1ColdCpu saved=cpu;
                ram[slot]^=1u;
                assert(theron_v1_native_irq2_step_live(&bus,&cpu,&owner->audio,
                    THERON_CPU_CLOCK_HIGH,&e,200)==-1);
                assert(!memcmp(&cpu,&saved,sizeof cpu));
                ram[slot]^=1u;
            }
            int r=theron_v1_native_irq2_step_live(&bus,&cpu,&owner->audio,
                THERON_CPU_CLOCK_HIGH,&e,200);
            assert(r>=0);
            if (pc==0xf35a) seen_ad=true;
            if (pc==0xe853) seen_sub=true;
            assert(r!=2);
            if (pc==0xf5f5) seen_callback=true;
            if (r==1) {
                assert(!memcmp(&cpu,&before,sizeof cpu)); break;
            }
        }
        assert(seen_ad && seen_sub && io.ack_reads==1 && ram[0x27e]==0xa5);
        assert(seen_callback==(callback!=0));
        assert(io.mask==(callback ? 0x18 : 0x10) && ram[0xf2]==0);
        assert(io.ad_reads==(callback ? 2u : 0u));
        if (callback) {
            assert(io.address_lo==0x12 && io.address_hi==0x34 && io.divider==0x09);
            assert(io.read_data_count==1 && io.control==0x60);
            assert(io.control_count==6 && io.control_writes[0]==0 &&
                io.control_writes[1]==8 && io.control_writes[2]==0 &&
                io.control_writes[3]==0x10 && io.control_writes[4]==0 &&
                io.control_writes[5]==0x60);
        }
        for (unsigned j=0;j<4;j++) assert(!ram[0x29d+j]);
    }
    /* The transfer handshake polls the real port on every iteration.
     * Exercise both the clear counter and the separate F68C handoff. */
    for (unsigned service=0;service<2;service++) {
        io=(Irq2Io){.mask=0x2b,.status=0x24,.ports={0x40,0,0x78,0xf8,0x40,0,0x80,0},
            .port_count=8};
        ram[0xf2]=2; ram[0x2a4]=0;
        TheronV1ColdCpu cpu={.pc=0x1234,.sp=0xee,.a=0x83,.x=0x56,.y=0x21,.p=0xc0};
        TheronV1ColdCpu before=cpu;
        TheronV1NativeResetIrqEntry e={0};
        assert(theron_v1_native_irq2_enter_live(&bus,&cpu,&owner->audio,
            THERON_CPU_CLOCK_HIGH,sample,&e,200));
        bool seen_poll=false;
        for (unsigned steps=0;;steps++) {
            assert(steps<160);
            if (owner->line.between_frames)
                assert(theron_v1_native_reset_timed_next_frame(&owner->reset));
            if (cpu.pc==0xe81a && service) ram[0x2a4]=1;
            uint16_t pc=cpu.pc;
            if (pc==0xf5f5 && !e.remaining_master) {
                unsigned slot=0x100u|(uint8_t)(cpu.sp+1u);
                TheronV1ColdCpu saved=cpu;
                ram[slot]^=1u;
                assert(theron_v1_native_irq2_step_live(&bus,&cpu,&owner->audio,
                    THERON_CPU_CLOCK_HIGH,&e,200)==-1);
                assert(!memcmp(&cpu,&saved,sizeof cpu));
                ram[slot]^=1u;
            }
            int r=theron_v1_native_irq2_step_live(&bus,&cpu,&owner->audio,
                THERON_CPU_CLOCK_HIGH,&e,200);
            assert(r>=0);
            if (pc==0xe7ed || pc==0xe7f8 || pc==0xe809 || pc==0xe814) seen_poll=true;
            assert(r!=2);
            if (service && cpu.pc==0xf68c) {
                assert(ram[0x100u|(uint8_t)(cpu.sp+1u)]==0x24 &&
                    ram[0x100u|(uint8_t)(cpu.sp+2u)]==0xe8);
            }
            if (service && cpu.pc==0xe825 && !e.remaining_master) break;
            if (r==1) {
                assert(!service && cpu.pc==before.pc && cpu.sp==before.sp &&
                    cpu.a==before.a && cpu.x==before.x && cpu.y==before.y && cpu.p==before.p);
                break;
            }
        }
        assert(seen_poll && io.port_index==8 && io.mask==0x0b && io.status_reads==1);
        assert(ram[0xf2]==2 && !ram[0x2a4]);
    }
    /* F68C performs two independent 24-bit operations. Exercise carry
     * propagation, borrow, wrap and signed overflow on authentic instructions.
     * These are constructed arithmetic vectors, not captured game state. */
    for (unsigned k=0;k<4;k++) {
        const uint32_t address[]={0x12ffffu,0xffffffu,0x7fffffu,0u};
        const uint32_t amount[]={1u,1u,1u,1u};
        const uint32_t count[]={0x010000u,0u,0x800000u,0xffffffu};
        const uint8_t decrement[]={1u,1u,1u,1u};
        uint32_t x=address[k], y=count[k];
        ram[0x2a3]=(uint8_t)x; ram[0x2a2]=(uint8_t)(x>>8);
        ram[0x2a1]=(uint8_t)(x>>16); ram[0x29d]=decrement[k];
        ram[0x29e]=(uint8_t)y; ram[0x29f]=(uint8_t)(y>>8);
        ram[0x2a0]=(uint8_t)(y>>16);
        ram[0x1ed]=0x24; ram[0x1ee]=0xe8;
        TheronV1ColdCpu cpu={.pc=0xf68c,.sp=0xec,.p=0x40};
        TheronV1NativeResetIrqEntry e={.entered=true};
        uint64_t start=owner->line.master.elapsed_master;
        for (unsigned j=0;cpu.pc!=0xe825 || e.remaining_master;j++) {
            assert(j<60);
            if (owner->line.between_frames)
                assert(theron_v1_native_reset_timed_next_frame(&owner->reset));
            assert(theron_v1_native_irq2_step_live(&bus,&cpu,&owner->audio,
                THERON_CPU_CLOCK_HIGH,&e,200)==0);
        }
        uint32_t sum=(x+amount[k])&0xffffffu;
        uint32_t difference=(y-decrement[k])&0xffffffu;
        assert(ram[0x2a3]==(uint8_t)sum && ram[0x2a2]==(uint8_t)(sum>>8) &&
            ram[0x2a1]==(uint8_t)(sum>>16));
        assert(ram[0x29e]==(uint8_t)difference && ram[0x29f]==(uint8_t)(difference>>8) &&
            ram[0x2a0]==(uint8_t)(difference>>16) && cpu.a==(uint8_t)(difference>>16));
        uint8_t high=(uint8_t)(difference>>16), old_high=(uint8_t)(y>>16);
        unsigned flags=(y>=decrement[k] ? 1u : 0u) | (high ? 0u : 2u) |
            (high&0x80u) | (((old_high^high)&old_high&0x80u) ? 0x40u : 0u);
        assert((cpu.p&0xc3u)==flags);
        assert(cpu.sp==0xee && owner->line.master.elapsed_master-start==89u*3u);
    }
    {
        TheronV1ColdCpu cpu={.pc=0xf68c,.sp=0xec,.p=0};
        TheronV1NativeResetIrqEntry e={.entered=true};
        ram[0x1ed]=0x25; ram[0x1ee]=0xe8;
        assert(theron_v1_native_irq2_step_live(&bus,&cpu,&owner->audio,
            THERON_CPU_CLOCK_HIGH,&e,200)<0 && cpu.pc==0xf68c);
        ram[0x1ed]=0x24; cpu.p=8;
        assert(theron_v1_native_irq2_step_live(&bus,&cpu,&owner->audio,
            THERON_CPU_CLOCK_HIGH,&e,200)<0 && cpu.pc==0xf68c);
    }
    /* The shared $F6CE clear has two distinct JSR return frames. */
    for (unsigned k=0;k<5;k++) {
        memset(ram+0x29d,0x55,4);
        ram[0x1ed]=k==0 || k==4 ? 0xe7 : k==2 ? 0x56 : 0x55;
        ram[0x1ee]=k==1 || k==4 ? 0xe8 : 0xe7;
        TheronV1ColdCpu cpu={.pc=0xf6ce,.sp=0xec};
        TheronV1NativeResetIrqEntry e={.entered=true};
        uint64_t start=owner->line.master.elapsed_master;
        for (unsigned j=0;;j++) {
            assert(j<12);
            if (owner->line.between_frames)
                assert(theron_v1_native_reset_timed_next_frame(&owner->reset));
            int r=theron_v1_native_irq2_step_live(&bus,&cpu,&owner->audio,
                THERON_CPU_CLOCK_HIGH,&e,200);
            if (k>=2 && r<0) break;
            assert(r==0);
            if (!e.remaining_master && (cpu.pc==0xe7e8 || cpu.pc==0xe856)) break;
        }
        if (k<2) {
            assert(cpu.pc==(k ? 0xe856 : 0xe7e8) && cpu.sp==0xee);
            assert(owner->line.master.elapsed_master-start==27u*3u);
        } else assert(cpu.pc==0xf6da);
        for (unsigned j=0;j<4;j++) assert(ram[0x29d+j]==0);
    }
    /* The half-reached service clears its mask and latch bit. A nonzero
     * counter hands off to the unowned service at E764. */
    for (unsigned nonzero=0;nonzero<2;nonzero++) {
        io=(Irq2Io){.mask=4,.status=4};
        ram[0xf2]=2; ram[0x29e]=(uint8_t)nonzero;
        ram[0x29f]=0; ram[0x2a0]=0;
        TheronV1ColdCpu cpu={.pc=0x1234,.sp=0xee,.a=0x83,.x=0x56,.y=0x21,.p=0xc0};
        TheronV1ColdCpu before=cpu;
        TheronV1NativeResetIrqEntry e={0};
        assert(theron_v1_native_irq2_enter_live(&bus,&cpu,&owner->audio,
            THERON_CPU_CLOCK_HIGH,sample,&e,200));
        bool seen_cli=false, seen_branch=false;
        for (unsigned steps=0;;steps++) {
            assert(steps<80);
            if (owner->line.between_frames)
                assert(theron_v1_native_reset_timed_next_frame(&owner->reset));
            uint16_t pc=cpu.pc;
            if (pc==0xf5f5 && !e.remaining_master) {
                unsigned slot=0x100u|(uint8_t)(cpu.sp+1u);
                TheronV1ColdCpu saved=cpu;
                ram[slot]^=1u;
                assert(theron_v1_native_irq2_step_live(&bus,&cpu,&owner->audio,
                    THERON_CPU_CLOCK_HIGH,&e,200)==-1);
                assert(!memcmp(&cpu,&saved,sizeof cpu));
                ram[slot]^=1u;
            }
            int r=theron_v1_native_irq2_step_live(&bus,&cpu,&owner->audio,
                THERON_CPU_CLOCK_HIGH,&e,200);
            assert(r>=0);
            if (pc==0xe758) { assert(!(cpu.p&4)); seen_cli=true; }
            if (pc==0xe762) {
                assert(cpu.pc==(nonzero ? 0xe764 : 0xe7b3)); seen_branch=true;
            }
            if (nonzero && r==2) { assert(cpu.pc==0xe764); break; }
            assert(r!=2);
            if (r==1) {
                assert(!nonzero && cpu.pc==before.pc && cpu.sp==before.sp &&
                    cpu.a==before.a && cpu.x==before.x && cpu.y==before.y && cpu.p==before.p);
                break;
            }
        }
        assert(seen_cli && seen_branch && io.mask==0 && io.status_reads==1 && ram[0xf2]==2);
    }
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
int main(int argc,char **argv)
{
    /* Raw authentic Track 02, its pinned MD5, Track 19, its pinned MD5,
     * and actual resolved TOC text (count leadout, then number control LBA). */
    assert(argc==6);
    size_t n2,n19;
    uint8_t *t2=load(argv[1],&n2),*t19=load(argv[3],&n19);
    TheronV1CdToc toc={0};
    FILE *f=fopen(argv[5],"r"); assert(f);
    assert(fscanf(f,"%u %u",&toc.count,&toc.leadout)==2 && toc.count<=99);
    for (unsigned i=0;i<toc.count;i++) {
        unsigned n,c,l;
        assert(fscanf(f,"%u %u %u",&n,&c,&l)==3);
        toc.tracks[i]=(TheronV1CdTocTrack){n,c,l};
    }
    fclose(f);
    Theron_V1_BootProfile *p=calloc(1,sizeof *p); assert(p);
    assert(theron_v1_scene_cold_bootstrap_read(t2,n2,argv[2],&p->scene_cold_bootstrap));
    p->assets_verified=1; memcpy(p->graphics_md5,argv[2],33);
    uint8_t *main=calloc(1,8192),*cd=calloc(1,262144),backup[2048]={0};
    Theron_V1_VdcDevice *vdc=calloc(1,sizeof *vdc);
    assert(main && cd && vdc);
    memcpy(backup,"HUBM",4); backup[4]=0; backup[5]=0x88; backup[6]=0x10; backup[7]=0x80;
    TheronV1SceneColdBusStorage storage={main,8192,cd,262144,backup,sizeof backup,
        NULL,0,read_io,write_io,NULL};
    uint8_t control=0;
    TheronV1VdcDisplayClock display={0};
    TheronV1VcePalettePorts vce={0};
    TheronV1AdpcmSchedule audio={0};
    theron_v1_vdc_device_init(vdc); theron_v1_vce_palette_init(&vce);
    main[0xf3]=0;
    vdc->ports.registers[5]=0x80; vdc->ports.registers[0x0b]=1;
    vdc->ports.registers[0x0d]=1; vdc->ports.registers[0x0c]=0x2302;
    vdc->ports.registers[0x0e]=0xe2; vdc->vram[0]=4;
    assert(theron_v1_vdc_display_frame_begin(&display,vdc));
    assert(theron_v1_adpcm_schedule_init(&audio,44100));


    TheronV1CdMedia *m2=theron_v1_cd_media_open(t2,n2,argv[2]);
    TheronV1CdMedia *m19=theron_v1_cd_media_open_track19(t19,n19,argv[4]);
    TheronV1CdDrive drive={0};
    assert(m2 && m19 && theron_v1_cd_drive_bind_disc(&drive,m2,m19,&toc));
    TheronV1NativePowerOn *owner=calloc(1,sizeof *owner); assert(owner);
    assert(!theron_v1_native_power_on_bind(owner,&storage,NULL,&display,&vce,&control,&audio,scan,NULL));
    assert(theron_v1_native_power_on_bind(owner,&storage,&drive,&display,&vce,&control,&audio,scan,NULL));
    assert(owner->cpu.pc==0xe0f3 && owner->line.cd==&drive);
    check_live_irq2(owner);

    /* A sampled vector alone cannot authorize an IRQ on a different bus
     * mapping or without a live VDC assertion. The guard must leave the
     * borrowed CPU and entry untouched. */
    {
        TheronV1SceneColdMappedBus bus=owner->bus;
        TheronV1ColdCpu cpu=owner->cpu, original=cpu;
        TheronV1VdcDisplayClock video=display;
        TheronV1HostLineClock line=owner->line;
        TheronV1HostAudioClockBridge bridge=owner->audio;
        TheronV1NativeResetIrqEntry entry={0};
        TheronV1CpuIrqSample sample={.previous_p=0,.mask_delay=2,.pending=2};
        bus.mpr[0]=0xff; bus.mpr[1]=0xf8; bus.mpr[7]=0;
        line.display=&video; bridge.line=&line;
        video.irq_asserted=false;
        assert(!theron_v1_native_irq1_enter_live(&bus,&cpu,&bridge,
            THERON_CPU_CLOCK_HIGH,sample,&entry,200));
        video.irq_asserted=true;
        const unsigned pages[]={0,1,7};
        for (unsigned j=0;j<3;j++) {
            uint8_t saved=bus.mpr[pages[j]]; bus.mpr[pages[j]]^=1u;
            assert(!theron_v1_native_irq1_enter_live(&bus,&cpu,&bridge,
                THERON_CPU_CLOCK_HIGH,sample,&entry,200));
            bus.mpr[pages[j]]=saved;
        }
        assert(!entry.entered && !memcmp(&cpu,&original,sizeof cpu));
    }

    unsigned irq=0;
    for (unsigned i=0;i<6000;i++) {
        TheronV1NativeResetTimedResult r=theron_v1_native_reset_timed_step(&owner->reset,200);
        if (r==THERON_RESET_TIMED_FRAME) {
            assert(theron_v1_native_reset_timed_next_frame(&owner->reset));
            r=theron_v1_native_reset_timed_drain(&owner->reset,200);
        }
        if (r==THERON_RESET_TIMED_IRQ) {
            TheronV1CpuIrqSample sample={.previous_p=owner->cpu.p,.mask_delay=2,.pending=2};
            TheronV1NativeResetIrqEntry entry={0};
            bool alternate=getenv("THERON_TEST_IRQ_MPR")!=NULL;
            if (alternate) main[0xe7]=1;
            TheronV1ColdCpu initial_cpu=owner->cpu;
            uint8_t initial_sp=owner->cpu.sp;
            assert(theron_v1_native_reset_irq_enter(owner,sample,&entry,200));
            assert(owner->cpu.pc==0xe870 && entry.entered);
            owner->line.display->status=0x20;
            for (unsigned j=0;j<700;j++) {
                int step=theron_v1_native_reset_irq1_step(owner,&entry,200);
                assert(step>=0);
                if (step==1) {
                    if (alternate) {
                        assert(owner->cpu.pc==0xc2ef);
                        assert(owner->cpu.sp==(uint8_t)(initial_sp-13));
                        assert(owner->bus.mpr[4]==0 && owner->bus.mpr[5]==0 && owner->bus.mpr[6]==2);
                        assert(main[0x100u|(uint8_t)(owner->cpu.sp+3)]==1);
                        assert(main[0x100u|(uint8_t)(owner->cpu.sp+4)]==0x83);
                        assert(main[0x100u|(uint8_t)(owner->cpu.sp+5)]==0x82);
                    } else {
                        assert(owner->cpu.pc==0xe8e2);
                        assert(owner->cpu.sp==(uint8_t)(initial_sp-3));
                        uint64_t remaining=0;
                        for (unsigned k=0;;k++) {
                            assert(k<20);
                            TheronV1PowerRestoreResult rr=
                                theron_v1_native_power_on_irq_restore(owner,&remaining,200);
                            if (rr==THERON_POWER_RESTORE_READY) break;
                            if (rr==THERON_POWER_RESTORE_FRAME)
                                assert(theron_v1_native_reset_timed_next_frame(&owner->reset));
                            else assert(rr==THERON_POWER_RESTORE_STEP);
                        }
                        assert(owner->cpu.pc==initial_cpu.pc && owner->cpu.sp==initial_cpu.sp);
                        assert(owner->cpu.a==initial_cpu.a && owner->cpu.x==initial_cpu.x &&
                            owner->cpu.y==initial_cpu.y && owner->cpu.p==initial_cpu.p);
                        uint16_t vector;
                        assert(theron_v1_native_power_on_irq_resume(owner,owner->cpu.p,&vector)==
                            THERON_POWER_IRQ_RESUMED && vector==0);
                        /* Exercise the source branch and the two VDC transfers
                         * with the live bus and clock. The branch inputs and PC
                         * are controlled test setup. */
                        main[0xf6]=0;
                        owner->cpu.pc=0xe8b9;
                        uint64_t before=owner->line.master.elapsed_master;
                        assert(theron_v1_native_reset_irq1_step(owner,&entry,200)==0);
                        assert(owner->cpu.pc==0xe8da);
                        owner->cpu.pc=0xe8c3;
                        main[0xf5]=0;
                        uint8_t sp=owner->cpu.sp;
                        for (unsigned k=0;k<8 && owner->cpu.pc!=0xe8df;k++)
                            assert(theron_v1_native_reset_irq1_step(owner,&entry,200)==0);
                        assert(owner->cpu.pc==0xe8df && owner->cpu.sp==sp);
                        assert(owner->line.master.elapsed_master>before);
                        /* Indirect vectors are read from live RAM, and
                         * execution stops at the resolved handler address. */
                        for (unsigned k=0;k<3;k++) {
                            uint16_t pc=(uint16_t)(0xe867+3*k);
                            uint16_t addr=(uint16_t)(k==0 ? 0x220a : k==1 ? 0x2208 : 0x2202);
                            uint8_t lo,hi;
                            assert(theron_v1_scene_cold_bus_read(&owner->bus,addr,&lo));
                            assert(theron_v1_scene_cold_bus_read(&owner->bus,addr+1,&hi));
                            owner->cpu.pc=pc; entry.dispatched=false;
                            assert(theron_v1_native_reset_irq1_step(owner,&entry,200)==0);
                            assert(owner->cpu.pc==(uint16_t)(lo|((uint16_t)hi<<8)));
                            assert(theron_v1_native_reset_irq1_step(owner,&entry,200)==1);
                        }
                    }
                    assert(owner->line.master.elapsed_master==drive.now);
                    free(owner); theron_v1_cd_media_close(m19); theron_v1_cd_media_close(m2);
                    free(t2); free(t19); free(p); free(main); free(cd); free(vdc); return 0;
                }
            }
            assert(0);
        }
        if (r==THERON_RESET_TIMED_BOUNDARY) {
            assert(owner->cpu.pc==0xe2c9 && irq==1);
            assert(drive.now==owner->line.master.elapsed_master && drive.now>0);
            free(owner); theron_v1_cd_media_close(m19); theron_v1_cd_media_close(m2);
            free(t2); free(t19); free(p); free(main); free(cd); free(vdc); return 0;
        }
        assert(r==THERON_RESET_TIMED_STEP);
    }
    assert(0);
}
