#ifndef THERON_V1_COLD_DISPLAY_H
#define THERON_V1_COLD_DISPLAY_H

#include "theron_v1_vdc_device.h"

/* Relevant System Card RAM shadows for the normal cold-start path.
 * The caller supplies the existing values and owns IRQ and DMA timing. */
typedef struct {
    uint16_t satb, irq_callback, bg_x, bg_y;
    uint8_t dcr, cr_low, cr_high, vblank_count, irq_flags, bios_flags;
} Theron_V1_ColdDisplayShadows;

typedef enum {
    THERON_COLD_DISPLAY_IDLE,
    THERON_COLD_DISPLAY_WAIT_BACKGROUND,
    THERON_COLD_DISPLAY_WAIT_SPRITES,
    THERON_COLD_DISPLAY_READY
} Theron_V1_ColdDisplayPhase;

typedef struct {
    Theron_V1_ColdDisplayPhase phase;
} Theron_V1_ColdDisplay;

/* Initialize state to zero before first use. Begin accepts idle or ready
 * state and rejects an already pending startup.
 * Project the normal $4006-$402C startup calls. US selects $42BF instead
 * of JP $42BC. Requires the ordinary enabled VBlank IRQ path (F3 bit 3
 * set and F5 bit 1 clear). Emits SATB and DCR port writes, installs the
 * callback shadow and sets the background-enable shadow. No VBlank occurs
 * here. Unsupported inputs leave all arguments unchanged. */
bool theron_v1_cold_display_begin(Theron_V1_ColdDisplay *state,
    Theron_V1_ColdDisplayShadows *shadows, Theron_V1_VdcDevice *vdc, bool us);

/* Run one normal System Card VBlank handler and resume the pending $E07B
 * wait. Call only at an actual caller-owned VBlank boundary. The caller
 * schedules SAT DMA separately and must account for intervening writes or
 * IRQs outside this bounded cold path. The second boundary completes the
 * startup sequence. Returns false without changes after completion. */
bool theron_v1_cold_display_vblank(Theron_V1_ColdDisplay *state,
    Theron_V1_ColdDisplayShadows *shadows, Theron_V1_VdcDevice *vdc);

#endif
