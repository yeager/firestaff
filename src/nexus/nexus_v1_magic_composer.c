#include "nexus_v1_magic_composer.h"
#include <limits.h>

Nexus_V1_MagicComposerResult nexus_v1_magic_composer_append(
    Nexus_V1_MagicComposer *composer, unsigned action, int mana_applied)
{
    unsigned cursor;
    if (!composer || action >= 6 || (cursor = composer->cursor) >= 4)
        return NEXUS_MAGIC_COMPOSER_INVALID;
    if (!mana_applied) return NEXUS_MAGIC_COMPOSER_REJECTED;
    composer->actions[cursor] = (uint8_t)(0xda + cursor * 6 + action);
    if (cursor == 3) return NEXUS_MAGIC_COMPOSER_FULL;
    composer->cursor = (uint8_t)(cursor + 1);
    return NEXUS_MAGIC_COMPOSER_APPENDED;
}

static int signed_byte(uint8_t value)
{
    return value < 128 ? value : (int)value - 256;
}

Nexus_V1_MagicComposerResult nexus_v1_magic_composer_apply(
    Nexus_V1_MagicComposer *composer, unsigned action,
    const uint8_t *dm, size_t dm_size, uint16_t mode_flags,
    uint16_t row_condition, int resource_bypass, int32_t *mana,
    uint32_t *attributes, int32_t *cost)
{
    unsigned cursor, first;
    int amount;
    int64_t balance;
    if (!composer || !dm || dm_size < 0x36afcu || !mana || !attributes ||
        !cost || action >= 6 || (cursor = composer->cursor) >= 4)
        return NEXUS_MAGIC_COMPOSER_INVALID;
    /* 0602d144 indexes the signed retail cost table by cursor and action. */
    amount = signed_byte(dm[0x36ad8u + cursor * 6u + action]);
    if (cursor) {
        if (composer->actions[0] < 0xda || composer->actions[0] > 0xdf)
            return NEXUS_MAGIC_COMPOSER_INVALID;
        first = composer->actions[0] - 0xda;
        amount = amount * signed_byte(dm[(mode_flags & 1u ? 0x36af0u : 0x36af6u) + first]) / 8;
    }
    if (row_condition == 0x34u) {
        amount /= 2;
        if (!amount) amount = 1;
    }
    if (amount < 0) return NEXUS_MAGIC_COMPOSER_INVALID;
    /* 0602d1ec bypasses both writes when its global is set. */
    if (!resource_bypass) {
        balance = (int64_t)*mana - amount;
        if (balance < 0) return NEXUS_MAGIC_COMPOSER_REJECTED;
        if (balance > INT32_MAX) return NEXUS_MAGIC_COMPOSER_INVALID;
        *mana = (int32_t)balance;
        *attributes |= 0x0100012cu; /* retail literal at 0602d304 */
    }
    *cost = amount;
    return nexus_v1_magic_composer_append(composer, action, 1);
}
