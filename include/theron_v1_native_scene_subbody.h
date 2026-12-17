#ifndef THERON_V1_NATIVE_SCENE_SUBBODY_H
#define THERON_V1_NATIVE_SCENE_SUBBODY_H
#include "theron_v1_native_scene_subentry.h"
typedef struct {
    uint8_t code[17], early_rts;
    uint16_t wrapper_pc;
    uint32_t tag;
} TheronV1NativeSceneSubbodySource;
bool theron_v1_native_scene_subbody_read(const uint8_t *,size_t,const char *,
    TheronV1NativeSceneSubbodySource *);
typedef enum {
    THERON_NATIVE_SUBBODY_INVALID=-1,
    THERON_NATIVE_SUBBODY_STEP,
    THERON_NATIVE_SUBBODY_RETURN
} TheronV1NativeSceneSubbodyResult;
/* Execute the $A01B service, including its shared $A052 RTS. The real
 * return address must be the JSR in the regional self-modifying wrapper.
 * Caller owns clock advancement and IRQ sampling. */
TheronV1NativeSceneSubbodyResult theron_v1_native_scene_subbody_step(
    const TheronV1NativeSceneSubbodySource *,TheronV1SceneColdMappedBus *,
    TheronV1ColdCpu *,unsigned *);
#endif
