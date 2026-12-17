#ifndef THERON_V1_SYSCARD_CDDA_FADE_H
#define THERON_V1_SYSCARD_CDDA_FADE_H
#include "theron_v1_scene_cold_host.h"

/* Execute System Card 3 CD_FADE ($E02D/$F379) one instruction at a time.
 * The caller owns clocking, interrupt arbitration and the live I/O bus.
 * Entry requires a real JSR $E02D frame and the matching live caller bytes.
 * RETURN has executed RTS. No firmware image is needed at runtime. */
typedef enum {
    THERON_CDDA_FADE_INVALID=-1,
    THERON_CDDA_FADE_STEP,
    THERON_CDDA_FADE_RETURN
} TheronV1CddaFadeResult;
TheronV1CddaFadeResult theron_v1_syscard_cdda_fade_step(
    TheronV1SceneColdMappedBus *,TheronV1ColdCpu *,unsigned *cycles);
#endif
