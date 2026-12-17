#ifndef THERON_V1_NATIVE_SCENE_TILE_HELPER_H
#define THERON_V1_NATIVE_SCENE_TILE_HELPER_H
#include "theron_v1_scene_cold_host.h"
typedef struct {
    uint8_t entry[15], trampoline[101];
    uint16_t entry_pc, trampoline_pc, next_pc;
    uint32_t tag;
} TheronV1NativeSceneTileHelperSource;
bool theron_v1_native_scene_tile_helper_read(const uint8_t *,size_t,const char *,
    TheronV1NativeSceneTileHelperSource *);
typedef enum {
    THERON_NATIVE_TILE_HELPER_INVALID=-1, THERON_NATIVE_TILE_HELPER_STEP,
    THERON_NATIVE_TILE_HELPER_CALL
} TheronV1NativeSceneTileHelperResult;
/* Execute $5527/$5529, including its inline-byte trampoline and live TDD.
 * CALL has pushed the JSR frame for $5034/$5039. Caller owns clocks/IRQ.
 * The trampoline also restores its saved bytes on the eventual square RTS.
 * Supported TDD lengths are three and six bytes (35 and 53 cycles). */
TheronV1NativeSceneTileHelperResult theron_v1_native_scene_tile_helper_step(
    const TheronV1NativeSceneTileHelperSource *,TheronV1SceneColdMappedBus *,
    TheronV1ColdCpu *,unsigned *);
#endif
