#ifndef THERON_V1_SCENE_PALETTE_SCHEDULE_H
#define THERON_V1_SCENE_PALETTE_SCHEDULE_H

#include "theron_v1_scene_sprite_palette.h"
#include "theron_v1_scene_vblank_wait.h"

typedef enum {
    THERON_PAL_SCHEDULE_INVALID = -1,
    THERON_PAL_SCHEDULE_IDLE,
    THERON_PAL_SPRITE_FIRST, THERON_PAL_SPRITE_SECOND,
    THERON_PAL_BACKGROUND_FIRST, THERON_PAL_BACKGROUND_SECOND,
    THERON_PAL_SPRITE_DONE, THERON_PAL_BACKGROUND_DONE
} TheronV1PaletteSchedulePhase;

typedef struct {
    TheronV1PaletteSchedulePhase phase;
    TheronV1SceneSpritePalette sprite;
    TheronV1ScenePaletteOwner background;
    TheronV1SceneVblankWait wait;
    bool entered, sampled, returned;
} TheronV1PaletteSchedule;

/* Begin only when the caller reaches the corresponding source entry.
 * The caller owns the interval between sprite return and background entry. */
bool theron_v1_palette_schedule_sprite(TheronV1PaletteSchedule *state,
    const TheronV1SceneSpritePaletteSource *source, uint8_t base,
    const TheronV1ScenePaletteBank *bank, uint8_t *mpr3,
    uint8_t scratch[64], TheronV1SceneIrqPalette *queue);
bool theron_v1_palette_schedule_background(TheronV1PaletteSchedule *state,
    const TheronV1ScenePaletteOwnerSource *source, uint8_t base,
    const TheronV1ScenePaletteBank *bank, uint8_t *mpr3,
    uint8_t scratch[64], TheronV1SceneIrqPalette *queue);

/* Execute the wait's PHP/CLI, timer sample and polling as separate events.
 * IRQ dispatch and palette flush remain independently caller-owned. */
TheronV1SceneVblankWaitResult theron_v1_palette_schedule_wait_enter(
    TheronV1PaletteSchedule *state, const TheronV1SceneVblankWaitSource *source,
    bool *irq_enabled);
TheronV1SceneVblankWaitResult theron_v1_palette_schedule_wait_sample(
    TheronV1PaletteSchedule *state, const TheronV1SceneVblankWaitSource *source,
    const TheronV1SceneClock *clock);
TheronV1SceneVblankWaitResult theron_v1_palette_schedule_wait_poll(
    TheronV1PaletteSchedule *state, const TheronV1SceneVblankWaitSource *source,
    const TheronV1SceneClock *clock, bool *irq_enabled);

/* Resume at the source instruction after the wait returns. pair_411d is
 * required only for the first sprite wait, redraw_2926 only for the second.
 * The caller owns the live scratch, queue and redraw state. */
bool theron_v1_palette_schedule_resume(TheronV1PaletteSchedule *state,
    const uint8_t pair_411d[2], uint8_t scratch[64],
    TheronV1SceneIrqPalette *queue, uint8_t *redraw_2926);

#endif
