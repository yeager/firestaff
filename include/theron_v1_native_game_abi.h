#ifndef THERON_V1_NATIVE_GAME_ABI_H
#define THERON_V1_NATIVE_GAME_ABI_H
#include "theron_v1_boot.h"
#include "theron_v1_scene_cold_host.h"

/* Enter the game at its observed $4002 ABI. This is a semantic host
 * bootstrap, not a System Card emulator. Requires a fresh bound bus with
 * live video I/O, authenticated profile and caller-owned validity storage.
 * The caller owns clock phase, IRQ controller and presentation. Suppress
 * presentation until the game's $4511 VRAM clear has completed. The caller
 * must mark omitted firmware VRAM unavailable on the live VDC.
 *
 * The validity object must outlive the bus and any stage-two handoff.
 * Failed initialization can leave partial bus writes. Discard the machine
 * on failure. No firmware or trace image is required at runtime. */
bool theron_v1_native_game_abi_init(TheronV1SceneColdMappedBus *,
    TheronV1ColdCpu *,TheronV1ColdMemoryValidity *,const Theron_V1_BootProfile *);
#endif
