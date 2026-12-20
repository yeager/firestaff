#ifndef THERON_V1_NATIVE_SAVE_BOOT_H
#define THERON_V1_NATIVE_SAVE_BOOT_H
#include "theron_v1_scene_cold_host.h"

typedef enum {
    THERON_SAVE_BOOT_INVALID=-1,
    THERON_SAVE_BOOT_STEP,
    THERON_SAVE_BOOT_TII,
    THERON_SAVE_BOOT_FADE
} TheronV1SaveBootResult;

/* CD-loaded startup, not the cold IPL. TII leaves the CPU at $4002 for
 * the caller's clocked block transfer. FADE leaves the authentic JSR frame
 * on the stack and PC at $E02D for the System Card service. */
TheronV1SaveBootResult theron_v1_native_save_boot_step(
    TheronV1SceneColdMappedBus *,TheronV1ColdCpu *,unsigned *cycles);
#endif
