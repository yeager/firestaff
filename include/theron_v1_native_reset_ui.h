#ifndef THERON_V1_NATIVE_RESET_UI_H
#define THERON_V1_NATIVE_RESET_UI_H
#include "theron_v1_native_reset_splash_loop.h"

/* Structural projection of the System Card's $C950 UI writer. Glyph and
 * text bytes remain opaque. The caller preserves opaque state and samples
 * IRQs at each instruction boundary. */
typedef enum {
    THERON_RESET_UI_INVALID=-1, THERON_RESET_UI_STEP,
    THERON_RESET_UI_RETURN
} TheronV1ResetUiResult;
TheronV1ResetUiResult theron_v1_native_reset_ui_step(
    TheronV1SceneColdMappedBus *,TheronV1ColdCpu *,Theron_V1_VdcDevice *,
    TheronV1ResetSplashOpaque *,unsigned *cycles);
#endif
