#include "csb_v1_f0093_replacement_palette_pc34_compat.h"

#include <string.h>

static const char s_source_evidence[] =
    "ReDMCSB DUNVIEW.C F0093 lines 1996-2024: replacement set copies six "
    "dungeon-view palette rows plus D2/D3 remaps; DUNVIEW.C lines 2805-2815: "
    "restore slots 9/10 then walk CurrentMapAllowedCreatureTypes in map order; "
    "DEFS.H lines 1980-1984, 2013-2019: replacement-set shape and nibble selectors.";

/* ReDMCSB DUNVIEW.C G0219:1625-1651. F0093 must inspect every creature
 * permitted by the current map, not just the creature being drawn. */
static const CSB_V1_F0093CreatureAspectPc34 s_pc34_creature_aspects[] = {
    {0x01u}, {0x20u}, {0x00u}, {0x31u}, {0x34u}, {0x34u}, {0x00u},
    {0x00u}, {0x00u}, {0x00u}, {0x00u}, {0x00u}, {0x00u}, {0x20u},
    {0x30u}, {0x78u}, {0x65u}, {0x00u}, {0x00u}, {0xA9u}, {0x65u},
    {0xA9u}, {0xCBu}, {0x00u}, {0xCBu}, {0xCBu}, {0xCBu}
};

/* ReDMCSB DUNVIEW.C G0220:1705-1720 (MEDIA351 PC CSB table). */
static const CSB_V1_F0093ReplacementColorSetPc34 s_pc34_replacement_sets[] = {
    {{0x0CA0u,0x0A80u,0x0860u,0x0640u,0x0420u,0x0200u},9u,9u},
    {{0x0060u,0x0040u,0x0020u,0x0000u,0x0000u,0x0000u},0u,0u},
    {{0x0860u,0x0640u,0x0420u,0x0200u,0x0000u,0x0000u},10u,10u},
    {{0x0640u,0x0420u,0x0200u,0x0000u,0x0000u,0x0000u},9u,0u},
    {{0x000Au,0x0008u,0x0006u,0x0004u,0x0002u,0x0000u},9u,10u},
    {{0x0008u,0x0006u,0x0004u,0x0002u,0x0000u,0x0000u},10u,0u},
    {{0x0808u,0x0606u,0x0404u,0x0202u,0x0000u,0x0000u},9u,0u},
    {{0x0A0Au,0x0808u,0x0606u,0x0404u,0x0202u,0x0000u},10u,9u},
    {{0x0FA0u,0x0C80u,0x0A60u,0x0840u,0x0620u,0x0400u},10u,5u},
    {{0x0F80u,0x0C60u,0x0A40u,0x0820u,0x0600u,0x0200u},5u,7u},
    {{0x0800u,0x0600u,0x0400u,0x0200u,0x0000u,0x0000u},10u,12u},
    {{0x0600u,0x0400u,0x0200u,0x0000u,0x0000u,0x0000u},12u,0u},
    {{0x0C86u,0x0A64u,0x0842u,0x0620u,0x0400u,0x0200u},10u,5u}
};

/* ReDMCSB DUNVIEW.C:1724-1736 documents the Atari ST values and
 * DUNVIEW.C:G2025/F0695 provides the version-3 Amiga/FM Towns family. Both
 * store native colour selectors that decode to this same 0..15 host-indexed
 * table. Only set 9/10 differs from PC in a way that affects the live F0093
 * D2/D3 mapping, but retaining all entries makes the source-family selection
 * explicit and prevents a future fallback. */
static const uint8_t s_non_pc_d2_replacement_colors[] = {
    9u, 0u, 10u, 9u, 9u, 10u, 9u, 10u, 10u, 5u, 10u, 12u, 10u
};
static const uint8_t s_non_pc_d3_replacement_colors[] = {
    9u, 0u, 10u, 0u, 10u, 0u, 0u, 9u, 5u, 3u, 10u, 0u, 5u
};

static uint8_t replacement_color_for_profile(
    const CSB_V1_F0093Graphics558ReceiptPc34 *graphics,
    CSB_V1_F0093PaletteProfilePc34 profile,
    uint8_t set_index,
    int use_d3)
{
    if (profile == CSB_V1_F0093_PALETTE_PROFILE_ATARI_ST ||
        profile == CSB_V1_F0093_PALETTE_PROFILE_VERSION3_F0695 ||
        profile == CSB_V1_F0093_PALETTE_PROFILE_AMIGA_A33_A35) {
        return use_d3 ? s_non_pc_d3_replacement_colors[set_index]
                      : s_non_pc_d2_replacement_colors[set_index];
    }
    return use_d3 ? graphics->replacement_sets[set_index].d3_replacement_color
                  : graphics->replacement_sets[set_index].d2_replacement_color;
}

int csb_v1_f0093_pc34_graphics558_receipt(
    CSB_V1_F0093Graphics558ReceiptPc34 *out_graphics)
{
    if (!out_graphics) return 0;
    out_graphics->creature_aspects = s_pc34_creature_aspects;
    out_graphics->creature_aspect_count = CSB_V1_F0093_CREATURE_COUNT_PC34;
    out_graphics->replacement_sets = s_pc34_replacement_sets;
    out_graphics->replacement_set_count = CSB_V1_F0093_REPLACEMENT_SET_COUNT_PC34;
    return 1;
}

static int assign_owner(CSB_V1_F0093PaletteOwnerPc34 *owner,
                        uint8_t creature_type,
                        uint8_t replacement_set_ordinal,
                        const CSB_V1_F0093Graphics558ReceiptPc34 *graphics)
{
    uint8_t set_index;

    if (replacement_set_ordinal == 0u) return 1;
    set_index = (uint8_t)(replacement_set_ordinal - 1u);
    if (set_index >= graphics->replacement_set_count) return 0;

    owner->assigned = 1;
    owner->source_creature_type = creature_type;
    owner->replacement_set_index = set_index;
    owner->values = graphics->replacement_sets[set_index];
    return 1;
}

static int build_replacement_palette_for_profile(
    const struct DungeonMapDesc_Compat *loaded_map,
    const CSB_V1_F0093Graphics558ReceiptPc34 *loaded_graphics,
    CSB_V1_F0093PaletteProfilePc34 profile,
    CSB_V1_F0093ReplacementPaletteReceiptPc34 *out_receipt)
{
    uint32_t i;

    if (!loaded_map || !loaded_graphics || !out_receipt ||
        !loaded_graphics->creature_aspects || !loaded_graphics->replacement_sets ||
        loaded_map->creatureTypeCount > sizeof(loaded_map->allowedCreatureTypes) ||
        loaded_graphics->creature_aspect_count != CSB_V1_F0093_CREATURE_COUNT_PC34 ||
        loaded_graphics->replacement_set_count != CSB_V1_F0093_REPLACEMENT_SET_COUNT_PC34) {
        return 0;
    }

    memset(out_receipt, 0, sizeof(*out_receipt));
    for (i = 0u; i < loaded_map->creatureTypeCount; ++i) {
        uint8_t creature_type = loaded_map->allowedCreatureTypes[i];
        uint8_t selectors;

        if (creature_type >= loaded_graphics->creature_aspect_count) {
            memset(out_receipt, 0, sizeof(*out_receipt));
            return 0;
        }
        selectors = loaded_graphics->creature_aspects[creature_type]
                        .replacement_color_set_indices;
        /* DUNVIEW.C G0219 MEDIA532 selects 0x30 for type 14 on
         * A31/F31; MEDIA666 selects 0x00 on A33/A35. */
        if (profile == CSB_V1_F0093_PALETTE_PROFILE_AMIGA_A33_A35 &&
            creature_type == 14u) selectors = 0u;
        if (!assign_owner(&out_receipt->palette_9, creature_type,
                          (uint8_t)(selectors & 0x0Fu), loaded_graphics) ||
            !assign_owner(&out_receipt->palette_10, creature_type,
                          (uint8_t)(selectors >> 4), loaded_graphics)) {
            memset(out_receipt, 0, sizeof(*out_receipt));
            return 0;
        }
    }
    return 1;
}

int csb_v1_f0093_build_replacement_palette_receipt_pc34(
    const struct DungeonMapDesc_Compat *loaded_map,
    const CSB_V1_F0093Graphics558ReceiptPc34 *loaded_graphics,
    CSB_V1_F0093ReplacementPaletteReceiptPc34 *out_receipt)
{
    return build_replacement_palette_for_profile(loaded_map, loaded_graphics,
        CSB_V1_F0093_PALETTE_PROFILE_PC34, out_receipt);
}

int csb_v1_f0093_build_replacement_palette_for_profile_pc34(
    const struct DungeonMapDesc_Compat *loaded_map,
    const CSB_V1_F0093Graphics558ReceiptPc34 *loaded_graphics,
    CSB_V1_F0093PaletteProfilePc34 profile,
    CSB_V1_F0093ReplacementPaletteReceiptPc34 *out_receipt)
{
    if (profile < CSB_V1_F0093_PALETTE_PROFILE_PC34 ||
        profile > CSB_V1_F0093_PALETTE_PROFILE_AMIGA_A33_A35) {
        if (out_receipt) memset(out_receipt, 0, sizeof(*out_receipt));
        return 0;
    }
    return build_replacement_palette_for_profile(
        loaded_map, loaded_graphics, profile, out_receipt);
}

int csb_v1_f0093_apply_replacement_palette_for_profile_pc34(
    const struct DungeonMapDesc_Compat *loaded_map,
    int depth_index,
    CSB_V1_F0093PaletteProfilePc34 profile,
    uint8_t palette[16])
{
    CSB_V1_F0093Graphics558ReceiptPc34 graphics;
    CSB_V1_F0093ReplacementPaletteReceiptPc34 receipt;
    const int use_d3 = depth_index >= 2;

    if (!palette || !csb_v1_f0093_pc34_graphics558_receipt(&graphics) ||
        !build_replacement_palette_for_profile(
            loaded_map, &graphics, profile, &receipt)) {
        return 0;
    }

    /* F0093 does not begin with the palette left by the last creature draw.
     * DUNVIEW.C:2805-2806 first restores colour 9 using replacement set 8
     * and colour 10 using set 12, then lets the loaded map's ordered
     * creature list overwrite either slot.  Omitting this reset leaks the
     * current creature's DM1-style remap into CSB maps that have no owner
     * for a slot (and is particularly visible on BUG7_01 maps). */
    if (profile != CSB_V1_F0093_PALETTE_PROFILE_PC34 &&
        profile != CSB_V1_F0093_PALETTE_PROFILE_ATARI_ST &&
        profile != CSB_V1_F0093_PALETTE_PROFILE_VERSION3_F0695 &&
        profile != CSB_V1_F0093_PALETTE_PROFILE_AMIGA_A33_A35) {
        return 0;
    }
    palette[9] = replacement_color_for_profile(&graphics, profile, 8u, use_d3);
    palette[10] = replacement_color_for_profile(&graphics, profile, 12u, use_d3);
    if (receipt.palette_9.assigned) {
        palette[9] = replacement_color_for_profile(
            &graphics, profile, receipt.palette_9.replacement_set_index, use_d3);
    }
    if (receipt.palette_10.assigned) {
        palette[10] = replacement_color_for_profile(
            &graphics, profile, receipt.palette_10.replacement_set_index, use_d3);
    }
    return 1;
}

int csb_v1_f0093_apply_replacement_palette_pc34(
    const struct DungeonMapDesc_Compat *loaded_map,
    int depth_index,
    uint8_t palette[16])
{
    return csb_v1_f0093_apply_replacement_palette_for_profile_pc34(
        loaded_map, depth_index, CSB_V1_F0093_PALETTE_PROFILE_PC34, palette);
}

int csb_v1_f0093_atari_st_palette_colors(
    const struct DungeonMapDesc_Compat *loaded_map,
    int palette_index,
    uint16_t out_colors[2])
{
    /* ReDMCSB DUNVIEW.C G0220:1724-1736, the Atari ST colours. */
    static const uint16_t k_colors[CSB_V1_F0093_REPLACEMENT_SET_COUNT_PC34][6] = {
        {0x650u, 0x540u, 0x430u, 0x320u, 0x210u, 0x100u},
        {0x030u, 0x020u, 0x010u, 0x000u, 0x000u, 0x000u},
        {0x430u, 0x320u, 0x210u, 0x100u, 0x000u, 0x000u},
        {0x320u, 0x210u, 0x100u, 0x000u, 0x000u, 0x000u},
        {0x005u, 0x004u, 0x003u, 0x002u, 0x001u, 0x000u},
        {0x004u, 0x003u, 0x002u, 0x001u, 0x000u, 0x000u},
        {0x404u, 0x303u, 0x202u, 0x101u, 0x000u, 0x000u},
        {0x505u, 0x404u, 0x303u, 0x202u, 0x101u, 0x000u},
        {0x750u, 0x640u, 0x530u, 0x420u, 0x310u, 0x200u},
        {0x740u, 0x630u, 0x520u, 0x410u, 0x300u, 0x100u},
        {0x400u, 0x300u, 0x200u, 0x100u, 0x000u, 0x000u},
        {0x300u, 0x200u, 0x100u, 0x000u, 0x000u, 0x000u},
        {0x643u, 0x532u, 0x421u, 0x310u, 0x200u, 0x100u}
    };
    CSB_V1_F0093Graphics558ReceiptPc34 graphics;
    CSB_V1_F0093ReplacementPaletteReceiptPc34 receipt;

    if (!out_colors || palette_index < 0 || palette_index > 5 ||
        !csb_v1_f0093_pc34_graphics558_receipt(&graphics) ||
        !build_replacement_palette_for_profile(
            loaded_map, &graphics, CSB_V1_F0093_PALETTE_PROFILE_ATARI_ST,
            &receipt)) {
        return 0;
    }
    /* Sets 8 and 12 are the defaults that F0093 restores first. */
    out_colors[0] = k_colors[receipt.palette_9.assigned
        ? receipt.palette_9.replacement_set_index : 8u][palette_index];
    out_colors[1] = k_colors[receipt.palette_10.assigned
        ? receipt.palette_10.replacement_set_index : 12u][palette_index];
    return 1;
}

const char *csb_v1_f0093_replacement_palette_source_evidence_pc34(void)
{
    return s_source_evidence;
}
