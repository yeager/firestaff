#ifndef THERON_V1_NATIVE_SCENE_A000_H
#define THERON_V1_NATIVE_SCENE_A000_H
#include "theron_v1_scene_cold_host.h"

typedef struct {
    uint8_t entry[0x1b], inline_helper[0x22];
    uint16_t helper_pc, camera_pc;
    uint32_t tag;
} TheronV1NativeSceneA000Source;
bool theron_v1_native_scene_a000_read(const uint8_t *,size_t,const char *,
    TheronV1NativeSceneA000Source *);
typedef enum {
    THERON_NATIVE_SCENE_A000_INVALID=-1,
    THERON_NATIVE_SCENE_A000_STEP,
    THERON_NATIVE_SCENE_A000_CALL,
    THERON_NATIVE_SCENE_A000_TILE_CALL
} TheronV1NativeSceneA000Result;
/* Execute one live instruction from $A000 through its JSR to the camera
 * routine. The caller owns clock advancement and IRQ sampling. The camera
 * call is left unexecuted with its source return frame pushed. */
TheronV1NativeSceneA000Result theron_v1_native_scene_a000_step(
    const TheronV1NativeSceneA000Source *,TheronV1SceneColdMappedBus *,
    TheronV1ColdCpu *,unsigned *cycles);
#endif
