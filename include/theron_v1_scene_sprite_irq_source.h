#ifndef THERON_V1_SCENE_SPRITE_IRQ_SOURCE_H
#define THERON_V1_SCENE_SPRITE_IRQ_SOURCE_H

#include "theron_v1_vdc_device.h"

/* x_low is source $2E7A (SAT Y), y_low is $2E3A (SAT X low),
 * flags is $2EBA (SAT X high bit). US addresses are +1. The shared
 * $2922/$2924/$2926/$2927 bytes. These are mutable source RAM shadows. */
typedef struct {
    uint8_t x_low[64], y_low[64], flags[64];
    uint8_t gate_2922, gate_2924, dirty_2926, partial_2927;
} TheronV1SceneSpriteIrq;

/* Project $D6ED and its $D657/$D65F helpers. Both clear flags zero means
 * no VDC writes. Dirty writes 64 entries; partial writes the first two.
 * The caller owns live source shadows and IRQ entry. Binary mode only.
 * An active VRAM DMA is outside the bounded path. Failure leaves state
 * and device unchanged. SAT transfer remains a separate VBlank event. */
bool theron_v1_scene_sprite_irq_source(TheronV1SceneSpriteIrq *state,
    Theron_V1_VdcDevice *vdc, bool decimal_mode);

#endif
