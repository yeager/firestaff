#ifndef THERON_V1_NATIVE_SAVE_RESTORE_GATE_H
#define THERON_V1_NATIVE_SAVE_RESTORE_GATE_H
#include "theron_v1_scene_cold_host.h"

typedef enum {
    THERON_RESTORE_GATE_INVALID=-1,
    THERON_RESTORE_GATE_STEP,
    THERON_RESTORE_GATE_RETURN,
    THERON_RESTORE_GATE_COPY
} TheronV1RestoreGateResult;

/* Source-qualified JSR at $CC0A (US) / $CBF7 (JP), and its gate.
 * The enclosing owner must establish the live caller and IRQ timing.
 * RETURN leaves PC on RTS, COPY on CLX with the caller frame still stacked.
 * Neither result performs the copy or establishes game-driven restoration. */
bool theron_v1_native_save_restore_gate_begin(
    TheronV1SceneColdMappedBus *,TheronV1ColdCpu *,bool jp,unsigned *cycles);
TheronV1RestoreGateResult theron_v1_native_save_restore_gate_step(
    TheronV1SceneColdMappedBus *,TheronV1ColdCpu *,bool jp,unsigned *cycles);
bool theron_v1_native_save_restore_gate_return(
    TheronV1SceneColdMappedBus *,TheronV1ColdCpu *,bool jp,unsigned *cycles);
/* One complete iteration of the original first bounds-copy loop.
 * The caller must own the live frame and exclude interrupts during this chunk.
 * done stops at the second CLX; it does not restore the full game. */
bool theron_v1_native_save_restore_bounds(
    TheronV1SceneColdMappedBus *,TheronV1ColdCpu *,bool jp,
    unsigned *cycles,bool *done);
/* One complete iteration of the second original copy loop. done stops
 * before the third CLX. The owner must exclude interrupts during the chunk. */
bool theron_v1_native_save_restore_bounds_second(
    TheronV1SceneColdMappedBus *,TheronV1ColdCpu *,bool jp,
    unsigned *cycles,bool *done);
/* Third copy loop, ending at the original RTS. Each call owns one
 * iteration, with interrupts excluded by the enclosing owner. */
bool theron_v1_native_save_restore_bounds_third(
    TheronV1SceneColdMappedBus *,TheronV1ColdCpu *,bool jp,
    unsigned *cycles,bool *done);
bool theron_v1_native_save_restore_bounds_return(
    TheronV1SceneColdMappedBus *,TheronV1ColdCpu *,bool jp,unsigned *cycles);
#endif
