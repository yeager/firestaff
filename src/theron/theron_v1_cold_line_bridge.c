#include "theron_v1_cold_line_bridge.h"

bool theron_v1_cold_line_bridge_bind(TheronV1ColdLineBridge *bridge,
    TheronV1SceneColdHost *cpu,TheronV1HostLineClock *clock)
{
    if (!bridge || !cpu || !cpu->bound || !clock ||
        !theron_v1_host_line_clock_can_advance(clock,0,0)) return false;
    *bridge=(TheronV1ColdLineBridge){
        .cpu=cpu,.clock=clock,.last_cpu_result=THERON_COLD_HOST_INVALID,.bound=true
    };
    return true;
}

static TheronV1ColdLineResult advance_pending(TheronV1ColdLineBridge *b,uint64_t budget)
{
    uint64_t consumed=0;
    TheronV1HostLineClockResult result=theron_v1_host_line_clock_advance(
        b->clock,b->pending_master,budget,&consumed);
    b->pending_master-=consumed;
    if (result==THERON_HOST_LINE_CLOCK_FAILED || result==THERON_HOST_LINE_CLOCK_INVALID) {
        b->faulted=true;
        return THERON_COLD_LINE_FAILED;
    }
    return result==THERON_HOST_LINE_CLOCK_FRAME ? THERON_COLD_LINE_FRAME : THERON_COLD_LINE_READY;
}

TheronV1ColdLineResult theron_v1_cold_line_bridge_step(
    TheronV1ColdLineBridge *b,TheronV1CpuClockSpeed speed,uint64_t budget)
{
    if (!b || !b->bound || !b->cpu || !b->clock) return THERON_COLD_LINE_INVALID;
    if (b->faulted) return THERON_COLD_LINE_FAILED;
    if (b->busy || b->pending_master) return THERON_COLD_LINE_BLOCKED;
    if (b->clock->between_frames) return THERON_COLD_LINE_FRAME;
    unsigned ratio,cycles;
    if (speed==THERON_CPU_CLOCK_HIGH) ratio=3;
    else if (speed==THERON_CPU_CLOCK_LOW) ratio=12;
    else return THERON_COLD_LINE_INVALID;
    if (!theron_v1_scene_cold_host_cycles(b->cpu,&cycles)) return THERON_COLD_LINE_INVALID;
    uint64_t ticks=(uint64_t)cycles*ratio;
    if (!theron_v1_host_line_clock_can_advance(b->clock,ticks,budget))
        return THERON_COLD_LINE_BLOCKED;

    b->busy=true;
    TheronV1ColdHostResult cpu_result=theron_v1_scene_cold_host_step(b->cpu);
    b->last_cpu_result=cpu_result;
    if (cpu_result==THERON_COLD_HOST_INVALID) {
        b->busy=false; return THERON_COLD_LINE_INVALID;
    }
    b->pending_master=ticks;
    if (ticks) {
        TheronV1ColdLineResult time_result=advance_pending(b,budget);
        if (time_result!=THERON_COLD_LINE_READY) {
            b->busy=false; return time_result;
        }
    }
    b->busy=false;
    if (cpu_result==THERON_COLD_HOST_EXTERNAL) return THERON_COLD_LINE_EXTERNAL;
    if (cpu_result==THERON_COLD_HOST_BOUNDARY) return THERON_COLD_LINE_BOUNDARY;
    return THERON_COLD_LINE_STEP;
}

TheronV1ColdLineResult theron_v1_cold_line_bridge_drain(
    TheronV1ColdLineBridge *b,uint64_t budget)
{
    if (!b || !b->bound || !b->cpu || !b->clock) return THERON_COLD_LINE_INVALID;
    if (b->faulted) return THERON_COLD_LINE_FAILED;
    if (b->busy) return THERON_COLD_LINE_BLOCKED;
    if (b->clock->between_frames) return THERON_COLD_LINE_FRAME;
    if (!theron_v1_host_line_clock_can_advance(b->clock,b->pending_master,budget))
        return THERON_COLD_LINE_BLOCKED;
    if (!b->pending_master) return THERON_COLD_LINE_READY;
    b->busy=true;
    TheronV1ColdLineResult result=advance_pending(b,budget);
    b->busy=false;
    return result;
}
