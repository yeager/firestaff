#include "nexus_v1_magic_skill.h"
#include <limits.h>
#include <string.h>

static unsigned skill_be16(const uint8_t *p)
{
    return ((unsigned)p[0] << 8) | p[1];
}

static int64_t skill_signed_be32(const uint8_t *p)
{
    uint32_t n = ((uint32_t)p[0] << 24) | ((uint32_t)p[1] << 16) |
                 ((uint32_t)p[2] << 8) | p[3];
    return n >= UINT32_C(0x80000000) ? (int64_t)n - INT64_C(0x100000000) : n;
}

static int64_t skill_entry(const uint8_t *row, unsigned index)
{
    const uint8_t *p = row + 0x70u + index * 8u;
    return skill_signed_be32(p + 4) + skill_be16(p);
}

int nexus_v1_magic_skill_level_from_row(const Nexus_V1_MagicSpellRecord *record,
    const uint8_t *row, size_t row_size, uint8_t fixed_level)
{
    unsigned index, equipment, bonus = 0;
    int level = 1;
    int64_t xp;
    if (!record || record->index >= 25 || record->header[0] != 0x80 ||
        !row || row_size < 0x116u || (index = record->header[5]) >= 20u)
        return -1;
    if (fixed_level) return 1;
    /* 06039f76 combines the subskill and its parent for indices 4..19.
     * The unflagged spell index includes both 16-bit practice and 32-bit XP. */
    xp = skill_entry(row, index);
    if (xp < INT_MIN || xp > INT_MAX) return -1;
    if (index >= 4u) {
        int64_t sum = xp + skill_entry(row, (index - 4u) >> 2);
        if (sum < INT_MIN || sum > INT_MAX) return -1;
        xp = sum / 2;
    }
    while (xp >= 500) {
        ++level;
        xp /= 2;
    }
    equipment = skill_be16(row + 0x110u);
    /* Equipment comparisons in 06039f76 for unflagged indices. */
    switch (index) {
    case 2: bonus = equipment == 0xa5u; break;
    case 3: bonus = equipment == 0xa2u; break;
    case 13: bonus = equipment == 0xa2u || skill_be16(row + 0x114u) == 0x33u; break;
    case 14: bonus = equipment == 0xa4u; break;
    case 15: bonus = equipment == 0xa3u; break;
    default: break;
    }
    return level + (int)bonus;
}

static uint32_t skill_be32(const uint8_t *p)
{
    return ((uint32_t)p[0] << 24) | ((uint32_t)p[1] << 16) |
           ((uint32_t)p[2] << 8) | p[3];
}

static void skill_put16(uint8_t *p, uint16_t value)
{
    p[0] = (uint8_t)(value >> 8);
    p[1] = (uint8_t)value;
}

static void skill_put32(uint8_t *p, uint32_t value)
{
    p[0] = (uint8_t)(value >> 24);
    p[1] = (uint8_t)(value >> 16);
    p[2] = (uint8_t)(value >> 8);
    p[3] = (uint8_t)value;
}

int nexus_v1_magic_skill_award_base(const Nexus_V1_MagicSpellRecord *record,
    uint8_t *row, size_t row_size, uint8_t multiplier, uint16_t skill_value)
{
    unsigned index, parent, practice, increment;
    uint32_t amount;
    uint8_t *entry;
    if (!record || record->index >= 25 || record->header[0] != 0x80 ||
        !row || row_size < 0x116u || (index = record->header[5]) >= 20u)
        return 0;
    if (!skill_value) return 1;
    amount = (uint32_t)skill_value * ((unsigned)multiplier + 1u);
    entry = row + 0x70u + index * 8u;
    skill_put32(entry + 4, skill_be32(entry + 4) + amount);
    practice = skill_be16(entry);
    if (practice < 32000u) {
        increment = amount >> 3;
        if (increment < 1u) increment = 1u;
        if (increment > 100u) increment = 100u;
        skill_put16(entry, (uint16_t)(practice + increment));
    }
    if (index >= 4u) {
        parent = (index - 4u) >> 2;
        entry = row + 0x70u + parent * 8u;
        skill_put32(entry + 4, skill_be32(entry + 4) + amount);
    }
    return 1;
}

static int award_parent_level(const uint8_t *row, unsigned parent, uint8_t fixed_level)
{
    const uint8_t *entry = row + 0x70u + parent * 8u;
    uint32_t sum = skill_be32(entry + 4) + skill_be16(entry);
    int64_t xp = sum <= INT32_MAX ? (int64_t)sum : (int64_t)sum - INT64_C(0x100000000);
    int level = 1;
    if (fixed_level) return level;
    while (xp >= 500) {
        ++level;
        xp /= 2;
    }
    return level;
}

int nexus_v1_magic_skill_award_levels(const Nexus_V1_MagicSpellRecord *record,
    uint8_t *row, size_t row_size, uint8_t multiplier, uint16_t skill_value,
    uint8_t fixed_level, Nexus_V1_MagicAwardLevels *levels)
{
    unsigned index, parent;
    Nexus_V1_MagicAwardLevels result;
    if (!record || record->index >= 25 || record->header[0] != 0x80 ||
        !row || row_size < 0x116u || !levels || (index = record->header[5]) >= 20u)
        return 0;
    /* 0603a0f2 sets 0xc000 on the parent index. This includes practice
     * and suppresses equipment bonuses in 06039f76. */
    parent = index < 4u ? index : (index - 4u) >> 2;
    result.previous_level = award_parent_level(row, parent, fixed_level);
    if (!nexus_v1_magic_skill_award_base(record, row, row_size, multiplier, skill_value))
        return 0;
    result.current_level = award_parent_level(row, parent, fixed_level);
    *levels = result;
    return 1;
}

static uint32_t award_random(uint32_t *state)
{
    /* 06027fe6, 06028006 and 06027fce advance the same state. */
    *state = *state * UINT32_C(0xbb40e62d) + 11u;
    return *state >> 8;
}

static int award_casting_level_up(uint8_t *row, size_t row_size,
    const Nexus_V1_MagicAwardLevels *levels, uint32_t *random_state,
    uint32_t random_bias, int priest)
{
    uint8_t next[0x70];
    uint32_t state, health, stamina, mana, level, gain, health_gain, extra;
    unsigned bit0, bit1, bit2, bit3, draw;
    if (!row || row_size < sizeof(next) || !levels || !random_state ||
        levels->previous_level < 1 || levels->current_level <= levels->previous_level ||
        levels->current_level > 24) return 0;
    health = skill_be32(row + 0x0c);
    stamina = skill_be32(row + 0x14);
    mana = skill_be32(row + 0x04);
    if (health > 9999u || stamina > 900u || mana > 999u) return 0;
    memcpy(next, row, sizeof(next));
    state = *random_state;
    level = (uint32_t)levels->current_level;
    bit0 = (award_random(&state) + random_bias) & 1u;
    bit1 = (award_random(&state) + random_bias) & 1u;
    bit2 = (award_random(&state) + random_bias) & 1u;
    bit3 = (award_random(&state) + random_bias) & 1u;
    next[0x66] = (uint8_t)(next[0x66] + (priest ? bit2 : (bit2 & level)));
    next[0x6c] = (uint8_t)(next[0x6c] + (bit3 & ~level));
    next[0x63] = (uint8_t)(next[0x63] + (priest ? bit0 : bit1 + 1u));
    stamina += level + (priest ? 0u : level / 2u);
    draw = award_random(&state) & 3u;
    extra = level - 1u;
    if (draw < extra) extra = award_random(&state) & 3u;
    stamina += extra;
    if (stamina > 900u) stamina = 900u;
    skill_put32(next + 0x14, stamina);
    next[0x69] = (uint8_t)(next[0x69] + award_random(&state) % 3u);
    gain = level + (priest ? (level + 1u) / 2u : 0u);
    mana += gain + award_random(&state) % (gain / 2u + 1u);
    if (mana > 999u) mana = 999u;
    skill_put32(next + 0x04, mana);
    health_gain = health / (priest ? 25u : 32u);
    health += health_gain + award_random(&state) % (health_gain / 2u + 1u);
    if (health > 9999u) health = 9999u;
    skill_put32(next + 0x0c, health);
    next[0x33] = 0x7f;
    skill_put32(next + 0x54, skill_be32(next + 0x54) | 0x100u);
    memcpy(row, next, sizeof(next));
    *random_state = state;
    return 1;
}

int nexus_v1_magic_priest_level_up(uint8_t *row, size_t row_size,
    const Nexus_V1_MagicAwardLevels *levels, uint32_t *random_state,
    uint32_t random_bias)
{
    return award_casting_level_up(row, row_size, levels, random_state, random_bias, 1);
}

int nexus_v1_magic_wizard_level_up(uint8_t *row, size_t row_size,
    const Nexus_V1_MagicAwardLevels *levels, uint32_t *random_state,
    uint32_t random_bias)
{
    return award_casting_level_up(row, row_size, levels, random_state, random_bias, 0);
}

int nexus_v1_magic_spell_award(uint8_t *row, size_t row_size,
    const Nexus_V1_MagicSpellRecord *record, uint8_t multiplier,
    uint16_t skill_value, uint8_t fixed_level, uint32_t *random_state,
    uint32_t random_bias, Nexus_V1_MagicAwardLevels *levels)
{
    uint8_t next[0x116];
    uint32_t state;
    Nexus_V1_MagicAwardLevels result;
    unsigned index, parent;
    if (!row || row_size < sizeof(next) || !record || !random_state || !levels)
        return 0;
    memcpy(next, row, sizeof(next));
    state = *random_state;
    if (!nexus_v1_magic_skill_award_levels(record, next, sizeof(next), multiplier,
            skill_value, fixed_level, &result)) return 0;
    index = record->header[5];
    parent = index < 4u ? index : (index - 4u) >> 2;
    if (result.current_level > result.previous_level) {
        int applied;
        if (parent == 2u)
            applied = nexus_v1_magic_priest_level_up(next, sizeof(next), &result, &state, random_bias);
        else if (parent == 3u)
            applied = nexus_v1_magic_wizard_level_up(next, sizeof(next), &result, &state, random_bias);
        else return 0;
        if (!applied) return 0;
    }
    memcpy(row, next, sizeof(next));
    *random_state = state;
    *levels = result;
    return 1;
}

int nexus_v1_magic_spell_skill_value(const Nexus_V1_MagicComposer *composer,
    const Nexus_V1_MagicSpellRecord *record, uint32_t random_value, uint16_t *value)
{
    uint32_t power, requirement, combined;
    if (!composer || !record || !value || record->index >= 25 ||
        record->header[0] != 0x80 || composer->actions[0] < 0xda ||
        composer->actions[0] > 0xdf ||
        memcmp(record->header + 1, composer->actions + 1, 3) != 0)
        return 0;
    power = (uint32_t)(composer->actions[0] - 0xda + 1);
    requirement = record->header[4];
    combined = power + requirement;
    /* 0602c60e..0602c634 stores the low word of this expression. */
    *value = (uint16_t)((random_value & 7u) + combined * 16u +
                        (power - 1u) * requirement * 8u + combined * combined);
    return 1;
}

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
     * The loop at 0602c6b8 rolls once per missing skill level. */
    required = (unsigned)(composer->actions[0] - 0xda + 1) + record->header[4];
    if ((unsigned)skill >= required) return NEXUS_MAGIC_SKILL_PASSED;
    needed = required - (unsigned)skill;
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

Nexus_V1_MagicPrepareResult nexus_v1_magic_spell_prepare(
    const Nexus_V1_MagicComposer *composer, const uint8_t *rhifix, size_t rhifix_size,
    const uint8_t *row, size_t row_size, uint8_t fixed_level, int global_blocked,
    const uint8_t *rolls, size_t roll_count, size_t *rolls_used,
    Nexus_V1_MagicSpellRecord *record)
{
    Nexus_V1_MagicSpellRecord found;
    Nexus_V1_MagicSkillResult result;
    int skill;
    if (!composer || !rhifix || !row || row_size < 0x116u ||
        !rolls_used || !record || (roll_count && !rolls))
        return NEXUS_MAGIC_PREPARE_INVALID;
    *rolls_used = 0;
    if (!nexus_v1_magic_spell_record(composer, rhifix, rhifix_size, &found))
        return NEXUS_MAGIC_PREPARE_UNKNOWN;
    skill = nexus_v1_magic_skill_level_from_row(&found, row, row_size, fixed_level);
    if (skill < 0) return NEXUS_MAGIC_PREPARE_INVALID;
    result = nexus_v1_magic_spell_skill_check(composer, &found, skill, row[0x64],
                                               rolls, roll_count, rolls_used);
    if (result == NEXUS_MAGIC_SKILL_NEEDS_ROLL) return NEXUS_MAGIC_PREPARE_NEEDS_ROLL;
    if (result == NEXUS_MAGIC_SKILL_FAILED) return NEXUS_MAGIC_PREPARE_SKILL_FAILED;
    if (result != NEXUS_MAGIC_SKILL_PASSED) return NEXUS_MAGIC_PREPARE_INVALID;
    /* 0602c6c6 checks the global at 06079b4c after the skill rolls. */
    if (global_blocked) return NEXUS_MAGIC_PREPARE_BLOCKED;
    *record = found;
    return NEXUS_MAGIC_PREPARE_READY;
}

Nexus_V1_MagicPrepareResult nexus_v1_magic_spell_prepare_rng(
    const Nexus_V1_MagicComposer *composer, const uint8_t *rhifix, size_t rhifix_size,
    const uint8_t *row, size_t row_size, uint8_t fixed_level, int global_blocked,
    const uint8_t *random_values, size_t random_count, size_t *consumed,
    Nexus_V1_MagicSpellRecord *record, uint16_t *skill_value)
{
    Nexus_V1_MagicSpellRecord found, prepared;
    Nexus_V1_MagicPrepareResult result;
    size_t checks = 0;
    uint16_t value;
    if (!composer || !rhifix || !row || row_size < 0x116u ||
        !consumed || !record || !skill_value || (random_count && !random_values))
        return NEXUS_MAGIC_PREPARE_INVALID;
    *consumed = 0;
    if (!nexus_v1_magic_spell_record(composer, rhifix, rhifix_size, &found))
        return NEXUS_MAGIC_PREPARE_UNKNOWN;
    if (!random_count) return NEXUS_MAGIC_PREPARE_NEEDS_ROLL;
    if (!nexus_v1_magic_spell_skill_value(composer, &found, random_values[0], &value))
        return NEXUS_MAGIC_PREPARE_INVALID;
    result = nexus_v1_magic_spell_prepare(composer, rhifix, rhifix_size, row, row_size,
        fixed_level, global_blocked, random_values + 1, random_count - 1, &checks, &prepared);
    *consumed = 1 + checks;
    if (result == NEXUS_MAGIC_PREPARE_READY) {
        *record = prepared;
        *skill_value = value;
    } else if (result == NEXUS_MAGIC_PREPARE_SKILL_FAILED) {
        /* 0602c65a shifts the score by the missing skill levels before
         * 0602c6a6 awards it on a failed check. */
        int skill = nexus_v1_magic_skill_level_from_row(&found, row, row_size, fixed_level);
        unsigned required = (unsigned)(composer->actions[0] - 0xda + 1) + found.header[4];
        unsigned missing;
        if (skill < 0 || (unsigned)skill >= required) return NEXUS_MAGIC_PREPARE_INVALID;
        missing = required - (unsigned)skill;
        *record = found;
        *skill_value = missing >= 16u ? 0 : (uint16_t)(value >> missing);
    }
    return result;
}
