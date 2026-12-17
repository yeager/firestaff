#ifndef THERON_V1_NATIVE_GAME_PALETTE_H
#define THERON_V1_NATIVE_GAME_PALETTE_H
#include "theron_v1_native_game_raster.h"

typedef struct { bool ready,jp; } TheronV1NativeGamePaletteSource;
typedef struct {
    TheronV1SceneColdHost *host;
    TheronV1HostAudioClockBridge *audio;
    TheronV1CpuClockSpeed speed;
    uint64_t remaining_master;
    bool jp,active,returned,faulted;
} TheronV1NativeGamePalette;
typedef enum {
    THERON_GAME_PALETTE_ERROR=-1,
    THERON_GAME_PALETTE_STEP,
    THERON_GAME_PALETTE_FRAME,
    THERON_GAME_PALETTE_RETURN
} TheronV1NativeGamePaletteResult;

bool theron_v1_native_game_palette_source(const uint8_t *,size_t,const char *,
    TheronV1NativeGamePaletteSource *);
/* Begin after the raster BSR at $4359 JP/$435C US. The live stack must
 * contain the regional BSR return. The caller lends exclusive CPU and clock
 * ownership through the actual RTS. */
bool theron_v1_native_game_palette_begin(TheronV1NativeGamePalette *,
    const TheronV1NativeGamePaletteSource *,TheronV1SceneColdHost *,
    TheronV1HostAudioClockBridge *,TheronV1CpuClockSpeed);
/* On FRAME acknowledge the next frame and retry. RETURN leaves the CPU
 * immediately after the source BSR with its clock fully drained. */
TheronV1NativeGamePaletteResult theron_v1_native_game_palette_step(
    TheronV1NativeGamePalette *,uint64_t budget);
#endif
