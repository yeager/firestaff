#ifndef THERON_V1_NATIVE_SCENE_TILE_ADDRESS_H
#define THERON_V1_NATIVE_SCENE_TILE_ADDRESS_H
#include "theron_v1_scene_cold_host.h"
typedef struct { uint8_t code[0x5b],map3[10],map5[10]; uint16_t map3_pc,map5_pc;
    uint32_t tag; } TheronV1NativeSceneTileAddressSource;
bool theron_v1_native_scene_tile_address_read(const uint8_t *,size_t,const char *,
    TheronV1NativeSceneTileAddressSource *);
typedef enum {
    THERON_NATIVE_TILE_ADDRESS_INVALID=-1,
    THERON_NATIVE_TILE_ADDRESS_STEP,
    THERON_NATIVE_TILE_ADDRESS_TRANSFER
} TheronV1NativeTileAddressResult;
/* Execute $C6B2..$C70C, restoring the live stream, clearing rows and
 * programming VDC address registers. TRANSFER stops before $C70D.
 * ST0/1/2 require write_other on physical VDC ports and MPR0=$FF for
 * ordinary port writes. The caller owns clock and IRQ arbitration. */
TheronV1NativeTileAddressResult theron_v1_native_scene_tile_address_step(
    const TheronV1NativeSceneTileAddressSource *,TheronV1SceneColdMappedBus *,
    TheronV1ColdCpu *,unsigned *cycles);
#endif
