#ifndef NEXUS_V1_MAGIC_COMPOSER_H
#define NEXUS_V1_MAGIC_COMPOSER_H

#include <stddef.h>
#include <stdint.h>
#include "nexus_v1_saturn_event.h"

/* Retail champion-row bytes +0x3d through +0x41. */
typedef struct {
    uint8_t cursor;
    uint8_t actions[4];
} Nexus_V1_MagicComposer;

/* Logical direction edges for the retail Magic ring. */
enum {
    NEXUS_MAGIC_DIRECTION_UP = 1u,
    NEXUS_MAGIC_DIRECTION_RIGHT = 2u,
    NEXUS_MAGIC_DIRECTION_DOWN = 4u,
    NEXUS_MAGIC_DIRECTION_LEFT = 8u
};

/* Resolve one observed direction or adjacent diagonal. Neutral, opposing
 * directions and unknown bits leave the selection unchanged. */
int nexus_v1_magic_direction_selection(unsigned directions, unsigned *selection);

typedef enum {
    NEXUS_MAGIC_COMPOSER_INVALID = -1,
    NEXUS_MAGIC_COMPOSER_REJECTED = 0,
    NEXUS_MAGIC_COMPOSER_APPENDED = 1,
    NEXUS_MAGIC_COMPOSER_FULL = 2,
    NEXUS_MAGIC_COMPOSER_UNDONE = 3,
    NEXUS_MAGIC_COMPOSER_CLEARED = 4,
    NEXUS_MAGIC_COMPOSER_RESTORED = 5,
    NEXUS_MAGIC_COMPOSER_EMPTY = 7
} Nexus_V1_MagicComposerResult;

/* Apply the slot writes of SH-2 0602a2a8..0602a2c6 after the caller
 * has successfully applied the retail mana update. A full buffer does
 * not imply a cast. Other composer commands remain caller-owned. */
Nexus_V1_MagicComposerResult nexus_v1_magic_composer_append(
    Nexus_V1_MagicComposer *composer, unsigned action, int mana_applied);

/* SH-2 0602d144 and 0602d1ec. The caller supplies verified DM.BIN,
 * the row's +0x114 halfword, the mode word at 060800f2, and the
 * resource bypass at 0604be1c. Mana and attributes are row +0x10
 * and +0x54. A rejected update leaves all outputs unchanged. */
Nexus_V1_MagicComposerResult nexus_v1_magic_composer_apply(
    Nexus_V1_MagicComposer *composer, unsigned action,
    const uint8_t *dm, size_t dm_size, uint16_t mode_flags,
    uint16_t row_condition, int resource_bypass, int32_t *mana,
    uint32_t *attributes, int32_t *cost);

/* Command 7 in 0602a234 refunds the last entry. The UI position update
 * remains owned by the caller. An empty composer is unchanged. */
Nexus_V1_MagicComposerResult nexus_v1_magic_composer_undo(
    Nexus_V1_MagicComposer *composer, const uint8_t *dm, size_t dm_size,
    uint16_t mode_flags, uint16_t row_condition, int resource_bypass,
    int32_t *mana, uint32_t *attributes, int32_t *cost);

/* Save and clear the occupied composer via the observed left selection.
 * This does not refund mana. The empty-state selection restores saved. */
Nexus_V1_MagicComposerResult nexus_v1_magic_composer_clear(
    Nexus_V1_MagicComposer *composer, uint8_t saved[5]);

/* Restore the saved sequence at row +0x12c into an empty composer.
 * The five-byte source ends with 0x80. Mana is charged once for the
 * complete sequence. */
Nexus_V1_MagicComposerResult nexus_v1_magic_composer_restore(
    Nexus_V1_MagicComposer *composer, const uint8_t saved[5],
    const uint8_t *dm, size_t dm_size, uint16_t mode_flags,
    uint16_t row_condition, int resource_bypass, int32_t *mana,
    uint32_t *attributes, int32_t *cost);

/* Dispatch an observed ring selection. Supply the saved sequence for
 * empty-state Left, or NULL if that source is unavailable. */
Nexus_V1_MagicComposerResult nexus_v1_magic_composer_select(
    Nexus_V1_MagicComposer *composer, unsigned selection, uint8_t saved[5],
    const uint8_t *dm, size_t dm_size, uint16_t mode_flags,
    uint16_t row_condition, int resource_bypass, int32_t *mana,
    uint32_t *attributes, int32_t *cost);

typedef enum {
    NEXUS_MAGIC_RING_DIRECTION,
    NEXUS_MAGIC_RING_POINTER
} Nexus_V1_MagicRingInputKind;

typedef struct {
    Nexus_V1_MagicRingInputKind kind;
    unsigned directions;
    int x;
    int y;
} Nexus_V1_MagicRingInput;

/* Resolve a direction edge or pointer click and apply the ring selection.
 * An unrecognized input returns REJECTED without changing selection or
 * composer state. A resolved selection is reported even if mana is rejected.
 * Pointer coordinates use the host's 320x224 display space. */
Nexus_V1_MagicComposerResult nexus_v1_magic_composer_input(
    Nexus_V1_MagicComposer *composer, const Nexus_V1_MagicRingInput *input,
    unsigned *selection, uint8_t saved[5], const uint8_t *dm, size_t dm_size,
    uint16_t mode_flags, uint16_t row_condition, int resource_bypass,
    int32_t *mana, uint32_t *attributes, int32_t *cost);

/* Handle the observed C press in the active Magic window. A nonempty
 * composer queues EV_DO_SPELL. The cursor is reset and the row flag set
 * on a press. Return 1 when queued, 0 for no event, -1 for invalid input
 * or -2 for a full queue. The spell consumer remains separate. */
int nexus_v1_magic_composer_submit(Nexus_V1_MagicComposer *composer,
    Nexus_V1_SaturnEventQueue *queue, uint16_t previous_pad, uint16_t current_pad,
    uint32_t *attributes);

/* The first twelve bytes of a retail RHIFIX spell record. */
typedef struct {
    unsigned index;
    uint8_t header[12];
} Nexus_V1_MagicSpellRecord;

/* Resolve the four composer bytes through the Japanese retail RHIFIX table.
 * The first byte is the power selection and is excluded from the lookup key.
 * Return 1 for a match and 0 for invalid input or an unknown sequence.
 * The output is unchanged on failure. This does not execute the effect. */
int nexus_v1_magic_spell_record(const Nexus_V1_MagicComposer *composer,
    const uint8_t *rhifix, size_t rhifix_size, Nexus_V1_MagicSpellRecord *record);

typedef enum {
    NEXUS_MAGIC_SKILL_INVALID = -1,
    NEXUS_MAGIC_SKILL_NEEDS_ROLL = 0,
    NEXUS_MAGIC_SKILL_FAILED = 1,
    NEXUS_MAGIC_SKILL_PASSED = 2
} Nexus_V1_MagicSkillResult;

/* The skill check in 0602c5a4, before the separate global cast gate.
 * The record comes from spell_record. Skill is the result of the retail
 * skill lookup and aptitude is the champion-row byte at +0x64. Rolls are
 * supplied by the caller's RNG in order. Only consumed rolls are counted. */
Nexus_V1_MagicSkillResult nexus_v1_magic_spell_skill_check(
    const Nexus_V1_MagicComposer *composer, const Nexus_V1_MagicSpellRecord *record,
    int skill, uint8_t aptitude, const uint8_t *rolls, size_t roll_count,
    size_t *rolls_used);

/* Class 2 passes this bounded amount to the effect handler. Effect 3
 * doubles the resolved skill first. Return 0 for invalid input, leaving
 * amount unchanged. The effect handler's state writes remain separate. */
int nexus_v1_magic_spell_effect2_amount(
    const Nexus_V1_MagicComposer *composer, const Nexus_V1_MagicSpellRecord *record,
    int skill, uint16_t *amount);

/* Class 3, effect 5 in 0602c5a4 adds a signed DM.BIN table entry to
 * the global 16-bit value at 060800a4. Return 0 for other effects or
 * invalid input. The output is unchanged on failure. Other effect
 * side effects remain caller-owned. */
int nexus_v1_magic_spell_effect5_add(
    const Nexus_V1_MagicComposer *composer, const Nexus_V1_MagicSpellRecord *record,
    const uint8_t *dm, size_t dm_size, uint16_t value, uint16_t *updated);

#endif
