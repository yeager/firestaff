#ifndef THERON_V1_NATIVE_GAME_DISPLAY_CALL_H
#define THERON_V1_NATIVE_GAME_DISPLAY_CALL_H
#include "theron_v1_native_game_map.h"
typedef struct {
    TheronV1NativeGameMapSource map;
    bool ready,jp;
} TheronV1NativeGameDisplaySource;
typedef struct {
    TheronV1SceneColdHost *host;
    TheronV1HostAudioClockBridge *audio;
    TheronV1NativeGameDisplaySource source;
    TheronV1NativeGameMap map;
    TheronV1CpuClockSpeed speed;
    uint64_t remaining_master;
    unsigned phase;
    bool active,faulted;
} TheronV1NativeGameDisplayCall;
typedef enum { THERON_GAME_DISPLAY_ERROR=-1, THERON_GAME_DISPLAY_STEP,
    THERON_GAME_DISPLAY_FRAME, THERON_GAME_DISPLAY_BOUNDARY } TheronV1NativeGameDisplayResult;
/* Authenticate the regional caller and its MPR helper. */
bool theron_v1_native_game_display_source(const uint8_t *,size_t,const char *,
    TheronV1NativeGameDisplaySource *);
/* Begin after the palette RTS at $42E9 JP/$42EC US. */
bool theron_v1_native_game_display_begin(TheronV1NativeGameDisplayCall *,
    const TheronV1NativeGameDisplaySource *,TheronV1SceneColdHost *,
    TheronV1HostAudioClockBridge *,TheronV1CpuClockSpeed);
/* BOUNDARY leaves the live JSR frame at $D6ED. The caller owns the
 * source-projected service and its return. A frame requires next_frame. */
TheronV1NativeGameDisplayResult theron_v1_native_game_display_step(
    TheronV1NativeGameDisplayCall *,uint64_t budget);
#endif
