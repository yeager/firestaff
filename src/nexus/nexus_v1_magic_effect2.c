#include "nexus_v1_magic_composer.h"

#include <string.h>

int nexus_v1_magic_spell_effect2_amount(
    const Nexus_V1_MagicComposer *composer, const Nexus_V1_MagicSpellRecord *record,
    int skill, uint16_t *amount)
{
    int64_t effective_skill, value;
    unsigned power;
    if (!composer || !record || !amount || skill < 0 ||
        record->index >= 25 || record->header[0] != 0x80 ||
        (record->header[9] & 15u) != 2 || composer->actions[0] < 0xda ||
        composer->actions[0] > 0xdf ||
        memcmp(record->header + 1, composer->actions + 1, 3) != 0)
        return 0;
    power = (unsigned)(composer->actions[0] - 0xda) + 1u;
    /* 0602c82e doubles the skill for effect 3. The clamp at 06027fb0
     * bounds the result between 0x15 and 0xff. */
    effective_skill = (int64_t)skill * (record->header[6] == 3 ? 2 : 1);
    value = (effective_skill * 2 + 4) * (power + 2u);
    if (value < 0x15) value = 0x15;
    if (value > 0xff) value = 0xff;
    *amount = (uint16_t)value;
    return 1;
}
