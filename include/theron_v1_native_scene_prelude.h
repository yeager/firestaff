#ifndef THERON_V1_NATIVE_SCENE_PRELUDE_H
#define THERON_V1_NATIVE_SCENE_PRELUDE_H
#include "theron_v1_scene_cold_host.h"

/* Authenticated game instructions for the bounded $A097 prelude and
 * its $44FB MPR5 helper. No firmware is involved. */
typedef struct {
    uint8_t prelude[0x32], mapper[10], tail[0xf6];
    uint16_t mapper_pc;
    uint32_t tag;
} TheronV1NativeScenePreludeSource;
bool theron_v1_native_scene_prelude_read(const uint8_t *,size_t,const char *,
    TheronV1NativeScenePreludeSource *);
/* One live instruction, including the TAI and JSR/RTS stack effects.
 * The caller owns clock advancement and IRQ sampling at each boundary.
 * $A000 is left unexecuted after its JSR frame is pushed. */
typedef enum {
    THERON_NATIVE_SCENE_PRELUDE_INVALID=-1,
    THERON_NATIVE_SCENE_PRELUDE_STEP,
    THERON_NATIVE_SCENE_PRELUDE_CALL,
    THERON_NATIVE_SCENE_PRELUDE_BOUNDARY
} TheronV1NativeScenePreludeResult;
TheronV1NativeScenePreludeResult theron_v1_native_scene_prelude_step(
    const TheronV1NativeScenePreludeSource *,TheronV1SceneColdMappedBus *,
    TheronV1ColdCpu *,unsigned *cycles);
/* Continue after the first $A000 returns to $A0CB. Each CALL has
 * pushed the real JSR frame and leaves the two inline bytes for $A000.
 * BOUNDARY leaves the $A1BE mapper JSR unexecuted. */
TheronV1NativeScenePreludeResult theron_v1_native_scene_prelude_tail_step(
    const TheronV1NativeScenePreludeSource *,TheronV1SceneColdMappedBus *,
    TheronV1ColdCpu *,unsigned *cycles);
#endif
