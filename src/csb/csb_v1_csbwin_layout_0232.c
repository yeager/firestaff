#include "csb_v1_csbwin_layout_0232.h"
#include "csb_v1_graphics_atari_st_loader_pc34_compat.h"
#include "fs_portable_compat.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

enum {
    CSBWIN_0232_PARTY_DIRECTION_OFFSET = 376,
    CSBWIN_0232_EYE_BOX_OFFSET = 424,
    CSBWIN_0232_MOUTH_BOX_OFFSET = 432,
    CSBWIN_0232_POISON_BOX_OFFSET = 864,
    CSBWIN_0232_WATER_LABEL_BOX_OFFSET = 872,
    CSBWIN_0232_FOOD_LABEL_BOX_OFFSET = 880,
    CSBWIN_0232_FOOD_WATER_BOX_OFFSET = 904,
    CSBWIN_0232_ICON_DISPLAY_OFFSET = 914,
    CSBWIN_0232_OBJECT_GRAPHIC_FIRST_OFFSET = 1218,
    CSBWIN_0232_PALETTE_BRIGHTNESS_OFFSET = 748,
    CSBWIN_0232_TORCH_LIGHT_POWER_OFFSET = 760,
    /* Atari C232 starts with palette color 0 at 1278. DATA.C G0021
     * lists six 16-color ST palettes; starting at 1280 shifts every color. */
    CSBWIN_0232_VIEWPORT_PALETTE_OFFSET = 1278,
    CSBWIN_0232_DEFAULT_GRAPHIC_LIST_OFFSET = 1534,
    CSBWIN_0232_MOVEMENT_BOX_OFFSET = 1802,
    CSBWIN_0232_MAGIC_BOX_OFFSET = 1818,
    CSBWIN_0232_RECT_SIZE = 8
};

static int16_t csb_v1_csbwin_layout_0232_read_be16(const uint8_t *bytes)
{
    return (int16_t)(((uint16_t)bytes[0] << 8) | bytes[1]);
}

static uint16_t csb_v1_csbwin_layout_0232_read_u16be(const uint8_t *bytes)
{
    return (uint16_t)(((uint16_t)bytes[0] << 8) | bytes[1]);
}

static void csb_v1_csbwin_layout_0232_read_rect(
    const uint8_t *bytes, CSB_V1_CSBWinRect0232 *out_rect)
{
    out_rect->x1 = csb_v1_csbwin_layout_0232_read_be16(bytes);
    out_rect->x2 = csb_v1_csbwin_layout_0232_read_be16(bytes + 2);
    out_rect->y1 = csb_v1_csbwin_layout_0232_read_be16(bytes + 4);
    out_rect->y2 = csb_v1_csbwin_layout_0232_read_be16(bytes + 6);
}

int csb_v1_csbwin_layout_0232_rect_is_screen_valid(
    const CSB_V1_CSBWinRect0232 *rect)
{
    return rect && rect->x1 >= 0 && rect->x1 <= rect->x2 &&
        rect->x2 < 320 && rect->y1 >= 0 && rect->y1 <= rect->y2 &&
        rect->y2 < 200;
}

int csb_v1_csbwin_layout_0232_decode(
    const uint8_t *decoded_graphic, size_t decoded_size,
    CSB_V1_CSBWinLayout0232 *out_layout)
{
    size_t index;

    if (!out_layout) return 0;
    memset(out_layout, 0, sizeof(*out_layout));
    if (!decoded_graphic || decoded_size != CSB_V1_CSBWIN_LAYOUT_0232_DECODED_SIZE) {
        return 0;
    }
    for (index = 0; index < 4u; ++index) {
        csb_v1_csbwin_layout_0232_read_rect(
            decoded_graphic + CSBWIN_0232_PARTY_DIRECTION_OFFSET +
                index * CSBWIN_0232_RECT_SIZE,
            &out_layout->party_direction[index]);
    }
    csb_v1_csbwin_layout_0232_read_rect(
        decoded_graphic + CSBWIN_0232_EYE_BOX_OFFSET, &out_layout->eye_box);
    csb_v1_csbwin_layout_0232_read_rect(
        decoded_graphic + CSBWIN_0232_MOUTH_BOX_OFFSET, &out_layout->mouth_box);
    csb_v1_csbwin_layout_0232_read_rect(
        decoded_graphic + CSBWIN_0232_POISON_BOX_OFFSET, &out_layout->poison_box);
    csb_v1_csbwin_layout_0232_read_rect(
        decoded_graphic + CSBWIN_0232_FOOD_WATER_BOX_OFFSET,
        &out_layout->food_water_box);
    csb_v1_csbwin_layout_0232_read_rect(
        decoded_graphic + CSBWIN_0232_FOOD_LABEL_BOX_OFFSET,
        &out_layout->food_label_box);
    csb_v1_csbwin_layout_0232_read_rect(
        decoded_graphic + CSBWIN_0232_WATER_LABEL_BOX_OFFSET,
        &out_layout->water_label_box);
    csb_v1_csbwin_layout_0232_read_rect(
        decoded_graphic + CSBWIN_0232_MOVEMENT_BOX_OFFSET,
        &out_layout->movement_box);
    csb_v1_csbwin_layout_0232_read_rect(
        decoded_graphic + CSBWIN_0232_MAGIC_BOX_OFFSET, &out_layout->magic_box);
    for (index = 0; index < CSB_V1_CSBWIN_LAYOUT_0232_ICON_COUNT; ++index) {
        const uint8_t *entry = decoded_graphic +
            CSBWIN_0232_ICON_DISPLAY_OFFSET + index * 6u;
        out_layout->icon_display[index].pixel_x =
            csb_v1_csbwin_layout_0232_read_be16(entry);
        out_layout->icon_display[index].pixel_y =
            csb_v1_csbwin_layout_0232_read_be16(entry + 2u);
        out_layout->icon_display[index].object_type =
            csb_v1_csbwin_layout_0232_read_be16(entry + 4u);
    }
    for (index = 0; index < CSB_V1_CSBWIN_LAYOUT_0232_OBJECT_GRAPHIC_GROUPS;
         ++index) {
        out_layout->object_graphic_first[index] =
            csb_v1_csbwin_layout_0232_read_u16be(decoded_graphic +
                CSBWIN_0232_OBJECT_GRAPHIC_FIRST_OFFSET + index * 2u);
    }
    for (index = 0u;
         index < CSB_V1_CSBWIN_LAYOUT_0232_VIEWPORT_PALETTE_COUNT *
             CSB_V1_CSBWIN_LAYOUT_0232_PALETTE_COLOR_COUNT;
         ++index) {
        out_layout->viewport_palettes[
            index / CSB_V1_CSBWIN_LAYOUT_0232_PALETTE_COLOR_COUNT][
            index % CSB_V1_CSBWIN_LAYOUT_0232_PALETTE_COLOR_COUNT] =
            csb_v1_csbwin_layout_0232_read_u16be(decoded_graphic +
                CSBWIN_0232_VIEWPORT_PALETTE_OFFSET + index * 2u);
    }
    for (index = 0u; index < 6u; ++index) {
        out_layout->palette_brightness[index] =
            csb_v1_csbwin_layout_0232_read_be16(decoded_graphic +
                CSBWIN_0232_PALETTE_BRIGHTNESS_OFFSET + index * 2u);
    }
    for (index = 0u; index < 16u; ++index) {
        out_layout->torch_light_power[index] =
            csb_v1_csbwin_layout_0232_read_be16(decoded_graphic +
                CSBWIN_0232_TORCH_LIGHT_POWER_OFFSET + index * 2u);
    }
    for (index = 0; index < CSB_V1_CSBWIN_LAYOUT_0232_DEFAULT_GRAPHIC_COUNT;
         ++index) {
        out_layout->default_graphic_list[index] =
            csb_v1_csbwin_layout_0232_read_u16be(decoded_graphic +
                CSBWIN_0232_DEFAULT_GRAPHIC_LIST_OFFSET + index * 2u);
    }
    out_layout->valid = 1;
    return 1;
}

int csb_v1_csbwin_layout_0232_select_light_palette(
    const CSB_V1_CSBWinLayout0232 *layout, int experience_multiplier,
    int magical_light, const uint8_t torch_charges[8], uint8_t *out_palette_index)
{
    uint8_t sorted[8];
    int total_light = 0;
    int index;
    int i;

    if (out_palette_index) *out_palette_index = 0u;
    if (!layout || !layout->valid || !torch_charges || !out_palette_index ||
        experience_multiplier < 0) return 0;
    if (experience_multiplier == 0) return 1;
    memcpy(sorted, torch_charges, sizeof(sorted));
    /* F0337 sorts four entries, then consumes the first five entries.
     * The fifth is the first remaining entry, not necessarily the strongest
     * of the remaining four. */
    for (i = 0; i < 4; ++i) {
        int j;
        for (j = i + 1; j < 8; ++j) {
            if (sorted[j] > sorted[i]) {
                uint8_t temp = sorted[i]; sorted[i] = sorted[j]; sorted[j] = temp;
            }
        }
    }
    for (i = 0; i < 5; ++i) {
        if (sorted[i] != 0u) {
            const unsigned shift = (unsigned)(6 - i);
            total_light += (int)(((uint16_t)(layout->torch_light_power[sorted[i] & 15u] << shift)) >> 6);
        }
    }
    total_light += magical_light;
    index = total_light > 0 ? 0 : 5;
    while (index < 5 && layout->palette_brightness[index] > total_light) ++index;
    *out_palette_index = (uint8_t)index;
    return 1;
}

int csb_v1_csbwin_layout_0232_read_graphics_dat(
    const char *graphics_dat_path, CSB_V1_CSBWinLayout0232 *out_layout)
{
    static char cached_path[FSP_PATH_MAX];
    static CSB_V1_CSBWinLayout0232 cached_layout;
    static int cache_attempted;
    static int cache_ok;
    CSB_AtariStLoader loader;
    uint8_t *decoded = NULL;
    int ok = 0;

    if (!out_layout) return 0;
    memset(out_layout, 0, sizeof(*out_layout));
    if (!graphics_dat_path || !graphics_dat_path[0]) return 0;

    /* GRAPHICS.DAT can live inside a compressed 7z/ZIP chain. Reopening and
     * decoding that whole chain for C232 on every Atari gameplay frame made
     * rendering spend its time in LZMA. A runtime session keeps its selected
     * original media immutable, so cache the decoded layout by its full
     * virtual path. Rendering and input dispatch share this same record. */
    if (cache_attempted && strcmp(cached_path, graphics_dat_path) == 0) {
        if (cache_ok) *out_layout = cached_layout;
        return cache_ok;
    }
    cache_attempted = 1;
    cache_ok = 0;
    snprintf(cached_path, sizeof(cached_path), "%s", graphics_dat_path);
    memset(&cached_layout, 0, sizeof(cached_layout));

    csb_atari_st_graphics_loader_init(&loader);
    if (!csb_atari_st_graphics_loader_open(&loader, graphics_dat_path) ||
        loader.item_count != 563u || loader.items[0x232u].decompressed_size !=
            CSB_V1_CSBWIN_LAYOUT_0232_DECODED_SIZE) {
        goto done;
    }
    decoded = (uint8_t *)malloc(CSB_V1_CSBWIN_LAYOUT_0232_DECODED_SIZE);
    if (!decoded || csb_atari_st_graphics_loader_read_item(
            &loader, 0x232u, decoded,
            CSB_V1_CSBWIN_LAYOUT_0232_DECODED_SIZE) !=
            (int)CSB_V1_CSBWIN_LAYOUT_0232_DECODED_SIZE) {
        goto done;
    }
    ok = csb_v1_csbwin_layout_0232_decode(
        decoded, CSB_V1_CSBWIN_LAYOUT_0232_DECODED_SIZE, &cached_layout);
done:
    free(decoded);
    csb_atari_st_graphics_loader_close(&loader);
    cache_ok = ok;
    cache_attempted = ok;
    if (!ok) cached_path[0] = '\0';
    if (cache_ok) *out_layout = cached_layout;
    return ok;
}

static int csb_v1_csbwin_layout_0232_append_hud_material(
    CSB_V1_CSBWinHudMaterialPlan0232 *plan,
    CSB_V1_CSBWinHudMaterialKind0232 kind, uint16_t graphic_index,
    uint16_t source_x, const CSB_V1_CSBWinRect0232 *destination)
{
    CSB_V1_CSBWinHudMaterial0232 *entry;

    if (!plan || !destination || plan->count >=
        CSB_V1_CSBWIN_LAYOUT_0232_HUD_MATERIAL_COUNT) return 0;
    entry = &plan->entries[plan->count++];
    entry->kind = kind;
    entry->graphic_index = graphic_index;
    entry->source_x = source_x;
    entry->destination = *destination;
    return 1;
}

int csb_v1_csbwin_layout_0232_build_hud_material_plan(
    const CSB_V1_CSBWinLayout0232 *layout,
    CSB_V1_CSBWinHudMaterialPlan0232 *out_plan)
{
    if (!out_plan) return 0;
    memset(out_plan, 0, sizeof(*out_plan));
    if (!layout || !layout->valid ||
        !csb_v1_csbwin_layout_0232_rect_is_screen_valid(
            &layout->food_water_box) ||
        !csb_v1_csbwin_layout_0232_rect_is_screen_valid(
            &layout->food_label_box) ||
        !csb_v1_csbwin_layout_0232_rect_is_screen_valid(
            &layout->water_label_box) ||
        !csb_v1_csbwin_layout_0232_rect_is_screen_valid(&layout->poison_box) ||
        !csb_v1_csbwin_layout_0232_rect_is_screen_valid(
            &layout->movement_box) ||
        !csb_v1_csbwin_layout_0232_rect_is_screen_valid(&layout->magic_box)) {
        return 0;
    }
    /* F0292's C028 champion icons depend on the live party. They are
     * drawn separately after the static movement and magic materials. */
    /* ReDMCSB DEFS.H:8152 declares F0345_INVENTORY_DrawPanel_FoodWaterPoisoned
     * as a separate inventory draw. These four rectangles are transient C017
     * content; composing them in the static plan put the panel over F0128
     * even while inventory was closed. */
    if (!csb_v1_csbwin_layout_0232_append_hud_material(
            out_plan, CSB_V1_CSBWIN_HUD_MATERIAL_MOVEMENT, 13u, 0u,
            &layout->movement_box) ||
        !csb_v1_csbwin_layout_0232_append_hud_material(
            out_plan, CSB_V1_CSBWIN_HUD_MATERIAL_MAGIC, 9u, 0u,
            &layout->magic_box)) {
        memset(out_plan, 0, sizeof(*out_plan));
        return 0;
    }
    out_plan->valid = out_plan->count ==
        CSB_V1_CSBWIN_LAYOUT_0232_HUD_MATERIAL_COUNT;
    return out_plan->valid;
}

int csb_v1_csbwin_layout_0232_build_inventory_icon_material(
    const CSB_V1_CSBWinLayout0232 *layout, uint16_t source_slot,
    uint16_t object_name_index,
    CSB_V1_CSBWinInventoryIconMaterial0232 *out_material)
{
    size_t group;
    uint16_t relative_index;
    const CSB_V1_CSBWinIconDisplay0232 *destination;

    if (!out_material) return 0;
    memset(out_material, 0, sizeof(*out_material));
    if (!layout || !layout->valid ||
        source_slot >= CSB_V1_CSBWIN_LAYOUT_0232_INVENTORY_SLOT_COUNT ||
        layout->object_graphic_first[0] != 0u) {
        return 0;
    }
    group = 0u;
    for (size_t index = 1u;
         index < CSB_V1_CSBWIN_LAYOUT_0232_OBJECT_GRAPHIC_GROUPS; ++index) {
        if (layout->object_graphic_first[index] <=
                layout->object_graphic_first[index - 1u]) {
            return 0;
        }
        if (object_name_index >= layout->object_graphic_first[index]) {
            group = index;
        }
    }
    relative_index = (uint16_t)(object_name_index -
        layout->object_graphic_first[group]);
    destination = &layout->icon_display[
        CSB_V1_CSBWIN_LAYOUT_0232_INVENTORY_SLOT_FIRST + source_slot];
    if (destination->pixel_x < 0 || destination->pixel_y < 0 ||
        destination->pixel_x > 208 || destination->pixel_y > 120) {
        return 0;
    }
    out_material->graphic_index =
        (uint16_t)(CSB_V1_CSBWIN_LAYOUT_0232_OBJECT_GRAPHIC_FIRST + group);
    out_material->source_x = (uint16_t)((relative_index & 15u) * 16u);
    out_material->source_y = (uint16_t)((relative_index & 0xfff0u));
    out_material->destination = *destination;
    out_material->valid = 1;
    return 1;
}

int csb_v1_csbwin_layout_0232_inventory_face_at_point(
    const CSB_V1_CSBWinLayout0232 *layout, int viewport_x, int viewport_y,
    int x, int y, int *out_command)
{
    const CSB_V1_CSBWinRect0232 *boxes[2];
    int i;
    if (out_command) *out_command = 0;
    if (!layout || !layout->valid) return 0;
    boxes[0] = &layout->mouth_box;
    boxes[1] = &layout->eye_box;
    for (i = 0; i < 2; ++i) {
        const CSB_V1_CSBWinRect0232 *box = boxes[i];
        if (box->x1 < 0 || box->y1 < 0 ||
            box->x2 - box->x1 != 17 || box->y2 - box->y1 != 17)
            continue;
        if (x >= viewport_x + box->x1 + 1 &&
            x <= viewport_x + box->x2 - 1 &&
            y >= viewport_y + box->y1 + 1 &&
            y <= viewport_y + box->y2 - 1) {
            if (out_command) *out_command = 70 + i;
            return 1;
        }
    }
    return 0;
}

int csb_v1_csbwin_layout_0232_inventory_slot_at_point(
    const CSB_V1_CSBWinLayout0232 *layout, int viewport_x, int viewport_y,
    int x, int y, uint16_t *out_source_slot)
{
    size_t source_slot;

    if (out_source_slot) *out_source_slot = UINT16_MAX;
    if (!layout || !layout->valid) return 0;
    for (source_slot = 0u;
         source_slot < CSB_V1_CSBWIN_LAYOUT_0232_INVENTORY_SLOT_COUNT;
         ++source_slot) {
        const CSB_V1_CSBWinIconDisplay0232 *icon = &layout->icon_display[
            CSB_V1_CSBWIN_LAYOUT_0232_INVENTORY_SLOT_FIRST + source_slot];
        /* COMMAND.C G0449 uses the 16x16 icon zone. F0619 adds a
         * separate one-pixel margin only when drawing the slot border. */
        const int left = viewport_x + icon->pixel_x;
        const int top = viewport_y + icon->pixel_y;

        if (icon->pixel_x < 0 || icon->pixel_y < 0) return 0;
        if (x >= left && x < left + 16 && y >= top && y < top + 16) {
            if (out_source_slot) *out_source_slot = (uint16_t)source_slot;
            return 1;
        }
    }
    return 0;
}

static uint32_t csb_v1_csbwin_layout_0232_hash_bytes(
    uint32_t hash, const uint8_t *bytes, size_t size)
{
    size_t index;

    for (index = 0; index < size; ++index) {
        hash ^= bytes[index];
        hash *= UINT32_C(16777619);
    }
    return hash;
}

/* CHAMDRAW.C F0292:1018-1030, M026. Each icon is 19x14,
 * with color 12 transparent over the champion's assigned background. */
int csb_v1_csbwin_layout_0232_draw_champion_icons(
    const CSB_V1_CSBWinLayout0232 *layout,
    const CSB_V1_CSBWinChampionIcon0232 champions[4],
    int party_direction, int held_icon_ordinal,
    CSB_V1_CSBWinHudPixelResolver0232 resolver, void *resolver_user_data,
    uint8_t *pixels, size_t size)
{
    static const uint8_t colors[4] = {7u, 11u, 8u, 14u};
    const uint8_t *atlas = NULL;
    int width = 0, height = 0, i, x, y, need_atlas = 0;
    if (!layout || !layout->valid || !champions || !resolver || !pixels ||
        size < 320u * 200u || party_direction < 0 || party_direction > 3 ||
        held_icon_ordinal < 0 || held_icon_ordinal > 4) return 0;
    for (i = 0; i < 4; ++i) {
        const CSB_V1_CSBWinRect0232 *r = &layout->party_direction[i];
        if (!csb_v1_csbwin_layout_0232_rect_is_screen_valid(r) ||
            r->x2 - r->x1 != 18 || r->y2 - r->y1 != 13 ||
            (champions[i].living &&
             (champions[i].cell > 3 || champions[i].direction > 3))) return 0;
        if (champions[i].living &&
            (((champions[i].cell + 4 - party_direction) & 3) + 1) != held_icon_ordinal)
            need_atlas = 1;
    }
    if (need_atlas && (!resolver(resolver_user_data, 28u, &atlas, &width, &height) ||
                       !atlas || width < 76 || height < 14)) return 0;
    /* Clear the four screen cells before repainting the living champions.
     * This also removes icons left behind after a party turn or death. */
    for (i = 0; i < 4; ++i) {
        const CSB_V1_CSBWinRect0232 *r = &layout->party_direction[i];
        for (y = r->y1; y <= r->y2; ++y)
            for (x = r->x1; x <= r->x2; ++x)
                pixels[(size_t)y * 320u + (size_t)x] = 0u;
    }
    for (i = 0; i < 4; ++i) {
        const CSB_V1_CSBWinRect0232 *r;
        int cell, facing;
        if (!champions[i].living) continue;
        cell = (champions[i].cell + 4 - party_direction) & 3;
        facing = (champions[i].direction + 4 - party_direction) & 3;
        if (cell + 1 == held_icon_ordinal) continue;
        r = &layout->party_direction[cell];
        for (y = 0; y < 14; ++y) {
            for (x = 0; x < 19; ++x) {
                uint8_t color = atlas[(size_t)y * (size_t)width +
                                      (size_t)(facing * 19 + x)];
                pixels[(size_t)(r->y1 + y) * 320u + (size_t)(r->x1 + x)] =
                    color == 12u ? colors[i] : color;
            }
        }
    }
    return 1;
}

int csb_v1_csbwin_layout_0232_compose_hud(
    const CSB_V1_CSBWinHudMaterialPlan0232 *plan,
    CSB_V1_CSBWinHudPixelResolver0232 resolver, void *resolver_user_data,
    uint8_t *out_pixels, size_t out_size,
    CSB_V1_CSBWinHudCompositionReceipt0232 *out_receipt)
{
    enum { SCREEN_WIDTH = 320, SCREEN_HEIGHT = 200 };
    uint8_t candidate[SCREEN_WIDTH * SCREEN_HEIGHT];
    uint32_t source_hash = UINT32_C(2166136261);
    size_t index;

    if (out_receipt) memset(out_receipt, 0, sizeof(*out_receipt));
    if (!plan || !plan->valid ||
        plan->count != CSB_V1_CSBWIN_LAYOUT_0232_HUD_MATERIAL_COUNT ||
        !resolver || !out_pixels || out_size < sizeof(candidate)) {
        return 0;
    }
    memcpy(candidate, out_pixels, sizeof(candidate));
    for (index = 0; index < plan->count; ++index) {
        const CSB_V1_CSBWinHudMaterial0232 *entry = &plan->entries[index];
        const uint8_t *source = NULL;
        int source_width = 0;
        int source_height = 0;
        int destination_width;
        int destination_height;
        int row;

        if (!csb_v1_csbwin_layout_0232_rect_is_screen_valid(
                &entry->destination) ||
            !resolver(resolver_user_data, entry->graphic_index, &source,
                      &source_width, &source_height) || !source ||
            source_width <= 0 || source_height <= 0) {
            return 0;
        }
        destination_width = entry->destination.x2 - entry->destination.x1 + 1;
        destination_height = entry->destination.y2 - entry->destination.y1 + 1;
        if (entry->source_x > (uint16_t)source_width ||
            destination_width > source_width - (int)entry->source_x ||
            destination_height > source_height) {
            return 0;
        }
        for (row = 0; row < destination_height; ++row) {
            const uint8_t *source_row = source + (size_t)row *
                (size_t)source_width + entry->source_x;
            uint8_t *destination_row = candidate +
                (size_t)(entry->destination.y1 + row) * SCREEN_WIDTH +
                entry->destination.x1;

            memcpy(destination_row, source_row, (size_t)destination_width);
            source_hash = csb_v1_csbwin_layout_0232_hash_bytes(
                source_hash, source_row, (size_t)destination_width);
        }
    }
    memcpy(out_pixels, candidate, sizeof(candidate));
    if (out_receipt) {
        out_receipt->valid = 1;
        out_receipt->material_count = plan->count;
        out_receipt->source_hash = source_hash;
        out_receipt->composed_hash = csb_v1_csbwin_layout_0232_hash_bytes(
            UINT32_C(2166136261), candidate, sizeof(candidate));
    }
    return 1;
}
