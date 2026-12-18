#ifndef THERON_V1_NATIVE_IRQ_VDC_H
#define THERON_V1_NATIVE_IRQ_VDC_H
#include "theron_v1_scene_cold_host.h"
/* IRQ graphics $49BA calls the bank-$82 routine at $56DE. Execute one
 * instruction on the live bus. The caller owns clocking and IRQ arbitration.
 * The $571A active branch and its $58C5 palette readback are included. */
bool theron_v1_native_irq_vdc_tail_owns(TheronV1SceneColdMappedBus *,TheronV1ColdCpu *);
bool theron_v1_native_irq_vdc_step(TheronV1SceneColdMappedBus *,
    TheronV1ColdCpu *,unsigned *cycles);
#endif
