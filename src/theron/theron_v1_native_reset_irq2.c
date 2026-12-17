#include "theron_v1_native_reset_irq.h"

static void nz(TheronV1ColdCpu *c,uint8_t v)
{
    c->p=(uint8_t)((c->p&~0x82u)|(v&0x80u)|(v ? 0u : 2u));
}

/* System Card $E736: execute the live CD-state merge and the clear-service
 * branches. Service work and indirect vectors remain caller-owned. */
TheronV1PowerTimerResult theron_v1_native_reset_irq2_step(
    TheronV1NativePowerOn *o,uint64_t *remaining,uint64_t budget)
{
    if (!o || !o->bound || o->handed_off || !remaining || o->reset.faulted ||
        o->reset.busy || o->reset.pending_master || !o->reset.reset.irq_window)
        return THERON_POWER_TIMER_INVALID;
    if (o->line.between_frames) return THERON_POWER_TIMER_FRAME;
    if (!*remaining) {
        TheronV1ColdCpu c=o->cpu;
        if (c.pc==0xe733u || c.pc==0xe74fu || c.pc==0xe7b6u ||
            c.pc==0xe7c8u || c.pc==0xe830u || c.pc==0xe845u)
            return THERON_POWER_TIMER_BOUNDARY;
        uint64_t ratio=o->reset.speed==THERON_CPU_CLOCK_HIGH ? 3u : 12u;
        if (!theron_v1_host_line_clock_can_advance(&o->line,8u*ratio,budget))
            return THERON_POWER_TIMER_INVALID;
        TheronV1AdpcmSchedule probe=*o->audio.audio;
        if (theron_v1_adpcm_schedule_advance(&probe,8u*ratio)!=THERON_V1_ADPCM_ADVANCE_OK)
            return THERON_POWER_TIMER_INVALID;
        uint8_t v,lo,hi;
        unsigned cycles;
        switch (c.pc) {
        case 0xe736:
            if (!theron_v1_scene_cold_bus_read(&o->bus,0x20f5,&v)) return THERON_POWER_TIMER_INVALID;
            c.pc=(v&1u) ? 0xe733 : 0xe739; cycles=(v&1u) ? 8 : 6; break;
        case 0xe739: case 0xe73a: case 0xe73b:
            v=c.pc==0xe739 ? c.a : c.pc==0xe73a ? c.x : c.y;
            if (!theron_v1_scene_cold_bus_write(&o->bus,0x2100u|c.sp,v)) return THERON_POWER_TIMER_INVALID;
            c.sp--; c.pc++; cycles=3; break;
        case 0xe73c:
            if (!theron_v1_scene_cold_bus_write(&o->bus,0x2100u|c.sp,0xe7)) return THERON_POWER_TIMER_INVALID;
            c.sp--;
            if (!theron_v1_scene_cold_bus_write(&o->bus,0x2100u|c.sp,0x3d)) return THERON_POWER_TIMER_INVALID;
            c.sp--; c.pc=0xe742; cycles=8; break;
        case 0xe742:
            if (!theron_v1_scene_cold_bus_read(&o->bus,0x1802,&c.a)) return THERON_POWER_TIMER_INVALID;
            nz(&c,c.a); c.pc+=3; cycles=5; break;
        case 0xe745:
            if (!theron_v1_scene_cold_bus_read(&o->bus,0x1803,&v)) return THERON_POWER_TIMER_INVALID;
            c.a&=v; nz(&c,c.a); c.pc+=3; cycles=5; break;
        case 0xe748:
            if (!theron_v1_scene_cold_bus_read(&o->bus,0x20f2,&v)) return THERON_POWER_TIMER_INVALID;
            c.a|=v; nz(&c,c.a); c.pc+=2; cycles=4; break;
        case 0xe74a:
            if (!theron_v1_scene_cold_bus_write(&o->bus,0x20f2,c.a)) return THERON_POWER_TIMER_INVALID;
            c.pc+=2; cycles=4; break;
        case 0xe74c: case 0xe7b3: case 0xe7c5: case 0xe82d: case 0xe842: {
            unsigned bit=c.pc==0xe74c ? 4u : c.pc==0xe7b3 ? 0x40u :
                c.pc==0xe7c5 ? 0x20u : c.pc==0xe82d ? 0x10u : 8u;
            if (!theron_v1_scene_cold_bus_read(&o->bus,0x20f2,&v)) return THERON_POWER_TIMER_INVALID;
            uint16_t taken=c.pc==0xe74c ? 0xe7b3 : c.pc==0xe7b3 ? 0xe7c5 :
                c.pc==0xe7c5 ? 0xe82d : c.pc==0xe82d ? 0xe842 : 0xe866;
            c.pc=(v&bit) ? (uint16_t)(c.pc+3) : taken;
            cycles=(v&bit) ? 6 : 8; break;
        }
        case 0xe866:
            if (!theron_v1_scene_cold_bus_read(&o->bus,0x2100u|++c.sp,&lo) ||
                !theron_v1_scene_cold_bus_read(&o->bus,0x2100u|++c.sp,&hi)) return THERON_POWER_TIMER_INVALID;
            c.pc=(uint16_t)((lo|((uint16_t)hi<<8))+1u); cycles=7; break;
        default: return THERON_POWER_TIMER_INVALID;
        }
        o->cpu=c; *remaining=cycles*ratio;
    }
    uint64_t used=0;
    TheronV1HostAudioClockResult r=theron_v1_host_audio_clock_advance(
        &o->audio,*remaining,budget,&used);
    if (used>*remaining) { o->reset.faulted=true; return THERON_POWER_TIMER_INVALID; }
    *remaining-=used;
    if (r==THERON_V1_CLOCK_BRIDGE_FRAME) return THERON_POWER_TIMER_FRAME;
    if (r!=THERON_V1_CLOCK_BRIDGE_ADVANCED) {
        o->reset.faulted=true; return THERON_POWER_TIMER_INVALID;
    }
    return THERON_POWER_TIMER_STEP;
}
