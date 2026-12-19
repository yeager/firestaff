#ifndef THERON_V1_NATIVE_STARTUP_BAT_H
#define THERON_V1_NATIVE_STARTUP_BAT_H
#include "theron_v1_scene_cold_host.h"
#include "theron_v1_startup_bat_call.h"

typedef enum {
    THERON_NATIVE_BAT_INVALID=-1,
    THERON_NATIVE_BAT_STEP,
    THERON_NATIVE_BAT_WAIT,
    THERON_NATIVE_BAT_RESTORE
} TheronV1NativeStartupBatResult;

/* Execute one authenticated instruction of the bank-$6D BAT routine.
 * WAIT leaves the real JSR frame and PC at $4526/$452C. The caller owns
 * the wait, interrupt arbitration and all clocks. RESTORE leaves PC at the
 * far wrapper's restore instruction after executing the callee RTS.
 * Bus I/O must be connected to the same live VDC used by the caller. */
TheronV1NativeStartupBatResult theron_v1_native_startup_bat_step(
    const TheronV1StartupBatCallSource *,TheronV1SceneColdMappedBus *,
    TheronV1ColdCpu *,unsigned *cycles);
#endif
