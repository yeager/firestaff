#ifndef FIRESTAFF_DM2_V1_ADJUST_SKILLS_PC34_COMPAT_H
#define FIRESTAFF_DM2_V1_ADJUST_SKILLS_PC34_COMPAT_H

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/* SKW_ADJUST_SKILLS (SKWINDOS/c_hero.cpp:1166). The caller supplies the
 * source-owned clock, XP scale, hero, shared LCG and presentation effects. */
typedef struct {
    int32_t (*get_gametick)(void *ctx);
    int32_t (*get_exp_window_tick)(void *ctx); /* ddat.v1d26a4 */
    int16_t (*get_exp_scale)(void *ctx);       /* map w12 high nibble */
    int16_t (*get_skill_lv)(void *ctx, int hero_idx, int skill_group,
                            int with_bonus);
    int16_t (*get_skill_exp)(void *ctx, int hero_idx, int skill_id);
    void (*add_skill_exp)(void *ctx, int hero_idx, int skill_id,
                          int32_t amount);
    int (*random_bit)(void *ctx);
    int (*random_dir)(void *ctx);
    int16_t (*get_max_hp)(void *ctx, int hero_idx);
    void (*set_max_hp)(void *ctx, int hero_idx, int16_t value);
    int16_t (*get_max_stamina)(void *ctx, int hero_idx);
    void (*set_max_stamina)(void *ctx, int hero_idx, int16_t value);
    int16_t (*get_max_mp)(void *ctx, int hero_idx);
    void (*set_max_mp)(void *ctx, int hero_idx, int16_t value);
    void (*add_ability_max)(void *ctx, int hero_idx, int ability,
                            int16_t delta);
    void (*mark_hero_dirty)(void *ctx, int hero_idx);
    void (*display_level_up_hint)(void *ctx, int hero_idx, int skill_group);
    uint16_t (*rand16)(void *ctx, uint16_t max);
    int16_t (*get_current_stamina)(void *ctx, int hero_idx);
} DM2_V1_AdjustSkillsCallbacks;

int32_t dm2_v1_adjust_skills(
    int hero_idx, int32_t skill_id, int32_t exp_gain,
    const DM2_V1_AdjustSkillsCallbacks *cb, void *ctx);

int32_t dm2_v1_adjust_skills_spx_v4(
    int hero_idx, int32_t skill_id, int32_t exp_gain,
    const DM2_V1_AdjustSkillsCallbacks *cb, void *ctx);

#ifdef __cplusplus
}
#endif

#endif
