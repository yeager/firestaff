#ifndef THERON_V1_HOST_STARTUP_WAIT_IRQ_H
#define THERON_V1_HOST_STARTUP_WAIT_IRQ_H

#include "theron_v1_startup_timing.h"

typedef enum {
    THERON_HOST_START_WAIT_INVALID=-1,
    THERON_HOST_START_WAIT_CONTINUE,
    THERON_HOST_START_WAIT_IRQ_ENTERED,
    THERON_HOST_START_WAIT_OTHER_IRQ
} TheronV1HostStartupWaitResult;

/* Execute one timed CMP/BEQ in the startup wait. If VDC IRQ1 wins,
 * perform CPU entry using the same live bus and preserve the reservation
 * for the system handler. OTHER_IRQ leaves entry to the caller.
 * The bus callbacks own device advancement and the last-cycle sample.
 * The caller executes the handler and RTI before resuming the wait.
 * Ordinary startup instructions are outside this helper. */
TheronV1HostStartupWaitResult theron_v1_host_startup_wait_irq_step(
    const TheronV1StartupSequenceSource *,TheronV1StartupSequence *,
    TheronV1SystemIrq1Cpu *,uint8_t mpr[8],const TheronV1HostCpuIrqBus *,
    const TheronV1SceneClock *,TheronV1VdcDisplayClock *,
    TheronV1SceneHostIrq *,uint16_t *vector,TheronV1CpuIrqSample *entry_sample);
#endif
