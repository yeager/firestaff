#ifndef THERON_V1_NATIVE_SCENE_ROW_RESUME_H
#define THERON_V1_NATIVE_SCENE_ROW_RESUME_H
#include "theron_v1_scene_cold_host.h"
typedef struct { uint8_t code[25]; uint32_t tag; } TheronV1NativeSceneRowResumeSource;
bool theron_v1_native_scene_row_resume_read(const uint8_t *,size_t,const char *,
    TheronV1NativeSceneRowResumeSource *);
typedef enum {
    THERON_NATIVE_ROW_RESUME_INVALID=-1,
    THERON_NATIVE_ROW_RESUME_STEP,
    THERON_NATIVE_ROW_RESUME_SKIP,
    THERON_NATIVE_ROW_RESUME_ROW,
    THERON_NATIVE_ROW_RESUME_RETURN
} TheronV1NativeRowResumeResult;
/* Execute $C52E..$C546. SKIP hands $C597 to the bitmap setup owner,
 * which returns to $C540. ROW hands $C518 to that owner. RETURN has
 * performed the live RTS. Caller owns clocks and IRQ arbitration. */
TheronV1NativeRowResumeResult theron_v1_native_scene_row_resume_step(
    const TheronV1NativeSceneRowResumeSource *,TheronV1SceneColdMappedBus *,
    TheronV1ColdCpu *,unsigned *cycles);
#endif
