#ifndef THERON_V1_SCENE_IRQ_DISPLAY_SOURCE_H
#define THERON_V1_SCENE_IRQ_DISPLAY_SOURCE_H

#include "theron_v1_vdc_device.h"
#include "theron_v1_vce_palette_ports.h"

/* Relevant live zero-page shadows for $4359. The source pointer is
 * little-endian $CF/$D0, destination $D1/$D2, count $D3. */
typedef struct {
    uint16_t source, destination;
    uint8_t count;
} TheronV1SceneIrqPalette;

/* Project the fixed $4398 queue setup. It does not populate $28BC. */
void theron_v1_scene_irq_palette_init(TheronV1SceneIrqPalette *queue);

/* At $4359, flush a pending queue from live RAM $28BC..$29BB.
 * The byte index wraps at 256. Other source pointers are unsupported.
 * A zero count makes no VCE writes. Failure leaves all state unchanged. */
bool theron_v1_scene_irq_palette_flush(TheronV1SceneIrqPalette *queue,
    const uint8_t *ram_28bc, size_t size, TheronV1VcePalettePorts *vce);

/* At JP $42F1 / US $42F4, after $4359 and $D6ED have returned, project
 * the VDC writes through $4344/$4347. $05 is the live work flag and $06
 * selects the address and scroll. A nonzero flag starts a VRAM DMA;
 * the caller owns its cycles, completion and IRQ acknowledgement.
 * An already running DMA is outside this bounded path. */
bool theron_v1_scene_irq_vdc_work(Theron_V1_VdcDevice *vdc,
    uint8_t *zp05, uint8_t zp06);

/* The display branch of the accepted IRQ calls $4359, then $D6ED,
 * then performs the VDC work above. The callback owns the bank switch
 * and $D6ED, including changes to $05/$06. It must return normally.
 * This call can leave palette writes and callback effects in place if
 * the subsequent VDC work is unsupported. Joypad and IRQ finish follow. */
typedef void (*TheronV1SceneIrqD6ed)(void *context);
bool theron_v1_scene_irq_display_work(TheronV1SceneIrqPalette *queue,
    const uint8_t *ram_28bc, size_t size, TheronV1VcePalettePorts *vce,
    Theron_V1_VdcDevice *vdc, uint8_t *zp05, uint8_t *zp06,
    TheronV1SceneIrqD6ed d6ed, void *context);

#endif
