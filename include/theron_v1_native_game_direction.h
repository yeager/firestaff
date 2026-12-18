#ifndef THERON_V1_NATIVE_GAME_DIRECTION_H
#define THERON_V1_NATIVE_GAME_DIRECTION_H
#include "theron_v1_cold_stage2_timed.h"

/* A bounded live owner for the authenticated direction routine. The caller
 * retains ownership after the original RTS returns. */
typedef struct { bool ready,jp; } TheronV1NativeGameDirectionSource;
typedef struct {
    TheronV1SceneColdHost *host;
    TheronV1HostAudioClockBridge *audio;
    TheronV1CpuClockSpeed speed;
    uint64_t remaining_master;
    uint8_t mpr0,mpr1,mpr2,mpr6,entry_sp;
    bool jp,active,boundary,faulted;
} TheronV1NativeGameDirection;
typedef enum { THERON_GAME_DIRECTION_ERROR=-1, THERON_GAME_DIRECTION_STEP,
    THERON_GAME_DIRECTION_FRAME, THERON_GAME_DIRECTION_RETURN
} TheronV1NativeGameDirectionResult;
bool theron_v1_native_game_direction_source(const uint8_t *,size_t,const char *,
    TheronV1NativeGameDirectionSource *);
bool theron_v1_native_game_direction_begin(TheronV1NativeGameDirection *,
    const TheronV1NativeGameDirectionSource *,TheronV1SceneColdHost *,
    TheronV1HostAudioClockBridge *,TheronV1CpuClockSpeed);
TheronV1NativeGameDirectionResult theron_v1_native_game_direction_step(
    TheronV1NativeGameDirection *,uint64_t budget);
#endif
