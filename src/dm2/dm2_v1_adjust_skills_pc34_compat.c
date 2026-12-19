/* DM2_ADJUST_SKILLS source transcription, separated from the disconnected
 * callback audit so the live combat runtime can link this implementation. */
#include "dm2_v1_adjust_skills_pc34_compat.h"
#include "dm2_v1_party.h"
#include <stdint.h>

enum {
    DM2_ADJUST_ABILITY_STRENGTH = DM2_ABILITY_STRENGTH,
    DM2_ADJUST_ABILITY_DEXTERITY = DM2_ABILITY_DEXTERITY,
    DM2_ADJUST_ABILITY_WIZARDRY = DM2_ABILITY_WIZARDRY,
    DM2_ADJUST_ABILITY_VITALITY = DM2_ABILITY_VITALITY,
    DM2_ADJUST_ABILITY_ANTIMAGIC = DM2_ABILITY_ANTIMAGIC,
    DM2_ADJUST_ABILITY_ANTIFIRE = DM2_ABILITY_ANTIFIRE
};

/* DM2_ADJUST_SKILLS — c_hero.cpp:1166 */
static int32_t dm2_v1_adjust_skills_variant(
    int hero_idx, int32_t skill_id, int32_t exp_gain,
    const DM2_V1_AdjustSkillsCallbacks *cb, void *ctx,
    int spx_v4)
{
    if (!cb || !cb->get_exp_scale || !cb->get_skill_lv ||
        !cb->add_skill_exp)
        return -1;

    /* time-window halving for combat (4..11) skill ids */
    if (skill_id >= 4 && skill_id <= 11) {
        if (!cb->get_gametick || !cb->get_exp_window_tick)
            return -1;
        int32_t tick = cb->get_gametick(ctx);
        int32_t window = cb->get_exp_window_tick(ctx);
        /* SKW_ADJUST_SKILLS explicitly compares both operands as UI32 here. */
        if ((uint32_t)tick - 150u > (uint32_t)window)
            exp_gain >>= 1;
    }
    if (exp_gain == 0)
        return 0;

    int16_t scale = cb->get_exp_scale(ctx);
    if (scale != 0)
        exp_gain *= scale;

    int group = (int)skill_id;
    if (group >= 4) {
        group -= 4;
        group >>= 2;
    }
    int16_t level_before = cb->get_skill_lv ? cb->get_skill_lv(ctx, hero_idx, group, 0) : 0;

    if (skill_id >= 4) {
        if (!cb->get_gametick || !cb->get_exp_window_tick)
            return -1;
        int32_t tick = cb->get_gametick(ctx);
        int32_t window = cb->get_exp_window_tick(ctx);
        int double_window = spx_v4 ? 25 : 40;
        if (tick - double_window < window)
            exp_gain *= 2;
    }

    if (exp_gain != 0 &&
        (!cb->random_bit || !cb->rand16 || !cb->get_max_hp ||
         !cb->set_max_hp || !cb->get_max_stamina ||
         !cb->set_max_stamina || !cb->add_ability_max ||
         !cb->mark_hero_dirty ||
         (spx_v4 && !cb->get_current_stamina) ||
         ((group == 2 || group == 3) &&
          (!cb->random_dir || !cb->get_max_mp || !cb->set_max_mp))))
        return -1;

    cb->add_skill_exp(ctx, hero_idx, (int)skill_id, exp_gain);
    if (skill_id >= 4)
        cb->add_skill_exp(ctx, hero_idx, group, exp_gain);

    int16_t level_after = cb->get_skill_lv ? cb->get_skill_lv(ctx, hero_idx, group, 0) : 0;

    for (int32_t pass = level_before; (uint16_t)pass < (uint16_t)level_after; pass++) {
        /* c_hero.cpp:1335-1348 calls DM2_RANDDIR twice for c==2/3 after every
         * level-up. Do not substitute a deterministic zero: without the
         * LCG owner, leave the source-owned stat mutation unavailable. */
        if ((group == 2 || group == 3) && !cb->random_dir)
            return -1;
        int rb0 = cb->random_bit ? cb->random_bit(ctx) : 0;
        int rb1 = cb->random_bit ? cb->random_bit(ctx) : 0;
        int8_t vit_delta = (int8_t)(rb1 + 1);
        int rb2 = cb->random_bit ? cb->random_bit(ctx) : 0;
        int32_t level_gain = (uint16_t)level_after;
        int32_t vit_gain = rb2;
        if (group != 2)
            vit_gain &= (uint8_t)level_gain;
        if (cb->add_ability_max)
            cb->add_ability_max(ctx, hero_idx, DM2_ADJUST_ABILITY_VITALITY,
                                (int16_t)vit_gain);

        int rb3 = cb->random_bit ? cb->random_bit(ctx) : 0;
        int16_t antifire_gain = (int16_t)(rb3 & ~(uint8_t)level_gain);
        if (cb->add_ability_max)
            cb->add_ability_max(ctx, hero_idx, DM2_ADJUST_ABILITY_ANTIFIRE,
                                antifire_gain);

        int32_t stamina_base = (uint16_t)(spx_v4
            ? cb->get_current_stamina(ctx, hero_idx)
            : cb->get_max_stamina(ctx, hero_idx));
        int32_t maxmp_gain = 0;
        int16_t maxhp, maxsta, maxmp;
        switch (group) {
        case 0: /* fighter */
            stamina_base >>= 4;
            level_gain *= 3;
            if (cb->add_ability_max) {
                cb->add_ability_max(ctx, hero_idx, DM2_ADJUST_ABILITY_STRENGTH,
                                    vit_delta);
                cb->add_ability_max(ctx, hero_idx, DM2_ADJUST_ABILITY_DEXTERITY,
                                    (int16_t)rb0);
            }
            break;
        case 1: /* ninja */
            stamina_base /= 21;
            level_gain *= 2;
            if (cb->add_ability_max) {
                cb->add_ability_max(ctx, hero_idx, DM2_ADJUST_ABILITY_STRENGTH,
                                    (int16_t)rb0);
                cb->add_ability_max(ctx, hero_idx, DM2_ADJUST_ABILITY_DEXTERITY,
                                    vit_delta);
            }
            break;
        case 2: /* priest */
            stamina_base /= 25;
            maxmp_gain = level_gain;
            level_gain += (level_gain + 1) >> 1;
            if (cb->add_ability_max)
                cb->add_ability_max(ctx, hero_idx, DM2_ADJUST_ABILITY_WIZARDRY,
                                    (int16_t)rb0);
            break;
        case 3: /* wizard */
            stamina_base >>= 5;
            maxmp_gain = level_gain + (level_gain >> 1);
            if (cb->add_ability_max)
                cb->add_ability_max(ctx, hero_idx, DM2_ADJUST_ABILITY_WIZARDRY,
                                    vit_delta);
            break;
        default:
            break;
        }
        if (group == 2 || group == 3) {
            maxmp = cb->get_max_mp ? cb->get_max_mp(ctx, hero_idx) : 0;
            int mp_jitter = cb->random_dir(ctx) & 3;
            int mp_jitter_cap = (uint16_t)level_after - 1;
            if (mp_jitter > mp_jitter_cap)
                mp_jitter = mp_jitter_cap;
            maxmp = (int16_t)(maxmp + maxmp_gain + mp_jitter);
            if (maxmp > 0x384)
                maxmp = 0x384;
            if (cb->set_max_mp)
                cb->set_max_mp(ctx, hero_idx, maxmp);
            {
                /* The original advances the LCG even when no local consumer
                 * happens to expose the antimagic-stat write. */
                int antimagic_jitter = cb->random_dir(ctx) & 3;
                if (cb->add_ability_max) {
                    cb->add_ability_max(ctx, hero_idx, DM2_ADJUST_ABILITY_ANTIMAGIC,
                                        (int16_t)antimagic_jitter);
                }
            }
        }

        uint16_t hp_random_max = (uint16_t)((level_gain >> 1) + 1);
        int32_t hp_gain = level_gain +
            cb->rand16(ctx, hp_random_max);
        maxhp = cb->get_max_hp ? cb->get_max_hp(ctx, hero_idx) : 0;
        maxhp = (int16_t)(maxhp + (int16_t)hp_gain);
        if (maxhp > 999)
            maxhp = 999;
        if (cb->set_max_hp)
            cb->set_max_hp(ctx, hero_idx, maxhp);

        maxsta = cb->get_max_stamina ? cb->get_max_stamina(ctx, hero_idx) : 0;
        uint16_t sta_random_max = (uint16_t)((stamina_base >> 1) + 1);
        int32_t sta_gain = stamina_base + cb->rand16(ctx, sta_random_max);
        maxsta = (int16_t)(maxsta + (int16_t)sta_gain);
        if (maxsta > 9999)
            maxsta = 9999;
        if (cb->set_max_stamina)
            cb->set_max_stamina(ctx, hero_idx, maxsta);

        if (cb->mark_hero_dirty)
            cb->mark_hero_dirty(ctx, hero_idx);
        if (cb->display_level_up_hint)
            cb->display_level_up_hint(ctx, hero_idx, group);
    }

    return level_after;
}

int32_t dm2_v1_adjust_skills(
    int hero_idx, int32_t skill_id, int32_t exp_gain,
    const DM2_V1_AdjustSkillsCallbacks *cb, void *ctx)
{
    return dm2_v1_adjust_skills_variant(
        hero_idx, skill_id, exp_gain, cb, ctx, 0);
}

int32_t dm2_v1_adjust_skills_spx_v4(
    int hero_idx, int32_t skill_id, int32_t exp_gain,
    const DM2_V1_AdjustSkillsCallbacks *cb, void *ctx)
{
    return dm2_v1_adjust_skills_variant(
        hero_idx, skill_id, exp_gain, cb, ctx, 1);
}
