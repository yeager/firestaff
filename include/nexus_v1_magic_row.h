#ifndef NEXUS_V1_MAGIC_ROW_H
#define NEXUS_V1_MAGIC_ROW_H

#include "nexus_v1_magic_composer.h"
#include "nexus_v1_magic_cast_event.h"

/* Resolve the live leader's row in a verified Saturn-order high WRAM image.
 * The returned pointer borrows the image. Invalid state returns NULL. */
uint8_t *nexus_v1_magic_active_row(uint8_t *high, size_t size, int verified);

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

/* Prepare an event using the same row for the composer and skill state.
 * Rejection writes are applied to the row. A failed skill check leaves
 * the row intact until the caller has run the skill callback. */
Nexus_V1_MagicCastEventResult nexus_v1_magic_cast_row_prepare(
    const Nexus_V1_SaturnEvent *event, uint8_t *row, size_t row_size,
    const uint8_t *rhifix, size_t rhifix_size, uint8_t fixed_level,
    int global_blocked, const uint8_t *random_values, size_t random_count,
    size_t *consumed, Nexus_V1_MagicSpellRecord *record,
    uint16_t *skill_value, Nexus_V1_MagicFeedback *feedback);

/* Apply the deferred rejection to the row after the skill callback. */
int nexus_v1_magic_cast_row_reject(uint8_t *row, size_t row_size,
    Nexus_V1_MagicRejectionReason reason, Nexus_V1_MagicFeedback *feedback);

/* Apply the successful handler's five-byte clear and cursor reset at
 * 0602ca74. Call after the effect and before the skill callback.
 * The subsequent sound and other callbacks remain caller-owned. */
int nexus_v1_magic_cast_row_finish(uint8_t *row, size_t row_size);

/* Apply the memory writes after a ready class-3 effect-5 cast. The caller
 * supplies the verified DM.BIN and RHIFIX.BIN, the timer word and the
 * random state at the skill callback. Sound and notification callbacks
 * remain caller-owned. Failure leaves all outputs unchanged. */
int nexus_v1_magic_cast_row_apply_timer(uint8_t *row, size_t row_size,
    const uint8_t *rhifix, size_t rhifix_size, const uint8_t *dm, size_t dm_size,
    uint16_t *timer, uint8_t multiplier, uint16_t skill_value, uint8_t fixed_level,
    uint32_t *random_state, uint32_t random_bias, Nexus_V1_MagicAwardLevels *levels);

#endif
