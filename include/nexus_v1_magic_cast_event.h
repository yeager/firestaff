#ifndef NEXUS_V1_MAGIC_CAST_EVENT_H
#define NEXUS_V1_MAGIC_CAST_EVENT_H

#include "nexus_v1_magic_feedback.h"
#include "nexus_v1_magic_skill.h"

typedef enum {
    NEXUS_MAGIC_CAST_EVENT_INVALID = -1,
    NEXUS_MAGIC_CAST_EVENT_IGNORED = 0,
    NEXUS_MAGIC_CAST_EVENT_NEEDS_RANDOM = 1,
    NEXUS_MAGIC_CAST_EVENT_UNKNOWN = 2,
    NEXUS_MAGIC_CAST_EVENT_SKILL_FAILED = 3,
    NEXUS_MAGIC_CAST_EVENT_BLOCKED = 4,
    NEXUS_MAGIC_CAST_EVENT_READY = 5
} Nexus_V1_MagicCastEventResult;

/* Prepare a dequeued EV_DO_SPELL for the selected champion. Rejections
 * for unknown and blocked casts clear the composer and publish feedback.
 * SKILL_FAILED publishes the record and skill value and leaves the
 * composer intact so the caller can run the required skill callback before
 * invoking spell_reject with SKILL.
 * READY publishes the record and skill value for the effect handler.
 * The caller owns RNG, skill callbacks, effect execution and successful
 * cleanup. Other events and incomplete preparations leave the composer
 * and outputs unchanged. */
Nexus_V1_MagicCastEventResult nexus_v1_magic_cast_event_prepare(
    const Nexus_V1_SaturnEvent *event, Nexus_V1_MagicComposer *composer,
    const uint8_t *rhifix, size_t rhifix_size, const uint8_t *row, size_t row_size,
    uint8_t fixed_level, int global_blocked, const uint8_t *random_values,
    size_t random_count, size_t *consumed, Nexus_V1_MagicSpellRecord *record,
    uint16_t *skill_value, Nexus_V1_MagicFeedback *feedback);

#endif
