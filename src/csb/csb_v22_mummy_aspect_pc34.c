#include "csb_v22_mummy_aspect_pc34.h"

#include "csb_v1_fmtowns_f0115_aspect.h"

int csb_v22_mummy_aspect_for_group_pc34(
    const CSB_V22_SceneThing *group, int party_direction,
    int creature_index, CSB_V22_F31_MummyAspect *out_aspect,
    int *out_mirror)
{
    CSB_V1_FmtownsF0115AspectPlan plan;
    int creature_direction;
    if (!group || !out_aspect || !out_mirror || group->type != 4 ||
        group->creature_type != 10 || !group->active_group_resolved ||
        group->creature_count < 1 || group->creature_count > 4 ||
        creature_index < 0 || creature_index >= group->creature_count ||
        party_direction < 0 || party_direction > 3) return 0;
    /* ReDMCSB DEFS.H M050:1369 packs four directions in two-bit fields.
     * DUNGEON.C G0243 MEDIA720:693 gives mummy GraphicInfo 0x11B8;
     * DUNVIEW.C F0115:5319-5394 chooses side/back/attack/flip. */
    creature_direction =
        (group->active_directions >> (creature_index * 2)) & 3;
    plan = csb_v1_fmtowns_f0115_aspect_plan(
        0x11B8, party_direction, creature_direction,
        group->active_aspects[creature_index]);
    if (plan.bitmap_offset < 0 || plan.bitmap_offset > 3) return 0;
    *out_aspect = (CSB_V22_F31_MummyAspect)plan.bitmap_offset;
    *out_mirror = plan.mirror != 0;
    return 1;
}

int csb_v22_rockpile_aspect_for_group_pc34(
    const CSB_V22_SceneThing *group, int creature_index,
    CSB_V22_F31_RockpileAspect *out_aspect, int *out_mirror)
{
    CSB_V1_FmtownsF0115AspectPlan plan;
    int direction;
    if (!group || !out_aspect || !out_mirror || group->type != 4 ||
        group->creature_type != 7 || !group->active_group_resolved ||
        group->creature_count < 1 || group->creature_count > 4 ||
        creature_index < 0 || creature_index >= group->creature_count)
        return 0;
    direction = (group->active_directions >> (creature_index * 2)) & 3;
    /* ReDMCSB DUNGEON.C G0243 MEDIA720:688 has Rockpile GraphicInfo
     * 0x0220 (attack, no side/back). F0115:5319-5394 chooses its image.
     * F0115:5466 flips the attack independently of the front flip flag. */
    plan = csb_v1_fmtowns_f0115_aspect_plan(
        0x0220, direction, direction,
        group->active_aspects[creature_index]);
    if (plan.bitmap_offset < 0 || plan.bitmap_offset > 1)
        return 0;
    *out_aspect = (CSB_V22_F31_RockpileAspect)plan.bitmap_offset;
    *out_mirror = plan.mirror != 0;
    return 1;
}

int csb_v22_screamer_aspect_for_group_pc34(
    const CSB_V22_SceneThing *group, int creature_index,
    CSB_V22_F31_ScreamerAspect *out_aspect, int *out_mirror)
{
    CSB_V1_FmtownsF0115AspectPlan plan;
    int direction;
    if (!group || !out_aspect || !out_mirror || group->type != 4 ||
        group->creature_type != 6 || !group->active_group_resolved ||
        group->creature_count < 1 || group->creature_count > 4 ||
        creature_index < 0 || creature_index >= group->creature_count)
        return 0;
    direction = (group->active_directions >> (creature_index * 2)) & 3;
    /* ReDMCSB DUNGEON.C G0243:685 gives Screamer GraphicInfo 0x0020;
     * DUNVIEW.C F0115:5319-5394 selects its front/attack aspect.
     * F0115:5466 can mirror G604 even when G603 cannot flip. */
    plan = csb_v1_fmtowns_f0115_aspect_plan(
        0x0020, direction, direction,
        group->active_aspects[creature_index]);
    if (plan.bitmap_offset < 0 || plan.bitmap_offset > 1)
        return 0;
    *out_aspect = (CSB_V22_F31_ScreamerAspect)plan.bitmap_offset;
    *out_mirror = plan.mirror != 0;
    return 1;
}

int csb_v22_ghost_aspect_for_group_pc34(
    const CSB_V22_SceneThing *group, int creature_index,
    CSB_V22_F31_GhostAspect *out_aspect, int *out_mirror)
{
    CSB_V1_FmtownsF0115AspectPlan plan;
    int direction;
    if (!group || !out_aspect || !out_mirror || group->type != 4 ||
        group->creature_type != 8 || !group->active_group_resolved ||
        group->creature_count < 1 || group->creature_count > 4 ||
        creature_index < 0 || creature_index >= group->creature_count)
        return 0;
    direction = (group->active_directions >> (creature_index * 2)) & 3;
    /* ReDMCSB DUNGEON.C G0243:690 gives Ghost GraphicInfo 0x5225;
     * DUNVIEW.C F0115:5319-5394 chooses front/attack and mirror. */
    plan = csb_v1_fmtowns_f0115_aspect_plan(
        0x5225, direction, direction,
        group->active_aspects[creature_index]);
    if (plan.bitmap_offset < 0 || plan.bitmap_offset > 1) return 0;
    *out_aspect = (CSB_V22_F31_GhostAspect)plan.bitmap_offset;
    *out_mirror = plan.mirror != 0;
    return 1;
}

int csb_v22_skeleton_aspect_for_group_pc34(
    const CSB_V22_SceneThing *group, int party_direction,
    int creature_index, CSB_V22_F31_SkeletonAspect *out_aspect,
    int *out_mirror)
{
    CSB_V1_FmtownsF0115AspectPlan plan;
    int direction;
    if (!group || !out_aspect || !out_mirror || group->type != 4 ||
        group->creature_type != 12 || !group->active_group_resolved ||
        group->creature_count < 1 || group->creature_count > 4 ||
        creature_index < 0 || creature_index >= group->creature_count ||
        party_direction < 0 || party_direction > 3) return 0;
    direction = (group->active_directions >> (creature_index * 2)) & 3;
    /* ReDMCSB DUNGEON.C G0243:699 gives Skeleton GraphicInfo 0x6038;
     * DUNVIEW.C F0115:5319-5394 chooses side/back/attack and mirror. */
    plan = csb_v1_fmtowns_f0115_aspect_plan(
        0x6038, party_direction, direction,
        group->active_aspects[creature_index]);
    if (plan.bitmap_offset < 0 || plan.bitmap_offset > 3) return 0;
    *out_aspect = (CSB_V22_F31_SkeletonAspect)plan.bitmap_offset;
    *out_mirror = plan.mirror != 0;
    return 1;
}

int csb_v22_stone_golem_aspect_for_group_pc34(
    const CSB_V22_SceneThing *group, int party_direction,
    int creature_index, CSB_V22_F31_StoneGolemAspect *out_aspect,
    int *out_mirror)
{
    CSB_V1_FmtownsF0115AspectPlan plan;
    int direction;
    if (!group || !out_aspect || !out_mirror || group->type != 4 ||
        group->creature_type != 9 || !group->active_group_resolved ||
        group->creature_count < 1 || group->creature_count > 4 ||
        creature_index < 0 || creature_index >= group->creature_count ||
        party_direction < 0 || party_direction > 3) return 0;
    direction = (group->active_directions >> (creature_index * 2)) & 3;
    /* ReDMCSB DUNGEON.C G0243:692 gives Golem GraphicInfo 0x71B8;
     * DUNVIEW.C F0115:5319-5394 chooses side/back/attack and mirror. */
    plan = csb_v1_fmtowns_f0115_aspect_plan(
        0x71B8, party_direction, direction,
        group->active_aspects[creature_index]);
    if (plan.bitmap_offset < 0 || plan.bitmap_offset > 3) return 0;
    *out_aspect = (CSB_V22_F31_StoneGolemAspect)plan.bitmap_offset;
    *out_mirror = plan.mirror != 0;
    return 1;
}

int csb_v22_black_flame_aspect_for_group_pc34(
    const CSB_V22_SceneThing *group, int creature_index,
    CSB_V22_F31_BlackFlameAspect *out_aspect, int *out_mirror)
{
    CSB_V1_FmtownsF0115AspectPlan plan;
    int direction;
    if (!group || !out_aspect || !out_mirror || group->type != 4 ||
        group->creature_type != 11 || !group->active_group_resolved ||
        group->creature_count < 1 || group->creature_count > 4 ||
        creature_index < 0 || creature_index >= group->creature_count)
        return 0;
    direction = (group->active_directions >> (creature_index * 2)) & 3;
    /* ReDMCSB DUNGEON.C G0243 MEDIA720:699 gives GraphicInfo 0x0225;
     * DUNVIEW.C F0115:5319-5394 chooses front/attack and mirror. */
    plan = csb_v1_fmtowns_f0115_aspect_plan(
        0x0225, direction, direction,
        group->active_aspects[creature_index]);
    if (plan.bitmap_offset < 0 || plan.bitmap_offset > 1) return 0;
    *out_aspect = (CSB_V22_F31_BlackFlameAspect)plan.bitmap_offset;
    *out_mirror = plan.mirror != 0;
    return 1;
}

int csb_v22_couatl_aspect_for_group_pc34(
    const CSB_V22_SceneThing *group, int party_direction,
    int creature_index, CSB_V22_F31_CouatlAspect *out_aspect,
    int *out_mirror)
{
    CSB_V1_FmtownsF0115AspectPlan plan;
    int direction;
    if (!group || !out_aspect || !out_mirror || group->type != 4 ||
        group->creature_type != 13 || !group->active_group_resolved ||
        group->creature_count < 1 || group->creature_count > 4 ||
        creature_index < 0 || creature_index >= group->creature_count ||
        party_direction < 0 || party_direction > 3) return 0;
    direction = (group->active_directions >> (creature_index * 2)) & 3;
    /* ReDMCSB DUNGEON.C G0243 MEDIA720:706 gives GraphicInfo 0xB23D;
     * DUNVIEW.C F0115:5319-5394 chooses side/back/attack and mirror. */
    plan = csb_v1_fmtowns_f0115_aspect_plan(
        0xB23D, party_direction, direction,
        group->active_aspects[creature_index]);
    if (plan.bitmap_offset < 0 || plan.bitmap_offset > 3) return 0;
    *out_aspect = (CSB_V22_F31_CouatlAspect)plan.bitmap_offset;
    *out_mirror = plan.mirror != 0;
    return 1;
}

int csb_v22_vexirk_aspect_for_group_pc34(
    const CSB_V22_SceneThing *group, int party_direction,
    int creature_index, CSB_V22_F31_VexirkAspect *out_aspect,
    int *out_mirror)
{
    CSB_V1_FmtownsF0115AspectPlan plan;
    int direction;
    if (!group || !out_aspect || !out_mirror || group->type != 4 ||
        group->creature_type != 14 || !group->active_group_resolved ||
        group->creature_count < 1 || group->creature_count > 4 ||
        creature_index < 0 || creature_index >= group->creature_count ||
        party_direction < 0 || party_direction > 3) return 0;
    direction = (group->active_directions >> (creature_index * 2)) & 3;
    /* ReDMCSB DUNGEON.C G0243:708 gives Vexirk GraphicInfo 0x1638;
     * DUNVIEW.C F0115:5319-5394 chooses side/back/attack and mirror. */
    plan = csb_v1_fmtowns_f0115_aspect_plan(
        0x1638, party_direction, direction,
        group->active_aspects[creature_index]);
    if (plan.bitmap_offset < 0 || plan.bitmap_offset > 3) return 0;
    *out_aspect = (CSB_V22_F31_VexirkAspect)plan.bitmap_offset;
    *out_mirror = plan.mirror != 0;
    return 1;
}

int csb_v22_magenta_worm_aspect_for_group_pc34(
    const CSB_V22_SceneThing *group, int party_direction,
    int creature_index, CSB_V22_F31_MagentaWormAspect *out_aspect,
    int *out_mirror)
{
    CSB_V1_FmtownsF0115AspectPlan plan;
    int direction;
    if (!group || !out_aspect || !out_mirror || group->type != 4 ||
        group->creature_type != 15 || !group->active_group_resolved ||
        group->creature_count < 1 || group->creature_count > 4 ||
        creature_index < 0 || creature_index >= group->creature_count ||
        party_direction < 0 || party_direction > 3) return 0;
    direction = (group->active_directions >> (creature_index * 2)) & 3;
    /* ReDMCSB DUNGEON.C G0243:709 gives Worm GraphicInfo 0x523D;
     * DUNVIEW.C F0115:5319-5394 chooses side/back/attack and mirror. */
    plan = csb_v1_fmtowns_f0115_aspect_plan(
        0x523D, party_direction, direction,
        group->active_aspects[creature_index]);
    if (plan.bitmap_offset < 0 || plan.bitmap_offset > 3) return 0;
    *out_aspect = (CSB_V22_F31_MagentaWormAspect)plan.bitmap_offset;
    *out_mirror = plan.mirror != 0;
    return 1;
}

int csb_v22_trolin_aspect_for_group_pc34(
    const CSB_V22_SceneThing *group, int party_direction,
    int creature_index, CSB_V22_F31_TrolinAspect *out_aspect,
    int *out_mirror)
{
    CSB_V1_FmtownsF0115AspectPlan plan;
    int direction;
    if (!group || !out_aspect || !out_mirror || group->type != 4 ||
        group->creature_type != 16 || !group->active_group_resolved ||
        group->creature_count < 1 || group->creature_count > 4 ||
        creature_index < 0 || creature_index >= group->creature_count ||
        party_direction < 0 || party_direction > 3) return 0;
    direction = (group->active_directions >> (creature_index * 2)) & 3;
    /* ReDMCSB DUNGEON.C G0243:710 gives Trolin GraphicInfo 0xA038;
     * DUNVIEW.C F0115:5319-5394 chooses side/back/attack and mirror. */
    plan = csb_v1_fmtowns_f0115_aspect_plan(
        0xA038, party_direction, direction,
        group->active_aspects[creature_index]);
    if (plan.bitmap_offset < 0 || plan.bitmap_offset > 3) return 0;
    *out_aspect = (CSB_V22_F31_TrolinAspect)plan.bitmap_offset;
    *out_mirror = plan.mirror != 0;
    return 1;
}

int csb_v22_giant_wasp_aspect_for_group_pc34(
    const CSB_V22_SceneThing *group, int party_direction,
    int creature_index, CSB_V22_F31_GiantWaspAspect *out_aspect,
    int *out_mirror)
{
    CSB_V1_FmtownsF0115AspectPlan plan;
    int direction;
    if (!group || !out_aspect || !out_mirror || group->type != 4 ||
        group->creature_type != 17 || !group->active_group_resolved ||
        group->creature_count < 1 || group->creature_count > 4 ||
        creature_index < 0 || creature_index >= group->creature_count ||
        party_direction < 0 || party_direction > 3) return 0;
    direction = (group->active_directions >> (creature_index * 2)) & 3;
    /* ReDMCSB DUNGEON.C G0243:711 gives Wasp GraphicInfo 0xF23D;
     * DUNVIEW.C F0115:5319-5394 chooses side/back/attack and mirror. */
    plan = csb_v1_fmtowns_f0115_aspect_plan(
        0xF23D, party_direction, direction,
        group->active_aspects[creature_index]);
    if (plan.bitmap_offset < 0 || plan.bitmap_offset > 3) return 0;
    *out_aspect = (CSB_V22_F31_GiantWaspAspect)plan.bitmap_offset;
    *out_mirror = plan.mirror != 0;
    return 1;
}

int csb_v22_animated_armour_aspect_for_group_pc34(
    const CSB_V22_SceneThing *group, int party_direction,
    int creature_index, CSB_V22_F31_AnimatedArmourAspect *out_aspect,
    int *out_mirror)
{
    CSB_V1_FmtownsF0115AspectPlan plan;
    int direction;
    if (!group || !out_aspect || !out_mirror || group->type != 4 ||
        group->creature_type != 18 || !group->active_group_resolved ||
        group->creature_count < 1 || group->creature_count > 4 ||
        creature_index < 0 || creature_index >= group->creature_count ||
        party_direction < 0 || party_direction > 3) return 0;
    direction = (group->active_directions >> (creature_index * 2)) & 3;
    /* ReDMCSB DUNGEON.C G0243:712 gives Armour GraphicInfo 0xA3BD;
     * DUNVIEW.C F0115:5319-5394 chooses side/back/attack and mirror. */
    plan = csb_v1_fmtowns_f0115_aspect_plan(
        0xA3BD, party_direction, direction,
        group->active_aspects[creature_index]);
    if (plan.bitmap_offset < 0 || plan.bitmap_offset > 3) return 0;
    *out_aspect = (CSB_V22_F31_AnimatedArmourAspect)plan.bitmap_offset;
    *out_mirror = plan.mirror != 0;
    return 1;
}

int csb_v22_water_elemental_aspect_for_group_pc34(
    const CSB_V22_SceneThing *group, int creature_index,
    CSB_V22_F31_WaterElementalAspect *out_aspect, int *out_mirror)
{
    CSB_V1_FmtownsF0115AspectPlan plan;
    int direction;
    if (!group || !out_aspect || !out_mirror || group->type != 4 ||
        group->creature_type != 20 || !group->active_group_resolved ||
        group->creature_count < 1 || group->creature_count > 4 ||
        creature_index < 0 || creature_index >= group->creature_count)
        return 0;
    direction = (group->active_directions >> (creature_index * 2)) & 3;
    /* ReDMCSB DUNGEON.C G0243 MEDIA720:719 gives GraphicInfo 0x0225;
     * DUNVIEW.C F0115:5319-5394 chooses front/attack and mirror. */
    plan = csb_v1_fmtowns_f0115_aspect_plan(
        0x0225, direction, direction,
        group->active_aspects[creature_index]);
    if (plan.bitmap_offset < 0 || plan.bitmap_offset > 1) return 0;
    *out_aspect = (CSB_V22_F31_WaterElementalAspect)plan.bitmap_offset;
    *out_mirror = plan.mirror != 0;
    return 1;
}

int csb_v22_oitu_aspect_for_group_pc34(
    const CSB_V22_SceneThing *group, int party_direction,
    int creature_index, CSB_V22_F31_OituAspect *out_aspect,
    int *out_mirror)
{
    CSB_V1_FmtownsF0115AspectPlan plan;
    int direction;
    if (!group || !out_aspect || !out_mirror || group->type != 4 ||
        group->creature_type != 21 || !group->active_group_resolved ||
        group->creature_count < 1 || group->creature_count > 4 ||
        creature_index < 0 || creature_index >= group->creature_count ||
        party_direction < 0 || party_direction > 3) return 0;
    direction = (group->active_directions >> (creature_index * 2)) & 3;
    /* ReDMCSB DUNGEON.C G0243:721 gives Oitu GraphicInfo 0xA3BD;
     * DUNVIEW.C F0115:5319-5394 chooses side/back/attack and mirror. */
    plan = csb_v1_fmtowns_f0115_aspect_plan(
        0xA3BD, party_direction, direction,
        group->active_aspects[creature_index]);
    if (plan.bitmap_offset < 0 || plan.bitmap_offset > 3) return 0;
    *out_aspect = (CSB_V22_F31_OituAspect)plan.bitmap_offset;
    *out_mirror = plan.mirror != 0;
    return 1;
}

int csb_v22_demon_aspect_for_group_pc34(
    const CSB_V22_SceneThing *group, int party_direction,
    int creature_index, CSB_V22_F31_DemonAspect *out_aspect,
    int *out_mirror)
{
    CSB_V1_FmtownsF0115AspectPlan plan;
    int direction;
    if (!group || !out_aspect || !out_mirror || group->type != 4 ||
        group->creature_type != 22 || !group->active_group_resolved ||
        group->creature_count < 1 || group->creature_count > 4 ||
        creature_index < 0 || creature_index >= group->creature_count ||
        party_direction < 0 || party_direction > 3) return 0;
    direction = (group->active_directions >> (creature_index * 2)) & 3;
    /* ReDMCSB DUNGEON.C G0243:722 gives Demon GraphicInfo 0x53BD;
     * DUNVIEW.C F0115:5319-5394 chooses side/back/attack and mirror. */
    plan = csb_v1_fmtowns_f0115_aspect_plan(
        0x53BD, party_direction, direction,
        group->active_aspects[creature_index]);
    if (plan.bitmap_offset < 0 || plan.bitmap_offset > 3) return 0;
    *out_aspect = (CSB_V22_F31_DemonAspect)plan.bitmap_offset;
    *out_mirror = plan.mirror != 0;
    return 1;
}

int csb_v22_lord_chaos_aspect_for_group_pc34(
    const CSB_V22_SceneThing *group, int party_direction,
    int creature_index, CSB_V22_F31_LordChaosAspect *out_aspect,
    int *out_mirror)
{
    CSB_V1_FmtownsF0115AspectPlan plan;
    int direction;
    if (!group || !out_aspect || !out_mirror || group->type != 4 ||
        group->creature_type != 23 || !group->active_group_resolved ||
        group->creature_count < 1 || group->creature_count > 4 ||
        creature_index < 0 || creature_index >= group->creature_count ||
        party_direction < 0 || party_direction > 3) return 0;
    direction = (group->active_directions >> (creature_index * 2)) & 3;
    /* ReDMCSB DUNGEON.C G0243 MEDIA720:730 gives GraphicInfo 0x0038;
     * DUNVIEW.C F0115:5319-5394 chooses side/back/attack. */
    plan = csb_v1_fmtowns_f0115_aspect_plan(
        0x0038, party_direction, direction,
        group->active_aspects[creature_index]);
    if (plan.bitmap_offset < 0 || plan.bitmap_offset > 3) return 0;
    *out_aspect = (CSB_V22_F31_LordChaosAspect)plan.bitmap_offset;
    *out_mirror = plan.mirror != 0;
    return 1;
}

int csb_v22_red_dragon_aspect_for_group_pc34(
    const CSB_V22_SceneThing *group, int party_direction,
    int creature_index, CSB_V22_F31_RedDragonAspect *out_aspect,
    int *out_mirror)
{
    CSB_V1_FmtownsF0115AspectPlan plan;
    int direction;
    if (!group || !out_aspect || !out_mirror || group->type != 4 ||
        group->creature_type != 24 || !group->active_group_resolved ||
        group->creature_count < 1 || group->creature_count > 4 ||
        creature_index < 0 || creature_index >= group->creature_count ||
        party_direction < 0 || party_direction > 3) return 0;
    direction = (group->active_directions >> (creature_index * 2)) & 3;
    /* ReDMCSB DUNGEON.C G0243 MEDIA720:731 gives GraphicInfo 0x97BD;
     * DUNVIEW.C F0115:5319-5394 chooses side/back/attack and mirror. */
    plan = csb_v1_fmtowns_f0115_aspect_plan(
        0x97BD, party_direction, direction,
        group->active_aspects[creature_index]);
    if (plan.bitmap_offset < 0 || plan.bitmap_offset > 3) return 0;
    *out_aspect = (CSB_V22_F31_RedDragonAspect)plan.bitmap_offset;
    *out_mirror = plan.mirror != 0;
    return 1;
}

int csb_v22_grey_lord_aspect_for_group_pc34(
    const CSB_V22_SceneThing *group, int creature_index,
    CSB_V22_F31_GreyLordAspect *out_aspect, int *out_mirror)
{
    CSB_V1_FmtownsF0115AspectPlan plan;
    int direction;
    if (!group || !out_aspect || !out_mirror || group->type != 4 ||
        group->creature_type != 26 || !group->active_group_resolved ||
        group->creature_count < 1 || group->creature_count > 4 ||
        creature_index < 0 || creature_index >= group->creature_count)
        return 0;
    direction = (group->active_directions >> (creature_index * 2)) & 3;
    /* ReDMCSB DUNGEON.C G0243 MEDIA720:733 gives GraphicInfo 0;
     * DUNVIEW.C F0115:5319-5394 therefore selects only the front. */
    plan = csb_v1_fmtowns_f0115_aspect_plan(
        0x0000, direction, direction,
        group->active_aspects[creature_index]);
    if (plan.bitmap_offset != 0 || plan.mirror) return 0;
    *out_aspect = CSB_V22_F31_GREY_LORD_FRONT;
    *out_mirror = 0;
    return 1;
}

int csb_v22_giant_scorpion_aspect_for_group_pc34(
    const CSB_V22_SceneThing *group, int party_direction,
    int creature_index, CSB_V22_F31_GiantScorpionAspect *out_aspect,
    int *out_mirror)
{
    CSB_V1_FmtownsF0115AspectPlan plan;
    int direction;
    if (!group || !out_aspect || !out_mirror || group->type != 4 ||
        group->creature_type != 0 || !group->active_group_resolved ||
        group->creature_count < 1 || group->creature_count > 4 ||
        creature_index < 0 || creature_index >= group->creature_count ||
        party_direction < 0 || party_direction > 3) return 0;
    direction = (group->active_directions >> (creature_index * 2)) & 3;
    /* ReDMCSB DUNGEON.C G0243 MEDIA720:673 gives GraphicInfo 0x623D;
     * DUNVIEW.C F0115:5319-5394 chooses side/back/attack and mirror. */
    plan = csb_v1_fmtowns_f0115_aspect_plan(
        0x623D, party_direction, direction,
        group->active_aspects[creature_index]);
    if (plan.bitmap_offset < 0 || plan.bitmap_offset > 3) return 0;
    *out_aspect = (CSB_V22_F31_GiantScorpionAspect)plan.bitmap_offset;
    *out_mirror = plan.mirror != 0;
    return 1;
}

int csb_v22_swamp_slime_aspect_for_group_pc34(
    const CSB_V22_SceneThing *group, int creature_index,
    CSB_V22_F31_SwampSlimeAspect *out_aspect, int *out_mirror)
{
    CSB_V1_FmtownsF0115AspectPlan plan;
    int direction;
    if (!group || !out_aspect || !out_mirror || group->type != 4 ||
        group->creature_type != 1 || !group->active_group_resolved ||
        group->creature_count < 1 || group->creature_count > 4 ||
        creature_index < 0 || creature_index >= group->creature_count)
        return 0;
    direction = (group->active_directions >> (creature_index * 2)) & 3;
    /* ReDMCSB DUNGEON.C G0243:675 gives GraphicInfo 0xA625;
     * DUNVIEW.C F0115:5319-5394 chooses front/attack and mirror. */
    plan = csb_v1_fmtowns_f0115_aspect_plan(
        0xA625, direction, direction,
        group->active_aspects[creature_index]);
    if (plan.bitmap_offset < 0 || plan.bitmap_offset > 1) return 0;
    *out_aspect = (CSB_V22_F31_SwampSlimeAspect)plan.bitmap_offset;
    *out_mirror = plan.mirror != 0;
    return 1;
}

int csb_v22_giggler_aspect_for_group_pc34(
    const CSB_V22_SceneThing *group, int party_direction,
    int creature_index, CSB_V22_F31_GigglerAspect *out_aspect,
    int *out_mirror)
{
    CSB_V1_FmtownsF0115AspectPlan plan;
    int direction;
    if (!group || !out_aspect || !out_mirror || group->type != 4 ||
        group->creature_type != 2 || !group->active_group_resolved ||
        group->creature_count < 1 || group->creature_count > 4 ||
        creature_index < 0 || creature_index >= group->creature_count ||
        party_direction < 0 || party_direction > 3) return 0;
    direction = (group->active_directions >> (creature_index * 2)) & 3;
    /* ReDMCSB DUNGEON.C G0243 MEDIA720:680 gives GraphicInfo 0x6198;
     * DUNVIEW.C F0115:5319-5394 chooses side/back but not attack. */
    plan = csb_v1_fmtowns_f0115_aspect_plan(
        0x6198, party_direction, direction,
        group->active_aspects[creature_index]);
    if (plan.bitmap_offset < 0 || plan.bitmap_offset > 2) return 0;
    *out_aspect = (CSB_V22_F31_GigglerAspect)plan.bitmap_offset;
    *out_mirror = plan.mirror != 0;
    return 1;
}

int csb_v22_wizard_eye_aspect_for_group_pc34(
    const CSB_V22_SceneThing *group, int creature_index,
    CSB_V22_F31_WizardEyeAspect *out_aspect, int *out_mirror)
{
    CSB_V1_FmtownsF0115AspectPlan plan;
    int direction;
    if (!group || !out_aspect || !out_mirror || group->type != 4 ||
        group->creature_type != 3 || !group->active_group_resolved ||
        group->creature_count < 1 || group->creature_count > 4 ||
        creature_index < 0 || creature_index >= group->creature_count)
        return 0;
    direction = (group->active_directions >> (creature_index * 2)) & 3;
    /* ReDMCSB DUNGEON.C G0243:682 gives GraphicInfo 0xB225;
     * DUNVIEW.C F0115:5319-5394 chooses front/attack and mirror. */
    plan = csb_v1_fmtowns_f0115_aspect_plan(
        0xB225, direction, direction,
        group->active_aspects[creature_index]);
    if (plan.bitmap_offset < 0 || plan.bitmap_offset > 1) return 0;
    *out_aspect = (CSB_V22_F31_WizardEyeAspect)plan.bitmap_offset;
    *out_mirror = plan.mirror != 0;
    return 1;
}

int csb_v22_pain_rat_aspect_for_group_pc34(
    const CSB_V22_SceneThing *group, int party_direction,
    int creature_index, CSB_V22_F31_PainRatAspect *out_aspect,
    int *out_mirror)
{
    CSB_V1_FmtownsF0115AspectPlan plan;
    int direction;
    if (!group || !out_aspect || !out_mirror || group->type != 4 ||
        group->creature_type != 4 || !group->active_group_resolved ||
        group->creature_count < 1 || group->creature_count > 4 ||
        creature_index < 0 || creature_index >= group->creature_count ||
        party_direction < 0 || party_direction > 3) return 0;
    direction = (group->active_directions >> (creature_index * 2)) & 3;
    /* ReDMCSB DUNGEON.C G0243:683 gives GraphicInfo 0xA3B8;
     * DUNVIEW.C F0115:5319-5394 chooses side/back/attack. */
    plan = csb_v1_fmtowns_f0115_aspect_plan(
        0xA3B8, party_direction, direction,
        group->active_aspects[creature_index]);
    if (plan.bitmap_offset < 0 || plan.bitmap_offset > 3) return 0;
    *out_aspect = (CSB_V22_F31_PainRatAspect)plan.bitmap_offset;
    *out_mirror = plan.mirror != 0;
    return 1;
}
