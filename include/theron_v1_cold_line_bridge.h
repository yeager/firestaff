#ifndef THERON_V1_COLD_LINE_BRIDGE_H
#define THERON_V1_COLD_LINE_BRIDGE_H

#include "theron_v1_scene_cold_host.h"
#include "theron_v1_host_line_clock.h"

/* Noncopyable while bound. CPU and clock remain caller-owned. Clock
 * callbacks must not mutate the CPU, bridge or clock owner. */
typedef struct {
    TheronV1SceneColdHost *cpu;
    TheronV1HostLineClock *clock;
    uint64_t pending_master;
    TheronV1ColdHostResult last_cpu_result;
    bool bound,busy,faulted;
} TheronV1ColdLineBridge;

typedef enum {
    THERON_COLD_LINE_INVALID=-1,
    THERON_COLD_LINE_FAILED=-2,
    THERON_COLD_LINE_BLOCKED=-3,
    THERON_COLD_LINE_READY=0,
    THERON_COLD_LINE_STEP,
    THERON_COLD_LINE_EXTERNAL,
    THERON_COLD_LINE_BOUNDARY,
    THERON_COLD_LINE_FRAME
} TheronV1ColdLineResult;

bool theron_v1_cold_line_bridge_bind(TheronV1ColdLineBridge *bridge,
    TheronV1SceneColdHost *cpu,TheronV1HostLineClock *clock);

/* Preflight the entire instruction's time before executing it. Speed
 * applies to every cycle of this instruction. On FRAME, the instruction
 * has already executed and last_cpu_result records its outcome. Begin
 * the next frame and drain pending_master before executing another CPU
 * instruction. The frame may split a CPU cycle. */
TheronV1ColdLineResult theron_v1_cold_line_bridge_step(
    TheronV1ColdLineBridge *bridge,TheronV1CpuClockSpeed speed,uint64_t boundary_budget);

/* Advance only the outstanding master ticks. READY means fully drained.
 * A device/callback failure latches FAILED after any committed CPU and
 * clock progress. Discard or reconstruct from a known state. */
TheronV1ColdLineResult theron_v1_cold_line_bridge_drain(
    TheronV1ColdLineBridge *bridge,uint64_t boundary_budget);
#endif
