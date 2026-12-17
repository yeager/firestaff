#ifndef THERON_V1_NATIVE_LOADED_VIDEO_INIT_H
#define THERON_V1_NATIVE_LOADED_VIDEO_INIT_H
#include "theron_v1_native_loaded_entry.h"
/* System Card bank $82 loaded video initialization at $8066.
 * Each step executes one source-checked instruction. RTS returns to $805E. */
TheronV1LoadedEntryResult theron_v1_native_loaded_video_init_step(
    TheronV1SceneColdMappedBus *,TheronV1ColdCpu *,unsigned *cycles);
#endif
