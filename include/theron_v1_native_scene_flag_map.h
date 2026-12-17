#ifndef THERON_V1_NATIVE_SCENE_FLAG_MAP_H
#define THERON_V1_NATIVE_SCENE_FLAG_MAP_H
#include "theron_v1_scene_cold_host.h"

typedef struct {
    uint8_t code[26];
    uint16_t pc;
    uint32_t tag;
} TheronV1NativeSceneFlagMapSource;
bool theron_v1_native_scene_flag_map_read(const uint8_t *,size_t,const char *,
    TheronV1NativeSceneFlagMapSource *);
typedef enum {
    THERON_NATIVE_FLAG_MAP_INVALID=-1,
    THERON_NATIVE_FLAG_MAP_STEP,
    THERON_NATIVE_FLAG_MAP_RETURN
} TheronV1NativeSceneFlagMapResult;
/* Execute one instruction in the $43AB/$43B5/$43BF regional helper family.
 * RETURN has consumed the live JSR frame. The caller owns clock and IRQ
 * sampling. Decimal and transfer mode are unsupported. */
TheronV1NativeSceneFlagMapResult theron_v1_native_scene_flag_map_step(
    const TheronV1NativeSceneFlagMapSource *,TheronV1SceneColdMappedBus *,
    TheronV1ColdCpu *,unsigned *cycles);
#endif
