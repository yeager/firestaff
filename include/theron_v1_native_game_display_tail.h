#ifndef THERON_V1_NATIVE_GAME_DISPLAY_TAIL_H
#define THERON_V1_NATIVE_GAME_DISPLAY_TAIL_H
#include "theron_v1_native_game_raster.h"
typedef struct { uint32_t checksum; bool ready,jp; } TheronV1NativeGameDisplayTailSource;
typedef struct {
    TheronV1SceneColdHost *host;
    TheronV1HostAudioClockBridge *audio;
    TheronV1CpuClockSpeed speed;
    uint64_t remaining_master;
    bool jp,active,faulted;
} TheronV1NativeGameDisplayTail;
typedef enum { THERON_GAME_DISPLAY_TAIL_ERROR=-1, THERON_GAME_DISPLAY_TAIL_STEP,
    THERON_GAME_DISPLAY_TAIL_FRAME, THERON_GAME_DISPLAY_TAIL_BOUNDARY } TheronV1NativeGameDisplayTailResult;
bool theron_v1_native_game_display_tail_source(const uint8_t *,size_t,const char *,
    TheronV1NativeGameDisplayTailSource *);
/* Begin after the $D6ED RTS, at the live $05 display gate. Binary mode
 * only. Execute the VDC work through ST0 #$02 and stop before the pad JSR. */
bool theron_v1_native_game_display_tail_begin(TheronV1NativeGameDisplayTail *,
    const TheronV1NativeGameDisplayTailSource *,TheronV1SceneColdHost *,
    TheronV1HostAudioClockBridge *,TheronV1CpuClockSpeed);
/* FRAME requires next_frame. BOUNDARY leaves $4346 JP/$4349 US. */
TheronV1NativeGameDisplayTailResult theron_v1_native_game_display_tail_step(
    TheronV1NativeGameDisplayTail *,uint64_t budget);
#endif
