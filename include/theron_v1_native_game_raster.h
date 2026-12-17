#ifndef THERON_V1_NATIVE_GAME_RASTER_H
#define THERON_V1_NATIVE_GAME_RASTER_H
#include "theron_v1_scene_cold_host.h"
#include "theron_v1_host_audio_clock_bridge.h"
#include "theron_v1_host_cpu_irq.h"

typedef struct { bool ready,jp; } TheronV1NativeGameRasterSource;
typedef struct {
    TheronV1SceneColdHost *host;
    TheronV1HostAudioClockBridge *audio;
    TheronV1NativeGameRasterSource source;
    TheronV1CpuClockSpeed speed;
    uint64_t remaining_master;
    bool active,boundary,faulted;
} TheronV1NativeGameRaster;

typedef enum {
    THERON_GAME_RASTER_ERROR=-1,
    THERON_GAME_RASTER_STEP,
    THERON_GAME_RASTER_FRAME,
    THERON_GAME_RASTER_BOUNDARY
} TheronV1NativeGameRasterResult;

/* Authenticate the regional game code, including its raster branch. */
bool theron_v1_native_game_raster_source(const uint8_t *,size_t,const char *,
    TheronV1NativeGameRasterSource *);
/* Begin after the live IRQ1 game-status branch at $42CA JP/$42CD US.
 * The caller owns IRQ entry and the preceding PHA/PHY/PHX. The host,
 * clock, mapped code and stack remain exclusively borrowed until boundary. */
bool theron_v1_native_game_raster_begin(TheronV1NativeGameRaster *,
    const TheronV1NativeGameRasterSource *,TheronV1SceneColdHost *,
    TheronV1HostAudioClockBridge *,TheronV1CpuClockSpeed);
/* Execute through the actual JMP $4346/$4349 or BSR $4359/$435C.
 * BOUNDARY leaves the destination and live stack for the next owner.
 * On FRAME call host_audio_clock_next_frame before retrying. */
TheronV1NativeGameRasterResult theron_v1_native_game_raster_step(
    TheronV1NativeGameRaster *,uint64_t budget);
#endif
