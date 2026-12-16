#ifndef THERON_V1_SCENE_IRQ_DISPATCH_SOURCE_H
#define THERON_V1_SCENE_IRQ_DISPATCH_SOURCE_H

#include "theron_v1_scene_clock_source.h"
#include "theron_v1_scene_irq_display_source.h"

typedef struct {
    TheronV1SceneIrqPalette *palette;
    const uint8_t *ram_28bc;
    size_t ram_size;
    TheronV1VcePalettePorts *vce;
    Theron_V1_VdcDevice *vdc;
    uint8_t *zp05, *zp06;
    TheronV1SceneIrqD6ed d6ed;
    void *context;
} TheronV1SceneIrqDisplayWork;

typedef enum {
    THERON_SCENE_IRQ_INVALID = -2,
    THERON_SCENE_IRQ_DISPLAY_UNSUPPORTED = -1,
    THERON_SCENE_IRQ_SKIPPED = 0,
    THERON_SCENE_IRQ_BUSY = 1,
    THERON_SCENE_IRQ_DISPLAY = 2
} TheronV1SceneIrqDispatch;

/* Project the accepted IRQ through its display work. A raster status with
 * bit 2 set skips the IRQ. A nonzero $08 bypasses display work. The
 * display branch calls $4359, $D6ED and the VDC work in source order.
 *
 * The caller performs the physical pad poll and then
 * theron_v1_scene_clock_irq_finish for BUSY, DISPLAY, or an active
 * unsupported display. No timer increment occurs here. An unsupported
 * display leaves the IRQ active; palette/callback effects may already
 * have occurred. INVALID and SKIPPED do not start an IRQ. */
TheronV1SceneIrqDispatch theron_v1_scene_irq_dispatch_source(
    TheronV1SceneClock *clock, Theron_V1_CddaSequence *sequence,
    uint8_t vdc_status, uint8_t zp08, const TheronV1SceneIrqDisplayWork *display);

#endif
