#include "theron_v1_master_scan_clock.h"

bool theron_v1_master_scan_init(TheronV1MasterScanClock *clock,
    uint16_t phase,uint64_t completed_lines)
{
    if (!clock || phase>=THERON_MASTER_TICKS_PER_LINE) return false;
    *clock=(TheronV1MasterScanClock){
        .completed_lines=completed_lines,.phase=phase,.initialized=true
    };
    return true;
}

bool theron_v1_master_scan_advance(TheronV1MasterScanClock *clock,
    uint64_t ticks,uint64_t budget,TheronV1MasterScanBoundary boundary,void *context)
{
    if (!clock || !clock->initialized || clock->advancing ||
        clock->phase>=THERON_MASTER_TICKS_PER_LINE ||
        ticks>UINT64_MAX-clock->elapsed_master) return false;

    /* Avoid adding phase to ticks before division. */
    uint64_t lines=ticks/THERON_MASTER_TICKS_PER_LINE;
    unsigned tail=(unsigned)(ticks%THERON_MASTER_TICKS_PER_LINE)+clock->phase;
    if (tail>=THERON_MASTER_TICKS_PER_LINE) ++lines;
    if (lines>budget || lines>UINT64_MAX-clock->completed_lines ||
        (lines && !boundary)) return false;

    clock->advancing=true;
    uint64_t remaining=ticks;
    for (uint64_t i=0;i<lines;++i) {
        unsigned distance=THERON_MASTER_TICKS_PER_LINE-clock->phase;
        clock->elapsed_master+=distance;
        remaining-=distance;
        clock->phase=0;
        ++clock->completed_lines;
        boundary(context,clock->completed_lines,clock->elapsed_master);
    }
    clock->elapsed_master+=remaining;
    clock->phase=(uint16_t)(clock->phase+remaining);
    clock->advancing=false;
    return true;
}

bool theron_v1_master_scan_advance_cpu(TheronV1MasterScanClock *clock,
    uint64_t cycles,TheronV1CpuClockSpeed speed,uint64_t budget,
    TheronV1MasterScanBoundary boundary,void *context)
{
    unsigned ratio;
    if (speed==THERON_CPU_CLOCK_HIGH) ratio=3u;
    else if (speed==THERON_CPU_CLOCK_LOW) ratio=12u;
    else return false;
    if (cycles>UINT64_MAX/ratio) return false;
    return theron_v1_master_scan_advance(clock,cycles*ratio,budget,boundary,context);
}
