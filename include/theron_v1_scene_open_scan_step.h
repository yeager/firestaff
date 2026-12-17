#ifndef THERON_V1_SCENE_OPEN_SCAN_STEP_H
#define THERON_V1_SCENE_OPEN_SCAN_STEP_H
#include "theron_v1_scene_open_scan.h"

typedef struct { bool jp; uint32_t tag; } TheronV1SceneOpenScanStepSource;
typedef struct {
    uint16_t next_pc; /* $5764 / US $5766 */
    uint8_t a,x,y;
} TheronV1SceneOpenScanStep;

/* Authenticate the regional $5803 and $5B0D instructions. */
bool theron_v1_scene_open_scan_step_read(const uint8_t *,size_t,const char *,
    TheronV1SceneOpenScanStepSource *);

/* Execute $5803..$5814 and $5B0D for a pending open-scan call.
 * call.x is the live X at $5803. The caller owns MPR3 and must provide
 * the live bus for the $6935/$6909 indexed table read. This writes
 * $14/$15/$43/$C4, then yields the $5764 tail-call registers. The caller
 * executes $5764 and resumes open_scan with its actual returned A and
 * updated live state. CPU stack, flags, mapping and timing stay external.
 * Failure leaves RAM and result unchanged. */
bool theron_v1_scene_open_scan_step(const TheronV1SceneOpenScanStepSource *,
    const TheronV1SceneOpenScanCall *,uint8_t *ram,size_t,
    const TheronV1BitmapBlockBus *,bool decimal,TheronV1SceneOpenScanStep *);
#endif
