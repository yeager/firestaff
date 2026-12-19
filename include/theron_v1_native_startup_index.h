#ifndef THERON_V1_NATIVE_STARTUP_INDEX_H
#define THERON_V1_NATIVE_STARTUP_INDEX_H
#include "theron_v1_scene_cold_host.h"

/* Execute one instruction of the bank-$68 $5B8D/$5B8F index helper
 * under its startup caller. RTS consumes the actual JSR frame. */
bool theron_v1_native_startup_index_step(TheronV1SceneColdMappedBus *,
    TheronV1ColdCpu *,unsigned *cycles,bool jp);
/* $CB8A/$CB9D occupancy wrapper. The caller owns the nested index
 * instructions at $5B8D/$5B8F and resumes this wrapper after their RTS. */
bool theron_v1_native_startup_reference_occupancy_step(TheronV1SceneColdMappedBus *,
    TheronV1ColdCpu *,unsigned *cycles,bool jp);
#endif
