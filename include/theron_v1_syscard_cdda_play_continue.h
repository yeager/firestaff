#ifndef THERON_V1_SYSCARD_CDDA_PLAY_CONTINUE_H
#define THERON_V1_SYSCARD_CDDA_PLAY_CONTINUE_H
#include "theron_v1_scene_cold_host.h"
typedef struct { unsigned phase; } TheronV1CddaPlayContinuation;
typedef enum {
    THERON_CDDA_CONTINUE_INVALID=-1,
    THERON_CDDA_CONTINUE_STEP,
    THERON_CDDA_CONTINUE_DONE,
    THERON_CDDA_CONTINUE_BOUNDARY
} TheronV1CddaPlayContinueResult;
/* Start at $EE43 after the first command. DONE stops at $EEC1 after
 * the second command returns, or at the caller after the source RTS.
 * BOUNDARY leaves unsupported recovery or alternate address modes intact. */
TheronV1CddaPlayContinueResult theron_v1_syscard_cdda_play_continue_step(
    TheronV1CddaPlayContinuation *,TheronV1SceneColdMappedBus *,TheronV1ColdCpu *,unsigned *);
#endif
