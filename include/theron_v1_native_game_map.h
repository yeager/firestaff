#ifndef THERON_V1_NATIVE_GAME_MAP_H
#define THERON_V1_NATIVE_GAME_MAP_H
#include "theron_v1_native_game_raster.h"
typedef struct { bool ready,jp; } TheronV1NativeGameMapSource;
typedef struct {
    TheronV1SceneColdHost *host;
    TheronV1HostAudioClockBridge *audio;
    TheronV1CpuClockSpeed speed;
    uint64_t remaining_master;
    bool jp,active,returned,faulted;
} TheronV1NativeGameMap;
typedef enum { THERON_GAME_MAP_ERROR=-1, THERON_GAME_MAP_STEP,
    THERON_GAME_MAP_FRAME, THERON_GAME_MAP_RETURN } TheronV1NativeGameMapResult;
/* Authenticate the regional $4505/$450B MPR helper. */
bool theron_v1_native_game_map_source(const uint8_t *,size_t,const char *,
    TheronV1NativeGameMapSource *);
/* Begin after a live JSR to the helper. Decimal and transfer modes are
 * unsupported. The caller retains exclusive CPU, bus and clock ownership. */
bool theron_v1_native_game_map_begin(TheronV1NativeGameMap *,
    const TheronV1NativeGameMapSource *,TheronV1SceneColdHost *,
    TheronV1HostAudioClockBridge *,TheronV1CpuClockSpeed);
TheronV1NativeGameMapResult theron_v1_native_game_map_step(
    TheronV1NativeGameMap *,uint64_t budget);
#endif
