#include "nexus_v1_magic_row.h"
#include "nexus_v1_magic_surface.h"

#include <string.h>

static uint16_t row_word(const uint8_t *p)
{
    return (uint16_t)(((uint16_t)p[0] << 8) | p[1]);
}

static uint32_t row_long(const uint8_t *p)
{
    return ((uint32_t)p[0] << 24) | ((uint32_t)p[1] << 16) |
           ((uint32_t)p[2] << 8) | p[3];
}

static void row_put_long(uint8_t *p, uint32_t value)
{
    p[0] = (uint8_t)(value >> 24);
    p[1] = (uint8_t)(value >> 16);
    p[2] = (uint8_t)(value >> 8);
    p[3] = (uint8_t)value;
}

static Nexus_V1_MagicComposer row_composer(const uint8_t *row)
{
    Nexus_V1_MagicComposer composer;
    composer.cursor = row[0x3d];
    memcpy(composer.actions, row + 0x3e, 4);
    return composer;
}

static void row_put_composer(uint8_t *row, const Nexus_V1_MagicComposer *composer)
{
    row[0x3d] = composer->cursor;
    memcpy(row + 0x3e, composer->actions, 4);
}

Nexus_V1_MagicComposerResult nexus_v1_magic_composer_row_select(
    uint8_t *row, size_t row_size, unsigned selection, const uint8_t *dm, size_t dm_size,
    uint16_t mode_flags, int resource_bypass, int32_t *cost)
{
    Nexus_V1_MagicComposer composer;
    Nexus_V1_MagicComposerResult result;
    uint8_t saved[5];
    uint32_t attributes, raw;
    int32_t mana, charged = 0;
    if (!row || row_size < 0x131u || !cost) return NEXUS_MAGIC_COMPOSER_INVALID;
    raw = row_long(row + 0x10);
    mana = raw <= INT32_MAX ? (int32_t)raw : (int32_t)((int64_t)raw - INT64_C(0x100000000));
    attributes = row_long(row + 0x54);
    composer = row_composer(row);
    memcpy(saved, row + 0x12c, sizeof(saved));
    result = nexus_v1_magic_composer_select(&composer, selection, saved, dm, dm_size,
        mode_flags, row_word(row + 0x114), resource_bypass, &mana, &attributes, &charged);
    if (result == NEXUS_MAGIC_COMPOSER_INVALID) return result;
    row_put_composer(row, &composer);
    memcpy(row + 0x12c, saved, sizeof(saved));
    row_put_long(row + 0x10, (uint32_t)mana);
    row_put_long(row + 0x54, attributes);
    *cost = charged;
    return result;
}

Nexus_V1_MagicComposerResult nexus_v1_magic_composer_row_input(
    uint8_t *row, size_t row_size, const Nexus_V1_MagicRingInput *input,
    unsigned *selection, const uint8_t *dm, size_t dm_size,
    uint16_t mode_flags, int resource_bypass, int32_t *cost)
{
    unsigned slot;
    int resolved;
    if (!input || !selection) return NEXUS_MAGIC_COMPOSER_INVALID;
    switch (input->kind) {
    case NEXUS_MAGIC_RING_DIRECTION:
        resolved = nexus_v1_magic_direction_selection(input->directions, &slot);
        break;
    case NEXUS_MAGIC_RING_POINTER:
        resolved = nexus_v1_magic_ring_hit(input->x, input->y, &slot);
        break;
    default: return NEXUS_MAGIC_COMPOSER_INVALID;
    }
    if (!resolved) return NEXUS_MAGIC_COMPOSER_REJECTED;
    *selection = slot;
    return nexus_v1_magic_composer_row_select(row, row_size, slot, dm, dm_size,
        mode_flags, resource_bypass, cost);
}

int nexus_v1_magic_composer_row_submit(uint8_t *row, size_t row_size,
    Nexus_V1_SaturnEventQueue *queue, uint16_t previous_pad, uint16_t current_pad)
{
    Nexus_V1_MagicComposer composer;
    uint32_t attributes;
    int result;
    if (!row || row_size < 0x58u) return -1;
    composer = row_composer(row);
    attributes = row_long(row + 0x54);
    result = nexus_v1_magic_composer_submit(&composer, queue, previous_pad, current_pad, &attributes);
    if (result < 0) return result;
    row_put_composer(row, &composer);
    row_put_long(row + 0x54, attributes);
    return result;
}

Nexus_V1_MagicCastEventResult nexus_v1_magic_cast_row_prepare(
    const Nexus_V1_SaturnEvent *event, uint8_t *row, size_t row_size,
    const uint8_t *rhifix, size_t rhifix_size, uint8_t fixed_level,
    int global_blocked, const uint8_t *random_values, size_t random_count,
    size_t *consumed, Nexus_V1_MagicSpellRecord *record,
    uint16_t *skill_value, Nexus_V1_MagicFeedback *feedback)
{
    Nexus_V1_MagicComposer composer;
    Nexus_V1_MagicCastEventResult result;
    if (!row || row_size < 0x116u) return NEXUS_MAGIC_CAST_EVENT_INVALID;
    composer = row_composer(row);
    result = nexus_v1_magic_cast_event_prepare(event, &composer, rhifix, rhifix_size,
        row, row_size, fixed_level, global_blocked, random_values, random_count,
        consumed, record, skill_value, feedback);
    if (result == NEXUS_MAGIC_CAST_EVENT_UNKNOWN || result == NEXUS_MAGIC_CAST_EVENT_BLOCKED)
        row_put_composer(row, &composer);
    return result;
}

int nexus_v1_magic_cast_row_reject(uint8_t *row, size_t row_size,
    Nexus_V1_MagicRejectionReason reason, Nexus_V1_MagicFeedback *feedback)
{
    Nexus_V1_MagicComposer composer;
    if (!row || row_size < 0x42u) return 0;
    composer = row_composer(row);
    if (!nexus_v1_magic_spell_reject(&composer, reason, feedback)) return 0;
    row_put_composer(row, &composer);
    return 1;
}

int nexus_v1_magic_cast_row_finish(uint8_t *row, size_t row_size)
{
    if (!row || row_size < 0x43u) return 0;
    /* 0602ca80 calls the five-byte fill at 06041fb0. */
    memset(row + 0x3e, 0x80, 5);
    row[0x3d] = 0;
    return 1;
}
