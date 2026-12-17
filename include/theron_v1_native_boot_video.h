#ifndef THERON_V1_NATIVE_BOOT_VIDEO_H
#define THERON_V1_NATIVE_BOOT_VIDEO_H
#include "theron_v1_scene_cold_mapped_bus.h"

/* Configure the source-derived display registers and IRQ RAM shadows for
 * direct entry at $4002. Requires MPR0=$FF, MPR1=$F8 and a functioning live
 * video I/O bus. Call before execution starts. Does not initialize CPU,
 * clocks, IRQ controller, VRAM, SAT or palette. Suppress presentation until
 * the game's own palette and VRAM clears have completed. The caller must
 * establish the remaining machine state through its native owners. */
bool theron_v1_native_boot_video_init(TheronV1SceneColdMappedBus *bus);
#endif
