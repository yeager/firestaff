#ifndef THERON_V1_NATIVE_IRQ_SCROLL_H
#define THERON_V1_NATIVE_IRQ_SCROLL_H
#include "theron_v1_scene_cold_host.h"
/* Step the bank-$82 $570A IRQ graphics call. Nonzero modes may hand off
 * at $5756 or $57C2 with the source call frame still live. */
bool theron_v1_native_irq_scroll_step(TheronV1SceneColdMappedBus *,
    TheronV1ColdCpu *,unsigned *cycles);
/* Foreground $5732 transfer setup and IRQ $5756 service. */
bool theron_v1_native_vdc_wait_step(TheronV1SceneColdMappedBus *,
    TheronV1ColdCpu *,unsigned *cycles);
/* Step the $5823 sprite generator called by the live VBlank service. */
bool theron_v1_native_irq_sprite_step(TheronV1SceneColdMappedBus *,
    TheronV1ColdCpu *,unsigned *cycles);
/* Alternate VBlank palette transfer and sprite generator. */
bool theron_v1_native_irq_palette_step(TheronV1SceneColdMappedBus *,
    TheronV1ColdCpu *,unsigned *cycles);
bool theron_v1_native_irq_sprite_alt_step(TheronV1SceneColdMappedBus *,
    TheronV1ColdCpu *,unsigned *cycles);
#endif
