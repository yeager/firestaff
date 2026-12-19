/* End-to-end CSB FM Towns MINI.DAT bootstrap proof.
 *
 * MINI.DAT is the authenticated F31 bootstrap state shipped with the real
 * CD, not a player-created CSBGAME slot.  It must enter through the normal
 * CHTWE/CHTWJ startup route, where M11 keeps its archive member in RAM.  Do
 * not pass it through savePath: that boundary is deliberately reserved for
 * a native C5 user save and must reject a bootstrap image. */

#include "m11_game_view.h"
#include "memory_dungeon_dat_pc34_compat.h"
#include "csb_v1_dungeon_loader_pc34_compat.h"
#include "csb_v1_viewport_pc34_compat.h"
#include "csb_v1_inscription_presentation.h"
#include "csb_v1_fmtowns_graphics_dat.h"
#include "dm1_v1_viewport_3d_pc34_compat.h"
#include "dm1_v1_viewport_floor_ceiling_items_pc34_compat.h"

#include <stdio.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>

static int failures;

static void check(int condition, const char *message)
{
    if (!condition) {
        fprintf(stderr, "FAIL: %s\n", message);
        ++failures;
    }
}

static int f0129_crop_matches_source(
    const uint8_t *source, int source_width, int source_height,
    const uint8_t *palette_map, int transparent_color, int flip_horizontal,
    const uint8_t *baseline, const uint8_t *rendered,
    int destination_x, int destination_y, int output_width, int output_height,
    int framebuffer_width, int framebuffer_height)
{
    uint64_t x_step;
    uint64_t y_step;
    uint64_t y_accumulator;
    int matched = 0;
    int dy;

    if (!source || !palette_map || !baseline || !rendered ||
        source_width <= 0 || source_height <= 0 || output_width <= 0 ||
        output_height <= 0) return 0;
    x_step = ((uint64_t)(unsigned int)source_width << 6) /
        (unsigned int)output_width;
    y_step = ((uint64_t)(unsigned int)source_height << 6) /
        (unsigned int)output_height;
    y_accumulator = y_step >> 1;
    for (dy = 0; dy < output_height; ++dy) {
        const uint64_t source_y = y_accumulator >> 6;
        const int screen_y = destination_y + dy;
        uint64_t x_accumulator = x_step >> 1;
        int dx;
        y_accumulator += y_step;
        for (dx = 0; dx < output_width; ++dx) {
            const uint64_t source_x = x_accumulator >> 6;
            const int screen_x = destination_x +
                (flip_horizontal ? output_width - 1 - dx : dx);
            const size_t screen_index = (size_t)screen_y *
                (size_t)framebuffer_width + (size_t)screen_x;
            uint8_t pixel;
            x_accumulator += x_step;
            if (source_x >= (uint64_t)(unsigned int)source_width ||
                source_y >= (uint64_t)(unsigned int)source_height ||
                screen_x < 0 || screen_x >= framebuffer_width ||
                screen_y < 0 || screen_y >= framebuffer_height) return 0;
            pixel = source[(size_t)source_y * (size_t)source_width +
                           (size_t)source_x];
            pixel = palette_map[pixel & 0x0fu];
            if (pixel != (uint8_t)transparent_color) {
                if (rendered[screen_index] != pixel) {
                    fprintf(stderr,
                        "F31 crop mismatch at %d,%d: got=%u expected=%u source=%llu,%llu\n",
                        screen_x, screen_y, rendered[screen_index], pixel,
                        (unsigned long long)source_x,
                        (unsigned long long)source_y);
                    return 0;
                }
                ++matched;
            } else if (rendered[screen_index] != baseline[screen_index]) {
                fprintf(stderr,
                    "F31 transparent crop mismatch at %d,%d: got=%u baseline=%u\n",
                    screen_x, screen_y, rendered[screen_index],
                    baseline[screen_index]);
                return 0;
            }
        }
    }
    return matched;
}

static int f0170_source_ordinal(int map_index, int map_x, int map_y,
                               int map_width, int map_height,
                               unsigned short seed, int count)
{
    const unsigned int value1 =
        (unsigned int)(2000 + (map_x << 5) + map_y);
    const unsigned int value2 =
        (unsigned int)(3000 + (map_index << 6) + map_width + map_height);
    const unsigned int random_index =
        ((((value1 * 31417u) >> 1) + (value2 * 11u) + seed) >> 2) % 30u;
    return random_index < (unsigned int)count
        ? (int)random_index + 1
        : 0;
}

static int audit_original_f0172_ordinals(M11_GameViewState *view)
{
    CSB_V1_BootProfile *profile;
    const CSB_V1_DungeonData *dungeon;
    const int saved_level = view && view->csbBootProfile
        ? ((CSB_V1_BootProfile *)view->csbBootProfile)->runtime.current_level : 0;
    const int saved_x = view && view->csbBootProfile
        ? ((CSB_V1_BootProfile *)view->csbBootProfile)->runtime.party_x : 0;
    const int saved_y = view && view->csbBootProfile
        ? ((CSB_V1_BootProfile *)view->csbBootProfile)->runtime.party_y : 0;
    const int saved_dir = view && view->csbBootProfile
        ? ((CSB_V1_BootProfile *)view->csbBootProfile)->runtime.party_dir : 0;
    int eligible = 0;
    int compared = 0;
    int nonzero = 0;
    int later_map_nonzero = 0;
    int sensor_overrides = 0;
    int sensor_zero_overrides = 0;
    int teleporter_squares = 0;
    int teleporter_sensor_overrides = 0;
    int stairs_squares = 0;
    int mismatches = 0;
    int map_index;

    if (!view || !view->active || !view->csbBootProfile) {
        return 0;
    }
    profile = (CSB_V1_BootProfile *)view->csbBootProfile;
    dungeon = profile->runtime.dungeon_handle;
    if (!dungeon || !dungeon->raw_data || dungeon->level_count <= 0) {
        return 0;
    }
    for (map_index = 0; map_index < dungeon->level_count; ++map_index) {
        int x;
        const int width = dungeon->level_widths[map_index];
        const int height = dungeon->level_heights[map_index];
        const int ornament_count =
            dungeon->map_random_floor_ornament_count[map_index];
        if (width <= 0 || height <= 0 || ornament_count < 0 ||
            ornament_count > 30) {
            ++mismatches;
            continue;
        }
        for (x = 0; x < width; ++x) {
            int y;
            for (y = 0; y < height; ++y) {
                const int raw_value = csb_v1_dungeon_get_raw_square(
                    dungeon, map_index, x, y);
                const unsigned char square = (unsigned char)raw_value;
                int element = (square & 0xE0u) >> 5;
                int floor_square;
                int thing;
                int expected = 0;
                int sensor_override = 0;
                int guard = 0;

                if (raw_value < 0 || raw_value > 0xff) continue;
                if (element == DUNGEON_ELEMENT_FAKEWALL &&
                    (square & 0x04u) != 0u) {
                    element = DUNGEON_ELEMENT_CORRIDOR;
                }
                floor_square = element == DUNGEON_ELEMENT_CORRIDOR ||
                    element == DUNGEON_ELEMENT_PIT ||
                    element == DUNGEON_ELEMENT_TELEPORTER;
                if (element == DUNGEON_ELEMENT_STAIRS) ++stairs_squares;
                if (element == DUNGEON_ELEMENT_TELEPORTER) {
                    ++teleporter_squares;
                }
                if (!floor_square && element != DUNGEON_ELEMENT_STAIRS) {
                    continue;
                }
                ++eligible;
                if (element == DUNGEON_ELEMENT_CORRIDOR &&
                    (square & 0x08u) != 0u && ornament_count > 0) {
                    expected = f0170_source_ordinal(
                        map_index, x, y, width, height,
                        dungeon->ornament_random_seed, ornament_count);
                }
                /* A sensor in the eligible SFT prefix wins over F0170,
                 * including an explicit source ordinal of zero. */
                thing = floor_square
                    ? csb_v1_dungeon_get_first_thing(dungeon,
                                                     map_index, x, y)
                    : -1;
                guard = 0;
                while (thing >= 0 && thing != THING_ENDOFLIST &&
                       thing != THING_NONE && guard++ < 64) {
                    const unsigned short handle = (unsigned short)thing;
                    int thing_type = -1;
                    int record_size = 0;
                    const uint8_t *record = csb_v1_dungeon_get_thing_record(
                        dungeon, handle, &thing_type, NULL, &record_size);
                    if (!record) break;
                    if (thing_type > THING_TYPE_SENSOR) break;
                    if (thing_type == THING_TYPE_SENSOR) {
                        sensor_override = 1;
                        if (record_size >= 6) {
                            const uint16_t flags_word =
                                (uint16_t)record[4] |
                                ((uint16_t)record[5] << 8);
                            expected = (int)((flags_word >> 12) & 0x0fu);
                            if (expected == 0) ++sensor_zero_overrides;
                        }
                        if (element == DUNGEON_ELEMENT_TELEPORTER) {
                            ++teleporter_sensor_overrides;
                        }
                    }
                    thing = (int)csb_v1_dungeon_f0159_get_next_thing_pc34(
                        dungeon, handle);
                }
                if (sensor_override) ++sensor_overrides;
                {
                    int actual;
                    profile->runtime.current_level = map_index;
                    profile->runtime.party_x = x;
                    profile->runtime.party_y = y;
                    profile->runtime.party_dir = 0;
                    actual = csb_v1_boot_floor_ornament_ordinal_pc34(
                        profile, 0, 0);
                    ++compared;
                    if (actual != expected) {
                        if (mismatches < 8) {
                            fprintf(stderr,
                                "FAIL: live F0172 map=%d xy=%d,%d got=%d expected=%d\n",
                                map_index, x, y, actual, expected);
                        }
                        ++mismatches;
                    }
                }
                if (expected > 0) {
                    ++nonzero;
                    if (map_index > 0) ++later_map_nonzero;
                }
            }
        }
    }
    profile->runtime.current_level = saved_level;
    profile->runtime.party_x = saved_x;
    profile->runtime.party_y = saved_y;
    profile->runtime.party_dir = saved_dir;
    printf("original FM Towns MINI.DAT F0172: maps=%u eligible=%d compared=%d nonzero=%d later_map_nonzero=%d sensor_overrides=%d sensor_zero=%d teleporter_squares=%d teleporter_sensor_overrides=%d stairs_squares=%d mismatches=%d\n",
           (unsigned)dungeon->level_count, eligible, compared, nonzero,
           later_map_nonzero, sensor_overrides, sensor_zero_overrides,
           teleporter_squares, teleporter_sensor_overrides,
           stairs_squares, mismatches);
    return eligible > 0 && nonzero > 0 &&
           later_map_nonzero > 0 && sensor_overrides > 0 &&
           teleporter_squares > 0 && stairs_squares > 0 &&
           mismatches == 0;
}

static int audit_f31_potion_raster(M11_GameViewState *view,
                                   CSB_V1_DungeonData *dungeon,
                                   CSB_V1_BootProfile *profile,
                                   uint16_t potion_thing,
                                   const CSB_V1_F0141G0209ObjectInfoReceiptPc34 *potion)
{
    CSB_V1_ViewportRuntimeThingOverlay overlays[64];
    const CSB_V1_ViewportRuntimeThingOverlay *target = NULL;
    const M11_AssetSlot *slot;
    DM1_ItemSpriteBlitPlan sprite_plan;
    uint8_t baseline[320 * 200];
    uint8_t rendered[320 * 200];
    const uint8_t *palette_map;
    size_t overlay_count;
    size_t overlay_index;
    int native_graphic;
    int source_zone_row;
    int scale_index;
    int scale_units;
    int draw_width;
    int draw_height;
    int shift_x_index = 0;
    int shift_y_index = 0;
    int shift_set;
    int shift_x;
    int shift_y;
    int viewport_x = 0;
    int viewport_y = 0;
    int destination_x;
    int destination_y;
    int flip;
    int transparent_color;
    int overlay_count_on_square = 0;
    int original_square;
    int square_offset;
    int matched;

    if (!view || !view->csbBootProfile || !dungeon || !potion ||
        !potion->valid || !dungeon->raw_data) return 0;
    profile = (CSB_V1_BootProfile *)view->csbBootProfile;
    overlay_count = csb_v1_viewport_runtime_collect_thing_overlays(
        &profile->runtime, overlays, sizeof(overlays) / sizeof(overlays[0]));
    if (overlay_count > sizeof(overlays) / sizeof(overlays[0])) return 0;
    for (overlay_index = 0; overlay_index < overlay_count; ++overlay_index) {
        const CSB_V1_ViewportRuntimeThingOverlay *overlay =
            &overlays[overlay_index];
        if (overlay->kind != CSB_V1_VIEWPORT_RUNTIME_OVERLAY_OBJECT) continue;
        if (overlay->map_x == 23 && overlay->map_y == 11) {
            ++overlay_count_on_square;
        }
        if (overlay->thing == potion_thing &&
            overlay->map_x == 23 && overlay->map_y == 11) {
            target = overlay;
        }
    }
    if (!target || overlay_count_on_square != 1 ||
        target->object_info.thing_type != potion->thing_type ||
        target->object_info.subtype_index != potion->subtype) return 0;

    native_graphic = csb_v1_viewport_f0115_object_native_graphic_for_source_zone_pc34(
        potion->thing_type, potion->subtype,
        target->object_placement.source_zone);
    if (native_graphic != 566 ||
        target->object_placement.sprite_depth_index != 1 ||
        target->object_placement.sprite_relative_cell != 0) {
        fprintf(stderr,
            "F31 crop: unexpected potion material graphic=%d depth=%d cell=%d\n",
            native_graphic,
            target->object_placement.sprite_depth_index,
            target->object_placement.sprite_relative_cell);
        return 0;
    }
    slot = M11_AssetLoader_Load(&view->assetLoader,
                               (unsigned int)native_graphic);
    if (!slot || !slot->loaded || !slot->pixels ||
        slot->width == 0u || slot->height == 0u) return 0;

    source_zone_row = csb_v1_viewport_runtime_object_source_zone_row(
        target->object_placement.source_zone,
        target->object_placement.object_row);
    if (!dm1_item_sprite_blit_plan(
            &sprite_plan, potion->thing_type, potion->subtype,
            target->object_placement.sprite_relative_cell,
            target->object_placement.sprite_pile_index,
            target->object_placement.sprite_depth_index,
            source_zone_row, 0, 33,
            target->object_placement.sprite_viewport_x,
            target->object_placement.sprite_viewport_y,
            target->object_placement.sprite_viewport_w,
            target->object_placement.sprite_viewport_h,
            (int)slot->width, (int)slot->height)) return 0;

    scale_index = target->object_placement.sprite_depth_index == 1 ||
        (target->object_placement.sprite_depth_index == 2 &&
         target->object_placement.sprite_relative_cell >= 2) ? 1 : 3;
    scale_units = dm1_viewport_3d_object_source_scale_units(scale_index);
    draw_width = (int)(((uint64_t)slot->width * (unsigned int)scale_units +
                        (unsigned int)(scale_units >> 1)) >> 5);
    draw_height = (int)(((uint64_t)slot->height * (unsigned int)scale_units +
                         (unsigned int)(scale_units >> 1)) >> 5);
    shift_set = (scale_index + 1) >> 1;
    dm1_viewport_3d_object_pile_shift_indices(
        csb_v1_viewport_f0115_object_shift_index(
            profile->runtime.party_dir,
            target->object_placement.sprite_relative_cell,
            target->object_pile_index),
        &shift_x_index, &shift_y_index);
    shift_x = dm1_viewport_3d_object_source_shift_value(
        shift_set, shift_x_index);
    shift_y = dm1_viewport_3d_object_source_shift_value(
        shift_set, shift_y_index);
    if (!profile->fmtowns_layout696_bytes ||
        !csb_v1_media720_f0635_object_origin(
            profile->fmtowns_layout696_bytes,
            profile->fmtowns_layout696_size,
            2500 + source_zone_row * 4 +
                target->object_placement.sprite_relative_cell,
            draw_width, draw_height, shift_x, shift_y,
            &destination_x, &destination_y)) {
        fputs("F31 crop: no authenticated C696 C2500 origin\n", stderr);
        return 0;
    }
    csb_v1_boot_viewport_origin_pc34(profile, &viewport_x, &viewport_y);
    destination_x += viewport_x;
    destination_y += viewport_y;
    if (draw_width != 10 || draw_height != 12 || destination_x != 79 ||
        destination_y != (profile->variant_id == CSB_V1_VARIANT_FMTOWNS_JA
                              ? 117 : 119)) {
        fprintf(stderr,
            "F31 C696 parity failure: D1 object rect=%d,%d %dx%d\n",
            destination_x, destination_y, draw_width, draw_height);
        return 0;
    }
    palette_map = csb_v1_fmtowns_game_object_palette_map(
        &view->csbFmtownsGameHandoffReceipt,
        target->object_placement.sprite_depth_index,
        target->object_placement.sprite_relative_cell);
    transparent_color = target->object_placement.sprite_transparent_color;
    flip = sprite_plan.use_mirror &&
        (native_graphic == 498 || native_graphic == 563 ||
         native_graphic == 578 || native_graphic == 580);
    if (!palette_map || transparent_color < 0 || transparent_color > 255) {
        return 0;
    }

    square_offset = dungeon->level_offsets[4] +
        23 * dungeon->level_heights[4] + 11;
    if (square_offset < 0 || square_offset >= dungeon->raw_size) return 0;
    original_square = dungeon->raw_data[square_offset];
    if ((original_square & 0x10) == 0) return 0;
    memset(baseline, 0, sizeof(baseline));
    memset(rendered, 0, sizeof(rendered));
    dungeon->raw_data[square_offset] = (uint8_t)(original_square & ~0x10);
    /* The fixture mutates source data without a game tick. Invalidate the
     * source-frame preview before each draw so both pages are rendered. */
    view->csbAtariStSourceViewportValid = 0;
    M11_GameView_Draw(view, baseline, 320, 200);
    dungeon->raw_data[square_offset] = (uint8_t)original_square;
    view->csbAtariStSourceViewportValid = 0;
    M11_GameView_Draw(view, rendered, 320, 200);
    matched = f0129_crop_matches_source(
        slot->pixels, slot->width, slot->height, palette_map,
        transparent_color, flip, baseline, rendered,
        destination_x, destination_y, draw_width, draw_height, 320, 200);
    if (matched <= 0) return 0;
    printf("PASS: original F31 potion raster graphic=%d source=%ux%u D1=%d/32 at %d,%d exact-pixels=%d\n",
           native_graphic, (unsigned)slot->width, (unsigned)slot->height,
           scale_units, destination_x, destination_y, matched);
    return 1;
}

static int audit_f31_native_object_pile_raster(
    M11_GameViewState *view, CSB_V1_DungeonData *dungeon,
    CSB_V1_BootProfile *profile)
{
    enum { MAP = 4, MAP_X = 27, MAP_Y = 14, EXPECTED_OBJECTS = 4 };
    CSB_V1_ViewportRuntimeThingOverlay overlays[64];
    uint16_t source_things[EXPECTED_OBJECTS];
    uint8_t expected[320 * 200];
    uint8_t baseline[320 * 200];
    uint8_t rendered[320 * 200];
    int square_offset;
    int original_square;
    int source_count = 0;
    int overlay_count = 0;
    int min_x = 320, min_y = 200, max_x = 0, max_y = 0;
    size_t count;
    int thing;
    int guard;

    if (!view || !dungeon || !profile || !dungeon->raw_data ||
        profile->runtime.current_level != MAP ||
        profile->runtime.party_x != 27 || profile->runtime.party_y != 15 ||
        profile->runtime.party_dir != 0) return 0;
    square_offset = dungeon->level_offsets[MAP] +
        MAP_X * dungeon->level_heights[MAP] + MAP_Y;
    if (square_offset < 0 || square_offset >= dungeon->raw_size) return 0;
    original_square = dungeon->raw_data[square_offset];
    if ((original_square & 0x10) == 0) return 0;

    thing = csb_v1_dungeon_get_first_thing(dungeon, MAP, MAP_X, MAP_Y);
    for (guard = 0; guard < 64 && thing >= 0 &&
         thing != THING_ENDOFLIST && thing != THING_NONE; ++guard) {
        CSB_V1_F0141G0209ObjectInfoReceiptPc34 object_info;
        memset(&object_info, 0, sizeof(object_info));
        if (csb_v1_runtime_f0141_g0209_object_info_receipt_pc34(
                dungeon, (uint16_t)thing, &object_info) &&
            object_info.valid) {
            if (source_count >= EXPECTED_OBJECTS) return 0;
            source_things[source_count++] = (uint16_t)thing;
        }
        thing = (int)csb_v1_dungeon_f0159_get_next_thing_pc34(
            dungeon, (uint16_t)thing);
    }
    if (guard >= 64 || source_count != EXPECTED_OBJECTS) {
        fprintf(stderr,
            "F31 pile: original map4 (27,14) has %d floor objects, expected %d\n",
            source_count, EXPECTED_OBJECTS);
        return 0;
    }

    count = csb_v1_viewport_runtime_collect_thing_overlays(
        &profile->runtime, overlays, sizeof(overlays) / sizeof(overlays[0]));
    if (count > sizeof(overlays) / sizeof(overlays[0]) ||
        count != EXPECTED_OBJECTS) return 0;
    for (size_t i = 0; i < count; ++i) {
        if (overlays[i].kind == CSB_V1_VIEWPORT_RUNTIME_OVERLAY_GROUP) {
            fprintf(stderr,
                "F31 pile: candidate overlaps a visible group overlay at map (%d,%d)\n",
                MAP_X, MAP_Y);
            return 0;
        }
    }
    {
        /* ReDMCSB DUNVIEW.C F0124 calls F0115 with 0x3421 for
         * this D1C corridor. F0115 visits relative cells 0,1,3,2,
         * restarting the Thing chain and pile shift for each cell.
         * The linked list itself need not be in painter order. */
        static const int cell_order[4] = {0, 1, 3, 2};
        int expected_order[EXPECTED_OBJECTS];
        int expected_pile[EXPECTED_OBJECTS];
        int expected_count = 0;
        for (int cell = 0; cell < 4; ++cell) {
            int pile = 0;
            for (int i = 0; i < source_count; ++i) {
                int relative = ((int)THING_GET_CELL(source_things[i]) -
                                profile->runtime.party_dir) & 3;
                if (relative != cell_order[cell]) continue;
                expected_order[expected_count] = i;
                expected_pile[expected_count++] = pile++;
            }
        }
        if (expected_count != EXPECTED_OBJECTS) return 0;
        for (size_t i = 0; i < count; ++i) {
            if (overlays[i].kind == CSB_V1_VIEWPORT_RUNTIME_OVERLAY_OBJECT &&
                overlays[i].map_x == MAP_X && overlays[i].map_y == MAP_Y) {
                if (overlay_count >= EXPECTED_OBJECTS ||
                    overlays[i].thing != source_things[expected_order[overlay_count]] ||
                    overlays[i].object_pile_index != expected_pile[overlay_count] ||
                    overlays[i].object_placement.sprite_depth_index != 1) {
                    fprintf(stderr,
                        "F31 pile: source order/depth mismatch at object %d (thing=%04x pile=%d depth=%d)\n",
                        overlay_count, overlays[i].thing,
                        overlays[i].object_pile_index,
                        overlays[i].object_placement.sprite_depth_index);
                    return 0;
                }
                ++overlay_count;
            }
        }
    }
    if (overlay_count != EXPECTED_OBJECTS) {
        fprintf(stderr,
            "F31 pile: visible object overlay count=%d, expected=%d\n",
            overlay_count, EXPECTED_OBJECTS);
        return 0;
    }

    memset(baseline, 0, sizeof(baseline));
    memset(rendered, 0, sizeof(rendered));
    /* This authentic pile has no visible group overlays at the selected
     * pose, so the framebuffer difference isolates the native object pass. */
    dungeon->raw_data[square_offset] = (uint8_t)(original_square & ~0x10);
    /* The fixture mutates source data without a game tick. Invalidate the
     * source-frame preview before each draw so both pages are rendered. */
    view->csbAtariStSourceViewportValid = 0;
    M11_GameView_Draw(view, baseline, 320, 200);
    dungeon->raw_data[square_offset] = (uint8_t)original_square;
    view->csbAtariStSourceViewportValid = 0;
    M11_GameView_Draw(view, rendered, 320, 200);
    memcpy(expected, baseline, sizeof(expected));

    for (size_t overlay_index = 0; overlay_index < count; ++overlay_index) {
        const CSB_V1_ViewportRuntimeThingOverlay *overlay = &overlays[overlay_index];
        const M11_AssetSlot *asset;
        const uint8_t *palette_map;
        DM1_ItemSpriteBlitPlan sprite_plan;
        int native_graphic;
        int source_zone_row;
        int scale_index;
        int scale_units;
        int draw_width;
        int draw_height;
        int shift_set;
        int shift_x_index = 0;
        int shift_y_index = 0;
        int destination_x;
        int destination_y;
        int viewport_x = 0;
        int viewport_y = 0;
        int transparent_color;
        int flip;

        int is_target_pile_object;

        if (overlay->kind != CSB_V1_VIEWPORT_RUNTIME_OVERLAY_OBJECT) continue;
        is_target_pile_object = overlay->map_x == MAP_X &&
            overlay->map_y == MAP_Y;
        native_graphic = csb_v1_viewport_f0115_object_native_graphic_for_source_zone_pc34(
            overlay->object_info.thing_type,
            overlay->object_info.subtype_index,
            overlay->object_placement.source_zone);
        if (native_graphic < 498 || native_graphic > 583) {
            if (is_target_pile_object) return 0;
            continue;
        }
        asset = M11_AssetLoader_Load(&view->assetLoader,
                                     (unsigned int)native_graphic);
        if (!asset || !asset->loaded || !asset->pixels ||
            asset->width == 0u || asset->height == 0u) return 0;
        source_zone_row = csb_v1_viewport_runtime_object_source_zone_row(
            overlay->object_placement.source_zone,
            overlay->object_placement.object_row);
        if (!dm1_item_sprite_blit_plan(
                &sprite_plan, overlay->object_info.thing_type,
                overlay->object_info.subtype_index,
                overlay->object_placement.sprite_relative_cell,
                overlay->object_placement.sprite_pile_index,
                overlay->object_placement.sprite_depth_index,
                source_zone_row, 0, 33,
                overlay->object_placement.sprite_viewport_x,
                overlay->object_placement.sprite_viewport_y,
                overlay->object_placement.sprite_viewport_w,
                overlay->object_placement.sprite_viewport_h,
                (int)asset->width, (int)asset->height)) return 0;
        /* F0115 MEDIA671 uses native dimensions and no palette change
         * for D1 front cells, including the final object in this pile. */
        scale_index = overlay->object_placement.sprite_depth_index == 0 ||
            (overlay->object_placement.sprite_depth_index == 1 &&
             overlay->object_placement.sprite_relative_cell >= 2)
            ? -1
            : (overlay->object_placement.sprite_depth_index == 1 ||
               (overlay->object_placement.sprite_depth_index == 2 &&
                overlay->object_placement.sprite_relative_cell >= 2) ? 1 : 3);
        scale_units = scale_index < 0 ? 32 :
            dm1_viewport_3d_object_source_scale_units(scale_index);
        draw_width = (int)(((uint64_t)asset->width *
                            (unsigned int)scale_units +
                            (unsigned int)(scale_units >> 1)) >> 5);
        draw_height = (int)(((uint64_t)asset->height *
                             (unsigned int)scale_units +
                             (unsigned int)(scale_units >> 1)) >> 5);
        shift_set = scale_index < 0 ? 0 : (scale_index + 1) >> 1;
        dm1_viewport_3d_object_pile_shift_indices(
            csb_v1_viewport_f0115_object_shift_index(
                profile->runtime.party_dir,
                overlay->object_placement.sprite_relative_cell,
                overlay->object_pile_index),
            &shift_x_index, &shift_y_index);
        if (!csb_v1_media720_f0635_object_origin(
                profile->fmtowns_layout696_bytes,
                profile->fmtowns_layout696_size,
                2500 + source_zone_row * 4 +
                    overlay->object_placement.sprite_relative_cell,
                draw_width, draw_height,
                dm1_viewport_3d_object_source_shift_value(
                    shift_set, shift_x_index),
                dm1_viewport_3d_object_source_shift_value(
                    shift_set, shift_y_index),
                &destination_x, &destination_y)) return 0;
        csb_v1_boot_viewport_origin_pc34(profile, &viewport_x, &viewport_y);
        destination_x += viewport_x;
        destination_y += viewport_y;
        palette_map = csb_v1_fmtowns_game_object_palette_map(
            &view->csbFmtownsGameHandoffReceipt,
            overlay->object_placement.sprite_depth_index,
            overlay->object_placement.sprite_relative_cell);
        transparent_color = overlay->object_placement.sprite_transparent_color;
        flip = sprite_plan.use_mirror &&
            (native_graphic == 498 || native_graphic == 562 ||
             native_graphic == 578);
        if ((scale_index >= 0 && !palette_map) ||
            transparent_color < 0 || transparent_color > 255 ||
            draw_width <= 0 || draw_height <= 0 ||
            destination_x < 0 || destination_y < 0 ||
            destination_x + draw_width > 320 ||
            destination_y + draw_height > 200) return 0;

        /* ReDMCSB DUNVIEW.C F0115 -> F0791: compose native G0209 pixels in
         * Thing-chain order, using C10 transparency and the F31 C696/F0635
         * origin plus each successive G0217/G0223 pile shift. */
        {
            const uint64_t x_step = ((uint64_t)asset->width << 6) /
                (unsigned int)draw_width;
            const uint64_t y_step = ((uint64_t)asset->height << 6) /
                (unsigned int)draw_height;
            uint64_t y_accumulator = y_step >> 1;
            for (int y = 0; y < draw_height; ++y) {
                const uint64_t source_y = y_accumulator >> 6;
                uint64_t x_accumulator = x_step >> 1;
                y_accumulator += y_step;
                for (int x = 0; x < draw_width; ++x) {
                    const uint64_t source_x = x_accumulator >> 6;
                    const int screen_x = destination_x +
                        (flip ? draw_width - 1 - x : x);
                    const int screen_y = destination_y + y;
                    uint8_t pixel;
                    x_accumulator += x_step;
                    if (source_x >= asset->width || source_y >= asset->height)
                        return 0;
                    pixel = asset->pixels[
                        (size_t)source_y * asset->width +
                        (size_t)source_x] & 0x0fu;
                    if (scale_index >= 0) pixel = palette_map[pixel];
                    if (pixel != (uint8_t)transparent_color) {
                        expected[screen_y * 320 + screen_x] = pixel;
                    }
                }
            }
        }
        if (destination_x < min_x) min_x = destination_x;
        if (destination_y < min_y) min_y = destination_y;
        if (destination_x + draw_width > max_x)
            max_x = destination_x + draw_width;
        if (destination_y + draw_height > max_y)
            max_y = destination_y + draw_height;
        if (is_target_pile_object) {
            printf("F31 native pile thing=%04x graphic=%d cell=%d shift=%d rect=%d,%d %dx%d\n",
                   overlay->thing, native_graphic,
                   overlay->object_placement.sprite_relative_cell,
                   overlay->object_pile_index, destination_x, destination_y,
                   draw_width, draw_height);
        }
    }

    for (int y = min_y; y < max_y; ++y) {
        for (int x = min_x; x < max_x; ++x) {
            const size_t pixel = (size_t)y * 320u + (size_t)x;
            if (rendered[pixel] != expected[pixel]) {
                fprintf(stderr,
                    "F31 pile composite mismatch at %d,%d: got=%u expected=%u\n",
                    x, y, rendered[pixel], expected[pixel]);
                return 0;
            }
        }
    }
    printf("PASS: original F31 four-object map4 (27,14) pile composite matched %d x %d pixels\n",
           max_x - min_x, max_y - min_y);
    return 1;
}

int main(void)
{
    const char *archive = getenv("FIRESTAFF_CSB_FMTOWNS_ARCHIVE");
    const char *language = getenv("FIRESTAFF_CSB_FMTOWNS_GAME_LANGUAGE");
    M11_GameLaunchSpec spec;
    M11_GameViewState view;
    M11_BootProbeReceipt probe;
    uint8_t framebuffer[320 * 200];
    unsigned tick;
    const int japanese = language && strcmp(language, "ja") == 0;
    FILE *archive_file;

    if (!archive || !archive[0] ||
        (language && language[0] && strcmp(language, "en") != 0 &&
         !japanese)) {
        puts("SKIP: CSB FM Towns archive and en/ja language are required");
        return 77;
    }
    archive_file = fopen(archive, "rb");
    if (!archive_file) {
        puts("SKIP: CSB FM Towns archive is unavailable");
        return 77;
    }
    fclose(archive_file);

    memset(&spec, 0, sizeof(spec));
    spec.title = "CHAOS STRIKES BACK";
    spec.gameId = "csb";
    spec.sourceId = "csb";
    spec.dataDir = archive;
    spec.verifiedAssetMd5 = japanese
        ? "761d6fc588b31aeaaa9caf3725e111b9"
        : "405b757038eea3c263e60f240854d6de";
    spec.csbFmtownsJapanese = japanese;
    spec.rendererBackend = M12_RENDERER_BACKEND_SOFTWARE;
    spec.presentationMode = M12_PRESENTATION_V1_ORIGINAL;
    spec.presentationWidth = 320;
    spec.presentationHeight = 200;

    M11_GameView_Init(&view);
    if (M11_GameView_Start(&view, &spec) != 1) {
        check(0, "authentic F31 media enters the M11 title startup boundary");
        M11_GameView_Shutdown(&view);
        return 1;
    }
    /* MINI.DAT is loaded by CHTWE/CHTWJ after the independently-owned
     * ANIMTW TITLE.ANM and SWITCHTW programs.  A direct M11 start is not a
     * direct dungeon start: drive the exact F31 program sequence and the
     * visible C004 Prison command before asking the boot probe for the live
     * F0435 state. */
    /* ANIMTW.EXP owns SWSH before TITLE.ANM. The deterministic probe
     * advances its F0710 PCM wait on source VBlanks without requiring the
     * host audio device to drain during this tight test loop. */
    M11_GameView_SetBootProbeMode(&view, 1);
    check(view.csbFmtownsSwooshActive && !view.csbFmtownsTitleBound,
          "F31 startup begins with the source-owned SWSH");
    for (tick = 0u; tick < 250u && view.csbFmtownsSwooshActive; ++tick) {
        (void)M11_GameView_AdvanceIdleTick(&view);
    }
    check(!view.csbFmtownsSwooshActive && view.csbFmtownsTitleBound,
          "F31 SWSH reaches TITLE.ANM");
    for (tick = 0u; tick < 630u && view.csbFmtownsTitleBound; ++tick) {
        (void)M11_GameView_AdvanceIdleTick(&view);
    }
    for (tick = 0u; tick < 80u &&
                    view.csbFmtownsSwitchVblanksRemaining != 0u; ++tick) {
        (void)M11_GameView_AdvanceIdleTick(&view);
    }
    check(view.csbFmtownsSwitchBound &&
              view.csbFmtownsSwitchVblanksRemaining == 0u,
          "TITLE.ANM reaches the ready source-owned SWITCHTW page");
    M11_GameView_SetBootProbeMode(&view, 0);
    check(M11_GameView_HandlePointerButton(&view, 52, 110,
                                           DM1_V1_MOUSE_MASK_LEFT_PC34) ==
              M11_GAME_INPUT_REDRAW &&
              view.csbFmtownsGameHandoffReceipt.valid &&
              view.csbState.startup_entrance_active,
          "SWITCHTW Game enters the selected language-owned CHTWE/CHTWJ route");
    check(view.csbFmtownsGameHandoffReceipt.credits_palette_verified &&
              view.csbFmtownsGameHandoffReceipt.credits_palette_rgb6[1][0] == 0x33 &&
              view.csbFmtownsGameHandoffReceipt.credits_palette_rgb6[1][1] == 0x1b &&
              view.csbFmtownsGameHandoffReceipt.credits_palette_rgb6[1][2] == 0x0b,
          "F31 credits palette 27 is bound from the original executable");
    check(M11_GameView_HandlePointerButton(&view, 248, 186,
                                           DM1_V1_MOUSE_MASK_LEFT_PC34) ==
              M11_GAME_INPUT_REDRAW &&
              view.csbState.startup_entrance_credits_active,
          "F31 C411 opens the original credits page");
    {
        uint8_t original_credits[320 * 200];
        CSB_V1_FmtownsItemDecodeReceipt receipt;
        int decoded = csb_v1_fmtowns_graphics_decode_item(
            view.assetLoader.csbFmtownsData,
            (size_t)view.assetLoader.csbFmtownsDataSize, 5u,
            original_credits, sizeof(original_credits), &receipt);
        M11_GameView_Draw(&view, framebuffer, 320, 200);
        check(decoded && receipt.valid && receipt.width == 320 &&
                  receipt.height == 200 &&
                  memcmp(framebuffer, original_credits, sizeof(original_credits)) == 0,
              "F31 F0442 presents the complete original C005 raster");
    }
    check(M11_GameView_HandlePointerButton(&view, 0, 0,
                                           DM1_V1_MOUSE_MASK_RIGHT_PC34) ==
              M11_GAME_INPUT_REDRAW &&
              !view.csbState.startup_entrance_credits_active,
          "F31 F0442 dismisses credits with either mouse button");
    /* C696 C407/C434 differ between CHTWE and CHTWJ. Verify the
     * actual input boundary before entering the MINI.DAT handoff. */
    check(M11_GameView_HandlePointerButton(&view, 244, japanese ? 41 : 44,
                                           DM1_V1_MOUSE_MASK_LEFT_PC34) ==
              M11_GAME_INPUT_IGNORED &&
              !view.csbState.startup_entrance_opening_active,
          "F31 C004 ignores the row above the native Enter box");
    check(M11_GameView_HandlePointerButton(&view, 243, japanese ? 107 : 110,
                                           DM1_V1_MOUSE_MASK_LEFT_PC34) ==
              M11_GAME_INPUT_RETURN_TO_MENU &&
              !view.csbState.startup_entrance_opening_active,
          "F31 C004 routes the native Quit box to the launcher");
    check(M11_GameView_HandlePointerButton(&view, 244, japanese ? 42 : 45,
                                           DM1_V1_MOUSE_MASK_LEFT_PC34) ==
              M11_GAME_INPUT_REDRAW &&
              view.csbState.startup_entrance_opening_active,
          "C004 native Enter edge starts the F31 entrance transition");
    for (tick = 0u; tick < 240u && view.csbState.startup_entrance_active;
         ++tick) {
        (void)M11_GameView_AdvanceIdleTick(&view);
    }
    if (!view.csbBootProfile ||
        !((const CSB_V1_BootProfile *)view.csbBootProfile)->runtime.dungeon_handle) {
        check(0, "F31 MINI.DAT handoff supplies a runtime dungeon");
        M11_GameView_Shutdown(&view);
        return 1;
    }
    memset(&probe, 0, sizeof(probe));
    check(M11_GameView_GetBootProbeReceipt(&view, &probe) &&
              !probe.startupActive && probe.levelLoaded &&
              probe.mapIndex == 4 && probe.partyX == 22 && probe.partyY == 18 &&
              probe.partyDir == 2 && probe.championCount == 1,
          "MINI.DAT publishes its source-owned bootstrap party pose");
    check(view.csbBootProfile &&
              ((const CSB_V1_BootProfile *)view.csbBootProfile)->variant_id ==
                  (japanese ? CSB_V1_VARIANT_FMTOWNS_JA
                            : CSB_V1_VARIANT_FMTOWNS_EN) &&
              view.csbFmtownsGameHandoffReceipt.valid,
          "MINI.DAT startup remains bound to the selected CHTWE/CHTWJ profile");
    check(M11_GameView_HandleInput(&view, M12_MENU_INPUT_TURN_RIGHT) ==
              M11_GAME_INPUT_REDRAW,
          "bootstrapped MINI.DAT session accepts a source-owned turn");
    check(audit_original_f0172_ordinals(&view),
          "live FM Towns viewport matches ReDMCSB F0172 for original MINI.DAT maps");
    {
        CSB_V1_BootProfile *profile =
            (CSB_V1_BootProfile *)view.csbBootProfile;
        CSB_V1_DungeonData *dungeon = profile->runtime.dungeon_handle;
        const int square = csb_v1_dungeon_get_raw_square(dungeon, 4, 23, 11);
        int thing = csb_v1_dungeon_get_first_thing(dungeon, 4, 23, 11);
        CSB_V1_F0141G0209ObjectInfoReceiptPc34 potion;
        int found_potion = 0;
        int guard = 0;

        check(square >= 0 && (square & 0x10) != 0,
              "authentic F31 MINI map4 (23,11) contains an object chain");
        while (thing >= 0 && thing != THING_ENDOFLIST &&
               thing != THING_NONE && guard++ < 64) {
            int thing_type = -1;
            const uint8_t *record = csb_v1_dungeon_get_thing_record(
                dungeon, (uint16_t)thing, &thing_type, NULL, NULL);
            if (!record) break;
            if (thing_type == THING_TYPE_POTION &&
                csb_v1_runtime_f0141_g0209_object_info_receipt_pc34(
                    dungeon, (uint16_t)thing, &potion) &&
                potion.valid && potion.thing_type == THING_TYPE_POTION &&
                csb_v1_viewport_f0115_object_native_graphic_for_source_zone_pc34(
                    potion.thing_type, potion.subtype, 2532) >= 498 &&
                csb_v1_viewport_f0115_object_native_graphic_for_source_zone_pc34(
                    potion.thing_type, potion.subtype, 2532) <= 583) {
                found_potion = 1;
                break;
            }
            thing = (int)csb_v1_dungeon_f0159_get_next_thing_pc34(
                dungeon, (uint16_t)thing);
        }
        check(found_potion,
              "authentic F31 MINI map4 (23,11) resolves a potion through F0141");
        check(csb_v1_dungeon_get_raw_square(dungeon, 4, 23, 12) >= 0,
              "authentic F31 MINI map4 (23,12) is a valid approach square");

        profile->runtime.party_x = 23;
        profile->runtime.party_y = 12;
        profile->runtime.party_dir = 0;
        view.world.party.mapIndex = 4;
        view.world.party.mapX = 23;
        view.world.party.mapY = 12;
        view.world.party.direction = 0;
        csb_v1_dungeon_set_current(dungeon);
        csb_v1_dungeon_set_current_level(4);
        memset(framebuffer, 0, sizeof(framebuffer));
        M11_GameView_Draw(&view, framebuffer, 320, 200);
        check(view.csbState.runtime_viewport_source_session_ready &&
                  view.csbState.runtime_object_sprite_drawn_count > 0 &&
                  view.csbState.runtime_object_icon_drawn_count == 0 &&
                  view.csbState.runtime_object_marker_drawn_count == 0,
              "F31 live render uses native F0115 sprites without icon or marker substitution");
        check(audit_f31_potion_raster(&view, dungeon, profile, potion.thing,
                                      &potion),
              "F31 original potion crop matches F0129 source raster and palette");
        profile->runtime.party_x = 27;
        profile->runtime.party_y = 15;
        view.world.party.mapX = 27;
        view.world.party.mapY = 15;
        check(audit_f31_native_object_pile_raster(&view, dungeon, profile),
              "F31 original four-object pile matches native F0115 transparent composition");
    }
    memset(framebuffer, 0, sizeof(framebuffer));
    M11_GameView_Draw(&view, framebuffer, 320, 200);
    check(view.csbState.runtime_viewport_source_session_ready &&
              view.csbState.runtime_viewport_pixel_hash != 0u,
          "live FM Towns render consumes the MINI.DAT source viewport callback");
    M11_GameView_Shutdown(&view);
    if (failures) return 1;
    printf("PASS: authentic CSB FM Towns %s MINI.DAT boots through M11\n",
           japanese ? "Japanese" : "English");
    return 0;
}
