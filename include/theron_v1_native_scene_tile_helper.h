#ifndef THERON_V1_NATIVE_SCENE_TILE_HELPER_H
#define THERON_V1_NATIVE_SCENE_TILE_HELPER_H
#include "theron_v1_scene_cold_host.h"
typedef struct {
    uint8_t entry[478], trampoline[101];
    uint16_t entry_pc, trampoline_pc, next_pc, gate_pc, family_pc;
    uint32_t tag;
} TheronV1NativeSceneTileHelperSource;
bool theron_v1_native_scene_tile_helper_read(const uint8_t *,size_t,const char *,
    TheronV1NativeSceneTileHelperSource *);
typedef enum {
    THERON_NATIVE_TILE_HELPER_INVALID=-1, THERON_NATIVE_TILE_HELPER_STEP,
    THERON_NATIVE_TILE_HELPER_CALL,
    THERON_NATIVE_TILE_HELPER_GATE, THERON_NATIVE_TILE_HELPER_FAMILY,
    THERON_NATIVE_TILE_HELPER_OPEN, THERON_NATIVE_TILE_HELPER_DISPATCH,
    THERON_NATIVE_TILE_HELPER_ROUTE, THERON_NATIVE_TILE_HELPER_FAMILY_CALL
} TheronV1NativeSceneTileHelperResult;
/* Execute $5527/$5529, including its inline-byte trampoline and live TDD.
 * CALL has pushed the JSR frame for $5034/$5039. Resume at entry+15
 * after its RTS. GATE has pushed the $50F1/$50F6 frame. Resume at
 * entry+22 after its RTS. FAMILY stops before the family branch with
 * $48/$B9/$47 set. Resume there to OPEN at $55B1/$55AF or
 * DISPATCH at $562B/$5629. Resume DISPATCH to ROUTE at the next
 * ground/object/external/finish boundary or FAMILY_CALL with a live JSR
 * frame. OPEN can also occur after the $C0 family branch. Caller owns clocks/IRQ.
 * The trampoline also restores its saved bytes on the eventual square RTS.
 * Supported TDD lengths are three and six bytes (35 and 53 cycles). */
TheronV1NativeSceneTileHelperResult theron_v1_native_scene_tile_helper_step(
    const TheronV1NativeSceneTileHelperSource *,TheronV1SceneColdMappedBus *,
    TheronV1ColdCpu *,unsigned *);
#endif
