#include "theron_v1_native_reset_irq.h"

static void nz(TheronV1ColdCpu *c,uint8_t v)
{
    c->p=(uint8_t)((c->p&~0x82u)|(v&0x80u)|(v ? 0u : 2u));
}
/* TRB sets Z from the cleared result and N/V from the original operand. */
static bool trb(TheronV1NativePowerOn *o,TheronV1ColdCpu *c,uint16_t address)
{
    uint8_t v;
    if (!theron_v1_scene_cold_bus_read(&o->bus,address,&v) ||
        !theron_v1_scene_cold_bus_write(&o->bus,address,(uint8_t)(v&~c->a)))
        return false;
    c->p=(uint8_t)((c->p&~0xc2u)|(v&0xc0u)|((v&~c->a) ? 0u : 2u));
    return true;
}

/* System Card $E736: execute the live CD-state merge and the clear-service
 * branches. Service work and indirect vectors remain caller-owned. */
static TheronV1PowerTimerResult irq2_step(
    TheronV1NativePowerOn *o,uint64_t *remaining,uint64_t budget,bool service)
{
    if (!o || !o->bound || o->handed_off || !remaining || o->reset.faulted ||
        o->reset.busy || o->reset.pending_master || !o->reset.reset.irq_window)
        return THERON_POWER_TIMER_INVALID;
    if (o->line.between_frames) return THERON_POWER_TIMER_FRAME;
    if (!*remaining) {
        TheronV1ColdCpu c=o->cpu;
        if (c.pc==0xe733u || (!service && c.pc==0xe7e8u) ||
            c.pc==0xe7e5u || c.pc==0xe83au || c.pc==0xe853u ||
            (!service && (c.pc==0xe7d2u || c.pc==0xe83au)))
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
        case 0xe74f: c.a=4; nz(&c,c.a); c.pc=0xe751; cycles=2; break;
        case 0xe751: if (!trb(o,&c,0x1802)) return THERON_POWER_TIMER_INVALID;
            c.pc+=3; cycles=7; break;
        case 0xe754: c.a=4; nz(&c,c.a); c.pc+=2; cycles=2; break;
        case 0xe756: if (!trb(o,&c,0x20f2)) return THERON_POWER_TIMER_INVALID;
            c.pc+=2; cycles=6; break;
        case 0xe758: c.p&=(uint8_t)~4u; c.pc++; cycles=2; break;
        case 0xe759: case 0xe75c: case 0xe75f:
            if (!theron_v1_scene_cold_bus_read(&o->bus,
                c.pc==0xe759 ? 0x229e : c.pc==0xe75c ? 0x229f : 0x22a0,&v))
                return THERON_POWER_TIMER_INVALID;
            if (c.pc==0xe759) c.a=v; else c.a|=v;
            nz(&c,c.a); c.pc+=3; cycles=5; break;
        case 0xe762:
            if (!(c.p&2u)) return THERON_POWER_TIMER_BOUNDARY;
            c.pc=0xe7b3; cycles=4; break;
        case 0xe7b6: case 0xe7bb: case 0xe7c8: case 0xe7cd:
        case 0xe830: case 0xe835: case 0xe845: case 0xe84a:
            c.a=c.pc==0xe7b6 || c.pc==0xe7bb ? 0x40 :
                c.pc==0xe7c8 || c.pc==0xe7cd ? 0x20 :
                c.pc==0xe830 || c.pc==0xe835 ? 0x10 :
                c.pc==0xe845 ? 0x0c : 0x08;
            nz(&c,c.a); c.pc+=2; cycles=2; break;
        case 0xe7b8: case 0xe7ca: case 0xe832: case 0xe847:
            if (!trb(o,&c,0x1802)) return THERON_POWER_TIMER_INVALID;
            c.pc+=3; cycles=7; break;
        case 0xe7bd: case 0xe7cf: case 0xe837: case 0xe84c:
            if (!trb(o,&c,0x20f2)) return THERON_POWER_TIMER_INVALID;
            c.pc+=2; cycles=6; break;
        case 0xe7bf: case 0xe7d1: case 0xe839:
            c.p&=(uint8_t)~4u; c.pc++; cycles=2; break; /* CLI */
        case 0xe7e5:
            if (!theron_v1_scene_cold_bus_write(&o->bus,0x2100u|c.sp,0xe7)) return THERON_POWER_TIMER_INVALID;
            c.sp--;
            if (!theron_v1_scene_cold_bus_write(&o->bus,0x2100u|c.sp,0xe7)) return THERON_POWER_TIMER_INVALID;
            c.sp--; c.pc=0xf6ce; cycles=7; break;
        case 0xf6ce: case 0xf6d1: case 0xf6d4: case 0xf6d7:
            if (!theron_v1_scene_cold_bus_write(&o->bus,
                c.pc==0xf6ce ? 0x229d : c.pc==0xf6d1 ? 0x229e :
                c.pc==0xf6d4 ? 0x229f : 0x22a0,0)) return THERON_POWER_TIMER_INVALID;
            c.pc+=3; cycles=5; break;
        case 0xf6da:
            if (!theron_v1_scene_cold_bus_read(&o->bus,0x2100u|++c.sp,&lo) ||
                !theron_v1_scene_cold_bus_read(&o->bus,0x2100u|++c.sp,&hi)) return THERON_POWER_TIMER_INVALID;
            c.pc=(uint16_t)((lo|((unsigned)hi<<8))+1u); cycles=7; break;
        case 0xe7e8: case 0xe7f3: case 0xe804: case 0xe80f:
            c.a=0x80; nz(&c,c.a); c.pc+=2; cycles=2; break;
        case 0xe7ea: case 0xe806:
            if (!theron_v1_scene_cold_bus_read(&o->bus,0x1802,&v) ||
                !theron_v1_scene_cold_bus_write(&o->bus,0x1802,(uint8_t)(v|c.a)))
                return THERON_POWER_TIMER_INVALID;
            c.p=(uint8_t)((c.p&~0xc2u)|(v&0xc0u)|((v|c.a) ? 0u : 2u));
            c.pc+=3; cycles=7; break;
        case 0xe7f5: case 0xe811:
            if (!trb(o,&c,0x1802)) return THERON_POWER_TIMER_INVALID;
            c.pc+=3; cycles=7; break;
        case 0xe7ed: case 0xe809: case 0xe814: {
            unsigned mask=c.pc==0xe814 ? 0x80u : 0x40u;
            if (!theron_v1_scene_cold_bus_read(&o->bus,0x1800,&v)) return THERON_POWER_TIMER_INVALID;
            c.p=(uint8_t)((c.p&~0xc2u)|(v&0xc0u)|((v&mask) ? 0u : 2u));
            c.pc+=4; cycles=7; break;
        }
        case 0xe7f1: case 0xe80d: case 0xe818:
            if (!(c.p&2u)) { c.pc=c.pc==0xe7f1 ? 0xe7ed : c.pc==0xe80d ? 0xe809 : 0xe814; cycles=4; }
            else { c.pc+=2; cycles=2; } break;
        case 0xe7f8: case 0xe801: case 0xe81a:
            if (!theron_v1_scene_cold_bus_read(&o->bus,c.pc==0xe7f8 ? 0x1800 :
                c.pc==0xe801 ? 0x1801 : 0x22a4,&c.a)) return THERON_POWER_TIMER_INVALID;
            nz(&c,c.a); c.pc+=3; cycles=5; break;
        case 0xe7fb: c.a&=0xf8; nz(&c,c.a); c.pc+=2; cycles=2; break;
        case 0xe7fd:
            v=c.a; c.p=(uint8_t)((c.p&~0x83u)|(v>=0xf8u ? 1u : 0u)|
                (v==0xf8u ? 2u : 0u)|((v-0xf8u)&0x80u));
            c.pc+=2; cycles=2; break;
        case 0xe7ff:
            if (!(c.p&2u)) { c.pc=0xe7f8; cycles=4; }
            else { c.pc+=2; cycles=2; } break;
        case 0xe81d:
            c.pc=(c.p&2u) ? 0xe82d : 0xe81f; cycles=(c.p&2u) ? 4 : 2; break;
        case 0xe81f: case 0xe825:
            if (!theron_v1_scene_cold_bus_write(&o->bus,c.pc==0xe81f ? 0x22a4 : 0x229d,0))
                return THERON_POWER_TIMER_INVALID;
            c.pc+=3; cycles=5; break;
        case 0xe822: {
            if (!theron_v1_scene_cold_bus_write(&o->bus,0x2100u|c.sp,0xe8)) return THERON_POWER_TIMER_INVALID;
            c.sp--;
            if (!theron_v1_scene_cold_bus_write(&o->bus,0x2100u|c.sp,0x24)) return THERON_POWER_TIMER_INVALID;
            c.sp--; c.pc=0xf68c; cycles=7; break;
        }
        case 0xe7c0: c.a=2; nz(&c,c.a); c.pc+=2; cycles=2; break;
        case 0xe7c2:
            if (!theron_v1_scene_cold_bus_write(&o->bus,0x180b,c.a)) return THERON_POWER_TIMER_INVALID;
            c.pc+=3; cycles=5; break;
        case 0xe7d2: case 0xe7da:
            if (!theron_v1_scene_cold_bus_read(&o->bus,c.pc==0xe7d2 ? 0x22a4 : 0x1801,&c.a))
                return THERON_POWER_TIMER_INVALID;
            nz(&c,c.a); c.pc+=3; cycles=5; break;
        case 0xe7d5: case 0xe7e0:
            c.pc=(c.p&2u) ? (c.pc==0xe7d5 ? 0xe7da : 0xe7e8) : (uint16_t)(c.pc+2);
            cycles=(c.p&2u) ? 4 : 2; break;
        case 0xe7d7: case 0xe7e2:
            if (!theron_v1_scene_cold_bus_write(&o->bus,c.pc==0xe7d7 ? 0x180b : 0x22a4,0))
                return THERON_POWER_TIMER_INVALID;
            c.pc+=3; cycles=5; break;
        case 0xe7dd:
            if (!theron_v1_scene_cold_bus_write(&o->bus,0x227b,c.a)) return THERON_POWER_TIMER_INVALID;
            c.pc+=3; cycles=5; break;
        case 0xe84e: c.a=0x60; nz(&c,c.a); c.pc+=2; cycles=2; break;
        case 0xe850:
            if (!trb(o,&c,0x180d)) return THERON_POWER_TIMER_INVALID;
            c.pc+=3; cycles=7; break;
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

TheronV1PowerTimerResult theron_v1_native_reset_irq2_step(
    TheronV1NativePowerOn *o,uint64_t *remaining,uint64_t budget)
{
    return irq2_step(o,remaining,budget,false);
}

TheronV1PowerTimerResult theron_v1_native_reset_irq2_cd_step(
    TheronV1NativePowerOn *o,uint64_t *remaining,uint64_t budget,uint8_t previous_p)
{
    if (!o || !remaining) return THERON_POWER_TIMER_INVALID;
    if (!*remaining) {
        TheronV1CpuIrqSample sample;
        if (!theron_v1_native_power_on_irq_sample(o,previous_p,&sample))
            return THERON_POWER_TIMER_INVALID;
        if (theron_v1_cpu_irq_vector(sample)) return THERON_POWER_TIMER_BOUNDARY;
    }
    return irq2_step(o,remaining,budget,true);
}

/* Live counterpart of the System Card $E736 CD interrupt path. The
 * data-ready service ($F2 bit 6) acknowledges the mask and starts the
 * source's ADPCM DMA operation. Other service branches remain explicit
 * boundaries. $1803 is read once, at the instruction that reads it. */
static bool live_push(TheronV1SceneColdMappedBus *b,TheronV1ColdCpu *c,uint8_t v)
{
    if (!theron_v1_scene_cold_bus_write(b,(uint16_t)(0x2100u|c->sp),v)) return false;
    --c->sp; return true;
}
static bool live_pull(TheronV1SceneColdMappedBus *b,TheronV1ColdCpu *c,uint8_t *v)
{ return theron_v1_scene_cold_bus_read(b,(uint16_t)(0x2100u|++c->sp),v); }
static void live_nz(TheronV1ColdCpu *c,uint8_t v)
{ c->p=(uint8_t)((c->p&~0x82u)|(v&0x80u)|(v ? 0u : 2u)); }
/* Binary ADC also implements SBC with the complemented operand. IRQ entry
 * clears decimal and transfer mode before this System Card routine. */
static void live_adc(TheronV1ColdCpu *c,uint8_t v)
{
    unsigned sum=c->a+v+(c->p&1u);
    uint8_t result=(uint8_t)sum;
    c->p=(uint8_t)((c->p&~0x41u)|(sum>255u ? 1u : 0u)|
        ((~(c->a^v)&(c->a^result)&0x80u) ? 0x40u : 0u));
    c->a=result; live_nz(c,result);
}
static bool live_trb(TheronV1SceneColdMappedBus *b,TheronV1ColdCpu *c,uint16_t a)
{
    uint8_t v;
    if (!theron_v1_scene_cold_bus_read(b,a,&v) ||
        !theron_v1_scene_cold_bus_write(b,a,(uint8_t)(v&~c->a))) return false;
    c->p=(uint8_t)((c->p&~0xc2u)|(v&0xc0u)|((v&~c->a) ? 0u : 2u));
    return true;
}
static bool live_clock_ready(TheronV1HostAudioClockBridge *a,uint64_t ticks,uint64_t budget)
{
    if (!a || !a->line || !a->audio || a->busy || a->faulted ||
        !theron_v1_host_line_clock_can_advance(a->line,ticks,budget)) return false;
    TheronV1AdpcmSchedule probe=*a->audio;
    return theron_v1_adpcm_schedule_advance(&probe,ticks)==THERON_V1_ADPCM_ADVANCE_OK;
}
static int live_clock_drain(TheronV1HostAudioClockBridge *a,
    TheronV1NativeResetIrqEntry *e,uint64_t budget)
{
    uint64_t used=0;
    TheronV1HostAudioClockResult r=theron_v1_host_audio_clock_advance(
        a,e->remaining_master,budget,&used);
    if (used>e->remaining_master) return -1;
    e->remaining_master-=used;
    return r==THERON_V1_CLOCK_BRIDGE_ADVANCED || r==THERON_V1_CLOCK_BRIDGE_FRAME ? 0 : -1;
}
/* Optional bound System Card ROM must agree with the source instructions
 * owned here. Runtime execution does not require an external ROM image. */
/* TSB uses the original memory byte for N/V and the OR result for Z,
 * matching PCE Fast huc6280.cpp TSB. */
static bool live_tsb(TheronV1SceneColdMappedBus *b,TheronV1ColdCpu *c,uint16_t a)
{
    uint8_t v;
    if (!theron_v1_scene_cold_bus_read(b,a,&v) ||
        !theron_v1_scene_cold_bus_write(b,a,(uint8_t)(v|c->a))) return false;
    c->p=(uint8_t)((c->p&~0xc2u)|(v&0xc0u)|((v|c->a) ? 0u : 2u));
    return true;
}
static bool live_irq2_source(const TheronV1SceneColdMappedBus *b)
{
    static const uint8_t prefix[]={0x8f,0xf5,0xfa,0x48,0xda,0x5a,0x44,0x04,
        0x7a,0xfa,0x68,0x40,0xad,0x02,0x18,0x2d,0x03,0x18,0x05,0xf2,
        0x85,0xf2,0x2f,0xf2,0x64};
    static const uint8_t half[]={0xa9,0x04,0x1c,0x02,0x18,0xa9,0x04,
        0x14,0xf2,0x58,0xad,0x9e,0x22,0x0d,0x9f,0x22,0x0d,0xa0,0x22,0xf0,0x4f};
    static const uint8_t data[]={0x6f,0xf2,0x0f,0xa9,0x40,0x1c,0x02,0x18,
        0xa9,0x40,0x14,0xf2,0x58,0xa9,0x02,0x8d,0x0b,0x18};
    static const uint8_t transfer[]={0xa9,0x20,0x1c,0x02,0x18,0xa9,0x20,0x14,0xf2,0x58,0xad,0xa4,0x22,0xf0,0x03,0x9c,0x0b,0x18,0xad,0x01,0x18,0x8d,0x7b,0x22,0xf0,0x06,0x9c,0xa4,0x22,0x20,0xce,0xf6};
    static const uint8_t handshake[]={
        0xa9,0x80,0x0c,0x02,0x18,0x93,0x40,0x00,0x18,0xd0,0xfa,0xa9,
        0x80,0x1c,0x02,0x18,0xad,0x00,0x18,0x29,0xf8,0xc9,0xf8,0xd0,
        0xf7,0xad,0x01,0x18,0xa9,0x80,0x0c,0x02,0x18,0x93,0x40,0x00,
        0x18,0xd0,0xfa,0xa9,0x80,0x1c,0x02,0x18,0x93,0x80,0x00,0x18,
        0xd0,0xfa,0xad,0xa4,0x22,0xf0,0x0e,0x9c,0xa4,0x22,0x20,0x8c,
        0xf6,0x9c,0x9d,0x22,0xa9,0x04,0x0c,0x02,0x18,
    };
    static const uint8_t transfer_math[]={
        0x18,0xad,0xa3,0x22,0x6d,0x9d,0x22,0x8d,0xa3,0x22,
        0xad,0xa2,0x22,0x69,0x00,0x8d,0xa2,0x22,
        0xad,0xa1,0x22,0x69,0x00,0x8d,0xa1,0x22,0x38,
        0xad,0x9e,0x22,0xed,0x9d,0x22,0x8d,0x9e,0x22,
        0xad,0x9f,0x22,0xe9,0x00,0x8d,0x9f,0x22,
        0xad,0xa0,0x22,0xe9,0x00,0x8d,0xa0,0x22,0x60};
    static const uint8_t clear[]={
        0x9c,0x9d,0x22,0x9c,0x9e,0x22,0x9c,0x9f,0x22,0x9c,0xa0,0x22,
        0x60,
    };
    static const uint8_t ad_sub[]={
        0xa9,0x10,0x1c,0x02,0x18,0xa9,0x10,0x14,0xf2,0x58,0x20,0x5a,
        0xf3,0xa9,0x10,0x0c,0x02,0x18,0x3f,0xf2,0x21,0xa9,0x0c,0x1c,
        0x02,0x18,0xa9,0x08,0x14,0xf2,0xa9,0x60,0x1c,0x0d,0x18,0x20,
        0xce,0xf6,0x58,0xad,0xa5,0x22,0xf0,0x0a,0xad,0x0c,0x18,0x29,
        0x08,0xd0,0xf9,0x20,0xf5,0xf5,
    };
    static const uint8_t ad_ack[]={
        0xad,0x07,0x18,0x8d,0x7e,0x22,0x18,0x60,
    };
    static const uint8_t end[]={0x4f,0xf2,0x12};
    static const uint8_t sub[]={0x3f,0xf2,0x21};
    /* $F5F5 subchannel callback and its three small helpers. */
    static const uint8_t callback[]={
        0xae,0xa8,0x22,0xac,0xa9,0x22,0x20,0x29,0xf7,0x20,0xff,0xf6,
        0xae,0xa6,0x22,0xac,0xa7,0x22,0x20,0x29,0xf7,0x20,0x1e,0xf7,
        0xad,0xaa,0x22,0x8d,0x0e,0x18,0xa9,0x08,0x0c,0x02,0x18,
        0xa9,0x60,0x8d,0x0d,0x18,0x62,0x60};
    static const uint8_t callback_helpers[]={
        0xa9,0x08,0x0c,0x0d,0x18,0xad,0x0a,0x18,0xa9,0x05,0x3a,0xd0,0xfd,
        0xa9,0x08,0x80,0x15,0xa9,0x03,0x0c,0x0d,0x18,0xa9,0x01,0x1c,
        0x0d,0x18,0xa9,0x02,0x80,0x07,0xa9,0x10,0x0c,0x0d,0x18,
        0xa9,0x10,0x1c,0x0d,0x18,0x60,0x8e,0x08,0x18,0x8c,0x09,0x18,0x60};
    const uint8_t *rom=b->storage.system_rom;
    if (!rom) return true;
    return b->storage.rom_size>=0x2000u &&
        !memcmp(rom+0x736,prefix,sizeof prefix) &&
        !memcmp(rom+0x74f,half,sizeof half) &&
        !memcmp(rom+0x7b3,data,sizeof data) &&
        !memcmp(rom+0x7c8,transfer,sizeof transfer) &&
        !memcmp(rom+0x168c,transfer_math,sizeof transfer_math) &&
        !memcmp(rom+0x16ce,clear,sizeof clear) &&
        !memcmp(rom+0x7e8,handshake,sizeof handshake) &&
        !memcmp(rom+0x830,ad_sub,sizeof ad_sub) &&
        !memcmp(rom+0x135a,ad_ack,sizeof ad_ack) &&
        !memcmp(rom+0x82d,end,sizeof end) &&
        !memcmp(rom+0x842,sub,sizeof sub) && rom[0x866]==0x60 &&
        !memcmp(rom+0x15f5,callback,sizeof callback) &&
        !memcmp(rom+0x16ff,callback_helpers,sizeof callback_helpers);
}
bool theron_v1_native_irq2_enter_live(TheronV1SceneColdMappedBus *b,
    TheronV1ColdCpu *cpu,TheronV1HostAudioClockBridge *a,TheronV1CpuClockSpeed speed,
    TheronV1CpuIrqSample sample,TheronV1NativeResetIrqEntry *e,uint64_t budget)
{
    if (!b || !b->bound || b->mpr[0]!=0xff || b->mpr[1]!=0xf8 || b->mpr[7]!=0 ||
        !cpu || !e || e->entered || !live_irq2_source(b) ||
        theron_v1_cpu_irq_vector(sample)!=0xfff6u ||
        (speed!=THERON_CPU_CLOCK_HIGH && speed!=THERON_CPU_CLOCK_LOW)) return false;
    uint64_t ticks=8u*(speed==THERON_CPU_CLOCK_HIGH ? 3u : 12u);
    if (!live_clock_ready(a,ticks,budget)) return false;
    uint16_t pc=cpu->pc;
    if (!live_push(b,cpu,(uint8_t)(pc>>8)) || !live_push(b,cpu,(uint8_t)pc) ||
        !live_push(b,cpu,(uint8_t)(cpu->p&~0x10u))) return false;
    cpu->p=(uint8_t)((cpu->p|4u)&~0x28u); cpu->pc=0xe736;
    *e=(TheronV1NativeResetIrqEntry){.entered=true,.remaining_master=ticks};
    return live_clock_drain(a,e,budget)>=0;
}
int theron_v1_native_irq2_step_live(TheronV1SceneColdMappedBus *b,
    TheronV1ColdCpu *cpu,TheronV1HostAudioClockBridge *a,TheronV1CpuClockSpeed speed,
    TheronV1NativeResetIrqEntry *e,uint64_t budget)
{
    if (!b || !b->bound || !cpu || !e || !e->entered ||
        b->mpr[0]!=0xff || b->mpr[1]!=0xf8 || b->mpr[7]!=0 ||
        (speed!=THERON_CPU_CLOCK_HIGH && speed!=THERON_CPU_CLOCK_LOW)) return -1;
    if (e->remaining_master) return live_clock_drain(a,e,budget);
    if (e->completed) return 1;
    uint64_t ratio=speed==THERON_CPU_CLOCK_HIGH ? 3u : 12u;
    if (!live_clock_ready(a,8u*ratio,budget)) return -1;
    TheronV1ColdCpu c=*cpu;
    uint8_t v,lo,hi; unsigned n;
#define R(addr,dst) theron_v1_scene_cold_bus_read(b,(addr),(dst))
#define W(addr,val) theron_v1_scene_cold_bus_write(b,(addr),(val))
    switch(c.pc) {
    case 0xe736:
        if (!R(0x20f5,&v)) return -1;
        c.pc=(v&1u) ? 0xe733 : 0xe739; n=(v&1u) ? 8 : 6; break;
    case 0xe733: return 2;
    case 0xe739: case 0xe73a: case 0xe73b:
        v=c.pc==0xe739 ? c.a : c.pc==0xe73a ? c.x : c.y;
        if (!live_push(b,&c,v)) return -1;
        ++c.pc; n=3; break;
    case 0xe73c:
        if (!live_push(b,&c,0xe7) || !live_push(b,&c,0x3d)) return -1;
        c.pc=0xe742; n=8; break;
    case 0xe742:
        if (!R(0x1802,&c.a)) return -1;
        live_nz(&c,c.a); c.pc+=3; n=5; break;
    case 0xe745:
        if (!R(0x1803,&v)) return -1;
        c.a&=v; live_nz(&c,c.a); c.pc+=3; n=5; break;
    case 0xe748:
        if (!R(0x20f2,&v)) return -1;
        c.a|=v; live_nz(&c,c.a); c.pc+=2; n=4; break;
    case 0xe74a:
        if (!W(0x20f2,c.a)) return -1;
        c.pc+=2; n=4; break;
    case 0xe74c: case 0xe7b3: case 0xe7c5: case 0xe82d: case 0xe842: {
        unsigned bit=c.pc==0xe74c ? 4u : c.pc==0xe7b3 ? 0x40u :
            c.pc==0xe7c5 ? 0x20u : c.pc==0xe82d ? 0x10u : 8u;
        uint16_t taken=c.pc==0xe74c ? 0xe7b3 : c.pc==0xe7b3 ? 0xe7c5 :
            c.pc==0xe7c5 ? 0xe82d : c.pc==0xe82d ? 0xe842 : 0xe866;
        if (!R(0x20f2,&v)) return -1;
        c.pc=(v&bit) ? (uint16_t)(c.pc+3) : taken; n=(v&bit) ? 6 : 8; break;
    }
    case 0xe74f: case 0xe754: c.a=4; live_nz(&c,c.a);
        c.pc+=2; n=2; break;
    case 0xe751: if (!live_trb(b,&c,0x1802)) return -1;
        c.pc+=3; n=7; break;
    case 0xe756: if (!live_trb(b,&c,0x20f2)) return -1;
        c.pc+=2; n=6; break;
    case 0xe758: c.p&=(uint8_t)~4u; ++c.pc; n=2; break;
    case 0xe759: case 0xe75c: case 0xe75f:
        if (!R(c.pc==0xe759 ? 0x229e : c.pc==0xe75c ? 0x229f : 0x22a0,&v))
            return -1;
        if (c.pc==0xe759) c.a=v; else c.a|=v;
        live_nz(&c,c.a); c.pc+=3; n=5; break;
    case 0xe762:
        c.pc=(c.p&2u) ? 0xe7b3 : 0xe764; n=(c.p&2u) ? 4 : 2; break;
    case 0xe764:
        return 2; /* nonempty half, transfer-end, ADPCM end, subchannel services */
    /* Transfer-end service. The live CD ports own the handshake; polling
     * consumes guest cycles and may span host frames. */
    case 0xe7c8: case 0xe7cd: c.a=0x20; live_nz(&c,c.a);
        c.pc+=2; n=2; break;
    case 0xe7ca: if (!live_trb(b,&c,0x1802)) return -1;
        c.pc+=3; n=7; break;
    case 0xe7cf: if (!live_trb(b,&c,0x20f2)) return -1;
        c.pc+=2; n=6; break;
    case 0xe7d1: c.p&=(uint8_t)~4u; ++c.pc; n=2; break;
    case 0xe7d2: case 0xe7da:
        if (!R(c.pc==0xe7d2 ? 0x22a4 : 0x1801,&c.a)) return -1;
        live_nz(&c,c.a); c.pc+=3; n=5; break;
    case 0xe7d5: case 0xe7e0: {
        bool z=(c.p&2u)!=0;
        c.pc=z ? (c.pc==0xe7d5 ? 0xe7da : 0xe7e8) : (uint16_t)(c.pc+2);
        n=z ? 4 : 2; break;
    }
    case 0xe7d7: case 0xe7e2:
        if (!W(c.pc==0xe7d7 ? 0x180b : 0x22a4,0)) return -1;
        c.pc+=3; n=5; break;
    case 0xe7dd: if (!W(0x227b,c.a)) return -1;
        c.pc+=3; n=5; break;
    case 0xe7e5:
        if (!live_push(b,&c,0xe7) || !live_push(b,&c,0xe7)) return -1;
        c.pc=0xf6ce; n=7; break;
    case 0xf6ce: case 0xf6d1: case 0xf6d4: case 0xf6d7:
        if (!W(c.pc==0xf6ce ? 0x229d : c.pc==0xf6d1 ? 0x229e :
            c.pc==0xf6d4 ? 0x229f : 0x22a0,0)) return -1;
        c.pc+=3; n=5; break;
    case 0xf6da:
        if (!live_pull(b,&c,&lo) || !live_pull(b,&c,&hi) ||
            !((lo==0xe7 && hi==0xe7) || (lo==0x55 && hi==0xe8))) return -1;
        /* JSR $F6CE at $E7E5 clears the transfer counters before
         * handshake. $E853 uses the same helper after ADPCM end. */
        c.pc=lo==0xe7 ? 0xe7e8 : 0xe856; n=7; break;
    /* CD phase handshake. Each poll reads the live port and advances the
     * clock. No phase is synthesized when the drive is still busy. */
    case 0xe7e8: case 0xe7f3: case 0xe804: case 0xe80f:
        c.a=0x80; live_nz(&c,c.a); c.pc+=2; n=2; break;
    case 0xe7ea: case 0xe806:
        if (!R(0x1802,&v) || !W(0x1802,(uint8_t)(v|c.a))) return -1;
        c.p=(uint8_t)((c.p&~0xc2u)|(v&0xc0u)|((v|c.a) ? 0u : 2u));
        c.pc+=3; n=7; break;
    case 0xe7ed: case 0xe809: case 0xe814: {
        unsigned mask=c.pc==0xe814 ? 0x80u : 0x40u;
        if (!R(0x1800,&v)) return -1;
        c.p=(uint8_t)((c.p&~0xc2u)|(v&0xc0u)|((v&mask) ? 0u : 2u));
        c.pc+=4; n=8; break;
    }
    case 0xe7f1: case 0xe80d: case 0xe818:
        if (!(c.p&2u)) { c.pc=c.pc==0xe7f1 ? 0xe7ed : c.pc==0xe80d ? 0xe809 : 0xe814; n=4; }
        else { c.pc+=2; n=2; } break;
    case 0xe7f5: case 0xe811:
        if (!live_trb(b,&c,0x1802)) return -1;
        c.pc+=3; n=7; break;
    case 0xe7f8: case 0xe801: case 0xe81a:
        if (!R(c.pc==0xe7f8 ? 0x1800 : c.pc==0xe801 ? 0x1801 : 0x22a4,&c.a))
            return -1;
        live_nz(&c,c.a); c.pc+=3; n=5; break;
    case 0xe7fb: c.a&=0xf8; live_nz(&c,c.a); c.pc+=2; n=2; break;
    case 0xe7fd:
        v=c.a; c.p=(uint8_t)((c.p&~0x83u)|(v>=0xf8u ? 1u : 0u)|
            (v==0xf8u ? 2u : 0u)|((v-0xf8u)&0x80u));
        c.pc+=2; n=2; break;
    case 0xe7ff:
        if (!(c.p&2u)) { c.pc=0xe7f8; n=4; } else { c.pc+=2; n=2; } break;
    case 0xe81d:
        c.pc=(c.p&2u) ? 0xe82d : 0xe81f; n=(c.p&2u) ? 4 : 2; break;
    case 0xe81f:
        if (!W(0x22a4,0)) return -1;
        c.pc+=3; n=5; break;
    case 0xe822:
        if (!live_push(b,&c,0xe8) || !live_push(b,&c,0x24)) return -1;
        c.pc=0xf68c; n=7; break;
    /* $F68C updates the 24-bit CD byte address and remaining count.
     * Each instruction is separately clocked so IRQ nesting can occur
     * between instructions after the caller's CLI. */
    case 0xf68c:
        if ((c.p&0x28u) || !theron_v1_scene_cold_bus_read(b,
            (uint16_t)(0x2100u|(uint8_t)(c.sp+1u)),&lo) || lo!=0x24 ||
            !theron_v1_scene_cold_bus_read(b,
            (uint16_t)(0x2100u|(uint8_t)(c.sp+2u)),&hi) || hi!=0xe8) return -1;
        c.p&=(uint8_t)~1u; ++c.pc; n=2; break;
    case 0xf696: case 0xf69e: case 0xf6a7: case 0xf6b0: case 0xf6b8:
        if (!R(c.pc==0xf696 ? 0x22a2 : c.pc==0xf69e ? 0x22a1 :
               c.pc==0xf6a7 ? 0x229e : c.pc==0xf6b0 ? 0x229f : 0x22a0,&c.a))
            return -1;
        live_nz(&c,c.a); c.pc+=3; n=5; break;
    case 0xf68d:
        if (!R(0x22a3,&c.a)) return -1;
        live_nz(&c,c.a); c.pc+=3; n=5; break;
    case 0xf690: case 0xf6aa:
        if (!R(0x229d,&v)) return -1;
        live_adc(&c,c.pc==0xf690 ? v : (uint8_t)~v);
        c.pc+=3; n=5; break;
    case 0xf699: case 0xf6a1: case 0xf6b3: case 0xf6bb:
        live_adc(&c,(c.pc==0xf6b3 || c.pc==0xf6bb) ? 0xffu : 0u);
        c.pc+=2; n=2; break;
    case 0xf693: case 0xf69b: case 0xf6a3:
    case 0xf6ad: case 0xf6b5: case 0xf6bd:
        if (!W(c.pc==0xf693 ? 0x22a3 : c.pc==0xf69b ? 0x22a2 :
               c.pc==0xf6a3 ? 0x22a1 : c.pc==0xf6ad ? 0x229e :
               c.pc==0xf6b5 ? 0x229f : 0x22a0,c.a)) return -1;
        c.pc+=3; n=5; break;
    case 0xf6a6: c.p|=1u; ++c.pc; n=2; break;
    case 0xe825:
        if (!W(0x229d,0)) return -1;
        c.pc+=3; n=5; break;
    case 0xe828: c.a=4; live_nz(&c,c.a); c.pc+=2; n=2; break;
    case 0xe82a:
        if (!live_trb(b,&c,0x1802)) return -1;
        c.pc+=3; n=7; break;
    case 0xf6c0:
        if (!live_pull(b,&c,&lo) || !live_pull(b,&c,&hi) || lo!=0x24 || hi!=0xe8)
            return -1;
        c.pc=0xe825; n=7; break;
    /* ADPCM end and subchannel service. The acknowledge routines use
     * live device ports; the subchannel callback remains an explicit boundary. */
    case 0xe830: case 0xe835: c.a=0x10; live_nz(&c,c.a);
        c.pc+=2; n=2; break;
    case 0xe832: if (!live_trb(b,&c,0x1802)) return -1;
        c.pc+=3; n=7; break;
    case 0xe837: if (!live_trb(b,&c,0x20f2)) return -1;
        c.pc+=2; n=6; break;
    case 0xe839: case 0xe856: c.p&=(uint8_t)~4u; ++c.pc; n=2; break;
    case 0xe83a:
        if (!live_push(b,&c,0xe8) || !live_push(b,&c,0x3c)) return -1;
        c.pc=0xf35a; n=7; break;
    case 0xf35a: if (!R(0x1807,&c.a)) return -1;
        live_nz(&c,c.a); c.pc+=3; n=5; break;
    case 0xf35d: if (!W(0x227e,c.a)) return -1;
        c.pc+=3; n=5; break;
    case 0xf360: c.p&=(uint8_t)~1u; ++c.pc; n=2; break;
    case 0xf361:
        if (!live_pull(b,&c,&lo) || !live_pull(b,&c,&hi) || lo!=0x3c || hi!=0xe8)
            return -1;
        c.pc=0xe83d; n=7; break;
    case 0xe83d: c.a=0x10; live_nz(&c,c.a); c.pc+=2; n=2; break;
    case 0xe83f:
        if (!R(0x1802,&v) || !W(0x1802,(uint8_t)(v|c.a))) return -1;
        c.p=(uint8_t)((c.p&~0xc2u)|(v&0xc0u)|((v|c.a) ? 0u : 2u));
        c.pc+=3; n=7; break;
    case 0xe845: c.a=0x0c; live_nz(&c,c.a); c.pc+=2; n=2; break;
    case 0xe847: if (!live_trb(b,&c,0x1802)) return -1;
        c.pc+=3; n=7; break;
    case 0xe84a: c.a=8; live_nz(&c,c.a); c.pc+=2; n=2; break;
    case 0xe84c: if (!live_trb(b,&c,0x20f2)) return -1;
        c.pc+=2; n=6; break;
    case 0xe84e: c.a=0x60; live_nz(&c,c.a); c.pc+=2; n=2; break;
    case 0xe850: if (!live_trb(b,&c,0x180d)) return -1;
        c.pc+=3; n=7; break;
    case 0xe853:
        if (!live_push(b,&c,0xe8) || !live_push(b,&c,0x55)) return -1;
        c.pc=0xf6ce; n=7; break;
    case 0xe857:
        if (!R(0x22a5,&c.a)) return -1;
        live_nz(&c,c.a); c.pc+=3; n=5; break;
    case 0xe85a:
        c.pc=(c.p&2u) ? 0xe866 : 0xe85c; n=(c.p&2u) ? 4 : 2; break;
    case 0xe85c: if (!R(0x180c,&c.a)) return -1;
        live_nz(&c,c.a); c.pc+=3; n=5; break;
    case 0xe85f: c.a&=8u; live_nz(&c,c.a); c.pc+=2; n=2; break;
    case 0xe861:
        c.pc=(c.p&2u) ? 0xe863 : 0xe85c; n=(c.p&2u) ? 2 : 4; break;
    case 0xe863:
        if (!live_push(b,&c,0xe8) || !live_push(b,&c,0x65)) return -1;
        c.pc=0xf5f5; n=7; break;
    /* $F5F5 reads the BIOS parameters, sets the two ADPCM addresses,
     * strobes the controller and restores the IRQ2 caller. Each operation
     * is timed on the live bus, including the dummy $180A read. */
    case 0xf5f5:
        if (!R((uint16_t)(0x2100u|(uint8_t)(c.sp+1u)),&lo) ||
            !R((uint16_t)(0x2100u|(uint8_t)(c.sp+2u)),&hi) ||
            lo!=0x65 || hi!=0xe8 || !R(0x22a8,&c.x)) return -1;
        live_nz(&c,c.x); c.pc+=3; n=5; break;
    case 0xf5f8:
        if (!R(0x22a9,&c.y)) return -1;
        live_nz(&c,c.y); c.pc+=3; n=5; break;
    case 0xf5fb: case 0xf5fe: case 0xf607: case 0xf60a: {
        uint16_t ret=c.pc==0xf5fb ? 0xf5fd : c.pc==0xf5fe ? 0xf600 :
            c.pc==0xf607 ? 0xf609 : 0xf60c;
        uint16_t dst=c.pc==0xf5fe ? 0xf6ff : c.pc==0xf60a ? 0xf71e : 0xf729;
        if (!live_push(b,&c,(uint8_t)(ret>>8)) || !live_push(b,&c,(uint8_t)ret))
            return -1;
        c.pc=dst; n=7; break;
    }
    case 0xf601:
        if (!R(0x22a6,&c.x)) return -1;
        live_nz(&c,c.x); c.pc+=3; n=5; break;
    case 0xf604:
        if (!R(0x22a7,&c.y)) return -1;
        live_nz(&c,c.y); c.pc+=3; n=5; break;
    case 0xf60d:
        if (!R(0x22aa,&c.a)) return -1;
        live_nz(&c,c.a); c.pc+=3; n=5; break;
    case 0xf610: case 0xf61a: case 0xf72c: {
        uint16_t addr=c.pc==0xf610 ? 0x180e : c.pc==0xf61a ? 0x180d : 0x1809;
        if (!W(addr,c.pc==0xf72c ? c.y : c.a)) return -1;
        c.pc+=3; n=5; break;
    }
    case 0xf613: c.a=8; live_nz(&c,c.a); c.pc+=2; n=2; break;
    case 0xf615: if (!live_tsb(b,&c,0x1802)) return -1;
        c.pc+=3; n=7; break;
    case 0xf618: c.a=0x60; live_nz(&c,c.a); c.pc+=2; n=2; break;
    case 0xf61d: c.a=0; ++c.pc; n=2; break; /* CLA leaves P unchanged */
    case 0xf6ff: case 0xf707: case 0xf70c: case 0xf71e: case 0xf723:
        c.a=c.pc==0xf707 ? 5 : c.pc==0xf71e || c.pc==0xf723 ? 0x10 : 8;
        live_nz(&c,c.a); c.pc+=2; n=2; break;
    case 0xf701: case 0xf720:
        if (!live_tsb(b,&c,0x180d)) return -1;
        c.pc+=3; n=7; break;
    case 0xf704:
        if (!R(0x180a,&c.a)) return -1;
        live_nz(&c,c.a); c.pc+=3; n=5; break;
    case 0xf709: --c.a; live_nz(&c,c.a); ++c.pc; n=2; break;
    case 0xf70a: c.pc=(c.p&2u) ? 0xf70c : 0xf709; n=(c.p&2u) ? 2 : 4; break;
    case 0xf70e: c.pc=0xf725; n=4; break;
    case 0xf725: if (!live_trb(b,&c,0x180d)) return -1;
        c.pc+=3; n=7; break;
    case 0xf729:
        if (!W(0x1808,c.x)) return -1;
        c.pc+=3; n=5; break;
    case 0xf72f: case 0xf728: case 0xf61e: {
        if (!live_pull(b,&c,&lo) || !live_pull(b,&c,&hi)) return -1;
        uint16_t raw=(uint16_t)(lo|((uint16_t)hi<<8));
        if ((c.pc==0xf72f && raw!=0xf5fd && raw!=0xf609) ||
            (c.pc==0xf728 && raw!=0xf60c && raw!=0xf600) ||
            (c.pc==0xf61e && raw!=0xe865)) return -1;
        c.pc=(uint16_t)(raw+1u); n=7; break;
    }
    case 0xe7b6: c.a=0x40; live_nz(&c,c.a); c.pc+=2; n=2; break;
    case 0xe7b8: if (!live_trb(b,&c,0x1802)) return -1;
        c.pc+=3; n=7; break;
    case 0xe7bb: c.a=0x40; live_nz(&c,c.a); c.pc+=2; n=2; break;
    case 0xe7bd: if (!live_trb(b,&c,0x20f2)) return -1;
        c.pc+=2; n=6; break;
    case 0xe7bf: c.p&=(uint8_t)~4u; ++c.pc; n=2; break;
    case 0xe7c0: c.a=2; live_nz(&c,c.a); c.pc+=2; n=2; break;
    case 0xe7c2: if (!W(0x180b,c.a)) return -1;
        c.pc+=3; n=5; break;
    case 0xe866:
        if (!live_pull(b,&c,&lo) || !live_pull(b,&c,&hi) || lo!=0x3d || hi!=0xe7)
            return -1;
        c.pc=(uint16_t)(((uint16_t)hi<<8|lo)+1u); n=7; break;
    case 0xe73e: case 0xe73f: case 0xe740:
        if (!live_pull(b,&c,&v)) return -1;
        if (c.pc==0xe73e) c.y=v; else if (c.pc==0xe73f) c.x=v; else c.a=v;
        live_nz(&c,v); ++c.pc; n=4; break;
    case 0xe741:
        if (!live_pull(b,&c,&c.p) || !live_pull(b,&c,&lo) || !live_pull(b,&c,&hi))
            return -1;
        c.pc=(uint16_t)(lo|((uint16_t)hi<<8)); n=7; e->completed=true; break;
    default: return -1;
    }
#undef W
#undef R
    *cpu=c; e->remaining_master=n*ratio;
    return live_clock_drain(a,e,budget);
}
