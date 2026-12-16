#ifndef THERON_V1_HOST_PAD_ADAPTER_H
#define THERON_V1_HOST_PAD_ADAPTER_H
#include "theron_v1_scene_joypad_irq_source.h"
#include "theron_v1_scene_live_irq_source.h"

/* Held host controls in the source pad's post-inversion bit order.
 * The SDL layer owns key bindings and sampling. */
enum {
    THERON_PAD_I=0x01, THERON_PAD_II=0x02, THERON_PAD_SELECT=0x04,
    THERON_PAD_RUN=0x08, THERON_PAD_UP=0x10, THERON_PAD_RIGHT=0x20,
    THERON_PAD_DOWN=0x40, THERON_PAD_LEFT=0x80
};

typedef struct { uint8_t first, second; } TheronV1PadReads;

/* Project held controls to the two active-low $1000 reads at JP $44C1
 * and $44D2 (US $44C7 and $44D8). No edge or repeat policy is applied. */
TheronV1PadReads theron_v1_host_pad_reads(uint8_t held);

/* Feed exactly those reads into the existing source-owned $44B0/$44B6
 * latch. The caller owns IRQ scheduling and all subsequent dispatch. */
TheronV1ScenePadResult theron_v1_host_pad_latch(
    TheronV1SceneJoypadIrq *state, uint8_t held);

/* Sample the current held controls at the live IRQ's POLL_PAD boundary.
 * The caller owns when this boundary occurs and the held-control snapshot.
 * The returned continuation has the same ownership as live_irq_pad. */
TheronV1SceneLiveIrqResult theron_v1_host_irq_sample_pad(
    TheronV1SceneLiveIrq *irq, uint8_t held);
#endif
