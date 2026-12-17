#include "theron_v1_native_reset_irq.h"

static bool push(TheronV1NativePowerOn *o,uint8_t v)
{
    if (!theron_v1_scene_cold_bus_write(&o->bus,0x2100u|o->cpu.sp,v)) return false;
    --o->cpu.sp; return true;
}
bool theron_v1_native_reset_irq_enter(TheronV1NativePowerOn *o,
    TheronV1CpuIrqSample sample,TheronV1NativeResetIrqEntry *entry,uint64_t budget)
{
    if (!o || !o->bound || o->handed_off || !entry || entry->entered ||
        o->reset.pending_master || o->reset.busy || o->reset.faulted ||
        !o->reset.reset.irq_window) return false;
    uint16_t vector=theron_v1_cpu_irq_vector(sample), target;
    /* System Card 3 vector words, verified by the offline source lock. */
    switch (vector) {
    case 0xfff6: target=0xe736; break;
    case 0xfff8: target=0xe870; break;
    case 0xfffa: target=0xe6b3; break;
    default: return false;
    }
    uint64_t ticks=8u*(o->reset.speed==THERON_CPU_CLOCK_HIGH ? 3u : 12u);
    if (!theron_v1_host_line_clock_can_advance(&o->line,ticks,budget)) return false;
    TheronV1AdpcmSchedule probe=*o->audio.audio;
    if (theron_v1_adpcm_schedule_advance(&probe,ticks)!=THERON_V1_ADPCM_ADVANCE_OK)
        return false;
    uint16_t pc=o->cpu.pc;
    if (!push(o,pc>>8) || !push(o,(uint8_t)pc) || !push(o,o->cpu.p&~0x10u))
        return false;
    o->cpu.p=(uint8_t)((o->cpu.p|4u)&~0x28u);
    o->cpu.pc=target;
    *entry=(TheronV1NativeResetIrqEntry){.remaining_master=ticks,.entered=true};
    uint64_t used=0;
    TheronV1HostAudioClockResult r=theron_v1_host_audio_clock_advance(&o->audio,ticks,budget,&used);
    entry->remaining_master-=used;
    /* Failure after stack commit requires discarding the owner. */
    if (r!=THERON_V1_CLOCK_BRIDGE_ADVANCED && r!=THERON_V1_CLOCK_BRIDGE_FRAME) {
        o->reset.faulted=true; return false;
    }
    return true;
}

/* Game-stage IRQ entry uses the same source vector as reset. The caller
 * exclusively owns the CPU and clocks until the handler returns. */
bool theron_v1_native_irq1_enter_live(TheronV1SceneColdMappedBus *bus,
    TheronV1ColdCpu *cpu,TheronV1HostAudioClockBridge *audio,
    TheronV1CpuClockSpeed speed,TheronV1CpuIrqSample sample,
    TheronV1NativeResetIrqEntry *entry,uint64_t budget)
{
    if (!bus || !bus->bound || bus->mpr[0]!=0xff || bus->mpr[1]!=0xf8 ||
        bus->mpr[7]!=0 || !cpu || !audio || !audio->line || !audio->audio ||
        !audio->line->display || !audio->line->display->device ||
        !audio->line->display->irq_asserted ||
        !entry || entry->entered || theron_v1_cpu_irq_vector(sample)!=0xfff8u ||
        (speed!=THERON_CPU_CLOCK_HIGH && speed!=THERON_CPU_CLOCK_LOW)) return false;
    uint64_t ticks=8u*(speed==THERON_CPU_CLOCK_HIGH ? 3u : 12u);
    if (!theron_v1_host_line_clock_can_advance(audio->line,ticks,budget)) return false;
    TheronV1AdpcmSchedule probe=*audio->audio;
    if (theron_v1_adpcm_schedule_advance(&probe,ticks)!=THERON_V1_ADPCM_ADVANCE_OK)
        return false;
    uint8_t bytes[]={(uint8_t)(cpu->pc>>8),(uint8_t)cpu->pc,(uint8_t)(cpu->p&~0x10u)};
    for (unsigned i=0;i<3;i++) {
        if (!theron_v1_scene_cold_bus_write(bus,(uint16_t)(0x2100u|cpu->sp),bytes[i]))
            return false;
        cpu->sp--;
    }
    cpu->p=(uint8_t)((cpu->p|4u)&~0x28u);
    cpu->pc=0xe870;
    *entry=(TheronV1NativeResetIrqEntry){.remaining_master=ticks,.entered=true};
    uint64_t used=0;
    TheronV1HostAudioClockResult r=theron_v1_host_audio_clock_advance(
        audio,ticks,budget,&used);
    entry->remaining_master-=used;
    return r==THERON_V1_CLOCK_BRIDGE_ADVANCED || r==THERON_V1_CLOCK_BRIDGE_FRAME;
}

/* Observed VCE 9-bit colors, indices 0..63, from the authentic Theron
 * JP boot capture theron-jp-boot-exchange-no-input-20261201/
 * theron.trace.pce-fast.vce (SHA-256
 * 50d46db824249f29842026b69488b8db7fa636bbc115438f75a1a2e421490730).
 * The sprite half at indices 256..319 matches. These are VCE color
 * values, not System Card executable bytes. Only the proven TIA transfer
 * from bank $01:$C800 to VCE $0404 consumes this reset palette. */
/* Shared live access for the reset and game-stage IRQ owners. The bus,
 * CPU and clock remain owned by the caller throughout execution. */
typedef struct {
    TheronV1SceneColdMappedBus *bus;
    TheronV1ColdCpu *cpu;
    TheronV1HostAudioClockBridge *audio;
    TheronV1CpuClockSpeed speed;
    bool faulted;
} NativeIrqAccess;

static bool irq_push(NativeIrqAccess *o,uint8_t v)
{
    if (!theron_v1_scene_cold_bus_write(o->bus,0x2100u|o->cpu->sp,v)) return false;
    --o->cpu->sp; return true;
}

static const uint16_t reset_vce_colors[64]={
    0x000, 0x0d8, 0x120, 0x168, 0x1b0, 0x1f8, 0x090, 0x048,
    0x16d, 0x092, 0x083, 0x0c4, 0x0c5, 0x106, 0x107, 0x1ff,
    0x000, 0x038, 0x048, 0x1f8, 0x090, 0x0d8, 0x1c3, 0x1c7,
    0x107, 0x048, 0x01f, 0x0a9, 0x0f9, 0x092, 0x124, 0x1ff,
    0x000, 0x038, 0x0f8, 0x1f8, 0x1d8, 0x1c0, 0x1c3, 0x1c7,
    0x0f0, 0x048, 0x01f, 0x03f, 0x03b, 0x092, 0x124, 0x1ff,
    0x1a9, 0x085, 0x1a9, 0x185, 0x020, 0x0c9, 0x092, 0x0b0,
    0x18a, 0x080, 0x10a, 0x1aa, 0x0c0, 0x1a9, 0x08d, 0x118,
};

/* System Card 3 palette transfer setup at $E515/$E579 and generated
 * transfer stub at $2286.
 * Bytes verified against syscard3.pce SHA-256
 * df4f75feebb95e53dfef72dea0787df743e3474ba046ff5a4cb88e34dda93ff1. */
static bool palette_setup_pc(uint16_t pc)
{
    switch (pc) {
    case 0xe515: case 0xe517: case 0xe51a: case 0xe51c: case 0xe51f:
    case 0xe522: case 0xe524: case 0xe527: case 0xe52a: case 0xe52c:
    case 0xe52f: case 0xe530: case 0xe531: case 0xe532: case 0xe533:
    case 0xe536: case 0xe537: case 0xe53a: case 0xe53d: case 0xe544:
    case 0xe547: case 0xe54d: case 0xe550: case 0xe552: case 0xe555:
    case 0xe556: case 0xe557: case 0xe558: case 0xe559: case 0xe55c:
    case 0xe55d: case 0xe560: case 0xe563: case 0xe56a: case 0xe56d:
    case 0xe56f: case 0xe575:
    case 0xe579: case 0xe580: case 0xe582: case 0xe585:
    case 0xe588: case 0xe58a: case 0xe58d: case 0xe58e: case 0xe58f:
    case 0xe590: case 0xe591: case 0xe594: case 0xe595: case 0xe598:
    case 0xe59b: case 0xe5a2: case 0xe5a5: case 0xe5ab: case 0xe5ae:
    case 0xe5b0: case 0xe5b3: case 0xe5b4: case 0xe5b5: case 0xe5b6:
    case 0xe5b7: case 0xe5ba: case 0xe5bb: case 0xe5be: case 0xe5c1:
    case 0xe5c8: case 0xe5cb: case 0xe5cd: case 0xe5d3: return true;
    default: return false;
    }
}
static bool palette_setup_step(NativeIrqAccess *o,TheronV1ColdCpu *c,unsigned *n)
{
    TheronV1SceneColdMappedBus *b =o->bus;
    uint8_t v=0;
    uint16_t pc=c->pc;
    bool alternate=pc>=0xe579;
    uint16_t p=alternate ? (uint16_t)(pc-0x5e) : pc;
    /* The alternate entry copies the three-byte TII opcode header and
     * initializes VCE before joining the same palette setup sequence. */
    if (pc==0xe579 || p==0xe53d || p==0xe563) {
        uint16_t src=pc==0xe579 ? 0xe5d7 : p==0xe53d ? 0x2220 : 0x2223;
        uint16_t dst=pc==0xe579 ? 0x2286 : 0x2287;
        unsigned count=pc==0xe579 ? 3u : 2u;
        for (unsigned i=0;i<count;i++)
            if (pc==0xe579 && !b->storage.system_rom) {
                static const uint8_t header[]={0x73,0xf3,0x04};
                v=header[i];
                if (!theron_v1_scene_cold_bus_write(b,(uint16_t)(dst+i),v)) return false;
            } else if (!theron_v1_scene_cold_bus_read(b,(uint16_t)(src+i),&v) ||
                !theron_v1_scene_cold_bus_write(b,(uint16_t)(dst+i),v)) return false;
        c->pc+=7; *n=17+6*count; return true;
    }
    if (pc==0xe580) { c->a=0x60; c->pc+=2; *n=2; return true; }
    if (pc==0xe582) {
        if (!theron_v1_scene_cold_bus_write(b,0x228d,c->a)) return false;
        c->pc+=3; *n=5; return true;
    }
    switch (p) {
    case 0xe515: c->a=0xe3; c->pc+=2; *n=2; break;
    case 0xe51a: c->a=4; c->pc+=2; *n=2; break;
    case 0xe522: c->a=0x60; c->pc+=2; *n=2; break;
    case 0xe517: case 0xe51c: case 0xe51f: case 0xe524:
    case 0xe53a: case 0xe560: {
        uint16_t addr=p==0xe517 ? 0x2286 : p==0xe51c ? 0x2289 :
            p==0xe51f ? 0x228a : p==0xe524 ? 0x228d : 0x228b;
        if (!theron_v1_scene_cold_bus_write(b,addr,c->a)) return false;
        c->pc+=3; *n=5; break;
    }
    case 0xe527: case 0xe54d:
        if (!theron_v1_scene_cold_bus_read(b,p==0xe527 ? 0x2222 : 0x2225,&c->a)) return false;
        c->p=(uint8_t)((c->p&~0x82u)|(c->a&0x80u)|(c->a ? 0u : 2u));
        c->pc+=3; *n=5; break;
    case 0xe52a: case 0xe550: {
        bool take=(c->p&2u)!=0;
        c->pc=take ? (uint16_t)(c->pc+2u+(p==0xe52a ? 0x21u : 0x23u)) :
            (uint16_t)(c->pc+2u);
        *n=take ? 4 : 2; break;
    }
    case 0xe52c: case 0xe552:
        if (!theron_v1_scene_cold_bus_write(b,0x228c,0)) return false;
        c->pc+=3; *n=5; break;
    case 0xe52f: case 0xe530: case 0xe531: case 0xe532: case 0xe536:
    case 0xe555: case 0xe556: case 0xe557: case 0xe558: case 0xe55c:
        c->p=(uint8_t)((c->p&~1u)|(c->a>>7)); c->a=(uint8_t)(c->a<<1);
        c->p=(uint8_t)((c->p&~0x82u)|(c->a&0x80u)|(c->a ? 0u : 2u));
        c->pc++; *n=2; break;
    case 0xe533: case 0xe537: case 0xe559: case 0xe55d: {
        if (!theron_v1_scene_cold_bus_read(b,0x228c,&v)) return false;
        unsigned val=(unsigned)v*2u+(c->p&1u); v=(uint8_t)val;
        if (!theron_v1_scene_cold_bus_write(b,0x228c,v)) return false;
        c->p=(uint8_t)((c->p&~0x83u)|(val>255u ? 1u : 0u)|(v&0x80u)|(v ? 0u : 2u));
        c->pc+=3; *n=7; break;
    }
    case 0xe544: case 0xe547: case 0xe56a: case 0xe575: {
        uint16_t addr=p==0xe544 ? 0x0402 : p==0xe547 ? 0x0403 :
            p==0xe56a ? 0x0402 : 0x221f;
        if (!theron_v1_scene_cold_bus_write(b,addr,0)) return false;
        c->pc+=3; *n=5; break;
    }
    case 0xe56d: c->a=1; c->pc+=2; *n=2; break;
    case 0xe56f:
        if (!theron_v1_scene_cold_bus_write(b,0x0403,c->a)) return false;
        c->pc+=3; *n=5; break;
    default: return false;
    }
    return true;
}

static int irq1_step(NativeIrqAccess *o,
    TheronV1NativeResetIrqEntry *entry,uint64_t budget)
{
    if (!o || !entry || !entry->entered || o->faulted) return -1;
    uint64_t ratio=o->speed==THERON_CPU_CLOCK_HIGH ? 3u : 12u;
    if (entry->remaining_master) {
        uint64_t used=0;
        TheronV1HostAudioClockResult r=theron_v1_host_audio_clock_advance(
            o->audio,entry->remaining_master,budget,&used);
        entry->remaining_master-=used;
        return r==THERON_V1_CLOCK_BRIDGE_ADVANCED && !entry->remaining_master ? 0 :
            r==THERON_V1_CLOCK_BRIDGE_FRAME ? 0 : -1;
    }
    if (entry->dispatched || entry->completed) return 1;
    TheronV1ColdCpu c=*o->cpu;
    uint8_t v=0;
    unsigned n=0;
    /* Preflight maximum instruction time before touching hardware. */
    if (!theron_v1_host_line_clock_can_advance(o->audio->line,35u*ratio,budget)) return -1;
    TheronV1AdpcmSchedule probe=*o->audio->audio;
    if (theron_v1_adpcm_schedule_advance(&probe,35u*ratio)!=THERON_V1_ADPCM_ADVANCE_OK)
        return -1;
    if (entry->transfer_phase) {
        uint16_t dst=entry->transfer_destination;
        if (entry->transfer_mode==0xe3) {
            dst=(uint16_t)(entry->transfer_destination+((entry->transfer_phase-1u)&1u));
        }
        if (entry->reset_palette) {
            uint16_t offset=(uint16_t)(entry->transfer_source-0xc800u);
            if (offset>=128u || o->bus->mpr[6]!=1 || dst!=(uint16_t)(0x0404u+(offset&1u)))
                return -1;
            uint16_t color=reset_vce_colors[offset/2u];
            v=(uint8_t)((offset&1u) ? color>>8 : color);
        } else if (!theron_v1_scene_cold_bus_read(o->bus,entry->transfer_source,&v)) {
            return -1;
        }
        if (!theron_v1_scene_cold_bus_write(o->bus,dst,v)) return -1;
        entry->transfer_source++;
        if (entry->transfer_mode==0x73) entry->transfer_destination++;
        /* TIA starts at destination, alternating +0/+1. */
        if (entry->transfer_mode==0xe3) entry->transfer_phase=entry->transfer_phase==1 ? 2 : 1;
        if (!--entry->transfer_left) { entry->transfer_phase=0; c.pc=0x228d; }
        n=6; goto advance;
    }
    if (c.pc==0x2286) {
        uint8_t bytes[8];
        for (unsigned i=0;i<sizeof bytes;i++)
            if (!theron_v1_scene_cold_bus_read(o->bus,(uint16_t)(0x2286u+i),&bytes[i])) return -1;
        if ((bytes[0]!=0xe3 && bytes[0]!=0x73) || bytes[7]!=0x60) return -1;
        entry->transfer_mode=bytes[0];
        entry->transfer_source=(uint16_t)(bytes[1]|((uint16_t)bytes[2]<<8));
        entry->transfer_destination=(uint16_t)(bytes[3]|((uint16_t)bytes[4]<<8));
        entry->transfer_left=(uint32_t)(bytes[5]|((uint16_t)bytes[6]<<8));
        if (!entry->transfer_left) entry->transfer_left=65536u;
        entry->reset_palette=!o->bus->storage.system_rom && o->bus->mpr[6]==1 &&
            entry->transfer_mode==0xe3 && entry->transfer_source==0xc800 &&
            entry->transfer_destination==0x0404 && entry->transfer_left==128;
        entry->transfer_phase=1; n=17; goto advance;
    }
    if (c.pc==0x228d) {
        uint8_t lo,hi;
        if (!theron_v1_scene_cold_bus_read(o->bus,(uint16_t)(0x2100u|(uint8_t)(c.sp+1u)),&lo) ||
            !theron_v1_scene_cold_bus_read(o->bus,(uint16_t)(0x2100u|(uint8_t)(c.sp+2u)),&hi))
            return -1;
        uint16_t ret=(uint16_t)(lo|((uint16_t)hi<<8));
        if (ret!=0xe54c && ret!=0xe574 && ret!=0xe5aa && ret!=0xe5d2) return -1;
        c.sp=(uint8_t)(c.sp+2u); c.pc=(uint16_t)(ret+1u); n=7; goto advance;
    }
    if (c.pc>=0xe49a && c.pc<=0xe503) {
        TheronV1NativeReset source={.bus=o->bus,.cpu=&c,.bound=true};
        bool high=false;
        TheronV1NativeResetResult sr=theron_v1_native_reset_step(&source,&n,&high);
        if (sr!=THERON_NATIVE_RESET_STEP || high) return -1;
        entry->dispatched=source.poll_dispatched;
        goto advance;
    }
    if (palette_setup_pc(c.pc)) {
        if (!palette_setup_step(o,&c,&n)) return -1;
        goto advance;
    }
    switch (c.pc) {
    case 0xe870:
        if (!theron_v1_scene_cold_bus_read(o->bus,0x20f5,&v)) return -1;
        c.pc=(v&2u) ? 0xe86d : 0xe873; n=(v&2u) ? 8 : 6; break;
    case 0xe873: case 0xe874: case 0xe875:
        if (!irq_push(o,c.pc==0xe873 ? c.a : c.pc==0xe874 ? c.x : c.y)) return -1;
        c.sp=o->cpu->sp;
        c.pc++; n=3; break;
    case 0xe876:
        if (!theron_v1_scene_cold_bus_read(o->bus,0,&c.a)) return -1;
        c.p=(uint8_t)((c.p&~0x82u)|(c.a&0x80u)|(c.a ? 0u : 2u));
        c.pc+=3; n=5; break;
    case 0xe879:
        if (!theron_v1_scene_cold_bus_write(o->bus,0x20f6,c.a)) return -1;
        c.pc+=2; n=4; break;
    case 0xe87b:
        if (!theron_v1_scene_cold_bus_read(o->bus,0x20f6,&v)) return -1;
        c.pc=(v&0x20u) ? 0xe87e : 0xe8b9; n=(v&0x20u) ? 6 : 8; break;
    case 0xe87e:
        if (!theron_v1_scene_cold_bus_write(o->bus,0,5)) return -1;
        c.pc+=2; n=4; break;
    case 0xe880: case 0xe885:
        if (!theron_v1_scene_cold_bus_read(o->bus,c.pc==0xe880 ? 0x20f3 : 0x20f4,&c.a)) return -1;
        c.p=(uint8_t)((c.p&~0x82u)|(c.a&0x80u)|(c.a ? 0u : 2u));
        c.pc+=2; n=4; break;
    case 0xe882: case 0xe887:
        if (!theron_v1_scene_cold_bus_write(o->bus,c.pc==0xe882 ? 2 : 3,c.a)) return -1;
        c.pc+=3; n=5; break;
    case 0xe88a:
        if (!theron_v1_scene_cold_bus_read(o->bus,0x2241,&v)) return -1;
        v++; if (!theron_v1_scene_cold_bus_write(o->bus,0x2241,v)) return -1;
        c.p=(uint8_t)((c.p&~0x82u)|(v&0x80u)|(v ? 0u : 2u));
        c.pc+=3; n=7; break;
    case 0xe88d:
        if (!theron_v1_scene_cold_bus_read(o->bus,0x20f5,&v)) return -1;
        c.pc=(v&0x20u) ? 0xe8b4 : 0xe890; n=(v&0x20u) ? 8 : 6; break;
    case 0xe890:
        /* ST0 #$07 selects the horizontal scroll register before TIA. */
        if (!theron_v1_scene_cold_bus_write(o->bus,0,7)) return -1;
        c.pc+=2; n=4; break;
    case 0xe892: case 0xe89b: {
        uint16_t src=c.pc==0xe892 ? 0x220c : 0x2210;
        if (!irq_push(o,c.y) || !irq_push(o,c.a) || !irq_push(o,c.x)) return -1;
        for (unsigned i=0;i<2;i++) {
            if (!theron_v1_scene_cold_bus_read(o->bus,src+i,&v) ||
                !theron_v1_scene_cold_bus_write(o->bus,2+i,v)) return -1;
        }
        uint8_t x,a,y;
        if (!theron_v1_scene_cold_bus_read(o->bus,0x2100u|++o->cpu->sp,&x) ||
            !theron_v1_scene_cold_bus_read(o->bus,0x2100u|++o->cpu->sp,&a) ||
            !theron_v1_scene_cold_bus_read(o->bus,0x2100u|++o->cpu->sp,&y)) return -1;
        c.sp=o->cpu->sp; c.x=x; c.a=a; c.y=y; c.pc+=7; n=29; break;
    }
    case 0xe899:
        if (!theron_v1_scene_cold_bus_write(o->bus,0,8)) return -1;
        c.pc+=2; n=4; break;
    case 0xe8a2:
        if (!irq_push(o,0xe8) || !irq_push(o,0xa4)) return -1;
        c.sp=o->cpu->sp; c.pc=0xe509; n=7; break;
    case 0xe509:
        if (!theron_v1_scene_cold_bus_read(o->bus,0x221f,&c.a)) return -1;
        c.p=(uint8_t)((c.p&~0x82u)|(c.a&0x80u)|(c.a ? 0u : 2u));
        c.pc+=3; n=5; break;
    case 0xe50c: c.pc=(c.p&2u) ? 0xe50e : 0xe50f; n=(c.p&2u) ? 2 : 4; break;
    case 0xe50e: case 0xe578: case 0xe5d6: {
        uint8_t lo,hi;
        if (!theron_v1_scene_cold_bus_read(o->bus,0x2100u|++c.sp,&lo) ||
            !theron_v1_scene_cold_bus_read(o->bus,0x2100u|++c.sp,&hi)) return -1;
        c.pc=(uint16_t)(((uint16_t)hi<<8|lo)+1u); n=7; break;
    }
    case 0xe50f:
        c.a&=1u; c.p=(uint8_t)((c.p&~0x82u)|(c.a ? 0u : 2u));
        c.pc+=2; n=2; break;
    case 0xe511: c.pc=(c.p&2u) ? 0xe515 : 0xe513; n=(c.p&2u) ? 4 : 2; break;
    case 0xe513: c.pc=0xe579; n=4; break;
    case 0xe8a5:
        if (!theron_v1_scene_cold_bus_read(o->bus,0x2249,&v)) return -1;
        v++; if (!theron_v1_scene_cold_bus_write(o->bus,0x2249,v)) return -1;
        c.p=(uint8_t)((c.p&~0x82u)|(v&0x80u)|(v ? 0u : 2u));
        c.pc+=3; n=7; break;
    case 0xe8a8:
        if (!theron_v1_scene_cold_bus_read(o->bus,0x20e7,&c.a)) return -1;
        c.p=(uint8_t)((c.p&~0x82u)|(c.a&0x80u)|(c.a ? 0u : 2u));
        c.pc+=2; n=4; break;
    case 0xe8aa:
        v=(uint8_t)(c.a-1u);
        c.p=(uint8_t)((c.p&~0x83u)|(v&0x80u)|(v ? 0u : 2u)|(c.a>=1u ? 1u : 0u));
        c.pc+=2; n=2; break;
    case 0xe8ac: c.pc=(c.p&2u) ? 0xe8ae : 0xe8b1; n=(c.p&2u) ? 2 : 4; break;
    case 0xe8ae: case 0xe8b1: {
        uint16_t ret=c.pc==0xe8ae ? 0xe8b0 : 0xe8b3;
        uint16_t dst=c.pc==0xe8ae ? 0xe6cf : 0xe49a;
        if (!irq_push(o,ret>>8) || !irq_push(o,(uint8_t)ret)) return -1;
        c.sp=o->cpu->sp; c.pc=dst; n=7; break;
    }
    case 0xe49a: case 0xe49f: case 0xe4a5:
        c.a=c.pc==0xe49f ? 3 : 1;
        c.p=(uint8_t)((c.p&~0x82u)|(c.a&0x80u)|(c.a ? 0u : 2u));
        c.pc+=2; n=2; break;
    case 0xe49c: case 0xe4a1: case 0xe4a7:
        if (!theron_v1_scene_cold_bus_write(o->bus,0x1000,c.a)) return -1;
        c.pc+=3; n=5; break;
    case 0xe4a4: c.a=0; c.pc++; n=2; break;
    case 0xe4aa: if (!irq_push(o,c.a)) return -1;
        c.sp=o->cpu->sp; c.pc++; n=3; break;
    case 0xe4ab:
        if (!theron_v1_scene_cold_bus_read(o->bus,0x2100u|++c.sp,&c.a)) return -1;
        c.p=(uint8_t)((c.p&~0x82u)|(c.a&0x80u)|(c.a ? 0u : 2u));
        c.pc++; n=4; break;
    case 0xe4ac: case 0xe4ad: c.pc++; n=2; break;
    case 0xe6cf: case 0xe6d2: case 0xe6d5:
        c.a=o->bus->mpr[c.pc==0xe6cf ? 4 : c.pc==0xe6d2 ? 5 : 6];
        c.pc+=2; n=4; break;
    case 0xe6d1: case 0xe6d4: case 0xe6d7:
        if (!irq_push(o,c.a)) return -1;
        c.sp=o->cpu->sp; c.pc++; n=3; break;
    case 0xe6d8: case 0xe6dd:
        if (!theron_v1_scene_cold_bus_read(o->bus,c.pc==0xe6d8 ? 0x22eb : 0x22ec,&c.a)) return -1;
        c.p=(uint8_t)((c.p&~0x82u)|(c.a&0x80u)|(c.a ? 0u : 2u));
        c.pc+=3; n=5; break;
    case 0xe6db: case 0xe6e0: case 0xe6e4:
        o->bus->mpr[c.pc==0xe6db ? 4 : c.pc==0xe6e0 ? 5 : 6]=c.a;
        c.pc+=2; n=5; break;
    case 0xe6e2: c.a=2;
        c.p=(uint8_t)((c.p&~0x82u)|(c.a&0x80u)|(c.a ? 0u : 2u));
        c.pc+=2; n=2; break;
    case 0xe6e6: case 0xe6fa: case 0xe710: case 0xe716: case 0xe72c: {
        uint16_t a=c.pc==0xe6e6 || c.pc==0xe6fa ? 0x22df :
            c.pc==0xe710 ? 0x20e7 : c.pc==0xe716 ? 0x22d4 : 0x22ed;
        if (!theron_v1_scene_cold_bus_read(o->bus,a,&c.a)) return -1;
        c.p=(uint8_t)((c.p&~0x82u)|(c.a&0x80u)|(c.a ? 0u : 2u));
        c.pc+=a==0x20e7 ? 2 : 3; n=a==0x20e7 ? 4 : 5; break;
    }
    case 0xe6e9: c.pc=(c.p&2u) ? 0xe6fa : 0xe6eb; n=(c.p&2u) ? 4 : 2; break;
    case 0xe6eb: case 0xe701: {
        uint16_t ret=c.pc==0xe6eb ? 0xe6ed : 0xe703;
        if (!irq_push(o,ret>>8) || !irq_push(o,(uint8_t)ret)) return -1;
        c.sp=o->cpu->sp; c.pc=ret==0xe6ed ? 0xcd12 : 0xc2ef; n=7; break;
    }
    case 0xe6ee: case 0xe704:
        v=c.a; c.p=(uint8_t)((c.p&~0x83u)|(v&0x80u)|(v ? 0u : 3u));
        c.pc+=2; n=2; break;
    case 0xe6f0: case 0xe706: {
        bool take=!(c.p&2u);
        c.pc=take ? (c.pc==0xe6f0 ? 0xe6fa : 0xe710) : (uint16_t)(c.pc+2);
        n=take ? 4 : 2; break;
    }
    case 0xe6f2: case 0xe708:
        if (!theron_v1_scene_cold_bus_read(o->bus,0x22de,&c.a)) return -1;
        c.p=(uint8_t)((c.p&~0x82u)|(c.a&0x80u)|(c.a ? 0u : 2u));
        c.pc+=3; n=5; break;
    case 0xe6f5: case 0xe70b:
        c.a|=c.pc==0xe6f5 ? 0x40u : 0x80u;
        c.p=(uint8_t)((c.p&~0x82u)|(c.a&0x80u)|(c.a ? 0u : 2u));
        c.pc+=2; n=2; break;
    case 0xe6f7: case 0xe70d:
        if (!theron_v1_scene_cold_bus_write(o->bus,0x22de,c.a)) return -1;
        c.pc+=3; n=5; break;
    case 0xe6fd: {
        v=(uint8_t)(c.a-1u); c.p=(uint8_t)((c.p&~0x83u)|(v&0x80u)|(v ? 0u : 2u)|(c.a>=1 ? 1u : 0u));
        c.pc+=2; n=2; break;
    }
    case 0xe6ff: c.pc=(c.p&2u) ? 0xe710 : 0xe701; n=(c.p&2u) ? 4 : 2; break;
    case 0xe712: c.a&=1u;
        c.p=(uint8_t)((c.p&~0x82u)|(c.a ? 0u : 2u)); c.pc+=2; n=2; break;
    case 0xe714: c.pc=(c.p&2u) ? 0xe716 : 0xe723; n=(c.p&2u) ? 2 : 4; break;
    case 0xe719: c.pc=(c.p&0x80u) ? 0xe723 : 0xe71b; n=(c.p&0x80u) ? 4 : 2; break;
    case 0xe71b:
        if (!theron_v1_scene_cold_bus_write(o->bus,0x0c00,c.a)) return -1;
        c.pc+=3; n=5; break;
    case 0xe71e: c.a|=0x80u; c.p=(uint8_t)((c.p&~0x82u)|0x80u); c.pc+=2; n=2; break;
    case 0xe720:
        if (!theron_v1_scene_cold_bus_write(o->bus,0x22d4,c.a)) return -1;
        c.pc+=3; n=5; break;
    case 0xe723: case 0xe726: case 0xe729:
        if (!theron_v1_scene_cold_bus_read(o->bus,0x2100u|++c.sp,&c.a)) return -1;
        c.p=(uint8_t)((c.p&~0x82u)|(c.a&0x80u)|(c.a ? 0u : 2u));
        c.pc++; n=4; break;
    case 0xe724: case 0xe727: case 0xe72a:
        o->bus->mpr[c.pc==0xe724 ? 6 : c.pc==0xe727 ? 5 : 4]=c.a;
        c.pc+=2; n=5; break;
    case 0xe72f:
        if (!theron_v1_scene_cold_bus_write(o->bus,0x0800,c.a)) return -1;
        c.pc+=3; n=5; break;
    case 0xe732: {
        uint8_t lo,hi;
        if (!theron_v1_scene_cold_bus_read(o->bus,0x2100u|++c.sp,&lo) ||
            !theron_v1_scene_cold_bus_read(o->bus,0x2100u|++c.sp,&hi)) return -1;
        c.pc=(uint16_t)(((uint16_t)hi<<8|lo)+1u); n=7; break;
    }
    case 0xe8b4: case 0xe8b9: case 0xe8bc: case 0xe8d5: {
        uint16_t a=c.pc==0xe8b9 ? 0x20f6 : 0x20f5;
        if (!theron_v1_scene_cold_bus_read(o->bus,a,&v)) return -1;
        bool take=c.pc==0xe8b4 ? !(v&0x10u) :
            c.pc==0xe8b9 ? !(v&4u) : c.pc==0xe8bc ? (v&0x80u)!=0 : !(v&0x40u);
        uint16_t target=c.pc==0xe8b4 ? 0xe8b9 : c.pc==0xe8b9 ? 0xe8da :
            c.pc==0xe8bc ? 0xe8d5 : 0xe8da;
        c.pc=take ? target : (uint16_t)(c.pc+3); n=take ? 8 : 6; break;
    }
    case 0xe8b7: case 0xe8bf: case 0xe8c1: case 0xe8d8: {
        uint16_t ret=(uint16_t)(c.pc+1);
        uint16_t dst=c.pc==0xe8b7 ? 0xe86a : c.pc==0xe8d8 ? 0xe867 : 0xe866;
        if (!irq_push(o,ret>>8) || !irq_push(o,(uint8_t)ret)) return -1;
        c.sp=o->cpu->sp; c.pc=dst; n=8; break;
    }
    case 0xe866: {
        uint8_t lo,hi;
        if (!theron_v1_scene_cold_bus_read(o->bus,0x2100u|++c.sp,&lo) ||
            !theron_v1_scene_cold_bus_read(o->bus,0x2100u|++c.sp,&hi)) return -1;
        c.pc=(uint16_t)(((uint16_t)hi<<8|lo)+1u); n=7; break;
    }
    case 0xe8c3: case 0xe8cc:
        if (!theron_v1_scene_cold_bus_write(o->bus,0,c.pc==0xe8c3 ? 7 : 8)) return -1;
        c.pc+=2; n=4; break;
    case 0xe8c5: case 0xe8ce: {
        uint16_t src=c.pc==0xe8c5 ? 0x220e : 0x2212;
        if (!irq_push(o,c.y) || !irq_push(o,c.a) || !irq_push(o,c.x)) return -1;
        for (unsigned i=0;i<2;i++) {
            if (!theron_v1_scene_cold_bus_read(o->bus,src+i,&v) ||
                !theron_v1_scene_cold_bus_write(o->bus,2+i,v)) return -1;
        }
        uint8_t x,a,y;
        if (!theron_v1_scene_cold_bus_read(o->bus,0x2100u|++o->cpu->sp,&x) ||
            !theron_v1_scene_cold_bus_read(o->bus,0x2100u|++o->cpu->sp,&a) ||
            !theron_v1_scene_cold_bus_read(o->bus,0x2100u|++o->cpu->sp,&y)) return -1;
        c.sp=o->cpu->sp; c.x=x; c.a=a; c.y=y; c.pc+=7; n=29; break;
    }
    case 0xe8da:
        if (!theron_v1_scene_cold_bus_read(o->bus,0x20f7,&c.a)) return -1;
        c.p=(uint8_t)((c.p&~0x82u)|(c.a&0x80u)|(c.a ? 0u : 2u));
        c.pc+=2; n=4; break;
    case 0xe8dc:
        if (!theron_v1_scene_cold_bus_write(o->bus,0,c.a)) return -1;
        c.pc+=3; n=5; break;
    case 0xe8df: case 0xe8e0: case 0xe8e1:
        if (!theron_v1_scene_cold_bus_read(o->bus,0x2100u|++c.sp,&v)) return -1;
        if (c.pc==0xe8df) c.y=v; else if (c.pc==0xe8e0) c.x=v; else c.a=v;
        c.p=(uint8_t)((c.p&~0x82u)|(v&0x80u)|(v ? 0u : 2u));
        c.pc++; n=4; break;
    case 0xe867: case 0xe86a: case 0xe86d: {
        /* System Card indirect IRQ vectors are live RAM words. */
        uint16_t a=c.pc==0xe867 ? 0x220a : c.pc==0xe86a ? 0x2208 : 0x2202;
        uint8_t lo,hi;
        if (!theron_v1_scene_cold_bus_read(o->bus,a,&lo) ||
            !theron_v1_scene_cold_bus_read(o->bus,a+1,&hi)) return -1;
        c.pc=(uint16_t)(lo|((uint16_t)hi<<8)); n=7;
        entry->dispatched=true; break;
    }
    case 0xe54a: case 0xe572: case 0xe5a8: case 0xe5d0: {
        uint16_t ret=(uint16_t)(c.pc+2u);
        if (!theron_v1_scene_cold_bus_write(o->bus,(uint16_t)(0x2100u|c.sp),(uint8_t)(ret>>8)) ||
            !theron_v1_scene_cold_bus_write(o->bus,(uint16_t)(0x2100u|(uint8_t)(c.sp-1u)),(uint8_t)ret))
            return -1;
        c.sp=(uint8_t)(c.sp-2u); c.pc=0x2286; n=7; break;
    }
    case 0xe8e2: {
        uint8_t p,lo,hi;
        if (!theron_v1_scene_cold_bus_read(o->bus,(uint16_t)(0x2100u|++c.sp),&p) ||
            !theron_v1_scene_cold_bus_read(o->bus,(uint16_t)(0x2100u|++c.sp),&lo) ||
            !theron_v1_scene_cold_bus_read(o->bus,(uint16_t)(0x2100u|++c.sp),&hi))
            return -1;
        c.p=p; c.pc=(uint16_t)(lo|((uint16_t)hi<<8)); n=7;
        entry->completed=true; break;
    }
    case 0xcd12: case 0xc2ef: case 0xe4e0: return 1;
    default: return -1;
    }
advance:
    *o->cpu=c;
    entry->remaining_master=n*ratio;
    uint64_t used=0;
    TheronV1HostAudioClockResult r=theron_v1_host_audio_clock_advance(
        o->audio,entry->remaining_master,budget,&used);
    entry->remaining_master-=used;
    if (r!=THERON_V1_CLOCK_BRIDGE_ADVANCED && r!=THERON_V1_CLOCK_BRIDGE_FRAME) {
        o->faulted=true; return -1;
    }
    return 0;
}

int theron_v1_native_irq1_step_live(TheronV1SceneColdMappedBus *bus,
    TheronV1ColdCpu *cpu,TheronV1HostAudioClockBridge *audio,
    TheronV1CpuClockSpeed speed,TheronV1NativeResetIrqEntry *entry,uint64_t budget)
{
    if (!bus || !bus->bound || !cpu || !audio || !audio->line || !audio->audio ||
        (speed!=THERON_CPU_CLOCK_HIGH && speed!=THERON_CPU_CLOCK_LOW)) return -1;
    NativeIrqAccess access={bus,cpu,audio,speed,false};
    return irq1_step(&access,entry,budget);
}

int theron_v1_native_reset_irq1_step(TheronV1NativePowerOn *o,
    TheronV1NativeResetIrqEntry *entry,uint64_t budget)
{
    if (!o || o->reset.faulted) return -1;
    /* The reset caller retains its existing RTI restoration owner. */
    if (entry && entry->entered && !entry->remaining_master && o->cpu.pc==0xe8e2)
        return 1;
    NativeIrqAccess access={&o->bus,&o->cpu,&o->audio,o->reset.speed,false};
    int r=irq1_step(&access,entry,budget);
    if (access.faulted) o->reset.faulted=true;
    return r;
}
