#ifndef THERON_V1_NATIVE_SCENE_FAR_CALL_H
#define THERON_V1_NATIVE_SCENE_FAR_CALL_H
#include "theron_v1_scene_cold_host.h"

typedef struct {
    uint8_t caller[7], startup_caller[7], dispatch[33], enter[34], clear[15], resume[22];
    uint8_t following[21], following_count;
    uint16_t enter_pc, clear_pc, resume_pc;
    uint32_t tag;
} TheronV1NativeSceneFarCallSource;

bool theron_v1_native_scene_far_call_read(const uint8_t *,size_t,const char *,
    TheronV1NativeSceneFarCallSource *);

/* True for the first caller and its source-authenticated consecutive calls. */
bool theron_v1_native_scene_far_call_is_caller(const TheronV1NativeSceneFarCallSource *,uint16_t);

typedef enum {
    THERON_NATIVE_FAR_INVALID=-1,
    THERON_NATIVE_FAR_STEP,
    THERON_NATIVE_FAR_DESCRIPTOR,
    THERON_NATIVE_FAR_DRAW,
    THERON_NATIVE_FAR_RETURN
} TheronV1NativeSceneFarCallResult;
/* Start at $A1D1 or an authenticated consecutive caller. DESCRIPTOR and DRAW have pushed real JSR frames
 * and leave the target unexecuted. Resume at the actual RTS destination
 * with the live CPU, memory and MPRs. RETURN has jumped to the caller
 * using the live $272B inline extent and restored the prior $01/$02.
 * The caller owns clock advancement, IRQ sampling and the callee bodies. */
TheronV1NativeSceneFarCallResult theron_v1_native_scene_far_call_step(
    const TheronV1NativeSceneFarCallSource *,TheronV1SceneColdMappedBus *,
    TheronV1ColdCpu *,unsigned *cycles);
#endif
