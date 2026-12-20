#include "nexus_v1_magic_cast_event.h"
#include "nexus_v1_game.h"

Nexus_V1_MagicCastEventResult nexus_v1_magic_cast_event_prepare(
    const Nexus_V1_SaturnEvent *event, Nexus_V1_MagicComposer *composer,
    const uint8_t *rhifix, size_t rhifix_size, const uint8_t *row, size_t row_size,
    uint8_t fixed_level, int global_blocked, const uint8_t *random_values,
    size_t random_count, size_t *consumed, Nexus_V1_MagicSpellRecord *record,
    uint16_t *skill_value, Nexus_V1_MagicFeedback *feedback)
{
    Nexus_V1_MagicPrepareResult result;
    Nexus_V1_MagicRejectionReason reason;
    Nexus_V1_MagicCastEventResult outcome;
    if (!event || !composer || !rhifix || !row || row_size < 0x116u ||
        !consumed || !record || !skill_value || !feedback ||
        (random_count && !random_values)) return NEXUS_MAGIC_CAST_EVENT_INVALID;
    if (event->id != NEXUS_EV_DO_SPELL) return NEXUS_MAGIC_CAST_EVENT_IGNORED;
    result = nexus_v1_magic_spell_prepare_rng(composer, rhifix, rhifix_size,
        row, row_size, fixed_level, global_blocked, random_values, random_count,
        consumed, record, skill_value);
    switch (result) {
    case NEXUS_MAGIC_PREPARE_READY: return NEXUS_MAGIC_CAST_EVENT_READY;
    case NEXUS_MAGIC_PREPARE_NEEDS_ROLL: return NEXUS_MAGIC_CAST_EVENT_NEEDS_RANDOM;
    case NEXUS_MAGIC_PREPARE_UNKNOWN:
        reason = NEXUS_MAGIC_REJECT_UNKNOWN;
        outcome = NEXUS_MAGIC_CAST_EVENT_UNKNOWN;
        break;
    case NEXUS_MAGIC_PREPARE_SKILL_FAILED:
        /* 0602c6a6 calls the skill callback before clearing the composer.
         * The caller must apply rejection after that callback. */
        return NEXUS_MAGIC_CAST_EVENT_SKILL_FAILED;
    case NEXUS_MAGIC_PREPARE_BLOCKED:
        reason = NEXUS_MAGIC_REJECT_SKILL;
        outcome = NEXUS_MAGIC_CAST_EVENT_BLOCKED;
        break;
    default: return NEXUS_MAGIC_CAST_EVENT_INVALID;
    }
    nexus_v1_magic_spell_reject(composer, reason, feedback);
    return outcome;
}
