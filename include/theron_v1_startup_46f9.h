#ifndef THERON_V1_STARTUP_46F9_H
#define THERON_V1_STARTUP_46F9_H
#include "theron_v1_scene_cold_host.h"
/* One source-qualified instruction of the bank-$6B $46F9/$46FF
 * startup scan. Includes $46D4/$46DA and $44E7/$44ED. At RTS the
 * caller resumes at $CC9E/$CCAC. IRQ arbitration belongs to the caller. */
bool theron_v1_startup_46f9_step(TheronV1SceneColdMappedBus *,
    TheronV1ColdCpu *,unsigned *cycles,bool jp);
#endif
