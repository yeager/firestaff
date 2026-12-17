#ifndef THERON_V1_STARTUP_TIMING_H
#define THERON_V1_STARTUP_TIMING_H
#include "theron_v1_startup_sequence.h"

typedef struct {
    unsigned cpu_cycles;
    bool hardware_advanced;
} TheronV1StartupTiming;

/* Execute one startup sequence step. On success, cpu_cycles is the
 * instruction's base HuC6280 cycle count, or zero when hardware_advanced
 * is true. In that case the existing wait callbacks have already advanced
 * the hardware. This includes IRQ results. The caller advances hardware
 * for non-timed steps and owns IRQ arbitration/entry and bus stalls.
 * This is instruction-level metadata, not bus-cycle scheduling.
 * Invalid or unsupported states return INVALID with zero metadata. */
TheronV1StartupSequenceResult theron_v1_startup_sequence_step_timed(
    const TheronV1StartupSequenceSource *,TheronV1StartupSequence *,
    TheronV1SystemIrq1Cpu *,uint8_t mpr[8],const TheronV1HostCpuIrqBus *,
    const TheronV1SceneClock *,TheronV1VdcDisplayClock *,TheronV1SceneHostIrq *,
    const TheronV1SceneWaitHardware *,uint16_t *vector,TheronV1StartupTiming *);
#endif
