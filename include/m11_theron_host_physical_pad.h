#ifndef M11_THERON_HOST_PHYSICAL_PAD_H
#define M11_THERON_HOST_PHYSICAL_PAD_H
#include "m11_game_view.h"
#include "theron_v1_host_live_pad.h"

/* Enter at the physical pad subroutine after the game JSR. The memory
 * bus is unwrapped and uses the supplied live MPR mapping. The held
 * observation is sampled once for this invocation. The caller owns CPU
 * timing and all subsequent source continuations. */
TheronV1SceneLiveIrqResult M11_GameView_TheronPollHostPhysicalPad(
    const M11_GameViewState *,TheronV1SceneLiveIrq *,
    const TheronV1HostPadSource *,const TheronV1HostIrqTailSource *,
    TheronV1SystemIrq1Cpu *,uint8_t mpr[8],const TheronV1HostCpuIrqBus *);
#endif
