#ifndef THERON_V1_STARTUP_SLOT_H
#define THERON_V1_STARTUP_SLOT_H
#include "theron_v1_scene_cold_host.h"

/* The third startup far call selects bank $6B:$CC77/$CC85. */
bool theron_v1_startup_loaded_slot_frame(TheronV1SceneColdMappedBus *,bool jp,bool alternate);
bool theron_v1_startup_loaded_slot_tdd_code(TheronV1SceneColdMappedBus *,
    const TheronV1ColdCpu *,uint16_t *dst,unsigned *len);
bool theron_v1_startup_slot_frame(TheronV1SceneColdMappedBus *,bool jp);
/* Execute the inline helper and the source prefix through its first JSR.
 * The caller clocks instructions and owns the JSR callee and reverse copy. */
bool theron_v1_startup_slot_step(TheronV1SceneColdMappedBus *,
    TheronV1ColdCpu *,unsigned *cycles,bool jp);
#endif
