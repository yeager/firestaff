/* Real FM Towns DM2 M11 GAME_LOAD -> active-session regression.
 * The selected HME-242 archive stays in its original location; FM Towns
 * localization must not require a PC-English companion archive. */

#include "m11_game_view.h"
#include "render_sdl_m11.h"
#include "asset_status_m12.h"
#include "dm2_v1_boot.h"
#include "dm2_v1_asset_loader.h"
#include "dm2_v1_gdat_hud_m11_command.h"
#include "dm2_v1_viewport_renderer.h"
#include "dm2_v1_runtime.h"
#include "dm2_v1_game_load_world_owner.h"
#include "dm2_v1_dungeon_input_owner.h"
#include "dm2_v1_record_pool_pc34_compat.h"
#include "dm2_v1_skproject_core.h"
#include "dm2_v1_light_visibility.h"
#include "firestaff_po_loader.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* Exercise the native F31 squad dispatch with the authentic font and RECT_61.
 * The two passes differ only in the source-owned command-slot name request. */
static int test_towns_command_slot_and_status_text(DM2_V1_BootProfile *profile)
{
    static DM2_V1_ViewportState viewport;
    static DM2_V1_GdatHudM11CommandPlan plan;
    static DM2_V1_GdatSceneM11CommandPlan scene;
    static uint8_t before[DM2_VP_WIDTH * DM2_VP_HEIGHT];
    static uint8_t after[DM2_VP_WIDTH * DM2_VP_HEIGHT];
    DM2_V1_HudPartyState party;
    DM2_V1_InterfacePalette palette;
    DM2_V1_InterfaceRect rect;
    DM2_V1_InterfaceRect button_rect;
    DM2_V1_InterfaceHudLayout layout;
    const uint8_t *font = NULL;
    uint32_t font_hash = 0u;
    uint8_t *button_pixels = NULL;
    DM2_ImageFormat button_format = DM2_IMG_FMT_UNKNOWN;
    int button_width = 0, button_height = 0;
    int ok = 0, changed = 0, button_checks = 0;

    memset(&party, 0, sizeof(party));
    memset(&plan, 0, sizeof(plan));
    memset(&scene, 0, sizeof(scene));
    memset(&palette, 0, sizeof(palette));
    memset(&layout, 0, sizeof(layout));
    party.champion_count = 1;
    party.towns_squad_route_valid = 1;
    party.dos_drag_position_source_bound = 1;
    party.towns_savegames1_b02_source_bound = 1;
    party.towns_status_hero_source_bound = 1;
    party.towns_status_hero_index = -1;
    party.towns_selected_hero_source_bound = 1;
    party.towns_selected_hero_index = 0;
    party.champions[0].occupied = 1;
    party.champions[0].leader = 1;
    party.champions[0].towns_current_hp = 100;
    party.champions[0].towns_party_position_source_bound = 1;
    party.champions[0].towns_current_hp_source_bound = 1;
    party.champions[0].towns_spell_cooldown_source_bound = 1;
    party.champions[0].towns_absdir_source_bound = 1;
    party.champions[0].towns_ench_aura_source_bound = 1;
    memcpy(party.champions[0].name, "ALEX", 5);
    if (!dm2_v1_boot_gdat_hud_m11_command_plan(profile, &party, &plan) ||
        !dm2_v1_boot_gdat_scene_m11_command_plan(profile, 2, &scene) ||
        !dm2_v1_boot_interface_palette(profile, &palette) ||
        !dm2_v1_boot_interface_hud_layout(profile, &layout) ||
        !dm2_v1_boot_interface_font_table(profile, &font, &font_hash) ||
        !dm2_v1_boot_query_blit_rect_for_dimensions(profile, 0x3d, 23, 5,
                                                     &rect) ||
        !dm2_v1_boot_query_blit_rect_for_dimensions(profile, 0x3b, 17, 9,
                                                     &button_rect)) goto done;
    button_pixels = dm2_v1_asset_load_image_field(dm2_v1_boot_asset_loader(profile),
        DM2_GDAT_CATEGORY_INTERFACE_GENERAL, 4, 14, &button_width,
        &button_height, &button_format);
    if (!button_pixels || button_width != 17 || button_height != 9 ||
        button_format != DM2_IMG_FMT_U4 || button_rect.w != 17 ||
        button_rect.h != 9) goto done;
    dm2_v1_viewport_init(&viewport, before, DM2_VP_WIDTH);
    dm2_v1_viewport_set_asset_loader(&viewport, dm2_v1_boot_asset_loader(profile));
    viewport.asset_profile = profile;
    viewport.gdat_scene_material_plan = &scene;
    dm2_v1_viewport_set_source_materials_required(&viewport, 1);
    dm2_v1_viewport_set_gdat_interface_palette(&viewport, 1, palette.hash,
                                               palette.palette16);
    dm2_v1_viewport_set_gdat_interface_font(&viewport, font, font_hash);
    dm2_v1_viewport_set_gdat_interface_hud_layout(&viewport, &layout);
    dm2_v1_viewport_set_gdat_hud_material_plan(&viewport, &plan);
    dm2_v1_viewport_set_hud_party(&viewport, &party);
    memset(before, 0xfe, sizeof(before));
    dm2_v1_render_ui_chrome(&viewport);
    if (viewport.blocked_material_mask) goto done;
    party.towns_command_slot_name_source_bound = 1;
    viewport.framebuffer = after;
    dm2_v1_viewport_set_hud_party(&viewport, &party);
    memset(after, 0xfe, sizeof(after));
    dm2_v1_render_ui_chrome(&viewport);
    if (viewport.blocked_material_mask) goto done;
    for (int y = 0; y < DM2_VP_HEIGHT; ++y) {
        for (int x = 0; x < DM2_VP_WIDTH; ++x) {
            int in_name = x >= rect.x && x <= rect.x + rect.w &&
                y >= rect.y && y <= rect.y + rect.h + 1;
            int in_button = x >= button_rect.x &&
                x < button_rect.x + button_rect.w && y >= button_rect.y &&
                y < button_rect.y + button_rect.h;
            if (in_button && !in_name) {
                if (after[y * DM2_VP_WIDTH + x] != button_pixels[
                        (y - button_rect.y) * button_width + x - button_rect.x])
                    goto done;
                ++button_checks;
            }
            if (before[y * DM2_VP_WIDTH + x] == after[y * DM2_VP_WIDTH + x])
                continue;
            if (!in_name && !in_button) goto done;
            if (in_name) ++changed;
        }
    }
    if (!changed || !button_checks) goto done;
    /* A selected living status pane also draws the three local stat strings.
     * The authentic RECT_550..552 anchors and font own their pixels. */
    party.towns_command_slot_name_source_bound = 0;
    party.towns_status_hero_index = 0;
    party.status_hero_source_bound = 1;
    party.status_hero_index = 0;
    party.champions[0].current_hp_source_bound = 1;
    party.champions[0].stats_text_source_bound = 1;
    party.champions[0].current_hp = 100;
    party.champions[0].max_hp = 120;
    party.champions[0].current_stamina = 500;
    party.champions[0].max_stamina = 600;
    party.champions[0].current_mana = 30;
    party.champions[0].max_mana = 50;
    dm2_v1_gdat_hud_m11_command_plan_free(&plan);
    memset(&plan, 0, sizeof(plan));
    if (!dm2_v1_boot_gdat_hud_m11_command_plan(profile, &party, &plan))
        goto done;
    dm2_v1_viewport_set_hud_party(&viewport, &party);
    memset(after, 0xfe, sizeof(after));
    dm2_v1_render_ui_chrome(&viewport);
    if (viewport.blocked_material_mask) goto done;
    {
        static const char *const texts[3] = { "100/120", " 50/ 60", " 30/ 50" };
        const uint8_t foreground = viewport.gdat_interface_text_palette_ready
            ? viewport.gdat_interface_text_palette16[13] : palette.palette16[13];
        int foreground_pixels = 0;
        for (int stat = 0; stat < 3; ++stat) {
            if (!dm2_v1_boot_query_blit_rect_for_dimensions(
                    profile, (uint16_t)(0x226 + stat), 41, 5, &rect)) goto done;
            for (int glyph = 0; glyph < 7; ++glyph) {
                for (int row = 0; row < 5; ++row) {
                    uint8_t bits = font[row * 128 + (unsigned char)texts[stat][glyph]];
                    for (int col = 0; col < 5; ++col) {
                        if (!(bits & (0x10u >> col))) continue;
                        int x = rect.x + glyph * 6 + col;
                        int y = rect.y + 1 + row;
                        if (x < 0 || x >= DM2_VP_WIDTH || y < 0 ||
                            y >= DM2_VP_HEIGHT ||
                            after[y * DM2_VP_WIDTH + x] != foreground) goto done;
                        ++foreground_pixels;
                    }
                }
            }
        }
        ok = foreground_pixels > 0;
    }
done:
    dm2_v1_asset_free_pixels(button_pixels);
    dm2_v1_gdat_hud_m11_command_plan_free(&plan);
    dm2_v1_gdat_scene_m11_command_plan_free(&scene);
    return ok;
}

/* SKWINSPX v5 skguidrw.cpp:5126-5147 draws the formation aura
 * independently of the selected-hero aura at offset 94. */
static int test_towns_formation_aura(DM2_V1_BootProfile *profile)
{
    static DM2_V1_ViewportState viewport;
    static DM2_V1_GdatHudM11CommandPlan plan;
    static DM2_V1_GdatSceneM11CommandPlan scene;
    static uint8_t before[DM2_VP_WIDTH * DM2_VP_HEIGHT];
    static uint8_t after[DM2_VP_WIDTH * DM2_VP_HEIGHT];
    DM2_V1_HudPartyState party;
    DM2_V1_InterfacePalette interface_palette;
    DM2_V1_InterfaceHudLayout layout;
    DM2_V1_InterfaceRect rect;
    const uint8_t *font = NULL;
    uint32_t font_hash = 0u, palette_hash = 0u;
    uint8_t palette[16], *pixels = NULL;
    int16_t sx = 0, sy = 0;
    DM2_ImageFormat format = DM2_IMG_FMT_UNKNOWN;
    int width = 0, height = 0, changed = 0, ok = 0;
    memset(&party, 0, sizeof(party));
    memset(&plan, 0, sizeof(plan));
    memset(&scene, 0, sizeof(scene));
    party.champion_count = 1;
    party.towns_squad_route_valid = 1;
    party.dos_drag_position_source_bound = 1;
    party.towns_savegames1_b02_source_bound = 1;
    party.towns_status_hero_source_bound = 1;
    party.towns_status_hero_index = -1;
    party.towns_game_tick_source_bound = 1;
    party.towns_game_tick = 2;
    party.champions[0].occupied = 1;
    party.champions[0].towns_current_hp = 100;
    party.champions[0].towns_current_hp_source_bound = 1;
    party.champions[0].towns_party_position_source_bound = 1;
    party.champions[0].towns_spell_cooldown_source_bound = 1;
    party.champions[0].towns_absdir_source_bound = 1;
    party.champions[0].towns_absdir = 1;
    party.champions[0].towns_ench_aura_source_bound = 1;
    memcpy(party.champions[0].name, "ALEX", 5);
    if (!dm2_v1_boot_gdat_hud_m11_command_plan(profile, &party, &plan) ||
        !dm2_v1_boot_gdat_scene_m11_command_plan(profile, 2, &scene) ||
        !dm2_v1_boot_interface_palette(profile, &interface_palette) ||
        !dm2_v1_boot_interface_hud_layout(profile, &layout) ||
        !dm2_v1_boot_interface_font_table(profile, &font, &font_hash) ||
        !dm2_v1_boot_query_blit_rect_details(profile, 0x53, 21, 21,
                                             &rect, &sx, &sy) ||
        !dm2_v1_asset_load_image_local_palette(dm2_v1_boot_asset_loader(profile),
            DM2_GDAT_CATEGORY_INTERFACE_GENERAL, 7, 0, palette, &palette_hash))
        goto done;
    pixels = dm2_v1_asset_load_image_field(dm2_v1_boot_asset_loader(profile),
        DM2_GDAT_CATEGORY_INTERFACE_GENERAL, 7, 0, &width, &height, &format);
    if (!pixels || width != 84 || height != 84 || format != DM2_IMG_FMT_U4 ||
        !palette_hash || sx < 0 || sy < 0 || sx + rect.w > 21 ||
        sy + rect.h > 21 || rect.x < 0 || rect.y < 0 ||
        rect.x + rect.w > DM2_VP_WIDTH || rect.y + rect.h > DM2_VP_HEIGHT)
        goto done;
    dm2_v1_viewport_init(&viewport, before, DM2_VP_WIDTH);
    dm2_v1_viewport_set_asset_loader(&viewport, dm2_v1_boot_asset_loader(profile));
    viewport.asset_profile = profile;
    viewport.gdat_scene_material_plan = &scene;
    dm2_v1_viewport_set_source_materials_required(&viewport, 1);
    dm2_v1_viewport_set_gdat_interface_palette(&viewport, 1,
        interface_palette.hash, interface_palette.palette16);
    dm2_v1_viewport_set_gdat_interface_font(&viewport, font, font_hash);
    dm2_v1_viewport_set_gdat_interface_hud_layout(&viewport, &layout);
    dm2_v1_viewport_set_gdat_hud_material_plan(&viewport, &plan);
    dm2_v1_viewport_set_hud_party(&viewport, &party);
    memset(before, 0xfe, sizeof(before));
    dm2_v1_render_ui_chrome(&viewport);
    if (viewport.blocked_material_mask) goto done;
    party.champions[0].towns_ench_power = 1;
    viewport.framebuffer = after;
    dm2_v1_viewport_set_hud_party(&viewport, &party);
    memset(after, 0xfe, sizeof(after));
    dm2_v1_render_ui_chrome(&viewport);
    if (viewport.blocked_material_mask) goto done;
    for (int y = 0; y < rect.h; ++y) {
        for (int x = 0; x < rect.w; ++x) {
            int offset = (rect.y + y) * DM2_VP_WIDTH + rect.x + x;
            uint8_t pixel = pixels[(2 * 21 + sy + y) * 84 + 21 + sx + x];
            uint8_t expected = pixel == 12u ? before[offset] : palette[pixel];
            if (after[offset] != expected) goto done;
            changed += after[offset] != before[offset];
        }
    }
    if (!changed) goto done;
    /* The selected-hero pass uses the same source sheet at RECT_5E,
     * with key 0x0c (SKWINSPX v5 skguidrw.cpp:796). */
    dm2_v1_gdat_hud_m11_command_plan_free(&plan);
    party.towns_selected_hero_source_bound = 1;
    party.towns_selected_hero_index = 0;
    party.champions[0].towns_ench_power = 0;
    if (!dm2_v1_boot_gdat_hud_m11_command_plan(profile, &party, &plan) ||
        !dm2_v1_boot_query_blit_rect_for_dimensions(profile, 0x5e, 17, 17,
                                                    &rect)) goto done;
    viewport.framebuffer = before;
    dm2_v1_viewport_set_hud_party(&viewport, &party);
    memset(before, 0xfe, sizeof(before));
    dm2_v1_render_ui_chrome(&viewport);
    if (viewport.blocked_material_mask) goto done;
    dm2_v1_gdat_hud_m11_command_plan_free(&plan);
    party.champions[0].towns_ench_power = 1;
    if (!dm2_v1_boot_gdat_hud_m11_command_plan(profile, &party, &plan))
        goto done;
    viewport.framebuffer = after;
    dm2_v1_viewport_set_hud_party(&viewport, &party);
    memset(after, 0xfe, sizeof(after));
    dm2_v1_render_ui_chrome(&viewport);
    if (viewport.blocked_material_mask) goto done;
    changed = 0;
    for (int y = 0; y < 21; ++y) {
        for (int x = 0; x < 21; ++x) {
            int fx = rect.x + x, fy = rect.y + y;
            if (fx < 0 || fy < 0 || fx >= DM2_VP_WIDTH ||
                fy >= DM2_VP_HEIGHT) goto done;
            int offset = fy * DM2_VP_WIDTH + fx;
            uint8_t pixel = pixels[(2 * 21 + y) * 84 + 21 + x];
            uint8_t expected = pixel == 12u ? before[offset] : palette[pixel];
            if (after[offset] != expected) goto done;
            changed += after[offset] != before[offset];
        }
    }
    if (!changed) goto done;
    /* A carried formation position is omitted before both its figure and
     * aura. The selected-hero pass is disabled to isolate this source path. */
    party.towns_selected_hero_source_bound = 0;
    for (int relative = 0; relative < 4; ++relative) {
        int figures = 0;
        party.champions[0].towns_party_position = (uint8_t)relative;
        party.dos_drag_position = (uint8_t)(relative + 1);
        dm2_v1_gdat_hud_m11_command_plan_free(&plan);
        if (!dm2_v1_boot_gdat_hud_m11_command_plan(profile, &party, &plan))
            goto done;
        for (int i = 0; i < plan.command_count; ++i)
            figures += plan.commands[i].kind ==
                DM2_V1_GDAT_HUD_M11_COMMAND_FMTOWNS_SQUAD_FIGURE;
        if (figures) goto done;
        viewport.framebuffer = before;
        dm2_v1_viewport_set_hud_party(&viewport, &party);
        memset(before, 0xfe, sizeof(before));
        dm2_v1_render_ui_chrome(&viewport);
        if (viewport.blocked_material_mask) goto done;
        party.champions[0].towns_ench_power = 0;
        viewport.framebuffer = after;
        dm2_v1_viewport_set_hud_party(&viewport, &party);
        memset(after, 0xfe, sizeof(after));
        dm2_v1_render_ui_chrome(&viewport);
        if (viewport.blocked_material_mask ||
            memcmp(before, after, sizeof(before)) != 0) goto done;
        party.champions[0].towns_ench_power = 1;
    }
    ok = 1;
done:
    dm2_v1_asset_free_pixels(pixels);
    dm2_v1_gdat_hud_m11_command_plan_free(&plan);
    dm2_v1_gdat_scene_m11_command_plan_free(&scene);
    return ok;
}

static int is_loose_fmtowns_root(const char *root)
{
    char path[1024];
    const char *files[] = {
        "DATA/GRAPHICS.DAT", "DATA/DUNGEON.DAT", "SKULL.EXP",
        "TITLE", "SWOOSH", "END"
    };
    size_t i;
    FILE *file;
    if (!root || !root[0]) return 0;
    for (i = 0u; i < sizeof(files) / sizeof(files[0]); ++i) {
        if (snprintf(path, sizeof(path), "%s/%s", root, files[i]) <= 0 ||
            !(file = fopen(path, "rb"))) {
            return 0;
        }
        fclose(file);
    }
    return 1;
}

static int find_towns_keyed_pixel_outside(
    const DM2_V1_GdatHudM11Command *command,
    const DM2_V1_ViewportRect *other_icon,
    const DM2_V1_ViewportRect *formation,
    int *out_x,
    int *out_y)
{
    if (!command || !command->pixels || !other_icon || !formation ||
        !out_x || !out_y || command->destination.w <= 0 ||
        command->destination.h <= 0 || command->width <= 0 ||
        command->height <= 0) return 0;
    for (int y = 0; y < command->destination.h; ++y) {
        int source_y = (y * command->height) / command->destination.h;
        int target_y = command->destination.y + y;
        for (int x = 0; x < command->destination.w; ++x) {
            int source_x = (x * command->width) / command->destination.w;
            int target_x = command->destination.x + x;
            uint8_t pixel = command->pixels[
                source_y * command->width + source_x];
            int overlaps_other = target_x >= other_icon->x &&
                target_x < other_icon->x + other_icon->w &&
                target_y >= other_icon->y &&
                target_y < other_icon->y + other_icon->h;
            int overlaps_formation = target_x >= formation->x &&
                target_x < formation->x + formation->w &&
                target_y >= formation->y &&
                target_y < formation->y + formation->h;
            if (pixel == 4u && !overlaps_other && !overlaps_formation) {
                *out_x = target_x;
                *out_y = target_y;
                return 1;
            }
        }
    }
    return 0;
}

static int find_towns_figure_transparency_sample(
    const DM2_V1_GdatHudM11Command *figure,
    const DM2_V1_GdatHudM11Command *underlay,
    int *out_x,
    int *out_y,
    uint8_t *out_expected)
{
    if (!figure || !underlay || !figure->pixels || !underlay->pixels ||
        !out_x || !out_y || !out_expected ||
        figure->source_transparency_key != 2u ||
        figure->width != 17 || figure->height != 17 ||
        underlay->destination.w <= 0 || underlay->destination.h <= 0 ||
        underlay->width <= 0 || underlay->height <= 0) return 0;
    for (int y = 0; y < figure->height; ++y) {
        const int target_y = figure->destination.y + y;
        if (target_y < underlay->destination.y ||
            target_y >= underlay->destination.y + underlay->destination.h)
            continue;
        for (int x = 0; x < figure->width; ++x) {
            const int target_x = figure->destination.x + x;
            int source_x;
            int source_y;
            uint8_t underlay_pixel;
            int identity = 1;
            if (target_x < underlay->destination.x ||
                target_x >= underlay->destination.x + underlay->destination.w ||
                figure->pixels[y * figure->width + x] != 2u) continue;
            source_x = ((target_x - underlay->destination.x) *
                underlay->width) / underlay->destination.w;
            source_y = ((target_y - underlay->destination.y) *
                underlay->height) / underlay->destination.h;
            if (underlay->source_state_flags &
                DM2_V1_GDAT_HUD_M11_TOWNS_MIRROR)
                source_x = underlay->width - 1 - source_x;
            underlay_pixel = underlay->pixels[
                source_y * underlay->width + source_x];
            /* The status icon is drawn before the figure. Pick a source
             * pixel that is visible through its own color key so the final
             * framebuffer proves the figure's key leaves prior pixels alone. */
            if (underlay_pixel == 4u) continue;
            for (int p = 0; p < 16; ++p) {
                if (underlay->palette16[p] != (uint8_t)p) identity = 0;
            }
            *out_x = target_x;
            *out_y = target_y;
            *out_expected = identity ? underlay_pixel
                                     : underlay->palette16[underlay_pixel];
            return 1;
        }
    }
    return 0;
}

static int exercise_light_cast_full_timer_queue_rollback(
    DM2_V1_BootProfile *profile, uint8_t *framebuffer,
    const DM2_V1_DungeonData *dungeon)
{
    static const uint8_t light_runes[] = {DM2_RUNE_YA, DM2_RUNE_FUL};
    DM2_V1_RuntimeSpellCastReceipt cast;
    DM2_V1_CLightM11Receipt before_receipt, after_receipt;
    DM2_V1_BootRuntimeRenderReceipt render;
    DM2_V1_BootRuntimeReceipt runtime;
    DM2_V1_SourceTimer timer;
    const int caster = 0;
    int full = 0;
    int map;

    if (!profile || !framebuffer || !dungeon ||
        dungeon->level_count <= 3)
        return 0;
    if (!dm2_v1_runtime_select_mac_charsheet_champion(caster) ||
        !dm2_v1_runtime_activate_action_hand(caster, 0) ||
        !dm2_v1_runtime_set_spell_runes(caster, light_runes,
                                         sizeof(light_runes)))
        return 0;

    if (!dm2_v1_boot_runtime_capture(profile, &runtime) ||
        runtime.current_level < 0 || runtime.current_level >= dungeon->level_count)
        return 0;
    map = runtime.current_level;
    /* The authenticated DB1 route to map 38 is a source-valid dynamic-light
     * map. Fill the live queue only after its mutable light inputs resolve. */
    dm2_v1_runtime_set_outdoor(dm2_v1_dungeon_is_outdoor(dungeon, map));
    memset(framebuffer, 0, M11_FB_WIDTH * M11_FB_HEIGHT);
    memset(&render, 0, sizeof(render));
    if (!dm2_v1_boot_runtime_render_frame(
            profile, framebuffer, M11_FB_WIDTH, M11_FB_WIDTH, M11_FB_HEIGHT,
            NULL, NULL, &render) || !render.v1_succeeded)
        return 0;
    memset(&before_receipt, 0, sizeof(before_receipt));
    if (!dm2_v1_runtime_current_c_light_receipt(&before_receipt) ||
        !before_receipt.valid || before_receipt.receipt_hash == 0u)
        return 0;

    memset(&timer, 0, sizeof(timer));
    timer.ticks_and_map = ((uint32_t)map << 24) |
        (((uint32_t)dm2_v1_runtime_get_tick_count() + 1u) &
         DM2_V1_SOURCE_TIMER_TICK_MASK);
    timer.type = 0x7fu; /* inert until the test ends; no gameplay tick */
    for (size_t i = 0; i <= DM2_V1_SOURCE_TIMER_MAX; ++i) {
        DM2_V1_SourceTimerResult result =
            dm2_v1_runtime_enqueue_source_timer(&timer, 0u);
        if (result == DM2_V1_SOURCE_TIMER_FULL) {
            full = 1;
            break;
        }
        if (result != DM2_V1_SOURCE_TIMER_OK)
            return 0;
        timer.ticks_and_map = ((uint32_t)map << 24) |
            (((uint32_t)dm2_v1_runtime_get_tick_count() + 2u +
              (uint32_t)i) & DM2_V1_SOURCE_TIMER_TICK_MASK);
    }
    memset(&cast, 0, sizeof(cast));
    if (!full ||
        !dm2_v1_runtime_cast_spell_player(caster, 0, &cast) ||
        !cast.valid || !cast.cast.cast_success ||
        cast.cast.spell_index != 5 ||
        cast.cast.timer_kind != DM2_V1_SPELL_TIMER_LIGHT || cast.applied ||
        cast.timer_enqueued)
        return 0;
    memset(&after_receipt, 0, sizeof(after_receipt));
    return dm2_v1_runtime_current_c_light_receipt(&after_receipt) &&
        memcmp(&before_receipt, &after_receipt, sizeof(before_receipt)) == 0;
}

static int failures;

static int check_original_light_teleporters(const DM2_V1_DungeonData *dungeon)
{
    DM2_V1_RecordPoolSet pools;
    DM2_V1_SkprojectQuery0cee0897Receipt sensor;
    DM2_V1_SkprojectGetTeleporterDetailReceipt detail_receipt;
    DM2_V1_SkprojectTeleporterDetail detail;
    DM2_V1_SkprojectD283Receipt d283;
    DM2_V1_1c9aLightVisibility visibility;
    int16_t next;
    int valid = 1;
    memset(&pools, 0, sizeof(pools));
    if (!dm2_v1_record_pool_set_init_from_dungeon(&pools, dungeon)) return 0;
    memset(&sensor, 0, sizeof(sensor));
    valid &= dm2_v1_dungeon_get_tile_raw(dungeon, 38, 6, 5) == 0xb0 &&
        dm2_v1_skproject_query_0cee_0897_dungeon(
            dungeon, &pools, 38, 6, 5, &sensor) && sensor.valid &&
        sensor.first_record_link == 0x0442u &&
        sensor.found_record_link == 0x0c8cu;
    memset(&detail, 0, sizeof(detail));
    memset(&detail_receipt, 0, sizeof(detail_receipt));
    valid &= dm2_v1_skproject_get_teleporter_detail_dungeon(
        dungeon, &pools, 38, 6, 5, &detail, &detail_receipt) &&
        detail_receipt.valid && detail.b_04 == 3u &&
        detail.b_02 == 13u && detail.b_03 == 10u &&
        !dm2_v1_1c9a_light_action_prefetches_start_teleporter(0x1bu);
    dm2_v1_1c9a_light_visibility_reset(
        &visibility, 38, dungeon->level_widths[38],
        3, dungeon->level_widths[3]);
    valid &= dm2_v1_1c9a_light_visibility_mark_action27(
        &visibility, 38, 6, 5, detail.b_04,
        detail.b_02, detail.b_03, 1u) &&
        visibility.current[6u * 32u + 5u] == 2u &&
        visibility.alternate[13u * 32u + 10u] == 2u;
    memset(&sensor, 0, sizeof(sensor));
    valid &= dm2_v1_dungeon_get_tile_raw(dungeon, 38, 6, 4) == 0xb8 &&
        !dm2_v1_skproject_query_0cee_0897_dungeon(
            dungeon, &pools, 38, 6, 4, &sensor) &&
        sensor.first_record_link == 0x044eu &&
        sensor.blocked_no_teleporter &&
        dm2_v1_record_pool_next_link(&pools, 0x044e, &next) &&
        next == (int16_t)0xfffe;
    memset(&d283, 0, sizeof(d283));
    valid &= dm2_v1_skproject_d283_dungeon(
        dungeon, &pools, 3, 13, 11, &d283) == 0x0443 &&
        d283.valid && d283.found && d283.detail_b04 == 38u &&
        d283.distance == 1 &&
        dm2_v1_dungeon_get_tile_raw(dungeon, 38, 6, 6) == 0x40 &&
        dm2_v1_1c9a_light_arg6_destination_admission(0x40u) == 0;
    memset(&d283, 0, sizeof(d283));
    valid &= dm2_v1_skproject_d283_dungeon(
        dungeon, &pools, 38, 6, 4, &d283) == 0x044e &&
        d283.valid && d283.found && d283.detail_b04 == 3u &&
        d283.distance == 1 &&
        dm2_v1_dungeon_get_tile_raw(dungeon, 3, 13, 9) == 0x30 &&
        dm2_v1_1c9a_light_arg6_destination_admission(0x30u) == 0;
    valid &= dm2_v1_dungeon_get_tile_raw(dungeon, 38, 6, 3) == 0x10 &&
        dm2_v1_dungeon_get_first_thing(dungeon, 38, 6, 3) == 0x0f99;
    valid &= dm2_v1_dungeon_get_tile_raw(dungeon, 38, 9, 13) == 0x50 &&
        dm2_v1_dungeon_get_first_thing(dungeon, 38, 9, 13) == 0x087c &&
        dm2_v1_record_pool_next_link(&pools, 0x087c, &next) &&
        next == (int16_t)0xfffe;
    valid &= dm2_v1_dungeon_get_tile_raw(dungeon, 38, 14, 11) == 0x50 &&
        dm2_v1_dungeon_get_first_thing(dungeon, 38, 14, 11) == 0x0952 &&
        dm2_v1_record_pool_next_link(&pools, 0x0952, &next) &&
        next == (int16_t)0x08b9 &&
        dm2_v1_record_pool_next_link(&pools, next, &next) &&
        next == (int16_t)0xfffe;
    valid &= dm2_v1_dungeon_get_tile_raw(dungeon, 38, 16, 14) == 0x58 &&
        dm2_v1_dungeon_get_first_thing(dungeon, 38, 16, 14) == 0x08ae &&
        dm2_v1_record_pool_next_link(&pools, 0x08ae, &next) &&
        next == (int16_t)0xfffe;
    memset(&sensor, 0, sizeof(sensor));
    valid &= dm2_v1_dungeon_get_tile_raw(dungeon, 3, 13, 11) == 0xb8 &&
        !dm2_v1_skproject_query_0cee_0897_dungeon(
            dungeon, &pools, 3, 13, 11, &sensor) &&
        sensor.first_record_link == 0x0443u &&
        sensor.blocked_no_teleporter &&
        dm2_v1_record_pool_next_link(&pools, 0x0443, &next) &&
        next == (int16_t)0xfffe;
    dm2_v1_record_pool_set_free(&pools);
    return valid;
}

static int exercise_authentic_active_creature(
    DM2_V1_BootProfile *profile, const DM2_V1_DungeonData *dungeon,
    uint8_t *framebuffer)
{
    static const int dx[4] = { 0, 1, 0, -1 };
    static const int dy[4] = { -1, 0, 1, 0 };
    if (!profile || !dungeon || !framebuffer) return 0;
    for (int map = 0; map < dungeon->level_count; ++map) {
        DM2_V1_G1CreatureMapChipRuntimeReceipt materials;
        int base_x = dungeon->level_widths[map] > 1 ? 1 : 0;
        int base_y = dungeon->level_heights[map] > 1 ? 1 : 0;
        dm2_v1_runtime_set_outdoor(dm2_v1_dungeon_is_outdoor(dungeon, map));
        dm2_v1_runtime_set_position(map, base_x, base_y, 0);
        memset(&materials, 0, sizeof(materials));
        if (!dm2_v1_runtime_g1_creature_map_chip_receipt(&materials) ||
            !materials.valid)
            continue;
        for (int i = 0; i < materials.material_count; ++i) {
            const DM2_V1_G1CreatureMapChipMaterial *material =
                &materials.materials[i];
            for (int dir = 0; dir < 4; ++dir) {
                int px = material->x - dx[dir];
                int py = material->y - dy[dir];
                    DM2_V1_BootRuntimeRenderReceipt render;
                    DM2_V1_RuntimeCreatureRenderReceipt creature;
                    if (px < 0 || py < 0 ||
                        px >= dungeon->level_widths[map] ||
                        py >= dungeon->level_heights[map])
                        continue;
                    dm2_v1_runtime_set_outdoor(
                        dm2_v1_dungeon_is_outdoor(dungeon, map));
                    dm2_v1_runtime_set_position(map, px, py, dir);
                    memset(framebuffer, 0, M11_FB_BYTES);
                    memset(&render, 0, sizeof(render));
                    memset(&creature, 0, sizeof(creature));
                    (void)dm2_v1_boot_runtime_render_frame(
                        profile, framebuffer, M11_FB_WIDTH, M11_FB_WIDTH,
                        M11_FB_HEIGHT, NULL, NULL, &render);
                    if (!dm2_v1_runtime_last_creature_render_receipt(
                                &creature))
                        continue;
                    if (render.render_result == 0 && render.v1_succeeded &&
                        creature.valid && creature.source_kind == 2 &&
                        creature.thing_handle == material->object_id &&
                        creature.asset_blit_ready && !creature.fallback_drawn &&
                        creature.gdat_index != 0) {
                        DM2_V1_CreatureScheduleReceipt schedule;
                        DM2_V1_ThinkCreatureReceipt think;
                        memset(&schedule, 0, sizeof(schedule));
                        memset(&think, 0, sizeof(think));
                        if (!dm2_v1_runtime_schedule_creature_at(
                                    map, material->x, material->y, &schedule) ||
                            !schedule.valid) {
                            continue;
                        }
                        dm2_v1_runtime_tick();
                    if (!dm2_v1_runtime_think_creature_receipt(&think) ||
                            !think.valid || !think.resolved) {
                            continue;
                        }
                        printf("  active FM Towns creature DB4/F9 map %d,%d,%d type %d GDAT %d\n",
                               map, material->x, material->y,
                               creature.creature_type, creature.gdat_index);
                        printf("  active FM Towns creature think timer %02x resolved record %d body %s\n",
                               schedule.timer_type, think.last_record,
                               think.body_consumed ? "consumed" : "fail-closed");
                        printf("  FM Towns dynamic path attempts %d admissions %d\n",
                               dm2_v1_runtime_dynamic_path_attempts(),
                               dm2_v1_runtime_dynamic_path_admissions());
                        printf("  FM Towns dynamic path last failure %d\n",
                               dm2_v1_runtime_dynamic_path_last_failure());
                        printf("  FM Towns dynamic move queues %d\n",
                               dm2_v1_runtime_dynamic_move_queue_admissions());
                        for (int tick = 0; tick < 4; ++tick)
                            dm2_v1_runtime_tick();
                        printf("  FM Towns dynamic move timers %d successes %d\n",
                               dm2_v1_runtime_dynamic_move_timer_consumptions(),
                               dm2_v1_runtime_dynamic_move_successes());
                        return dm2_v1_runtime_dynamic_path_admissions() > 0 &&
                               dm2_v1_runtime_dynamic_move_queue_admissions() > 0 &&
                               dm2_v1_runtime_dynamic_move_timer_consumptions() > 0 &&
                               dm2_v1_runtime_dynamic_move_successes() > 0;
                    }
            }
        }
    }
    return 0;
}

/* A remote DB4 timer may relocate a creature between original maps.  Its
 * destination map belongs to the record, not to the player's viewport. */
static int exercise_remote_creature_moverec(
    DM2_V1_BootProfile *profile, const DM2_V1_DungeonData *dungeon)
{
    DM2_V1_GameState *game;
    DM2_V1_RuntimeCreatureRecordReceipt creature_record;
    DM2_V1_RuntimeCreatureMovementReceipt previous_movement, movement;
    DM2_V1_LightSourceIdentity before_light, after_light;
    DM2_V1_SourceTimer timer;
    uint64_t movement_cursor = 0, movement_dropped = 0;
    size_t movement_count;
    int16_t creature, occupant;
    int before;

    if (!profile || !dungeon || dungeon->level_count <= 3 ||
        !dungeon->record_graph_complete || !profile->dm2_state)
        return 0;
    game = (DM2_V1_GameState *)profile->dm2_state;
    /* HME-242 DUNGEON.DAT: the live DB4 at map 1 (2,6) has an allocated
     * CAII row, and map 3 (8,4) is a creature-free floor with a DB item
     * chain.  Use the source 0x3c timer, rather than editing either map. */
    if (!dm2_v1_runtime_query_creature_at(1, 2, 6, &creature) ||
        creature == DM2_V1_RECORD_HANDLE_NULL ||
        !dm2_v1_runtime_creature_record_receipt(
            creature, &creature_record) ||
        !creature_record.valid || creature_record.caii_slot == 0xffu ||
        dm2_v1_dungeon_get_square_type(dungeon, 3, 8, 4) != 1 ||
        dm2_v1_dungeon_get_first_thing(dungeon, 3, 8, 4) < 0 ||
        !dm2_v1_runtime_query_creature_at(3, 8, 4, &occupant) ||
        occupant != DM2_V1_RECORD_HANDLE_NULL)
        return 0;
    dm2_v1_runtime_set_position(0, 2, 8, 1);
    memset(&previous_movement, 0, sizeof(previous_movement));
    if (dm2_v1_runtime_last_creature_movement_receipt(&previous_movement))
        movement_cursor = previous_movement.sequence;
    memset(&before_light, 0, sizeof(before_light));
    if (!dm2_v1_runtime_light_source_identity(&before_light) ||
        !before_light.valid)
        return 0;
    memset(&timer, 0, sizeof(timer));
    timer.ticks_and_map = (UINT32_C(3) << 24) |
        (((uint32_t)dm2_v1_runtime_get_tick_count() + 1u) &
         DM2_V1_SOURCE_TIMER_TICK_MASK);
    timer.type = 0x3cu;
    timer.value_a = (int16_t)(8 | (4 << 8));
    timer.value_b = creature;
    before = dm2_v1_runtime_dynamic_move_successes();
    if (dm2_v1_runtime_enqueue_source_timer(&timer, 0u) !=
        DM2_V1_SOURCE_TIMER_OK)
        return 0;
    dm2_v1_runtime_tick();
    memset(&after_light, 0, sizeof(after_light));
    memset(&movement, 0, sizeof(movement));
    movement_count = dm2_v1_runtime_creature_movement_receipts_since(
        &movement_cursor, &movement, 1, &movement_dropped);
    return movement_count == 1 && movement_dropped == 0 &&
        movement.sequence > previous_movement.sequence &&
        movement.record_handle == creature && movement.to_map == 3 &&
        movement.to_x == 8 && movement.to_y == 4 &&
        dm2_v1_runtime_dynamic_move_successes() == before + 1 &&
        dm2_v1_runtime_query_creature_at(3, 8, 4, &occupant) &&
        occupant == creature && game->current_level == 0 &&
        game->party_x == 2 && game->party_y == 8 && game->party_dir == 1 &&
        game->outdoor == dm2_v1_dungeon_is_outdoor(dungeon, 0) &&
        dm2_v1_runtime_light_source_identity(&after_light) &&
        after_light.valid && after_light.map == before_light.map;
}

static int exercise_authentic_db1(
    DM2_V1_BootProfile *profile, const DM2_V1_DungeonData *dungeon,
    int source_map, int source_x, int source_y, int expected_map)
{
    static const int dx[4] = { 0, 1, 0, -1 };
    static const int dy[4] = { -1, 0, 1, 0 };
    if (!profile || !dungeon || !dungeon->record_graph_complete) return 0;
    for (int map = source_map; map <= source_map; ++map) {
        for (int y = 0; y < dungeon->level_heights[map]; ++y) {
            for (int x = 0; x < dungeon->level_widths[map]; ++x) {
                int raw = dm2_v1_dungeon_get_tile_raw(dungeon, map, x, y);
                int first, type = -1;
                const uint8_t *record;
                int w2, w4, dest_map, dest_x, dest_y, rotation, rotation_type;
                if (x != source_x || y != source_y) continue;
                if (raw < 0 || dm2_v1_dungeon_get_square_type(dungeon, map, x, y) != 5 ||
                    (raw & 0x08) == 0)
                    continue;
                first = dm2_v1_dungeon_get_first_thing(dungeon, map, x, y);
                if (first < 0 || (((unsigned)first >> 10) & 0xfu) != 1u)
                    continue;
                record = dm2_v1_dungeon_get_thing_record(
                    dungeon, (uint16_t)first, &type, NULL, NULL);
                if (!record || type != 1) continue;
                w2 = dm2_v1_dungeon_read_record_u16(dungeon, record + 2);
                w4 = dm2_v1_dungeon_read_record_u16(dungeon, record + 4);
                dest_x = w2 & 0x1f; dest_y = (w2 >> 5) & 0x1f;
                dest_map = (w4 >> 8) & 0xff;
                rotation = (w2 >> 10) & 3; rotation_type = (w2 >> 12) & 1;
                if (dest_map < 0 || dest_map >= dungeon->level_count ||
                    dest_x >= dungeon->level_widths[dest_map] ||
                    dest_y >= dungeon->level_heights[dest_map] ||
                    dest_map != expected_map || (w2 & 0x6000) != 0x6000)
                    continue;
                for (int dir = 0; dir < 4; ++dir) {
                    int px = x - dx[dir], py = y - dy[dir];
                    DM2_V1_BootRuntimeReceipt receipt;
                    if (px < 0 || py < 0 || px >= dungeon->level_widths[map] ||
                        py >= dungeon->level_heights[map] ||
                        dm2_v1_dungeon_get_square_type(dungeon, map, px, py) == 0)
                        continue;
                    dm2_v1_runtime_set_position(map, px, py, dir);
                    dm2_v1_runtime_set_outdoor(dm2_v1_dungeon_is_outdoor(dungeon, map));
                    dm2_v1_runtime_tick();
                    memset(&receipt, 0, sizeof(receipt));
                    if (dm2_v1_runtime_move(dir) != 0 ||
                        !dm2_v1_boot_runtime_capture(profile, &receipt)) continue;
                    if (receipt.current_level == dest_map && receipt.party_x == dest_x &&
                        receipt.party_y == dest_y && receipt.party_dir ==
                            (rotation_type ? rotation : ((dir + rotation) & 3))) {
                        printf("  authentic FM Towns DB1 transition map %d,%d,%d -> %d,%d,%d\n",
                               map, x, y, dest_map, dest_x, dest_y);
                        return 1;
                    }
                }
            }
        }
    }
    return 0;
}

static int exercise_authentic_pit(
    DM2_V1_BootProfile *profile, const DM2_V1_DungeonData *dungeon)
{
    static const int dx[4] = { 0, 1, 0, -1 };
    static const int dy[4] = { -1, 0, 1, 0 };
    if (!profile || !dungeon || !dungeon->record_graph_complete) return 0;
    for (int map = 0; map < dungeon->level_count; ++map) {
        for (int y = 0; y < dungeon->level_heights[map]; ++y) {
            for (int x = 0; x < dungeon->level_widths[map]; ++x) {
                int raw = dm2_v1_dungeon_get_tile_raw(dungeon, map, x, y);
                if (raw < 0 || dm2_v1_dungeon_get_square_type(dungeon, map, x, y) != 2 ||
                    (raw & 0x08) == 0 || (raw & 0x01) != 0)
                    continue;
                for (int dir = 0; dir < 4; ++dir) {
                    int px = x - dx[dir];
                    int py = y - dy[dir];
                    DM2_V1_BootRuntimeReceipt receipt;
                    if (px < 0 || py < 0 || px >= dungeon->level_widths[map] ||
                        py >= dungeon->level_heights[map] ||
                        dm2_v1_dungeon_get_square_type(dungeon, map, px, py) == 0)
                        continue;
                    dm2_v1_runtime_set_position(map, px, py, dir);
                    dm2_v1_runtime_set_outdoor(
                        dm2_v1_dungeon_is_outdoor(dungeon, map));
                    dm2_v1_runtime_tick();
                    if (dm2_v1_runtime_move(dir) != 0 ||
                        !dm2_v1_boot_runtime_capture(profile, &receipt) ||
                        receipt.current_level == map)
                        continue;
                    printf("  authentic FM Towns pit transition map %d,%d,%d -> %d,%d,%d\n",
                           map, px, py, receipt.current_level,
                           receipt.party_x, receipt.party_y);
                    return 1;
                }
            }
        }
    }
    return 0;
}

static int exercise_authentic_stairs(
    DM2_V1_BootProfile *profile, const DM2_V1_DungeonData *dungeon)
{
    static const int dx[4] = { 0, 1, 0, -1 };
    static const int dy[4] = { -1, 0, 1, 0 };
    if (!profile || !dungeon || !dungeon->record_graph_complete) return 0;
    for (int map = 0; map < dungeon->level_count; ++map) {
        for (int y = 0; y < dungeon->level_heights[map]; ++y) {
            for (int x = 0; x < dungeon->level_widths[map]; ++x) {
                int raw = dm2_v1_dungeon_get_tile_raw(dungeon, map, x, y);
                if (raw < 0 || dm2_v1_dungeon_get_square_type(
                        dungeon, map, x, y) != 3)
                    continue;
                for (int dir = 0; dir < 4; ++dir) {
                    int px = x - dx[dir], py = y - dy[dir];
                    DM2_V1_BootRuntimeReceipt receipt;
                    if (px < 0 || py < 0 ||
                        px >= dungeon->level_widths[map] ||
                        py >= dungeon->level_heights[map] ||
                        dm2_v1_dungeon_get_square_type(
                            dungeon, map, px, py) == 0)
                        continue;
                    dm2_v1_runtime_set_position(map, px, py, dir);
                    dm2_v1_runtime_set_outdoor(
                        dm2_v1_dungeon_is_outdoor(dungeon, map));
                    dm2_v1_runtime_tick();
                    memset(&receipt, 0, sizeof(receipt));
                    if (dm2_v1_runtime_move(dir) == 0 &&
                        dm2_v1_boot_runtime_capture(profile, &receipt) &&
                        receipt.current_level != map) {
                        printf("  authentic FM Towns stairs transition map %d,%d,%d -> %d,%d,%d\n",
                               map, x, y, receipt.current_level,
                               receipt.party_x, receipt.party_y);
                        return 1;
                    }
                }
            }
        }
    }
    return 0;
}

static void check(int condition, const char *message)
{
    if (!condition) {
        fprintf(stderr, "FAIL: %s\n", message);
        ++failures;
    }
}

static int preselection_cell_matches(const DM2_V1_GameLoadWorldOwner *owner,
                                     uint8_t view_square,
                                     int forward, int lateral)
{
    static const int dx[4] = { 0, 1, 0, -1 };
    static const int dy[4] = { -1, 0, 1, 0 };
    int direction;

    if (!owner || !owner->preselection_view.valid) return 0;
    direction = owner->source_party_direction & 3;
    for (unsigned int i = 0u;
         i < owner->preselection_view.cell_count; ++i) {
        const DM2_V1_GameLoadPreselectionViewCell *cell =
            &owner->preselection_view.cells[i];
        if (cell->view_square != view_square) continue;
        return cell->map_x == owner->source_party_x + dx[direction] * forward -
                dy[direction] * lateral &&
            cell->map_y == owner->source_party_y + dy[direction] * forward +
                dx[direction] * lateral;
    }
    return 0;
}

int main(void)
{
    const char *root = getenv("FIRESTAFF_DM2_FMTOWNS_ROOT");
    M12_AssetStatus assets;
    M11_GameLaunchSpec spec;
    M11_GameViewState view;
    DM2_V1_StartupMenuPointerLayout layout;
    DM2_V1_BootStartupMenuHudGdatReceipt startup_hud;
    DM2_V1_BootRuntimeReceipt runtime_receipt;
    DM2_V1_BootRuntimeRenderReceipt hud_render_receipt;
    DM2_V1_LightSourceIdentity map38_light_identity;
    unsigned char framebuffer[M11_FB_BYTES];
    char selected_runtime[1024];
    int step;
    int x;
    int y;
    M11_GameInputResult cycle_result;
    DM2_V1_BootExpandedRectReceipt action_rect;
    DM2_V1_BootExpandedRectReceipt command_rect;
    DM2_V1_BootExpandedRectReceipt viewport_rect;
    DM2_V1_BootRuntimeInventoryReceipt inventory_receipt;
    DM2_V1_DungeonInputOwner input_owner;
    DM2_V1_DungeonInputReceipt input_receipt;
    int populated_source_slot = -1;
    uint32_t populated_source_object = 0u;
    int loose_root = 0;
    size_t localized_text_size = 0u;
    const uint8_t *localized_source_text;
    char swedish_catalog[1024];
    static const struct {
        uint16_t event_index;
        uint16_t rect_id;
    } source_pointer_routes[] = {
        { 112u, 0x003Bu }, { 113u, 0x003Fu }, { 114u, 0x0040u },
        { 115u, 0x0041u },
        { 116u, 0x004Au }, { 117u, 0x0046u }, { 118u, 0x004Bu },
        { 119u, 0x0047u }, { 120u, 0x004Cu }, { 121u, 0x0048u },
        { 122u, 0x004Du }, { 123u, 0x0049u }
    };

    if (!root || !root[0]) {
        puts("SKIP: FM Towns root is required");
        return 77;
    }
    memset(&assets, 0, sizeof(assets));
    memset(selected_runtime, 0, sizeof(selected_runtime));
    M12_AssetStatus_ScanGame(&assets, root, "dm2");
    loose_root = is_loose_fmtowns_root(root);
    check(M12_AssetStatus_ResolveRuntimeDataDirForVersion(
                  &assets, "dm2", "fmtowns-ja", selected_runtime,
                  sizeof(selected_runtime)) == 1 || loose_root,
          "M12 resolves the authenticated FM Towns DM2 runtime owner");
    if (loose_root) {
        snprintf(selected_runtime, sizeof(selected_runtime), "%s", root);
    }
    if (failures) return 1;

    memset(&spec, 0, sizeof(spec));
    spec.gameId = "dm2";
    spec.sourceId = "dm2";
    spec.title = "DUNGEON MASTER II";
    spec.dataDir = selected_runtime;
    spec.languageIndex = 1;
    spec.rendererBackend = M12_RENDERER_BACKEND_SOFTWARE;
    spec.presentationMode = M12_PRESENTATION_V1_ORIGINAL;
    spec.presentationWidth = M11_FB_WIDTH;
    spec.presentationHeight = M11_FB_HEIGHT;

    M11_GameView_Init(&view);
    check(dm2_v1_runtime_cycle_action_champion() == 0,
          "DM2 champion cycling stays unavailable before source GAME_LOAD");
    check(dm2_v1_runtime_get_active_champion_index() == -1,
          "DM2 active champion stays unavailable before source GAME_LOAD");
    if (M11_GameView_Start(&view, &spec) != 1) {
        check(0, "FM Towns DM2 starts through the M11 boot owner");
        M11_GameView_Shutdown(&view);
        return 1;
    }
    /* The selected FM Towns disc remains the runtime owner. An internal
     * English source overlay supplies locale-neutral lookup keys, so Swedish
     * must not fall back to Japanese or require a PC archive. */
    localized_source_text = dm2_v1_runtime_i18n_text(0x07, 0x00, 0x26,
                                                      &localized_text_size);
    check(localized_source_text != NULL && localized_text_size == 10u &&
              memcmp(localized_source_text, "ANTI-FIRE", 9u) == 0,
          "FM Towns uses the built-in English source text");
    check(snprintf(swedish_catalog, sizeof(swedish_catalog),
                   "%s/po/dm2.sv.po", FIRESTAFF_SOURCE_DIR) > 0 &&
              fs_po_load(swedish_catalog) > 0,
          "DM2 Swedish catalog loads for the selected launcher locale");
    check(strcmp(fs_po_gettext_in_domain("dm2", "ANTI-FIRE"),
                 "ELDMOTSTÅND") == 0,
          "DM2 presentation translates built-in English text to Swedish");
    for (step = 0; step < 20000 && view.dm2FmtownsSwooshActive; ++step) {
        (void)M11_GameView_AdvanceIdleTick(&view);
    }
    for (step = 0; step < 20000 && !view.dm2FmtownsTitleFinished; ++step) {
        (void)M11_GameView_AdvanceIdleTick(&view);
    }
    check(view.dm2FmtownsTitleFinished && view.dm2State.startup_menu_active,
          "FM Towns title reaches the source SKULL menu boundary");
    memset(framebuffer, 0, sizeof(framebuffer));
    M11_GameView_AdvanceIdleTick(&view);
    M11_GameView_Draw(&view, framebuffer, M11_FB_WIDTH, M11_FB_HEIGHT);

    memset(&layout, 0, sizeof(layout));
    memset(&startup_hud, 0, sizeof(startup_hud));
    check(dm2_v1_boot_startup_menu_hud_gdat_receipt(
              (DM2_V1_BootProfile *)view.dm2BootProfile, &startup_hud) &&
              startup_hud.hud_static_plan_ready &&
              /* FM Towns takes the PC HUD route since dd17b1748a
               * (dm2_v1_boot_gdat_hud_source_native_platform): six movement
               * arrows on RAW4 rects 40..45. */
              startup_hud.hud_static_command_count == 6,
          "FM Towns binds the native INTERFACE_GENERAL HUD chrome plan");
    {
        const DM2_V1_BootProfile *profile =
            (const DM2_V1_BootProfile *)view.dm2BootProfile;
        const DM2_V1_AssetLoader *loader = dm2_v1_boot_asset_loader(profile);
        DM2_V1_BootExpandedRectReceipt selected_rect;
        DM2_V1_InterfaceRect selected_blit;
        DM2_V1_InterfaceRect temp_picst_blit;
        int16_t temp_picst_source_x = -1;
        int16_t temp_picst_source_y = -1;
        DM2_ImageFormat selected_format = DM2_IMG_FMT_UNKNOWN;
        int selected_width = 0;
        int selected_height = 0;
        uint8_t *selected_pixels = dm2_v1_asset_load_image_field(
            loader, DM2_GDAT_CATEGORY_INTERFACE_GENERAL, 6, 0,
            &selected_width, &selected_height, &selected_format);
        check(selected_pixels && selected_width == 136 &&
                  selected_height == 17 && selected_format == DM2_IMG_FMT_U4,
              "FM Towns active-hero icon uses the original eight-frame U4 sheet");
        dm2_v1_asset_free_pixels(selected_pixels);
        memset(&selected_rect, 0, sizeof(selected_rect));
        memset(&selected_blit, 0, sizeof(selected_blit));
        check(dm2_v1_boot_query_expanded_rect_receipt(
                  profile, 0x5eu, &selected_rect) && selected_rect.valid &&
                  selected_rect.raw4_hash != 0u &&
                  dm2_v1_boot_query_blit_rect_for_dimensions(
                      profile, 0x5eu, 17, 17, &selected_blit) &&
                  selected_blit.x == 265 && selected_blit.y == 108 &&
                  selected_blit.w == 17 && selected_blit.h == 17,
              "FM Towns active-hero icon placement comes from authentic RECT 0x5e");
        memset(&temp_picst_blit, 0, sizeof(temp_picst_blit));
        check(dm2_v1_boot_query_temp_picst_rect(
                  profile, 0x805eu, 17, 17, 0, -5, &temp_picst_blit,
                  &temp_picst_source_x, &temp_picst_source_y) &&
                  temp_picst_blit.x == 265 && temp_picst_blit.y == 103 &&
                  temp_picst_blit.w == 17 && temp_picst_blit.h == 17 &&
                  temp_picst_source_x == 0 && temp_picst_source_y == 0,
              "FM Towns TEMP_PICST applies the source center-anchor and signed offset");
        check(dm2_v1_boot_query_temp_picst_rect(
                  profile, 0x8004u, 200, 200, 0, 0, &temp_picst_blit,
                  &temp_picst_source_x, &temp_picst_source_y) &&
                  temp_picst_blit.x == -100 && temp_picst_blit.y == -68 &&
                  temp_picst_blit.w == 200 && temp_picst_blit.h == 136 &&
                  temp_picst_source_x == 0 && temp_picst_source_y == 32,
              "FM Towns TEMP_PICST applies the authentic nested RECT clip and source crop");
        memset(&temp_picst_blit, 0x7f, sizeof(temp_picst_blit));
        temp_picst_source_x = 1;
        temp_picst_source_y = 1;
        check(!dm2_v1_boot_query_temp_picst_rect(
                  profile, 0x805eu, INT16_MAX + 1, 17, 0, 0,
                  &temp_picst_blit, &temp_picst_source_x,
                  &temp_picst_source_y) &&
                  temp_picst_blit.x == 0 && temp_picst_blit.y == 0 &&
                  temp_picst_blit.w == 0 && temp_picst_blit.h == 0 &&
                  temp_picst_source_x == 0 && temp_picst_source_y == 0,
              "TEMP_PICST rejects dimensions outside signed source-offset range");
        check(!dm2_v1_boot_query_temp_picst_rect(
                  profile, 0x805eu, 17, 17, 0, INT16_MAX + 1,
                  &temp_picst_blit, &temp_picst_source_x,
                  &temp_picst_source_y),
              "TEMP_PICST rejects offsets outside signed source range");
        memset(&selected_blit, 0x7f, sizeof(selected_blit));
        temp_picst_source_x = 1;
        temp_picst_source_y = 1;
        check(!dm2_v1_boot_query_blit_rect_for_dimensions(
                  profile, 0x5eu, INT16_MAX + 1, 17, &selected_blit) &&
                  selected_blit.x == 0 && selected_blit.y == 0 &&
                  selected_blit.w == 0 && selected_blit.h == 0 &&
                  temp_picst_source_x == 1 && temp_picst_source_y == 1,
              "generic QUERY_BLIT_RECT rejects oversized dimensions without stale output");
        check(!dm2_v1_boot_query_blit_rect_details(
                  profile, 0x5eu, INT16_MAX + 1, 17, &selected_blit,
                  &temp_picst_source_x, &temp_picst_source_y) &&
                  temp_picst_source_x == 0 && temp_picst_source_y == 0,
              "generic QUERY_BLIT_RECT details clears crop outputs on rejection");
        check(!dm2_v1_boot_query_temp_picst_rect(
                  profile, 0x005eu, 17, 17, 0, 0, &temp_picst_blit,
                  &temp_picst_source_x, &temp_picst_source_y),
              "TEMP_PICST offset query rejects an unsigned RAW4 rectangle");
        check(!dm2_v1_boot_query_temp_picst_rect(
                  profile, 0xffffu, 17, 17, 0, 0, &temp_picst_blit,
                  &temp_picst_source_x, &temp_picst_source_y),
              "TEMP_PICST preserves the source 0xffff null-rectangle sentinel");
    }
    check(dm2_v1_boot_startup_menu_pointer_layout(
              (DM2_V1_BootProfile *)view.dm2BootProfile, &layout) &&
              layout.valid && layout.new_game.w > 0 && layout.new_game.h > 0,
          "FM Towns SKULL menu exposes the real NEW GAME rectangle");
    x = layout.new_game.x + layout.new_game.w / 2;
    y = layout.new_game.y + layout.new_game.h / 2;
    check(M11_GameView_HandlePointerButton(
              &view, x, y, DM1_V1_MOUSE_MASK_LEFT_PC34) ==
              M11_GAME_INPUT_REDRAW,
          "FM Towns NEW GAME dispatches through the source pointer route");
    /* New Game enters the dungeon at once: GAME_LOAD takes the first champion
     * itself (STARTEND, SkWinCore.cpp:26367-26492), so no separate mirror
     * click is needed any more (all editions since dd17b1748a). */
    check(!view.dm2State.startup_menu_active && view.dm2State.level_loaded,
          "FM Towns NEW GAME closes the menu only after GAME_LOAD commit");
    check(view.world.party.championCount == 1,
          "FM Towns New Game starts with GAME_LOAD's one champion");
    {
        const DM2_V1_BootProfile *boot =
            (const DM2_V1_BootProfile *)view.dm2BootProfile;
        const DM2_V1_GameLoadWorldOwner *owner = boot
            ? (const DM2_V1_GameLoadWorldOwner *)boot->game_load_world_owner
            : NULL;
        /* SKProject DISPLAY_VIEWPORT materializes tblCellTilesRoom cell 4/5
         * as the final left/right cells of the four-deep projection.  Reading
         * the former (5,-2)/(5,+2) coordinates paints unrelated map walls
         * into the FM Towns dungeon aperture. */
        check(preselection_cell_matches(owner, DM2_SQ_D3L, 4, -1) &&
                  preselection_cell_matches(owner, DM2_SQ_D3R, 4, 1),
              "FM Towns GAME_LOAD projects deep side cells from SKProject cell 4/5");
    }
    memset(&runtime_receipt, 0, sizeof(runtime_receipt));
    check(view.dm2BootProfile &&
              ((DM2_V1_BootProfile *)view.dm2BootProfile)
                  ->source_game_load_session_ready &&
              dm2_v1_boot_runtime_capture(
                  (DM2_V1_BootProfile *)view.dm2BootProfile,
                  &runtime_receipt) && runtime_receipt.runtime_ready,
              "FM Towns M11 publishes the complete source GAME_LOAD session");
    check(test_towns_command_slot_and_status_text(
              (DM2_V1_BootProfile *)view.dm2BootProfile),
          "FM Towns native command-slot and selected status use source pixels");
    check(test_towns_formation_aura((DM2_V1_BootProfile *)view.dm2BootProfile),
          "FM Towns formation aura follows the figure and source transparency");
    /* FM Towns IMG2/IMG6 pixels are physical 16-colour indices.  The runtime
     * scene must therefore install its active GRAPHICSSET palette before the
     * M11 frame is presented; INTERFACE_GENERAL's menu palette produces the
     * cyan/orange corruption this regression protects against. */
    {
        DM2_V1_RuntimeGraphicsSetSceneReceipt scene;
        DM2_V1_ViewportM11FrameReceipt frame_receipt;
        DM2_V1_InterfacePalette expected_palette;
        DM2_V1_InterfacePalette interface_palette;
        uint8_t presented_palette[256][3];
        const DM2_V1_AssetLoader *loader = dm2_v1_boot_asset_loader(
            (const DM2_V1_BootProfile *)view.dm2BootProfile);
        const uint8_t *lighting_bank = NULL;
        size_t lighting_bank_size = 0u;
        DM2_V1_InterfacePalette stripes[6];
        int stripes_distinct = 0;
        memset(&scene, 0, sizeof(scene));
        memset(&frame_receipt, 0, sizeof(frame_receipt));
        memset(&expected_palette, 0, sizeof(expected_palette));
        memset(stripes, 0, sizeof(stripes));
        memset(framebuffer, 0, sizeof(framebuffer));
        M11_GameView_Draw(&view, framebuffer, M11_FB_WIDTH, M11_FB_HEIGHT);
        if (loader && dm2_v1_runtime_graphicsset_scene_receipt(&scene) &&
            scene.ready) {
            lighting_bank = dm2_v1_asset_load_typed_sized(
                loader, DM2_GDAT_CATEGORY_GRAPHICSSET,
                scene.map_graphics_style, DM2_GDAT_ENTRY_TYPE_PAL_IRGB,
                DM2_GDAT_GFXSET_FLOOR, &lighting_bank_size);
        }
        check(loader && scene.ready && lighting_bank &&
                  lighting_bank_size == 6u * 16u * 4u,
              "FM Towns floor owns a six-stripe 384-byte source palette");
        if (lighting_bank && lighting_bank_size == 6u * 16u * 4u) {
            for (int level = 0; level < 6; ++level) {
                int differs_from_first = 0;
                int stripe_ok = dm2_v1_asset_load_fmtowns_lighting_palette(
                    loader, DM2_GDAT_CATEGORY_GRAPHICSSET,
                    scene.map_graphics_style, DM2_GDAT_GFXSET_FLOOR,
                    level, &stripes[level]);
                for (int color = 0; stripe_ok && color < 16; ++color) {
                    const uint8_t *source = lighting_bank +
                        (size_t)level * 64u + (size_t)color * 4u;
                    for (int channel = 0; channel < 3; ++channel) {
                        if (stripes[level].rgb6[color][channel] !=
                            (uint8_t)(source[channel + 1] >> 2u))
                            stripe_ok = 0;
                        if (stripes[level].rgb6[color][channel] !=
                            stripes[0].rgb6[color][channel])
                            differs_from_first = 1;
                    }
                }
                check(stripe_ok && stripes[level].hash != 0u,
                      "each Towns light stripe matches its original PAL_IRGB row");
                if (level > 0 && differs_from_first) stripes_distinct = 1;
            }
        }
        check(stripes_distinct,
              "original Towns source contains distinguishable dungeon light stripes");
        check(loader && scene.ready &&
                  dm2_v1_runtime_last_m11_frame_receipt(&frame_receipt) &&
                  frame_receipt.valid &&
                  frame_receipt.c_light_receipt_hash != 0u &&
                  frame_receipt.c_light_level <= 5u &&
                  dm2_v1_asset_load_fmtowns_lighting_palette(
                      loader, DM2_GDAT_CATEGORY_GRAPHICSSET,
                      scene.map_graphics_style, DM2_GDAT_GFXSET_FLOOR,
                      frame_receipt.c_light_level, &expected_palette) &&
                  expected_palette.hash != 0u &&
                  /* Colours 16-31 carry the interface palette beside the
                   * scene's 16 (m11_game_view.c, "The interface keeps its
                   * own 16 colours beside the scene's", dd17b1748a). */
                  dm2_v1_boot_interface_palette(
                      (DM2_V1_BootProfile *)view.dm2BootProfile,
                      &interface_palette) &&
                  (memcpy(expected_palette.rgb6[16], interface_palette.rgb6[0],
                          16u * sizeof(expected_palette.rgb6[0])), 1) &&
                  M11_Render_CopyIndexedPaletteRgb6(presented_palette) == 1 &&
                  memcmp(presented_palette, expected_palette.rgb6,
                         sizeof(expected_palette.rgb6)) == 0,
              "FM Towns M11 presents the exact GRAPHICSSET stripe selected by c_light");
        {
            DM2_V1_ViewportM11FrameReceipt live_receipt;
            DM2_V1_BootExpandedRectReceipt backdrop_rect;
            DM2_ImageFormat backdrop_format = DM2_IMG_FMT_UNKNOWN;
            int backdrop_width = 0;
            int backdrop_height = 0;
            uint8_t *backdrop_pixels = NULL;
            size_t right_panel_pixels = 0u;
            size_t squad_icon_pixels = 0u;
            size_t backdrop_matches = 0u;
            size_t backdrop_source_black = 0u;
            size_t backdrop_sample_count = 0u;
            memset(&live_receipt, 0, sizeof(live_receipt));
            memset(&backdrop_rect, 0, sizeof(backdrop_rect));
            int live_ok = dm2_v1_runtime_last_m11_frame_receipt(&live_receipt);
            for (int py = 0; py < M11_FB_HEIGHT; ++py) {
                for (int px = 224; px < M11_FB_WIDTH; ++px) {
                    if (framebuffer[py * M11_FB_WIDTH + px] != 0u)
                        ++right_panel_pixels;
                    if (px >= 229 && px < 253 && py >= 62 && py < 81 &&
                        framebuffer[py * M11_FB_WIDTH + px] != 0u)
                        ++squad_icon_pixels;
                }
            }
            if (loader && scene.ready &&
                dm2_v1_boot_query_expanded_rect_receipt(
                    (DM2_V1_BootProfile *)view.dm2BootProfile, 47u,
                    &backdrop_rect) && backdrop_rect.valid &&
                backdrop_rect.rect.x >= 0 && backdrop_rect.rect.y >= 0) {
                backdrop_pixels = dm2_v1_asset_load_image_field(
                    loader, DM2_GDAT_CATEGORY_GRAPHICSSET,
                    scene.map_graphics_style, 0xf5, &backdrop_width,
                    &backdrop_height, &backdrop_format);
            }
            if (backdrop_pixels && backdrop_format == DM2_IMG_FMT_U4 &&
                backdrop_width == backdrop_rect.rect.w &&
                backdrop_height == backdrop_rect.rect.h &&
                backdrop_rect.rect.x + backdrop_width <= M11_FB_WIDTH &&
                backdrop_rect.rect.y + backdrop_height <= M11_FB_HEIGHT) {
                backdrop_sample_count =
                    (size_t)backdrop_width * (size_t)backdrop_height;
                for (int py = 0; py < backdrop_height; ++py) {
                    for (int px = 0; px < backdrop_width; ++px) {
                        uint8_t source =
                            backdrop_pixels[py * backdrop_width + px];
                        uint8_t presented = framebuffer[
                            (backdrop_rect.rect.y + py) * M11_FB_WIDTH +
                            backdrop_rect.rect.x + px];
                        if (source == 0u) ++backdrop_source_black;
                        if (source == presented) ++backdrop_matches;
                    }
                }
                printf("DM2 FM Towns authentic F5 backdrop: rect47=%d,%d,%d,%d "
                       "image=%dx%d palette-index-0=%zu/%zu exact-pixels=%zu/%zu\n",
                       backdrop_rect.rect.x, backdrop_rect.rect.y,
                       backdrop_rect.rect.w, backdrop_rect.rect.h,
                       backdrop_width, backdrop_height, backdrop_source_black,
                       backdrop_sample_count, backdrop_matches,
                       backdrop_sample_count);
            }
            check(live_ok && live_receipt.valid &&
                      dm2_v1_runtime_get_active_champion_index() == -1 &&
                      live_receipt.hud_material_plan_required &&
                      live_receipt.hud_material_plan_command_count == 11 &&
                      live_receipt.hud_material_plan_consumed &&
                      live_receipt.hud_material_plan_hash != 0u &&
                      backdrop_sample_count > 0u &&
                      backdrop_matches == backdrop_sample_count &&
                      right_panel_pixels > 1000u && squad_icon_pixels > 0u &&
                      dm2_v1_runtime_last_asset_hud_portrait_count() > 0 &&
                      dm2_v1_runtime_last_fallback_hud_portrait_count() == 0,
                  "FM Towns post-confirm M11 frame presents the authentic F5 backdrop and squad icons");
            dm2_v1_asset_free_pixels(backdrop_pixels);
        }
    }
    {
        DM2_V1_BootProfile *profile =
            (DM2_V1_BootProfile *)view.dm2BootProfile;
        DM2_V1_GameState *game = profile
            ? (DM2_V1_GameState *)profile->dm2_state : NULL;
        DM2_V1_ViewportM11FrameReceipt light_frame;
        DM2_V1_BootRuntimeRenderReceipt render;
        DM2_V1_CLightMapDescriptorReceipt map_light;
        int saved_level = game ? game->current_level : -1;
        int saved_x = game ? game->party_x : -1;
        int saved_y = game ? game->party_y : -1;
        int saved_dir = game ? game->party_dir : -1;
        const DM2_V1_DungeonData *dungeon = profile
            ? (const DM2_V1_DungeonData *)profile->dungeon_data : NULL;
        int map_receipt;
        int frame_ok = 0;
        memset(&map_light, 0, sizeof(map_light));
        memset(&light_frame, 0, sizeof(light_frame));
        memset(&render, 0, sizeof(render));
        map_receipt = dungeon &&
            dm2_v1_dungeon_c_light_map_descriptor_receipt(
                dungeon, 3, &map_light) && map_light.valid &&
            map_light.dynamic_light;
        if (map_receipt && profile && game) {
            /* HME-242 map 3 (8,4) is a source-valid dynamic-light floor,
             * outside the old four-coordinate FM Towns admission list. */
            dm2_v1_runtime_set_position(3, 8, 4, 0);
            memset(framebuffer, 0, sizeof(framebuffer));
            frame_ok = dm2_v1_boot_runtime_render_frame(
                profile, framebuffer, M11_FB_WIDTH, M11_FB_WIDTH,
                M11_FB_HEIGHT, NULL, NULL, &render) &&
                render.v1_succeeded &&
                dm2_v1_runtime_last_m11_frame_receipt(&light_frame) &&
                light_frame.valid && light_frame.c_light_receipt_hash != 0u;
            dm2_v1_runtime_set_position(saved_level, saved_x, saved_y,
                                        saved_dir);
        }
        check(map_receipt && frame_ok,
              "FM Towns computes complete source c_light on dynamic map 3 (8,4), outside the previous start-coordinate gate");
    }
    check(M11_GameView_HandleInput(&view, M12_MENU_INPUT_TURN_RIGHT) ==
              M11_GAME_INPUT_REDRAW,
          "FM Towns active session turns right");
    /* A command after a turn waits for the move timer to run out. */
    for (step = 0; step < 4; ++step)
        (void)M11_GameView_AdvanceIdleTick(&view);
    check(M11_GameView_HandleInput(&view, M12_MENU_INPUT_UP) ==
              M11_GAME_INPUT_REDRAW,
          "FM Towns active session accepts the step forward");
    for (step = 0; step < 4; ++step)
        (void)M11_GameView_AdvanceIdleTick(&view);
    check(dm2_v1_runtime_get_party_x() == 2 &&
              dm2_v1_runtime_get_party_y() == 8 &&
              dm2_v1_runtime_get_party_dir() == 1,
          "FM Towns active session turns and moves to the next source tile");
    check(M11_GameView_HandleInput(
              &view, M12_MENU_INPUT_INVENTORY_TOGGLE) ==
              M11_GAME_INPUT_REDRAW && view.inventoryPanelActive == 1,
          "FM Towns opens inventory only through the authenticated CHARSHEET frame");
    memset(framebuffer, 0, sizeof(framebuffer));
    M11_GameView_Draw(&view, framebuffer, M11_FB_WIDTH, M11_FB_HEIGHT);
    {
        size_t panel_pixels = 0u;
        size_t pixel_index;
        for (pixel_index = 0u; pixel_index < sizeof(framebuffer); ++pixel_index)
            if (framebuffer[pixel_index] != 0u) ++panel_pixels;
        check(panel_pixels > 0u,
              "FM Towns inventory draw consumes original CHARSHEET pixels");
    }
    check(M11_GameView_HandleInput(
              &view, M12_MENU_INPUT_BACK) == M11_GAME_INPUT_REDRAW &&
              view.inventoryPanelActive == 0,
          "FM Towns inventory closes through the source panel boundary");
    check(view.dm2State.level_loaded &&
              ((DM2_V1_BootProfile *)view.dm2BootProfile)
                  ->source_game_load_session_ready,
          "FM Towns active session keeps the source render owner bound to M11");
    cycle_result = M11_GameView_HandleInput(
        &view, M12_MENU_INPUT_CYCLE_CHAMPION);
    check(cycle_result == M11_GAME_INPUT_REDRAW ||
              cycle_result == M11_GAME_INPUT_IGNORED,
          "FM Towns champion cycling remains on the source selection boundary");
    check(dm2_v1_runtime_activate_action_hand(0, 0) == 1,
          "FM Towns selects the first retained champion's authentic action hand");
    check(dm2_v1_runtime_activate_action_hand(0, 1) == 1,
          "FM Towns retains the first champion's second authentic hand");
    check(dm2_v1_runtime_get_active_champion_index() == 0,
          "FM Towns reads the source party.curacthero for inventory ownership");
    {
        DM2_V1_RuntimeSourceHeroStateReceipt hero_state;
        memset(&hero_state, 0, sizeof(hero_state));
        check(dm2_v1_runtime_get_source_hero_state(0, &hero_state) &&
                  hero_state.hero_type >= 0 && hero_state.hero_type <= 15,
              "FM Towns source party retains the selected original HeroType");
    }
    memset(&hud_render_receipt, 0, sizeof(hud_render_receipt));
    memset(framebuffer, 0, sizeof(framebuffer));
    check(dm2_v1_boot_runtime_render_frame(
              (DM2_V1_BootProfile *)view.dm2BootProfile, framebuffer,
              M11_FB_WIDTH, M11_FB_WIDTH, M11_FB_HEIGHT, NULL, NULL,
              &hud_render_receipt) &&
              hud_render_receipt.v1_succeeded &&
              hud_render_receipt.runtime_m11_frame_hud_material_plan_required &&
              hud_render_receipt.runtime_m11_frame_hud_material_plan_command_count >= 4 &&
              hud_render_receipt.runtime_m11_frame_hud_material_plan_consumed &&
              hud_render_receipt.runtime_render_no_core_fallbacks &&
              dm2_v1_runtime_last_asset_hud_portrait_count() > 0 &&
              dm2_v1_runtime_last_fallback_hud_portrait_count() == 0 &&
              hud_render_receipt.runtime_render_blocked_material_draw_count == 0,
          "FM Towns keeps the source HeroType portrait and squad HUD after selecting an active champion");
    {
        int source_slot = -1;
        uint32_t source_object = 0u;
        int candidate_slot;
        for (candidate_slot = 0; candidate_slot < 30; ++candidate_slot) {
            uint32_t object = dm2_v1_runtime_get_champion_inventory_object(
                0u, (uint8_t)candidate_slot);
            if (object != 0u && object != 0xffffu) {
                source_slot = candidate_slot;
                source_object = object;
                break;
            }
        }
        /* STARTEND's mandatory first hero is data-owned.  This authentic
         * retail selection has an empty item chain; require no fabricated
         * backpack just to exercise a host-side swap.  When another real
         * selection supplies a link, retain the round-trip coverage below. */
        if (source_slot >= 0) {
            populated_source_slot = source_slot;
            populated_source_object = source_object;
            memset(&inventory_receipt, 0, sizeof(inventory_receipt));
            {
                int swap_ok = dm2_v1_boot_runtime_swap_inventory_slot(
                      (DM2_V1_BootProfile *)view.dm2BootProfile,
                      0, source_slot, &inventory_receipt);
            check(
                      swap_ok == 1 &&
                      inventory_receipt.slot_object_before == source_object &&
                      inventory_receipt.leader_hand_before == 0xffffu &&
                      inventory_receipt.slot_object_after == 0u &&
                      inventory_receipt.leader_hand_after == source_object,
                  "FM Towns inventory swap transfers the authenticated DB link to the source leader hand");
            }
            memset(&inventory_receipt, 0, sizeof(inventory_receipt));
            check(dm2_v1_boot_runtime_swap_inventory_slot(
                      (DM2_V1_BootProfile *)view.dm2BootProfile,
                      0, source_slot, &inventory_receipt) == 1 &&
                      inventory_receipt.slot_object_before == 0u &&
                      inventory_receipt.leader_hand_before == source_object &&
                      inventory_receipt.slot_object_after == source_object &&
                      inventory_receipt.leader_hand_after == 0u,
                  "FM Towns inventory swap returns the same authenticated DB link without a host cache");
        }
    }
    memset(&input_owner, 0, sizeof(input_owner));
    check(dm2_v1_dungeon_input_owner_init_fmtowns(
              &input_owner, (DM2_V1_BootProfile *)view.dm2BootProfile),
          "FM Towns binds the native dungeon input owner");
    {
        int slot;
        for (slot = 0; slot < 6; ++slot) {
            const uint16_t event_index = (uint16_t)(228 + slot);
            const uint16_t rect_id = (uint16_t)(0x00ddu + slot);
            unsigned int candidate_index;
            int candidate_found = 0;
            for (candidate_index = 0u;
                 candidate_index <
                    dm2_v1_dungeon_input_owner_fmtowns_candidate_count(
                        &input_owner);
                 ++candidate_index) {
                DM2_V1_FmtownsMouseInputCandidate candidate;
                DM2_V1_FmtownsUiRouteReceipt route;
                DM2_V1_BootExpandedRectReceipt rect;
                if (!dm2_v1_dungeon_input_owner_fmtowns_candidate(
                        &input_owner, candidate_index, &candidate) ||
                    candidate.event_index != event_index ||
                    candidate.rect_id != rect_id) continue;
                candidate_found = 1;
                check(dm2_v1_dungeon_input_owner_fmtowns_candidate_native_rect(
                          &input_owner, candidate_index, &rect) && rect.valid &&
                          rect.rect.w > 0 && rect.rect.h > 0,
                      "FM Towns moneybox event retains its authenticated RAW4 rect");
                if (!rect.valid || rect.rect.w <= 0 || rect.rect.h <= 0) break;
                {
                    int found_route = 0;
                    int screen_y;
                    int min_y = rect.rect.y;
                    int max_y = rect.rect.y + rect.rect.h - 1;
                    for (screen_y = min_y; screen_y <= max_y && !found_route;
                         ++screen_y) {
                        int screen_x;
                        int min_x = rect.rect.x;
                        int max_x = rect.rect.x + rect.rect.w - 1;
                        for (screen_x = min_x;
                             screen_x <= max_x && !found_route; ++screen_x) {
                            memset(&route, 0, sizeof(route));
                            if (dm2_v1_dungeon_input_owner_fmtowns_route_context(
                                    &input_owner,
                                    DM2_V1_FMTOWNS_UI_INVENTORY,
                                    (int16_t)screen_x, (int16_t)screen_y,
                                    DM1_V1_MOUSE_MASK_LEFT_PC34, &route) &&
                                route.accepted &&
                                route.candidate.event_index == event_index &&
                                route.candidate.rect_id == rect_id &&
                                route.native_rect.rect.x == rect.rect.x &&
                                route.native_rect.rect.y == rect.rect.y) {
                                found_route = 1;
                            }
                        }
                    }
                    check(found_route,
                          "FM Towns moneybox click resolves through its source inventory context");
                }
                break;
            }
            check(candidate_found,
                  "FM Towns SKULL.EXP contains the authentic moneybox event/rect pair");
        }
    }
    {
        int exercised_m11_inventory_pointer = 0;
        int exercised_m11_inventory_eye = 0;
        int found_m11_inventory_eye_source = 0;
        int eye_native_geometry_available = 0;
        unsigned int candidate_index;
        check(M11_GameView_HandleInput(
                  &view, M12_MENU_INPUT_INVENTORY_TOGGLE) ==
                  M11_GAME_INPUT_REDRAW && view.inventoryPanelActive,
              "FM Towns reopens the source inventory before pointer routing");
        for (candidate_index = 0u;
             candidate_index < dm2_v1_dungeon_input_owner_fmtowns_candidate_count(
                                   &input_owner) && !exercised_m11_inventory_eye;
             ++candidate_index) {
            DM2_V1_FmtownsMouseInputCandidate candidate;
            DM2_V1_BootExpandedRectReceipt native_rect;
            unsigned int context_count;
            unsigned int context_ordinal;
            if (!dm2_v1_dungeon_input_owner_fmtowns_candidate(
                    &input_owner, candidate_index, &candidate) ||
                !(candidate.button_mask & 0x0002u))
                continue;
            (void)dm2_v1_dungeon_input_owner_fmtowns_candidate_native_rect(
                &input_owner, candidate_index, &native_rect);
            context_count =
                dm2_v1_dungeon_input_owner_fmtowns_candidate_context_count(
                    &input_owner, candidate_index);
            for (context_ordinal = 0u;
                 context_ordinal < context_count &&
                 !exercised_m11_inventory_eye;
                 ++context_ordinal) {
                Dm2TouchClickZonePc34Compat context;
                memset(&context, 0, sizeof(context));
                if (!dm2_v1_dungeon_input_owner_fmtowns_candidate_context_at(
                        &input_owner, candidate_index, context_ordinal,
                        &context) ||
                    (context.view != DM2_TOUCH_CLICK_VIEW_INVENTORY_PC34_COMPAT &&
                     context.view != DM2_TOUCH_CLICK_VIEW_CHAMPION_PC34_COMPAT) ||
                    !context.groupName ||
                    strcmp(context.groupName, "inventory.eye") != 0)
                    continue;
                found_m11_inventory_eye_source = 1;
                if (native_rect.valid) {
                    eye_native_geometry_available = 1;
                    check(M11_GameView_HandlePointerButton(
                              &view, native_rect.rect.x,
                              native_rect.rect.y,
                              DM1_V1_MOUSE_MASK_LEFT_PC34) ==
                              M11_GAME_INPUT_REDRAW,
                          "FM Towns M11 dispatches the authenticated eye event");
                    check(dm2_v1_runtime_get_inventory_eye_champion_index() >= 0 &&
                              view.dm2State.inventoryEyeChampionIndex >= 0,
                          "FM Towns eye event commits source v1e0976 selection");
                    exercised_m11_inventory_eye = 1;
                }
            }
        }
        check(found_m11_inventory_eye_source,
              "FM Towns retains the source inventory eye context");
        check(!eye_native_geometry_available || exercised_m11_inventory_eye,
              "FM Towns M11 only dispatches the eye event with native RAW4 geometry");
        for (candidate_index = 0u;
             candidate_index < dm2_v1_dungeon_input_owner_fmtowns_candidate_count(
                                   &input_owner) && !exercised_m11_inventory_pointer;
             ++candidate_index) {
            DM2_V1_FmtownsMouseInputCandidate candidate;
            DM2_V1_BootExpandedRectReceipt native_rect;
            unsigned int context_count;
            unsigned int context_ordinal;
            if (!dm2_v1_dungeon_input_owner_fmtowns_candidate(
                    &input_owner, candidate_index, &candidate) ||
                !(candidate.button_mask & 0x0003u) ||
                !dm2_v1_dungeon_input_owner_fmtowns_candidate_native_rect(
                    &input_owner, candidate_index, &native_rect) ||
                !native_rect.valid)
                continue;
            context_count =
                dm2_v1_dungeon_input_owner_fmtowns_candidate_context_count(
                    &input_owner, candidate_index);
            for (context_ordinal = 0u;
                 context_ordinal < context_count &&
                 !exercised_m11_inventory_pointer;
                 ++context_ordinal) {
                Dm2TouchClickZonePc34Compat context;
                int source_slot = -1;
                memset(&context, 0, sizeof(context));
                if (!dm2_v1_dungeon_input_owner_fmtowns_candidate_context_at(
                        &input_owner, candidate_index, context_ordinal,
                        &context) ||
                    context.view != DM2_TOUCH_CLICK_VIEW_INVENTORY_PC34_COMPAT)
                    continue;
                check(M11_GameView_HandlePointerButton(
                          &view, native_rect.rect.x,
                          native_rect.rect.y,
                          candidate.button_mask & 0x0003u) ==
                          M11_GAME_INPUT_REDRAW,
                      "FM Towns M11 pointer consumes an authenticated inventory context");
                if (dm2_v1_fmtowns_inventory_slot_for_context(
                        &context, &source_slot)) {
                    check(view.inventorySelectedSlot == source_slot,
                          "FM Towns M11 pointer retains the authenticated inventory slot");
                    if (source_slot == populated_source_slot) {
                        check(dm2_v1_runtime_get_champion_inventory_object(
                                  0u, (uint8_t)source_slot) == 0u &&
                                  dm2_v1_runtime_get_leader_hand_object() ==
                                      populated_source_object,
                              "FM Towns M11 inventory click commits the authenticated source item exchange");
                        memset(&inventory_receipt, 0,
                               sizeof(inventory_receipt));
                        check(dm2_v1_boot_runtime_swap_inventory_slot(
                                  (DM2_V1_BootProfile *)view.dm2BootProfile,
                                  0, source_slot, &inventory_receipt) == 1,
                              "FM Towns restores the source inventory after pointer transaction coverage");
                    }
                }
                exercised_m11_inventory_pointer = 1;
            }
        }
        check(exercised_m11_inventory_pointer,
              "FM Towns M11 exercises a real inventory pointer context");
        check(M11_GameView_HandleInput(
                  &view, M12_MENU_INPUT_BACK) == M11_GAME_INPUT_REDRAW &&
                  !view.inventoryPanelActive,
              "FM Towns M11 closes the source inventory after pointer routing");
    }
    check(((DM2_V1_BootProfile *)view.dm2BootProfile)
                  ->fmtowns_skull_mouse_input_table_hash == 0x1500c4c9u,
          "FM Towns retains the authenticated full SKULL.EXP MOUSE_INPUT table receipt");
    {
        unsigned int candidate_count =
            dm2_v1_dungeon_input_owner_fmtowns_candidate_count(&input_owner);
        unsigned int candidate_index;
        int found_rune_quit = 0;
        int found_action_1 = 0;
        int found_panel_close = 0;
        check(candidate_count == DM2_V1_FMTOWNS_MOUSE_INPUT_RECORD_COUNT,
              "FM Towns exposes all 264 authenticated MOUSE_INPUT records");
        for (candidate_index = 0u; candidate_index < candidate_count;
             ++candidate_index) {
            DM2_V1_FmtownsMouseInputCandidate candidate;
            memset(&candidate, 0, sizeof(candidate));
            check(dm2_v1_dungeon_input_owner_fmtowns_candidate(
                      &input_owner, candidate_index, &candidate),
                  "FM Towns returns each authenticated MOUSE_INPUT record");
            if (candidate.event_index == 112u &&
                candidate.rect_id == 0x003Bu &&
                candidate.button_mask == 0x8002u)
                found_rune_quit = 1;
            if (candidate.event_index == 113u &&
                candidate.rect_id == 0x003Fu &&
                candidate.button_mask == 0x2002u)
                found_action_1 = 1;
            if (candidate.event_index == 11u) found_panel_close = 1;
            if (candidate.source_record_index == 119u) {
                Dm2TouchClickZonePc34Compat context;
                memset(&context, 0, sizeof(context));
                check(dm2_v1_dungeon_input_owner_fmtowns_candidate_context(
                          &input_owner, candidate_index, &context) &&
                          context.view ==
                              DM2_TOUCH_CLICK_VIEW_DUNGEON_PC34_COMPAT &&
                          context.commandId == 113u &&
                          strcmp(context.groupName, "hand_panel.action_1") == 0,
                      "FM Towns action candidate retains its source panel context");
            }
        }
        check(found_rune_quit && found_action_1,
              "FM Towns retains the source rune-quit and action candidates");
        check(found_panel_close,
              "FM Towns retains the authenticated panel-close candidate");
        {
            unsigned int inventory_context_count = 0u;
            unsigned int inventory_native_gap_count = 0u;
            int exercised_inventory_route = 0;
            int equipment_slot_seen[11] = {0, 0, 0, 0, 0, 0,
                                           0, 0, 0, 0, 0};
            for (candidate_index = 0u; candidate_index < candidate_count;
                 ++candidate_index) {
                DM2_V1_FmtownsMouseInputCandidate candidate;
                Dm2TouchClickZonePc34Compat context;
                DM2_V1_BootExpandedRectReceipt native_rect;
                memset(&candidate, 0, sizeof(candidate));
                check(dm2_v1_dungeon_input_owner_fmtowns_candidate(
                          &input_owner, candidate_index, &candidate),
                      "FM Towns reads inventory candidate before routing it");
                unsigned int context_count =
                    dm2_v1_dungeon_input_owner_fmtowns_candidate_context_count(
                        &input_owner, candidate_index);
                unsigned int context_ordinal;
                int has_inventory_context = 0;
                for (context_ordinal = 0u; context_ordinal < context_count;
                     ++context_ordinal) {
                    memset(&context, 0, sizeof(context));
                    if (dm2_v1_dungeon_input_owner_fmtowns_candidate_context_at(
                            &input_owner, candidate_index, context_ordinal,
                            &context) &&
                        context.view == DM2_TOUCH_CLICK_VIEW_INVENTORY_PC34_COMPAT) {
                        has_inventory_context = 1;
                        if (context.groupName) {
                            int source_slot = -1;
                            if (dm2_v1_fmtowns_inventory_slot_for_context(
                                    &context, &source_slot) &&
                                source_slot >= 0 && source_slot < 11)
                                equipment_slot_seen[source_slot] = 1;
                        }
                    }
                }
                if (!has_inventory_context) continue;
                memset(&native_rect, 0, sizeof(native_rect));
                {
                    int native_ok =
                        dm2_v1_dungeon_input_owner_fmtowns_candidate_native_rect(
                            &input_owner, candidate_index, &native_rect) &&
                        native_rect.valid && native_rect.rect.w > 0 &&
                        native_rect.rect.h > 0;
                    if (!native_ok) {
                        check(candidate_index == 47u || candidate_index == 48u ||
                                  candidate_index == 49u ||
                                  (candidate_index >= 52u && candidate_index <= 83u) ||
                                  candidate_index == 99u || candidate_index == 110u,
                              "FM Towns native inventory gaps are limited to source records without Towns RAW4 geometry");
                        ++inventory_native_gap_count;
                    } else {
                        ++inventory_context_count;
                        if (!exercised_inventory_route) {
                            DM2_V1_FmtownsUiRouteReceipt route;
                            unsigned int source_button =
                                candidate.button_mask & 0x0003u;
                            int16_t source_x = (int16_t)(
                                native_rect.rect.x + native_rect.rect.w / 2);
                            int16_t source_y = (int16_t)(
                                native_rect.rect.y + native_rect.rect.h / 2);
                            int16_t screen_x = source_x;
                            int16_t screen_y = source_y;
                            memset(&route, 0, sizeof(route));
                            check(source_button != 0u &&
                                      dm2_v1_dungeon_input_owner_fmtowns_route_context(
                                          &input_owner,
                                          DM2_V1_FMTOWNS_UI_INVENTORY,
                                          screen_x, screen_y, source_button,
                                          &route) &&
                                      route.accepted &&
                                      route.context ==
                                          DM2_V1_FMTOWNS_UI_INVENTORY &&
                                      route.source_context.view ==
                                          DM2_TOUCH_CLICK_VIEW_INVENTORY_PC34_COMPAT &&
                                      route.native_rect.valid &&
                                      route.candidate.source_record_index ==
                                          candidate.source_record_index,
                                  "FM Towns inventory route uses authenticated native geometry and source context");
                            if (route.source_context.groupName &&
                                (strcmp(route.source_context.groupName,
                                        "inventory.hand_right") == 0 ||
                                 strcmp(route.source_context.groupName,
                                        "inventory.hand_left") == 0 ||
                                 strcmp(route.source_context.groupName,
                                        "inventory.head") == 0 ||
                                 strcmp(route.source_context.groupName,
                                        "inventory.body") == 0 ||
                                 strcmp(route.source_context.groupName,
                                        "inventory.legs") == 0 ||
                                 strcmp(route.source_context.groupName,
                                        "inventory.foot") == 0 ||
                                 strcmp(route.source_context.groupName,
                                        "inventory.neck") == 0)) {
                                int source_slot = -1;
                                check(dm2_v1_fmtowns_inventory_slot_for_context(
                                          &route.source_context, &source_slot) &&
                                          source_slot >= 0 && source_slot <= 5,
                                      "FM Towns equipment context retains the source inventory slot");
                            }
                            exercised_inventory_route = 1;
                        }
                    }
                }
            }
            check(inventory_context_count == 129u,
                  "FM Towns retains 129 source inventory contexts with native RAW4 geometry");
            check(inventory_native_gap_count == 37u,
                  "FM Towns keeps 37 inventory controls fail-closed without Towns RAW4 geometry");
            check(exercised_inventory_route,
                  "FM Towns exercises an authenticated inventory route against real RAW4 data");
            check(equipment_slot_seen[0] && equipment_slot_seen[1] &&
                      equipment_slot_seen[2] && equipment_slot_seen[3] &&
                      equipment_slot_seen[4] && equipment_slot_seen[5] &&
                      equipment_slot_seen[10],
                  "FM Towns authentic inventory contexts retain all seven source equipment slots");
        }
        {
            DM2_V1_BootProfile tampered_profile =
                *(DM2_V1_BootProfile *)view.dm2BootProfile;
            DM2_V1_DungeonInputOwner tampered_owner = input_owner;
            tampered_profile.fmtowns_skull_mouse_input_table[0] ^= 0x01u;
            tampered_owner.boot_profile = &tampered_profile;
            check(dm2_v1_dungeon_input_owner_fmtowns_candidate_count(
                      &tampered_owner) == 0u,
                  "FM Towns candidate receipt rejects mutated table bytes");
        }
    }
    {
        DM2_V1_BootProfile rejected_profile =
            *(DM2_V1_BootProfile *)view.dm2BootProfile;
        snprintf(rejected_profile.fmtowns_skull_md5,
                 sizeof(rejected_profile.fmtowns_skull_md5), "%s",
                 "00000000000000000000000000000000");
        memset(&input_owner, 0, sizeof(input_owner));
        check(!dm2_v1_dungeon_input_owner_init_fmtowns(
                  &input_owner, &rejected_profile),
              "FM Towns input owner rejects a non-authentic SKULL.EXP identity");
        check(dm2_v1_dungeon_input_owner_init_fmtowns(
                  &input_owner, (DM2_V1_BootProfile *)view.dm2BootProfile),
              "FM Towns input owner rebinds the authentic SKULL.EXP identity");
    }
    memset(&action_rect, 0, sizeof(action_rect));
    check(dm2_v1_boot_query_expanded_rect_receipt(
              (DM2_V1_BootProfile *)view.dm2BootProfile, 0x004Du,
              &action_rect) && action_rect.valid && action_rect.rect.w > 0 &&
              action_rect.rect.h > 0,
          "FM Towns exposes the champion-1 action-hand RAW4 rectangle at its party-relative slot");
    if (action_rect.valid) {
        DM2_V1_RuntimeSourceHeroStateReceipt action_hero;
        M11_GameInputResult action_result;
        memset(&action_hero, 0, sizeof(action_hero));
        (void)dm2_v1_runtime_get_source_hero_state(0u, &action_hero);
        memset(&input_receipt, 0, sizeof(input_receipt));
        {
            int route_ok = dm2_v1_dungeon_input_owner_route(
                  &input_owner, action_rect.rect.x,
                  action_rect.rect.y, DM1_V1_MOUSE_MASK_LEFT_PC34,
                  NULL, NULL, &input_receipt);
            check(route_ok && input_receipt.accepted &&
                  input_receipt.event_index == 122u,
                  "FM Towns native action-hand rect resolves to event 122 for party-relative slot 3");
        }
        action_result = M11_GameView_HandlePointerButton(
            &view, action_rect.rect.x + action_rect.rect.w / 2,
            action_rect.rect.y + action_rect.rect.h / 2,
            DM1_V1_MOUSE_MASK_LEFT_PC34);
        if (action_result != M11_GAME_INPUT_REDRAW) {
            fprintf(stderr, "DM2 FM Towns action-hand click: result=%d rect="
                    "%d,%d,%d,%d party-direction=%d hero={hp:%d "
                    "position:%d} active=%d\n",
                    (int)action_result, action_rect.rect.x,
                    action_rect.rect.y, action_rect.rect.w,
                    action_rect.rect.h, dm2_v1_runtime_get_party_dir(),
                    action_hero.cur_hp, action_hero.party_position,
                    dm2_v1_runtime_get_active_champion_index());
        }
        check(action_result == M11_GAME_INPUT_REDRAW,
              "FM Towns native action-hand click reaches the source event route");
    }
    memset(&command_rect, 0, sizeof(command_rect));
    check(dm2_v1_boot_query_expanded_rect_receipt(
              (DM2_V1_BootProfile *)view.dm2BootProfile, 0x003Fu,
              &command_rect) && command_rect.valid && command_rect.rect.w > 0 &&
              command_rect.rect.h > 0,
          "FM Towns exposes the source first action-panel command rectangle");
    if (command_rect.valid) {
        memset(&input_receipt, 0, sizeof(input_receipt));
        check(dm2_v1_dungeon_input_owner_route(
                  &input_owner, command_rect.rect.x,
                  command_rect.rect.y, DM1_V1_MOUSE_MASK_LEFT_PC34,
                  NULL, NULL, &input_receipt) && input_receipt.accepted &&
              input_receipt.event_index == 113u,
              "FM Towns action-panel rectangle resolves to source event 113");
    }
    {
        size_t route_index;
        for (route_index = 0u;
             route_index < sizeof(source_pointer_routes) /
                                sizeof(source_pointer_routes[0]);
             ++route_index) {
            DM2_V1_BootExpandedRectReceipt source_rect;
            memset(&source_rect, 0, sizeof(source_rect));
            check(dm2_v1_boot_query_expanded_rect_receipt(
                      (DM2_V1_BootProfile *)view.dm2BootProfile,
                      source_pointer_routes[route_index].rect_id,
                      &source_rect) && source_rect.valid &&
                      source_rect.rect.w > 0 && source_rect.rect.h > 0,
                  "FM Towns exposes every admitted action/hand source rectangle");
            if (!source_rect.valid) continue;
            memset(&input_receipt, 0, sizeof(input_receipt));
            check(dm2_v1_dungeon_input_owner_route(
                  &input_owner,
                  (int16_t)(source_rect.rect.x + source_rect.rect.w / 2),
                      (int16_t)(source_rect.rect.y + source_rect.rect.h / 2),
                      DM1_V1_MOUSE_MASK_LEFT_PC34,
                      NULL, NULL, &input_receipt) && input_receipt.accepted &&
                      input_receipt.event_index ==
                          source_pointer_routes[route_index].event_index,
                  "FM Towns action/hand rectangle preserves its source event");
        }
    }
    memset(&viewport_rect, 0, sizeof(viewport_rect));
    check(dm2_v1_boot_query_expanded_rect_receipt(
              (DM2_V1_BootProfile *)view.dm2BootProfile, 0x0007u,
              &viewport_rect) && viewport_rect.valid && viewport_rect.rect.w > 0 &&
              viewport_rect.rect.h > 0,
          "FM Towns exposes the source viewport RAW4 rectangle");
    if (viewport_rect.valid) {
        memset(&input_receipt, 0, sizeof(input_receipt));
        check(dm2_v1_dungeon_input_owner_route(
                  &input_owner, viewport_rect.rect.x + 1,
                  viewport_rect.rect.y + 1, DM1_V1_MOUSE_MASK_LEFT_PC34,
                  NULL, NULL, &input_receipt) && input_receipt.accepted &&
              input_receipt.event_index == 80u,
              "FM Towns viewport rectangle resolves to source event 0x50");
    }
    {
        DM2_V1_BootRuntimeRenderReceipt render;
        size_t high_physical_indices = 0u;
        const DM2_V1_BootProfile *profile =
            (const DM2_V1_BootProfile *)view.dm2BootProfile;
        const DM2_V1_DungeonData *dungeon = profile ?
            (const DM2_V1_DungeonData *)profile->dungeon_data : NULL;
        const DM2_V1_AssetLoader *graphics =
            dm2_v1_boot_asset_loader(profile);
        int style = dungeon ?
            dm2_v1_dungeon_get_map_graphics_style(dungeon, 3) : -1;
        uint16_t highest = 0u;
        uint16_t rain = 0xffffu;
        check(style >= 0 && graphics &&
                  !dm2_v1_query_gdat_entry_data_index(
                      graphics, 8, style, 11, 0x67, &rain) &&
                  dm2_v1_query_gdat_entry_data_index(
                      graphics, 8, style, 11, 0x68, &highest) &&
                  highest == 1u,
              "FM Towns map 3 uses absent type-11 rain word as source zero");
        memset(&render, 0, sizeof(render));
        memset(framebuffer, 0, sizeof(framebuffer));
        (void)dm2_v1_boot_runtime_render_frame(
            (DM2_V1_BootProfile *)view.dm2BootProfile, framebuffer,
            M11_FB_WIDTH, M11_FB_WIDTH, M11_FB_HEIGHT, NULL, NULL, &render);
        for (size_t pixel_index = 0u;
             pixel_index < sizeof(framebuffer); ++pixel_index) {
            if (framebuffer[pixel_index] > 15u) ++high_physical_indices;
        }
        check(render.render_result == 0 && render.v1_succeeded &&
                  render.runtime_m11_frame_receipt_consumed,
              "FM Towns active session produces an admitted source viewport frame");
        {
            /* HME-242 is a physical 16-colour IMG2/IMG6 route.  Its C4
             * payload tail is not a PC IMG3 local palette; accepting it as
             * one used to write arbitrary 8-bit values into the M11 surface
             * and render the authentic dungeon almost black. */
            check(high_physical_indices == 0u,
                  "FM Towns IMG2/IMG6 frame keeps every physical pixel in 0..15");
        }
        {
            const DM2_V1_BootProfile *profile =
                (const DM2_V1_BootProfile *)view.dm2BootProfile;
            DM2_V1_HudPartyState live_party;
            DM2_V1_InterfaceHudLayout source_layout;
            DM2_V1_InterfacePalette source_palette;
            int have_live_state = dm2_v1_runtime_last_hud_party_state(
                &live_party);
            int have_layout = dm2_v1_boot_interface_hud_layout(
                (DM2_V1_BootProfile *)profile, &source_layout);
            int have_palette = dm2_v1_boot_interface_palette(
                (DM2_V1_BootProfile *)profile, &source_palette);
            int authentic_bars_visible = have_live_state && have_layout &&
                have_palette && live_party.champion_count > 0;

            if (authentic_bars_visible) {
                for (int slot = 0; slot < live_party.champion_count; ++slot) {
                    const DM2_V1_HudChampionState *hero =
                        &live_party.champions[slot];
                    if (!hero->occupied) continue;
                    if (!hero->state_source_bound ||
                        !hero->stat_bar_color_source_bound ||
                        hero->stat_bar_color >= 16u ||
                        source_layout.status_valid_mask[slot] != 0x07u) {
                        authentic_bars_visible = 0;
                        break;
                    }
                    for (int stat = 0; stat < 3; ++stat) {
                        const DM2_V1_InterfaceRect *source_bar =
                            &source_layout.status[slot][stat];
                        DM2_V1_InterfaceRect full, fill;
                        unsigned scale = hero->stat_scale[stat];
                        int height = (int)((unsigned)source_bar->h * scale / 10000u);
                        uint16_t rect_id = (uint16_t)(193 + slot + stat * 4);
                        memset(&fill, 0, sizeof(fill));
                        /* SCALE_RECT uses the source anchor and a 10000-unit
                         * scale. The full bar's top pixel can be black. */
                        if (!hero->stat_scale_source_bound || scale > 10000u ||
                            !dm2_v1_boot_query_blit_rect_for_dimensions(
                                profile, rect_id, source_bar->w, source_bar->h, &full) ||
                            (scale && !dm2_v1_boot_query_blit_rect_for_dimensions(
                                profile, rect_id, source_bar->w,
                                height ? height : 1, &fill)) ||
                            full.x < 0 || full.y < 0 ||
                            full.x + full.w > M11_FB_WIDTH ||
                            full.y + full.h > M11_FB_HEIGHT) {
                            authentic_bars_visible = 0;
                            break;
                        }
                        for (int by = full.y; by < full.y + full.h; ++by) {
                            for (int bx = full.x; bx < full.x + full.w; ++bx) {
                                int filled = scale && bx >= fill.x &&
                                    bx < fill.x + fill.w && by >= fill.y &&
                                    by < fill.y + fill.h;
                                uint8_t expected = source_palette.palette16[
                                    filled ? hero->stat_bar_color : 0];
                                if (framebuffer[by * M11_FB_WIDTH + bx] != expected)
                                    authentic_bars_visible = 0;
                            }
                        }
                    }
                }
            }
            check(authentic_bars_visible,
                  "FM Towns live champion vitals paint all three source-positioned bars from authenticated state and palette");
        }
        {
            const DM2_V1_BootProfile *profile =
                (const DM2_V1_BootProfile *)view.dm2BootProfile;
            DM2_V1_HudPartyState squad;
            memset(&squad, 0, sizeof(squad));
            squad.champion_count = 1;
            squad.leader_index = 0;
            squad.towns_squad_route_valid = 1;
            squad.dos_drag_position_source_bound = 1;
            squad.towns_savegames1_b02_source_bound = 1;
            squad.towns_status_hero_source_bound = 1;
            squad.towns_status_hero_index = -1;
            squad.towns_party_direction = 0;
            squad.champions[0].occupied = 1;
            memcpy(squad.champions[0].name, "ALEX", 5u);
            squad.champions[0].leader = 1;
            squad.champions[0].towns_party_position_source_bound = 1;
            squad.champions[0].towns_current_hp_source_bound = 1;
            squad.champions[0].towns_current_hp = 10;
            squad.champions[0].towns_spell_cooldown_source_bound = 1;
            squad.champions[0].towns_absdir_source_bound = 1;
            squad.champions[0].towns_ench_aura_source_bound = 1;
            {
                /* SKULL.EXP 0x3a004 fills the icon with the champion's color
                 * (table at 0x4570) and lays the one sheet over it. */
                static const uint8_t colors[4] = { 7u, 11u, 8u, 14u };
                const DM2_V1_AssetLoader *loader =
                    dm2_v1_boot_asset_loader(profile);
                int colored = 1;
                for (int hero = 0; hero < 4; ++hero) {
                    uint8_t icon[3] = { 2u, 12u, 5u };
                    dm2_v1_asset_color_squad_figure(loader, hero, icon, 3u);
                    colored &= dm2_v1_asset_squad_figure_field(loader, hero) == 0 &&
                        icon[0] == colors[hero] && icon[1] == 12u && icon[2] == 5u;
                }
                check(colored, "FM Towns draws all four champions from one sheet, each in his own color");
            }
            for (int relative = 0; relative < 4; ++relative) {
                DM2_V1_GdatHudM11CommandPlan plan;
                DM2_V1_InterfaceRect spell_rect;
                DM2_V1_InterfaceRect status_rect;
                DM2_V1_InterfaceRect figure_rect;
                int status_field = relative <= 1 ? 11 : 13;
                check(dm2_v1_boot_query_blit_rect_for_dimensions(
                          profile, (uint16_t)(0x57 + relative),
                          18, 13, &spell_rect) &&
                      dm2_v1_boot_query_blit_rect_for_dimensions(
                          profile, (uint16_t)(0x53 + relative), 17, 17,
                          &figure_rect) &&
                      dm2_v1_boot_query_blit_rect_for_dimensions(
                          profile, (uint16_t)(0x53 + relative), 19, 19,
                          &status_rect),
                      "FM Towns source icon crop queries cover each relative party position");
                squad.champions[0].towns_party_position = (uint8_t)relative;
                squad.champions[0].towns_absdir = (uint8_t)relative;
                memset(&plan, 0, sizeof(plan));
                check(dm2_v1_boot_gdat_hud_m11_command_plan(
                          (DM2_V1_BootProfile *)profile, &squad, &plan) &&
                      plan.command_count == 11 &&
                      plan.commands[0].kind ==
                          DM2_V1_GDAT_HUD_M11_COMMAND_FMTOWNS_SQUAD_FILL &&
                      plan.commands[0].destination_rect_id ==
                          (uint16_t)(0x4f + relative) &&
                      plan.commands[0].destination.x ==
                          ((relative == 0 || relative == 3) ? 229 : 296) &&
                      plan.commands[0].destination.y ==
                          (relative < 2 ? 62 : 86) &&
                      plan.commands[3].kind ==
                          DM2_V1_GDAT_HUD_M11_COMMAND_FMTOWNS_SQUAD_FIGURE &&
                      plan.commands[3].gdat_category ==
                          DM2_GDAT_CATEGORY_INTERFACE_GENERAL &&
                      plan.commands[3].gdat_index == 6 &&
                      plan.commands[3].gdat_field == 0 &&
                      plan.commands[3].width == 17 &&
                      plan.commands[3].height == 17 &&
                      plan.commands[3].source_transparency_key == 12u &&
                      plan.commands[3].source_state_flags ==
                          (uint8_t)(relative <<
                              DM2_V1_GDAT_HUD_M11_TOWNS_DIRECTION_SHIFT) &&
                      plan.commands[3].destination_rect_id ==
                          (uint16_t)(0x53 + relative) &&
                      plan.commands[3].destination.x == figure_rect.x &&
                      plan.commands[3].destination.y == figure_rect.y &&
                      plan.commands[1].gdat_field ==
                          (relative < 2 ? 6 : 8) &&
                      plan.commands[1].destination_rect_id ==
                          (uint16_t)(0x57 + relative) &&
                      plan.commands[1].destination.x == spell_rect.x &&
                      plan.commands[1].destination.y == spell_rect.y &&
                      plan.commands[1].destination.w == spell_rect.w &&
                      plan.commands[1].destination.h == spell_rect.h &&
                      plan.commands[2].gdat_field == status_field &&
                      plan.commands[2].destination_rect_id ==
                          (uint16_t)(0x53 + relative) &&
                      plan.commands[2].destination.x == status_rect.x &&
                      plan.commands[2].destination.y == status_rect.y &&
                      plan.commands[2].destination.w == status_rect.w &&
                      plan.commands[2].destination.h == status_rect.h &&
                      plan.commands[4].kind ==
                          DM2_V1_GDAT_HUD_M11_COMMAND_FMTOWNS_STATUS_PANE &&
                      plan.commands[4].gdat_category ==
                          DM2_GDAT_CATEGORY_INTERFACE_GENERAL &&
                      plan.commands[4].gdat_index == 2 &&
                      plan.commands[4].gdat_field == 0 &&
                      plan.commands[4].destination_rect_id == 0xa1 &&
                      plan.commands[4].destination.x == 0 &&
                      plan.commands[4].destination.y == 0 &&
                      plan.commands[4].destination.w == 77 &&
                      plan.commands[4].destination.h == 37 &&
                      (plan.commands[1].source_state_flags &
                       DM2_V1_GDAT_HUD_M11_TOWNS_COLOR_KEY_4) != 0u &&
                      (plan.commands[2].source_state_flags &
                       DM2_V1_GDAT_HUD_M11_TOWNS_COLOR_KEY_4) != 0u &&
                      ((plan.commands[1].source_state_flags &
                        DM2_V1_GDAT_HUD_M11_TOWNS_MIRROR) != 0u) ==
                          (relative == 1 || relative == 2) &&
                      ((plan.commands[2].source_state_flags &
                        DM2_V1_GDAT_HUD_M11_TOWNS_MIRROR) != 0u) ==
                          (relative == 1 || relative == 2),
                      "FM Towns squad plan preserves fill, image fields, RAW4 destinations, and mirror state for each relative position");
                {
                    DM2_V1_BootExpandedRectReceipt table_identity;
                    int arrows_bound = plan.valid &&
                        plan.command_count == 11 &&
                        dm2_v1_boot_query_expanded_rect_receipt(
                            (DM2_V1_BootProfile *)profile, 0xa1u,
                            &table_identity) && table_identity.valid &&
                        table_identity.raw4_hash != 0u;
                    for (int arrow = 0; arrows_bound && arrow < 6; ++arrow) {
                        DM2_V1_InterfaceRect destination;
                        const DM2_V1_GdatHudM11Command *command =
                            &plan.commands[5 + arrow];
                        arrows_bound =
                            dm2_v1_boot_query_blit_rect_for_dimensions(
                                (DM2_V1_BootProfile *)profile,
                                (uint16_t)(40 + arrow), 29, 23,
                                &destination) &&
                            command->kind ==
                                DM2_V1_GDAT_HUD_M11_COMMAND_MOVE_ARROW &&
                            command->destination_rect_id ==
                                (uint16_t)(40 + arrow) &&
                            command->gdat_category ==
                                DM2_GDAT_CATEGORY_INTERFACE_GENERAL &&
                            command->gdat_index == 3 &&
                            command->gdat_field == 2 + arrow * 2 &&
                            command->width == 29 && command->height == 23 &&
                            command->destination_table_hash ==
                                table_identity.raw4_hash &&
                            command->destination.x == destination.x &&
                            command->destination.y == destination.y &&
                            command->destination.w == destination.w &&
                            command->destination.h == destination.h;
                    }
                    check(arrows_bound,
                          "FM Towns movement arrows bind all six authentic GDAT fields and RAW4 placements");
                }
                if (plan.command_count == 11) {
                    const DM2_V1_AssetLoader *loader =
                        dm2_v1_boot_asset_loader(profile);
                    DM2_ImageFormat figure_format = DM2_IMG_FMT_UNKNOWN;
                    int figure_width = 0;
                    int figure_height = 0;
                    int figure_crop_matches = 1;
                    uint8_t *figure_sheet = dm2_v1_asset_load_image_field(
                        loader, DM2_GDAT_CATEGORY_INTERFACE_GENERAL, 6, 0,
                        &figure_width, &figure_height, &figure_format);
                    if (figure_sheet && figure_width == 136 &&
                        figure_height == 17) {
                        dm2_v1_asset_color_squad_figure(loader, 0, figure_sheet,
                                                        136u * 17u);
                        for (int row = 0; row < 17; ++row) {
                            if (memcmp(plan.commands[3].pixels + row * 17,
                                    figure_sheet + row * 136 + relative * 17,
                                    17u) != 0) figure_crop_matches = 0;
                        }
                    } else {
                        figure_crop_matches = 0;
                    }
                    check(figure_sheet && figure_width == 136 &&
                              figure_height == 17 &&
                              figure_format == DM2_IMG_FMT_U4 &&
                              figure_crop_matches &&
                              plan.commands[3].source_transparency_key == 12u,
                          "FM Towns living squad figure uses the source party-slot sheet and relative-facing frame");
                    dm2_v1_asset_free_pixels(figure_sheet);
                }
                if (relative == 0) {
                    DM2_V1_InterfacePalette interface_palette;
                    DM2_V1_GdatSceneM11CommandPlan scene_plan;
                    DM2_V1_ViewportState chrome;
                    int main_key_x = -1;
                    int main_key_y = -1;
                    int status_key_x = -1;
                    int status_key_y = -1;
                    int figure_key_x = -1;
                    int figure_key_y = -1;
                    uint8_t figure_underlay_expected = 0u;
                    int main_key_sample = find_towns_keyed_pixel_outside(
                        &plan.commands[1], &plan.commands[2].destination,
                        &plan.commands[3].destination,
                        &main_key_x, &main_key_y);
                    int status_key_sample = find_towns_keyed_pixel_outside(
                        &plan.commands[2], &plan.commands[1].destination,
                        &plan.commands[3].destination,
                        &status_key_x, &status_key_y);
                    int figure_key_sample =
                        find_towns_figure_transparency_sample(
                            &plan.commands[3], &plan.commands[2],
                            &figure_key_x, &figure_key_y,
                            &figure_underlay_expected);
                    memset(&interface_palette, 0, sizeof(interface_palette));
                    memset(&scene_plan, 0, sizeof(scene_plan));
                    memset(framebuffer, 0xfe, sizeof(framebuffer));
                    dm2_v1_viewport_init(&chrome, framebuffer, M11_FB_WIDTH);
                    dm2_v1_viewport_set_asset_loader(&chrome,
                        dm2_v1_boot_asset_loader(profile));
                    chrome.asset_profile = profile;
                    check(dm2_v1_boot_gdat_scene_m11_command_plan(
                              (DM2_V1_BootProfile *)profile, 2,
                              &scene_plan),
                          "FM Towns squad renderer binds the active map graphics set");
                    chrome.gdat_scene_material_plan = &scene_plan;
                    dm2_v1_viewport_set_source_materials_required(&chrome, 1);
                    dm2_v1_viewport_set_hud_party(&chrome, &squad);
                    int palette_ready = dm2_v1_boot_interface_palette(
                        (DM2_V1_BootProfile *)profile, &interface_palette);
                    dm2_v1_viewport_set_gdat_interface_palette(
                        &chrome, palette_ready, interface_palette.hash,
                        interface_palette.palette16);
                    DM2_V1_InterfaceHudLayout name_layout;
                    int name_layout_ready = dm2_v1_boot_interface_hud_layout(
                        (DM2_V1_BootProfile *)profile, &name_layout);
                    if (name_layout_ready)
                        dm2_v1_viewport_set_gdat_interface_hud_layout(
                            &chrome, &name_layout);
                    const uint8_t *name_font = NULL;
                    uint32_t name_font_hash = 0u;
                    int name_font_ready = dm2_v1_boot_interface_font_table(
                        (DM2_V1_BootProfile *)profile, &name_font,
                        &name_font_hash);
                    if (name_font_ready)
                        dm2_v1_viewport_set_gdat_interface_font(
                            &chrome, name_font, name_font_hash);
                    dm2_v1_viewport_set_gdat_hud_material_plan(&chrome, &plan);
                    dm2_v1_render_ui_chrome(&chrome);
                    {
                        DM2_V1_InterfaceRect name_rect;
                        int name_samples = 0, name_matches = 0;
                        if (name_font_ready &&
                            dm2_v1_boot_query_blit_rect_for_dimensions(
                                profile, 165, 23, 5, &name_rect)) {
                            const uint8_t expected_color = interface_palette.palette16[
                                squad.champions[0].leader ? 9 : 15];
                            for (int glyph = 0; glyph < 4; ++glyph) {
                                for (int y = 0; y < 6; ++y) {
                                    uint8_t bits = name_font[y * 128 +
                                        (unsigned char)"ALEX"[glyph]];
                                    for (int x = 0; x < 5; ++x) {
                                        if (!(bits & (0x10u >> x))) continue;
                                        ++name_samples;
                                        if (framebuffer[(name_rect.y + y) *
                                                M11_FB_WIDTH + name_rect.x +
                                                glyph * 6 + x] == expected_color)
                                            ++name_matches;
                                    }
                                }
                            }
                        }
                        check(name_layout_ready && palette_ready &&
                                  !(chrome.blocked_material_mask &
                                    DM2_V1_VIEWPORT_BLOCKED_MATERIAL_HUD_CORE) &&
                                  name_samples > 0 &&
                                  name_matches == name_samples,
                              "FM Towns top status name uses the source font over the status pane");
                    }
                    {
                        const DM2_V1_GdatHudM11Command *figure =
                            &plan.commands[3];
                        const DM2_V1_ViewportRect *well =
                            &plan.commands[0].destination;
                        int overlap_samples = 0, overlap_matches = 0;
                        if (figure->pixels && figure->width == 17 &&
                            figure->height == 17) {
                            for (int y = 0; y < 17; ++y) {
                                for (int x = 0; x < 17; ++x) {
                                    int fx = figure->destination.x + x;
                                    int fy = figure->destination.y + y;
                                    uint8_t pixel = figure->pixels[y * 17 + x];
                                    if (fx < well->x || fx >= well->x + well->w ||
                                        fy < well->y || fy >= well->y + well->h ||
                                        pixel >= 16u || pixel == 2u ||
                                        figure->palette16[pixel] == interface_palette.palette16[0])
                                        continue;
                                    ++overlap_samples;
                                    if (framebuffer[fy * M11_FB_WIDTH + fx] ==
                                        figure->palette16[pixel]) ++overlap_matches;
                                }
                            }
                        }
                        check(palette_ready && overlap_samples > 0 &&
                                  overlap_matches == overlap_samples,
                              "FM Towns squad figure remains visible over the cleared formation well");
                    }
                    check(palette_ready && main_key_sample &&
                              status_key_sample &&
                              figure_key_sample &&
                              chrome.gdat_hud_material_plan_consumed_count == 11 &&
                              framebuffer[main_key_y * M11_FB_WIDTH + main_key_x] ==
                                  0xfeu &&
                              framebuffer[status_key_y * M11_FB_WIDTH + status_key_x] ==
                                  0xfeu &&
                              figure_key_sample &&
                              framebuffer[figure_key_y * M11_FB_WIDTH + figure_key_x] ==
                                  figure_underlay_expected,
                    "FM Towns squad renderer draws the living figure after icons and preserves source index-2 transparency");
                    {
                        DM2_V1_GdatHudM11CommandPlan active_plan;
                        static uint8_t normal_arrow[M11_FB_BYTES];
                        int fields_match = 1, changed = 0;
                        memset(&active_plan, 0, sizeof(active_plan));
                        memcpy(normal_arrow, framebuffer, sizeof(normal_arrow));
                        int ready = dm2_v1_boot_gdat_hud_m11_command_plan(
                            (DM2_V1_BootProfile *)profile, &squad, &active_plan) &&
                            dm2_v1_gdat_hud_m11_command_plan_set_push_pull_state(
                                dm2_v1_boot_asset_loader(profile), &active_plan, 1, 2);
                        int arrows = 0;
                        for (int i = 0; ready && i < active_plan.command_count; ++i) {
                            const DM2_V1_GdatHudM11Command *c = &active_plan.commands[i];
                            if (c->kind != DM2_V1_GDAT_HUD_M11_COMMAND_MOVE_ARROW) continue;
                            int arrow = (int)c->destination_rect_id - 40;
                            if (arrow < 0 || arrow >= 6 ||
                                c->gdat_field != 14 + 2 * arrow + (arrow == 2)) {
                                fields_match = 0;
                                continue;
                            }
                            ++arrows;
                        }
                        if (ready && fields_match && arrows == 6) {
                            dm2_v1_viewport_set_gdat_hud_material_plan(&chrome, &active_plan);
                            memset(framebuffer, 0xfe, sizeof(framebuffer));
                            dm2_v1_render_ui_chrome(&chrome);
                            for (int i = 0; i < active_plan.command_count; ++i) {
                                const DM2_V1_GdatHudM11Command *c = &active_plan.commands[i];
                                if (c->kind != DM2_V1_GDAT_HUD_M11_COMMAND_MOVE_ARROW ||
                                    c->destination_rect_id != 42u) continue;
                                for (int y = 0; y < c->destination.h; ++y)
                                    for (int x = 0; x < c->destination.w; ++x) {
                                        int p = (c->destination.y + y) * M11_FB_WIDTH +
                                                c->destination.x + x;
                                        if (framebuffer[p] != normal_arrow[p]) ++changed;
                                    }
                            }
                        }
                        check(ready && fields_match && arrows == 6 && changed > 0 &&
                                  !(chrome.blocked_material_mask &
                                    DM2_V1_VIEWPORT_BLOCKED_MATERIAL_HUD_CORE),
                              "FM Towns active arrow panel retains squad HUD and highlights the selected source image");
                        dm2_v1_viewport_set_gdat_hud_material_plan(&chrome, &plan);
                        memset(framebuffer, 0xfe, sizeof(framebuffer));
                        dm2_v1_render_ui_chrome(&chrome);
                        dm2_v1_gdat_hud_m11_command_plan_free(&active_plan);
                    }
                    {
                        DM2_V1_HudPartyState sleeping = squad;
                        DM2_V1_GdatHudM11CommandPlan sleep_plan;
                        DM2_V1_InterfaceRect group;
                        const DM2_V1_ViewportRect icon =
                            plan.commands[1].destination;
                        uint8_t expected[18 * 13];
                        uint8_t sampled[18 * 13] = {0};
                        int black_changes = 0, transparent_samples = 0;
                        int matches = 0, samples = 0;
                        int group_ready = dm2_v1_boot_query_scale_rect(
                            profile, 11u, 10000, 10000, &group);
                        int bounded = group_ready && plan.commands[1].pixels &&
                            plan.commands[1].width == 18 &&
                            plan.commands[1].height == 13 &&
                            icon.w == 18 && icon.h == 13 &&
                            icon.x >= 0 && icon.y >= 0 &&
                            icon.x + icon.w <= M11_FB_WIDTH &&
                            icon.y + icon.h <= M11_FB_HEIGHT;
                        if (bounded) {
                            int lx = icon.x - group.x;
                            int ly = icon.y - group.y;
                            int phase = (ly ^ (ly * group.w + lx)) & 1;
                            for (int y = 0; y < icon.h; ++y) {
                                for (int x = 0; x < icon.w; ++x) {
                                    int fx = icon.x + x, fy = icon.y + y;
                                    int covered = 0, index = y * 18 + x;
                                    /* Keyed pixels can reveal the earlier
                                     * icon pass, which also changes asleep. */
                                    if (plan.commands[1].pixels[index] == 4u)
                                        continue;
                                    for (int i = 2; i < plan.command_count; ++i) {
                                        const DM2_V1_ViewportRect *r =
                                            &plan.commands[i].destination;
                                        if (fx >= r->x && fx < r->x + r->w &&
                                            fy >= r->y && fy < r->y + r->h)
                                            covered = 1;
                                    }
                                    if (covered) continue;
                                    uint8_t awake = framebuffer[
                                        fy * M11_FB_WIDTH + fx];
                                    int black = ((phase + x + y) & 1) == 0;
                                    expected[index] = black
                                        ? interface_palette.palette16[0] : awake;
                                    sampled[index] = 1;
                                    if (black && awake != expected[index])
                                        ++black_changes;
                                    if (!black) ++transparent_samples;
                                }
                            }
                        }
                        memset(&sleep_plan, 0, sizeof(sleep_plan));
                        sleeping.towns_sleeping = 1;
                        int sleep_ready = dm2_v1_boot_gdat_hud_m11_command_plan(
                            (DM2_V1_BootProfile *)profile, &sleeping, &sleep_plan);
                        if (bounded && sleep_ready) {
                            dm2_v1_viewport_set_hud_party(&chrome, &sleeping);
                            dm2_v1_viewport_set_gdat_hud_material_plan(
                                &chrome, &sleep_plan);
                            memset(framebuffer, 0xfe, sizeof(framebuffer));
                            dm2_v1_render_ui_chrome(&chrome);
                            for (int y = 0; y < icon.h; ++y) {
                                for (int x = 0; x < icon.w; ++x) {
                                    int index = y * 18 + x;
                                    if (!sampled[index]) continue;
                                    ++samples;
                                    if (framebuffer[(icon.y + y) * M11_FB_WIDTH +
                                                    icon.x + x] == expected[index])
                                        ++matches;
                                }
                            }
                        }
                        check(bounded && sleep_ready && black_changes > 0 &&
                                  transparent_samples > 0 && matches == samples,
                              "FM Towns disabled icon checker follows the button-group bitmap phase");
                        dm2_v1_viewport_set_hud_party(&chrome, &squad);
                        dm2_v1_viewport_set_gdat_hud_material_plan(&chrome, &plan);
                        dm2_v1_gdat_hud_m11_command_plan_free(&sleep_plan);
                    }
                    {
                        DM2_V1_HudPartyState selecting = squad;
                        DM2_V1_InterfaceRect name_rect;
                        int samples = 0, matches = 0;
                        selecting.champions[0].leader = 1;
                        selecting.towns_next_champion_number = 1;
                        dm2_v1_viewport_set_hud_party(&chrome, &selecting);
                        memset(framebuffer, 0xfe, sizeof(framebuffer));
                        dm2_v1_render_ui_chrome(&chrome);
                        if (name_font_ready &&
                            dm2_v1_boot_query_blit_rect_for_dimensions(
                                profile, 165, 23, 5, &name_rect)) {
                            for (int glyph = 0; glyph < 4; ++glyph) {
                                for (int y = 0; y < 6; ++y) {
                                    uint8_t bits = name_font[y * 128 +
                                        (unsigned char)"ALEX"[glyph]];
                                    for (int x = 0; x < 5; ++x) {
                                        if (!(bits & (0x10u >> x))) continue;
                                        ++samples;
                                        if (framebuffer[(name_rect.y + y) *
                                                M11_FB_WIDTH + name_rect.x +
                                                glyph * 6 + x] ==
                                            interface_palette.palette16[15])
                                            ++matches;
                                    }
                                }
                            }
                        }
                        check(palette_ready && samples > 0 && matches == samples &&
                                  interface_palette.palette16[9] !=
                                      interface_palette.palette16[15],
                              "FM Towns champion selection suppresses the event hero's orange name");
                    }
                    dm2_v1_gdat_scene_m11_command_plan_free(&scene_plan);
                }
                dm2_v1_gdat_hud_m11_command_plan_free(&plan);
            }
            {
                const DM2_V1_AssetLoader *loader =
                    dm2_v1_boot_asset_loader(profile);
                int sheet_width = 0, sheet_height = 0;
                DM2_ImageFormat sheet_format = DM2_IMG_FMT_UNKNOWN;
                uint8_t *sheet = dm2_v1_asset_load_image_field(
                    loader, DM2_GDAT_CATEGORY_INTERFACE_GENERAL, 6, 0,
                    &sheet_width, &sheet_height, &sheet_format);
                squad.towns_savegames1_b02 = 1u;
                check(sheet && sheet_width == 136 && sheet_height == 17 &&
                          sheet_format == DM2_IMG_FMT_U4,
                      "HME-242 source sheet contains the four global-invisibility figure frames");
                for (int direction = 0; direction < 4; ++direction) {
                    DM2_V1_GdatHudM11CommandPlan invisible_plan;
                    int crop_matches = 1;
                    squad.champions[0].towns_party_position =
                        (uint8_t)direction;
                    squad.champions[0].towns_absdir = (uint8_t)direction;
                    memset(&invisible_plan, 0, sizeof(invisible_plan));
                    int plan_ok = dm2_v1_boot_gdat_hud_m11_command_plan(
                        (DM2_V1_BootProfile *)profile, &squad,
                        &invisible_plan);
                    if (plan_ok && sheet) {
                        const DM2_V1_GdatHudM11Command *figure =
                            &invisible_plan.commands[3];
                        for (int row = 0; row < 17; ++row) {
                            if (memcmp(figure->pixels + row * 17,
                                    sheet + row * 136 +
                                        (direction + 4) * 17,
                                    17u) != 0) crop_matches = 0;
                        }
                        check(invisible_plan.command_count == 11 &&
                                  figure->source_state_flags ==
                                      (uint8_t)((direction <<
                                          DM2_V1_GDAT_HUD_M11_TOWNS_DIRECTION_SHIFT) |
                                          DM2_V1_GDAT_HUD_M11_TOWNS_INVISIBLE_FIGURE) &&
                                  crop_matches,
                              "FM Towns invisibility uses the authentic direction-matched frame 4-7");
                    } else {
                        check(0, "FM Towns invisibility figure plan is source-bound");
                    }
                    dm2_v1_gdat_hud_m11_command_plan_free(&invisible_plan);
                }
                dm2_v1_asset_free_pixels(sheet);
                squad.towns_savegames1_b02 = 0u;
                squad.champions[0].towns_party_position = 0u;
                squad.champions[0].towns_absdir = 0u;
            }
            {
                DM2_V1_GdatHudM11CommandPlan aura_plan;
                DM2_V1_InterfaceRect aura_rect;
                const DM2_V1_AssetLoader *loader =
                    dm2_v1_boot_asset_loader(profile);
                DM2_ImageFormat aura_format = DM2_IMG_FMT_UNKNOWN;
                int aura_width = 0;
                int aura_height = 0;
                uint8_t *aura_sheet;
                squad.towns_selected_hero_source_bound = 1;
                squad.towns_selected_hero_index = 0;
                squad.towns_status_hero_index = 0;
                squad.towns_savegames1_b02_source_bound = 1;
                squad.towns_game_tick_source_bound = 1;
                squad.towns_game_tick = 6u;
                squad.champions[0].towns_absdir_source_bound = 1;
                squad.champions[0].towns_absdir = 2u;
                squad.champions[0].towns_ench_aura_source_bound = 1;
                squad.champions[0].towns_ench_aura = 0u;
                squad.champions[0].towns_ench_power = 12;
                squad.champions[0].towns_current_hp = 10;
                aura_sheet = dm2_v1_asset_load_image_field(
                    loader, DM2_GDAT_CATEGORY_INTERFACE_GENERAL, 7, 0,
                    &aura_width, &aura_height, &aura_format);
                check(aura_sheet && aura_width == 84 && aura_height == 84 &&
                          aura_format == DM2_IMG_FMT_U4 &&
                          dm2_v1_boot_query_blit_rect_for_dimensions(
                              profile, 0x5e, 17, 17, &aura_rect),
                      "FM Towns authentic aura is a 4x4 U4 sheet with source placement");
                if (aura_sheet) {
                    for (int direction = 0; direction < 4; ++direction) {
                        for (int frame = 0; frame < 4; ++frame) {
                            DM2_V1_GdatHudM11CommandPlan frame_plan;
                            squad.champions[0].towns_absdir =
                                (uint8_t)direction;
                            squad.towns_game_tick = (uint32_t)frame;
                            memset(&frame_plan, 0, sizeof(frame_plan));
                            int frame_plan_ok =
                                dm2_v1_boot_gdat_hud_m11_command_plan(
                                    (DM2_V1_BootProfile *)profile, &squad,
                                    &frame_plan) &&
                                frame_plan.command_count == 13 &&
                                frame_plan.commands[5].animation_direction ==
                                    (uint8_t)direction &&
                                frame_plan.commands[5].animation_frame ==
                                    (uint8_t)frame;
                            check(frame_plan_ok,
                                  "FM Towns aura command binds source facing and game tick");
                            if (frame_plan_ok) {
                                for (int y = 0; y < 21; ++y) {
                                    check(memcmp(
                                        frame_plan.commands[5].pixels + y * 21,
                                        aura_sheet + (frame * 21 + y) * 84 +
                                            direction * 21,
                                        21u) == 0,
                                        "FM Towns aura frame is cropped from its authentic sheet");
                                }
                            }
                            dm2_v1_gdat_hud_m11_command_plan_free(&frame_plan);
                        }
                    }
                    squad.champions[0].towns_absdir = 2u;
                    squad.towns_game_tick = 6u;
                }
                memset(&aura_plan, 0, sizeof(aura_plan));
                check(dm2_v1_boot_gdat_hud_m11_command_plan(
                          (DM2_V1_BootProfile *)profile, &squad,
                          &aura_plan) && aura_plan.command_count == 13 &&
                          aura_plan.commands[5].kind ==
                              DM2_V1_GDAT_HUD_M11_COMMAND_FMTOWNS_ENCHANTMENT_AURA &&
                          aura_plan.commands[6].kind ==
                              DM2_V1_GDAT_HUD_M11_COMMAND_FMTOWNS_STATUS_PANE &&
                          aura_plan.commands[6].gdat_field == 9 &&
                          aura_plan.commands[5].gdat_category ==
                              DM2_GDAT_CATEGORY_INTERFACE_GENERAL &&
                          aura_plan.commands[5].gdat_index == 7 &&
                          aura_plan.commands[5].gdat_field == 0 &&
                          aura_plan.commands[5].width == 21 &&
                          aura_plan.commands[5].height == 21 &&
                          aura_plan.commands[5].destination.x == aura_rect.x &&
                          aura_plan.commands[5].destination.y == aura_rect.y &&
                          aura_plan.commands[5].destination.w == 21 &&
                          aura_plan.commands[5].destination.h == 21,
                      "FM Towns active enchantment adds original field 7 at selected-hero RECT 0x5e");
                if (aura_plan.command_count == 13 && aura_sheet) {
                    for (int y = 0; y < 21; ++y) {
                        check(memcmp(aura_plan.commands[5].pixels + y * 21,
                                  aura_sheet + (2 * 21 + y) * 84 + 2 * 21,
                                  21u) == 0,
                              "FM Towns aura crop follows relative facing and tick frame");
                    }
                }
                dm2_v1_asset_free_pixels(aura_sheet);
                if (aura_plan.valid) {
                    DM2_V1_GdatSceneM11CommandPlan scene_plan;
                    DM2_V1_InterfacePalette interface_palette;
                    DM2_V1_ViewportState chrome;
                    memset(&scene_plan, 0, sizeof(scene_plan));
                    memset(&interface_palette, 0, sizeof(interface_palette));
                    memset(framebuffer, 0xa5, sizeof(framebuffer));
                    dm2_v1_viewport_init(&chrome, framebuffer, M11_FB_WIDTH);
                    dm2_v1_viewport_set_asset_loader(&chrome, loader);
                    chrome.asset_profile = profile;
                    check(dm2_v1_boot_gdat_scene_m11_command_plan(
                              (DM2_V1_BootProfile *)profile, 2,
                              &scene_plan),
                          "FM Towns aura test binds original active map graphics set");
                    chrome.gdat_scene_material_plan = &scene_plan;
                    dm2_v1_viewport_set_source_materials_required(&chrome, 1);
                    dm2_v1_viewport_set_hud_party(&chrome, &squad);
                    int palette_ready = dm2_v1_boot_interface_palette(
                        (DM2_V1_BootProfile *)profile, &interface_palette);
                    dm2_v1_viewport_set_gdat_interface_palette(
                        &chrome, palette_ready, interface_palette.hash,
                        interface_palette.palette16);
                    dm2_v1_viewport_set_gdat_hud_material_plan(
                        &chrome, &aura_plan);
                    dm2_v1_render_ui_chrome(&chrome);
                    check(palette_ready &&
                              chrome.gdat_hud_material_plan_consumed_count == 13,
                          "FM Towns renderer consumes aura with authenticated HUD materials");
                    dm2_v1_gdat_scene_m11_command_plan_free(&scene_plan);
                }
                dm2_v1_gdat_hud_m11_command_plan_free(&aura_plan);
            }
            {
                DM2_V1_HudPartyState two_heroes = squad;
                DM2_V1_GdatHudM11CommandPlan two_hero_plan;
                const DM2_V1_AssetLoader *loader =
                    dm2_v1_boot_asset_loader(profile);
                int fallback_width = 0;
                int fallback_height = 0;
                DM2_ImageFormat fallback_format = DM2_IMG_FMT_UNKNOWN;
                uint8_t *fallback_pixels = dm2_v1_asset_load_image_field(
                    loader, DM2_GDAT_CATEGORY_MISCELLANEOUS, 0xfe, 0xfe,
                    &fallback_width, &fallback_height, &fallback_format);
                int optional_slots_absent = 1;
                for (int hero_index = 1; hero_index < 4; ++hero_index) {
                    size_t raw_size = 0u;
                    if (dm2_v1_asset_load_typed_sized(
                            loader, DM2_GDAT_CATEGORY_INTERFACE_GENERAL, 6,
                            DM2_GDAT_ENTRY_TYPE_IMAGE, hero_index,
                            &raw_size) != NULL || raw_size != 0u)
                        optional_slots_absent = 0;
                }
                check(optional_slots_absent && fallback_pixels &&
                          fallback_width == 31 && fallback_height == 31 &&
                          fallback_format == DM2_IMG_FMT_U4,
                      "FM Towns original media lacks squad sheets for slots 1-3 and exposes the source 31x31 default image");
                dm2_v1_asset_free_pixels(fallback_pixels);
                two_heroes.champion_count = 2;
                two_heroes.towns_selected_hero_source_bound = 1;
                two_heroes.towns_selected_hero_index = 0;
                two_heroes.towns_status_hero_source_bound = 1;
                two_heroes.towns_status_hero_index = 0;
                two_heroes.champions[0].towns_ench_aura_source_bound = 0;
                two_heroes.champions[0].towns_ench_power = 0;
                two_heroes.champions[1] = two_heroes.champions[0];
                two_heroes.champions[1].towns_party_position = 1u;
                two_heroes.champions[1].towns_absdir = 1u;
                memset(&two_hero_plan, 0, sizeof(two_hero_plan));
                check(dm2_v1_boot_gdat_hud_m11_command_plan(
                          (DM2_V1_BootProfile *)profile, &two_heroes,
                          &two_hero_plan) && two_hero_plan.command_count == 16,
                      "FM Towns keeps the squad HUD available while omitting only unverified fallback figure crops");
                dm2_v1_gdat_hud_m11_command_plan_free(&two_hero_plan);
                {
                    DM2_V1_HudPartyState full = squad;
                    DM2_V1_GdatHudM11CommandPlan full_plan;
                    DM2_V1_GdatSceneM11CommandPlan full_scene;
                    DM2_V1_InterfacePalette full_palette;
                    DM2_V1_InterfaceHudLayout full_layout;
                    static DM2_V1_ViewportState full_chrome;
                    const uint8_t *full_font = NULL;
                    uint32_t full_font_hash = 0u;
                    memset(&full_plan, 0, sizeof(full_plan));
                    memset(&full_scene, 0, sizeof(full_scene));
                    memset(&full_palette, 0, sizeof(full_palette));
                    full.champion_count = 4;
                    for (int i = 1; i < 4; ++i) {
                        full.champions[i] = full.champions[0];
                        full.champions[i].towns_party_position = (uint8_t)i;
                        full.champions[i].towns_absdir = (uint8_t)i;
                        full.champions[i].towns_ench_power = 0;
                    }
                    int full_ready = dm2_v1_boot_gdat_hud_m11_command_plan(
                            (DM2_V1_BootProfile *)profile, &full, &full_plan) &&
                        dm2_v1_boot_gdat_scene_m11_command_plan(
                            (DM2_V1_BootProfile *)profile, 2, &full_scene) &&
                        dm2_v1_boot_interface_palette(
                            (DM2_V1_BootProfile *)profile, &full_palette) &&
                        dm2_v1_boot_interface_hud_layout(
                            (DM2_V1_BootProfile *)profile, &full_layout) &&
                        dm2_v1_boot_interface_font_table(
                            (DM2_V1_BootProfile *)profile, &full_font, &full_font_hash);
                    if (full_ready && full_plan.command_count == 25) {
                        memset(framebuffer, 0xfe, sizeof(framebuffer));
                        dm2_v1_viewport_init(&full_chrome, framebuffer, M11_FB_WIDTH);
                        dm2_v1_viewport_set_asset_loader(&full_chrome, loader);
                        full_chrome.asset_profile = profile;
                        full_chrome.gdat_scene_material_plan = &full_scene;
                        dm2_v1_viewport_set_source_materials_required(&full_chrome, 1);
                        dm2_v1_viewport_set_hud_party(&full_chrome, &full);
                        dm2_v1_viewport_set_gdat_interface_palette(&full_chrome, 1,
                            full_palette.hash, full_palette.palette16);
                        dm2_v1_viewport_set_gdat_interface_hud_layout(
                            &full_chrome, &full_layout);
                        dm2_v1_viewport_set_gdat_interface_font(
                            &full_chrome, full_font, full_font_hash);
                        dm2_v1_viewport_set_gdat_hud_material_plan(&full_chrome, &full_plan);
                        dm2_v1_render_ui_chrome(&full_chrome);
                    }
                    check(full_ready && full_plan.command_count == 25 &&
                              full_chrome.gdat_hud_material_plan_consumed_count == 25 &&
                              !(full_chrome.blocked_material_mask &
                                DM2_V1_VIEWPORT_BLOCKED_MATERIAL_HUD_CORE),
                          "FM Towns four-hero HUD retains all source commands and the selected aura");
                    dm2_v1_gdat_hud_m11_command_plan_free(&full_plan);
                    dm2_v1_gdat_scene_m11_command_plan_free(&full_scene);
                }
            }
            squad.champions[0].towns_current_hp = 0;
            squad.champions[0].towns_ench_power = 0;
            squad.towns_status_hero_index = -1;
            {
                DM2_V1_GdatHudM11CommandPlan dead_plan;
                memset(&dead_plan, 0, sizeof(dead_plan));
                check(dm2_v1_boot_gdat_hud_m11_command_plan(
                          (DM2_V1_BootProfile *)profile, &squad, &dead_plan) &&
                      dead_plan.command_count == 9 &&
                      dead_plan.commands[0].kind ==
                          DM2_V1_GDAT_HUD_M11_COMMAND_FMTOWNS_SQUAD_FILL &&
                      dead_plan.commands[1].kind ==
                          DM2_V1_GDAT_HUD_M11_COMMAND_FMTOWNS_SELECTED_HERO_ICON &&
                      dead_plan.commands[2].kind ==
                          DM2_V1_GDAT_HUD_M11_COMMAND_FMTOWNS_STATUS_PANE &&
                      dead_plan.commands[2].gdat_field == 1,
                      "FM Towns zero-HP hero keeps formation, selection and death-pane state without active aura");
                if (dead_plan.valid && dead_plan.command_count == 9) {
                    DM2_V1_GdatSceneM11CommandPlan scene_plan;
                    DM2_V1_InterfacePalette palette;
                    DM2_V1_ViewportState chrome;
                    const DM2_V1_ViewportRect *well =
                        &dead_plan.commands[0].destination;
                    int samples = 0, matches = 0;
                    memset(&scene_plan, 0, sizeof(scene_plan));
                    memset(&palette, 0, sizeof(palette));
                    memset(framebuffer, 0xfe, sizeof(framebuffer));
                    dm2_v1_viewport_init(&chrome, framebuffer, M11_FB_WIDTH);
                    dm2_v1_viewport_set_asset_loader(&chrome,
                        dm2_v1_boot_asset_loader(profile));
                    chrome.asset_profile = profile;
                    int scene_ready = dm2_v1_boot_gdat_scene_m11_command_plan(
                        (DM2_V1_BootProfile *)profile, 2, &scene_plan);
                    int palette_ready = dm2_v1_boot_interface_palette(
                        (DM2_V1_BootProfile *)profile, &palette);
                    chrome.gdat_scene_material_plan = &scene_plan;
                    dm2_v1_viewport_set_source_materials_required(&chrome, 1);
                    dm2_v1_viewport_set_hud_party(&chrome, &squad);
                    dm2_v1_viewport_set_gdat_interface_palette(&chrome,
                        palette_ready, palette.hash, palette.palette16);
                    dm2_v1_viewport_set_gdat_hud_material_plan(&chrome, &dead_plan);
                    dm2_v1_render_ui_chrome(&chrome);
                    for (int y = well->y; y < well->y + well->h; ++y) {
                        for (int x = well->x; x < well->x + well->w; ++x) {
                            int covered = 0;
                            for (int i = 1; i < dead_plan.command_count; ++i) {
                                const DM2_V1_ViewportRect *r =
                                    &dead_plan.commands[i].destination;
                                if (x >= r->x && x < r->x + r->w &&
                                    y >= r->y && y < r->y + r->h) covered = 1;
                            }
                            if (!covered) {
                                ++samples;
                                if (framebuffer[y * M11_FB_WIDTH + x] ==
                                    palette.palette16[0]) ++matches;
                            }
                        }
                    }
                    check(scene_ready && palette_ready && samples > 0 &&
                              matches == samples,
                          "FM Towns dead squad slot clears its source RECT_4F well");
                    dm2_v1_gdat_scene_m11_command_plan_free(&scene_plan);
                }
                dm2_v1_gdat_hud_m11_command_plan_free(&dead_plan);
            }
        }
        {
            const DM2_V1_AssetLoader *loader = dm2_v1_boot_asset_loader(
                (const DM2_V1_BootProfile *)view.dm2BootProfile);
            DM2_V1_ViewportState chrome;
            size_t drawn_pixels = 0u;
            memset(framebuffer, 0, sizeof(framebuffer));
            dm2_v1_viewport_init(&chrome, framebuffer, M11_FB_WIDTH);
            dm2_v1_viewport_set_asset_loader(&chrome, loader);
            dm2_v1_viewport_set_source_materials_required(&chrome, 1);
            dm2_v1_render_ui_chrome(&chrome);
            for (size_t pixel_index = 0u;
                 pixel_index < sizeof(framebuffer); ++pixel_index) {
                if (framebuffer[pixel_index] != 0u) ++drawn_pixels;
            }
            /* SKProject c_events.cpp::DM2_PROCEED_SPELL_FAILURE draws
             * INTERFACE_GENERAL/5/11 at RECT 92 only for class 0x30.
             * The real FM Towns image must not become a persistent bottom
             * strip in the first GAME_LOAD frame. The class-0x30 route has
             * its own runtime source receipt. */
            check(loader && loader->gdat_version == 4u &&
                      chrome.asset_hud_core_drawn_count == 0 &&
                      chrome.fallback_hud_core_drawn_count == 0 &&
                      chrome.blocked_material_draw_count == 0 &&
                      drawn_pixels == 0u,
                  "FM Towns first GAME_LOAD HUD omits the spell-failure image");
        }
        {
            DM2_V1_RuntimeViewportClickReceipt click_receipt;
            memset(&click_receipt, 0, sizeof(click_receipt));
            check(!dm2_v1_runtime_route_viewport_click(0, 0, &click_receipt) &&
                      !click_receipt.accepted,
                  "DM2 rejects viewport points outside renderer-owned targets");
        }
        if (viewport_rect.valid) {
            check(M11_GameView_HandlePointerButton(
                      &view,
                      viewport_rect.rect.x + viewport_rect.rect.w / 2,
                      viewport_rect.rect.y + viewport_rect.rect.h / 2,
                      DM1_V1_MOUSE_MASK_LEFT_PC34) == M11_GAME_INPUT_IGNORED,
                  "DM2 viewport C080 does not fall through to DM1 interaction");
        }
    }
    check(exercise_authentic_pit(
              (DM2_V1_BootProfile *)view.dm2BootProfile,
              (const DM2_V1_DungeonData *)
                  ((DM2_V1_BootProfile *)view.dm2BootProfile)->dungeon_data),
          "FM Towns commits an authentic open-pit transition");
    check(exercise_authentic_stairs(
              (DM2_V1_BootProfile *)view.dm2BootProfile,
              (const DM2_V1_DungeonData *)
                  ((DM2_V1_BootProfile *)view.dm2BootProfile)->dungeon_data),
          "FM Towns commits an authentic stairs transition");
    check(exercise_authentic_db1(
              (DM2_V1_BootProfile *)view.dm2BootProfile,
              (const DM2_V1_DungeonData *)
                  ((DM2_V1_BootProfile *)view.dm2BootProfile)->dungeon_data,
              3, 13, 11, 38),
          "FM Towns commits the authentic party teleporter into map 38");
    {
        memset(&map38_light_identity, 0, sizeof(map38_light_identity));
        check(dm2_v1_runtime_light_source_identity(&map38_light_identity) &&
                  map38_light_identity.valid &&
                  map38_light_identity.combined != 0u,
              "FM Towns map 38 has live mutable light input identities");
    }
    check(check_original_light_teleporters(
              (const DM2_V1_DungeonData *)
                  ((DM2_V1_BootProfile *)view.dm2BootProfile)->dungeon_data),
          "FM Towns light sensor b0 uses real links and movement b8 has no sensor");
    {
        DM2_V1_CLightMapDescriptorReceipt light_map;
        memset(&light_map, 0, sizeof(light_map));
        check(dm2_v1_dungeon_c_light_map_descriptor_receipt(
                  (const DM2_V1_DungeonData *)
                      ((DM2_V1_BootProfile *)view.dm2BootProfile)->dungeon_data,
                  38, &light_map) && light_map.valid &&
                  light_map.dynamic_light,
              "FM Towns destination map requires source dynamic light state");
    }
    memset(framebuffer, 0, sizeof(framebuffer));
    M11_GameView_Draw(&view, framebuffer, M11_FB_WIDTH, M11_FB_HEIGHT);
    {
        size_t post_teleport_pixels = 0u;
        DM2_V1_BootRuntimeRenderReceipt post_render;
        memset(&post_render, 0, sizeof(post_render));
        (void)dm2_v1_boot_runtime_render_frame(
            (DM2_V1_BootProfile *)view.dm2BootProfile, framebuffer,
            M11_FB_WIDTH, M11_FB_WIDTH, M11_FB_HEIGHT, NULL, NULL,
            &post_render);
        if (post_render.render_result != 0 || !post_render.v1_succeeded)
            fprintf(stderr, "  FM post-teleport render result=%d v1=%d\n",
                    post_render.render_result, post_render.v1_succeeded);
        for (size_t i = 0u; i < sizeof(framebuffer); ++i)
            if (framebuffer[i] != 0u) ++post_teleport_pixels;
        check(post_teleport_pixels > 0u &&
                  post_render.render_result == 0 &&
                  post_render.v1_succeeded &&
                  post_render.runtime_m11_frame_receipt_consumed &&
                  post_render.runtime_render_no_core_fallbacks &&
                  post_render.runtime_render_blocked_material_draw_count == 0,
              "FM Towns renders a source-owned frame after entering map 38");
        {
            DM2_V1_RuntimeFrameOwnershipReceipt ownership;
            memset(&ownership, 0, sizeof(ownership));
            (void)dm2_v1_runtime_last_frame_ownership(&ownership);
            check(ownership.real_gdat_evidence_valid &&
                      ownership.viewport_raw_gdat_asset_count >= 3 &&
                      ownership.viewport_raw_gdat_asset_count ==
                          ownership.viewport_decoded_gdat_asset_count,
                  "FM Towns map 38 proves each consumed raw and decoded GDAT material");
            check(ownership.full_gdat_frame_valid &&
                      ownership.floor_ceiling_gdat_blits == 2 &&
                      ownership.wall_gdat_blits == 0 &&
                      ownership.wall_source_cell_required_mask == 0u &&
                      ownership.wall_source_cell_consumed_mask == 0u &&
                      ownership.total_runtime_fallback_draws == 0,
                  "FM Towns map 38 admits a source-backed clear view without invented walls");
        }
    }
    check(exercise_authentic_db1(
              (DM2_V1_BootProfile *)view.dm2BootProfile,
              (const DM2_V1_DungeonData *)
                  ((DM2_V1_BootProfile *)view.dm2BootProfile)->dungeon_data,
              38, 6, 4, 3),
          "FM Towns commits the authentic party teleporter out of map 38");
    {
        DM2_V1_LightSourceIdentity returned;
        memset(&returned, 0, sizeof(returned));
        check(dm2_v1_runtime_light_source_identity(&returned) &&
                  returned.valid &&
                  returned.combined != map38_light_identity.combined &&
                  returned.map != map38_light_identity.map,
              "FM Towns live light identity changes after map 38 return");
    }
    memset(framebuffer, 0, sizeof(framebuffer));
    {
        DM2_V1_BootRuntimeRenderReceipt return_render;
        memset(&return_render, 0, sizeof(return_render));
        int return_result = dm2_v1_boot_runtime_render_frame(
            (DM2_V1_BootProfile *)view.dm2BootProfile, framebuffer,
            M11_FB_WIDTH, M11_FB_WIDTH, M11_FB_HEIGHT, NULL, NULL,
            &return_render);
        if (!return_result || !return_render.v1_succeeded ||
            !return_render.runtime_m11_frame_receipt_consumed ||
            !return_render.runtime_render_no_core_fallbacks ||
            return_render.runtime_render_blocked_material_draw_count != 0) {
            DM2_V1_RuntimeFrameOwnershipReceipt ownership;
            memset(&ownership, 0, sizeof(ownership));
            (void)dm2_v1_runtime_last_frame_ownership(&ownership);
            fprintf(stderr, "  FM return render result=%d v1=%d receipt=%d no-fallback=%d blocked=%d\n",
                    return_result, return_render.v1_succeeded,
                    return_render.runtime_m11_frame_receipt_consumed,
                    return_render.runtime_render_no_core_fallbacks,
                    return_render.runtime_render_blocked_material_draw_count);
            fprintf(stderr, "  FM return scene=%d consumed=%d c-light=%d light-consumed=%d full=%d\n",
                    ownership.gdat_scene_control_ready,
                    ownership.gdat_scene_control_consumed,
                    ownership.gdat_c_light_receipt_ready,
                    ownership.gdat_c_light_consumed,
                    ownership.full_gdat_frame_valid);
        }
        check(return_result && return_render.v1_succeeded &&
                  return_render.runtime_m11_frame_receipt_consumed &&
                  return_render.runtime_render_no_core_fallbacks &&
                  return_render.runtime_render_blocked_material_draw_count == 0,
              "FM Towns restores a source-owned frame after leaving map 38");
        {
            DM2_V1_RuntimeFrameOwnershipReceipt ownership;
            memset(&ownership, 0, sizeof(ownership));
            (void)dm2_v1_runtime_last_frame_ownership(&ownership);
            check(ownership.real_gdat_evidence_valid &&
                      ownership.viewport_raw_gdat_asset_count >= 3 &&
                      ownership.viewport_raw_gdat_asset_count ==
                          ownership.viewport_decoded_gdat_asset_count,
                  "FM Towns return scene proves each consumed raw and decoded GDAT material");
            {
                DM2_V1_BootViewportAssetEvidence missing;
                memset(&missing, 0, sizeof(missing));
                check(!dm2_v1_boot_viewport_asset_evidence(
                          (DM2_V1_BootProfile *)view.dm2BootProfile,
                          0x7fffffff, &missing),
                      "FM Towns rejects an unaddressable GDAT material proof");
            }
        }
    }
    check(exercise_remote_creature_moverec(
              (DM2_V1_BootProfile *)view.dm2BootProfile,
              (const DM2_V1_DungeonData *)
                  ((DM2_V1_BootProfile *)view.dm2BootProfile)->dungeon_data),
          "FM Towns remote DB4 moverec leaves the party on its own map");
    check(exercise_authentic_active_creature(
              (DM2_V1_BootProfile *)view.dm2BootProfile,
              (const DM2_V1_DungeonData *)
                  ((DM2_V1_BootProfile *)view.dm2BootProfile)->dungeon_data,
              framebuffer),
          "FM Towns active M11 consumes an authentic DB4/F9 creature");
    {
        static const uint8_t invisibility_runes[4] = {
            DM2_RUNE_YA, DM2_RUNE_OH, DM2_RUNE_EW, DM2_RUNE_SAR
        };
        static const uint8_t fireball_runes[3] = {
            DM2_RUNE_YA, DM2_RUNE_FUL, DM2_RUNE_IR
        };
        DM2_V1_RuntimeSpellCastReceipt cast;
        DM2_V1_G1DirectMissileReceipt live_missile;
        DM2_V1_G1FlyingItemSelectorReceipt live_selector;
        DM2_V1_G1MissileTimerReceipt live_timer;
        DM2_V1_G1VisibleMapCell live_cell;
        DM2_V1_RuntimeVisibleMissileSnapshot live_snapshots[16];
        DM2_V1_ViewportState live_viewport;
        DM2_V1_IndoorLiveMissilePlan live_plan;
        DM2_V1_IndoorLiveMissileDrawPlan live_draw_plan;
        uint8_t live_creature_draw_success[
            DM2_V1_INDOOR_STATIC_OBJECT_PASS_COUNT]
            [DM2_V1_INDOOR_STATIC_OBJECT_SLOT_COUNT];
        size_t live_snapshot_count = 0u;
        int live_snapshot_found = 0;
        int live_plan_found = 0;
        int live_plan_event_index = -1;
        int live_draw_found = 0;
        uint8_t count_before = 0u, count_active = 0u, count_expired = 0u;
        int selected = dm2_v1_runtime_select_mac_charsheet_champion(0);
        int spell_ready = selected &&
            dm2_v1_runtime_set_spell_runes(
                0, invisibility_runes, 4);
        memset(&cast, 0, sizeof(cast));
        check(spell_ready &&
                  dm2_v1_runtime_get_source_47_count(&count_before) &&
                  dm2_v1_runtime_cast_spell_player(0, 0, &cast) &&
                  cast.cast.spell_index == 3 && cast.applied &&
                  cast.timer_enqueued && cast.timer_ticket != 0u &&
                  cast.cast.timer_duration > 0 &&
                  dm2_v1_runtime_get_source_47_count(&count_active) &&
                  count_active == (uint8_t)(count_before + 1u),
              "HME-242 Towns session casts source Invisibility and increments live 0x47 count");
        if (cast.applied && cast.cast.timer_duration > 0) {
            for (int tick = 0; tick < cast.cast.timer_duration; ++tick)
                dm2_v1_runtime_tick();
        }
        check(cast.applied &&
                  dm2_v1_runtime_get_source_47_count(&count_expired) &&
                  count_expired == count_before,
              "HME-242 Towns source 0x47 event expires at its game tick and restores the count");

        memset(&cast, 0, sizeof(cast));
        memset(&live_missile, 0, sizeof(live_missile));
        memset(&live_selector, 0, sizeof(live_selector));
        memset(&live_timer, 0, sizeof(live_timer));
        spell_ready = selected && dm2_v1_runtime_set_spell_runes(
            0, fireball_runes, 3);
        check(spell_ready &&
                  dm2_v1_runtime_cast_spell_player(0, 0, &cast) &&
                  cast.applied && cast.timer_enqueued &&
                  cast.cast.timer_kind == DM2_V1_SPELL_TIMER_PROJECTILE &&
                  cast.cast.object_effect == DM2_OBJECT_EFFECT_FIREBALL &&
                  cast.missile_record >= 0 &&
                  cast.missile_object ==
                      (uint16_t)(0xff80u + cast.cast.object_effect),
              "HME-242 Towns casts the source Fireball through live DB14 creation");
        check(cast.applied &&
                  dm2_v1_runtime_live_missile_selector_receipt(
                      cast.missile_record, &live_missile, &live_selector) &&
                  live_missile.valid &&
                  live_missile.object_id == (uint16_t)cast.missile_record &&
                  live_missile.missile_object == cast.missile_object &&
                  live_selector.valid && live_selector.class1 == 0x0du &&
                  live_selector.class2 ==
                      (uint8_t)cast.cast.object_effect &&
                  live_selector.missile_object == cast.missile_object &&
                  live_selector.branch_temp_picst &&
                  live_selector.image_data_index != 0u,
              "HME-242 live DB14 resolves Fireball through the active pool into its original GDAT selector");
        check(cast.applied &&
                  dm2_v1_runtime_live_missile_timer_receipt(
                      cast.missile_record, &live_timer) &&
                  live_timer.valid &&
                  live_timer.timer_index == live_missile.timer_index &&
                  live_timer.timer_type == 0x1eu &&
                  live_timer.value == (uint16_t)cast.missile_record &&
                  live_timer.direction < 4u && live_timer.raw_timer_hash != 0u,
              "HME-242 live Fireball joins DB14 to its active source timer wvalueB");
        live_cell.x = (int16_t)live_timer.map_x;
        live_cell.y = (int16_t)live_timer.map_y;
        memset(live_snapshots, 0, sizeof(live_snapshots));
        if (cast.applied && live_timer.valid &&
            dm2_v1_runtime_snapshot_visible_missile_chains(
                live_timer.map_index, &live_cell, 1u,
                (uint8_t)dm2_v1_runtime_get_party_dir(), live_snapshots,
                sizeof(live_snapshots) / sizeof(live_snapshots[0]),
                &live_snapshot_count)) {
            for (size_t i = 0u; i < live_snapshot_count; ++i) {
                if (live_snapshots[i].source.object_id ==
                        (uint16_t)cast.missile_record &&
                    live_snapshots[i].source.timer_index ==
                        live_timer.timer_index &&
                    live_snapshots[i].source.view_position_5x5 <= 24u &&
                    live_snapshots[i].timer_valid &&
                    live_snapshots[i].timer.raw_timer_hash ==
                        live_timer.raw_timer_hash &&
                    live_snapshots[i].timer.map_index == live_timer.map_index &&
                    live_snapshots[i].timer.map_x == live_timer.map_x &&
                    live_snapshots[i].timer.map_y == live_timer.map_y) {
                    live_snapshot_found = 1;
                    break;
                }
            }
        }
        check(live_snapshot_found,
              "HME-242 live Fireball is reachable through the active G1 source tile chain");
        memset(&live_viewport, 0, sizeof(live_viewport));
        memset(&live_plan, 0, sizeof(live_plan));
        memset(&live_draw_plan, 0, sizeof(live_draw_plan));
        memset(live_creature_draw_success, 0,
               sizeof(live_creature_draw_success));
        live_viewport.party_x = dm2_v1_runtime_get_party_x();
        live_viewport.party_y = dm2_v1_runtime_get_party_y();
        live_viewport.party_dir = dm2_v1_runtime_get_party_dir();
        live_viewport.dungeon_level = live_timer.map_index;
        if (live_timer.valid &&
            dm2_v1_viewport_build_indoor_live_missile_plan(
                &live_viewport, &live_plan) && live_plan.valid) {
            for (int i = 0; i < live_plan.event_count; ++i) {
                const DM2_V1_IndoorLiveMissileEvent *event =
                    &live_plan.events[i];
                if (event->live.source.object_id ==
                        (uint16_t)cast.missile_record &&
                    event->live.timer_valid &&
                    event->live.timer.timer_index == live_timer.timer_index) {
                    live_plan_found = event->source_cell == 0 &&
                        event->source_pass == 20 &&
                        event->display_index >= 0 &&
                        event->selector.valid &&
                        event->selector.missile_object_id ==
                            event->live.source.object_id &&
                        event->selector.class1 == 0x0du &&
                        event->selector.class2 == live_selector.class2 &&
                        event->selector.identity_hash ==
                            live_selector.identity_hash;
                    live_plan_event_index = i;
                    break;
                }
            }
        }
        check(live_plan_found,
              "HME-242 live Fireball enters the SKProject center-cell missile draw plan");
        if (live_plan_found && live_plan_event_index >= 0 &&
            dm2_v1_viewport_build_indoor_live_missile_draw_plan(
                &live_plan, live_creature_draw_success, &live_draw_plan) &&
            live_draw_plan.valid) {
            for (int i = 0; i < live_draw_plan.event_count; ++i) {
                const DM2_V1_IndoorLiveMissileDrawEvent *draw =
                    &live_draw_plan.events[i];
                if (draw->missile_event_index ==
                        (uint16_t)live_plan_event_index &&
                    draw->draw_kind ==
                        DM2_V1_INDOOR_LIVE_MISSILE_DRAW_CURRENT) {
                    live_draw_found = 1;
                    break;
                }
            }
        }
        check(live_draw_found,
              "HME-242 authentic Fireball produces its source current-slot draw call");
    }
    M11_GameView_Shutdown(&view);
    M11_GameView_Init(&view);
    int fresh_started = M11_GameView_Start(&view, &spec) == 1;
    check(fresh_started,
          "FM Towns reinitializes a clean session for light rollback boundary verification");
    if (fresh_started) {
        DM2_V1_StartupMenuPointerLayout fresh_layout;
        for (step = 0; step < 20000 && view.dm2FmtownsSwooshActive; ++step)
            (void)M11_GameView_AdvanceIdleTick(&view);
        for (step = 0; step < 20000 && !view.dm2FmtownsTitleFinished; ++step)
            (void)M11_GameView_AdvanceIdleTick(&view);
        memset(&fresh_layout, 0, sizeof(fresh_layout));
        int new_game_ready = view.dm2FmtownsTitleFinished &&
            dm2_v1_boot_startup_menu_pointer_layout(
                (DM2_V1_BootProfile *)view.dm2BootProfile, &fresh_layout) &&
            fresh_layout.valid && fresh_layout.new_game.w > 0 &&
            fresh_layout.new_game.h > 0;
        check(new_game_ready,
              "FM Towns fresh session reaches the authentic new-game menu before light rollback testing");
        if (new_game_ready) {
            int new_game_x = fresh_layout.new_game.x +
                fresh_layout.new_game.w / 2;
            int new_game_y = fresh_layout.new_game.y +
                fresh_layout.new_game.h / 2;
            check(M11_GameView_HandlePointerButton(
                      &view, new_game_x, new_game_y,
                      DM1_V1_MOUSE_MASK_LEFT_PC34) == M11_GAME_INPUT_REDRAW &&
                  view.dm2State.level_loaded,
                  "FM Towns fresh source GAME_LOAD commits a party for light rollback testing");
        }
        DM2_V1_BootProfile *fresh_profile =
            (DM2_V1_BootProfile *)view.dm2BootProfile;
        const DM2_V1_DungeonData *fresh_dungeon = fresh_profile
            ? (const DM2_V1_DungeonData *)fresh_profile->dungeon_data : NULL;
        int on_dynamic_map = new_game_ready && fresh_dungeon &&
            exercise_authentic_db1(fresh_profile, fresh_dungeon,
                                   3, 13, 11, 38);
        check(on_dynamic_map,
              "FM Towns fresh session reaches dynamic map 38 through the authentic DB1 route");
        check(on_dynamic_map && exercise_light_cast_full_timer_queue_rollback(
                  fresh_profile, framebuffer, fresh_dungeon),
              "HME-242 rejected full-queue Light cast preserves the prior dynamic c_light receipt");
    }
    M11_GameView_Shutdown(&view);
    if (failures) return 1;
    puts("PASS: DM2 FM Towns M11 NEW GAME reaches the source runtime");
    return 0;
}
