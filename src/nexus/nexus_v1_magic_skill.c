#include "nexus_v1_magic_composer.h"
#include <string.h>

Nexus_V1_MagicSkillResult nexus_v1_magic_spell_skill_check(
    const Nexus_V1_MagicComposer *composer, const Nexus_V1_MagicSpellRecord *record,
    int skill, uint8_t aptitude, const uint8_t *rolls, size_t roll_count,
    size_t *rolls_used)
{
    unsigned required, threshold;
    size_t needed, i;
    if (!composer || !record || !rolls_used || (roll_count && !rolls) ||
        skill < 0 || record->index >= 25 || record->header[0] != 0x80 ||
        composer->actions[0] < 0xda || composer->actions[0] > 0xdf ||
        memcmp(record->header + 1, composer->actions + 1, 3) != 0)
        return NEXUS_MAGIC_SKILL_INVALID;
    *rolls_used = 0;
    /* 0602c5f0 adds the selected power to the record's requirement.
     * 0602c64a skips the first difference unit before rolling. */
    required = (unsigned)(composer->actions[0] - 0xda + 1) + record->header[4];
    if ((unsigned)skill >= required) return NEXUS_MAGIC_SKILL_PASSED;
    needed = required - (unsigned)skill - 1u;
    /* 0602c66c..0602c69c compares the low seven RNG bits with this cap. */
    threshold = (unsigned)aptitude + 15u;
    if (threshold > 115u) threshold = 115u;
    for (i = 0; i < needed; ++i) {
        if (i == roll_count) return NEXUS_MAGIC_SKILL_NEEDS_ROLL;
        *rolls_used = i + 1;
        if ((rolls[i] & 0x7fu) > threshold) return NEXUS_MAGIC_SKILL_FAILED;
    }
    return NEXUS_MAGIC_SKILL_PASSED;
}
