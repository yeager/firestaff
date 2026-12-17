#ifndef THERON_V1_NATIVE_GAME_SPRITE_H
#define THERON_V1_NATIVE_GAME_SPRITE_H
#include "theron_v1_native_game_raster.h"
typedef struct { uint32_t checksum; bool ready,jp; } TheronV1NativeGameSpriteSource;
typedef struct {
    TheronV1SceneColdHost *host;
    TheronV1HostAudioClockBridge *audio;
    TheronV1CpuClockSpeed speed;
    uint64_t remaining_master;
    unsigned depth;
    bool active,returned,faulted;
} TheronV1NativeGameSprite;
typedef enum { THERON_GAME_SPRITE_ERROR=-1, THERON_GAME_SPRITE_STEP,
    THERON_GAME_SPRITE_FRAME, THERON_GAME_SPRITE_RETURN } TheronV1NativeGameSpriteResult;
/* Authenticate the regional game bank $6D sprite service, including its
 * entry, setup and per-sprite loop. */
bool theron_v1_native_game_sprite_source(const uint8_t *,size_t,const char *,
    TheronV1NativeGameSpriteSource *);
/* Begin with the live $D6ED JSR frame and bank $6D mapped into MPR6.
 * The caller lends exclusive CPU, bus and clock ownership. Binary mode only. */
bool theron_v1_native_game_sprite_begin(TheronV1NativeGameSprite *,
    const TheronV1NativeGameSpriteSource *,TheronV1SceneColdHost *,
    TheronV1HostAudioClockBridge *,TheronV1CpuClockSpeed);
/* RETURN follows the source RTS and clock drain. On FRAME acknowledge the
 * next frame before retrying. */
TheronV1NativeGameSpriteResult theron_v1_native_game_sprite_step(
    TheronV1NativeGameSprite *,uint64_t budget);
#endif
