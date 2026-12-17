#ifndef THERON_V1_SYSCARD_CD_COMMAND_H
#define THERON_V1_SYSCARD_CD_COMMAND_H
#include "theron_v1_scene_cold_host.h"

typedef enum {
    THERON_CD_COMMAND_INVALID=-1,
    THERON_CD_COMMAND_STEP,
    THERON_CD_COMMAND_READY
} TheronV1CdCommandResult;

/* System Card 3 $F104..$F123 and $EC16..$EC1C/$F327..$F336.
 * Enter at $F104 after the source JSR has pushed $EC15. The live
 * outer frame must be the cold CD_READ or CD_EXEC call. Each step
 * performs one instruction. READY leaves $EC1D unexecuted.
 * Caller owns clock, IRQ arbitration, CD hardware and BIOS services. */
TheronV1CdCommandResult theron_v1_syscard_cd_command_step(
    TheronV1SceneColdMappedBus *,TheronV1ColdCpu *,unsigned *cycles);
#endif
