/* SKProject/SKWIN/SkWinCore.cpp loads INTERFACE_GENERAL images through
 * LOAD_GDAT_INTERFACE_00_02 before c_gui_vp draws HUD chrome. M11 receives
 * only fully decoded, exact-source commands. Its typed image lookup falls
 * back to MISCELLANEOUS/254/IMG/254 when an optional image is absent. */

#include "dm2_v1_gdat_hud_m11_command.h"

#include "dm2_v1_boot.h"
#include "dm2_v1_weather_gdat.h"

#include <stdlib.h>
#include <string.h>

/* SKProject c_querydb.cpp::DM2_QUERY_GDAT_IMAGE_ENTRY_BUFF:105-108.
 * DRAW_CHAMPION_PICTURE asks for CHAMPIONS/HeroType/IMG/0, but an absent
 * image is resolved by the original to MISCELLANEOUS/254/IMG/254.  This is
 * an original GRAPHICS.DAT record, not a host portrait substitute. */
#define DM2_V1_GDAT_CHAMPION_PORTRAIT_DEFAULT_CATEGORY \
    DM2_GDAT_CATEGORY_MISCELLANEOUS
#define DM2_V1_GDAT_CHAMPION_PORTRAIT_DEFAULT_INDEX 0xfeu
#define DM2_V1_GDAT_CHAMPION_PORTRAIT_DEFAULT_FIELD 0xfeu

static int dm2_v1_gdat_hud_image_palette_binding(
    const DM2_V1_AssetLoader *loader,
    int category,
    int index,
    int field,
    uint8_t out_palette16[16],
    uint32_t *out_hash)
{
    DM2_V1_GdatImageMetadata metadata;
    uint32_t hash = 2166136261u;
    int palette_index;

    if (!loader || !out_palette16 || !out_hash) {
        return 0;
    }
    /* Only the Amiga pictures address the 16-colour interface palette. The
     * Macintosh GDAT is big-endian too, but its 4-bit pictures carry their
     * own palette tail like the PC ones (SKULLWIN c_querydb.cpp:228-253). */
    if (dm2_v1_asset_loader_uses_physical_16_color_palette(loader) &&
        category == DM2_GDAT_CATEGORY_INTERFACE_GENERAL) {
        DM2_V1_InterfacePalette palette;
        if (dm2_v1_asset_load_interface_palette(
                loader, DM2_GDAT_CATEGORY_INTERFACE_GENERAL, 0,
                DM2_GDAT_INTERFACE_PALETTE_FIELD, &palette) &&
            palette.hash != 0u) {
            memcpy(out_palette16, palette.palette16,
                   sizeof(palette.palette16));
            /* Viewport command validation hashes the selected 16 physical
             * indices, just as it does for an IMG3 local palette.  The
             * Amiga source's PalIRGB receipt also includes RGB rows, so use
             * the indexed-palette identity here rather than mixing the two
             * distinct receipts. */
            hash = 2166136261u;
            for (palette_index = 0; palette_index < 16; ++palette_index) {
                hash ^= palette.palette16[palette_index];
                hash *= 16777619u;
            }
            *out_hash = hash ? hash : 1u;
            return 1;
        }
    }
    if (!dm2_v1_asset_load_image_metadata(loader, category, index, field,
                                           &metadata)) {
        return 0;
    }
    if (metadata.bits_per_pixel == 4u) {
        return dm2_v1_asset_load_image_local_palette(
            loader, category, index, field, out_palette16, out_hash);
    }
    if (metadata.bits_per_pixel != 8u) return 0;

    /* IMG9 has no QUERY_GDAT_IMAGE_LOCALPAL tail.  SUMMARY_IMAGE leaves its
     * 256 global-palette indices unchanged; retain that source binding via
     * the identity prefix consumed by the indexed viewport renderer. */
    for (palette_index = 0; palette_index < 16; ++palette_index) {
        out_palette16[palette_index] = (uint8_t)palette_index;
        hash ^= out_palette16[palette_index];
        hash *= 16777619u;
    }
    *out_hash = hash ? hash : 1u;
    return 1;
}

static uint32_t dm2_v1_gdat_hud_hash_bytes(uint32_t hash,
                                            const uint8_t *bytes,
                                            size_t size)
{
    size_t i;
    for (i = 0u; i < size; ++i) {
        hash ^= bytes[i];
        hash *= 16777619u;
    }
    return hash;
}

static int dm2_v1_gdat_hud_source_raw_index(
    const DM2_V1_AssetLoader *loader,
    const uint8_t *source_bytes,
    size_t source_byte_count,
    uint16_t *out_raw_index)
{
    uint16_t raw_index;

    if (out_raw_index) *out_raw_index = 0u;
    if (!loader || !loader->data || !loader->raw_offsets ||
        !loader->raw_sizes || !source_bytes || !source_byte_count ||
        !out_raw_index) return 0;
    for (raw_index = 0u; raw_index < loader->raw_data_count; ++raw_index) {
        if (loader->raw_sizes[raw_index] == source_byte_count &&
            loader->data + loader->raw_offsets[raw_index] == source_bytes) {
            *out_raw_index = raw_index;
            return 1;
        }
    }
    return 0;
}

uint32_t dm2_v1_gdat_hud_m11_command_pixel_hash(
    const DM2_V1_GdatHudM11Command *command)
{
    if (!command || !command->pixels || command->width <= 0 ||
        command->height <= 0) return 0u;
    return dm2_v1_gdat_hud_hash_bytes(2166136261u, command->pixels,
                                      (size_t)command->width * command->height);
}

static uint32_t dm2_v1_gdat_hud_command_hash(
    const DM2_V1_GdatHudM11CommandPlan *plan)
{
    uint32_t hash = 2166136261u;
    int i;
    if (!plan || plan->command_count <= 0 ||
        plan->command_count > DM2_V1_GDAT_HUD_M11_COMMAND_MAX) return 0u;
    hash = dm2_v1_gdat_hud_hash_bytes(hash,
        (const uint8_t *)&plan->source_native_layout,
        sizeof(plan->source_native_layout));
    hash = dm2_v1_gdat_hud_hash_bytes(hash,
        (const uint8_t *)&plan->mac_native_layout,
        sizeof(plan->mac_native_layout));
    hash = dm2_v1_gdat_hud_hash_bytes(hash,
        (const uint8_t *)&plan->amiga_native_move_arrows,
        sizeof(plan->amiga_native_move_arrows));
    hash = dm2_v1_gdat_hud_hash_bytes(hash,
        (const uint8_t *)&plan->source_push_pull_active,
        sizeof(plan->source_push_pull_active));
    hash = dm2_v1_gdat_hud_hash_bytes(hash,
        (const uint8_t *)&plan->source_push_pull_selected_arrow,
        sizeof(plan->source_push_pull_selected_arrow));
    for (i = 0; i < plan->command_count; ++i) {
        const DM2_V1_GdatHudM11Command *command = &plan->commands[i];
        hash = dm2_v1_gdat_hud_hash_bytes(hash, (const uint8_t *)&command->kind,
                                           sizeof(command->kind));
        hash = dm2_v1_gdat_hud_hash_bytes(hash, (const uint8_t *)&command->raw_hash,
                                           sizeof(command->raw_hash));
        hash = dm2_v1_gdat_hud_hash_bytes(hash,
            (const uint8_t *)&command->decoded_hash,
            sizeof(command->decoded_hash));
        hash = dm2_v1_gdat_hud_hash_bytes(hash, (const uint8_t *)&command->palette_hash,
                                           sizeof(command->palette_hash));
        hash = dm2_v1_gdat_hud_hash_bytes(hash,
            (const uint8_t *)&command->material_raw_index,
            sizeof(command->material_raw_index));
        hash = dm2_v1_gdat_hud_hash_bytes(hash,
            (const uint8_t *)&command->material_receipt_hash,
            sizeof(command->material_receipt_hash));
        hash = dm2_v1_gdat_hud_hash_bytes(hash, (const uint8_t *)&command->destination,
                                           sizeof(command->destination));
        hash = dm2_v1_gdat_hud_hash_bytes(hash,
            (const uint8_t *)&command->destination_rect_id,
            sizeof(command->destination_rect_id));
        hash = dm2_v1_gdat_hud_hash_bytes(hash,
            (const uint8_t *)&command->destination_table_hash,
            sizeof(command->destination_table_hash));
        hash = dm2_v1_gdat_hud_hash_bytes(hash,
            (const uint8_t *)&command->gdat_category,
            sizeof(command->gdat_category));
        hash = dm2_v1_gdat_hud_hash_bytes(hash,
            (const uint8_t *)&command->gdat_index,
            sizeof(command->gdat_index));
        hash = dm2_v1_gdat_hud_hash_bytes(hash,
            (const uint8_t *)&command->gdat_field,
            sizeof(command->gdat_field));
        hash = dm2_v1_gdat_hud_hash_bytes(hash,
            &command->source_state_flags,
            sizeof(command->source_state_flags));
        hash = dm2_v1_gdat_hud_hash_bytes(hash,
            &command->source_transparency_key,
            sizeof(command->source_transparency_key));
        hash = dm2_v1_gdat_hud_hash_bytes(hash,
            &command->animation_direction,
            sizeof(command->animation_direction));
        hash = dm2_v1_gdat_hud_hash_bytes(hash,
            &command->animation_frame,
            sizeof(command->animation_frame));
    }
    return hash ? hash : 1u;
}

static int dm2_v1_gdat_hud_fmtowns_core_address(
    const DM2_V1_AssetLoader *loader,
    int logical_field,
    int *out_category,
    int *out_index,
    int *out_field);

uint32_t dm2_v1_gdat_hud_m11_command_plan_hash(
    const DM2_V1_GdatHudM11CommandPlan *plan)
{
    return dm2_v1_gdat_hud_command_hash(plan);
}

void dm2_v1_gdat_hud_m11_command_plan_free(
    DM2_V1_GdatHudM11CommandPlan *plan)
{
    int i;
    if (!plan) return;
    for (i = 0; i < DM2_V1_GDAT_HUD_M11_COMMAND_MAX; ++i) {
        dm2_v1_asset_free_pixels(plan->commands[i].pixels);
        plan->commands[i].pixels = NULL;
    }
    memset(plan, 0, sizeof(*plan));
}

int dm2_v1_gdat_hud_summary_m11_receipt(
    const DM2_V1_GdatHudM11CommandPlan *plan, int vb_144, int field,
    DM2_V1_GdatHudSummaryM11Receipt *out_receipt)
{
    uint32_t hash = 2166136261u;
    int i;
    if (!out_receipt) return 0;
    memset(out_receipt, 0, sizeof(*out_receipt));
    /* SKWIN c_gui_draw.cpp:926-942: QUERY_GDAT_SUMMARY_IMAGE(1,vb_144,field)
     * reaches QUERY_PICST_IT; this admits only an already exact HUD command. */
    if (!plan || !plan->valid || !plan->command_hash || vb_144 < 0 ||
        vb_144 > 0xff || field < 0 || field > 0xff) return 0;
    for (i = 0; i < plan->command_count; ++i) {
        const DM2_V1_GdatHudM11Command *c = &plan->commands[i];
        if (c->gdat_category != 1 || c->gdat_index != vb_144 ||
            c->gdat_field != field || !c->pixels || c->width <= 0 ||
            c->height <= 0 || !c->decoded_hash || !c->palette_hash ||
            !c->destination_rect_id || !c->destination_table_hash) continue;
        hash = dm2_v1_gdat_hud_hash_bytes(hash, (const uint8_t *)&c->decoded_hash,
                                           sizeof(c->decoded_hash));
        hash = dm2_v1_gdat_hud_hash_bytes(hash, (const uint8_t *)&c->palette_hash,
                                           sizeof(c->palette_hash));
        hash = dm2_v1_gdat_hud_hash_bytes(hash, (const uint8_t *)&c->destination,
                                           sizeof(c->destination));
        hash = dm2_v1_gdat_hud_hash_bytes(hash, (const uint8_t *)&c->destination_table_hash,
                                           sizeof(c->destination_table_hash));
        out_receipt->valid = 1; out_receipt->no_draw = 1;
        out_receipt->category = 1u; out_receipt->index = (uint8_t)vb_144;
        out_receipt->field = (uint8_t)field; out_receipt->decoded_hash = c->decoded_hash;
        out_receipt->palette_hash = c->palette_hash;
        out_receipt->destination_rect_id = c->destination_rect_id;
        out_receipt->destination_hash = c->destination_table_hash;
        out_receipt->identity_hash = hash ? hash : 1u;
        return 1;
    }
    return 0;
}

int dm2_v1_gdat_hud_picst_transform_receipt(
    const DM2_V1_GdatHudSummaryM11Receipt *summary, int source_value,
    DM2_V1_GdatHudPicstTransformReceipt *out_receipt)
{
    uint32_t hash = 2166136261u;
    if (!out_receipt) return 0;
    memset(out_receipt, 0, sizeof(*out_receipt));
    /* SKWIN c_gui_draw.cpp:926-942: for 0..0x28, QUERY_PICST_IT receives
     * scale Y=0x35 and X=0x1f (<=0x0f) or 0x2f (>0x0f). */
    if (!summary || !summary->valid || !summary->no_draw ||
        !summary->identity_hash || !summary->decoded_hash ||
        !summary->palette_hash || !summary->destination_rect_id ||
        !summary->destination_hash || source_value < 0 || source_value > 0x28)
        return 0;
    out_receipt->scale_x = source_value <= 0x0f ? 0x1fu : 0x2fu;
    out_receipt->scale_y = 0x35u;
    out_receipt->destination_rect_id = summary->destination_rect_id;
    out_receipt->summary_identity_hash = summary->identity_hash;
    out_receipt->destination_hash = summary->destination_hash;
    hash = dm2_v1_gdat_hud_hash_bytes(hash,
        (const uint8_t *)&summary->identity_hash, sizeof(summary->identity_hash));
    hash = dm2_v1_gdat_hud_hash_bytes(hash,
        (const uint8_t *)&out_receipt->scale_x, sizeof(out_receipt->scale_x));
    hash = dm2_v1_gdat_hud_hash_bytes(hash,
        (const uint8_t *)&out_receipt->scale_y, sizeof(out_receipt->scale_y));
    out_receipt->identity_hash = hash ? hash : 1u;
    out_receipt->valid = 1; out_receipt->no_draw = 1;
    return 1;
}

static int dm2_v1_gdat_hud_stretched_size(int source_size, uint16_t scale,
                                           uint16_t *out_size)
{
    int64_t scaled;
    if (!out_size || source_size <= 0 || scale == 0u) return 0;
    /* SKWIN c_gfx_blit.cpp:886-894: (size * scale + scale / 2) >> 6. */
    scaled = (int64_t)source_size * scale + (scale >> 1);
    scaled >>= 6;
    if (scaled <= 0 || scaled > UINT16_MAX) return 0;
    *out_size = (uint16_t)scaled;
    return 1;
}

static int dm2_v1_gdat_hud_stretch256_index(int source_size, int target_size,
                                             int target_offset, int *out_index)
{
    int64_t source_fraction;
    if (!out_index || source_size <= 0 || target_size <= 0 ||
        target_offset < 0 || target_offset >= target_size) return 0;
    /* SKWIN c_gfx_blit.cpp:1004-1063 starts each axis at half a source
     * fraction, yielding floor((2*n + 1) * source / (2 * target)). */
    source_fraction = (int64_t)(2 * target_offset + 1) * source_size;
    *out_index = (int)(source_fraction / (2 * target_size));
    return *out_index >= 0 && *out_index < source_size;
}

int dm2_v1_gdat_hud_picst_draw_indexed(
    const DM2_V1_GdatHudM11CommandPlan *plan,
    const DM2_V1_GdatHudSummaryM11Receipt *summary,
    const DM2_V1_GdatHudPicstTransformReceipt *transform,
    int vb_144,
    int field,
    uint8_t *target_pixels,
    int target_width,
    int target_height,
    uint8_t out_palette16[16],
    DM2_V1_GdatHudPicstDrawReceipt *out_receipt)
{
    const DM2_V1_GdatHudM11Command *command = NULL;
    uint16_t scaled_width;
    uint16_t scaled_height;
    uint32_t hash = 2166136261u;
    int i;
    int y;

    if (!out_receipt) return 0;
    memset(out_receipt, 0, sizeof(*out_receipt));
    /* SKWIN c_gui_draw.cpp:926-942 feeds SUMMARY_IMAGE through
     * QUERY_PICST_IT, c_image.cpp:106-200 scales 8-bit pixels with
     * stretch256, then c_image.cpp:70-96/DRAW_PICST places it in rect 57. */
    if (!plan || !plan->valid || !plan->command_hash || !summary ||
        !transform || !target_pixels || !out_palette16 || target_width <= 0 ||
        target_height <= 0 || !summary->valid || !summary->no_draw ||
        !transform->valid || !transform->no_draw ||
        summary->category != 1u || summary->index != (uint8_t)vb_144 ||
        summary->field != (uint8_t)field || !summary->identity_hash ||
        !transform->identity_hash ||
        transform->summary_identity_hash != summary->identity_hash ||
        transform->destination_rect_id != summary->destination_rect_id ||
        transform->destination_hash != summary->destination_hash) return 0;

    for (i = 0; i < plan->command_count; ++i) {
        const DM2_V1_GdatHudM11Command *candidate = &plan->commands[i];
        if (candidate->gdat_category == 1 && candidate->gdat_index == vb_144 &&
            candidate->gdat_field == field) {
            command = candidate;
            break;
        }
    }
    if (!command || command->format != DM2_IMG_FMT_U4 || !command->pixels ||
        command->width <= 0 || command->height <= 0 || !command->decoded_hash ||
        !command->palette_hash || !command->raw_hash ||
        !command->material_source_bytes || !command->material_source_byte_count ||
        !command->material_receipt_hash || !command->destination_rect_id ||
        !command->destination_table_hash ||
        dm2_v1_gdat_hud_m11_command_pixel_hash(command) != command->decoded_hash ||
        dm2_v1_gdat_hud_hash_bytes(2166136261u, command->palette16,
                                   sizeof(command->palette16)) != command->palette_hash ||
        command->decoded_hash != summary->decoded_hash ||
        command->palette_hash != summary->palette_hash ||
        command->destination_rect_id != summary->destination_rect_id ||
        command->destination_table_hash != summary->destination_hash ||
        !dm2_v1_gdat_hud_stretched_size(command->width, transform->scale_x,
                                         &scaled_width) ||
        !dm2_v1_gdat_hud_stretched_size(command->height, transform->scale_y,
                                         &scaled_height)) return 0;

    /* This admitted branch has a fully resolved destination. Source clips it
     * through QUERY_BLIT_RECT; until that table is separately received, only
     * the un-clipped exact-size case is safe to materialize. */
    if (command->destination.w != (int)scaled_width ||
        command->destination.h != (int)scaled_height || command->destination.x < 0 ||
        command->destination.y < 0 || command->destination.x > target_width - scaled_width ||
        command->destination.y > target_height - scaled_height) return 0;

    for (y = 0; y < scaled_height; ++y) {
        int source_y;
        int x;
        if (!dm2_v1_gdat_hud_stretch256_index(command->height, scaled_height,
                                               y, &source_y)) return 0;
        for (x = 0; x < scaled_width; ++x) {
            int source_x;
            if (!dm2_v1_gdat_hud_stretch256_index(command->width, scaled_width,
                                                   x, &source_x)) return 0;
            target_pixels[(command->destination.y + y) * target_width +
                          command->destination.x + x] =
                command->pixels[source_y * command->width + source_x];
        }
    }
    memcpy(out_palette16, command->palette16, sizeof(command->palette16));
    hash = dm2_v1_gdat_hud_hash_bytes(hash, (const uint8_t *)&summary->identity_hash,
                                      sizeof(summary->identity_hash));
    hash = dm2_v1_gdat_hud_hash_bytes(hash, (const uint8_t *)&transform->identity_hash,
                                      sizeof(transform->identity_hash));
    hash = dm2_v1_gdat_hud_hash_bytes(hash, (const uint8_t *)&command->decoded_hash,
                                      sizeof(command->decoded_hash));
    hash = dm2_v1_gdat_hud_hash_bytes(hash, (const uint8_t *)&command->palette_hash,
                                      sizeof(command->palette_hash));
    hash = dm2_v1_gdat_hud_hash_bytes(hash,
                                      (const uint8_t *)&command->destination_table_hash,
                                      sizeof(command->destination_table_hash));
    out_receipt->valid = 1;
    out_receipt->drawn = 1;
    out_receipt->destination_rect_id = command->destination_rect_id;
    out_receipt->width = scaled_width;
    out_receipt->height = scaled_height;
    out_receipt->decoded_hash = command->decoded_hash;
    out_receipt->palette_hash = command->palette_hash;
    out_receipt->summary_identity_hash = summary->identity_hash;
    out_receipt->transform_identity_hash = transform->identity_hash;
    out_receipt->destination_hash = command->destination_table_hash;
    out_receipt->identity_hash = hash ? hash : 1u;
    return 1;
}

static int dm2_v1_gdat_hud_add_command(
    const DM2_V1_AssetLoader *loader,
    DM2_V1_GdatHudM11CommandPlan *plan,
    int kind,
    int viewport_gdat_index,
    const DM2_V1_ViewportRect *destination,
    int direct_category, int direct_index, int direct_field)
{
    DM2_V1_GdatHudM11Command *command;
    const uint8_t *raw;
    size_t raw_size = 0u;
    int logical_field;
    DM2_V1_GdatGfxRawMaterialReceipt material;
    uint16_t raw_index;
    raw_index = 0u;
    memset(&material, 0, sizeof(material));

    if (!loader || !plan || !destination || plan->command_count < 0 ||
        plan->command_count >= DM2_V1_GDAT_HUD_M11_COMMAND_MAX) {
        return 0;
    }
    logical_field = DM2_V1_VIEWPORT_GFX_HUD_CORE_FIELD_BASE -
        viewport_gdat_index;

    command = &plan->commands[plan->command_count];
    memset(command, 0, sizeof(*command));
    command->kind = kind;
    command->viewport_gdat_index = kind ==
        DM2_V1_GDAT_HUD_M11_COMMAND_CHAMPION_PORTRAIT
        ? dm2_v1_viewport_hud_portrait_graphic_index(viewport_gdat_index)
        : viewport_gdat_index;
    command->destination = *destination;
    if (direct_category >= 0 && direct_index >= 0 && direct_field >= 0) {
        command->gdat_category = direct_category;
        command->gdat_index = direct_index;
        command->gdat_field = direct_field;
    } else if (kind == DM2_V1_GDAT_HUD_M11_COMMAND_CHAMPION_PORTRAIT) {
        command->gdat_category = DM2_GDAT_CATEGORY_CHAMPIONS;
        command->gdat_index = viewport_gdat_index;
        command->gdat_field = DM2_V1_VIEWPORT_GFX_HUD_PORTRAIT_FIELD;
    } else if (!dm2_v1_gdat_hud_fmtowns_core_address(
                   loader, logical_field,
                   &command->gdat_category, &command->gdat_index,
                   &command->gdat_field) &&
               !dm2_v1_boot_hud_core_asset_address(
                   logical_field,
                   &command->gdat_category, &command->gdat_index,
                   &command->gdat_field)) {
        return 0;
    }
    /* QUERY_GDAT_IMAGE_ENTRY_BUFF is a typed dtImage lookup.  Champion
     * records also carry text, sound and Raw8 members at the same
     * (category,index,field) coordinates; the generic raw loader can select
     * one of those first and make an authentic portrait look absent. */
    raw = dm2_v1_asset_load_typed_sized(
        loader, command->gdat_category, command->gdat_index,
        DM2_GDAT_ENTRY_TYPE_IMAGE, command->gdat_field, &raw_size);
    if (!raw && kind == DM2_V1_GDAT_HUD_M11_COMMAND_CHAMPION_PORTRAIT) {
        command->gdat_category = DM2_V1_GDAT_CHAMPION_PORTRAIT_DEFAULT_CATEGORY;
        command->gdat_index = DM2_V1_GDAT_CHAMPION_PORTRAIT_DEFAULT_INDEX;
        command->gdat_field = DM2_V1_GDAT_CHAMPION_PORTRAIT_DEFAULT_FIELD;
        raw = dm2_v1_asset_load_typed_sized(
            loader, command->gdat_category, command->gdat_index,
            DM2_GDAT_ENTRY_TYPE_IMAGE, command->gdat_field, &raw_size);
    }
    int palette_ok = raw && raw_size > 0u && raw_size <= UINT32_MAX &&
        dm2_v1_gdat_hud_image_palette_binding(
            loader, command->gdat_category, command->gdat_index,
            command->gdat_field, command->palette16, &command->palette_hash);
    if (!raw || raw_size == 0u || raw_size > UINT32_MAX || !palette_ok) {
        return 0;
    }
    int raw_index_ok = dm2_v1_gdat_hud_source_raw_index(
        loader, raw, raw_size, &raw_index);
    int material_ok = raw_index_ok &&
        dm2_v1_gdat_allocate_gfx256_raw_material_receipt(
            loader, raw_index, &material);
    if (!raw_index_ok || !material_ok ||
        material.source_bytes != raw ||
        material.source_byte_count != raw_size ||
        !material.receipt_hash) {
        return 0;
    }
    command->material_raw_index = material.raw_index;
    command->material_source_bytes = material.source_bytes;
    command->material_source_byte_count = material.source_byte_count;
    command->material_receipt_hash = material.receipt_hash;
    command->pixels = dm2_v1_asset_load_image_field(
        loader, command->gdat_category, command->gdat_index,
        command->gdat_field, &command->width, &command->height,
        &command->format);
    if (!command->pixels || command->width <= 0 || command->height <= 0 ||
        command->format == DM2_IMG_FMT_UNKNOWN || command->palette_hash == 0u ||
        !command->material_source_bytes ||
        command->material_source_byte_count == 0u ||
        command->material_receipt_hash == 0u) {
        dm2_v1_asset_free_pixels(command->pixels);
        command->pixels = NULL;
        return 0;
    }
    command->raw_byte_count = (uint32_t)raw_size;
    command->raw_hash = dm2_v1_gdat_hud_hash_bytes(2166136261u, raw, raw_size);
    command->decoded_hash = dm2_v1_gdat_hud_m11_command_pixel_hash(command);
    if (command->raw_hash == 0u || command->decoded_hash == 0u) {
        dm2_v1_asset_free_pixels(command->pixels);
        command->pixels = NULL;
        return 0;
    }
    ++plan->command_count;
    return 1;
}

/* FM Towns GRAPHICS.DAT is not a PC v5 table with a different container
 * word.  The native v4 image family uses the same INTERFACE_GENERAL
 * category, but its chrome is split across the Towns subcategories below.
 * These addresses are taken from the authenticated Towns table itself:
 * index 6 is the 136x17 status strip, index 5/11 the 92x25 command strip,
 * index 2/0 the gold/status panel, and index 4/1 the 97x62 champion panel.
 * Keep this translation here, at the source-material boundary, so the
 * renderer's private negative gdat indices remain stable for input and
 * destination geometry.  No PC companion bitmap is involved. */
static int dm2_v1_gdat_hud_fmtowns_core_address(
    const DM2_V1_AssetLoader *loader,
    int logical_field,
    int *out_category,
    int *out_index,
    int *out_field)
{
    if (!loader || loader->gdat_version != 4u ||
        !out_category || !out_index || !out_field) return 0;
    *out_category = DM2_GDAT_CATEGORY_INTERFACE_GENERAL;
    switch (logical_field) {
        case DM2_V1_VIEWPORT_GFX_HUD_CORE_TOP_BAR:
            *out_index = 6; *out_field = 0; return 1;
        case DM2_V1_VIEWPORT_GFX_HUD_CORE_ACTION_STRIP:
            *out_index = 5; *out_field = 11; return 1;
        case DM2_V1_VIEWPORT_GFX_HUD_CORE_GOLD_BOX:
            *out_index = 2; *out_field = 0; return 1;
        case DM2_V1_VIEWPORT_GFX_HUD_CORE_PORTRAIT_PANEL:
            *out_index = 4; *out_field = 1; return 1;
        default:
            return 0;
    }
}

int dm2_v1_gdat_hud_m11_command_plan_build(
    const DM2_V1_AssetLoader *loader,
    int is_outdoor,
    DM2_V1_GdatHudM11CommandPlan *out_plan)
{
    DM2_V1_HudChromeRenderPlan chrome;
    int expected_count = is_outdoor
        ? DM2_V1_GDAT_HUD_M11_STATIC_OUTDOOR_COMMAND_COUNT
        : DM2_V1_GDAT_HUD_M11_STATIC_COMMAND_COUNT;

    if (!out_plan) return 0;
    memset(out_plan, 0, sizeof(*out_plan));
    if (!loader || !dm2_v1_asset_loader_verify(loader) ||
        !dm2_v1_viewport_build_hud_chrome_plan(is_outdoor ? 1 : 0, &chrome) ||
        !dm2_v1_gdat_hud_add_command(loader, out_plan,
            DM2_V1_GDAT_HUD_M11_COMMAND_TOP_BAR,
            chrome.top_bar_gdat_index, &chrome.top_bar_rect, -1, -1, -1) ||
        !dm2_v1_gdat_hud_add_command(loader, out_plan,
            DM2_V1_GDAT_HUD_M11_COMMAND_ACTION_STRIP,
            chrome.action_strip_gdat_index, &chrome.action_strip_rect,
            -1, -1, -1) ||
        !dm2_v1_gdat_hud_add_command(loader, out_plan,
            DM2_V1_GDAT_HUD_M11_COMMAND_GOLD_BOX,
            chrome.gold_box_gdat_index, &chrome.gold_box_rect,
            -1, -1, -1)) {
        dm2_v1_gdat_hud_m11_command_plan_free(out_plan);
        return 0;
    }
    /* Do not turn the former generic action-strip icons into a HUD source.
     * SKProject DRAW_HAND_ACTION_ICONS (SkWinCore.cpp:7536-7582) selects
     * INTERFACE_GENERAL/4 entries 2..5 and RECT_46..RECT_4d using the live
     * possession, party position and facing.  The static `/3/2..6` mapping
     * had none of those owners and was a visually plausible substitute, not
     * original DM2 data.  The separately gated hand-action command is the
     * only renderer route permitted to draw those backdrops. */
    if (!is_outdoor &&
        (!dm2_v1_gdat_hud_add_command(loader, out_plan,
                DM2_V1_GDAT_HUD_M11_COMMAND_PORTRAIT_PANEL,
                chrome.portrait_panel_gdat_index,
                &chrome.portrait_panel_rect, -1, -1, -1) ||
         out_plan->command_count != expected_count)) {
        dm2_v1_gdat_hud_m11_command_plan_free(out_plan);
        return 0;
    }
    if (out_plan->command_count != expected_count) {
        dm2_v1_gdat_hud_m11_command_plan_free(out_plan);
        return 0;
    }
    out_plan->command_hash = dm2_v1_gdat_hud_command_hash(out_plan);
    out_plan->valid = 1;
    return 1;
}

int dm2_v1_gdat_hud_m11_command_plan_build_for_party(
    const DM2_V1_AssetLoader *loader,
    const DM2_V1_HudPartyState *party,
    DM2_V1_GdatHudM11CommandPlan *out_plan)
{
    DM2_V1_HudChromeRenderPlan chrome;
    int slot;
    int portrait_count = 0;

    if (!party || !dm2_v1_gdat_hud_m11_command_plan_build(loader, 0, out_plan) ||
        !dm2_v1_viewport_build_hud_chrome_plan_for_party(0, party, &chrome)) {
        dm2_v1_gdat_hud_m11_command_plan_free(out_plan);
        return 0;
    }
    for (slot = 0; slot < chrome.champion_slot_count; ++slot) {
        const DM2_V1_HudChampionSlotRender *champ = &chrome.champion_slots[slot];
        if (!champ->occupied ||
            (party->champions[slot].current_hp_source_bound &&
             party->champions[slot].current_hp == 0)) {
            continue;
        }
        if (!champ->portrait_type_source_bound ||
            !dm2_v1_gdat_hud_add_command(loader, out_plan,
                DM2_V1_GDAT_HUD_M11_COMMAND_CHAMPION_PORTRAIT,
                champ->portrait_index, &champ->portrait_rect,
                -1, -1, -1)) {
            dm2_v1_gdat_hud_m11_command_plan_free(out_plan);
            return 0;
        }
        ++portrait_count;
    }
    /* DRAW_CHAMPION_PICTURE runs once per active squad member. Keep the
     * source chrome plus exactly the admitted HeroType images. */
    if (out_plan->command_count !=
        DM2_V1_GDAT_HUD_M11_STATIC_COMMAND_COUNT + portrait_count) {
        dm2_v1_gdat_hud_m11_command_plan_free(out_plan);
        return 0;
    }
    out_plan->command_hash = dm2_v1_gdat_hud_command_hash(out_plan);
    return 1;
}

int dm2_v1_gdat_hud_m11_command_plan_replace_asset(
    const DM2_V1_AssetLoader *loader,
    DM2_V1_GdatHudM11CommandPlan *plan,
    int kind,
    int category,
    int index,
    int field,
    const DM2_V1_ViewportRect *destination,
    uint16_t destination_rect_id,
    uint32_t destination_table_hash)
{
    if (!loader || !plan || !plan->valid || !plan->command_hash ||
        plan->command_hash != dm2_v1_gdat_hud_command_hash(plan) ||
        !destination || destination->w <= 0 || destination->h <= 0 ||
        destination_rect_id == 0u || destination_table_hash == 0u) {
        return 0;
    }
    for (int i = 0; i < plan->command_count; ++i) {
        DM2_V1_GdatHudM11CommandPlan replacement;
        DM2_V1_GdatHudM11Command *old_command = &plan->commands[i];
        int viewport_gdat_index;
        if (old_command->kind != kind) continue;
        viewport_gdat_index = old_command->viewport_gdat_index;
        memset(&replacement, 0, sizeof(replacement));
        if (!dm2_v1_gdat_hud_add_command(
                loader, &replacement, kind, viewport_gdat_index, destination,
                category, index, field) || replacement.command_count != 1) {
            dm2_v1_gdat_hud_m11_command_plan_free(&replacement);
            return 0;
        }
        replacement.commands[0].destination_rect_id = destination_rect_id;
        replacement.commands[0].destination_table_hash =
            destination_table_hash;
        if (category == DM2_GDAT_CATEGORY_GRAPHICSSET && field == 0xf5) {
            /* SKProject DRAW_ICON_PICT_ENTRY passes -1: the Amiga IMG3 F5
             * source has no color key after its tracked underlay is composed. */
            replacement.commands[0].source_transparency_key = UINT8_MAX;
        }
        dm2_v1_asset_free_pixels(old_command->pixels);
        *old_command = replacement.commands[0];
        replacement.commands[0].pixels = NULL;
        plan->command_hash = dm2_v1_gdat_hud_command_hash(plan);
        return plan->command_hash != 0u;
    }
    return 0;
}

int dm2_v1_gdat_hud_m11_command_plan_build_fmtowns_squad(
    const DM2_V1_AssetLoader *loader,
    const DM2_V1_HudPartyState *party,
    const DM2_V1_GdatHudTownsSquadSlot slots[DM2_V1_HUD_CHAMPION_SLOT_COUNT],
    DM2_V1_GdatHudM11CommandPlan *out_plan)
{
    int slot;

    if (!out_plan) return 0;
    memset(out_plan, 0, sizeof(*out_plan));
    if (!loader || loader->gdat_version != 4u || !party ||
        !party->towns_squad_route_valid || !slots ||
        !party->towns_savegames1_b02_source_bound ||
        party->champion_count <= 0 ||
        party->champion_count > DM2_V1_HUD_CHAMPION_SLOT_COUNT ||
        party->towns_party_direction > 3u) return 0;

    for (slot = 0; slot < party->champion_count; ++slot) {
        const DM2_V1_GdatHudTownsSquadSlot *source = &slots[slot];
        DM2_V1_GdatHudM11Command *command;
        if (!source->valid || !party->champions[slot].occupied ||
            source->hero_index != slot || source->relative_position < 0 ||
            source->relative_position > 3 || !source->raw4_hash ||
            source->formation_rect_id !=
                (uint16_t)(0x4fu + source->relative_position) ||
            source->formation_rect.w <= 0 || source->formation_rect.h <= 0) {
            continue;
        }
        if (out_plan->command_count >= DM2_V1_GDAT_HUD_M11_COMMAND_MAX) {
            dm2_v1_gdat_hud_m11_command_plan_free(out_plan);
            return 0;
        }
        command = &out_plan->commands[out_plan->command_count++];
        memset(command, 0, sizeof(*command));
        command->kind = DM2_V1_GDAT_HUD_M11_COMMAND_FMTOWNS_SQUAD_FILL;
        command->viewport_gdat_index = 0x6200 + slot;
        command->destination = source->formation_rect;
        command->destination_rect_id = source->formation_rect_id;
        command->destination_table_hash = source->raw4_hash;
        command->gdat_category = DM2_GDAT_CATEGORY_INTERFACE_GENERAL;
        command->gdat_index = 0;
        command->gdat_field = 0;
        command->source_state_flags =
            DM2_V1_GDAT_HUD_M11_TOWNS_FORMATION_FILL;
        if (party->champions[slot].towns_current_hp_source_bound &&
            party->champions[slot].towns_current_hp == 0) continue;
        if (source->draw_spell_icon) {
            if ((source->spell_icon_field != 6 &&
                 source->spell_icon_field != 8) ||
                !source->spell_icon_rect_id ||
                source->spell_icon_rect.w <= 0 ||
                source->spell_icon_rect.h <= 0 ||
                !dm2_v1_gdat_hud_add_command(loader, out_plan,
                    DM2_V1_GDAT_HUD_M11_COMMAND_FMTOWNS_SQUAD_ICON,
                    0x6000 + slot, &source->spell_icon_rect,
                    DM2_GDAT_CATEGORY_INTERFACE_GENERAL, 4,
                    source->spell_icon_field)) {
                dm2_v1_gdat_hud_m11_command_plan_free(out_plan);
                return 0;
            }
            command = &out_plan->commands[out_plan->command_count - 1];
            command->destination_rect_id = source->spell_icon_rect_id;
            command->destination_table_hash = source->raw4_hash;
            command->source_state_flags =
                (uint8_t)(DM2_V1_GDAT_HUD_M11_TOWNS_COLOR_KEY_4 |
                    (source->mirror_flip
                    ? DM2_V1_GDAT_HUD_M11_TOWNS_MIRROR : 0u) |
                    ((party->towns_sleeping ||
                      party->champions[slot].towns_spell_cooldown != 0u)
                    ? DM2_V1_GDAT_HUD_M11_TOWNS_GRAY_OVERLAY : 0u));
        }
        if (source->draw_status_icon) {
            if ((source->status_icon_field != 10 &&
                 source->status_icon_field != 11 &&
                 source->status_icon_field != 12 &&
                 source->status_icon_field != 13) ||
                !source->status_icon_rect_id ||
                source->status_icon_rect.w <= 0 ||
                source->status_icon_rect.h <= 0 ||
                !dm2_v1_gdat_hud_add_command(loader, out_plan,
                    DM2_V1_GDAT_HUD_M11_COMMAND_FMTOWNS_SQUAD_STATUS_ICON,
                    0x6100 + slot, &source->status_icon_rect,
                    DM2_GDAT_CATEGORY_INTERFACE_GENERAL, 4,
                    source->status_icon_field)) {
                dm2_v1_gdat_hud_m11_command_plan_free(out_plan);
                return 0;
            }
            command = &out_plan->commands[out_plan->command_count - 1];
            command->destination_rect_id = source->status_icon_rect_id;
            command->destination_table_hash = source->raw4_hash;
            command->source_state_flags = (uint8_t)(
                DM2_V1_GDAT_HUD_M11_TOWNS_COLOR_KEY_4 |
                (source->mirror_flip
                    ? DM2_V1_GDAT_HUD_M11_TOWNS_MIRROR : 0u) |
                (party->towns_sleeping
                    ? DM2_V1_GDAT_HUD_M11_TOWNS_GRAY_OVERLAY : 0u) |
                (party->champions[slot].leader
                    ? DM2_V1_GDAT_HUD_M11_TOWNS_LEADER_ICON : 0u));
        }
        /* DRAW_SQUAD_POS_INTERFACE is the final F5 pass in SKProject's
         * UPDATE_RIGHT_PANEL path: it redraws the formation and then paints
         * living figures over the earlier spell/status icons. */
        if (party->champions[slot].towns_current_hp != 0 &&
            source->draw_squad_figure) {
            DM2_V1_GdatHudM11Command *figure_command;
            int figure_frame;
            if (!party->champions[slot].towns_absdir_source_bound ||
                party->champions[slot].towns_absdir > 3u ||
                !source->draw_squad_figure ||
                source->squad_figure_direction > 3u ||
                source->squad_figure_rect_id !=
                    (uint16_t)(0x35u + source->relative_position) ||
                source->squad_figure_rect.w != 17 ||
                source->squad_figure_rect.h != 17 ||
                !source->squad_figure_rect_raw4_hash ||
                out_plan->command_count >=
                    DM2_V1_GDAT_HUD_M11_COMMAND_MAX) {
                dm2_v1_gdat_hud_m11_command_plan_free(out_plan);
                return 0;
            }
            if (!dm2_v1_gdat_hud_add_command(loader, out_plan,
                    DM2_V1_GDAT_HUD_M11_COMMAND_FMTOWNS_SQUAD_FIGURE,
                    0x6600 + slot, &source->squad_figure_rect,
                    DM2_GDAT_CATEGORY_INTERFACE_GENERAL, 6,
                    dm2_v1_asset_squad_figure_field(loader, slot))) {
                dm2_v1_gdat_hud_m11_command_plan_free(out_plan);
                return 0;
            }
            figure_command = &out_plan->commands[out_plan->command_count - 1];
            if (figure_command->format != DM2_IMG_FMT_U4 ||
                figure_command->width != 136 ||
                figure_command->height != 17 ||
                figure_command->destination.w != 17 ||
                figure_command->destination.h != 17) {
                dm2_v1_gdat_hud_m11_command_plan_free(out_plan);
                return 0;
            }
            figure_command->destination_rect_id =
                source->squad_figure_rect_id;
            figure_command->destination_table_hash =
                source->squad_figure_rect_raw4_hash;
            uint8_t *cropped_pixels = (uint8_t *)malloc(17u * 17u);
            if (!cropped_pixels) {
                dm2_v1_gdat_hud_m11_command_plan_free(out_plan);
                return 0;
            }
            figure_frame = (party->champions[slot].towns_absdir + 4u -
                party->towns_party_direction) & 3u;
            if (figure_frame != source->squad_figure_direction) {
                dm2_v1_gdat_hud_m11_command_plan_free(out_plan);
                return 0;
            }
            if (party->towns_savegames1_b02 != 0u) figure_frame += 4;
            for (int y = 0; y < 17; ++y) {
                memcpy(cropped_pixels + y * 17,
                    figure_command->pixels + y * 136 + figure_frame * 17,
                    17u);
            }
            dm2_v1_asset_color_squad_figure(loader, slot, cropped_pixels,
                                            17u * 17u);
            dm2_v1_asset_free_pixels(figure_command->pixels);
            figure_command->pixels = cropped_pixels;
            figure_command->width = 17;
            figure_command->height = 17;
            figure_command->source_transparency_key = 12u;
            figure_command->source_state_flags = (uint8_t)(
                (source->squad_figure_direction <<
                    DM2_V1_GDAT_HUD_M11_TOWNS_DIRECTION_SHIFT) |
                (party->towns_savegames1_b02 != 0u
                    ? DM2_V1_GDAT_HUD_M11_TOWNS_INVISIBLE_FIGURE : 0u));
            figure_command->decoded_hash =
                dm2_v1_gdat_hud_m11_command_pixel_hash(figure_command);
            if (!figure_command->decoded_hash) {
                dm2_v1_gdat_hud_m11_command_plan_free(out_plan);
                return 0;
            }
        }
    }
        if (party->towns_selected_hero_source_bound) {
        const int selected = party->towns_selected_hero_index;
        const DM2_V1_GdatHudTownsSquadSlot *source;
        if (selected < 0 || selected >= party->champion_count ||
            !slots[selected].draw_selected_hero_icon ||
            slots[selected].selected_hero_direction > 3u ||
            slots[selected].selected_hero_variant > 1u ||
            slots[selected].selected_hero_rect_id != 0x5eu ||
            slots[selected].selected_hero_rect.w != 17 ||
            slots[selected].selected_hero_rect.h != 17 ||
            !slots[selected].selected_hero_rect_raw4_hash) {
            dm2_v1_gdat_hud_m11_command_plan_free(out_plan);
            return 0;
        }
        source = &slots[selected];
        if (!dm2_v1_gdat_hud_add_command(
                loader, out_plan,
                DM2_V1_GDAT_HUD_M11_COMMAND_FMTOWNS_SELECTED_HERO_ICON,
                0x6300 + selected, &source->selected_hero_rect,
                DM2_GDAT_CATEGORY_INTERFACE_GENERAL, 6,
                dm2_v1_asset_squad_figure_field(loader, selected))) {
            dm2_v1_gdat_hud_m11_command_plan_free(out_plan);
            return 0;
        }
        DM2_V1_GdatHudM11Command *selected_command =
            &out_plan->commands[out_plan->command_count - 1];
        const int expected_frame = source->selected_hero_direction +
            (source->selected_hero_variant ? 4 : 0);
        uint8_t *cropped_pixels;
        if (selected_command->format != DM2_IMG_FMT_U4 ||
            selected_command->width != 136 ||
            selected_command->height != 17 ||
            selected_command->destination.w != 17 ||
            selected_command->destination.h != 17) {
            dm2_v1_gdat_hud_m11_command_plan_free(out_plan);
            return 0;
        }
        cropped_pixels = (uint8_t *)malloc(17u * 17u);
        if (!cropped_pixels) {
            dm2_v1_gdat_hud_m11_command_plan_free(out_plan);
            return 0;
        }
        for (int y = 0; y < 17; ++y) {
            memcpy(cropped_pixels + y * 17,
                selected_command->pixels + y * 136 + expected_frame * 17,
                17u);
        }
        dm2_v1_asset_color_squad_figure(loader, selected, cropped_pixels,
                                        17u * 17u);
        dm2_v1_asset_free_pixels(selected_command->pixels);
        selected_command->pixels = cropped_pixels;
        selected_command->width = 17;
        selected_command->height = 17;
        selected_command->destination_rect_id =
            source->selected_hero_rect_id;
        selected_command->destination_table_hash =
            source->selected_hero_rect_raw4_hash;
        selected_command->source_state_flags = (uint8_t)(
            DM2_V1_GDAT_HUD_M11_TOWNS_COLOR_KEY_4 |
            (source->selected_hero_direction <<
             DM2_V1_GDAT_HUD_M11_TOWNS_DIRECTION_SHIFT) |
            (source->selected_hero_variant
                ? DM2_V1_GDAT_HUD_M11_TOWNS_SELECTED_ICON_VARIANT : 0u));
        selected_command->decoded_hash =
            dm2_v1_gdat_hud_m11_command_pixel_hash(selected_command);
        if (!selected_command->decoded_hash) {
            dm2_v1_gdat_hud_m11_command_plan_free(out_plan);
            return 0;
        }
    }
    /* Skproject/SKULLWIN/c_gui_draw.cpp::DM2_DRAW_PLAYER_ATTACK_DIR (785-795)
     * gates on ench_power, reads INTERFACE_GENERAL/7/ench_aura, selects the
     * relative-facing column and gametick row from its 4x4 sheet, then draws
     * at button-group offset (94,12). */
    for (slot = 0; slot < party->champion_count; ++slot) {
        const DM2_V1_GdatHudTownsSquadSlot *source = &slots[slot];
        DM2_V1_GdatHudM11Command *aura_command;
        DM2_V1_GdatImageMetadata metadata;
        uint8_t palette16[16];
        uint32_t palette_hash = 0u;
        int width = 0;
        int height = 0;
        DM2_ImageFormat format = DM2_IMG_FMT_UNKNOWN;
        uint8_t *pixels;
        if (!source->draw_enchantment_aura) continue;
        if (slot != party->towns_selected_hero_index ||
            !party->champions[slot].towns_ench_aura_source_bound ||
            party->champions[slot].towns_ench_power == 0 ||
            source->enchantment_aura_direction > 3u ||
            source->enchantment_aura_tick_frame > 3u ||
            source->enchantment_aura_id !=
                party->champions[slot].towns_ench_aura ||
            source->enchantment_aura_rect_id != 0x5eu ||
            source->enchantment_aura_rect.w != 21 ||
            source->enchantment_aura_rect.h != 21 ||
            !source->enchantment_aura_rect_raw4_hash ||
            !dm2_v1_asset_load_image_metadata(
                loader, DM2_GDAT_CATEGORY_INTERFACE_GENERAL, 7,
                source->enchantment_aura_id, &metadata) ||
            metadata.bits_per_pixel != 4u || metadata.width != 84u ||
            metadata.height != 84u ||
            !dm2_v1_asset_load_image_local_palette(
                loader, DM2_GDAT_CATEGORY_INTERFACE_GENERAL, 7,
                source->enchantment_aura_id, palette16, &palette_hash) ||
            !palette_hash) {
            dm2_v1_gdat_hud_m11_command_plan_free(out_plan);
            return 0;
        }
        pixels = dm2_v1_asset_load_image_field(
            loader, DM2_GDAT_CATEGORY_INTERFACE_GENERAL, 7,
            source->enchantment_aura_id, &width, &height, &format);
        if (!pixels || width != 84 || height != 84 ||
            format != DM2_IMG_FMT_U4) {
            dm2_v1_asset_free_pixels(pixels);
            dm2_v1_gdat_hud_m11_command_plan_free(out_plan);
            return 0;
        }
        if (out_plan->command_count >= DM2_V1_GDAT_HUD_M11_COMMAND_MAX) {
            dm2_v1_asset_free_pixels(pixels);
            dm2_v1_gdat_hud_m11_command_plan_free(out_plan);
            return 0;
        }
        aura_command = &out_plan->commands[out_plan->command_count++];
        memset(aura_command, 0, sizeof(*aura_command));
        aura_command->kind =
            DM2_V1_GDAT_HUD_M11_COMMAND_FMTOWNS_ENCHANTMENT_AURA;
        aura_command->viewport_gdat_index = 0x6400 + slot;
        aura_command->destination = source->enchantment_aura_rect;
        aura_command->destination_rect_id = source->enchantment_aura_rect_id;
        aura_command->destination_table_hash =
            source->enchantment_aura_rect_raw4_hash;
        aura_command->gdat_category = DM2_GDAT_CATEGORY_INTERFACE_GENERAL;
        aura_command->gdat_index = 7;
        aura_command->gdat_field = source->enchantment_aura_id;
        {
            size_t raw_size = 0u;
            const uint8_t *raw = dm2_v1_asset_load_typed_sized(
                loader, DM2_GDAT_CATEGORY_INTERFACE_GENERAL, 7,
                DM2_GDAT_ENTRY_TYPE_IMAGE, source->enchantment_aura_id,
                &raw_size);
            uint16_t raw_index;
            DM2_V1_GdatGfxRawMaterialReceipt material;
            if (!raw || raw_size == 0u || raw_size > UINT32_MAX ||
                !dm2_v1_gdat_hud_source_raw_index(
                    loader, raw, raw_size, &raw_index) ||
                !dm2_v1_gdat_allocate_gfx256_raw_material_receipt(
                    loader, raw_index, &material) ||
                material.source_bytes != raw ||
                material.source_byte_count != raw_size ||
                !material.receipt_hash) {
                dm2_v1_asset_free_pixels(pixels);
                dm2_v1_gdat_hud_m11_command_plan_free(out_plan);
                return 0;
            }
            aura_command->raw_hash = material.source_hash;
            aura_command->raw_byte_count = (uint32_t)raw_size;
            aura_command->material_raw_index = material.raw_index;
            aura_command->material_source_bytes = material.source_bytes;
            aura_command->material_source_byte_count =
                material.source_byte_count;
            aura_command->material_receipt_hash = material.receipt_hash;
        }
        aura_command->pixels = (uint8_t *)malloc(21u * 21u);
        if (!aura_command->pixels) {
            dm2_v1_asset_free_pixels(pixels);
            dm2_v1_gdat_hud_m11_command_plan_free(out_plan);
            return 0;
        }
        for (int y = 0; y < 21; ++y) {
            memcpy(aura_command->pixels + y * 21,
                pixels + (source->enchantment_aura_tick_frame * 21 + y) * 84 +
                    source->enchantment_aura_direction * 21,
                21u);
        }
        dm2_v1_asset_free_pixels(pixels);
        aura_command->width = 21;
        aura_command->height = 21;
        aura_command->format = DM2_IMG_FMT_U4;
        memcpy(aura_command->palette16, palette16, sizeof(palette16));
        aura_command->palette_hash = palette_hash;
        aura_command->source_state_flags =
            DM2_V1_GDAT_HUD_M11_TOWNS_AURA_COLOR_KEY_12;
        aura_command->animation_direction =
            source->enchantment_aura_direction;
        aura_command->animation_frame = source->enchantment_aura_tick_frame;
        aura_command->decoded_hash =
            dm2_v1_gdat_hud_m11_command_pixel_hash(aura_command);
        if (!aura_command->decoded_hash) {
            dm2_v1_gdat_hud_m11_command_plan_free(out_plan);
            return 0;
        }
    }
    /* SKProject c_gui_draw.cpp::DM2_DRAW_PLAYER_3STAT_PANE selects an
     * INTERFACE_GENERAL/2 state image and draws it to RAW4 rect 0xA1+hero.
     * These are the source's four top-row status panes, distinct from the
     * Towns right-side squad formation. */
    for (slot = 0; slot < party->champion_count; ++slot) {
        const DM2_V1_GdatHudTownsSquadSlot *source = &slots[slot];
        const DM2_V1_HudChampionState *hero = &party->champions[slot];
        DM2_V1_GdatHudM11Command *command;
        if (!source->valid || !hero->occupied) continue;
        if ((source->status_pane_field != 0 &&
             source->status_pane_field != 1 &&
             source->status_pane_field != 9) ||
            source->status_pane_rect_id != (uint16_t)(0xa1u + slot) ||
            !source->status_pane_rect_raw4_hash ||
            source->status_pane_rect.x < 0 ||
            source->status_pane_rect.y < 0 ||
            source->status_pane_rect.w <= 0 ||
            source->status_pane_rect.h <= 0 ||
            out_plan->command_count >= DM2_V1_GDAT_HUD_M11_COMMAND_MAX ||
            !dm2_v1_gdat_hud_add_command(
                loader, out_plan,
                DM2_V1_GDAT_HUD_M11_COMMAND_FMTOWNS_STATUS_PANE,
                0x6500 + slot, &source->status_pane_rect,
                DM2_GDAT_CATEGORY_INTERFACE_GENERAL, 2,
                source->status_pane_field)) {
            dm2_v1_gdat_hud_m11_command_plan_free(out_plan);
            return 0;
        }
        command = &out_plan->commands[out_plan->command_count - 1];
        command->destination_rect_id = source->status_pane_rect_id;
        command->destination_table_hash = source->status_pane_rect_raw4_hash;
        command->source_state_flags = (uint8_t)source->status_pane_field;
    }
    if (out_plan->command_count == 0) {
        dm2_v1_gdat_hud_m11_command_plan_free(out_plan);
        return 0;
    }
    /* SKProject skguidr5.cpp::DM2_guidraw_29ee_000f:4880-4902 uses
     * native arrow fields in both modes. The boot caller appends the six
     * arrow commands before publishing this plan to M11. */
    out_plan->source_native_layout = 1;
    out_plan->command_hash = dm2_v1_gdat_hud_command_hash(out_plan);
    out_plan->valid = out_plan->command_hash != 0u;
    if (!out_plan->valid) {
        dm2_v1_gdat_hud_m11_command_plan_free(out_plan);
        return 0;
    }
    return 1;
}

int dm2_v1_gdat_hud_m11_command_plan_build_source_move_arrows(
    const DM2_V1_AssetLoader *loader,
    const DM2_V1_ViewportRect destinations[6],
    DM2_V1_GdatHudM11CommandPlan *out_plan)
{
    if (!out_plan) return 0;
    memset(out_plan, 0, sizeof(*out_plan));
    /* DM2's Towns v4 GDAT uses the same source navigation family
     * INTERFACE_GENERAL/3/{2,4,...,12}; its destination rectangles are read
     * from the Towns RAW4 table by the caller. */
    if (!loader || (loader->gdat_version != 4u &&
                    loader->gdat_version != 5u) || !destinations ||
        !dm2_v1_asset_loader_verify(loader)) return 0;
    for (int arrow = 0; arrow < 6; ++arrow) {
        DM2_V1_GdatHudM11Command *command;
        if (destinations[arrow].x < 0 || destinations[arrow].y < 0 ||
            destinations[arrow].w <= 0 || destinations[arrow].h <= 0 ||
            destinations[arrow].x + destinations[arrow].w > DM2_VP_WIDTH ||
            destinations[arrow].y + destinations[arrow].h > DM2_VP_HEIGHT ||
            !dm2_v1_gdat_hud_add_command(loader, out_plan,
                DM2_V1_GDAT_HUD_M11_COMMAND_MOVE_ARROW, -1000 - arrow,
                &destinations[arrow], DM2_GDAT_CATEGORY_INTERFACE_GENERAL,
                3, 2 + arrow * 2)) {
            dm2_v1_gdat_hud_m11_command_plan_free(out_plan);
            return 0;
        }
        command = &out_plan->commands[out_plan->command_count - 1];
        command->destination_rect_id = (uint16_t)(40 + arrow);
        {
            DM2_V1_GdatImageMetadata metadata;
            uint32_t palette_hash = 2166136261u;
            if (!dm2_v1_asset_load_image_metadata(
                    loader, DM2_GDAT_CATEGORY_INTERFACE_GENERAL, 3,
                    2 + arrow * 2, &metadata) || metadata.bits_per_pixel != 4u) {
                dm2_v1_gdat_hud_m11_command_plan_free(out_plan);
                return 0;
            }
            for (int color = 0; color < 16; ++color) {
                palette_hash ^= command->palette16[color];
                palette_hash *= 16777619u;
            }
            command->palette_hash = palette_hash ? palette_hash : 1u;
        }
    }
    out_plan->source_native_layout = 1;
    out_plan->command_hash = dm2_v1_gdat_hud_command_hash(out_plan);
    out_plan->valid = out_plan->command_hash != 0u;
    if (!out_plan->valid) {
        dm2_v1_gdat_hud_m11_command_plan_free(out_plan);
        return 0;
    }
    return 1;
}

int dm2_v1_gdat_hud_m11_command_plan_set_push_pull_state(
    const DM2_V1_AssetLoader *loader,
    DM2_V1_GdatHudM11CommandPlan *plan,
    int active,
    int selected_arrow)
{
    DM2_V1_GdatHudM11Command replacement[6];
    int replacement_count = 0;
    unsigned int source_arrow_mask = 0u;

    memset(replacement, 0, sizeof(replacement));
    if (!loader || !plan || !plan->valid ||
        (!plan->source_native_layout && !plan->mac_native_layout &&
         !plan->amiga_native_move_arrows) ||
        plan->command_count < 6 ||
        plan->command_count > DM2_V1_GDAT_HUD_M11_COMMAND_MAX ||
        (active != 0 && active != 1) ||
        selected_arrow < -1 || selected_arrow > 5 ||
        (!active && selected_arrow != -1) ||
        plan->command_hash == 0u ||
        plan->command_hash != dm2_v1_gdat_hud_command_hash(plan)) {
        return 0;
    }
    for (int i = 0; i < plan->command_count; ++i) {
        const DM2_V1_GdatHudM11Command *candidate = &plan->commands[i];
        unsigned int bit;
        if (candidate->kind != DM2_V1_GDAT_HUD_M11_COMMAND_MOVE_ARROW)
            continue;
        if (candidate->destination_rect_id < 40u ||
            candidate->destination_rect_id > 45u)
            goto fail;
        bit = 1u << (candidate->destination_rect_id - 40u);
        if ((source_arrow_mask & bit) != 0u ||
            candidate->viewport_gdat_index !=
                -1000 - (int)(candidate->destination_rect_id - 40u) ||
            candidate->gdat_category !=
                DM2_GDAT_CATEGORY_INTERFACE_GENERAL ||
            candidate->gdat_index != 3 ||
            candidate->destination.w <= 0 ||
            candidate->destination.h <= 0) {
            goto fail;
        }
        source_arrow_mask |= bit;
    }
    if (source_arrow_mask != 0x3fu) goto fail;
    for (int arrow = 0; arrow < 6; ++arrow) {
        DM2_V1_GdatHudM11Command *source = NULL;
        DM2_V1_GdatHudM11CommandPlan one;
        int field = active ? 14 + arrow * 2 : 2 + arrow * 2;
        if (active && arrow == selected_arrow) ++field;
        for (int i = 0; i < plan->command_count; ++i) {
            DM2_V1_GdatHudM11Command *candidate = &plan->commands[i];
            if (candidate->kind == DM2_V1_GDAT_HUD_M11_COMMAND_MOVE_ARROW &&
                candidate->destination_rect_id == (uint16_t)(40 + arrow)) {
                source = candidate;
                break;
            }
        }
        if (!source || source->viewport_gdat_index != -1000 - arrow ||
            source->gdat_category != DM2_GDAT_CATEGORY_INTERFACE_GENERAL ||
            source->gdat_index != 3 ||
            source->destination.w <= 0 || source->destination.h <= 0) {
            goto fail;
        }
        memset(&one, 0, sizeof(one));
        if (!dm2_v1_gdat_hud_add_command(
                loader, &one, DM2_V1_GDAT_HUD_M11_COMMAND_MOVE_ARROW,
                -1000 - arrow, &source->destination,
                DM2_GDAT_CATEGORY_INTERFACE_GENERAL, 3, field) ||
            one.command_count != 1) {
            dm2_v1_gdat_hud_m11_command_plan_free(&one);
            goto fail;
        }
        replacement[arrow] = one.commands[0];
        one.commands[0].pixels = NULL;
        replacement[arrow].destination_rect_id = (uint16_t)(40 + arrow);
        replacement[arrow].destination_table_hash =
            source->destination_table_hash;
        ++replacement_count;
    }
    for (int arrow = 0; arrow < 6; ++arrow) {
        DM2_V1_GdatHudM11Command *destination = NULL;
        for (int i = 0; i < plan->command_count; ++i) {
            DM2_V1_GdatHudM11Command *candidate = &plan->commands[i];
            if (candidate->kind == DM2_V1_GDAT_HUD_M11_COMMAND_MOVE_ARROW &&
                candidate->destination_rect_id == (uint16_t)(40 + arrow)) {
                destination = candidate;
                break;
            }
        }
        dm2_v1_asset_free_pixels(destination->pixels);
        *destination = replacement[arrow];
        replacement[arrow].pixels = NULL;
    }
    plan->source_push_pull_active = active;
    plan->source_push_pull_selected_arrow = selected_arrow;
    plan->command_hash = dm2_v1_gdat_hud_command_hash(plan);
    plan->valid = plan->command_hash != 0u;
    return plan->valid;

fail:
    for (int i = 0; i < replacement_count; ++i)
        dm2_v1_asset_free_pixels(replacement[i].pixels);
    return 0;
}

int dm2_v1_gdat_hud_m11_command_plan_append_amiga_squad_figure(
    const DM2_V1_AssetLoader *loader,
    DM2_V1_GdatHudM11CommandPlan *plan,
    int hero_index,
    int relative_position,
    int figure_direction,
    int invisible,
    const DM2_V1_ViewportRect *destination,
    uint32_t destination_table_hash)
{
    DM2_V1_GdatImageMetadata metadata;
    DM2_V1_GdatHudM11Command *command;
    uint8_t *cropped;
    int frame;

    if (!loader || loader->gdat_version != 5u || !loader->big_endian ||
        !dm2_v1_asset_loader_uses_physical_16_color_palette(loader) ||
        !plan || !plan->valid || !destination || hero_index < 0 ||
        hero_index >= DM2_V1_HUD_CHAMPION_SLOT_COUNT ||
        relative_position < 0 || relative_position > 3 ||
        figure_direction < 0 || figure_direction > 3 ||
        destination->x < 0 || destination->y < 0 || destination->w != 17 ||
        destination->h != 17 ||
        destination->x + destination->w > DM2_VP_WIDTH ||
        destination->y + destination->h > DM2_VP_HEIGHT ||
        !destination_table_hash ||
        plan->command_count >= DM2_V1_GDAT_HUD_M11_COMMAND_MAX ||
        !dm2_v1_asset_load_image_metadata(
            loader, DM2_GDAT_CATEGORY_INTERFACE_GENERAL, 6,
            dm2_v1_asset_squad_figure_field(loader, hero_index),
            &metadata) || metadata.bits_per_pixel != 4u ||
        metadata.width != 136u || metadata.height != 17u) return 0;

    if (!dm2_v1_gdat_hud_add_command(
            loader, plan, DM2_V1_GDAT_HUD_M11_COMMAND_AMIGA_SQUAD_FIGURE,
            -0x7100 - hero_index, destination,
            DM2_GDAT_CATEGORY_INTERFACE_GENERAL, 6,
            dm2_v1_asset_squad_figure_field(loader, hero_index))) return 0;
    command = &plan->commands[plan->command_count - 1];
    if (command->format != DM2_IMG_FMT_IMG3 || command->width != 136 ||
        command->height != 17 || command->destination.w != 17 ||
        command->destination.h != 17) {
        dm2_v1_gdat_hud_m11_command_plan_free(plan);
        return 0;
    }
    frame = figure_direction + (invisible ? 4 : 0);
    cropped = (uint8_t *)malloc(17u * 17u);
    if (!cropped) {
        dm2_v1_gdat_hud_m11_command_plan_free(plan);
        return 0;
    }
    for (int y = 0; y < 17; ++y) {
        memcpy(cropped + y * 17,
            command->pixels + y * 136 + frame * 17, 17u);
    }
    dm2_v1_asset_color_squad_figure(loader, hero_index, cropped, 17u * 17u);
    dm2_v1_asset_free_pixels(command->pixels);
    command->pixels = cropped;
    command->width = 17;
    command->height = 17;
    command->source_transparency_key = 12u;
    command->source_state_flags = (uint8_t)(
        (figure_direction << DM2_V1_GDAT_HUD_M11_TOWNS_DIRECTION_SHIFT) |
        (invisible ? DM2_V1_GDAT_HUD_M11_TOWNS_INVISIBLE_FIGURE : 0u));
    command->destination_rect_id = (uint16_t)(0x35 + relative_position);
    command->destination_table_hash = destination_table_hash;
    command->animation_direction = (uint8_t)figure_direction;
    command->animation_frame = (uint8_t)(invisible ? 1u : 0u);
    command->decoded_hash = dm2_v1_gdat_hud_m11_command_pixel_hash(command);
    if (!command->decoded_hash) {
        dm2_v1_gdat_hud_m11_command_plan_free(plan);
        return 0;
    }
    plan->command_hash = dm2_v1_gdat_hud_command_hash(plan);
    plan->valid = plan->command_hash != 0u;
    return plan->valid;
}

int dm2_v1_gdat_hud_m11_command_plan_append_amiga_status_panes(
    const DM2_V1_AssetLoader *loader,
    DM2_V1_GdatHudM11CommandPlan *plan,
    const DM2_V1_HudPartyState *party,
    const DM2_V1_ViewportRect status_pane_destinations[4],
    uint32_t status_pane_table_hash)
{
    if (!loader || loader->gdat_version != 5u || !loader->big_endian ||
        !plan || !plan->valid || !party || !status_pane_destinations ||
        !status_pane_table_hash || !party->status_hero_source_bound ||
        party->champion_count < 0 || party->champion_count > 4 ||
        plan->command_hash != dm2_v1_gdat_hud_m11_command_plan_hash(plan))
        return 0;

    /* SKProject skguidrw.cpp::DRAW_PLAYER_3STAT_PANE uses
     * INTERFACE_GENERAL/2/{0,1,9} at RECT_0xA1 + champion. Bind only the
     * occupied champion states and preserve the original Amiga RAW4 table. */
    for (int slot = 0; slot < party->champion_count; ++slot) {
        const DM2_V1_HudChampionState *hero = &party->champions[slot];
        const DM2_V1_ViewportRect *destination =
            &status_pane_destinations[slot];
        const int pane_field = !hero->current_hp_source_bound ? -1
            : hero->current_hp == 0 ? 1
            : party->status_hero_index == slot ? 9 : 0;
        DM2_V1_GdatHudM11Command *command;
        if (!hero->occupied) continue;
        if (pane_field < 0 || destination->x < 0 || destination->y < 0 ||
            destination->w <= 0 || destination->h <= 0 ||
            destination->x + destination->w > DM2_VP_WIDTH ||
            destination->y + destination->h > DM2_VP_HEIGHT ||
            plan->command_count >= DM2_V1_GDAT_HUD_M11_COMMAND_MAX ||
            !dm2_v1_gdat_hud_add_command(
                loader, plan, DM2_V1_GDAT_HUD_M11_COMMAND_MAC_STATUS_PANE,
                0x6500 + slot, destination,
                DM2_GDAT_CATEGORY_INTERFACE_GENERAL, 2, pane_field))
            return 0;
        command = &plan->commands[plan->command_count - 1];
        command->destination_rect_id = (uint16_t)(0xa1 + slot);
        command->destination_table_hash = status_pane_table_hash;
        command->source_state_flags = (uint8_t)pane_field;
    }
    plan->command_hash = dm2_v1_gdat_hud_m11_command_plan_hash(plan);
    plan->valid = plan->command_hash != 0u;
    return plan->valid;
}

int dm2_v1_gdat_hud_m11_command_plan_build_mac_move_arrows(
    const DM2_V1_AssetLoader *loader,
    const DM2_V1_ViewportRect destinations[6],
    DM2_V1_GdatHudM11CommandPlan *out_plan)
{
    if (!dm2_v1_gdat_hud_m11_command_plan_build_source_move_arrows(
            loader, destinations, out_plan)) return 0;
    for (int arrow = 0; arrow < 6; ++arrow) {
        DM2_V1_GdatHudM11Command *command = &out_plan->commands[arrow];
        uint8_t local_palette[16];
        uint32_t local_palette_hash = 0u;
        if (command->kind != DM2_V1_GDAT_HUD_M11_COMMAND_MOVE_ARROW ||
            !dm2_v1_asset_load_image_local_palette(
                loader, DM2_GDAT_CATEGORY_INTERFACE_GENERAL, 3,
                2 + arrow * 2, local_palette, &local_palette_hash) ||
            !local_palette_hash) {
            dm2_v1_gdat_hud_m11_command_plan_free(out_plan);
            return 0;
        }
        memcpy(command->palette16, local_palette, sizeof(local_palette));
        command->palette_hash = local_palette_hash;
    }
    out_plan->mac_native_layout = 1;
    out_plan->command_hash = dm2_v1_gdat_hud_m11_command_plan_hash(out_plan);
    return out_plan->command_hash != 0u;
}

int dm2_v1_gdat_hud_m11_command_plan_build_source_native(
    const DM2_V1_AssetLoader *loader,
    const DM2_V1_ViewportRect arrow_destinations[6],
    const DM2_V1_HudPartyState *party,
    int selected_inventory_portrait_only,
    const DM2_V1_ViewportRect portrait_destinations[4],
    uint32_t portrait_table_hash,
    const DM2_V1_ViewportRect status_pane_destinations[4],
    uint32_t status_pane_table_hash,
    DM2_V1_GdatHudM11CommandPlan *out_plan)
{
    if (!party || !portrait_destinations || !portrait_table_hash ||
        !status_pane_destinations || !status_pane_table_hash ||
        !party->status_hero_source_bound ||
        party->champion_count > 4 ||
        !dm2_v1_gdat_hud_m11_command_plan_build_source_move_arrows(
            loader, arrow_destinations, out_plan)) return 0;
    for (int slot = 0; slot < 4; ++slot) {
        const DM2_V1_HudChampionState *champion = &party->champions[slot];
        const DM2_V1_ViewportRect *destination = &portrait_destinations[slot];
        if (slot >= party->champion_count || !champion->occupied ||
            (champion->current_hp_source_bound && champion->current_hp == 0))
            continue;
        /* SKWIN/SkWinCore.cpp:14588,14661 draws the picture only for
         * glbChampionInventory during REFRESH_PLAYER_STAT_DISP. */
        if (selected_inventory_portrait_only &&
            party->status_hero_index != slot) continue;
        if (!champion->portrait_type_source_bound || destination->x < 0 ||
            destination->y < 0 || destination->w <= 0 || destination->h <= 0 ||
            destination->x + destination->w > DM2_VP_WIDTH ||
            destination->y + destination->h > DM2_VP_HEIGHT ||
            !dm2_v1_gdat_hud_add_command(loader, out_plan,
                DM2_V1_GDAT_HUD_M11_COMMAND_CHAMPION_PORTRAIT,
                champion->portrait_index, destination, -1, -1, -1)) {
            dm2_v1_gdat_hud_m11_command_plan_free(out_plan);
            return 0;
        }
        DM2_V1_GdatHudM11Command *command =
            &out_plan->commands[out_plan->command_count - 1];
        command->destination_rect_id = (uint16_t)(173 + slot);
        command->destination_table_hash = portrait_table_hash;
    }
    for (int slot = 0; slot < party->champion_count; ++slot) {
        const DM2_V1_HudChampionState *champion = &party->champions[slot];
        const DM2_V1_ViewportRect *destination =
            &status_pane_destinations[slot];
        const int pane_field = !champion->current_hp_source_bound ? -1
            : champion->current_hp == 0 ? 1
            : party->status_hero_index == slot ? 9 : 0;
        DM2_V1_GdatHudM11Command *command;
        if (!champion->occupied) continue;
        if (pane_field < 0 || destination->x < 0 || destination->y < 0 ||
            destination->w <= 0 || destination->h <= 0 ||
            destination->x + destination->w > DM2_VP_WIDTH ||
            destination->y + destination->h > DM2_VP_HEIGHT ||
            !dm2_v1_gdat_hud_add_command(loader, out_plan,
                DM2_V1_GDAT_HUD_M11_COMMAND_MAC_STATUS_PANE,
                0x6500 + slot, destination,
                DM2_GDAT_CATEGORY_INTERFACE_GENERAL, 2, pane_field)) {
            dm2_v1_gdat_hud_m11_command_plan_free(out_plan);
            return 0;
        }
        command = &out_plan->commands[out_plan->command_count - 1];
        command->destination_rect_id = (uint16_t)(0xa1 + slot);
        command->destination_table_hash = status_pane_table_hash;
        command->source_state_flags = (uint8_t)pane_field;
    }
    out_plan->command_hash = dm2_v1_gdat_hud_command_hash(out_plan);
    if (!out_plan->command_hash) {
        dm2_v1_gdat_hud_m11_command_plan_free(out_plan);
        return 0;
    }
    return 1;
}

int dm2_v1_gdat_hud_m11_command_plan_build_mac_native(
    const DM2_V1_AssetLoader *loader,
    const DM2_V1_ViewportRect arrow_destinations[6],
    const DM2_V1_HudPartyState *party,
    const DM2_V1_ViewportRect portrait_destinations[4],
    uint32_t portrait_table_hash,
    const DM2_V1_ViewportRect status_pane_destinations[4],
    uint32_t status_pane_table_hash,
    DM2_V1_GdatHudM11CommandPlan *out_plan)
{
    if (!dm2_v1_gdat_hud_m11_command_plan_build_source_native(
            loader, arrow_destinations, party, 1, portrait_destinations,
            portrait_table_hash, status_pane_destinations,
            status_pane_table_hash, out_plan)) return 0;
    out_plan->mac_native_layout = 1;
    out_plan->command_hash = dm2_v1_gdat_hud_m11_command_plan_hash(out_plan);
    return out_plan->command_hash != 0u;
}

int dm2_v1_gdat_hud_m11_command_plan_bind_portrait_destinations(
    DM2_V1_GdatHudM11CommandPlan *plan,
    const DM2_V1_HudPartyState *party,
    const DM2_V1_ViewportRect portrait_destinations[4],
    uint32_t source_table_hash)
{
    int slot;
    int command_index = DM2_V1_GDAT_HUD_M11_STATIC_COMMAND_COUNT;
    if (!plan || !plan->valid || plan->command_count <
            DM2_V1_GDAT_HUD_M11_STATIC_COMMAND_COUNT ||
        plan->command_count > DM2_V1_GDAT_HUD_M11_COMMAND_MAX ||
        !party || !portrait_destinations ||
        source_table_hash == 0u) return 0;
    for (slot = 0; slot < 4; ++slot) {
        DM2_V1_GdatHudM11Command *command;
        const DM2_V1_ViewportRect *destination = &portrait_destinations[slot];
        if (slot >= party->champion_count || !party->champions[slot].occupied ||
            (party->champions[slot].current_hp_source_bound &&
             party->champions[slot].current_hp == 0)) {
            continue;
        }
        if (!party->champions[slot].portrait_type_source_bound) {
            dm2_v1_gdat_hud_m11_command_plan_free(plan);
            return 0;
        }
        if (command_index >= plan->command_count) break;
        command = &plan->commands[command_index];
        if (command->kind != DM2_V1_GDAT_HUD_M11_COMMAND_CHAMPION_PORTRAIT ||
            !((command->gdat_category == DM2_GDAT_CATEGORY_CHAMPIONS &&
               command->gdat_index == party->champions[slot].portrait_index &&
               command->gdat_field == 0) ||
              (command->gdat_category ==
                   DM2_V1_GDAT_CHAMPION_PORTRAIT_DEFAULT_CATEGORY &&
               command->gdat_index ==
                   DM2_V1_GDAT_CHAMPION_PORTRAIT_DEFAULT_INDEX &&
               command->gdat_field ==
                   DM2_V1_GDAT_CHAMPION_PORTRAIT_DEFAULT_FIELD)) ||
            destination->x < 0 || destination->y < 0 || destination->w <= 0 ||
            destination->h <= 0 || destination->x + destination->w > DM2_VP_WIDTH ||
            destination->y + destination->h > DM2_VP_HEIGHT) {
            dm2_v1_gdat_hud_m11_command_plan_free(plan);
            return 0;
        }
        command->destination = *destination;
        command->destination_rect_id = (uint16_t)(173 + slot);
        command->destination_table_hash = source_table_hash;
        ++command_index;
    }
    if (command_index != plan->command_count) {
        dm2_v1_gdat_hud_m11_command_plan_free(plan);
        return 0;
    }
    plan->command_hash = dm2_v1_gdat_hud_command_hash(plan);
    if (plan->command_hash == 0u) {
        dm2_v1_gdat_hud_m11_command_plan_free(plan);
        return 0;
    }
    return 1;
}
