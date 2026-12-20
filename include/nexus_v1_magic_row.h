#ifndef NEXUS_V1_MAGIC_ROW_H
#define NEXUS_V1_MAGIC_ROW_H

#include "nexus_v1_magic_composer.h"

/* Apply a keyboard-selected ring slot to a Saturn-order champion row.
 * The row includes the saved sequence at +0x12c. mode_flags and bypass
 * come from the active game state. Cost is published for accepted actions.
 * Invalid input leaves the row and cost unchanged. */
Nexus_V1_MagicComposerResult nexus_v1_magic_composer_row_select(
    uint8_t *row, size_t row_size, unsigned selection, const uint8_t *dm, size_t dm_size,
    uint16_t mode_flags, int resource_bypass, int32_t *cost);

/* Resolve a direction or pointer click and apply the same row update. */
Nexus_V1_MagicComposerResult nexus_v1_magic_composer_row_input(
    uint8_t *row, size_t row_size, const Nexus_V1_MagicRingInput *input,
    unsigned *selection, const uint8_t *dm, size_t dm_size,
    uint16_t mode_flags, int resource_bypass, int32_t *cost);

/* Apply a C press edge to the row and event queue. A full queue leaves the
 * row unchanged. Return values follow nexus_v1_magic_composer_submit. */
int nexus_v1_magic_composer_row_submit(uint8_t *row, size_t row_size,
    Nexus_V1_SaturnEventQueue *queue, uint16_t previous_pad, uint16_t current_pad);

#endif
