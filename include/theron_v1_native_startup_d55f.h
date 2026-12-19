#ifndef THERON_V1_NATIVE_STARTUP_D55F_H
#define THERON_V1_NATIVE_STARTUP_D55F_H
#include "theron_v1_scene_cold_host.h"

typedef enum {
    THERON_D55F_INVALID=-1,
    THERON_D55F_STEP,
    THERON_D55F_CALL,
    THERON_D55F_RETURN
} TheronV1StartupD55fResult;

/* One instruction of the bank-$6C second startup callee. CALL leaves the
 * real JSR frame on the stack and the destination unexecuted. The caller must
 * clock the instruction, execute the corresponding child, and resume at its
 * real return PC. The first call uses a one-byte selector, returning to
 * $D563 with $4577/$457D still on the stack. RETURN consumes that reverse
 * trampoline word and reaches $4578/$457E with the far frame intact.
 * The caller owns clock and interrupt arbitration between instructions. */
bool theron_v1_startup_d55f_outer(TheronV1SceneColdMappedBus *,bool jp);

TheronV1StartupD55fResult theron_v1_startup_d55f_step(
    TheronV1SceneColdMappedBus *,TheronV1ColdCpu *,unsigned *cycles,bool jp);
#endif
