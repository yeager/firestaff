#ifndef THERON_V1_NATIVE_BOOT_POINTER_H
#define THERON_V1_NATIVE_BOOT_POINTER_H
#include "theron_v1_scene_cold_host.h"

/* Execute one source instruction in the first $40B7 -> $4814 pointer
 * setup. The caller clocks the returned cycles and owns IRQ arbitration.
 * The final JSR leaves $4840 on the stack and PC at $383E. */
bool theron_v1_native_boot_pointer_step(TheronV1SceneColdMappedBus *,
    TheronV1ColdCpu *,unsigned *cycles);
#endif
