#ifndef THERON_V1_NATIVE_STARTUP_5D97_H
#define THERON_V1_NATIVE_STARTUP_5D97_H
#include "theron_v1_native_startup_d55f.h"

/* JSR $45DD/$45E3, its two-byte inline target, then RTS to $D56A.
 * CALL leaves the trampoline unexecuted with its real JSR frame.
 * The trampoline must select bank $6E:$DDB3 and return to $5D9C/$5D9E.
 * RETURN has consumed the caller's $D569 frame. */
TheronV1StartupD55fResult theron_v1_startup_5d97_step(
    TheronV1SceneColdMappedBus *,TheronV1ColdCpu *,unsigned *cycles,bool jp);
#endif
