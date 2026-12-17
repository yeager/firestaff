#include "theron_v1_native_reset_timed.h"

static TheronV1NativeResetTimedResult result(TheronV1NativeResetResult r)
{
    switch (r) {
    case THERON_NATIVE_RESET_STEP: return THERON_RESET_TIMED_STEP;
    case THERON_NATIVE_RESET_IRQ_WINDOW: return THERON_RESET_TIMED_IRQ;
    case THERON_NATIVE_RESET_BOUNDARY: return THERON_RESET_TIMED_BOUNDARY;
    default: return THERON_RESET_TIMED_FAILED;
    }
}
bool theron_v1_native_reset_timed_bind(TheronV1NativeResetTimed *o,
    TheronV1SceneColdMappedBus *bus,TheronV1ColdCpu *cpu,
    TheronV1HostAudioClockBridge *clock,TheronV1CpuClockSpeed speed)
{
    if (!o || !bus || !bus->bound || !cpu || !clock || !clock->audio ||
        clock->busy || clock->faulted ||
        !theron_v1_host_line_clock_can_advance(clock->line,0,0) ||
        (speed!=THERON_CPU_CLOCK_LOW && speed!=THERON_CPU_CLOCK_HIGH)) return false;
    TheronV1NativeResetTimed n={.clock=clock,.speed=speed,.bound=true};
    if (!theron_v1_native_reset_bind(&n.reset,bus,cpu)) return false;
    *o=n; return true;
}
static TheronV1NativeResetTimedResult advance(TheronV1NativeResetTimed *o,uint64_t budget)
{
    uint64_t used=0;
    TheronV1HostAudioClockResult r=theron_v1_host_audio_clock_advance(
        o->clock,o->pending_master,budget,&used);
    if (used>o->pending_master) goto fault;
    o->pending_master-=used;
    if (r==THERON_V1_CLOCK_BRIDGE_FRAME) return THERON_RESET_TIMED_FRAME;
    if (r!=THERON_V1_CLOCK_BRIDGE_ADVANCED) goto fault;
    return result(o->last);
fault:
    o->faulted=true; return THERON_RESET_TIMED_FAILED;
}
TheronV1NativeResetTimedResult theron_v1_native_reset_timed_step(
    TheronV1NativeResetTimed *o,uint64_t budget)
{
    if (!o || !o->bound || !o->clock || !o->reset.cpu) return THERON_RESET_TIMED_INVALID;
    if (o->faulted) return THERON_RESET_TIMED_FAILED;
    if (o->busy || o->pending_master) return THERON_RESET_TIMED_BLOCKED;
    if (o->clock->line->between_frames) return THERON_RESET_TIMED_FRAME;
    /* Conservative instruction preflight. The only long instructions are
     * the two TII clears. CSH changes speed on its last cycle. */
    uint16_t pc=o->reset.cpu->pc;
    unsigned maximum=pc==0xcb11 ? 17u+6u*0xffu :
        pc==0xcb1b ? 17u+6u*0x1dffu : pc==0xcb4a ? 17u+6u*10u : 8u;
    unsigned ratio=o->speed==THERON_CPU_CLOCK_HIGH ? 3u : 12u;
    uint64_t ticks=(uint64_t)maximum*ratio;
    if (pc==0xe0f4 && o->speed==THERON_CPU_CLOCK_LOW) ticks=27;
    if (!theron_v1_host_line_clock_can_advance(o->clock->line,ticks,budget))
        return THERON_RESET_TIMED_BLOCKED;
    TheronV1AdpcmSchedule probe=*o->clock->audio;
    TheronV1AdpcmAdvanceResult ar=theron_v1_adpcm_schedule_advance(&probe,ticks);
    if (ar==THERON_V1_ADPCM_ADVANCE_QUEUE_FULL) return THERON_RESET_TIMED_BACKPRESSURE;
    if (ar!=THERON_V1_ADPCM_ADVANCE_OK) return THERON_RESET_TIMED_INVALID;
    unsigned cycles=0; bool high=false;
    o->busy=true;
    o->last=theron_v1_native_reset_step(&o->reset,&cycles,&high);
    if (o->last==THERON_NATIVE_RESET_FAULT) {
        o->faulted=true; o->busy=false; return THERON_RESET_TIMED_FAILED;
    }
    o->pending_master=(uint64_t)cycles*ratio;
    if (high) {
        if (o->speed==THERON_CPU_CLOCK_LOW) o->pending_master=27;
        o->speed=THERON_CPU_CLOCK_HIGH;
    }
    TheronV1NativeResetTimedResult r=o->pending_master ? advance(o,budget) : result(o->last);
    o->busy=false; return r;
}
TheronV1NativeResetTimedResult theron_v1_native_reset_timed_drain(
    TheronV1NativeResetTimed *o,uint64_t budget)
{
    if (!o || !o->bound || !o->clock) return THERON_RESET_TIMED_INVALID;
    if (o->faulted) return THERON_RESET_TIMED_FAILED;
    if (o->busy) return THERON_RESET_TIMED_BLOCKED;
    if (o->clock->line->between_frames) return THERON_RESET_TIMED_FRAME;
    if (!theron_v1_host_line_clock_can_advance(o->clock->line,o->pending_master,budget))
        return THERON_RESET_TIMED_BLOCKED;
    if (!o->pending_master) return result(o->last);
    o->busy=true;
    TheronV1NativeResetTimedResult r=advance(o,budget);
    o->busy=false; return r;
}
bool theron_v1_native_reset_timed_next_frame(TheronV1NativeResetTimed *o)
{
    return o && o->bound && !o->busy && !o->faulted &&
        theron_v1_host_audio_clock_next_frame(o->clock);
}
