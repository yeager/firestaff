#ifndef THERON_V1_STARTUP_CDE0_H
#define THERON_V1_STARTUP_CDE0_H
#include "theron_v1_scene_cold_host.h"

/* Bank $6B's $CDE0/$CDEE startup child. Execute one source-qualified
 * instruction, including the small $5BA3/$5BA5 child. The caller clocks
 * each instruction and owns IRQ arbitration. The $4526/$452C wait and
 * the $5D50/$5D52 call are handed to their respective owners. */
bool theron_v1_startup_cde0_step(TheronV1SceneColdMappedBus *,
    TheronV1ColdCpu *,unsigned *cycles,bool jp);
/* The $4526/$4529/$452C wait called by $CDE0/$CDEE. Each step is
 * clocked by the caller, including repeated reads and IRQ arbitration. */
bool theron_v1_startup_cde0_wait_step(TheronV1SceneColdMappedBus *,
    TheronV1ColdCpu *,unsigned *cycles,bool jp);
 /* Validate the $CDEE/$CDFC caller's live $5D50/$5D52 far frame. */
bool theron_v1_startup_cde0_next_frame(TheronV1SceneColdMappedBus *,
    const TheronV1ColdCpu *,bool jp);
 /* Instructions following the $AF02 or $6DE0/$6DEE far return.
 * Stops before the next far call ($CC18/$CC2B) or its common continuation. */
bool theron_v1_startup_cde0_caller_step(TheronV1SceneColdMappedBus *,
    TheronV1ColdCpu *,unsigned *cycles,bool jp);
/* Foreground $50AF/$50B4 direction-table coordinate offset. */
bool theron_v1_startup_cde0_neighbor_step(TheronV1SceneColdMappedBus *,
    TheronV1ColdCpu *,unsigned *cycles,bool jp);
/* $CC32/$CC45 after the reference returns. Includes the $510C/$5111
 * type call and stops at the next facing call or a taken branch. */
bool theron_v1_startup_reference_tail_step(TheronV1SceneColdMappedBus *,
    TheronV1ColdCpu *,unsigned *cycles,bool jp);
/* $CC95/$CCA8 calls the pointer helper before looping back to the
 * reference selector. Pointer instructions are owned by the tile helper. */
bool theron_v1_startup_reference_pointer_step(TheronV1SceneColdMappedBus *,
    TheronV1ColdCpu *,unsigned *cycles,bool jp);
/* Resume the $CD3F/$CD52 inline gateway through its first branch.
 * Stops at $C000 or $CD8C/$CD9F. */
bool theron_v1_startup_reference_exit_step(TheronV1SceneColdMappedBus *,
    TheronV1ColdCpu *,unsigned *cycles,bool jp);
/* Reference project call, its bank mapper, and post-project dispatch. */
bool theron_v1_startup_reference_project_frame(TheronV1SceneColdMappedBus *,
    const TheronV1ColdCpu *,bool jp);
bool theron_v1_startup_reference_project_step(TheronV1SceneColdMappedBus *,
    TheronV1ColdCpu *,unsigned *cycles,bool jp);
#endif
