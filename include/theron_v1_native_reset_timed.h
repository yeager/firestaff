#ifndef THERON_V1_NATIVE_RESET_TIMED_H
#define THERON_V1_NATIVE_RESET_TIMED_H
#include "theron_v1_native_reset.h"
#include "theron_v1_host_audio_clock_bridge.h"

/* Stable-address owner. CPU, mapped bus and audio clock are borrowed.
 * The clock may already have the live CD drive attached. */
typedef struct {
    TheronV1NativeReset reset;
    TheronV1HostAudioClockBridge *clock;
    TheronV1CpuClockSpeed speed;
    uint64_t pending_master;
    TheronV1NativeResetResult last;
    bool bound,busy,faulted;
} TheronV1NativeResetTimed;
typedef enum {
    THERON_RESET_TIMED_INVALID=-1,
    THERON_RESET_TIMED_FAILED=-2,
    THERON_RESET_TIMED_BLOCKED=-3,
    THERON_RESET_TIMED_BACKPRESSURE=-4,
    THERON_RESET_TIMED_STEP=0,
    THERON_RESET_TIMED_IRQ,
    THERON_RESET_TIMED_BOUNDARY,
    THERON_RESET_TIMED_FRAME
} TheronV1NativeResetTimedResult;
/* Bind at hardware reset. Clock and CPU must be at the same epoch.
 * The caller owns hardware IRQ arbitration and execution of any winning
 * handler. After CLI, resume the IRQ window only after sampling live inputs. */
bool theron_v1_native_reset_timed_bind(TheronV1NativeResetTimed *,
    TheronV1SceneColdMappedBus *,TheronV1ColdCpu *,TheronV1HostAudioClockBridge *,
    TheronV1CpuClockSpeed);
TheronV1NativeResetTimedResult theron_v1_native_reset_timed_step(
    TheronV1NativeResetTimed *,uint64_t boundary_budget);
TheronV1NativeResetTimedResult theron_v1_native_reset_timed_drain(
    TheronV1NativeResetTimed *,uint64_t boundary_budget);
bool theron_v1_native_reset_timed_next_frame(TheronV1NativeResetTimed *);
#endif
