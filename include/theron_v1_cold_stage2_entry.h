#ifndef THERON_V1_COLD_STAGE2_ENTRY_H
#define THERON_V1_COLD_STAGE2_ENTRY_H
#include "theron_v1_scene_cold_host.h"

typedef enum {
    THERON_STAGE2_ENTRY_INVALID=-1,
    THERON_STAGE2_ENTRY_STEP,
    THERON_STAGE2_ENTRY_BOUNDARY
} TheronStage2EntryResult;

/* Translate $40E3/$4143 startup argument setup and the source caller
 * continuation. The $E04E and $E054 calls are external boundaries. No save
 * service is executed. The caller owns clock, IRQs and live memory. */
TheronStage2EntryResult theron_v1_cold_stage2_entry_step(
    TheronV1SceneColdMappedBus *bus,TheronV1ColdCpu *cpu,unsigned *cycles);
/* The same mode-one geometry service from the loaded $801B caller. */
TheronStage2EntryResult theron_v1_cold_stage2_loaded_geometry_step(
    TheronV1SceneColdMappedBus *bus,TheronV1ColdCpu *cpu,unsigned *cycles);
/* Accept a real service RTS at $4166 or $4175. The caller must have executed the
 * service and applied its live bus effects. No result is synthesized. */
bool theron_v1_cold_stage2_entry_resume(TheronV1SceneColdMappedBus *bus,
    TheronV1ColdCpu *cpu,const TheronV1ColdCpu *returned);
/* Reset caller $4066 -> $E069, using the live System Card geometry. */
TheronStage2EntryResult theron_v1_cold_stage2_reset_geometry_step(
    TheronV1SceneColdMappedBus *,TheronV1ColdCpu *,unsigned *cycles);
#endif
