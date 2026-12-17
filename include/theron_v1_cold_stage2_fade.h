#ifndef THERON_V1_COLD_STAGE2_FADE_H
#define THERON_V1_COLD_STAGE2_FADE_H
#include "theron_v1_scene_cold_host.h"

typedef enum {
    THERON_STAGE2_FADE_INVALID=-1,
    THERON_STAGE2_FADE_STEP,
    THERON_STAGE2_FADE_BOUNDARY
} TheronStage2FadeResult;

/* Bounded $4011 caller and System Card 3 CD_FADE projection.
 * The virtual BIOS PCs are valid only within this source continuation.
 * The caller owns hardware timing, IRQ arbitration and the live I/O bus.
 * $4018 is the unexecuted JSR $E0D8 boundary. No ROM is mapped. */
TheronStage2FadeResult theron_v1_cold_stage2_fade_step(
    TheronV1SceneColdMappedBus *bus,TheronV1ColdCpu *cpu,unsigned *cycles);
#endif
