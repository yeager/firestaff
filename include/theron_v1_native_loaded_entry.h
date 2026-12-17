#ifndef THERON_V1_NATIVE_LOADED_ENTRY_H
#define THERON_V1_NATIVE_LOADED_ENTRY_H
#include "theron_v1_scene_cold_host.h"

typedef enum {
    THERON_LOADED_ENTRY_INVALID=-1,
    THERON_LOADED_ENTRY_STEP,
    THERON_LOADED_ENTRY_CALL,
    THERON_LOADED_ENTRY_RETURN
} TheronV1LoadedEntryResult;
/* Source-checked CD_EXEC entry through the JSR $8000. CALL leaves the
 * destination unexecuted with the source return frame on the live stack.
 * The same owner executes the $804B and $823F calls and the live
 * VBlank wait, $8243 table copy and $81D4 setup. The $E006
 * CD_GET_DIR vector enters $EB8F. The loaded track-address path
 * reads the directory from the live drive, converts its MSF address,
 * restores MPR6 and returns through $81E3 to $8012. Other supported
 * continuations stop at their next source boundary.
 * The caller owns instruction timing and interrupt sampling between steps.
 * $FFF5 is the verified System Card 3 vector-bank byte for this boot ABI. */
TheronV1LoadedEntryResult theron_v1_native_loaded_entry_step(
    TheronV1SceneColdMappedBus *,TheronV1ColdCpu *,unsigned *cycles);
/* Shared bank-one MSF conversion. The cold selector owns the caller and
 * must clock each returned instruction. */
TheronV1LoadedEntryResult theron_v1_native_syscard_msf_step(
    TheronV1SceneColdMappedBus *,TheronV1ColdCpu *,unsigned *cycles);
#endif
