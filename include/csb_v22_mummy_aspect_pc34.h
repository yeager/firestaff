#ifndef FIRESTAFF_CSB_V22_MUMMY_ASPECT_PC34_H
#define FIRESTAFF_CSB_V22_MUMMY_ASPECT_PC34_H

#include "csb_v22_fmtowns_mummy_material.h"
#include "csb_v22_scene_things_pc34.h"

/* Select an original F31 mummy front/side/back/attack bitmap from a resolved
 * current-map group, with optional horizontal mirroring. */
int csb_v22_mummy_aspect_for_group_pc34(
    const CSB_V22_SceneThing *group, int party_direction,
    int creature_index, CSB_V22_F31_MummyAspect *out_aspect,
    int *out_mirror);

/* Select original F31 Rockpile front/attack image from live C04 aspects. */
int csb_v22_rockpile_aspect_for_group_pc34(
    const CSB_V22_SceneThing *group, int creature_index,
    CSB_V22_F31_RockpileAspect *out_aspect, int *out_mirror);

int csb_v22_screamer_aspect_for_group_pc34(
    const CSB_V22_SceneThing *group, int creature_index,
    CSB_V22_F31_ScreamerAspect *out_aspect, int *out_mirror);

int csb_v22_ghost_aspect_for_group_pc34(
    const CSB_V22_SceneThing *group, int creature_index,
    CSB_V22_F31_GhostAspect *out_aspect, int *out_mirror);

int csb_v22_skeleton_aspect_for_group_pc34(
    const CSB_V22_SceneThing *group, int party_direction,
    int creature_index, CSB_V22_F31_SkeletonAspect *out_aspect,
    int *out_mirror);

int csb_v22_stone_golem_aspect_for_group_pc34(
    const CSB_V22_SceneThing *group, int party_direction,
    int creature_index, CSB_V22_F31_StoneGolemAspect *out_aspect,
    int *out_mirror);

int csb_v22_black_flame_aspect_for_group_pc34(
    const CSB_V22_SceneThing *group, int creature_index,
    CSB_V22_F31_BlackFlameAspect *out_aspect, int *out_mirror);

int csb_v22_couatl_aspect_for_group_pc34(
    const CSB_V22_SceneThing *group, int party_direction,
    int creature_index, CSB_V22_F31_CouatlAspect *out_aspect,
    int *out_mirror);

int csb_v22_vexirk_aspect_for_group_pc34(
    const CSB_V22_SceneThing *group, int party_direction,
    int creature_index, CSB_V22_F31_VexirkAspect *out_aspect,
    int *out_mirror);

int csb_v22_magenta_worm_aspect_for_group_pc34(
    const CSB_V22_SceneThing *group, int party_direction,
    int creature_index, CSB_V22_F31_MagentaWormAspect *out_aspect,
    int *out_mirror);

int csb_v22_trolin_aspect_for_group_pc34(
    const CSB_V22_SceneThing *group, int party_direction,
    int creature_index, CSB_V22_F31_TrolinAspect *out_aspect,
    int *out_mirror);

int csb_v22_giant_wasp_aspect_for_group_pc34(
    const CSB_V22_SceneThing *group, int party_direction,
    int creature_index, CSB_V22_F31_GiantWaspAspect *out_aspect,
    int *out_mirror);

int csb_v22_animated_armour_aspect_for_group_pc34(
    const CSB_V22_SceneThing *group, int party_direction,
    int creature_index, CSB_V22_F31_AnimatedArmourAspect *out_aspect,
    int *out_mirror);

int csb_v22_water_elemental_aspect_for_group_pc34(
    const CSB_V22_SceneThing *group, int creature_index,
    CSB_V22_F31_WaterElementalAspect *out_aspect, int *out_mirror);

int csb_v22_oitu_aspect_for_group_pc34(
    const CSB_V22_SceneThing *group, int party_direction,
    int creature_index, CSB_V22_F31_OituAspect *out_aspect,
    int *out_mirror);

int csb_v22_demon_aspect_for_group_pc34(
    const CSB_V22_SceneThing *group, int party_direction,
    int creature_index, CSB_V22_F31_DemonAspect *out_aspect,
    int *out_mirror);

int csb_v22_lord_chaos_aspect_for_group_pc34(
    const CSB_V22_SceneThing *group, int party_direction,
    int creature_index, CSB_V22_F31_LordChaosAspect *out_aspect,
    int *out_mirror);

int csb_v22_red_dragon_aspect_for_group_pc34(
    const CSB_V22_SceneThing *group, int party_direction,
    int creature_index, CSB_V22_F31_RedDragonAspect *out_aspect,
    int *out_mirror);

int csb_v22_grey_lord_aspect_for_group_pc34(
    const CSB_V22_SceneThing *group, int creature_index,
    CSB_V22_F31_GreyLordAspect *out_aspect, int *out_mirror);

int csb_v22_giant_scorpion_aspect_for_group_pc34(
    const CSB_V22_SceneThing *group, int party_direction,
    int creature_index, CSB_V22_F31_GiantScorpionAspect *out_aspect,
    int *out_mirror);

int csb_v22_swamp_slime_aspect_for_group_pc34(
    const CSB_V22_SceneThing *group, int creature_index,
    CSB_V22_F31_SwampSlimeAspect *out_aspect, int *out_mirror);

int csb_v22_giggler_aspect_for_group_pc34(
    const CSB_V22_SceneThing *group, int party_direction,
    int creature_index, CSB_V22_F31_GigglerAspect *out_aspect,
    int *out_mirror);

int csb_v22_wizard_eye_aspect_for_group_pc34(
    const CSB_V22_SceneThing *group, int creature_index,
    CSB_V22_F31_WizardEyeAspect *out_aspect, int *out_mirror);

int csb_v22_pain_rat_aspect_for_group_pc34(
    const CSB_V22_SceneThing *group, int party_direction,
    int creature_index, CSB_V22_F31_PainRatAspect *out_aspect,
    int *out_mirror);

#endif
