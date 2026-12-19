#include "nexus_v1_magic_composer.h"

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
