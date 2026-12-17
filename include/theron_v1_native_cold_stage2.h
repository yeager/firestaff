#ifndef THERON_V1_NATIVE_COLD_STAGE2_H
#define THERON_V1_NATIVE_COLD_STAGE2_H
#include "theron_v1_native_cold_runtime.h"
#include "theron_v1_cold_stage2_timed.h"

/* Stable-address owner for the alternate live $4002 entry. Use stage2 for
 * execution and frame advancement, runtime for shared video/scanout. The
 * alternate $40FA startup controller must remain idle. */
typedef struct {
    TheronV1NativeColdRuntime runtime;
    TheronV1ColdStage2Timed stage2;
} TheronV1NativeColdStage2;
/* Caller supplies the live machine at $4002, including completed CD writes.
 * This function checks the source prefix against the retained media receipt
 * and never copies, resets or advances the supplied hardware. */
bool theron_v1_native_cold_stage2_bind(TheronV1NativeColdStage2 *,
    const Theron_V1_BootProfile *,const TheronV1SceneColdBusStorage *,
    const uint8_t mpr[8],const TheronV1ColdCpu *,TheronV1VdcDisplayClock *,
    TheronV1VcePalettePorts *,uint8_t *vce_control,TheronV1AdpcmSchedule *,
    uint16_t phase,uint64_t completed_lines,TheronV1HostScanCallback,void *,
    TheronV1CpuClockSpeed,TheronColdServiceSpeed,void *speed_context);
#endif
