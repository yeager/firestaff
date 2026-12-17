#ifndef THERON_V1_COLD_START_CONTROLLER_H
#define THERON_V1_COLD_START_CONTROLLER_H
#include "theron_v1_cold_audio_execution.h"
#include "theron_v1_scene_cold_service.h"

/* Own the startup handoff and speed state. Execution and hardware remain
 * borrowed. The caller must exclusively route startup steps through this
 * controller. The speed callback observes source CSL/CSH transitions. */
typedef struct {
    TheronV1ColdAudioExecution *execution;
    TheronV1ColdService service;
    TheronColdServiceSpeed speed_changed;
    void *context;
    TheronV1CpuClockSpeed speed;
    bool bound,busy,service_active,faulted;
} TheronV1ColdStartController;

typedef enum {
    THERON_COLD_START_INVALID=-1,
    THERON_COLD_START_FAILED=-2,
    THERON_COLD_START_BLOCKED=-3,
    THERON_COLD_START_BACKPRESSURE=-4,
    THERON_COLD_START_OVERFLOW=-5,
    THERON_COLD_START_UNSUPPORTED=-6,
    THERON_COLD_START_READY=0,
    THERON_COLD_START_STEP,
    THERON_COLD_START_SERVICE,
    THERON_COLD_START_WAIT,
    THERON_COLD_START_RETURNED,
    THERON_COLD_START_BOUNDARY,
    THERON_COLD_START_FRAME
} TheronV1ColdStartResult;

bool theron_v1_cold_start_bind(TheronV1ColdStartController *controller,
    TheronV1ColdAudioExecution *execution,TheronV1CpuClockSpeed initial_speed,
    TheronColdServiceSpeed speed_changed,void *context);

/* Run one native cold instruction. SERVICE means the CPU has entered an
 * external service. Finish any frame handoff and drain first. */
TheronV1ColdStartResult theron_v1_cold_start_step(
    TheronV1ColdStartController *controller,uint64_t boundary_budget);
TheronV1ColdStartResult theron_v1_cold_start_drain(
    TheronV1ColdStartController *controller,uint64_t boundary_budget);
bool theron_v1_cold_start_next_frame(TheronV1ColdStartController *controller);

/* Begin only the supported source service at the live CPU handoff.
 * Unsupported is a preflight rejection. No service duration is inferred. */
TheronV1ColdStartResult theron_v1_cold_start_service_begin(
    TheronV1ColdStartController *controller);
/* One live status read. The caller owns when to poll. */
TheronV1ColdStartResult theron_v1_cold_start_service_poll(
    TheronV1ColdStartController *controller);
/* Account caller-supplied service elapsed master ticks through the shared
 * audio/line clock. consumed is valid on frame and failure. The caller
 * retains any remainder and starts the next frame before retrying. */
TheronV1ColdStartResult theron_v1_cold_start_service_advance(
    TheronV1ColdStartController *controller,uint64_t ticks,uint64_t boundary_budget,
    uint64_t *consumed);
#endif
