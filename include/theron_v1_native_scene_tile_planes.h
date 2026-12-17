#ifndef THERON_V1_NATIVE_SCENE_TILE_PLANES_H
#define THERON_V1_NATIVE_SCENE_TILE_PLANES_H
#include "theron_v1_scene_cold_host.h"
typedef struct { uint8_t planes[0x65],helper[0x31],map3[10],map5[10];
    uint16_t map3_pc,map5_pc; uint32_t tag; } TheronV1NativeSceneTilePlanesSource;
bool theron_v1_native_scene_tile_planes_read(const uint8_t *,size_t,const char *,
    TheronV1NativeSceneTilePlanesSource *);
typedef enum {
    THERON_NATIVE_TILE_PLANES_INVALID=-1,
    THERON_NATIVE_TILE_PLANES_STEP,
    THERON_NATIVE_TILE_PLANES_READY
} TheronV1NativeTilePlanesResult;
/* Execute $C64D..$C6B1, including source $C5E1 and mapper calls and live
 * TII operand patches. READY leaves $C6B2 unexecuted. Caller owns clocks
 * (a TII costs 65 CPU cycles) and interrupt arbitration. */
TheronV1NativeTilePlanesResult theron_v1_native_scene_tile_planes_step(
    const TheronV1NativeSceneTilePlanesSource *,TheronV1SceneColdMappedBus *,
    TheronV1ColdCpu *,unsigned *cycles);
#endif
