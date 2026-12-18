#ifndef THERON_V1_SYSCARD_CDDA_PAUSE_CONTINUE_H
#define THERON_V1_SYSCARD_CDDA_PAUSE_CONTINUE_H
#include "theron_v1_scene_cold_host.h"
typedef enum {
    THERON_CDDA_PAUSE_CONTINUE_INVALID=-1,
    THERON_CDDA_PAUSE_CONTINUE_STEP,
    THERON_CDDA_PAUSE_CONTINUE_INPUT,
    THERON_CDDA_PAUSE_CONTINUE_DONE,
    THERON_CDDA_PAUSE_CONTINUE_BOUNDARY
} TheronV1CddaPauseContinueResult;
/* Resume after $E900 returns. INPUT has pushed the real $EA3B frame;
 * the caller must route the data-in service to the live CD device.
 * DONE executes the source RTS to the game. BOUNDARY leaves error
 * recovery or an unexpected data-in phase unexecuted. */
TheronV1CddaPauseContinueResult theron_v1_syscard_cdda_pause_continue_step(
    TheronV1SceneColdMappedBus *,TheronV1ColdCpu *,unsigned *);
#endif
