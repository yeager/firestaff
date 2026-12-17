#ifndef THERON_V1_NATIVE_RESET_SPLASH_TAIL_H
#define THERON_V1_NATIVE_RESET_SPLASH_TAIL_H
#include "theron_v1_scene_cold_host.h"
#include "theron_v1_vdc_device.h"

/* System Card 3 $CCDE–$CCF8, after the source table loop. The TIA
 * payload is firmware-owned and unavailable without firmware. Its VDC
 * destination is marked unavailable without fabricating any pixel data.
 * The caller owns clock advancement, IRQ sampling and presentation. */
typedef enum {
    THERON_RESET_SPLASH_INVALID=-1,
    THERON_RESET_SPLASH_STEP=0,
    THERON_RESET_SPLASH_RETURN
} TheronV1ResetSplashTailResult;
TheronV1ResetSplashTailResult theron_v1_native_reset_splash_tail_step(
    TheronV1SceneColdMappedBus *,TheronV1ColdCpu *,Theron_V1_VdcDevice *,
    unsigned *cycles);
#endif
