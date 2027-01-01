/* Canonical PC G1 GRAPHICS.DAT proof for the complete M11 HUD command plan. */

#include "dm2_v1_asset_loader.h"
#include "dm2_v1_boot.h"
#include "dm2_v1_gdat_door_overlay_m11_command.h"
#include "dm2_v1_gdat_hud_m11_command.h"
#include "asset_find_by_hash.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static int unexpected_fetches;

/* A scene plan is retained only with the matching source control receipt. */
static void bind_test_scene(DM2_V1_ViewportState *viewport,
                            const DM2_V1_GdatSceneM11CommandPlan *scene)
{
    if (!scene || !scene->valid) return;
    dm2_v1_viewport_set_gdat_scene_control(viewport, 1, scene->graphicsset,
        scene->command_hash, scene->scene_colorkey, scene->scene_flags,
        scene->ambient_light, scene->highest_light_level, 0u, 0u, 0u, 0u,
        0u, scene->ambient_darkness);
    dm2_v1_viewport_set_gdat_scene_material_plan(viewport, scene);
}

static int unexpected_asset_fetch(void *user, int index,
                                  const uint8_t **pixels, int *width,
                                  int *height, int *stride)
{
    (void)user; (void)index; (void)pixels; (void)width; (void)height;
    (void)stride;
    ++unexpected_fetches;
    return -1;
}

static int unexpected_palette_fetch(void *user, int index, uint8_t palette[16],
                                    uint32_t *hash)
{
    (void)user; (void)index; (void)palette; (void)hash;
    ++unexpected_fetches;
    return -1;
}

/* Exercise the same boot-owned geometry, palette and font as the live HUD.
 * Compare the actual portrait pixels at the source-defined clipped position. */
static int check_boot_portrait(DM2_V1_BootProfile *boot,
                               const DM2_V1_GdatSceneM11CommandPlan *scene)
{
    DM2_V1_GdatHudM11CommandPlan plan = {0};
    DM2_V1_HudPartyState party = {0};
    DM2_V1_ViewportState viewport;
    DM2_V1_InterfaceHudLayout layout;
    DM2_V1_InterfacePalette palette;
    DM2_V1_InterfaceRect rect, crop;
    const uint8_t *font = NULL;
    uint32_t font_hash = 0u;
    int16_t source_x = 0, source_y = 0;
    uint8_t framebuffer[DM2_VP_WIDTH * DM2_VP_HEIGHT];
    const DM2_V1_GdatHudM11Command *portrait = NULL;
    int matching = 0, mismatching = 0, ok = 0;

    memset(&layout, 0, sizeof(layout));
    memset(&palette, 0, sizeof(palette));
    party.champion_count = 1;
    party.leader_index = 0;
    party.status_hero_source_bound = 1;
    party.champions[0].occupied = 1;
    party.champions[0].leader = 1;
    party.champions[0].portrait_index = 0xffu;
    party.champions[0].portrait_type_source_bound = 1;
    party.champions[0].state_source_bound = 1;
    party.champions[0].stat_bar_color_source_bound = 1;
    party.champions[0].stat_bar_color = 0;
    party.champions[0].current_hp_source_bound = 1;
    party.champions[0].current_hp = 100;
    party.champions[0].stat_scale_source_bound = 1;
    if (!dm2_v1_boot_interface_hud_layout(boot, &layout) ||
        !dm2_v1_boot_interface_palette(boot, &palette) || !palette.hash ||
        !dm2_v1_boot_interface_font_table(boot, &font, &font_hash) ||
        !font || !font_hash ||
        !dm2_v1_boot_hud_portrait_rect(boot, 0, 0xff, &rect) ||
        !dm2_v1_boot_gdat_hud_m11_command_plan(boot, &party, &plan))
        goto done;

    for (int i = 0; i < plan.command_count; ++i) {
        if (plan.commands[i].kind ==
                DM2_V1_GDAT_HUD_M11_COMMAND_CHAMPION_PORTRAIT) {
            portrait = &plan.commands[i];
            break;
        }
    }
    if (!portrait || !portrait->pixels || !portrait->palette_hash ||
        portrait->destination.x != rect.x || portrait->destination.y != rect.y ||
        portrait->destination.w != rect.w || portrait->destination.h != rect.h ||
        !dm2_v1_boot_query_blit_rect_details(boot, 173u, portrait->width,
            portrait->height, &crop, &source_x, &source_y) ||
        crop.x != rect.x || crop.y != rect.y ||
        crop.w != rect.w || crop.h != rect.h ||
        source_x < 0 || source_y < 0 ||
        source_x + crop.w > portrait->width ||
        source_y + crop.h > portrait->height ||
        crop.x < 0 || crop.y < 0 ||
        crop.x + crop.w > DM2_VP_WIDTH || crop.y + crop.h > DM2_VP_HEIGHT)
        goto done;

    memset(framebuffer, 0, sizeof(framebuffer));
    dm2_v1_viewport_init(&viewport, framebuffer, DM2_VP_WIDTH);
    viewport.asset_profile = boot;
    dm2_v1_viewport_set_asset_loader(&viewport, dm2_v1_boot_asset_loader(boot));
    dm2_v1_viewport_set_hud_party(&viewport, &party);
    dm2_v1_viewport_set_source_materials_required(&viewport, 1);
    dm2_v1_viewport_set_gdat_hud_material_plan(&viewport, &plan);
    bind_test_scene(&viewport, scene);
    dm2_v1_viewport_set_gdat_interface_hud_layout(&viewport, &layout);
    dm2_v1_viewport_set_gdat_interface_palette(
        &viewport, 1, palette.hash, palette.palette16);
    dm2_v1_viewport_set_gdat_interface_font(&viewport, font, font_hash);
    dm2_v1_render_ui_chrome(&viewport);
    for (int y = 0; y < crop.h; ++y) {
        for (int x = 0; x < crop.w; ++x) {
            uint8_t index = portrait->pixels[
                (source_y + y) * portrait->width + source_x + x];
            uint8_t expected = index < 16u ? portrait->palette16[index] : index;
            if (framebuffer[(crop.y + y) * DM2_VP_WIDTH + crop.x + x] == expected)
                ++matching;
            else
                ++mismatching;
        }
    }
    ok = viewport.asset_hud_portrait_drawn_count == 1 &&
        viewport.gdat_local_palette_consumed_count > 0 &&
        matching > 0 && mismatching == 0;
    if (!ok)
        fprintf(stderr, "FAIL: portrait pixels %d match, %d differ, draws %d, "
                "local palette %d\n", matching, mismatching,
                viewport.asset_hud_portrait_drawn_count,
                viewport.gdat_local_palette_consumed_count);
    if (ok && (boot->platform == DM2_PLATFORM_PC_EN ||
               boot->platform == DM2_PLATFORM_PC_FR ||
               boot->platform == DM2_PLATFORM_PC_JEWEL)) {
        /* In the same source party, close the inventory. Normal DOS play
         * must not paint the generic CHAMPIONS fallback over the HUD. */
        dm2_v1_gdat_hud_m11_command_plan_free(&plan);
        party.status_hero_index = -1;
        if (!dm2_v1_boot_gdat_hud_m11_command_plan(boot, &party, &plan))
            ok = 0;
        for (int i = 0; ok && i < plan.command_count; ++i)
            if (plan.commands[i].kind ==
                    DM2_V1_GDAT_HUD_M11_COMMAND_CHAMPION_PORTRAIT)
                ok = 0;
        if (ok) {
            memset(framebuffer, 0, sizeof(framebuffer));
            dm2_v1_viewport_init(&viewport, framebuffer, DM2_VP_WIDTH);
            viewport.asset_profile = boot;
            dm2_v1_viewport_set_asset_loader(&viewport,
                dm2_v1_boot_asset_loader(boot));
            dm2_v1_viewport_set_hud_party(&viewport, &party);
            dm2_v1_viewport_set_source_materials_required(&viewport, 1);
            dm2_v1_viewport_set_gdat_hud_material_plan(&viewport, &plan);
            bind_test_scene(&viewport, scene);
            dm2_v1_viewport_set_gdat_interface_hud_layout(&viewport, &layout);
            dm2_v1_viewport_set_gdat_interface_palette(&viewport, 1,
                palette.hash, palette.palette16);
            dm2_v1_viewport_set_gdat_interface_font(
                &viewport, font, font_hash);
            dm2_v1_render_ui_chrome(&viewport);
            ok = viewport.asset_hud_portrait_drawn_count == 0;
        }
        if (!ok) fputs("FAIL: closed DOS inventory drew a portrait\n", stderr);
    }
done:
    dm2_v1_gdat_hud_m11_command_plan_free(&plan);
    return ok;
}

static int render_dos_formation(
    DM2_V1_BootProfile *boot, const DM2_V1_GdatSceneM11CommandPlan *scene,
    const DM2_V1_GdatHudM11CommandPlan *plan,
    const DM2_V1_HudPartyState *party,
    const DM2_V1_InterfaceHudLayout *layout,
    const DM2_V1_InterfacePalette *palette, const uint8_t *font,
    uint32_t font_hash, uint8_t *framebuffer)
{
    DM2_V1_ViewportState viewport;
    memset(framebuffer, 0, DM2_VP_WIDTH * DM2_VP_HEIGHT);
    dm2_v1_viewport_init(&viewport, framebuffer, DM2_VP_WIDTH);
    viewport.asset_profile = boot;
    dm2_v1_viewport_set_asset_loader(&viewport, dm2_v1_boot_asset_loader(boot));
    dm2_v1_viewport_set_hud_party(&viewport, party);
    dm2_v1_viewport_set_source_materials_required(&viewport, 1);
    dm2_v1_viewport_set_gdat_hud_material_plan(&viewport, plan);
    bind_test_scene(&viewport, scene);
    dm2_v1_viewport_set_gdat_interface_hud_layout(&viewport, layout);
    dm2_v1_viewport_set_gdat_interface_palette(
        &viewport, 1, palette->hash, palette->palette16);
    dm2_v1_viewport_set_gdat_interface_font(&viewport, font, font_hash);
    dm2_v1_render_ui_chrome(&viewport);
    if (viewport.blocked_material_mask || !viewport.asset_hud_core_drawn_count)
        fprintf(stderr, "FAIL: DOS formation chrome blocked=%08x core=%d\n",
                viewport.blocked_material_mask, viewport.asset_hud_core_drawn_count);
    return viewport.blocked_material_mask == 0u &&
        viewport.asset_hud_core_drawn_count > 0;
}

/* SKWINDOS/dm2bya.cpp:2494-2505 overlays each enchanted figure.
 * The original 84x84 GDAT sheet has four directions and four tick frames.
 * Compare the public chrome pass against the same unenchanted source party,
 * using the independently decoded crop and its local palette. */
static int check_dos_formation_auras(
    DM2_V1_BootProfile *boot, const DM2_V1_GdatSceneM11CommandPlan *scene)
{
    const DM2_V1_AssetLoader *loader = dm2_v1_boot_asset_loader(boot);
    DM2_V1_InterfaceHudLayout layout;
    DM2_V1_InterfacePalette interface_palette;
    const uint8_t *font = NULL;
    uint32_t font_hash = 0u;
    uint8_t baseline[DM2_VP_WIDTH * DM2_VP_HEIGHT];
    uint8_t actual[DM2_VP_WIDTH * DM2_VP_HEIGHT];
    uint8_t expected[DM2_VP_WIDTH * DM2_VP_HEIGHT];
    int ok = 0, keyed = 0, changed = 0;
    if (!loader || !scene || !scene->valid ||
        !dm2_v1_boot_interface_hud_layout(boot, &layout) ||
        !dm2_v1_boot_interface_palette(boot, &interface_palette) ||
        !interface_palette.hash ||
        !dm2_v1_boot_interface_font_table(boot, &font, &font_hash) ||
        !font || !font_hash) return 0;
    for (unsigned aura = 0; aura < 7; ++aura) {
        DM2_ImageFormat format = DM2_IMG_FMT_UNKNOWN;
        uint8_t palette[16], *pixels;
        uint32_t palette_hash = 0u;
        int width = 0, height = 0;
        if (!dm2_v1_asset_load_image_local_palette(loader,
                DM2_GDAT_CATEGORY_INTERFACE_GENERAL, 7, aura,
                palette, &palette_hash) || !palette_hash) return 0;
        pixels = dm2_v1_asset_load_image_field(loader,
            DM2_GDAT_CATEGORY_INTERFACE_GENERAL, 7, aura, &width, &height,
            &format);
        if (!pixels || width != 84 || height != 84 ||
            (format != DM2_IMG_FMT_IMG3 && format != DM2_IMG_FMT_IMG9)) {
            dm2_v1_asset_free_pixels(pixels);
            return 0;
        }
        for (unsigned tick = 0; tick < 4; ++tick) {
            DM2_V1_HudPartyState party = {0};
            DM2_V1_GdatHudM11CommandPlan plan = {0};
            DM2_V1_InterfaceRect rect;
            int16_t sx = 0, sy = 0;
            unsigned facing = (tick + aura) & 3u;
            unsigned relative = (tick + 2u * aura) & 3u;
            unsigned direction = (tick + 3u * aura) & 3u;
            int valid = 1;
            party.champion_count = 1;
            party.leader_index = 0;
            party.status_hero_source_bound = 1;
            party.status_hero_index = -1;
            party.dos_squad_route_valid = 1;
            party.dos_party_direction = (uint8_t)facing;
            party.dos_invisibility_source_bound = 1;
            party.dos_drag_position_source_bound = 1;
            party.dos_spell_selection_source_bound = 1;
            party.dos_sleeping_source_bound = 1;
            party.dos_spell_selected_hero_index = -1;
            party.towns_game_tick_source_bound = 1;
            party.towns_game_tick = tick;
            party.champions[0].occupied = 1;
            party.champions[0].leader = 1;
            party.champions[0].state_source_bound = 1;
            party.champions[0].current_hp_source_bound = 1;
            party.champions[0].current_hp = 100;
            /* The chrome pass needs the damage state bound (bc60075ef8);
             * with no 0x800 hero flag nothing is drawn for it. */
            party.champions[0].damage_source_bound = 1;
            party.champions[0].stat_scale_source_bound = 1;
            party.champions[0].stat_bar_color_source_bound = 1;
            party.champions[0].dos_party_position_source_bound = 1;
            party.champions[0].dos_party_position =
                (uint8_t)((facing + relative) & 3u);
            party.champions[0].dos_absdir_source_bound = 1;
            party.champions[0].dos_spell_cooldown_source_bound = 1;
            party.champions[0].dos_absdir =
                (uint8_t)((facing + direction) & 3u);
            party.champions[0].towns_ench_aura_source_bound = 1;
            party.champions[0].towns_ench_aura = (uint8_t)aura;
            valid = dm2_v1_boot_query_blit_rect_details(boot,
                (uint16_t)(0x35u + relative), 21, 21, &rect, &sx, &sy) &&
                sx >= 0 && sy >= 0 && rect.w > 0 && rect.h > 0 &&
                sx + rect.w <= 21 && sy + rect.h <= 21 &&
                rect.x >= 0 && rect.y >= 0 &&
                rect.x + rect.w <= DM2_VP_WIDTH &&
                rect.y + rect.h <= DM2_VP_HEIGHT &&
                dm2_v1_boot_gdat_hud_m11_command_plan(boot, &party, &plan);
            if (!valid) fputs("FAIL: DOS formation source geometry/plan\n", stderr);
            if (valid) valid = render_dos_formation(boot, scene, &plan, &party,
                &layout, &interface_palette, font, font_hash, baseline);
            party.champions[0].towns_ench_power = 1;
            if (valid) valid = render_dos_formation(boot, scene, &plan, &party,
                &layout, &interface_palette, font, font_hash, actual);
            if (valid) {
                memcpy(expected, baseline, sizeof(expected));
                for (int y = 0; y < rect.h; ++y) {
                    for (int x = 0; x < rect.w; ++x) {
                        unsigned index = pixels[(tick * 21u + sy + y) * 84u +
                            direction * 21u + sx + x];
                        int at = (rect.y + y) * DM2_VP_WIDTH + rect.x + x;
                        if (index == 12u) { ++keyed; continue; }
                        if (index >= 16u) { valid = 0; continue; }
                        expected[at] = palette[index];
                        if (expected[at] != baseline[at]) ++changed;
                    }
                }
                if (valid && memcmp(expected, actual, sizeof(expected)) != 0) {
                    for (int at = 0; at < DM2_VP_WIDTH * DM2_VP_HEIGHT; ++at) {
                        if (expected[at] == actual[at]) continue;
                        fprintf(stderr, "FAIL: DOS aura pixel %d,%d expected=%u actual=%u baseline=%u\n",
                            at % DM2_VP_WIDTH, at / DM2_VP_WIDTH,
                            expected[at], actual[at], baseline[at]);
                        break;
                    }
                    valid = 0;
                }
            }
            dm2_v1_gdat_hud_m11_command_plan_free(&plan);
            if (!valid) {
                fprintf(stderr, "FAIL: DOS formation aura %u tick %u "
                        "direction %u relative %u\n",
                        aura, tick, direction, relative);
                dm2_v1_asset_free_pixels(pixels);
                return 0;
            }
        }
        dm2_v1_asset_free_pixels(pixels);
    }
    ok = keyed > 0 && changed > 0;
    if (!ok) fputs("FAIL: DOS aura oracle lacked key or visible pixels\n", stderr);
    return ok;
}

int main(void)
{
    {
        int category = -1, index = -1, field = -1;
        if (dm2_v1_boot_hud_core_asset_address(0, &category, &index, &field) ||
            dm2_v1_boot_hud_core_asset_address(0xff, &category, &index, &field) ||
            category != -1 || index != -1 || field != -1 ||
            !dm2_v1_boot_hud_core_asset_address(
                DM2_V1_VIEWPORT_GFX_HUD_CORE_TOP_BAR, &category, &index, &field) ||
            index != 6 || field != 0) {
            fputs("FAIL: HUD source address admission\n", stderr);
            return 1;
        }
    }
    const char *archive = getenv("FIRESTAFF_DM2_DOS_ARCHIVE");
    char path[2048];
    uint8_t *graphics = NULL;
    size_t graphics_size = 0u;
    DM2_V1_AssetLoader loader;
    DM2_V1_BootProfile boot;
    DM2_V1_GdatHudM11CommandPlan plan;
    DM2_V1_GdatHudM11CommandPlan portrait_plan;
    DM2_V1_GdatHudM11CommandPlan push_pull_plan;
    static DM2_V1_GdatSceneM11CommandPlan scene;
    DM2_V1_BootStartupMenuHudGdatReceipt menu_hud_gdat;
    DM2_V1_HudPartyState party;
    DM2_V1_ViewportState viewport;
    DM2_V1_InterfacePalette interface_palette;
    uint8_t framebuffer[DM2_VP_WIDTH * DM2_VP_HEIGHT];
    int source_native_hud;
    int expected_static_command_count;
    int failures = 0;
    int expected_kind[DM2_V1_GDAT_HUD_M11_COMMAND_MAX] = {
        DM2_V1_GDAT_HUD_M11_COMMAND_TOP_BAR,
        DM2_V1_GDAT_HUD_M11_COMMAND_ACTION_STRIP,
        DM2_V1_GDAT_HUD_M11_COMMAND_GOLD_BOX,
        DM2_V1_GDAT_HUD_M11_COMMAND_PORTRAIT_PANEL
    };

    if (!archive || !archive[0]) {
        puts("SKIP: FIRESTAFF_DM2_DOS_ARCHIVE is not configured");
        return 0;
    }
    snprintf(path, sizeof(path), "%s::data/graphics.dat", archive);
    if (!asset_read_path_alloc(path, &graphics, &graphics_size) ||
        !graphics || graphics_size == 0u) {
        fprintf(stderr,
                "FAIL: configured DM2 archive GRAPHICS.DAT is unreadable: %s\n", path);
        return 1;
    }
    memset(&loader, 0, sizeof(loader));
    dm2_v1_boot_profile_init(&boot);
    memset(&plan, 0, sizeof(plan));
    memset(&portrait_plan, 0, sizeof(portrait_plan));
    memset(&push_pull_plan, 0, sizeof(push_pull_plan));
    memset(&menu_hud_gdat, 0, sizeof(menu_hud_gdat));
    memset(&party, 0, sizeof(party));
    memset(&interface_palette, 0, sizeof(interface_palette));
    if (dm2_v1_asset_loader_init(&loader, graphics, graphics_size) != 0) {
        fputs("FAIL: canonical DM2 GRAPHICS.DAT was not admitted\n", stderr);
        free(graphics);
        return 1;
    }
    /* Use the same original ZIP as the runtime profile and direct GDAT read.
     * No extracted DATA directory is permitted for this source binding. */
    if (dm2_v1_boot_scan_assets(&boot, archive) != 0 ||
        dm2_v1_boot_enter_game(&boot) != 0) {
        fputs("FAIL: canonical DM2 boot profile was not entered\n", stderr);
        dm2_v1_boot_cleanup(&boot);
        dm2_v1_asset_loader_free(&loader);
        free(graphics);
        return 1;
    }
    source_native_hud = boot.platform == DM2_PLATFORM_PC_EN ||
        boot.platform == DM2_PLATFORM_PC_FR ||
        boot.platform == DM2_PLATFORM_PC_JEWEL ||
        boot.platform == DM2_PLATFORM_MAC_EN ||
        boot.platform == DM2_PLATFORM_MAC_FR;
    if ((boot.platform == DM2_PLATFORM_PC_EN ||
         boot.platform == DM2_PLATFORM_PC_FR ||
         boot.platform == DM2_PLATFORM_PC_JEWEL) &&
        !dm2_v1_boot_gdat_scene_m11_command_plan(&boot, 0, &scene)) {
        fputs("FAIL: source scene for DOS squad backdrop\n", stderr);
        dm2_v1_boot_cleanup(&boot);
        dm2_v1_asset_loader_free(&loader);
        free(graphics);
        return 1;
    }
    expected_static_command_count = source_native_hud ? 6
        : DM2_V1_GDAT_HUD_M11_STATIC_COMMAND_COUNT;
    if (!dm2_v1_boot_gdat_hud_static_m11_command_plan(&boot, 0, &plan)) {
        fputs("FAIL: canonical HUD command layout was not source-bound\n", stderr);
        dm2_v1_gdat_hud_m11_command_plan_free(&plan);
        dm2_v1_boot_cleanup(&boot);
        dm2_v1_asset_loader_free(&loader);
        free(graphics);
        return 1;
    }
    if (!dm2_v1_boot_startup_menu_hud_gdat_receipt(&boot, &menu_hud_gdat) ||
        !menu_hud_gdat.valid ||
        !menu_hud_gdat.title_image_ready ||
        !menu_hud_gdat.menu_image_ready ||
        menu_hud_gdat.title_width != 320 ||
        menu_hud_gdat.title_height != 200 ||
        menu_hud_gdat.menu_width != 320 ||
        menu_hud_gdat.menu_height != 200 ||
        menu_hud_gdat.title_raw_hash == 0u ||
        menu_hud_gdat.title_pixel_hash == 0u ||
        menu_hud_gdat.menu_raw_hash == 0u ||
        menu_hud_gdat.menu_pixel_hash == 0u ||
        !menu_hud_gdat.pointer_layout_ready ||
        !menu_hud_gdat.new_game_click_ready ||
        !menu_hud_gdat.resume_click_surface_ready ||
        menu_hud_gdat.pointer_table_hash == 0u ||
        !menu_hud_gdat.interface_palette_ready ||
        menu_hud_gdat.interface_palette_hash == 0u ||
        !menu_hud_gdat.hud_static_plan_ready ||
        menu_hud_gdat.hud_static_command_count !=
            expected_static_command_count ||
        menu_hud_gdat.hud_static_plan_hash == 0u ||
        !menu_hud_gdat.hud_palette_ready ||
        menu_hud_gdat.receipt_hash == 0u) {
        fputs("FAIL: startup menu/HUD GDAT receipt was incomplete\n", stderr);
        ++failures;
    }
    if (boot.platform == DM2_PLATFORM_PC_EN ||
        boot.platform == DM2_PLATFORM_PC_FR ||
        boot.platform == DM2_PLATFORM_PC_JEWEL) {
        if (!dm2_v1_boot_gdat_hud_static_m11_command_plan(
                &boot, 0, &push_pull_plan) ||
            !dm2_v1_gdat_hud_m11_command_plan_set_push_pull_state(
                &loader, &push_pull_plan, 1, 2)) {
            fputs("FAIL: source push/pull arrow materials were not admitted\n",
                  stderr);
            ++failures;
        } else {
            for (int arrow = 0; arrow < 6; ++arrow) {
                const DM2_V1_GdatHudM11Command *command =
                    &push_pull_plan.commands[arrow];
                int expected_field = 14 + arrow * 2 + (arrow == 2);
                if (command->kind !=
                        DM2_V1_GDAT_HUD_M11_COMMAND_MOVE_ARROW ||
                    command->destination_rect_id != (uint16_t)(40 + arrow) ||
                    command->gdat_category !=
                        DM2_GDAT_CATEGORY_INTERFACE_GENERAL ||
                    command->gdat_index != 3 ||
                    command->gdat_field != expected_field ||
                    command->decoded_hash == 0u ||
                    command->palette_hash == 0u || !command->pixels) {
                    fputs("FAIL: push/pull arrow field/highlight mismatch\n",
                          stderr);
                    ++failures;
                    break;
                }
            }
            memset(framebuffer, 0, sizeof(framebuffer));
            unexpected_fetches = 0;
            dm2_v1_viewport_init(&viewport, framebuffer, DM2_VP_WIDTH);
            dm2_v1_viewport_set_hud_party(&viewport, &party);
            dm2_v1_viewport_set_asset_provider(
                &viewport, unexpected_asset_fetch, NULL);
            dm2_v1_viewport_set_asset_palette_provider(
                &viewport, unexpected_palette_fetch, NULL);
            dm2_v1_viewport_set_source_materials_required(&viewport, 1);
            dm2_v1_viewport_set_gdat_hud_material_plan(
                &viewport, &push_pull_plan);
            dm2_v1_render_ui_chrome(&viewport);
            if (viewport.asset_hud_core_drawn_count != 6 ||
                viewport.gdat_hud_material_plan_consumed_count != 6 ||
                viewport.fallback_hud_core_drawn_count != 0 ||
                unexpected_fetches != 0) {
                fputs("FAIL: push/pull arrows were not rendered from GDAT\n",
                      stderr);
                fprintf(stderr, "push/pull render: drawn=%d consumed=%d fallback=%d blocked=%u fetches=%d\n",
                        viewport.asset_hud_core_drawn_count,
                        viewport.gdat_hud_material_plan_consumed_count,
                        viewport.fallback_hud_core_drawn_count,
                        viewport.blocked_material_mask, unexpected_fetches);
                ++failures;
            }
            if (!dm2_v1_gdat_hud_m11_command_plan_set_push_pull_state(
                    &loader, &push_pull_plan, 1, -1)) {
                fputs("FAIL: unselected push/pull arrows were not admitted\n",
                      stderr);
                ++failures;
            } else {
                for (int arrow = 0; arrow < 6; ++arrow) {
                    if (push_pull_plan.commands[arrow].gdat_field !=
                        14 + arrow * 2) {
                        fputs("FAIL: unselected arrow used a highlight field\n",
                              stderr);
                        ++failures;
                        break;
                    }
                }
                memset(framebuffer, 0, sizeof(framebuffer));
                unexpected_fetches = 0;
                dm2_v1_viewport_init(&viewport, framebuffer, DM2_VP_WIDTH);
                dm2_v1_viewport_set_hud_party(&viewport, &party);
                dm2_v1_viewport_set_asset_provider(
                    &viewport, unexpected_asset_fetch, NULL);
                dm2_v1_viewport_set_asset_palette_provider(
                    &viewport, unexpected_palette_fetch, NULL);
                dm2_v1_viewport_set_source_materials_required(&viewport, 1);
                dm2_v1_viewport_set_gdat_hud_material_plan(
                    &viewport, &push_pull_plan);
                dm2_v1_render_ui_chrome(&viewport);
                if (viewport.asset_hud_core_drawn_count != 6 ||
                    viewport.gdat_hud_material_plan_consumed_count != 6 ||
                    viewport.fallback_hud_core_drawn_count != 0 ||
                    unexpected_fetches != 0) {
                    fputs("FAIL: unselected arrows blocked the source HUD\n",
                          stderr);
                    fprintf(stderr, "unselected render: drawn=%d consumed=%d fallback=%d blocked=%u fetches=%d\n",
                            viewport.asset_hud_core_drawn_count,
                            viewport.gdat_hud_material_plan_consumed_count,
                            viewport.fallback_hud_core_drawn_count,
                            viewport.blocked_material_mask,
                            unexpected_fetches);
                    ++failures;
                }
            }
            if (!dm2_v1_gdat_hud_m11_command_plan_set_push_pull_state(
                    &loader, &push_pull_plan, 0, -1)) {
                fputs("FAIL: movement arrow materials were not restored\n",
                      stderr);
                ++failures;
            } else {
                uint16_t original_rect_id =
                    push_pull_plan.commands[1].destination_rect_id;
                push_pull_plan.commands[1].destination_rect_id = 40u;
                push_pull_plan.command_hash =
                    dm2_v1_gdat_hud_m11_command_plan_hash(&push_pull_plan);
                if (dm2_v1_gdat_hud_m11_command_plan_set_push_pull_state(
                        &loader, &push_pull_plan, 1, 2) ||
                    push_pull_plan.commands[0].gdat_field != 2 ||
                    push_pull_plan.commands[1].gdat_field != 4) {
                    fputs("FAIL: malformed arrow plan was not rejected atomically\n",
                          stderr);
                    ++failures;
                }
                push_pull_plan.commands[1].destination_rect_id =
                    original_rect_id;
                push_pull_plan.command_hash =
                    dm2_v1_gdat_hud_m11_command_plan_hash(&push_pull_plan);
            }
        }
    }
    if (!plan.valid || plan.command_count != expected_static_command_count ||
        plan.command_hash == 0u) {
        ++failures;
    }
    for (int i = 0; i < plan.command_count; ++i) {
        const DM2_V1_GdatHudM11Command *command = &plan.commands[i];
        int command_contract_valid = source_native_hud
            ? command->kind == DM2_V1_GDAT_HUD_M11_COMMAND_MOVE_ARROW &&
              command->destination_rect_id == (uint16_t)(40 + i) &&
              command->gdat_category ==
                  DM2_GDAT_CATEGORY_INTERFACE_GENERAL &&
              command->gdat_index == 3 && command->gdat_field == 2 + i * 2
            : command->kind == expected_kind[i] &&
              command->gdat_category ==
                  DM2_GDAT_CATEGORY_INTERFACE_GENERAL &&
              command->gdat_index >= 2 && command->gdat_index <= 6;
        if (!command_contract_valid ||
            command->width <= 0 || command->height <= 0 || !command->pixels ||
            command->format == DM2_IMG_FMT_UNKNOWN || command->raw_hash == 0u ||
            command->decoded_hash == 0u || command->decoded_hash !=
                dm2_v1_gdat_hud_m11_command_pixel_hash(command) ||
            command->raw_byte_count == 0u || command->palette_hash == 0u ||
            !command->material_source_bytes ||
            command->material_source_byte_count != command->raw_byte_count ||
            command->material_receipt_hash == 0u ||
            command->destination.w <= 0 || command->destination.h <= 0) {
            ++failures;
        }
        printf("command=%d type=%d source=%d/%d/%d %dx%d dst=%d,%d %dx%d\n",
               i, command->kind, command->gdat_category, command->gdat_index,
               command->gdat_field, command->width, command->height,
               command->destination.x, command->destination.y,
               command->destination.w, command->destination.h);
    }
    party.champion_count = 1;
    party.champions[0].occupied = 1;
    party.champions[0].portrait_type_source_bound = 1;
    party.champions[0].portrait_index = 0xffu;
    if (!dm2_v1_gdat_hud_m11_command_plan_build_for_party(
            &loader, &party, &portrait_plan) ||
        portrait_plan.command_count !=
            DM2_V1_GDAT_HUD_M11_STATIC_COMMAND_COUNT + 1 ||
        portrait_plan.commands[DM2_V1_GDAT_HUD_M11_STATIC_COMMAND_COUNT].kind !=
            DM2_V1_GDAT_HUD_M11_COMMAND_CHAMPION_PORTRAIT ||
        portrait_plan.commands[DM2_V1_GDAT_HUD_M11_STATIC_COMMAND_COUNT].gdat_category !=
            DM2_GDAT_CATEGORY_MISCELLANEOUS ||
        portrait_plan.commands[DM2_V1_GDAT_HUD_M11_STATIC_COMMAND_COUNT].gdat_index != 0xfe ||
        portrait_plan.commands[DM2_V1_GDAT_HUD_M11_STATIC_COMMAND_COUNT].gdat_field != 0xfe ||
        portrait_plan.commands[DM2_V1_GDAT_HUD_M11_STATIC_COMMAND_COUNT].width != 31 ||
        portrait_plan.commands[DM2_V1_GDAT_HUD_M11_STATIC_COMMAND_COUNT].height != 31 ||
        portrait_plan.commands[DM2_V1_GDAT_HUD_M11_STATIC_COMMAND_COUNT].raw_hash == 0u ||
        portrait_plan.commands[DM2_V1_GDAT_HUD_M11_STATIC_COMMAND_COUNT].decoded_hash == 0u ||
        portrait_plan.commands[DM2_V1_GDAT_HUD_M11_STATIC_COMMAND_COUNT].palette_hash == 0u) {
        fputs("FAIL: HeroType 255 did not retain the original GDAT default\n",
              stderr);
        ++failures;
    }
    if ((boot.platform == DM2_PLATFORM_PC_EN ||
         boot.platform == DM2_PLATFORM_PC_FR ||
         boot.platform == DM2_PLATFORM_PC_JEWEL) &&
        !check_dos_formation_auras(&boot, &scene)) {
        fputs("FAIL: original DOS formation aura raster\n", stderr);
        ++failures;
    }
    if (!check_boot_portrait(&boot, scene.valid ? &scene : NULL)) {
        fputs("FAIL: boot-owned portrait geometry and palette rendering\n", stderr);
        ++failures;
    }
    dm2_v1_gdat_hud_m11_command_plan_free(&portrait_plan);
    /* REFRESH_PLAYER_STAT_DISP omits the portrait for a dead champion. */
    party.champion_count = 2;
    party.champions[0].current_hp_source_bound = 1;
    party.champions[0].current_hp = 0;
    party.champions[1] = party.champions[0];
    party.champions[1].current_hp = 100;
    if (!dm2_v1_gdat_hud_m11_command_plan_build_for_party(
            &loader, &party, &portrait_plan) ||
        portrait_plan.command_count != DM2_V1_GDAT_HUD_M11_STATIC_COMMAND_COUNT + 1 ||
        portrait_plan.commands[DM2_V1_GDAT_HUD_M11_STATIC_COMMAND_COUNT].kind !=
            DM2_V1_GDAT_HUD_M11_COMMAND_CHAMPION_PORTRAIT) {
        fputs("FAIL: dead champion portrait selection\n", stderr);
        ++failures;
    }
    dm2_v1_gdat_hud_m11_command_plan_free(&portrait_plan);
    memset(&party, 0, sizeof(party));
    memset(framebuffer, 0, sizeof(framebuffer));
    unexpected_fetches = 0;
    party.status_hero_source_bound = source_native_hud;
    dm2_v1_viewport_init(&viewport, framebuffer, DM2_VP_WIDTH);
    dm2_v1_viewport_set_hud_party(&viewport, &party);
    dm2_v1_viewport_set_asset_provider(&viewport, unexpected_asset_fetch, NULL);
    dm2_v1_viewport_set_asset_palette_provider(
        &viewport, unexpected_palette_fetch, NULL);
    dm2_v1_viewport_set_source_materials_required(&viewport, 1);
    dm2_v1_viewport_set_gdat_hud_material_plan(&viewport, &plan);
    dm2_v1_render_ui_chrome(&viewport);
    /* HUD names still use the separately source-gated dt07 font route. The
     * image-family proof below excludes that known no-draw lookup. */
    if (viewport.asset_hud_core_drawn_count !=
            expected_static_command_count ||
        viewport.asset_hud_portrait_drawn_count != 0 ||
        viewport.gdat_hud_material_plan_consumed_count !=
            expected_static_command_count ||
        viewport.fallback_hud_core_drawn_count != 0 ||
        viewport.fallback_hud_portrait_drawn_count != 0 ||
        (!source_native_hud &&
         (!viewport.last_hud_top_bar_material_request.valid ||
          viewport.last_hud_top_bar_material_request.indexed_pixels !=
              plan.commands[0].pixels ||
          viewport.last_hud_top_bar_material_request.width !=
              plan.commands[0].width ||
          viewport.last_hud_top_bar_material_request.height !=
              plan.commands[0].height ||
          viewport.last_hud_top_bar_material_request.stride !=
              plan.commands[0].width ||
          !viewport.last_hud_status_panel_material_request.valid ||
          viewport.last_hud_status_panel_material_request.indexed_pixels !=
              plan.commands[DM2_V1_GDAT_HUD_M11_STATIC_COMMAND_COUNT - 1].pixels ||
          viewport.last_hud_status_panel_material_request.width !=
              plan.commands[DM2_V1_GDAT_HUD_M11_STATIC_COMMAND_COUNT - 1].width ||
          viewport.last_hud_status_panel_material_request.height !=
              plan.commands[DM2_V1_GDAT_HUD_M11_STATIC_COMMAND_COUNT - 1].height ||
          viewport.last_hud_status_panel_material_request.stride !=
              plan.commands[DM2_V1_GDAT_HUD_M11_STATIC_COMMAND_COUNT - 1].width))) {
        fputs("FAIL: HUD plan did not render directly from canonical GDAT material\n",
              stderr);
        fprintf(stderr, "core=%d portrait=%d consumed=%d fallback-core=%d fallback-portrait=%d callbacks=%d\n",
                viewport.asset_hud_core_drawn_count,
                viewport.asset_hud_portrait_drawn_count,
                viewport.gdat_hud_material_plan_consumed_count,
                viewport.fallback_hud_core_drawn_count,
                viewport.fallback_hud_portrait_drawn_count, unexpected_fetches);
        ++failures;
    }
    {
        DM2_V1_HudHandActionSource source;
        DM2_V1_BootExpandedRectReceipt raw4_receipt;
        DM2_V1_GdatRaw4BlitPlacement source_placement;
        DM2_V1_ViewportHudPresentationCommand hand_command;
        const uint8_t *hand_pixels = NULL;
        int hand_width = 0;
        int hand_height = 0;
        int hand_stride = 0;
        const int hand_gdat_index =
            dm2_v1_viewport_hud_hand_action_graphic_index(1, 1);

        memset(&source, 0, sizeof(source));
        memset(&raw4_receipt, 0, sizeof(raw4_receipt));
        memset(&source_placement, 0, sizeof(source_placement));
        memset(&hand_command, 0, sizeof(hand_command));
        if (!dm2_v1_boot_interface_palette(&boot, &interface_palette) ||
            !interface_palette.hash || hand_gdat_index == 0 ||
            dm2_v1_boot_viewport_asset_fetch(
                &boot, hand_gdat_index, &hand_pixels, &hand_width,
                &hand_height, &hand_stride) != 0 || !hand_pixels ||
            hand_width <= 0 || hand_height <= 0 || hand_stride < hand_width ||
            !dm2_v1_boot_query_expanded_rect_receipt(
                &boot, 0x48u, &raw4_receipt) || !raw4_receipt.valid ||
            !raw4_receipt.raw4_hash ||
            !dm2_v1_gdat_door_overlay_query_raw4_blit_placement(
                dm2_v1_boot_asset_loader(&boot), 0x48u, hand_width,
                hand_height, &source_placement)) {
            fputs("FAIL: canonical hand-action GDAT/RAW4 route was unavailable\n",
                  stderr);
            ++failures;
        } else {
            party.champion_count = 1;
            party.leader_index = 0;
            party.champions[0].occupied = 1;
            if (source_native_hud) {
                party.status_hero_source_bound = 1;
                party.status_hero_index = 0u;
                party.champions[0].portrait_type_source_bound = 1;
                party.champions[0].portrait_index = 0xffu;
                party.champions[0].current_hp_source_bound = 1;
                party.champions[0].current_hp = 100;
            }
            memset(framebuffer, 0, sizeof(framebuffer));
            dm2_v1_viewport_init(&viewport, framebuffer, DM2_VP_WIDTH);
            /* The source checker overlay queries the authenticated RAW4
             * button group through the boot profile. */
            viewport.asset_profile = &boot;
            dm2_v1_viewport_set_hud_party(&viewport, &party);
            dm2_v1_viewport_set_asset_provider(
                &viewport, dm2_v1_boot_viewport_asset_fetch, &boot);
            dm2_v1_viewport_set_asset_palette_provider(
                &viewport, dm2_v1_boot_viewport_asset_palette_fetch, &boot);
            dm2_v1_viewport_set_asset_loader(
                &viewport, dm2_v1_boot_asset_loader(&boot));
            dm2_v1_viewport_set_source_materials_required(&viewport, 1);
            dm2_v1_viewport_set_scene_map_load_token(&viewport, 42u);
            if (scene.valid) bind_test_scene(&viewport, &scene);
            else dm2_v1_viewport_set_gdat_scene_control(
                &viewport, 1, 0, 0x48414e44u, 0u, 0u, 0u, 0u, 0u,
                0u, 0u, 0u, 0u, 0u);
            dm2_v1_viewport_set_gdat_interface_palette(
                &viewport, 1, interface_palette.hash,
                interface_palette.palette16);
            dm2_v1_viewport_set_gdat_hud_material_plan(&viewport, &plan);
            source.valid = 1;
            source.player_index = 0u;
            source.possession_index = 1u;
            source.left_or_right = 1u;
            source.player_position = 2u;
            source.party_direction = 0u;
            source.gdat_category = DM2_GDAT_CATEGORY_INTERFACE_GENERAL;
            source.gdat_subcategory = 4u;
            source.gdat_entry = 5u;
            source.rectno = 0x48u;
            source.hand_cooldown = 1u;
            source.gray_overlay_required = 1u;
            source.item_charge_valid = 1u;
            source.item_charge = 3u;
            source.item_charge_required = 1u;
            source.map_load_token = 42u;
            source.scene_control_hash = viewport.gdat_scene_control_hash;
            source.palette_hash = interface_palette.hash;
            source.raw4_hash = raw4_receipt.raw4_hash;
            source.source_rect = (DM2_V1_ViewportRect){
                source_placement.source_x, source_placement.source_y,
                source_placement.destination.w, source_placement.destination.h };
            source.destination_rect = source_placement.destination;
            source.gray_overlay_required = 0u;
            dm2_v1_viewport_set_hud_hand_action_source(&viewport, &source);
            dm2_v1_render_ui_chrome(&viewport);
            uint8_t before_overlay[DM2_VP_WIDTH * DM2_VP_HEIGHT];
            int overlay_changes = 0;
            memcpy(before_overlay, framebuffer, sizeof(before_overlay));
            source.gray_overlay_required = 1u;
            dm2_v1_viewport_set_hud_hand_action_source(&viewport, &source);
            dm2_v1_render_ui_chrome(&viewport);
            for (int y = source.destination_rect.y;
                 y < source.destination_rect.y + source.destination_rect.h; ++y) {
                for (int x = source.destination_rect.x;
                     x < source.destination_rect.x + source.destination_rect.w; ++x) {
                    int at = y * DM2_VP_WIDTH + x;
                    if (framebuffer[at] != before_overlay[at]) {
                        if (framebuffer[at] != interface_palette.palette16[0])
                            overlay_changes = -DM2_VP_WIDTH * DM2_VP_HEIGHT;
                        ++overlay_changes;
                    }
                }
            }
            if (overlay_changes <= 0) {
                fputs("FAIL: source cooldown did not apply the authentic checker overlay\n",
                      stderr);
                ++failures;
            }
            if (!dm2_v1_viewport_last_hud_hand_action_presentation_command(
                    &viewport, &hand_command) || !hand_command.valid ||
                hand_command.material.gdat_index != hand_gdat_index ||
                hand_command.material.width != hand_width ||
                hand_command.material.height != hand_height ||
                hand_command.destination_rect.x != source_placement.destination.x ||
                hand_command.destination_rect.y != source_placement.destination.y ||
                hand_command.destination_rect.w != source_placement.destination.w ||
                hand_command.destination_rect.h != source_placement.destination.h) {
                fprintf(stderr,
                        "FAIL: canonical hand action did not consume exact RAW4 placement "
                        "(source=%d command=%d blocked=%08x src=%d,%d %dx%d dst=%d,%d %dx%d image=%dx%d)\n",
                        viewport.hud_hand_action_source.valid,
                        hand_command.valid, viewport.blocked_material_mask,
                        source.source_rect.x, source.source_rect.y,
                        source.source_rect.w, source.source_rect.h,
                        source.destination_rect.x, source.destination_rect.y,
                        source.destination_rect.w, source.destination_rect.h,
                        hand_width, hand_height);
                fprintf(stderr,
                        "  hand guards: party=%d occupied=%d map=%u/%u scene=%08x/%08x pal=%08x/%08x raw=%08x\n",
                        viewport.hud_party.champion_count,
                        viewport.hud_party.champions[0].occupied,
                        viewport.hud_hand_action_source.map_load_token,
                        viewport.gdat_scene_map_load_token,
                        viewport.hud_hand_action_source.scene_control_hash,
                        viewport.gdat_scene_control_hash,
                        viewport.hud_hand_action_source.palette_hash,
                        viewport.gdat_interface_palette_hash,
                        viewport.hud_hand_action_source.raw4_hash);
                fprintf(stderr,
                        "  plan: valid=%d commands=%d source-native=%d consumed=%d core=%d portrait=%d palette=%d callbacks=%d\n",
                        plan.valid, plan.command_count,
                        plan.source_native_layout,
                        viewport.gdat_hud_material_plan_consumed_count,
                        viewport.asset_hud_core_drawn_count,
                        viewport.asset_hud_portrait_drawn_count,
                        viewport.gdat_interface_palette_consumed_count,
                        unexpected_fetches);
                ++failures;
            }
            source.destination_rect.x++;
            dm2_v1_viewport_set_hud_hand_action_source(&viewport, &source);
            dm2_v1_render_ui_chrome(&viewport);
            if (dm2_v1_viewport_last_hud_hand_action_presentation_command(
                    &viewport, &hand_command) || hand_command.valid ||
                (viewport.blocked_material_mask &
                 DM2_V1_VIEWPORT_BLOCKED_MATERIAL_HUD_CORE) == 0u) {
                fputs("FAIL: altered hand-action destination reached M11\n", stderr);
                ++failures;
            }
        }
    }
    {
        uint8_t saved_palette_byte = plan.commands[0].palette16[0];

        plan.commands[0].palette16[0] ^= 0x01u;
        memset(framebuffer, 0, sizeof(framebuffer));
        unexpected_fetches = 0;
        dm2_v1_viewport_init(&viewport, framebuffer, DM2_VP_WIDTH);
        dm2_v1_viewport_set_hud_party(&viewport, &party);
        dm2_v1_viewport_set_asset_provider(&viewport, unexpected_asset_fetch, NULL);
        dm2_v1_viewport_set_asset_palette_provider(
            &viewport, unexpected_palette_fetch, NULL);
        dm2_v1_viewport_set_source_materials_required(&viewport, 1);
        dm2_v1_viewport_set_gdat_hud_material_plan(&viewport, &plan);
        dm2_v1_render_ui_chrome(&viewport);
        plan.commands[0].palette16[0] = saved_palette_byte;
        if (viewport.asset_hud_core_drawn_count >=
                DM2_V1_GDAT_HUD_M11_STATIC_COMMAND_COUNT ||
            viewport.gdat_hud_material_plan_consumed_count >=
                DM2_V1_GDAT_HUD_M11_STATIC_COMMAND_COUNT ||
            (viewport.blocked_material_mask &
                DM2_V1_VIEWPORT_BLOCKED_MATERIAL_HUD_CORE) == 0u ||
            viewport.fallback_hud_core_drawn_count != 0 ||
            viewport.fallback_hud_portrait_drawn_count != 0 ||
            unexpected_fetches != 0) {
            fputs("FAIL: altered HUD palette reached the viewport or fallback path\n",
                  stderr);
            ++failures;
        }
    }
    dm2_v1_gdat_hud_m11_command_plan_free(&push_pull_plan);
    dm2_v1_gdat_hud_m11_command_plan_free(&plan);
    dm2_v1_gdat_scene_m11_command_plan_free(&scene);
    dm2_v1_boot_cleanup(&boot);
    dm2_v1_asset_loader_free(&loader);
    free(graphics);
    if (failures != 0) {
        fprintf(stderr, "FAIL: %d invalid GDAT HUD command(s)\n", failures);
        return 1;
    }
    puts("PASS: real GRAPHICS.DAT yields a complete fail-closed M11 HUD command family");
    return 0;
}
