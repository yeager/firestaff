#ifndef THERON_V1_NATIVE_SCENE_A000_RETURN_H
#define THERON_V1_NATIVE_SCENE_A000_RETURN_H
#include "theron_v1_scene_cold_host.h"

typedef struct {
    uint8_t entry[11], helper[22];
    uint16_t tile_pc, helper_pc;
    uint32_t tag;
} TheronV1NativeSceneA000ReturnSource;

bool theron_v1_native_scene_a000_return_read(const uint8_t *,size_t,const char *,
    TheronV1NativeSceneA000ReturnSource *);

typedef enum {
    THERON_NATIVE_A000_RETURN_INVALID=-1,
    THERON_NATIVE_A000_RETURN_STEP,
    THERON_NATIVE_A000_RETURN_TILE,
    THERON_NATIVE_A000_RETURN_DONE
} TheronV1NativeA000ReturnResult;
/* Execute $A010 through the tile JSR, resume at $A013 after its RTS,
 * and execute the inline-return helper. DONE has already jumped to the
 * caller past its two inline argument bytes. The caller clocks each step. */
TheronV1NativeA000ReturnResult theron_v1_native_scene_a000_return_step(
    const TheronV1NativeSceneA000ReturnSource *,TheronV1SceneColdMappedBus *,
    TheronV1ColdCpu *,unsigned *cycles);
#endif
