#include "dm2_v1_wound_source.h"

#include <string.h>

static int16_t source_adjust(int16_t damage, int16_t ability)
{
    int16_t factor = (int16_t)(170 - ability);
    if (factor < 16) return (int16_t)(damage / 8);
    return (int16_t)(((uint32_t)(uint16_t)damage * (uint16_t)factor) >> 7);
}

int dm2_v1_wound_source_resolve(const DM2_V1_Hero *hero, int16_t damage,
    uint16_t body_mask, int16_t damage_type, int sleeping,
    const DM2_V1_WoundSourceOps *ops, DM2_V1_WoundSourceResult *result)
{
    unsigned mask = body_mask;
    unsigned type = (uint16_t)damage_type & 0x7fffu;
    int used_hand_defense = ((uint16_t)damage_type & 0x8000u) != 0;
    unsigned defense = 0;
    int count = 0, hand_defense = 0;
    if (!result) return 0;
    memset(result, 0, sizeof(*result));
    if (!hero || damage <= 0 || !ops || !ops->defense || !ops->skill ||
        !ops->ability || !ops->random || !ops->random16 || !ops->random_dir)
        return 0;
    if (type) {
        for (int slot = 0; slot < 6; ++slot) {
            if (!(mask & (1u << slot))) continue;
            defense = (uint16_t)(defense + ops->defense(ops->context, slot,
                                                       type == 4));
            ++count;
        }
        if (count) defense /= (unsigned)count;
        for (int hand = 0; hand < 2; ++hand)
            if (hero->handcmd[hand] == 1) hand_defense += hero->handdefenseclass[hand];
        if (hand_defense &&
            ops->skill(ops->context, 7) + hand_defense / 8 >
                (int)(ops->random(ops->context) & 15u)) {
            if (used_hand_defense) {
                damage = (int16_t)(damage - hand_defense);
                if (damage <= 0) return 1;
            }
            defense = (uint16_t)(defense + hand_defense / 4);
        }
        /* The DOS switch subtracts one from damage_type before dispatch. */
        switch ((uint16_t)(type - 1)) {
        case 0:
            damage = source_adjust(damage, ops->ability(ops->context, DM2_ABILITY_ANTIFIRE));
            if (hero->ench_aura == 0) damage = (int16_t)(damage - hero->ench_power);
            if (damage <= 0) return 1;
            damage = (int16_t)(((int32_t)damage * (130 - (int)defense)) >> 6);
            break;
        case 1:
        case 7:
            defense = (defense >> 1) + ops->skill(ops->context, 1);
            /* Fall through to the normal defense multiplier. */
            damage = (int16_t)(((int32_t)damage * (130 - (int)defense)) >> 6);
            break;
        case 4:
            damage = source_adjust(damage, ops->ability(ops->context, DM2_ABILITY_ANTIMAGIC));
            if (hero->ench_aura == 1) damage = (int16_t)(damage - hero->ench_power);
            break;
        case 5: {
            int factor = 115 - ops->ability(ops->context, DM2_ABILITY_WIZARDRY);
            if (factor <= 0) return 1;
            damage = (int16_t)(((uint32_t)(uint16_t)damage * (unsigned)factor) >> 6);
            break;
        }
        default:
            if (damage <= 0) return 1;
            damage = (int16_t)(((int32_t)damage * (130 - (int)defense)) >> 6);
            break;
        }
        if (damage <= 0) return 1;
        int16_t roll = (int16_t)((ops->random(ops->context) & 127u) + 10u);
        int16_t vitality = ops->ability(ops->context, DM2_ABILITY_VITALITY);
        int16_t threshold = source_adjust(roll, vitality);
        if (damage > threshold && threshold > 0) {
            do {
                result->injury_mask |= (uint8_t)((1u << (ops->random(ops->context) & 7u)) & mask);
                threshold = (int16_t)(threshold * 2);
            } while (threshold > 0 && damage > threshold);
        }
        result->wake = sleeping != 0;
    }
    result->damage = damage;
    return 1;
}
