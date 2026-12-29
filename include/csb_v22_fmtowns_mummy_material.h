#ifndef FIRESTAFF_CSB_V22_FMTOWNS_MUMMY_MATERIAL_H
#define FIRESTAFF_CSB_V22_FMTOWNS_MUMMY_MATERIAL_H

#include <stddef.h>
#include <stdint.h>

#define CSB_V22_F31_MUMMY_FRONT_WIDTH 49
#define CSB_V22_F31_MUMMY_FRONT_HEIGHT 81
#define CSB_V22_F31_MUMMY_FRONT_RGBA_BYTES \
    (CSB_V22_F31_MUMMY_FRONT_WIDTH * CSB_V22_F31_MUMMY_FRONT_HEIGHT * 4)
/* ReDMCSB DUNVIEW.C G0219:1651 uses a 144-pixel Red Dragon side image;
 * Stone Golem reaches 101 pixels high. Bound source actor images by both. */
#define CSB_V22_F31_MUMMY_MAX_RGBA_BYTES (160 * 112 * 4)

typedef enum CSB_V22_F31_MagentaWormAspect {
    CSB_V22_F31_MAGENTA_WORM_FRONT = 0,
    CSB_V22_F31_MAGENTA_WORM_SIDE = 1,
    CSB_V22_F31_MAGENTA_WORM_BACK = 2,
    CSB_V22_F31_MAGENTA_WORM_ATTACK = 3
} CSB_V22_F31_MagentaWormAspect;

typedef enum CSB_V22_F31_TrolinAspect {
    CSB_V22_F31_TROLIN_FRONT = 0,
    CSB_V22_F31_TROLIN_SIDE = 1,
    CSB_V22_F31_TROLIN_BACK = 2,
    CSB_V22_F31_TROLIN_ATTACK = 3
} CSB_V22_F31_TrolinAspect;

typedef enum CSB_V22_F31_GiantWaspAspect {
    CSB_V22_F31_GIANT_WASP_FRONT = 0,
    CSB_V22_F31_GIANT_WASP_SIDE = 1,
    CSB_V22_F31_GIANT_WASP_BACK = 2,
    CSB_V22_F31_GIANT_WASP_ATTACK = 3
} CSB_V22_F31_GiantWaspAspect;

typedef enum CSB_V22_F31_AnimatedArmourAspect {
    CSB_V22_F31_ANIMATED_ARMOUR_FRONT = 0,
    CSB_V22_F31_ANIMATED_ARMOUR_SIDE = 1,
    CSB_V22_F31_ANIMATED_ARMOUR_BACK = 2,
    CSB_V22_F31_ANIMATED_ARMOUR_ATTACK = 3
} CSB_V22_F31_AnimatedArmourAspect;

typedef enum CSB_V22_F31_WaterElementalAspect {
    CSB_V22_F31_WATER_ELEMENTAL_FRONT = 0,
    CSB_V22_F31_WATER_ELEMENTAL_ATTACK = 1
} CSB_V22_F31_WaterElementalAspect;

typedef enum CSB_V22_F31_OituAspect {
    CSB_V22_F31_OITU_FRONT = 0,
    CSB_V22_F31_OITU_SIDE = 1,
    CSB_V22_F31_OITU_BACK = 2,
    CSB_V22_F31_OITU_ATTACK = 3
} CSB_V22_F31_OituAspect;

typedef enum CSB_V22_F31_DemonAspect {
    CSB_V22_F31_DEMON_FRONT = 0,
    CSB_V22_F31_DEMON_SIDE = 1,
    CSB_V22_F31_DEMON_BACK = 2,
    CSB_V22_F31_DEMON_ATTACK = 3
} CSB_V22_F31_DemonAspect;

typedef enum CSB_V22_F31_LordChaosAspect {
    CSB_V22_F31_LORD_CHAOS_FRONT = 0,
    CSB_V22_F31_LORD_CHAOS_SIDE = 1,
    CSB_V22_F31_LORD_CHAOS_BACK = 2,
    CSB_V22_F31_LORD_CHAOS_ATTACK = 3
} CSB_V22_F31_LordChaosAspect;

typedef enum CSB_V22_F31_RedDragonAspect {
    CSB_V22_F31_RED_DRAGON_FRONT = 0,
    CSB_V22_F31_RED_DRAGON_SIDE = 1,
    CSB_V22_F31_RED_DRAGON_BACK = 2,
    CSB_V22_F31_RED_DRAGON_ATTACK = 3
} CSB_V22_F31_RedDragonAspect;

typedef enum CSB_V22_F31_GreyLordAspect {
    CSB_V22_F31_GREY_LORD_FRONT = 0
} CSB_V22_F31_GreyLordAspect;

typedef enum CSB_V22_F31_GiantScorpionAspect {
    CSB_V22_F31_GIANT_SCORPION_FRONT = 0,
    CSB_V22_F31_GIANT_SCORPION_SIDE = 1,
    CSB_V22_F31_GIANT_SCORPION_BACK = 2,
    CSB_V22_F31_GIANT_SCORPION_ATTACK = 3
} CSB_V22_F31_GiantScorpionAspect;

typedef enum CSB_V22_F31_SwampSlimeAspect {
    CSB_V22_F31_SWAMP_SLIME_FRONT = 0,
    CSB_V22_F31_SWAMP_SLIME_ATTACK = 1
} CSB_V22_F31_SwampSlimeAspect;

typedef enum CSB_V22_F31_GigglerAspect {
    CSB_V22_F31_GIGGLER_FRONT = 0,
    CSB_V22_F31_GIGGLER_SIDE = 1,
    CSB_V22_F31_GIGGLER_BACK = 2
} CSB_V22_F31_GigglerAspect;

typedef enum CSB_V22_F31_WizardEyeAspect {
    CSB_V22_F31_WIZARD_EYE_FRONT = 0,
    CSB_V22_F31_WIZARD_EYE_ATTACK = 1
} CSB_V22_F31_WizardEyeAspect;

typedef enum CSB_V22_F31_PainRatAspect {
    CSB_V22_F31_PAIN_RAT_FRONT = 0,
    CSB_V22_F31_PAIN_RAT_SIDE = 1,
    CSB_V22_F31_PAIN_RAT_BACK = 2,
    CSB_V22_F31_PAIN_RAT_ATTACK = 3
} CSB_V22_F31_PainRatAspect;

/* ReDMCSB DUNVIEW.C G0219:1631 maps Pain Rat to M618+12. */
int csb_v22_fmtowns_pain_rat_aspect_build(
    const uint8_t *graphics, size_t graphics_size,
    const uint8_t palette_rgb6[256][3],
    CSB_V22_F31_PainRatAspect aspect,
    uint8_t *output_rgba, size_t output_size,
    int *out_width, int *out_height);

/* ReDMCSB DUNVIEW.C G0219:1630 maps Wizard Eye to M618+10. */
int csb_v22_fmtowns_wizard_eye_aspect_build(
    const uint8_t *graphics, size_t graphics_size,
    const uint8_t palette_rgb6[256][3],
    CSB_V22_F31_WizardEyeAspect aspect,
    uint8_t *output_rgba, size_t output_size,
    int *out_width, int *out_height);

/* ReDMCSB DUNVIEW.C G0219:1629 maps Giggler to M618+6;
 * DUNGEON.C G0243 MEDIA720:680 has no attack aspect. */
int csb_v22_fmtowns_giggler_aspect_build(
    const uint8_t *graphics, size_t graphics_size,
    const uint8_t palette_rgb6[256][3],
    CSB_V22_F31_GigglerAspect aspect,
    uint8_t *output_rgba, size_t output_size,
    int *out_width, int *out_height);

/* ReDMCSB DUNVIEW.C G0219:1628 maps Swamp Slime to M618+4. */
int csb_v22_fmtowns_swamp_slime_aspect_build(
    const uint8_t *graphics, size_t graphics_size,
    const uint8_t palette_rgb6[256][3],
    CSB_V22_F31_SwampSlimeAspect aspect,
    uint8_t *output_rgba, size_t output_size,
    int *out_width, int *out_height);

/* ReDMCSB DUNVIEW.C G0219:1627 maps Giant Scorpion to M618+0. */
int csb_v22_fmtowns_giant_scorpion_aspect_build(
    const uint8_t *graphics, size_t graphics_size,
    const uint8_t palette_rgb6[256][3],
    CSB_V22_F31_GiantScorpionAspect aspect,
    uint8_t *output_rgba, size_t output_size,
    int *out_width, int *out_height);

/* ReDMCSB DUNVIEW.C G0219:1653 maps Grey Lord to M618+86 front. */
int csb_v22_fmtowns_grey_lord_aspect_build(
    const uint8_t *graphics, size_t graphics_size,
    const uint8_t palette_rgb6[256][3],
    CSB_V22_F31_GreyLordAspect aspect,
    uint8_t *output_rgba, size_t output_size,
    int *out_width, int *out_height);

/* The F31 Lord Order graphic is an empty placeholder, not a Grey Lord. */
int csb_v22_fmtowns_lord_order_placeholder_valid(
    const uint8_t *graphics, size_t graphics_size);

/* ReDMCSB DUNVIEW.C G0219:1651 maps Red Dragon to M618+81. */
int csb_v22_fmtowns_red_dragon_aspect_build(
    const uint8_t *graphics, size_t graphics_size,
    const uint8_t palette_rgb6[256][3],
    CSB_V22_F31_RedDragonAspect aspect,
    uint8_t *output_rgba, size_t output_size,
    int *out_width, int *out_height);

/* ReDMCSB DUNVIEW.C G0219:1650 maps Lord Chaos to M618+77. */
int csb_v22_fmtowns_lord_chaos_aspect_build(
    const uint8_t *graphics, size_t graphics_size,
    const uint8_t palette_rgb6[256][3],
    CSB_V22_F31_LordChaosAspect aspect,
    uint8_t *output_rgba, size_t output_size,
    int *out_width, int *out_height);

/* F0115 bitmap offsets 0 through 3. F31 G649 is entirely clear. */
int csb_v22_fmtowns_zytaz_aspect_build(
    const uint8_t *graphics, size_t graphics_size,
    const uint8_t palette_rgb6[256][3], int bitmap_offset,
    uint8_t *output_rgba, size_t output_size,
    int *out_width, int *out_height);

/* ReDMCSB DUNVIEW.C G0219:1649 maps Demon to M618+73, transparent 4. */
int csb_v22_fmtowns_demon_aspect_build(
    const uint8_t *graphics, size_t graphics_size,
    const uint8_t palette_rgb6[256][3], CSB_V22_F31_DemonAspect aspect,
    uint8_t *output_rgba, size_t output_size,
    int *out_width, int *out_height);

/* ReDMCSB DUNVIEW.C G0219:1648 maps Oitu to M618+69, transparent 4. */
int csb_v22_fmtowns_oitu_aspect_build(
    const uint8_t *graphics, size_t graphics_size,
    const uint8_t palette_rgb6[256][3], CSB_V22_F31_OituAspect aspect,
    uint8_t *output_rgba, size_t output_size,
    int *out_width, int *out_height);

/* ReDMCSB DUNVIEW.C G0219:1647 maps Water Elemental to M618+67
 * front/attack with transparent palette index 4. */
int csb_v22_fmtowns_water_elemental_aspect_build(
    const uint8_t *graphics, size_t graphics_size,
    const uint8_t palette_rgb6[256][3],
    CSB_V22_F31_WaterElementalAspect aspect,
    uint8_t *output_rgba, size_t output_size,
    int *out_width, int *out_height);

/* ReDMCSB DUNVIEW.C G0219:1645 maps Animated Armour to M618+59
 * with transparent palette index 4. */
int csb_v22_fmtowns_animated_armour_aspect_build(
    const uint8_t *graphics, size_t graphics_size,
    const uint8_t palette_rgb6[256][3],
    CSB_V22_F31_AnimatedArmourAspect aspect,
    uint8_t *output_rgba, size_t output_size,
    int *out_width, int *out_height);

/* ReDMCSB DUNVIEW.C G0219:1644 maps Giant Wasp to M618+55;
 * packed color 0x24 uses transparent palette index 4. */
int csb_v22_fmtowns_giant_wasp_aspect_build(
    const uint8_t *graphics, size_t graphics_size,
    const uint8_t palette_rgb6[256][3],
    CSB_V22_F31_GiantWaspAspect aspect,
    uint8_t *output_rgba, size_t output_size,
    int *out_width, int *out_height);

/* ReDMCSB DUNVIEW.C G0219:1643 maps Trolin to M618+51 with
 * transparent palette index 4. */
int csb_v22_fmtowns_trolin_aspect_build(
    const uint8_t *graphics, size_t graphics_size,
    const uint8_t palette_rgb6[256][3],
    CSB_V22_F31_TrolinAspect aspect,
    uint8_t *output_rgba, size_t output_size,
    int *out_width, int *out_height);

/* ReDMCSB DUNVIEW.C G0219:1642 maps Magenta Worm to M618+47;
 * packed color 0x14 uses transparent palette index 4. */
int csb_v22_fmtowns_magenta_worm_aspect_build(
    const uint8_t *graphics, size_t graphics_size,
    const uint8_t palette_rgb6[256][3],
    CSB_V22_F31_MagentaWormAspect aspect,
    uint8_t *output_rgba, size_t output_size,
    int *out_width, int *out_height);

typedef enum CSB_V22_F31_CouatlAspect {
    CSB_V22_F31_COUATL_FRONT = 0,
    CSB_V22_F31_COUATL_SIDE = 1,
    CSB_V22_F31_COUATL_BACK = 2,
    CSB_V22_F31_COUATL_ATTACK = 3
} CSB_V22_F31_CouatlAspect;

typedef enum CSB_V22_F31_VexirkAspect {
    CSB_V22_F31_VEXIRK_FRONT = 0,
    CSB_V22_F31_VEXIRK_SIDE = 1,
    CSB_V22_F31_VEXIRK_BACK = 2,
    CSB_V22_F31_VEXIRK_ATTACK = 3
} CSB_V22_F31_VexirkAspect;

/* ReDMCSB DUNVIEW.C G0219:1641 maps Vexirk to M618+43 and
 * transparent palette index 4. */
int csb_v22_fmtowns_vexirk_aspect_build(
    const uint8_t *graphics, size_t graphics_size,
    const uint8_t palette_rgb6[256][3],
    CSB_V22_F31_VexirkAspect aspect,
    uint8_t *output_rgba, size_t output_size,
    int *out_width, int *out_height);

/* ReDMCSB DUNVIEW.C G0219:1640 maps Couatl to M618+39 and
 * transparent palette index 13 (packed color 0x1d). */
int csb_v22_fmtowns_couatl_aspect_build(
    const uint8_t *graphics, size_t graphics_size,
    const uint8_t palette_rgb6[256][3],
    CSB_V22_F31_CouatlAspect aspect,
    uint8_t *output_rgba, size_t output_size,
    int *out_width, int *out_height);

typedef enum CSB_V22_F31_MummyAspect {
    CSB_V22_F31_MUMMY_FRONT = 0,
    CSB_V22_F31_MUMMY_SIDE = 1,
    CSB_V22_F31_MUMMY_BACK = 2,
    CSB_V22_F31_MUMMY_ATTACK = 3
} CSB_V22_F31_MummyAspect;

typedef enum CSB_V22_F31_RockpileAspect {
    CSB_V22_F31_ROCKPILE_FRONT = 0,
    CSB_V22_F31_ROCKPILE_ATTACK = 1
} CSB_V22_F31_RockpileAspect;

typedef enum CSB_V22_F31_ScreamerAspect {
    CSB_V22_F31_SCREAMER_FRONT = 0,
    CSB_V22_F31_SCREAMER_ATTACK = 1
} CSB_V22_F31_ScreamerAspect;

typedef enum CSB_V22_F31_GhostAspect {
    CSB_V22_F31_GHOST_FRONT = 0,
    CSB_V22_F31_GHOST_ATTACK = 1
} CSB_V22_F31_GhostAspect;

typedef enum CSB_V22_F31_SkeletonAspect {
    CSB_V22_F31_SKELETON_FRONT = 0,
    CSB_V22_F31_SKELETON_SIDE = 1,
    CSB_V22_F31_SKELETON_BACK = 2,
    CSB_V22_F31_SKELETON_ATTACK = 3
} CSB_V22_F31_SkeletonAspect;

typedef enum CSB_V22_F31_StoneGolemAspect {
    CSB_V22_F31_STONE_GOLEM_FRONT = 0,
    CSB_V22_F31_STONE_GOLEM_SIDE = 1,
    CSB_V22_F31_STONE_GOLEM_BACK = 2,
    CSB_V22_F31_STONE_GOLEM_ATTACK = 3
} CSB_V22_F31_StoneGolemAspect;

typedef enum CSB_V22_F31_BlackFlameAspect {
    CSB_V22_F31_BLACK_FLAME_FRONT = 0,
    CSB_V22_F31_BLACK_FLAME_ATTACK = 1
} CSB_V22_F31_BlackFlameAspect;

/* ReDMCSB DUNVIEW.C G0219:1638 maps Black Flame to M618+33;
 * packed color 0x14 uses palette index 4 as transparency. */
int csb_v22_fmtowns_black_flame_aspect_build(
    const uint8_t *graphics, size_t graphics_size,
    const uint8_t palette_rgb6[256][3],
    CSB_V22_F31_BlackFlameAspect aspect,
    uint8_t *output_rgba, size_t output_size,
    int *out_width, int *out_height);

/* ReDMCSB DUNVIEW.C G0219:1636 lists Stone Golem at M618+25 with
 * packed color 0x14 (transparent index 4);
 * DUNGEON.C G0243:692 uses four aspects. */
int csb_v22_fmtowns_stone_golem_aspect_build(
    const uint8_t *graphics, size_t graphics_size,
    const uint8_t palette_rgb6[256][3],
    CSB_V22_F31_StoneGolemAspect aspect,
    uint8_t *output_rgba, size_t output_size,
    int *out_width, int *out_height);

/* ReDMCSB DUNVIEW.C G0219:1639 lists Skeleton at M618+35 with
 * transparent color 4; DUNGEON.C G0243:699 uses four aspects. */
int csb_v22_fmtowns_skeleton_aspect_build(
    const uint8_t *graphics, size_t graphics_size,
    const uint8_t palette_rgb6[256][3],
    CSB_V22_F31_SkeletonAspect aspect,
    uint8_t *output_rgba, size_t output_size,
    int *out_width, int *out_height);

/* ReDMCSB DUNVIEW.C G0219:1635 lists Ghost at M618+23 with color 4
 * transparent; G0243 in DUNGEON.C:690 uses front/attack art. */
int csb_v22_fmtowns_ghost_aspect_build(
    const uint8_t *graphics, size_t graphics_size,
    const uint8_t palette_rgb6[256][3],
    CSB_V22_F31_GhostAspect aspect,
    uint8_t *output_rgba, size_t output_size,
    int *out_width, int *out_height);

/* ReDMCSB DUNVIEW.C G0219:1633 lists Screamer at M618+19 with
 * transparent color 13; G0243 in DUNGEON.C:685 uses front/attack art. */
int csb_v22_fmtowns_screamer_aspect_build(
    const uint8_t *graphics, size_t graphics_size,
    const uint8_t palette_rgb6[256][3],
    CSB_V22_F31_ScreamerAspect aspect,
    uint8_t *output_rgba, size_t output_size,
    int *out_width, int *out_height);

/* ReDMCSB DUNVIEW.C G0219 row 7: F31 Rockpile uses native items 605-606
 * with transparent color 4. */
int csb_v22_fmtowns_rockpile_aspect_build(
    const uint8_t *graphics, size_t graphics_size,
    const uint8_t palette_rgb6[256][3],
    CSB_V22_F31_RockpileAspect aspect,
    uint8_t *output_rgba, size_t output_size,
    int *out_width, int *out_height);

int csb_v22_fmtowns_mummy_aspect_build(
    const uint8_t *graphics, size_t graphics_size,
    const uint8_t palette_rgb6[256][3],
    CSB_V22_F31_MummyAspect aspect,
    uint8_t *output_rgba, size_t output_size,
    int *out_width, int *out_height);

/* Decode original F31 front-facing mummy pixels to sRGB8/alpha. The caller
 * provides the active RGB6 palette and owns the destination. No media is
 * extracted or cached. Failure leaves the destination unchanged. */
int csb_v22_fmtowns_mummy_front_build(
    const uint8_t *graphics, size_t graphics_size,
    const uint8_t palette_rgb6[256][3],
    uint8_t *output_rgba, size_t output_size);

/* F31 F0115 scroll object: native item 500, color 10 transparent. */
int csb_v22_fmtowns_scroll_build(
    const uint8_t *graphics, size_t graphics_size,
    const uint8_t palette_rgb6[256][3],
    uint8_t *output_rgba, size_t output_size,
    int *out_width, int *out_height);

/* F31 F0115 potion object: source native bitmap selected by subtype. */
int csb_v22_fmtowns_potion_build(
    const uint8_t *graphics, size_t graphics_size,
    const uint8_t palette_rgb6[256][3], int subtype,
    uint8_t *output_rgba, size_t output_size,
    int *out_width, int *out_height);

/* F31 F0115 floor chest object: native item 498, color 10 transparent. */
int csb_v22_fmtowns_chest_build(
    const uint8_t *graphics, size_t graphics_size,
    const uint8_t palette_rgb6[256][3],
    uint8_t *output_rgba, size_t output_size,
    int *out_width, int *out_height);

/* F31 F0115 C05..C10 floor object using the source aspect mapping. */
int csb_v22_fmtowns_floor_object_build(
    const uint8_t *graphics, size_t graphics_size,
    const uint8_t palette_rgb6[256][3], int thing_type, int subtype,
    uint8_t *output_rgba, size_t output_size,
    int *out_width, int *out_height);

/* F31 F0115 C15 fire, spell, poison and remapped smoke materials from
 * native M614 graphics 486..488. */
int csb_v22_fmtowns_explosion_aspect_build(
    const uint8_t *graphics, size_t graphics_size,
    const uint8_t palette_rgb6[256][3], int aspect,
    uint8_t *output_rgba, size_t output_size,
    int *out_width, int *out_height);

/* F31 F0115 D0C M636 pattern source; aspect 0..3 includes smoke,
 * and attack selects the small/medium/large source item. Material only. */
int csb_v22_fmtowns_explosion_pattern_build(
    const uint8_t *graphics, size_t graphics_size,
    const uint8_t palette_rgb6[256][3], int aspect, int attack,
    uint8_t *output_rgba, size_t output_size,
    int *out_width, int *out_height);

/* Reconstruct F31 F0133's transparent D0C pattern as a full viewport
 * RGBA overlay for an explicit source random phase. GPU admission is separate. */
int csb_v22_fmtowns_explosion_pattern_fill(
    const uint8_t *graphics, size_t graphics_size,
    const uint8_t palette_rgb6[256][3], int aspect, int attack,
    int last_unit, int first_unit, uint8_t *output_rgba,
    size_t output_size, int *out_width, int *out_height);

/* F31 F0113 D0C fluxcage field, with explicit source random choices. */
int csb_v22_fmtowns_fluxcage_fill(
    const uint8_t *graphics, size_t graphics_size,
    const uint8_t palette_rgb6[256][3], int last_unit_delta, int first_unit,
    uint8_t *output_rgba, size_t output_size);

/* F31 F0113 D0C teleporter field, with explicit source random choices. */
int csb_v22_fmtowns_teleporter_fill(
    const uint8_t *graphics, size_t graphics_size,
    const uint8_t palette_rgb6[256][3], int last_unit_delta, int first_unit,
    uint8_t *output_rgba, size_t output_size);

/* F31 F0113 D1C teleporter field in the source viewport zone. */
int csb_v22_fmtowns_teleporter_d1c_fill(
    const uint8_t *graphics, size_t graphics_size,
    const uint8_t palette_rgb6[256][3], int last_unit_delta, int first_unit,
    uint8_t *output_rgba, size_t output_size);

/* F31 F0113 D1C fluxcage field in the source viewport zone. */
int csb_v22_fmtowns_fluxcage_d1c_fill(
    const uint8_t *graphics, size_t graphics_size,
    const uint8_t palette_rgb6[256][3], int last_unit_delta, int first_unit,
    uint8_t *output_rgba, size_t output_size);

/* F31 F0113 D1L/D1R teleporter field with the source mask. */
int csb_v22_fmtowns_teleporter_d1_side_fill(
    const uint8_t *graphics, size_t graphics_size,
    const uint8_t palette_rgb6[256][3], int side, int last_unit_delta,
    int first_unit, uint8_t *output_rgba, size_t output_size);

int csb_v22_fmtowns_fluxcage_d1_side_fill(
    const uint8_t *graphics, size_t graphics_size,
    const uint8_t palette_rgb6[256][3], int side, int last_unit_delta,
    int first_unit, uint8_t *output_rgba, size_t output_size);

int csb_v22_fmtowns_teleporter_d0_side_fill(
    const uint8_t *graphics, size_t graphics_size,
    const uint8_t palette_rgb6[256][3], int side, int last_unit_delta,
    int first_unit, uint8_t *output_rgba, size_t output_size);

int csb_v22_fmtowns_fluxcage_d0_side_fill(
    const uint8_t *graphics, size_t graphics_size,
    const uint8_t palette_rgb6[256][3], int side, int last_unit_delta,
    int first_unit, uint8_t *output_rgba, size_t output_size);

int csb_v22_fmtowns_outer_field_fill(
    const uint8_t *graphics, size_t graphics_size,
    const uint8_t palette_rgb6[256][3], int depth, int fluxcage, int side,
    int last_unit_delta, int first_unit, uint8_t *output_rgba, size_t output_size);

int csb_v22_fmtowns_d3_field_fill(
    const uint8_t *graphics, size_t graphics_size,
    const uint8_t palette_rgb6[256][3], int fluxcage, int side,
    int last_unit_delta, int first_unit, uint8_t *output_rgba, size_t output_size);

int csb_v22_fmtowns_d2_side_field_fill(
    const uint8_t *graphics, size_t graphics_size,
    const uint8_t palette_rgb6[256][3], int fluxcage, int side,
    int last_unit_delta, int first_unit, uint8_t *output_rgba, size_t output_size);

int csb_v22_fmtowns_d2c_field_fill(
    const uint8_t *graphics, size_t graphics_size,
    const uint8_t palette_rgb6[256][3], int fluxcage, int last_unit_delta,
    int first_unit, uint8_t *output_rgba, size_t output_size);

/* F31 F0115 C14 pseudo-Thing 0xff80 fireball; material only. */
int csb_v22_fmtowns_fireball_projectile_build(
    const uint8_t *graphics, size_t graphics_size,
    const uint8_t palette_rgb6[256][3],
    uint8_t *output_rgba, size_t output_size,
    int *out_width, int *out_height);

/* F31 F0142 nonrotating C14 pseudo-explosion projectile image. */
int csb_v22_fmtowns_pseudo_projectile_build(
    const uint8_t *graphics, size_t graphics_size,
    const uint8_t palette_rgb6[256][3], uint16_t slot,
    uint8_t *output_rgba, size_t output_size,
    int *out_width, int *out_height);

/* F31 M613 weapon projectile native image, before F0115 flip flags. */
int csb_v22_fmtowns_weapon_projectile_build(
    const uint8_t *graphics, size_t graphics_size,
    const uint8_t palette_rgb6[256][3], int native_graphic,
    uint8_t *output_rgba, size_t output_size,
    int *out_width, int *out_height);

/* F31 F0142 lightning aspect 3, native M613+9 or +10 (items 463/464). */
int csb_v22_fmtowns_lightning_projectile_build(
    const uint8_t *graphics, size_t graphics_size,
    const uint8_t palette_rgb6[256][3], int image_delta,
    uint8_t *output_rgba, size_t output_size,
    int *out_width, int *out_height);

#endif
