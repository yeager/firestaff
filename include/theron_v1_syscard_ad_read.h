#ifndef THERON_V1_SYSCARD_AD_READ_H
#define THERON_V1_SYSCARD_AD_READ_H
#include "theron_v1_scene_cold_host.h"

typedef enum {
    THERON_AD_READ_INVALID=-1,
    THERON_AD_READ_STEP,
    THERON_AD_READ_RETURN
} TheronV1AdReadResult;
/* Source-derived $E036, VDC destination mode ($20FF=$FF), called from
 * $3861. The caller clocks each instruction and owns IRQ arbitration.
 * Other destination modes and other caller layouts remain unsupported. */
TheronV1AdReadResult theron_v1_syscard_ad_read_step(
    TheronV1SceneColdMappedBus *, TheronV1ColdCpu *, unsigned *cycles);
#endif
