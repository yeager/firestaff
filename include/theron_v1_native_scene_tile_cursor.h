#ifndef THERON_V1_NATIVE_SCENE_TILE_CURSOR_H
#define THERON_V1_NATIVE_SCENE_TILE_CURSOR_H
#include "theron_v1_scene_cold_host.h"
typedef struct { uint8_t cursor[0x2e],empty[6],partial[0xc1]; uint32_t tag; }
    TheronV1NativeSceneTileCursorSource;
bool theron_v1_native_scene_tile_cursor_read(const uint8_t *,size_t,const char *,
    TheronV1NativeSceneTileCursorSource *);
typedef enum {
    THERON_NATIVE_TILE_CURSOR_INVALID=-1,
    THERON_NATIVE_TILE_CURSOR_STEP,
    THERON_NATIVE_TILE_CURSOR_RETURN
} TheronV1NativeTileCursorResult;
/* Execute $C71A (or empty $C612) through $CA98 and the cursor RTS.
 * RETURN leaves $C525. MPR0=$FF and live VDC callbacks are required.
 * Caller owns clock and interrupt arbitration. */
TheronV1NativeTileCursorResult theron_v1_native_scene_tile_cursor_step(
    const TheronV1NativeSceneTileCursorSource *,TheronV1SceneColdMappedBus *,
    TheronV1ColdCpu *,unsigned *cycles);
#endif
