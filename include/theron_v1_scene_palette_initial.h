#ifndef THERON_V1_SCENE_PALETTE_INITIAL_H
#define THERON_V1_SCENE_PALETTE_INITIAL_H

#include "theron_v1_bitmap_initial_banks.h"
#include "theron_v1_scene_palette_owner.h"

/* Caller-owned mutable copy of JP cold CD bank $76. This is a starting
 * snapshot, not evidence that the game has reached a palette operation. */
typedef struct {
    uint32_t tag;
    char track02_md5[33];
    uint8_t bytes[THERON_V1_BITMAP_BANK_BYTES];
} TheronV1ScenePaletteInitialBank;

/* expected_md5 must match the authenticated initial-bank representation
 * exactly. Storage must not overlap initial. Failure leaves out unchanged. */
bool theron_v1_scene_palette_initial_bank_init(
    const TheronV1BitmapInitialBanks *initial, const char *expected_md5,
    TheronV1ScenePaletteInitialBank *out);

/* Borrow a view of caller-owned mutable bytes. Keep the bank alive and
 * stationary until the view is discarded. Changes to bytes are visible
 * through the view. Do not retain it across reinitialization. */
bool theron_v1_scene_palette_initial_bank_view(
    const TheronV1ScenePaletteInitialBank *bank, TheronV1ScenePaletteBank *view);

#endif
