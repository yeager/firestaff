#ifndef THERON_V1_STARTUP_TRANSFER_H
#define THERON_V1_STARTUP_TRANSFER_H
#include "theron_v1_scene_cold_mapped_bus.h"
#include "theron_v1_scene_cold_host.h"

typedef enum {
    THERON_STARTUP_TRANSFER_INVALID=-1,
    THERON_STARTUP_TRANSFER_STEP=0,
    THERON_STARTUP_TRANSFER_CD,
    THERON_STARTUP_TRANSFER_RETURN
} TheronV1StartupTransferResult;

/* Execute one instruction in the authenticated live RAM helper $383E.
 * Caller owns clock/IRQ arbitration between instructions and must advance
 * cycles before the next step. At CD, $E009 has a real JSR frame on the
 * stack. Run the existing CD service and resume with its actual CPU state.
 * RETURN follows the helper's RTS. No firmware or media is retained. */
TheronV1StartupTransferResult theron_v1_startup_transfer_step(
    TheronV1SceneColdMappedBus *,TheronV1ColdCpu *,unsigned *cycles);
#endif
