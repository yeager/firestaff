#ifndef THERON_V1_NATIVE_GRAPHICS_4875_H
#define THERON_V1_NATIVE_GRAPHICS_4875_H
#include "theron_v1_scene_cold_host.h"
/* Execute the loaded $4875 VDC initialization, including the interrupt-driven
 * $48A6 wait. The caller clocks every instruction and services IRQs.
 * Return to $3AD5 is the boundary; the trampoline owner restores banks. */
bool theron_v1_native_graphics_4875_step(TheronV1SceneColdMappedBus *,
    TheronV1ColdCpu *,unsigned *cycles);
bool theron_v1_native_graphics_4860_step(TheronV1SceneColdMappedBus *,
    TheronV1ColdCpu *,unsigned *cycles);
/* $48AF enters the live VDC write loop through the far trampoline. */
bool theron_v1_native_graphics_48af_step(TheronV1SceneColdMappedBus *,
    TheronV1ColdCpu *,unsigned *cycles);
#endif
