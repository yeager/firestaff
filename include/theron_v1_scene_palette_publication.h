#ifndef THERON_V1_SCENE_PALETTE_PUBLICATION_H
#define THERON_V1_SCENE_PALETTE_PUBLICATION_H

#include "theron_v1_scene_main_display.h"
#include "theron_v1_scene_irq_display_source.h"

typedef enum {
    THERON_PALETTE_PUBLISH_INVALID = -1,
    THERON_PALETTE_PUBLISH_DONE = 0,
    THERON_PALETTE_PUBLISH_CLEAR_COUNTER
} TheronV1ScenePalettePublicationRoute;

/* At the main-display merge after $43C5/$43C8, sample the live palette
 * counter incremented by the base-copy routine. If nonzero, execute
 * $4398/$439B to queue the live $28BC scratch for VCE $000, 16 words.
 * The counter remains set until the source returns and clears it.
 * The caller owns IRQ delivery, including the actual VCE flush. */
TheronV1ScenePalettePublicationRoute theron_v1_scene_palette_publish_begin(
    TheronV1SceneMainDisplay *display, TheronV1SceneMainDisplayRam *ram,
    TheronV1SceneIrqPalette *queue);

/* After the queue routine returns, clear the live counter. An intervening
 * IRQ may have serviced the queue; this does not restore or requeue it. */
TheronV1ScenePalettePublicationRoute theron_v1_scene_palette_publish_finish(
    TheronV1SceneMainDisplay *display, TheronV1SceneMainDisplayRam *ram);

#endif
