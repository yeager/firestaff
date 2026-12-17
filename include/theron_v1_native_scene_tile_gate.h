#ifndef THERON_V1_NATIVE_SCENE_TILE_GATE_H
#define THERON_V1_NATIVE_SCENE_TILE_GATE_H
#include "theron_v1_scene_cold_host.h"

typedef struct {
    uint8_t gate[19],bounds[16];
    uint16_t gate_pc;
    uint32_t tag;
} TheronV1NativeSceneTileGateSource;
bool theron_v1_native_scene_tile_gate_read(const uint8_t *,size_t,const char *,
    TheronV1NativeSceneTileGateSource *);
typedef enum {
    THERON_NATIVE_TILE_GATE_INVALID=-1,
    THERON_NATIVE_TILE_GATE_STEP,
    THERON_NATIVE_TILE_GATE_LOOKUP,
    THERON_NATIVE_TILE_GATE_RETURN
} TheronV1NativeSceneTileGateResult;
/* Execute $50F1/$50F6 bounds checks and their source call frames.
 * LOOKUP leaves $50C7/$50CC pending with its BSR frame pushed. After
 * the caller executes that routine through RTS, resume at $50FD/$5102.
 * RETURN has consumed the $A010 caller frame. The caller owns clock
 * advancement and IRQ sampling at each instruction boundary. */
TheronV1NativeSceneTileGateResult theron_v1_native_scene_tile_gate_step(
    const TheronV1NativeSceneTileGateSource *,TheronV1SceneColdMappedBus *,
    TheronV1ColdCpu *,unsigned *cycles);
#endif
