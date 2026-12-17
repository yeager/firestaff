#ifndef THERON_V1_NATIVE_SCENE_BITMAP_SETUP_H
#define THERON_V1_NATIVE_SCENE_BITMAP_SETUP_H
#include "theron_v1_scene_cold_host.h"
typedef struct { uint8_t setup[106],skip[94],entry[13]; uint32_t tag; }
    TheronV1NativeSceneBitmapSetupSource;
bool theron_v1_native_scene_bitmap_setup_read(const uint8_t *,size_t,const char *,
    TheronV1NativeSceneBitmapSetupSource *);
typedef enum {
    THERON_NATIVE_BITMAP_SETUP_INVALID=-1,
    THERON_NATIVE_BITMAP_SETUP_STEP,
    THERON_NATIVE_BITMAP_SETUP_TILE
} TheronV1NativeBitmapSetupResult;
/* Execute $C515 through $C521, including $C4AB and the record skip.
 * TILE stops before the $C522 JSR $C618. The live $C4AB patch writes must
 * be possible. Caller owns clocks, IRQs and the tile renderer. */
TheronV1NativeBitmapSetupResult theron_v1_native_scene_bitmap_setup_step(
    const TheronV1NativeSceneBitmapSetupSource *,TheronV1SceneColdMappedBus *,
    TheronV1ColdCpu *,unsigned *cycles);
#endif
