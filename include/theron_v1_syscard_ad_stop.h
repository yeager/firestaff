#ifndef THERON_V1_SYSCARD_AD_STOP_H
#define THERON_V1_SYSCARD_AD_STOP_H
#include "theron_v1_scene_cold_host.h"

/* System Card 3 AD_STOP ($E042/$F6C1), one instruction at a time.
 * The caller owns clocking, IRQ arbitration and live hardware I/O.
 * RETURN has executed RTS. The real caller's JSR frame must remain intact. */
typedef enum {
    THERON_AD_STOP_INVALID=-1,
    THERON_AD_STOP_STEP,
    THERON_AD_STOP_RETURN
} TheronV1AdStopResult;
TheronV1AdStopResult theron_v1_syscard_ad_stop_step(
    TheronV1SceneColdMappedBus *,TheronV1ColdCpu *,unsigned *cycles);
#endif
