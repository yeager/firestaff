#include "csb_v22_fmtowns_mummy_material.h"

#include "csb_v1_fmtowns_graphics_dat.h"
#include "csb_v1_viewport_pc34_compat.h"
#include "csb_v22_material.h"

#include <math.h>
#include <string.h>

static uint8_t encode_srgb8(float linear)
{
    float srgb = linear <= 0.0031308f
        ? 12.92f * linear
        : 1.055f * powf(linear, 1.0f / 2.4f) - 0.055f;
    if (srgb < 0.0f) srgb = 0.0f;
    if (srgb > 1.0f) srgb = 1.0f;
    return (uint8_t)(srgb * 255.0f + 0.5f);
}

static int build_source_aspect_with_palette_change(
    const uint8_t *graphics, size_t graphics_size,
    const uint8_t palette_rgb6[256][3],
    unsigned item, uint8_t transparent_index,
    const uint8_t palette_change[16],
    uint8_t *output_rgba, size_t output_size,
    int *out_width, int *out_height)
{
    uint8_t indexed[CSB_V22_F31_MUMMY_MAX_RGBA_BYTES / 4];
    uint8_t candidate[CSB_V22_F31_MUMMY_MAX_RGBA_BYTES];
    CSB_V22_MaterialPixel pixels[CSB_V22_F31_MUMMY_MAX_RGBA_BYTES / 4];
    CSB_V1_FmtownsItemDecodeReceipt receipt;
    size_t i, required;
    if (!graphics || !palette_rgb6 || !output_rgba || !out_width ||
        !out_height) return 0;
    for (i = 0; i < 256u; ++i)
        if (palette_rgb6[i][0] > 63u || palette_rgb6[i][1] > 63u ||
            palette_rgb6[i][2] > 63u) return 0;
    if (!csb_v1_fmtowns_graphics_decode_item(
            graphics, graphics_size, (uint16_t)item,
            indexed, sizeof(indexed), &receipt) ||
        receipt.width == 0 || receipt.height == 0 ||
        receipt.width > 160 || receipt.height > 112 ||
        (required = receipt.pixel_count * 4u) > output_size)
        return 0;
    if (palette_change)
        for (i = 0; i < receipt.pixel_count; ++i) {
            if (indexed[i] >= 16u) return 0;
            indexed[i] = palette_change[indexed[i]];
        }
    if (!csb_v22_material_from_indexed(
            indexed, receipt.width, receipt.height, palette_rgb6,
            pixels, sizeof(pixels) / sizeof(pixels[0]))) return 0;
    for (i = 0; i < receipt.pixel_count; ++i) {
        candidate[i * 4u] = encode_srgb8(pixels[i].albedo_linear[0]);
        candidate[i * 4u + 1u] = encode_srgb8(pixels[i].albedo_linear[1]);
        candidate[i * 4u + 2u] = encode_srgb8(pixels[i].albedo_linear[2]);
        candidate[i * 4u + 3u] =
            indexed[i] == transparent_index ? 0u : 255u;
    }
    memcpy(output_rgba, candidate, required);
    *out_width = receipt.width;
    *out_height = receipt.height;
    return 1;
}

static int build_source_aspect(
    const uint8_t *graphics, size_t graphics_size,
    const uint8_t palette_rgb6[256][3],
    unsigned item, uint8_t transparent_index,
    uint8_t *output_rgba, size_t output_size,
    int *out_width, int *out_height)
{
    return build_source_aspect_with_palette_change(
        graphics, graphics_size, palette_rgb6, item, transparent_index,
        NULL, output_rgba, output_size, out_width, out_height);
}

int csb_v22_fmtowns_mummy_aspect_build(
    const uint8_t *graphics, size_t graphics_size,
    const uint8_t palette_rgb6[256][3],
    CSB_V22_F31_MummyAspect aspect,
    uint8_t *output_rgba, size_t output_size,
    int *out_width, int *out_height)
{
    /* ReDMCSB DEFS.H MEDIA720 M618:2392 starts creatures at 584;
     * DUNVIEW.C G0219:1665 gives mummy offset 29 and color 4. */
    if (aspect < CSB_V22_F31_MUMMY_FRONT ||
        aspect > CSB_V22_F31_MUMMY_ATTACK) return 0;
    return build_source_aspect(graphics, graphics_size, palette_rgb6,
                                 584u + 29u + (unsigned)aspect, 4u, output_rgba,
                                 output_size, out_width, out_height);
}

int csb_v22_fmtowns_rockpile_aspect_build(
    const uint8_t *graphics, size_t graphics_size,
    const uint8_t palette_rgb6[256][3],
    CSB_V22_F31_RockpileAspect aspect,
    uint8_t *output_rgba, size_t output_size,
    int *out_width, int *out_height)
{
    /* ReDMCSB DUNVIEW.C G0219:1634 gives Rockpile offset 21,
     * front/attack image order and transparent color 4. */
    if (aspect < CSB_V22_F31_ROCKPILE_FRONT ||
        aspect > CSB_V22_F31_ROCKPILE_ATTACK) return 0;
    return build_source_aspect(graphics, graphics_size, palette_rgb6,
                                 584u + 21u + (unsigned)aspect, 4u, output_rgba,
                                 output_size, out_width, out_height);
}

int csb_v22_fmtowns_screamer_aspect_build(
    const uint8_t *graphics, size_t graphics_size,
    const uint8_t palette_rgb6[256][3],
    CSB_V22_F31_ScreamerAspect aspect,
    uint8_t *output_rgba, size_t output_size,
    int *out_width, int *out_height)
{
    /* ReDMCSB DUNVIEW.C G0219:1633, F0115:5319-5394 chooses
     * Screamer's M618+19 front and attack images, color 13 transparent. */
    if (aspect < CSB_V22_F31_SCREAMER_FRONT ||
        aspect > CSB_V22_F31_SCREAMER_ATTACK) return 0;
    return build_source_aspect(graphics, graphics_size,
                               palette_rgb6, 584u + 19u + (unsigned)aspect,
                               13u, output_rgba, output_size,
                               out_width, out_height);
}

int csb_v22_fmtowns_ghost_aspect_build(
    const uint8_t *graphics, size_t graphics_size,
    const uint8_t palette_rgb6[256][3],
    CSB_V22_F31_GhostAspect aspect,
    uint8_t *output_rgba, size_t output_size,
    int *out_width, int *out_height)
{
    /* ReDMCSB DUNVIEW.C G0219:1635, F0115:5319-5394 chooses
     * Ghost's M618+23 front and attack images, color 4 transparent. */
    if (aspect < CSB_V22_F31_GHOST_FRONT ||
        aspect > CSB_V22_F31_GHOST_ATTACK) return 0;
    return build_source_aspect(graphics, graphics_size,
                               palette_rgb6, 584u + 23u + (unsigned)aspect,
                               4u, output_rgba, output_size,
                               out_width, out_height);
}

int csb_v22_fmtowns_skeleton_aspect_build(
    const uint8_t *graphics, size_t graphics_size,
    const uint8_t palette_rgb6[256][3],
    CSB_V22_F31_SkeletonAspect aspect,
    uint8_t *output_rgba, size_t output_size,
    int *out_width, int *out_height)
{
    /* ReDMCSB DUNVIEW.C G0219:1639, F0115:5319-5394 chooses
     * Skeleton's M618+35 front/side/back/attack, color 4 transparent. */
    if (aspect < CSB_V22_F31_SKELETON_FRONT ||
        aspect > CSB_V22_F31_SKELETON_ATTACK) return 0;
    return build_source_aspect(graphics, graphics_size,
                               palette_rgb6, 584u + 35u + (unsigned)aspect,
                               4u, output_rgba, output_size,
                               out_width, out_height);
}

int csb_v22_fmtowns_stone_golem_aspect_build(
    const uint8_t *graphics, size_t graphics_size,
    const uint8_t palette_rgb6[256][3],
    CSB_V22_F31_StoneGolemAspect aspect,
    uint8_t *output_rgba, size_t output_size,
    int *out_width, int *out_height)
{
    /* ReDMCSB DUNVIEW.C G0219:1636, F0115:5319-5394 chooses
     * Stone Golem's M618+25 images, G0219 packed color 0x14 uses
     * low-nibble palette index 4 for transparency. */
    if (aspect < CSB_V22_F31_STONE_GOLEM_FRONT ||
        aspect > CSB_V22_F31_STONE_GOLEM_ATTACK) return 0;
    return build_source_aspect(graphics, graphics_size,
                               palette_rgb6, 584u + 25u + (unsigned)aspect,
                               4u, output_rgba, output_size,
                               out_width, out_height);
}

int csb_v22_fmtowns_black_flame_aspect_build(
    const uint8_t *graphics, size_t graphics_size,
    const uint8_t palette_rgb6[256][3],
    CSB_V22_F31_BlackFlameAspect aspect,
    uint8_t *output_rgba, size_t output_size,
    int *out_width, int *out_height)
{
    /* ReDMCSB DUNVIEW.C G0219:1638 selects M618+33 front/attack;
     * packed color 0x14 uses palette index 4 for transparency. */
    if (aspect < CSB_V22_F31_BLACK_FLAME_FRONT ||
        aspect > CSB_V22_F31_BLACK_FLAME_ATTACK) return 0;
    return build_source_aspect(graphics, graphics_size,
                               palette_rgb6, 584u + 33u + (unsigned)aspect,
                               4u, output_rgba, output_size,
                               out_width, out_height);
}

int csb_v22_fmtowns_couatl_aspect_build(
    const uint8_t *graphics, size_t graphics_size,
    const uint8_t palette_rgb6[256][3],
    CSB_V22_F31_CouatlAspect aspect,
    uint8_t *output_rgba, size_t output_size,
    int *out_width, int *out_height)
{
    /* ReDMCSB DUNVIEW.C G0219:1640 selects M618+39 front/side/back/
     * attack; packed color 0x1d uses low-nibble palette index 13. */
    if (aspect < CSB_V22_F31_COUATL_FRONT ||
        aspect > CSB_V22_F31_COUATL_ATTACK) return 0;
    return build_source_aspect(graphics, graphics_size,
                               palette_rgb6, 584u + 39u + (unsigned)aspect,
                               13u, output_rgba, output_size,
                               out_width, out_height);
}

int csb_v22_fmtowns_vexirk_aspect_build(
    const uint8_t *graphics, size_t graphics_size,
    const uint8_t palette_rgb6[256][3],
    CSB_V22_F31_VexirkAspect aspect,
    uint8_t *output_rgba, size_t output_size,
    int *out_width, int *out_height)
{
    /* ReDMCSB DUNVIEW.C G0219:1641 selects M618+43 front/side/back/
     * attack with palette index 4 transparent. */
    if (aspect < CSB_V22_F31_VEXIRK_FRONT ||
        aspect > CSB_V22_F31_VEXIRK_ATTACK) return 0;
    return build_source_aspect(graphics, graphics_size,
                               palette_rgb6, 584u + 43u + (unsigned)aspect,
                               4u, output_rgba, output_size,
                               out_width, out_height);
}

int csb_v22_fmtowns_magenta_worm_aspect_build(
    const uint8_t *graphics, size_t graphics_size,
    const uint8_t palette_rgb6[256][3],
    CSB_V22_F31_MagentaWormAspect aspect,
    uint8_t *output_rgba, size_t output_size,
    int *out_width, int *out_height)
{
    /* ReDMCSB DUNVIEW.C G0219:1642 selects M618+47 front/side/back/
     * attack; packed color 0x14 uses low-nibble palette index 4. */
    if (aspect < CSB_V22_F31_MAGENTA_WORM_FRONT ||
        aspect > CSB_V22_F31_MAGENTA_WORM_ATTACK) return 0;
    return build_source_aspect(graphics, graphics_size,
                               palette_rgb6, 584u + 47u + (unsigned)aspect,
                               4u, output_rgba, output_size,
                               out_width, out_height);
}

int csb_v22_fmtowns_trolin_aspect_build(
    const uint8_t *graphics, size_t graphics_size,
    const uint8_t palette_rgb6[256][3],
    CSB_V22_F31_TrolinAspect aspect,
    uint8_t *output_rgba, size_t output_size,
    int *out_width, int *out_height)
{
    /* ReDMCSB DUNVIEW.C G0219:1643 selects M618+51 front/side/back/
     * attack with palette index 4 transparent. */
    if (aspect < CSB_V22_F31_TROLIN_FRONT ||
        aspect > CSB_V22_F31_TROLIN_ATTACK) return 0;
    return build_source_aspect(graphics, graphics_size,
                               palette_rgb6, 584u + 51u + (unsigned)aspect,
                               4u, output_rgba, output_size,
                               out_width, out_height);
}

int csb_v22_fmtowns_giant_wasp_aspect_build(
    const uint8_t *graphics, size_t graphics_size,
    const uint8_t palette_rgb6[256][3],
    CSB_V22_F31_GiantWaspAspect aspect,
    uint8_t *output_rgba, size_t output_size,
    int *out_width, int *out_height)
{
    /* ReDMCSB DUNVIEW.C G0219:1644 selects M618+55 front/side/back/
     * attack; packed color 0x24 uses low-nibble palette index 4. */
    if (aspect < CSB_V22_F31_GIANT_WASP_FRONT ||
        aspect > CSB_V22_F31_GIANT_WASP_ATTACK) return 0;
    return build_source_aspect(graphics, graphics_size,
                               palette_rgb6, 584u + 55u + (unsigned)aspect,
                               4u, output_rgba, output_size,
                               out_width, out_height);
}

int csb_v22_fmtowns_animated_armour_aspect_build(
    const uint8_t *graphics, size_t graphics_size,
    const uint8_t palette_rgb6[256][3],
    CSB_V22_F31_AnimatedArmourAspect aspect,
    uint8_t *output_rgba, size_t output_size,
    int *out_width, int *out_height)
{
    /* ReDMCSB DUNVIEW.C G0219:1645 selects M618+59 front/side/back/
     * attack with palette index 4 transparent. */
    if (aspect < CSB_V22_F31_ANIMATED_ARMOUR_FRONT ||
        aspect > CSB_V22_F31_ANIMATED_ARMOUR_ATTACK) return 0;
    return build_source_aspect(graphics, graphics_size,
                               palette_rgb6, 584u + 59u + (unsigned)aspect,
                               4u, output_rgba, output_size,
                               out_width, out_height);
}

int csb_v22_fmtowns_water_elemental_aspect_build(
    const uint8_t *graphics, size_t graphics_size,
    const uint8_t palette_rgb6[256][3],
    CSB_V22_F31_WaterElementalAspect aspect,
    uint8_t *output_rgba, size_t output_size,
    int *out_width, int *out_height)
{
    /* ReDMCSB DUNVIEW.C G0219:1647 selects M618+67 front/attack
     * with palette index 4 transparent. */
    if (aspect < CSB_V22_F31_WATER_ELEMENTAL_FRONT ||
        aspect > CSB_V22_F31_WATER_ELEMENTAL_ATTACK) return 0;
    return build_source_aspect(graphics, graphics_size,
                               palette_rgb6, 584u + 67u + (unsigned)aspect,
                               4u, output_rgba, output_size,
                               out_width, out_height);
}

int csb_v22_fmtowns_oitu_aspect_build(
    const uint8_t *graphics, size_t graphics_size,
    const uint8_t palette_rgb6[256][3], CSB_V22_F31_OituAspect aspect,
    uint8_t *output_rgba, size_t output_size,
    int *out_width, int *out_height)
{
    /* ReDMCSB DUNVIEW.C G0219:1648 selects M618+69 front/side/back/
     * attack with palette index 4 transparent. */
    if (aspect < CSB_V22_F31_OITU_FRONT ||
        aspect > CSB_V22_F31_OITU_ATTACK) return 0;
    return build_source_aspect(graphics, graphics_size,
                               palette_rgb6, 584u + 69u + (unsigned)aspect,
                               4u, output_rgba, output_size,
                               out_width, out_height);
}

int csb_v22_fmtowns_zytaz_aspect_build(
    const uint8_t *graphics, size_t graphics_size,
    const uint8_t palette_rgb6[256][3], int bitmap_offset,
    uint8_t *output_rgba, size_t output_size,
    int *out_width, int *out_height)
{
    /* DUNVIEW.C G0219:1646 gives offset 63 and transparency D.
     * Keep indices 9 and A on the active map palette (line 1748). */
    if (bitmap_offset < 0 || bitmap_offset > 3) return 0;
    return build_source_aspect(graphics, graphics_size, palette_rgb6,
                               584u + 63u + (unsigned)bitmap_offset, 13,
                               output_rgba, output_size, out_width, out_height);
}

int csb_v22_fmtowns_demon_aspect_build(
    const uint8_t *graphics, size_t graphics_size,
    const uint8_t palette_rgb6[256][3], CSB_V22_F31_DemonAspect aspect,
    uint8_t *output_rgba, size_t output_size,
    int *out_width, int *out_height)
{
    /* ReDMCSB DUNVIEW.C G0219:1649 selects M618+73 front/side/back/
     * attack with palette index 4 transparent. */
    if (aspect < CSB_V22_F31_DEMON_FRONT ||
        aspect > CSB_V22_F31_DEMON_ATTACK) return 0;
    return build_source_aspect(graphics, graphics_size,
                               palette_rgb6, 584u + 73u + (unsigned)aspect,
                               4u, output_rgba, output_size,
                               out_width, out_height);
}

int csb_v22_fmtowns_lord_chaos_aspect_build(
    const uint8_t *graphics, size_t graphics_size,
    const uint8_t palette_rgb6[256][3],
    CSB_V22_F31_LordChaosAspect aspect,
    uint8_t *output_rgba, size_t output_size,
    int *out_width, int *out_height)
{
    /* ReDMCSB DUNVIEW.C G0219:1650 selects M618+77 front/side/back/
     * attack with palette index 4 transparent. */
    if (aspect < CSB_V22_F31_LORD_CHAOS_FRONT ||
        aspect > CSB_V22_F31_LORD_CHAOS_ATTACK) return 0;
    return build_source_aspect(graphics, graphics_size,
                               palette_rgb6, 584u + 77u + (unsigned)aspect,
                               4u, output_rgba, output_size,
                               out_width, out_height);
}

int csb_v22_fmtowns_red_dragon_aspect_build(
    const uint8_t *graphics, size_t graphics_size,
    const uint8_t palette_rgb6[256][3],
    CSB_V22_F31_RedDragonAspect aspect,
    uint8_t *output_rgba, size_t output_size,
    int *out_width, int *out_height)
{
    /* ReDMCSB DUNVIEW.C G0219:1651 selects M618+81 front/side/back/
     * attack with palette index 4 transparent. */
    if (aspect < CSB_V22_F31_RED_DRAGON_FRONT ||
        aspect > CSB_V22_F31_RED_DRAGON_ATTACK) return 0;
    return build_source_aspect(graphics, graphics_size,
                               palette_rgb6, 584u + 81u + (unsigned)aspect,
                               4u, output_rgba, output_size,
                               out_width, out_height);
}

int csb_v22_fmtowns_grey_lord_aspect_build(
    const uint8_t *graphics, size_t graphics_size,
    const uint8_t palette_rgb6[256][3],
    CSB_V22_F31_GreyLordAspect aspect,
    uint8_t *output_rgba, size_t output_size,
    int *out_width, int *out_height)
{
    /* ReDMCSB DUNVIEW.C G0219:1653 selects M618+86 front only;
     * palette index 4 is transparent. */
    if (aspect != CSB_V22_F31_GREY_LORD_FRONT) return 0;
    return build_source_aspect(graphics, graphics_size,
                               palette_rgb6, 584u + 86u,
                               4u, output_rgba, output_size,
                               out_width, out_height);
}

int csb_v22_fmtowns_lord_order_placeholder_valid(
    const uint8_t *graphics, size_t graphics_size)
{
    uint8_t indexed[9];
    CSB_V1_FmtownsItemDecodeReceipt receipt;
    /* DUNVIEW.C G0219:1652 and DEFS.H M618:2392 select M618+85.
     * The F31 image is a 3x3 transparent placeholder. G670 belongs
     * to C26 and cannot supply authentic C25 colors or geometry. */
    if (!graphics || !csb_v1_fmtowns_graphics_decode_item(
            graphics, graphics_size, 584u + 85u, indexed,
            sizeof(indexed), &receipt) ||
        receipt.width != 3 || receipt.height != 3 ||
        receipt.pixel_count != sizeof(indexed)) return 0;
    for (size_t i = 0; i < sizeof(indexed); ++i)
        if (indexed[i] != 4u) return 0;
    return 1;
}

int csb_v22_fmtowns_giant_scorpion_aspect_build(
    const uint8_t *graphics, size_t graphics_size,
    const uint8_t palette_rgb6[256][3],
    CSB_V22_F31_GiantScorpionAspect aspect,
    uint8_t *output_rgba, size_t output_size,
    int *out_width, int *out_height)
{
    /* ReDMCSB DUNVIEW.C G0219:1627 selects M618+0 front/side/back/
     * attack; packed 0x1D uses palette index 13 as transparent. */
    if (aspect < CSB_V22_F31_GIANT_SCORPION_FRONT ||
        aspect > CSB_V22_F31_GIANT_SCORPION_ATTACK) return 0;
    return build_source_aspect(graphics, graphics_size,
                               palette_rgb6, 584u + (unsigned)aspect,
                               13u, output_rgba, output_size,
                               out_width, out_height);
}

int csb_v22_fmtowns_swamp_slime_aspect_build(
    const uint8_t *graphics, size_t graphics_size,
    const uint8_t palette_rgb6[256][3],
    CSB_V22_F31_SwampSlimeAspect aspect,
    uint8_t *output_rgba, size_t output_size,
    int *out_width, int *out_height)
{
    /* ReDMCSB DUNVIEW.C G0219:1628 selects M618+4 front/attack;
     * packed 0x0B uses palette index 11 as transparent. */
    if (aspect < CSB_V22_F31_SWAMP_SLIME_FRONT ||
        aspect > CSB_V22_F31_SWAMP_SLIME_ATTACK) return 0;
    return build_source_aspect(graphics, graphics_size,
                               palette_rgb6, 584u + 4u + (unsigned)aspect,
                               11u, output_rgba, output_size,
                               out_width, out_height);
}

int csb_v22_fmtowns_giggler_aspect_build(
    const uint8_t *graphics, size_t graphics_size,
    const uint8_t palette_rgb6[256][3],
    CSB_V22_F31_GigglerAspect aspect,
    uint8_t *output_rgba, size_t output_size,
    int *out_width, int *out_height)
{
    /* ReDMCSB DUNVIEW.C G0219:1629 selects M618+6 front/side/back;
     * packed 0x0B uses palette index 11 as transparent. */
    if (aspect < CSB_V22_F31_GIGGLER_FRONT ||
        aspect > CSB_V22_F31_GIGGLER_BACK) return 0;
    return build_source_aspect(graphics, graphics_size,
                               palette_rgb6, 584u + 6u + (unsigned)aspect,
                               11u, output_rgba, output_size,
                               out_width, out_height);
}

int csb_v22_fmtowns_wizard_eye_aspect_build(
    const uint8_t *graphics, size_t graphics_size,
    const uint8_t palette_rgb6[256][3],
    CSB_V22_F31_WizardEyeAspect aspect,
    uint8_t *output_rgba, size_t output_size,
    int *out_width, int *out_height)
{
    /* ReDMCSB DUNVIEW.C G0219:1630 selects M618+10 front/attack;
     * packed 0x24 uses palette index 4 as transparent. */
    if (aspect < CSB_V22_F31_WIZARD_EYE_FRONT ||
        aspect > CSB_V22_F31_WIZARD_EYE_ATTACK) return 0;
    return build_source_aspect(graphics, graphics_size,
                               palette_rgb6, 584u + 10u + (unsigned)aspect,
                               4u, output_rgba, output_size,
                               out_width, out_height);
}

int csb_v22_fmtowns_pain_rat_aspect_build(
    const uint8_t *graphics, size_t graphics_size,
    const uint8_t palette_rgb6[256][3],
    CSB_V22_F31_PainRatAspect aspect,
    uint8_t *output_rgba, size_t output_size,
    int *out_width, int *out_height)
{
    /* ReDMCSB DUNVIEW.C G0219:1631 selects M618+12 front/side/back/
     * attack; packed 0x14 uses palette index 4 as transparent. */
    if (aspect < CSB_V22_F31_PAIN_RAT_FRONT ||
        aspect > CSB_V22_F31_PAIN_RAT_ATTACK) return 0;
    return build_source_aspect(graphics, graphics_size,
                               palette_rgb6, 584u + 12u + (unsigned)aspect,
                               4u, output_rgba, output_size,
                               out_width, out_height);
}

int csb_v22_fmtowns_scroll_build(
    const uint8_t *graphics, size_t graphics_size,
    const uint8_t palette_rgb6[256][3],
    uint8_t *output_rgba, size_t output_size,
    int *out_width, int *out_height)
{
    /* ReDMCSB DUNGEON.C F0141:1136-1162 maps C07 to scroll object info;
     * DUNVIEW.C F0115:4854-4874 selects native graphic 500 and blits
     * with color 10 transparent in F31 MEDIA720. */
    return csb_v22_fmtowns_floor_object_build(
        graphics, graphics_size, palette_rgb6, 7, 0, output_rgba,
        output_size, out_width, out_height);
}

int csb_v22_fmtowns_potion_build(
    const uint8_t *graphics, size_t graphics_size,
    const uint8_t palette_rgb6[256][3], int subtype,
    uint8_t *output_rgba, size_t output_size,
    int *out_width, int *out_height)
{
    /* ReDMCSB DUNGEON.C F0141:1157-1159 selects potion object info;
     * DUNVIEW.C F0115:4927-4933 maps its G0209 aspect to the native
     * bitmap. The V1 F0115 mapper preserves those source table rows. */
    return csb_v22_fmtowns_floor_object_build(
        graphics, graphics_size, palette_rgb6, 8, subtype, output_rgba,
        output_size, out_width, out_height);
}

int csb_v22_fmtowns_chest_build(
    const uint8_t *graphics, size_t graphics_size,
    const uint8_t palette_rgb6[256][3],
    uint8_t *output_rgba, size_t output_size,
    int *out_width, int *out_height)
{
    /* ReDMCSB DUNGEON.C F0141:1152-1154 selects C09 container info;
     * DUNVIEW.C G0209:1424 and F0115:4927-4935 use native item 498
     * for the floor chest, with color 10 transparent. */
    return csb_v22_fmtowns_floor_object_build(
        graphics, graphics_size, palette_rgb6, 9, 0, output_rgba,
        output_size, out_width, out_height);
}

int csb_v22_fmtowns_floor_object_build(
    const uint8_t *graphics, size_t graphics_size,
    const uint8_t palette_rgb6[256][3], int thing_type, int subtype,
    uint8_t *output_rgba, size_t output_size,
    int *out_width, int *out_height)
{
    int item;
    /* ReDMCSB DUNGEON.C F0141:1136-1168 maps C05..C10 subtype to
     * G0237 object info; DUNVIEW.C F0115:4927-4935 then selects the
     * G0209 native bitmap at M612=498. The V1 F0115 mapper preserves
     * that source table for all floor object families. */
    if (thing_type < 5 || thing_type > 10 || subtype < 0) return 0;
    item = csb_v1_viewport_f0115_first_object_native_graphic_pc34(
        thing_type, subtype);
    if (item < 498 || item > 583) return 0;
    return build_source_aspect(graphics, graphics_size, palette_rgb6,
                               (unsigned)item, 10u, output_rgba,
                               output_size, out_width, out_height);
}

int csb_v22_fmtowns_explosion_aspect_build(
    const uint8_t *graphics, size_t graphics_size,
    const uint8_t palette_rgb6[256][3], int aspect,
    uint8_t *output_rgba, size_t output_size,
    int *out_width, int *out_height)
{
    /* ReDMCSB DEFS.H:2389 sets F31 M614 to 486; DUNVIEW.C
     * F0115:5955-5964,6020 selects fire/spell/poison/smoke. F0114:
     * 4525-4542 reuses poison's native pixels for smoke with G0212's
     * F31 palette remap at DUNVIEW.C:1533. F0115:6193 masks index 10. */
    static const uint8_t smoke_palette_change[16] = {
        0, 1, 2, 3, 4, 5, 12, 1, 8, 9, 10, 11, 12, 13, 14, 15
    };
    if (aspect < 0 || aspect > 3) return 0;
    return build_source_aspect_with_palette_change(
        graphics, graphics_size, palette_rgb6,
        (unsigned)(486 + (aspect < 3 ? aspect : 2)), 10u,
        aspect == 3 ? smoke_palette_change : NULL,
        output_rgba, output_size, out_width, out_height);
}

int csb_v22_fmtowns_explosion_pattern_build(
    const uint8_t *graphics, size_t graphics_size,
    const uint8_t palette_rgb6[256][3], int aspect, int attack,
    uint8_t *output_rgba, size_t output_size,
    int *out_width, int *out_height)
{
    /* ReDMCSB DEFS.H:2390 M636=489; DUNVIEW.C F0115:6025-6054
     * remaps smoke to poison, then selects one of three images by
     * Attack>>5 (0, 1..3, 4..7). F0133 masks color 10. */
    static const uint8_t smoke_palette_change[16] = {
        0, 1, 2, 3, 4, 5, 12, 1, 8, 9, 10, 11, 12, 13, 14, 15
    };
    unsigned image;
    if (aspect < 0 || aspect > 3 || attack < 0 || attack > 255) return 0;
    image = 489u + (unsigned)(aspect < 3 ? aspect : 2) * 3u;
    if (attack >= 32) ++image;
    if (attack >= 128) ++image;
    return build_source_aspect_with_palette_change(
        graphics, graphics_size, palette_rgb6, image, 10u,
        aspect == 3 ? smoke_palette_change : NULL,
        output_rgba, output_size, out_width, out_height);
}

int csb_v22_fmtowns_explosion_pattern_fill(
    const uint8_t *graphics, size_t graphics_size,
    const uint8_t palette_rgb6[256][3], int aspect, int attack,
    int last_unit, int first_unit, uint8_t *output_rgba,
    size_t output_size, int *out_width, int *out_height)
{
    enum { VIEW_WIDTH = 224, VIEW_HEIGHT = 136 };
    uint8_t source_rgba[CSB_V22_F31_MUMMY_MAX_RGBA_BYTES];
    uint8_t indexed[CSB_V22_F31_MUMMY_MAX_RGBA_BYTES / 4];
    CSB_V1_FmtownsItemDecodeReceipt receipt;
    unsigned image, period, start;
    size_t pixel;
    int width, height;
    /* ReDMCSB BLITMASK.C F0133:1114-1176 strips color 10 to zero,
     * starts at FirstUnitIndex*8 packed bytes, then repeats the first
     * LastUnitIndex*8 bytes across the F31 224x136 viewport. Each byte
     * contains two pixels. DUNVIEW.C F0115:6065 selects 87..90 and
     * 0..63 respectively. Expose both random choices explicitly. */
    if (!output_rgba || !out_width || !out_height ||
        last_unit < 87 || last_unit > 90 ||
        first_unit < 0 || first_unit > 63 ||
        output_size < (size_t)VIEW_WIDTH * VIEW_HEIGHT * 4u ||
        !csb_v22_fmtowns_explosion_pattern_build(
            graphics, graphics_size, palette_rgb6, aspect, attack,
            source_rgba, sizeof(source_rgba), &width, &height)) return 0;
    image = 489u + (unsigned)(aspect < 3 ? aspect : 2) * 3u;
    if (attack >= 32) ++image;
    if (attack >= 128) ++image;
    if (!csb_v1_fmtowns_graphics_decode_item(
            graphics, graphics_size, (uint16_t)image,
            indexed, sizeof(indexed), &receipt) ||
        receipt.width != width || receipt.height != height ||
        receipt.pixel_count < (size_t)last_unit * 16u) return 0;
    period = (unsigned)last_unit * 16u;
    start = (unsigned)first_unit * 16u;
    for (pixel = 0; pixel < (size_t)VIEW_WIDTH * VIEW_HEIGHT; ++pixel) {
        size_t source = (start + pixel) % period;
        memcpy(output_rgba + pixel * 4u, source_rgba + source * 4u, 4u);
        if (indexed[source] == 0u || indexed[source] == 10u)
            output_rgba[pixel * 4u + 3u] = 0u;
    }
    *out_width = VIEW_WIDTH;
    *out_height = VIEW_HEIGHT;
    return 1;
}

static int f31_field_fill(
    const uint8_t *graphics, size_t graphics_size,
    const uint8_t palette_rgb6[256][3], unsigned graphic,
    int last_unit_base, int left, int top, int width, int height,
    int last_unit_delta, int first_unit,
    uint8_t *output_rgba, size_t output_size)
{
    enum { WIDTH = 224, HEIGHT = 136, FIELD_PIXELS = 32 * 32 };
    uint8_t indexed[FIELD_PIXELS], colors[16][4];
    CSB_V1_FmtownsItemDecodeReceipt receipt;
    int period, start;
    /* ReDMCSB DUNVIEW.C G2035 and G0188 select the D0C and D1C
     * field aspects without a mask, using transparent color 10.
     * F0113 chooses 0..1 and 0..31; BLITMASK.C F0133 repeats the
     * packed source stream at the last-unit boundary. F0132 also
     * leaves black transparent in the final viewport blit. */
    if (!graphics || !palette_rgb6 || !output_rgba ||
        output_size < (size_t)WIDTH * HEIGHT * 4u ||
        last_unit_delta < 0 || last_unit_delta > 1 ||
        first_unit < 0 || first_unit > 31 ||
        !csb_v1_fmtowns_graphics_decode_item(graphics, graphics_size,
            (uint16_t)graphic, indexed, sizeof(indexed), &receipt) ||
        receipt.width != 32 || receipt.height != 32 ||
        receipt.pixel_count != FIELD_PIXELS) return 0;
    for (int color = 0; color < 16; ++color) {
        for (int channel = 0; channel < 3; ++channel) {
            unsigned component = palette_rgb6[color][channel];
            if (component > 63u) return 0;
            /* The field is a final screen overlay in sRGB. Avoid the
             * linear-light round trip used for lit 3D materials. */
            colors[color][channel] = (uint8_t)((component * 255u + 31u) / 63u);
        }
        colors[color][3] = color == 0 || color == 10 ? 0u : 255u;
    }
    for (int pixel = 0; pixel < FIELD_PIXELS; ++pixel)
        if (indexed[pixel] >= 16u) return 0;
    period = (last_unit_base + last_unit_delta) * 16;
    start = first_unit * 16;
    memset(output_rgba, 0, (size_t)WIDTH * HEIGHT * 4u);
    for (int y = 0; y < height; ++y)
        for (int x = 0; x < width; ++x) {
            /* F31 M103 pads temporary bitmap rows to 32 pixels. */
            int source = (start + y * ((width + 31) & ~31) + x) % period;
            size_t destination = ((size_t)(top + y) * WIDTH + left + x) * 4u;
            memcpy(output_rgba + destination, colors[indexed[source]], 4u);
        }
    return 1;
}

int csb_v22_fmtowns_fluxcage_fill(
    const uint8_t *graphics, size_t graphics_size,
    const uint8_t palette_rgb6[256][3], int last_unit_delta, int first_unit,
    uint8_t *output_rgba, size_t output_size)
{
    return f31_field_fill(graphics, graphics_size, palette_rgb6, 77u,
        59, 0, 0, 224, 136, last_unit_delta, first_unit, output_rgba, output_size);
}

int csb_v22_fmtowns_teleporter_fill(
    const uint8_t *graphics, size_t graphics_size,
    const uint8_t palette_rgb6[256][3], int last_unit_delta, int first_unit,
    uint8_t *output_rgba, size_t output_size)
{
    return f31_field_fill(graphics, graphics_size, palette_rgb6, 76u,
        59, 0, 0, 224, 136, last_unit_delta, first_unit, output_rgba, output_size);
}

int csb_v22_fmtowns_teleporter_d1c_fill(
    const uint8_t *graphics, size_t graphics_size,
    const uint8_t palette_rgb6[256][3], int last_unit_delta, int first_unit,
    uint8_t *output_rgba, size_t output_size)
{
    /* DUNVIEW.C G2035 selects aspect 10 for D1C. G0188 gives
     * 61 units without a mask. F0124 uses C712, the 32,9,160,111
     * wall zone. F0133 packs the selected rectangle before blitting. */
    return f31_field_fill(graphics, graphics_size, palette_rgb6, 76u,
        61, 32, 9, 160, 111, last_unit_delta, first_unit, output_rgba, output_size);
}

int csb_v22_fmtowns_fluxcage_d1c_fill(
    const uint8_t *graphics, size_t graphics_size,
    const uint8_t palette_rgb6[256][3], int last_unit_delta, int first_unit,
    uint8_t *output_rgba, size_t output_size)
{
    /* F0115:6199-6219 increments the selected field graphic for fluxcage. */
    return f31_field_fill(graphics, graphics_size, palette_rgb6, 77u,
        61, 32, 9, 160, 111, last_unit_delta, first_unit, output_rgba, output_size);
}

static int f31_side_field_fill(
    const uint8_t *graphics, size_t graphics_size,
    const uint8_t palette_rgb6[256][3], unsigned graphic, int depth,
    int side, int last_unit_delta,
    int first_unit, uint8_t *output_rgba, size_t output_size)
{
    uint8_t mask[60 * 111];
    CSB_V1_FmtownsItemDecodeReceipt receipt;
    int width = depth == 5 ? 8 : depth == 4 ? 36 : depth == 3 ? 83 : depth == 2 ? 78 : depth == 1 ? 60 : 33;
    int height = depth == 5 ? 52 : depth == 4 || depth == 3 ? 49 : depth == 2 ? 74 : depth == 1 ? 111 : 136;
    int inset = depth == 3 ? 7 : 0;
    int left = side < 0 ? inset : 224 - inset - width;
    int top = depth == 5 ? 24 : depth == 4 || depth == 3 ? 25 : depth == 2 ? 19 : depth == 1 ? 9 : 0;
    /* ReDMCSB DUNVIEW.C F0113/F0676-F0679: depth 4 and 5 here
     * designate the outer D3 and D2 zones. F0113 flips the left mask
     * for D3L/R and the right mask for the other side zones.
     * F0132 treats white as transparent and the final blit treats
     * black as transparent. */
    if ((side != -1 && side != 1) || !graphics ||
        !csb_v1_fmtowns_graphics_decode_item(graphics, graphics_size,
            (uint16_t)(depth == 5 ? 72 : depth == 4 ? 70 : depth == 3 ? 71 : depth == 2 ? 73 : depth == 1 ? 74 : 75), mask, sizeof(mask), &receipt) ||
        receipt.width != width || receipt.height != height) return 0;
    for (int p = 0; p < width * height; ++p)
        if (mask[p] != 0 && mask[p] != 15) return 0;
    if (!f31_field_fill(graphics, graphics_size, palette_rgb6, graphic,
            63, left, top, width, height, last_unit_delta,
            first_unit, output_rgba, output_size)) return 0;
    for (int y = 0; y < height; ++y)
        for (int x = 0; x < width; ++x) {
            int mask_x = (side < 0) != (depth == 3) ? x : width - 1 - x;
            if (mask[y * width + mask_x] == 0) {
                size_t p = ((size_t)(y + top) * 224u +
                    (size_t)(x + left)) * 4u;
                output_rgba[p + 3u] = 0;
            }
        }
    return 1;
}

int csb_v22_fmtowns_teleporter_d1_side_fill(
    const uint8_t *graphics, size_t graphics_size,
    const uint8_t palette_rgb6[256][3], int side, int last_unit_delta,
    int first_unit, uint8_t *output_rgba, size_t output_size)
{
    return f31_side_field_fill(graphics, graphics_size, palette_rgb6,
        76u, 1, side, last_unit_delta, first_unit, output_rgba, output_size);
}

int csb_v22_fmtowns_fluxcage_d1_side_fill(
    const uint8_t *graphics, size_t graphics_size,
    const uint8_t palette_rgb6[256][3], int side, int last_unit_delta,
    int first_unit, uint8_t *output_rgba, size_t output_size)
{
    return f31_side_field_fill(graphics, graphics_size, palette_rgb6,
        77u, 1, side, last_unit_delta, first_unit, output_rgba, output_size);
}

int csb_v22_fmtowns_teleporter_d0_side_fill(
    const uint8_t *graphics, size_t graphics_size,
    const uint8_t palette_rgb6[256][3], int side, int last_unit_delta,
    int first_unit, uint8_t *output_rgba, size_t output_size)
{
    return f31_side_field_fill(graphics, graphics_size, palette_rgb6,
        76u, 0, side, last_unit_delta, first_unit, output_rgba, output_size);
}

int csb_v22_fmtowns_fluxcage_d0_side_fill(
    const uint8_t *graphics, size_t graphics_size,
    const uint8_t palette_rgb6[256][3], int side, int last_unit_delta,
    int first_unit, uint8_t *output_rgba, size_t output_size)
{
    return f31_side_field_fill(graphics, graphics_size, palette_rgb6,
        77u, 0, side, last_unit_delta, first_unit, output_rgba, output_size);
}

int csb_v22_fmtowns_outer_field_fill(
    const uint8_t *graphics, size_t graphics_size,
    const uint8_t palette_rgb6[256][3], int depth, int fluxcage, int side,
    int last_unit_delta, int first_unit, uint8_t *output_rgba, size_t output_size)
{
    /* F0676-F0679 use C702/C703 and C707/C708. D2 outer
     * squares do not call F0115 and therefore do not draw fluxcages. */
    if ((depth != 2 && depth != 3) || (fluxcage != 0 && fluxcage != 1) ||
        (depth == 2 && fluxcage)) return 0;
    return f31_side_field_fill(graphics, graphics_size, palette_rgb6,
        fluxcage ? 77u : 76u, depth == 2 ? 5 : 4, side,
        last_unit_delta, first_unit, output_rgba, output_size);
}

int csb_v22_fmtowns_d3_field_fill(
    const uint8_t *graphics, size_t graphics_size,
    const uint8_t palette_rgb6[256][3], int fluxcage, int side,
    int last_unit_delta, int first_unit, uint8_t *output_rgba, size_t output_size)
{
    /* G0188 aspects 2..4 and F0118/F0116/F0117 select D3C/L/R.
     * The D3 sides use the flipped/unflipped C071 mask respectively. */
    if ((fluxcage != 0 && fluxcage != 1) || side < -1 || side > 1) return 0;
    if (side == 0)
        return f31_field_fill(graphics, graphics_size, palette_rgb6,
            fluxcage ? 77u : 76u, 63, 77, 25, 70, 49,
            last_unit_delta, first_unit, output_rgba, output_size);
    return f31_side_field_fill(graphics, graphics_size, palette_rgb6,
        fluxcage ? 77u : 76u, 3, side, last_unit_delta, first_unit,
        output_rgba, output_size);
}

int csb_v22_fmtowns_d2_side_field_fill(
    const uint8_t *graphics, size_t graphics_size,
    const uint8_t palette_rgb6[256][3], int fluxcage, int side,
    int last_unit_delta, int first_unit, uint8_t *output_rgba, size_t output_size)
{
    /* F0113 uses mask C073 for G0188 aspects 8 and 9.
     * F0122/F0123 select the C710/C711 field zones. */
    if (fluxcage != 0 && fluxcage != 1) return 0;
    return f31_side_field_fill(graphics, graphics_size, palette_rgb6,
        fluxcage ? 77u : 76u, 2, side, last_unit_delta, first_unit,
        output_rgba, output_size);
}

int csb_v22_fmtowns_d2c_field_fill(
    const uint8_t *graphics, size_t graphics_size,
    const uint8_t palette_rgb6[256][3], int fluxcage, int last_unit_delta,
    int first_unit, uint8_t *output_rgba, size_t output_size)
{
    /* F0121 uses C709 for D2C. G0188 aspect 7 has no mask and
     * selects 60 source units before the optional random increment. */
    if (fluxcage != 0 && fluxcage != 1) return 0;
    return f31_field_fill(graphics, graphics_size, palette_rgb6,
        fluxcage ? 77u : 76u, 60, 59, 19, 106, 74,
        last_unit_delta, first_unit, output_rgba, output_size);
}

int csb_v22_fmtowns_fireball_projectile_build(
    const uint8_t *graphics, size_t graphics_size,
    const uint8_t palette_rgb6[256][3],
    uint8_t *output_rgba, size_t output_size,
    int *out_width, int *out_height)
{
    /* ReDMCSB DUNGEON.C F0142:1165-1190 maps pseudo-Thing 0xff80
     * to projectile aspect 10. DUNVIEW.C G0210:1511-1527 gives that
     * aspect relative graphic 28 and GraphicInfo 0x0103 (no rotated
     * image); DEFS.H:2388 sets F31 M613 to 454. F0115:5691-5694 selects
     * the native image and F0115:5879-5883 masks palette index 10. */
    return csb_v22_fmtowns_pseudo_projectile_build(
        graphics, graphics_size, palette_rgb6, 0xff80u,
        output_rgba, output_size, out_width, out_height);
}

int csb_v22_fmtowns_pseudo_projectile_build(
    const uint8_t *graphics, size_t graphics_size,
    const uint8_t palette_rgb6[256][3], uint16_t slot,
    uint8_t *output_rgba, size_t output_size,
    int *out_width, int *out_height)
{
    unsigned item;
    /* ReDMCSB DUNGEON.C F0142:1165-1218 selects aspects 10..13
     * for these pseudo-Things. DUNVIEW.C G0210:1511-1527 makes all
     * four nonrotating (GraphicInfo 0x0103), relative images 28..31.
     * DEFS.H:2388 sets F31 M613=454. Lightning (0xff82) selects a
     * rotating aspect 3 and requires a separate direction route. */
    switch (slot) {
    case 0xff80u: item = 482u; break;
    case 0xff81u: item = 484u; break;
    case 0xff83u:
    case 0xff84u: item = 483u; break;
    case 0xff86u:
    case 0xff87u: item = 485u; break;
    default: return 0;
    }
    return build_source_aspect(graphics, graphics_size, palette_rgb6,
                               item, 10u, output_rgba, output_size,
                               out_width, out_height);
}

int csb_v22_fmtowns_lightning_projectile_build(
    const uint8_t *graphics, size_t graphics_size,
    const uint8_t palette_rgb6[256][3], int image_delta,
    uint8_t *output_rgba, size_t output_size,
    int *out_width, int *out_height)
{
    /* ReDMCSB DUNGEON.C F0142:1181-1188 selects lightning aspect 3.
     * DUNVIEW.C G0210:1511-1518 gives native image delta 9 with a
     * second orientation image; DEFS.H:2388 sets F31 M613=454 and
     * F0115:5879-5883 masks source index 10. */
    if (image_delta < 0 || image_delta > 1) return 0;
    return build_source_aspect(graphics, graphics_size, palette_rgb6,
                               (unsigned)(463 + image_delta), 10u,
                               output_rgba, output_size,
                               out_width, out_height);
}

int csb_v22_fmtowns_weapon_projectile_build(
    const uint8_t *graphics, size_t graphics_size,
    const uint8_t palette_rgb6[256][3], int native_graphic,
    uint8_t *output_rgba, size_t output_size,
    int *out_width, int *out_height)
{
    /* ReDMCSB DEFS.H M613 starts at F31 native item 454.
     * Weapon G0210 aspects occupy the source images before the spells. */
    if (native_graphic < 454 || native_graphic >= 482) return 0;
    return build_source_aspect(graphics, graphics_size, palette_rgb6,
        (unsigned)native_graphic, 10u, output_rgba, output_size,
        out_width, out_height);
}

int csb_v22_fmtowns_mummy_front_build(
    const uint8_t *graphics, size_t graphics_size,
    const uint8_t palette_rgb6[256][3],
    uint8_t *output_rgba, size_t output_size)
{
    uint8_t candidate[CSB_V22_F31_MUMMY_FRONT_RGBA_BYTES];
    int width, height;
    if (!output_rgba || output_size < sizeof(candidate) ||
        !csb_v22_fmtowns_mummy_aspect_build(
            graphics, graphics_size, palette_rgb6,
            CSB_V22_F31_MUMMY_FRONT, candidate, sizeof(candidate),
            &width, &height) ||
        width != CSB_V22_F31_MUMMY_FRONT_WIDTH ||
        height != CSB_V22_F31_MUMMY_FRONT_HEIGHT) return 0;
    memcpy(output_rgba, candidate, sizeof(candidate));
    return 1;
}
