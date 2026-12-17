#ifndef THERON_V1_NATIVE_SCENE_TILE_ENTRY_H
#define THERON_V1_NATIVE_SCENE_TILE_ENTRY_H
#include "theron_v1_scene_cold_host.h"
typedef struct { uint8_t call[3],tile[0x35],mapper[10]; uint16_t mapper_pc; uint32_t tag; }
    TheronV1NativeSceneTileEntrySource;
bool theron_v1_native_scene_tile_entry_read(const uint8_t *,size_t,const char *,
    TheronV1NativeSceneTileEntrySource *);
typedef enum {
    THERON_NATIVE_TILE_ENTRY_INVALID=-1,
    THERON_NATIVE_TILE_ENTRY_STEP,
    THERON_NATIVE_TILE_ENTRY_EMPTY,
    THERON_NATIVE_TILE_ENTRY_PLANES
} TheronV1NativeTileEntryResult;
/* Execute $C522→$C618 and the shared-stream mapper if needed.
 * EMPTY stops at $C612, PLANES at $C64D. Caller owns clocks and IRQs. */
TheronV1NativeTileEntryResult theron_v1_native_scene_tile_entry_step(
    const TheronV1NativeSceneTileEntrySource *,TheronV1SceneColdMappedBus *,
    TheronV1ColdCpu *,unsigned *cycles);
#endif
