#ifndef THERON_V1_COLD_STAGE2_VIDEO_H
#define THERON_V1_COLD_STAGE2_VIDEO_H
#include "theron_v1_scene_cold_host.h"

typedef enum {
    THERON_STAGE2_VIDEO_INVALID=-1,
    THERON_STAGE2_VIDEO_STEP,
    THERON_STAGE2_VIDEO_BOUNDARY
} TheronStage2VideoResult;

/* Source-bounded $401B startup video initialization and System Card 3
 * version query. Stops at $40E3 after the source JSR. The caller owns
 * live VDC/VCE I/O, instruction clock and IRQ arbitration. */
TheronStage2VideoResult theron_v1_cold_stage2_video_step(
    TheronV1SceneColdMappedBus *bus,TheronV1ColdCpu *cpu,unsigned *cycles);
#endif
