#ifndef THERON_V1_NATIVE_SCENE_ROW_CALL_H
#define THERON_V1_NATIVE_SCENE_ROW_CALL_H
#include "theron_v1_scene_cold_host.h"
typedef struct { uint8_t loop[9],trampoline[77],pre[10],callback[150]; uint16_t trampoline_pc;
    uint32_t tag; } TheronV1NativeSceneRowCallSource;
bool theron_v1_native_scene_row_call_read(const uint8_t *,size_t,const char *,
    TheronV1NativeSceneRowCallSource *);
typedef enum {
    THERON_NATIVE_ROW_CALL_INVALID=-1,
    THERON_NATIVE_ROW_CALL_STEP,
    THERON_NATIVE_ROW_CALL_TILE,
    THERON_NATIVE_ROW_CALL_RETURN, THERON_NATIVE_ROW_CALL_FAR
} TheronV1NativeRowCallResult;
/* Execute $C525 and the live $45DD/$45E3 trampoline and $D657 callback.
 * TILE stops before $C522; RETURN stops at $C52E. MPR0=$FF, MPR2=$68,
 * MPR6=$69 at entry. VDC bus callbacks and writable trampoline required. */
TheronV1NativeRowCallResult theron_v1_native_scene_row_call_step(
    const TheronV1NativeSceneRowCallSource *,TheronV1SceneColdMappedBus *,
    TheronV1ColdCpu *,unsigned *cycles);
#endif
