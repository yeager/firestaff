#ifndef THERON_V1_SYSCARD_CD_EXEC_H
#define THERON_V1_SYSCARD_CD_EXEC_H
#include "theron_v1_scene_cold_host.h"

typedef enum {
    THERON_CD_EXEC_INVALID=-1,
    THERON_CD_EXEC_STEP,
    THERON_CD_EXEC_READ,
    THERON_CD_EXEC_ERROR,
    THERON_CD_EXEC_JUMP
} TheronV1CdExecResult;

/* System Card 3's cold $E00F path for the observed stage-two call only.
 * READ leaves $EC05 unexecuted with the BSR frame on the live stack.
 * The caller owns CD_READ and must apply its actual RTS to $EBF8 before
 * resuming. ERROR leaves $E0F3 unexecuted; JUMP leaves the loaded $4000
 * entry unexecuted after the source's stack reset. No BIOS is required. */
TheronV1CdExecResult theron_v1_syscard_cd_exec_step(
    TheronV1SceneColdMappedBus *bus,TheronV1ColdCpu *cpu,unsigned *cycles);
#endif
