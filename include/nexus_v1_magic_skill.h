#ifndef NEXUS_V1_MAGIC_SKILL_H
#define NEXUS_V1_MAGIC_SKILL_H

#include "nexus_v1_magic_composer.h"

/* Resolve the spell's unflagged skill index using a Saturn champion row
 * in bus byte order. fixed_level is the byte at 060800c1. Return -1
 * for invalid input. The row contains the original skill entries at +0x70. */
int nexus_v1_magic_skill_level_from_row(const Nexus_V1_MagicSpellRecord *record,
    const uint8_t *row, size_t row_size, uint8_t fixed_level);

/* Calculate the word passed to the skill callback by 0602c5a4.
 * random_value is the first draw, before any skill-check rolls.
 * Return 0 for an invalid sequence or record, leaving value unchanged. */
int nexus_v1_magic_spell_skill_value(const Nexus_V1_MagicComposer *composer,
    const Nexus_V1_MagicSpellRecord *record, uint32_t random_value, uint16_t *value);

/* Apply the initial XP and practice writes of 0603a094 for a spell.
 * The caller supplies the byte at 06064570. Level-up effects and callbacks
 * remain separate. Return 0 for invalid input without changing the row. */
int nexus_v1_magic_skill_award_base(const Nexus_V1_MagicSpellRecord *record,
    uint8_t *row, size_t row_size, uint8_t multiplier, uint16_t skill_value);

typedef struct {
    int previous_level;
    int current_level;
} Nexus_V1_MagicAwardLevels;

/* Apply the initial writes and report the parent skill level comparison
 * at 0603a0f8 and 0603a150. A higher current level requires the remaining
 * retail level-up handler and its RNG callbacks. fixed_level is the byte
 * at 060800c1. Invalid input leaves the row and levels unchanged. */
int nexus_v1_magic_skill_award_levels(const Nexus_V1_MagicSpellRecord *record,
    uint8_t *row, size_t row_size, uint8_t multiplier, uint16_t skill_value,
    uint8_t fixed_level, Nexus_V1_MagicAwardLevels *levels);

/* Apply the row writes of the priest level-up branch at 0603a18a.
 * The caller supplies the shared random state and the low bit of the
 * word at 0604b98c. External notifications at 0603a320 remain caller-owned.
 * Invoke only after a parent-2 level increase. Invalid input is unchanged. */
int nexus_v1_magic_priest_level_up(uint8_t *row, size_t row_size,
    const Nexus_V1_MagicAwardLevels *levels, uint32_t *random_state,
    uint32_t random_bias);

/* The corresponding parent-3 wizard branch uses the same random state
 * and notification contract. Invoke only after a parent-3 increase. */
int nexus_v1_magic_wizard_level_up(uint8_t *row, size_t row_size,
    const Nexus_V1_MagicAwardLevels *levels, uint32_t *random_state,
    uint32_t random_bias);

/* Apply a spell's XP and the supported parent level-up writes together.
 * The caller owns the notification at 0603a320. No random values are
 * consumed without a level increase. An unsupported level-up branch or
 * invalid input leaves the row, random state and levels unchanged. */
int nexus_v1_magic_spell_award(uint8_t *row, size_t row_size,
    const Nexus_V1_MagicSpellRecord *record, uint8_t multiplier,
    uint16_t skill_value, uint8_t fixed_level, uint32_t *random_state,
    uint32_t random_bias, Nexus_V1_MagicAwardLevels *levels);

typedef enum {
    NEXUS_MAGIC_PREPARE_INVALID = -1,
    NEXUS_MAGIC_PREPARE_UNKNOWN = 0,
    NEXUS_MAGIC_PREPARE_NEEDS_ROLL = 1,
    NEXUS_MAGIC_PREPARE_SKILL_FAILED = 2,
    NEXUS_MAGIC_PREPARE_BLOCKED = 3,
    NEXUS_MAGIC_PREPARE_READY = 4
} Nexus_V1_MagicPrepareResult;

/* Resolve the record, skill check and global cast gate in retail order.
 * The record is published only on READY. No effect or row writes occur.
 * rolls_used reports the number of caller-supplied RNG values consumed. */
Nexus_V1_MagicPrepareResult nexus_v1_magic_spell_prepare(
    const Nexus_V1_MagicComposer *composer, const uint8_t *rhifix, size_t rhifix_size,
    const uint8_t *row, size_t row_size, uint8_t fixed_level, int global_blocked,
    const uint8_t *rolls, size_t roll_count, size_t *rolls_used,
    Nexus_V1_MagicSpellRecord *record);

/* Prepare using the retail RNG order. The first byte supplies the skill
 * callback value and subsequent bytes supply the skill checks. consumed
 * includes the first draw when available, even on failure. READY and
 * SKILL_FAILED publish the record and skill value for the skill callback.
 * Other results leave those outputs unchanged. No game state is changed. */
Nexus_V1_MagicPrepareResult nexus_v1_magic_spell_prepare_rng(
    const Nexus_V1_MagicComposer *composer, const uint8_t *rhifix, size_t rhifix_size,
    const uint8_t *row, size_t row_size, uint8_t fixed_level, int global_blocked,
    const uint8_t *random_values, size_t random_count, size_t *consumed,
    Nexus_V1_MagicSpellRecord *record, uint16_t *skill_value);

#endif
