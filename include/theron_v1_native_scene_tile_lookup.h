#ifndef THERON_V1_NATIVE_SCENE_TILE_LOOKUP_H
#define THERON_V1_NATIVE_SCENE_TILE_LOOKUP_H
#include "theron_v1_scene_cold_host.h"

typedef struct {
    uint8_t lookup[42],normalize[11],mapper[10];
    uint16_t lookup_pc,normalize_pc,mapper_pc;
    uint32_t tag;
} TheronV1NativeSceneTileLookupSource;
bool theron_v1_native_scene_tile_lookup_read(const uint8_t *,size_t,const char *,
    TheronV1NativeSceneTileLookupSource *);
typedef enum {
    THERON_NATIVE_TILE_LOOKUP_INVALID=-1,
    THERON_NATIVE_TILE_LOOKUP_STEP,
    THERON_NATIVE_TILE_LOOKUP_RETURN
} TheronV1NativeSceneTileLookupResult;
/* Execute $50C7/$50CC including bank mapping and address normalization.
 * RETURN has consumed the BSR frame and leaves the tile-gate continuation
 * pending. Clock advancement and IRQ sampling remain caller-owned. */
TheronV1NativeSceneTileLookupResult theron_v1_native_scene_tile_lookup_step(
    const TheronV1NativeSceneTileLookupSource *,TheronV1SceneColdMappedBus *,
    TheronV1ColdCpu *,unsigned *cycles);
#endif
