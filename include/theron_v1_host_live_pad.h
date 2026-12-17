#ifndef THERON_V1_HOST_LIVE_PAD_H
#define THERON_V1_HOST_LIVE_PAD_H
#include "theron_v1_scene_live_irq_source.h"
#include "theron_v1_host_pad_irq.h"
#include "theron_v1_host_irq_tail.h"
/* At the physical pad entry after the game JSR, while the scene IRQ is
 * waiting for its pad. Bind the live bus through host_pad_port for actual
 * host samples. Executes the pad, timer, JSR and first gate once, then
 * resumes the scene's logical joypad continuation. A reset leaves the
 * invocation abandoned; a failure after pad execution blocks it. The
 * caller owns the remaining source execution, stack and IRQ restoration.
 * The CPU stops at the next source boundary while logical joypad state is
 * projected by the existing continuation. Do not call scene_live_irq_pad
 * for the same invocation. */
TheronV1SceneLiveIrqResult theron_v1_scene_live_irq_host_pad(
    TheronV1SceneLiveIrq *,const TheronV1HostPadSource *,
    const TheronV1HostIrqTailSource *,TheronV1SystemIrq1Cpu *,
    const TheronV1HostCpuIrqBus *);
#endif
