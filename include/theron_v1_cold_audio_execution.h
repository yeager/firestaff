#ifndef THERON_V1_COLD_AUDIO_EXECUTION_H
#define THERON_V1_COLD_AUDIO_EXECUTION_H

#include "theron_v1_cold_line_bridge.h"
#include "theron_v1_host_audio_clock_bridge.h"

/* Borrowed, single-threaded owners. While bound, execute and drain only
 * through this composite. The line and audio bridge must share the same
 * line owner. Callbacks cannot mutate or advance these owners. */
typedef struct {
    TheronV1ColdLineBridge *cold;
    TheronV1HostAudioClockBridge *audio;
    bool bound,busy,faulted;
} TheronV1ColdAudioExecution;

typedef enum {
    THERON_COLD_AUDIO_INVALID=-1,
    THERON_COLD_AUDIO_FAILED=-2,
    THERON_COLD_AUDIO_BLOCKED=-3,
    THERON_COLD_AUDIO_BACKPRESSURE=-4,
    THERON_COLD_AUDIO_OVERFLOW=-5,
    THERON_COLD_AUDIO_READY=0,
    THERON_COLD_AUDIO_STEP,
    THERON_COLD_AUDIO_EXTERNAL,
    THERON_COLD_AUDIO_BOUNDARY,
    THERON_COLD_AUDIO_FRAME
} TheronV1ColdAudioResult;

bool theron_v1_cold_audio_execution_bind(TheronV1ColdAudioExecution *owner,
    TheronV1ColdLineBridge *cold,TheronV1HostAudioClockBridge *audio);

/* Preflight line budget and audio capacity before the CPU instruction.
 * On FRAME the instruction has committed. The cold owner's pending_master
 * contains any remaining ticks and last_cpu_result holds the CPU outcome.
 * Audio advances only by the line owner's actual consumed time. */
TheronV1ColdAudioResult theron_v1_cold_audio_execution_step(
    TheronV1ColdAudioExecution *owner,TheronV1CpuClockSpeed speed,uint64_t boundary_budget);

/* Resume outstanding ticks after next_frame. Backpressure is retryable
 * after the caller mixes queued audio. Failure after CPU commit latches
 * the composite and cold owner; reconstruct from a known state. */
TheronV1ColdAudioResult theron_v1_cold_audio_execution_drain(
    TheronV1ColdAudioExecution *owner,uint64_t boundary_budget);
bool theron_v1_cold_audio_execution_next_frame(TheronV1ColdAudioExecution *owner);
#endif
