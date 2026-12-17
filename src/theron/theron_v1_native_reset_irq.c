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

int theron_v1_native_reset_irq1_step(TheronV1NativePowerOn *o,
    TheronV1NativeResetIrqEntry *entry,uint64_t budget)
{
    if (!o || !entry || !entry->entered || o->reset.faulted) return -1;
    uint64_t ratio=o->reset.speed==THERON_CPU_CLOCK_HIGH ? 3u : 12u;
    if (entry->remaining_master) {
        uint64_t used=0;
        TheronV1HostAudioClockResult r=theron_v1_host_audio_clock_advance(
            &o->audio,entry->remaining_master,budget,&used);
        entry->remaining_master-=used;
        return r==THERON_V1_CLOCK_BRIDGE_ADVANCED && !entry->remaining_master ? 0 :
            r==THERON_V1_CLOCK_BRIDGE_FRAME ? 0 : -1;
    }
    if (entry->dispatched) return 1;
    TheronV1ColdCpu c=o->cpu;
    uint8_t v=0;
    unsigned n=0;
    /* Preflight maximum instruction time before touching hardware. */
    if (!theron_v1_host_line_clock_can_advance(&o->line,29u*ratio,budget)) return -1;
    TheronV1AdpcmSchedule probe=*o->audio.audio;
    if (theron_v1_adpcm_schedule_advance(&probe,29u*ratio)!=THERON_V1_ADPCM_ADVANCE_OK)
        return -1;
    if (c.pc>=0xe49a && c.pc<=0xe503) {
        TheronV1NativeReset source={.bus=&o->bus,.cpu=&c,.bound=true};
        bool high=false;
        TheronV1NativeResetResult sr=theron_v1_native_reset_step(&source,&n,&high);
        if (sr!=THERON_NATIVE_RESET_STEP || high) return -1;
        entry->dispatched=source.poll_dispatched;
        goto advance;
    }
    switch (c.pc) {
    case 0xe870:
        if (!theron_v1_scene_cold_bus_read(&o->bus,0x20f5,&v)) return -1;
        c.pc=(v&2u) ? 0xe86d : 0xe873; n=(v&2u) ? 8 : 6; break;
    case 0xe873: case 0xe874: case 0xe875:
        if (!push(o,c.pc==0xe873 ? c.a : c.pc==0xe874 ? c.x : c.y)) return -1;
        c.sp=o->cpu.sp;
        c.pc++; n=3; break;
    case 0xe876:
        if (!theron_v1_scene_cold_bus_read(&o->bus,0,&c.a)) return -1;
        c.p=(uint8_t)((c.p&~0x82u)|(c.a&0x80u)|(c.a ? 0u : 2u));
        c.pc+=3; n=5; break;
    case 0xe879:
        if (!theron_v1_scene_cold_bus_write(&o->bus,0x20f6,c.a)) return -1;
        c.pc+=2; n=4; break;
    case 0xe87b:
        if (!theron_v1_scene_cold_bus_read(&o->bus,0x20f6,&v)) return -1;
        c.pc=(v&0x20u) ? 0xe87e : 0xe8b9; n=(v&0x20u) ? 6 : 8; break;
    case 0xe87e:
        if (!theron_v1_scene_cold_bus_write(&o->bus,0,5)) return -1;
        c.pc+=2; n=4; break;
    case 0xe880: case 0xe885:
        if (!theron_v1_scene_cold_bus_read(&o->bus,c.pc==0xe880 ? 0x20f3 : 0x20f4,&c.a)) return -1;
        c.p=(uint8_t)((c.p&~0x82u)|(c.a&0x80u)|(c.a ? 0u : 2u));
        c.pc+=2; n=4; break;
    case 0xe882: case 0xe887:
        if (!theron_v1_scene_cold_bus_write(&o->bus,c.pc==0xe882 ? 2 : 3,c.a)) return -1;
        c.pc+=3; n=5; break;
    case 0xe88a:
        if (!theron_v1_scene_cold_bus_read(&o->bus,0x2241,&v)) return -1;
        v++; if (!theron_v1_scene_cold_bus_write(&o->bus,0x2241,v)) return -1;
        c.p=(uint8_t)((c.p&~0x82u)|(v&0x80u)|(v ? 0u : 2u));
        c.pc+=3; n=7; break;
    case 0xe88d:
        if (!theron_v1_scene_cold_bus_read(&o->bus,0x20f5,&v)) return -1;
        c.pc=(v&0x20u) ? 0xe8b4 : 0xe890; n=(v&0x20u) ? 8 : 6; break;
    case 0xe890:
        /* ST0 #$07 selects the horizontal scroll register before TIA. */
        if (!theron_v1_scene_cold_bus_write(&o->bus,0,7)) return -1;
        c.pc+=2; n=4; break;
    case 0xe892: case 0xe89b: {
        uint16_t src=c.pc==0xe892 ? 0x220c : 0x2210;
        if (!push(o,c.y) || !push(o,c.a) || !push(o,c.x)) return -1;
        for (unsigned i=0;i<2;i++) {
            if (!theron_v1_scene_cold_bus_read(&o->bus,src+i,&v) ||
                !theron_v1_scene_cold_bus_write(&o->bus,2+i,v)) return -1;
        }
        uint8_t x,a,y;
        if (!theron_v1_scene_cold_bus_read(&o->bus,0x2100u|++o->cpu.sp,&x) ||
            !theron_v1_scene_cold_bus_read(&o->bus,0x2100u|++o->cpu.sp,&a) ||
            !theron_v1_scene_cold_bus_read(&o->bus,0x2100u|++o->cpu.sp,&y)) return -1;
        c.sp=o->cpu.sp; c.x=x; c.a=a; c.y=y; c.pc+=7; n=29; break;
    }
    case 0xe899:
        if (!theron_v1_scene_cold_bus_write(&o->bus,0,8)) return -1;
        c.pc+=2; n=4; break;
    case 0xe8a2:
        if (!push(o,0xe8) || !push(o,0xa4)) return -1;
        c.sp=o->cpu.sp; c.pc=0xe509; n=7; break;
    case 0xe509:
        if (!theron_v1_scene_cold_bus_read(&o->bus,0x221f,&c.a)) return -1;
        c.p=(uint8_t)((c.p&~0x82u)|(c.a&0x80u)|(c.a ? 0u : 2u));
        c.pc+=3; n=5; break;
    case 0xe50c: c.pc=(c.p&2u) ? 0xe50e : 0xe50f; n=(c.p&2u) ? 2 : 4; break;
    case 0xe50e: {
        uint8_t lo,hi;
        if (!theron_v1_scene_cold_bus_read(&o->bus,0x2100u|++c.sp,&lo) ||
            !theron_v1_scene_cold_bus_read(&o->bus,0x2100u|++c.sp,&hi)) return -1;
        c.pc=(uint16_t)(((uint16_t)hi<<8|lo)+1u); n=7; break;
    }
    case 0xe50f:
        c.a&=1u; c.p=(uint8_t)((c.p&~0x82u)|(c.a ? 0u : 2u));
        c.pc+=2; n=2; break;
    case 0xe511: c.pc=(c.p&2u) ? 0xe515 : 0xe513; n=(c.p&2u) ? 4 : 2; break;
    case 0xe513: c.pc=0xe579; n=4; break;
    case 0xe8a5:
        if (!theron_v1_scene_cold_bus_read(&o->bus,0x2249,&v)) return -1;
        v++; if (!theron_v1_scene_cold_bus_write(&o->bus,0x2249,v)) return -1;
        c.p=(uint8_t)((c.p&~0x82u)|(v&0x80u)|(v ? 0u : 2u));
        c.pc+=3; n=7; break;
    case 0xe8a8:
        if (!theron_v1_scene_cold_bus_read(&o->bus,0x20e7,&c.a)) return -1;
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
        if (!push(o,ret>>8) || !push(o,(uint8_t)ret)) return -1;
        c.sp=o->cpu.sp; c.pc=dst; n=7; break;
    }
    case 0xe49a: case 0xe49f: case 0xe4a5:
        c.a=c.pc==0xe49f ? 3 : 1;
        c.p=(uint8_t)((c.p&~0x82u)|(c.a&0x80u)|(c.a ? 0u : 2u));
        c.pc+=2; n=2; break;
    case 0xe49c: case 0xe4a1: case 0xe4a7:
        if (!theron_v1_scene_cold_bus_write(&o->bus,0x1000,c.a)) return -1;
        c.pc+=3; n=5; break;
    case 0xe4a4: c.a=0; c.pc++; n=2; break;
    case 0xe4aa: if (!push(o,c.a)) return -1;
        c.sp=o->cpu.sp; c.pc++; n=3; break;
    case 0xe4ab:
        if (!theron_v1_scene_cold_bus_read(&o->bus,0x2100u|++c.sp,&c.a)) return -1;
        c.p=(uint8_t)((c.p&~0x82u)|(c.a&0x80u)|(c.a ? 0u : 2u));
        c.pc++; n=4; break;
    case 0xe4ac: case 0xe4ad: c.pc++; n=2; break;
    case 0xe6cf: case 0xe6d2: case 0xe6d5:
        c.a=o->bus.mpr[c.pc==0xe6cf ? 4 : c.pc==0xe6d2 ? 5 : 6];
        c.pc+=2; n=4; break;
    case 0xe6d1: case 0xe6d4: case 0xe6d7:
        if (!push(o,c.a)) return -1;
        c.sp=o->cpu.sp; c.pc++; n=3; break;
    case 0xe6d8: case 0xe6dd:
        if (!theron_v1_scene_cold_bus_read(&o->bus,c.pc==0xe6d8 ? 0x22eb : 0x22ec,&c.a)) return -1;
        c.p=(uint8_t)((c.p&~0x82u)|(c.a&0x80u)|(c.a ? 0u : 2u));
        c.pc+=3; n=5; break;
    case 0xe6db: case 0xe6e0: case 0xe6e4:
        o->bus.mpr[c.pc==0xe6db ? 4 : c.pc==0xe6e0 ? 5 : 6]=c.a;
        c.pc+=2; n=5; break;
    case 0xe6e2: c.a=2;
        c.p=(uint8_t)((c.p&~0x82u)|(c.a&0x80u)|(c.a ? 0u : 2u));
        c.pc+=2; n=2; break;
    case 0xe6e6: case 0xe6fa: case 0xe710: case 0xe716: case 0xe72c: {
        uint16_t a=c.pc==0xe6e6 || c.pc==0xe6fa ? 0x22df :
            c.pc==0xe710 ? 0x20e7 : c.pc==0xe716 ? 0x22d4 : 0x22ed;
        if (!theron_v1_scene_cold_bus_read(&o->bus,a,&c.a)) return -1;
        c.p=(uint8_t)((c.p&~0x82u)|(c.a&0x80u)|(c.a ? 0u : 2u));
        c.pc+=a==0x20e7 ? 2 : 3; n=a==0x20e7 ? 4 : 5; break;
    }
    case 0xe6e9: c.pc=(c.p&2u) ? 0xe6fa : 0xe6eb; n=(c.p&2u) ? 4 : 2; break;
    case 0xe6eb: case 0xe701: {
        uint16_t ret=c.pc==0xe6eb ? 0xe6ed : 0xe703;
        if (!push(o,ret>>8) || !push(o,(uint8_t)ret)) return -1;
        c.sp=o->cpu.sp; c.pc=ret==0xe6ed ? 0xcd12 : 0xc2ef; n=7; break;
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
        if (!theron_v1_scene_cold_bus_read(&o->bus,0x22de,&c.a)) return -1;
        c.p=(uint8_t)((c.p&~0x82u)|(c.a&0x80u)|(c.a ? 0u : 2u));
        c.pc+=3; n=5; break;
    case 0xe6f5: case 0xe70b:
        c.a|=c.pc==0xe6f5 ? 0x40u : 0x80u;
        c.p=(uint8_t)((c.p&~0x82u)|(c.a&0x80u)|(c.a ? 0u : 2u));
        c.pc+=2; n=2; break;
    case 0xe6f7: case 0xe70d:
        if (!theron_v1_scene_cold_bus_write(&o->bus,0x22de,c.a)) return -1;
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
        if (!theron_v1_scene_cold_bus_write(&o->bus,0x0c00,c.a)) return -1;
        c.pc+=3; n=5; break;
    case 0xe71e: c.a|=0x80u; c.p=(uint8_t)((c.p&~0x82u)|0x80u); c.pc+=2; n=2; break;
    case 0xe720:
        if (!theron_v1_scene_cold_bus_write(&o->bus,0x22d4,c.a)) return -1;
        c.pc+=3; n=5; break;
    case 0xe723: case 0xe726: case 0xe729:
        if (!theron_v1_scene_cold_bus_read(&o->bus,0x2100u|++c.sp,&c.a)) return -1;
        c.p=(uint8_t)((c.p&~0x82u)|(c.a&0x80u)|(c.a ? 0u : 2u));
        c.pc++; n=4; break;
    case 0xe724: case 0xe727: case 0xe72a:
        o->bus.mpr[c.pc==0xe724 ? 6 : c.pc==0xe727 ? 5 : 4]=c.a;
        c.pc+=2; n=5; break;
    case 0xe72f:
        if (!theron_v1_scene_cold_bus_write(&o->bus,0x0800,c.a)) return -1;
        c.pc+=3; n=5; break;
    case 0xe732: {
        uint8_t lo,hi;
        if (!theron_v1_scene_cold_bus_read(&o->bus,0x2100u|++c.sp,&lo) ||
            !theron_v1_scene_cold_bus_read(&o->bus,0x2100u|++c.sp,&hi)) return -1;
        c.pc=(uint16_t)(((uint16_t)hi<<8|lo)+1u); n=7; break;
    }
    case 0xe8b4: case 0xe8b9: case 0xe8bc: case 0xe8d5: {
        uint16_t a=c.pc==0xe8b9 ? 0x20f6 : 0x20f5;
        if (!theron_v1_scene_cold_bus_read(&o->bus,a,&v)) return -1;
        bool take=c.pc==0xe8b4 ? !(v&0x10u) :
            c.pc==0xe8b9 ? !(v&4u) : c.pc==0xe8bc ? (v&0x80u)!=0 : !(v&0x40u);
        uint16_t target=c.pc==0xe8b4 ? 0xe8b9 : c.pc==0xe8b9 ? 0xe8da :
            c.pc==0xe8bc ? 0xe8d5 : 0xe8da;
        c.pc=take ? target : (uint16_t)(c.pc+3); n=take ? 8 : 6; break;
    }
    case 0xe8b7: case 0xe8bf: case 0xe8c1: case 0xe8d8: {
        uint16_t ret=(uint16_t)(c.pc+1);
        uint16_t dst=c.pc==0xe8b7 ? 0xe86a : c.pc==0xe8d8 ? 0xe867 : 0xe866;
        if (!push(o,ret>>8) || !push(o,(uint8_t)ret)) return -1;
        c.sp=o->cpu.sp; c.pc=dst; n=8; break;
    }
    case 0xe866: {
        uint8_t lo,hi;
        if (!theron_v1_scene_cold_bus_read(&o->bus,0x2100u|++c.sp,&lo) ||
            !theron_v1_scene_cold_bus_read(&o->bus,0x2100u|++c.sp,&hi)) return -1;
        c.pc=(uint16_t)(((uint16_t)hi<<8|lo)+1u); n=7; break;
    }
    case 0xe8c3: case 0xe8cc:
        if (!theron_v1_scene_cold_bus_write(&o->bus,0,c.pc==0xe8c3 ? 7 : 8)) return -1;
        c.pc+=2; n=4; break;
    case 0xe8c5: case 0xe8ce: {
        uint16_t src=c.pc==0xe8c5 ? 0x220e : 0x2212;
        if (!push(o,c.y) || !push(o,c.a) || !push(o,c.x)) return -1;
        for (unsigned i=0;i<2;i++) {
            if (!theron_v1_scene_cold_bus_read(&o->bus,src+i,&v) ||
                !theron_v1_scene_cold_bus_write(&o->bus,2+i,v)) return -1;
        }
        uint8_t x,a,y;
        if (!theron_v1_scene_cold_bus_read(&o->bus,0x2100u|++o->cpu.sp,&x) ||
            !theron_v1_scene_cold_bus_read(&o->bus,0x2100u|++o->cpu.sp,&a) ||
            !theron_v1_scene_cold_bus_read(&o->bus,0x2100u|++o->cpu.sp,&y)) return -1;
        c.sp=o->cpu.sp; c.x=x; c.a=a; c.y=y; c.pc+=7; n=29; break;
    }
    case 0xe8da:
        if (!theron_v1_scene_cold_bus_read(&o->bus,0x20f7,&c.a)) return -1;
        c.p=(uint8_t)((c.p&~0x82u)|(c.a&0x80u)|(c.a ? 0u : 2u));
        c.pc+=2; n=4; break;
    case 0xe8dc:
        if (!theron_v1_scene_cold_bus_write(&o->bus,0,c.a)) return -1;
        c.pc+=3; n=5; break;
    case 0xe8df: case 0xe8e0: case 0xe8e1:
        if (!theron_v1_scene_cold_bus_read(&o->bus,0x2100u|++c.sp,&v)) return -1;
        if (c.pc==0xe8df) c.y=v; else if (c.pc==0xe8e0) c.x=v; else c.a=v;
        c.p=(uint8_t)((c.p&~0x82u)|(v&0x80u)|(v ? 0u : 2u));
        c.pc++; n=4; break;
    case 0xe867: case 0xe86a: case 0xe86d: {
        /* System Card indirect IRQ vectors are live RAM words. */
        uint16_t a=c.pc==0xe867 ? 0x220a : c.pc==0xe86a ? 0x2208 : 0x2202;
        uint8_t lo,hi;
        if (!theron_v1_scene_cold_bus_read(&o->bus,a,&lo) ||
            !theron_v1_scene_cold_bus_read(&o->bus,a+1,&hi)) return -1;
        c.pc=(uint16_t)(lo|((uint16_t)hi<<8)); n=7;
        entry->dispatched=true; break;
    }
    case 0xe515: case 0xe579:
    case 0xcd12: case 0xc2ef: case 0xe4e0: case 0xe8e2: return 1;
    default: return -1;
    }
advance:
    o->cpu=c;
    entry->remaining_master=n*ratio;
    uint64_t used=0;
    TheronV1HostAudioClockResult r=theron_v1_host_audio_clock_advance(
        &o->audio,entry->remaining_master,budget,&used);
    entry->remaining_master-=used;
    if (r!=THERON_V1_CLOCK_BRIDGE_ADVANCED && r!=THERON_V1_CLOCK_BRIDGE_FRAME) {
        o->reset.faulted=true; return -1;
    }
    return 0;
}
