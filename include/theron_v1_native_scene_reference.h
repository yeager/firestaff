#ifndef THERON_V1_NATIVE_SCENE_REFERENCE_H
#define THERON_V1_NATIVE_SCENE_REFERENCE_H
#include "theron_v1_scene_cold_host.h"
typedef struct {
    uint8_t entry[7],body[47],square[114],bounds[16];
    uint16_t entry_pc,square_pc,bounds_pc,trampoline_pc,mapper_pc,lookup_pc,other_trampoline_pc;
    uint32_t tag;
} TheronV1NativeSceneReferenceSource;
bool theron_v1_native_scene_reference_read(const uint8_t *,size_t,const char *,
    TheronV1NativeSceneReferenceSource *);
typedef enum {
    THERON_NATIVE_REFERENCE_INVALID=-1, THERON_NATIVE_REFERENCE_STEP,
    THERON_NATIVE_REFERENCE_TRAMPOLINE, THERON_NATIVE_REFERENCE_OTHER_TRAMPOLINE,
    THERON_NATIVE_REFERENCE_LOOKUP,
    THERON_NATIVE_REFERENCE_MAPPER,
    THERON_NATIVE_REFERENCE_RETURN
} TheronV1NativeSceneReferenceResult;
/* Execute $5034/$5039 and its square bounds. TRAMPOLINE has pushed the
 * $453A/$4540 frame; execute the tile-helper trampoline until square+4,
 * then resume here. LOOKUP has pushed the $50C7/$50CC frame. MAPPER has pushed the $44E7/$44ED frame. RETURN
 * consumed the original reference caller frame. OTHER_TRAMPOLINE leaves
 * the distinct $450F/$4515 call pending.
 * Caller owns clock and IRQ arbitration. */
TheronV1NativeSceneReferenceResult theron_v1_native_scene_reference_step(
    const TheronV1NativeSceneReferenceSource *,TheronV1SceneColdMappedBus *,
    TheronV1ColdCpu *,unsigned *);
#endif
