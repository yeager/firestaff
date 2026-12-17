#ifndef THERON_V1_SCENE_PALETTE_SCHEDULE_H
#define THERON_V1_SCENE_PALETTE_SCHEDULE_H

#include "theron_v1_scene_sprite_palette.h"
#include "theron_v1_scene_palette_selector.h"
#include "theron_v1_scene_vblank_wait.h"
#include "theron_v1_scene_palette_publication.h"

typedef enum {
    THERON_PAL_SCHEDULE_INVALID = -1,
    THERON_PAL_SCHEDULE_IDLE,
    THERON_PAL_SPRITE_FIRST, THERON_PAL_SPRITE_SECOND,
    THERON_PAL_BACKGROUND_FIRST, THERON_PAL_BACKGROUND_SECOND,
    THERON_PAL_SPRITE_DONE, THERON_PAL_BACKGROUND_DONE,
    THERON_PAL_BASE_DONE, THERON_PAL_BASE_EXTERNAL,
    THERON_PAL_PUBLISH_CLEAR, THERON_PAL_COMPLETE,
    THERON_PAL_DRAW_EXTERNAL, THERON_PAL_MERGE_READY, THERON_PAL_BASE_MAPPED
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

/* Resume the first sprite wait using the live MPR2 bank at $411D/$411E.
 * The bank must match the source base and contain both bytes. The caller
 * still owns IRQ delivery, wait completion and the live bank mapping. */
bool theron_v1_palette_schedule_resume_sprite_first(
    TheronV1PaletteSchedule *state, uint8_t base,
    const TheronV1ScenePaletteBank *mpr2, uint8_t scratch[64],
    TheronV1SceneIrqPalette *queue);

/* At $C1D1 after the caller executes the intervening scene work. The
 * nonzero $C1E4 path remains caller-owned. scratch is live $28BC and
 * ram->palette_2dfe is the live source counter. */
TheronV1ScenePaletteOwnerRoute theron_v1_palette_schedule_base_zero(
    TheronV1PaletteSchedule *state, const TheronV1ScenePaletteOwnerSource *source,
    uint8_t base, uint8_t zp29, const TheronV1ScenePaletteBank *bank74,
    const TheronV1ScenePaletteBank *bank76, uint8_t *mpr3, uint8_t *selector,
    uint8_t scratch[32], TheronV1SceneMainDisplayRam *ram);

/* Split $C1D1 at the return from the mapper, before $C1D7 reads
 * live $29. IRQ delivery between these calls remains caller-owned. */
bool theron_v1_palette_schedule_base_map(TheronV1PaletteSchedule *state,
    const TheronV1ScenePaletteOwnerSource *source, uint8_t base, uint8_t *mpr3);
TheronV1ScenePaletteOwnerRoute theron_v1_palette_schedule_base_read(
    TheronV1PaletteSchedule *state, const TheronV1ScenePaletteOwnerSource *source,
    uint8_t base, const uint8_t *live_zp29, const TheronV1ScenePaletteBank *bank74,
    const TheronV1ScenePaletteBank *bank76, uint8_t *mpr3, uint8_t *selector,
    uint8_t scratch[32], TheronV1SceneMainDisplayRam *ram);

/* Rejoin $C26C after the nonzero continuation and $C219 selection.
 * Y and table are the live results of the caller's selector calculation.
 * No IRQ is delivered during this bounded copy. */
TheronV1ScenePaletteOwnerRoute theron_v1_palette_schedule_base_index(
    TheronV1PaletteSchedule *state, const TheronV1SceneBaseContinuation *continuation,
    const TheronV1ScenePaletteOwnerSource *source, uint8_t base, uint8_t y,
    const uint8_t *table, size_t table_size, const TheronV1ScenePaletteBank *bank76,
    uint8_t *mpr3, uint8_t *selector, uint8_t scratch[32],
    TheronV1SceneMainDisplayRam *ram);

/* At the main-display entry ($4222 JP / $4225 US), map MPR5 and
 * hand $A097 to the caller. The caller executes the scene and all other
 * $A097 work, including any IRQs, before reporting its return. */
TheronV1SceneMainDisplayRoute theron_v1_palette_schedule_display_begin(
    TheronV1PaletteSchedule *state, TheronV1SceneMainDisplay *display,
    const TheronV1SceneMainDisplaySource *source,
    TheronV1SceneMainDisplayRam *ram, uint8_t bank_base);
/* At $43C5/$43C8 after $A097 returns, increment $05/$06 and enable IRQs.
 * The caller may service an IRQ before requesting the merge. */
TheronV1SceneMainDisplayRoute theron_v1_palette_schedule_after_a097(
    TheronV1PaletteSchedule *state, TheronV1SceneMainDisplay *display,
    TheronV1SceneMainDisplayRam *ram);

/* Only after $A097 returns and the main-display owner reaches $43C5's
 * merge. Drawing and IRQ delivery remain caller-owned. */
TheronV1ScenePalettePublicationRoute theron_v1_palette_schedule_publish_begin(
    TheronV1PaletteSchedule *state, TheronV1SceneMainDisplay *display,
    TheronV1SceneMainDisplayRam *ram, TheronV1SceneIrqPalette *queue);
/* At the return from $4398. An intervening IRQ may have flushed the queue. */
TheronV1ScenePalettePublicationRoute theron_v1_palette_schedule_publish_finish(
    TheronV1PaletteSchedule *state, TheronV1SceneMainDisplay *display,
    TheronV1SceneMainDisplayRam *ram);

#endif
