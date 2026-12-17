#ifndef THERON_V1_NATIVE_RESET_SPLASH_LOOP_H
#define THERON_V1_NATIVE_RESET_SPLASH_LOOP_H
#include "theron_v1_native_reset_splash_tail.h"
#include "theron_v1_scene_host_irq.h"

/* Firmware bytes are opaque. While a_unknown or nz_unknown is set, the
 * corresponding CPU fields are placeholders and must not be consumed by
 * another owner. Preserve this state across steps. */
typedef struct {
    bool a_unknown, nz_unknown;
    uint16_t source;
} TheronV1ResetSplashOpaque;

typedef enum {
    THERON_SPLASH_LOOP_INVALID=-1,
    THERON_SPLASH_LOOP_STEP=0,
    THERON_SPLASH_LOOP_DONE,
    THERON_SPLASH_LOOP_IRQ,
    THERON_SPLASH_LOOP_IRQ_OPAQUE
} TheronV1ResetSplashLoopResult;

/* System Card $CCBA–$CCDC. Sample IRQ at each live instruction boundary.
 * IRQ and IRQ_OPAQUE leave all state unchanged. The latter requires an
 * owner capable of preserving opaque A/P through the interrupt. The caller
 * advances hardware for the returned CPU cycles and owns IRQ execution.
 * No firmware is read or synthesized. */
TheronV1ResetSplashLoopResult theron_v1_native_reset_splash_loop_step(
    TheronV1SceneColdMappedBus *,TheronV1ColdCpu *,Theron_V1_VdcDevice *,
    TheronV1ResetSplashOpaque *,TheronV1CpuIrqSample,unsigned *cycles);
#endif
