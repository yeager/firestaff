#ifndef THERON_V1_NATIVE_GAME_ENTRY_IO_H
#define THERON_V1_NATIVE_GAME_ENTRY_IO_H
#include "theron_v1_scene_cold_mapped_bus.h"

/* State at the direct game entry epoch. The two counters are the live
 * System Card VBlank counters at $2241/$2249. The five bytes are the
 * previous sampled pad states at $2228..$222C, in source order. The caller
 * supplies the state of its chosen boot/input timeline. */
typedef struct {
    uint8_t vblank_count_a,vblank_count_b;
    uint8_t previous_pad[5];
} TheronV1NativeGameEntryIo;

/* Initialize only the additional RAM read before write through the first
 * game VBlank IRQ. Call once after the game ABI initializer and before
 * executing $4002. Reset clears $2200..$3FFF and writes $1F to $2227.
 * The counters are incremented by the live source IRQ before game entry.
 * The caller must supply the prior pad samples and counter values from
 * its boot timeline. Failure may leave partial writes. */
bool theron_v1_native_game_entry_io_init(TheronV1SceneColdMappedBus *,
    const TheronV1NativeGameEntryIo *);
#endif
